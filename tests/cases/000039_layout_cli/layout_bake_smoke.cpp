#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "athena.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace
{
    struct io_state
    {
        const uint8_t* bytes;
        uint32_t size;
        uint32_t cursor;
        uint16_t read_calls;
    };

    std::vector<uint8_t> read_bytes(const std::filesystem::path& path)
    {
        std::ifstream stream(path, std::ios::binary);
        return std::vector<uint8_t>(std::istreambuf_iterator<char>(stream),
            std::istreambuf_iterator<char>());
    }

    int execute(const std::filesystem::path& baker,
        const std::filesystem::path& manifest, const std::filesystem::path& output,
        const std::string& options)
    {
        std::string command = "\"" + baker.string() + "\" --manifest \"" +
            manifest.string() + "\" --output \"" + output.string() + "\"" + options;
#if defined(_WIN32)
        command = "\"" + command + "\"";
#endif
        return std::system(command.c_str());
    }

    bool matches_golden(const std::filesystem::path& path,
        const std::vector<uint8_t>& golden)
    {
        const std::vector<uint8_t> bytes = read_bytes(path);
        return bytes == golden && bytes.size() == 4928u &&
            athena_bake_content_id(bytes.data(), (uint32_t)bytes.size()) ==
                0xC45F0AC3u;
    }

    size_t read_callback(void* user_data, void* destination, uint32_t bytes)
    {
        io_state& io = *static_cast<io_state*>(user_data);
        if (bytes > io.size - io.cursor)
        {
            bytes = io.size - io.cursor;
        }
        std::memcpy(destination, io.bytes + io.cursor, bytes);
        io.cursor += bytes;
        ++io.read_calls;
        return bytes;
    }

    bool profile_is(const std::filesystem::path& path, uint16_t width,
        uint16_t height, uint16_t font_size)
    {
        ATHENA_ALIGNAS(64) uint8_t bytes[8192];
        std::ifstream stream(path, std::ios::binary | std::ios::ate);
        if (!stream)
        {
            return false;
        }
        const std::streamoff length = stream.tellg();
        if ((length <= 64) || (length > (std::streamoff)sizeof(bytes)))
        {
            return false;
        }
        stream.seekg(0);
        stream.read(reinterpret_cast<char*>(bytes), length);
        if (!stream)
        {
            return false;
        }
        io_state io = {bytes, (uint32_t)length, 0u, 0u};
        athena_package_reader_t reader;
        std::memset(&reader, 0, sizeof(reader));
        reader.memory = bytes + ATHENA_BINARY_HEADER_SIZE;
        reader.memory_size = (uint32_t)length - ATHENA_BINARY_HEADER_SIZE;
        reader.read_callback = read_callback;
        reader.user_data = &io;
        reader.runtime_flags = ATHENA_PACKAGE_RUNTIME_READ;
        athena_package_t package;
        athena_layout_image_t image;
        athena_layout_box_t root;
        athena_layout_box_t body;
        return athena_package_load(&reader, &package) == ATHENA_STATUS_SUCCESS &&
            package.read_calls == 2u && io.read_calls == 2u &&
            athena_layout_open(&package, 0, &image) == ATHENA_STATUS_SUCCESS &&
            image.profile.viewport_width == width &&
            image.profile.viewport_height == height &&
            image.profile.font_size == font_size && image.boxes.count == 6u &&
            athena_layout_box(&image, 0u, &root) &&
            athena_layout_box(&image, 1u, &body) &&
            root.width == (float)width && root.font_size == font_size &&
            body.width == (float)width * 0.5f && body.font_size == 16u;
    }

    bool invalid_input(const std::filesystem::path& baker,
        const std::filesystem::path& manifest, const std::filesystem::path& output,
        const std::string& options = " --layout")
    {
        std::error_code error;
        std::filesystem::remove(output, error);
        return !error && execute(baker, manifest, output, options) != 0 &&
            !std::filesystem::exists(output);
    }
}

int main(int argc, char** argv)
{
    if (argc != 7)
    {
        std::fprintf(stderr,
            "usage: athena_layout_bake_smoke <athena_bake> <layout-input> <golden> <invalid-input> <multi-document-manifest> <work-dir>\n");
        return 1;
    }
    const std::filesystem::path baker = argv[1];
    const std::filesystem::path input = argv[2];
    const std::vector<uint8_t> golden = read_bytes(argv[3]);
    const std::filesystem::path invalid = argv[4];
    const std::filesystem::path multi_document = argv[5];
    const std::filesystem::path work = argv[6];
    if (golden.size() != 4928u ||
        athena_bake_content_id(golden.data(), (uint32_t)golden.size()) !=
            0xC45F0AC3u)
    {
        return 1;
    }
    std::error_code error;
    std::filesystem::create_directories(work, error);
    if (error)
    {
        return 1;
    }
    if (execute(baker, input / "layout.athbake", work / "first.athb",
            " --layout") != 0 ||
        !matches_golden(work / "first.athb", golden) ||
        execute(baker, input / "layout.athbake", work / "second.athb",
            " --layout") != 0 ||
        !matches_golden(work / "second.athb", golden) ||
        execute(baker, input / "reverse.athbake", work / "reverse.athb",
            " --layout") != 0 ||
        !matches_golden(work / "reverse.athb", golden) ||
        execute(baker, input / "layout.athbake", work / "viewport.athb",
            " --viewport 320x240") != 0 ||
        !profile_is(work / "viewport.athb", 320u, 240u, 16u) ||
        execute(baker, input / "layout.athbake", work / "font.athb",
            " --font-size 20") != 0 ||
        !profile_is(work / "font.athb", 640u, 480u, 20u))
    {
        std::fprintf(stderr, "layout deterministic/profile check failed\n");
        return 1;
    }
    if (!invalid_input(baker, invalid / "invalid-value.athbake",
            work / "invalid-value.athb") ||
        !invalid_input(baker, invalid / "invalid-utf8.athbake",
            work / "invalid-utf8.athb") ||
        !invalid_input(baker, input / "layout.athbake", work / "bad-viewport.athb",
            " --viewport 640") ||
        !invalid_input(baker, input / "layout.athbake", work / "bad-font.athb",
            " --font-size 257") ||
        !invalid_input(baker, input / "layout.athbake", work / "stream-layout.athb",
            " --layout --semantic-stream") ||
        !invalid_input(baker, multi_document, work / "multi-layout.athb"))
    {
        std::fprintf(stderr, "layout invalid-input check failed\n");
        return 1;
    }
    std::printf("athena layout bake smoke: success\n");
    return 0;
}
