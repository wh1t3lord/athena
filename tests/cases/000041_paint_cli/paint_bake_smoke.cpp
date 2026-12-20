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
        return bytes == golden && bytes.size() == 5504u &&
            athena_bake_content_id(bytes.data(), (uint32_t)bytes.size()) ==
                0x79B5E5E0u;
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

    athena_status_t open_file(const std::filesystem::path& path, uint8_t* bytes,
        uint32_t capacity, athena_package_t* package, athena_paint_frame_t* frame)
    {
        std::ifstream stream(path, std::ios::binary | std::ios::ate);
        if (!stream)
        {
            return ATHENA_STATUS_IO_ERROR;
        }
        const std::streamoff length = stream.tellg();
        if ((length <= 64) || (length > (std::streamoff)capacity))
        {
            return ATHENA_STATUS_UNSUPPORTED_FORMAT;
        }
        stream.seekg(0);
        stream.read(reinterpret_cast<char*>(bytes), length);
        if (!stream)
        {
            return ATHENA_STATUS_IO_ERROR;
        }
        io_state io = {bytes, (uint32_t)length, 0u, 0u};
        athena_package_reader_t reader;
        std::memset(&reader, 0, sizeof(reader));
        reader.memory = bytes + ATHENA_BINARY_HEADER_SIZE;
        reader.memory_size = (uint32_t)length - ATHENA_BINARY_HEADER_SIZE;
        reader.read_callback = read_callback;
        reader.user_data = &io;
        reader.runtime_flags = ATHENA_PACKAGE_RUNTIME_READ;
        const athena_status_t status = athena_package_load(&reader, package);
        if (status != ATHENA_STATUS_SUCCESS)
        {
            return status;
        }
        if ((package->read_calls != 2u) || (io.read_calls != 2u))
        {
            return ATHENA_STATUS_IO_ERROR;
        }
        return athena_paint_open(package, 0, frame);
    }

    bool profile_is(const std::filesystem::path& path, uint16_t width,
        uint16_t height, uint16_t font_size)
    {
        ATHENA_ALIGNAS(64) uint8_t bytes[8192];
        athena_package_t package;
        athena_paint_frame_t frame;
        if (open_file(path, bytes, (uint32_t)sizeof(bytes), &package, &frame) !=
            ATHENA_STATUS_SUCCESS)
        {
            return false;
        }
        athena_layout_box_t root;
        athena_layout_box_t body;
        athena_paint_command_t command;
        return frame.layout.profile.viewport_width == width &&
            frame.layout.profile.viewport_height == height &&
            frame.layout.profile.font_size == font_size &&
            frame.commands.count == 15u && frame.batches.count == 7u &&
            frame.clips.count == 2u && athena_layout_box(&frame.layout, 0u, &root) &&
            athena_layout_box(&frame.layout, 1u, &body) &&
            athena_paint_command(&frame, 0u, &command) &&
            root.width == (float)width && root.font_size == font_size &&
            body.font_size == 16u && command.width == (float)(width - 16u);
    }

    bool invalid_input(const std::filesystem::path& baker,
        const std::filesystem::path& manifest, const std::filesystem::path& output,
        const std::string& options = " --paint")
    {
        std::error_code error;
        std::filesystem::remove(output, error);
        return !error && execute(baker, manifest, output, options) != 0 &&
            !std::filesystem::exists(output);
    }
}

int main(int argc, char** argv)
{
    if (argc != 6)
    {
        std::fprintf(stderr,
            "usage: athena_paint_bake_smoke <athena_bake> <paint-input> <golden> <invalid-input> <work-dir>\n");
        return 1;
    }
    const std::filesystem::path baker = argv[1];
    const std::filesystem::path input = argv[2];
    const std::vector<uint8_t> golden = read_bytes(argv[3]);
    const std::filesystem::path invalid = argv[4];
    const std::filesystem::path work = argv[5];
    if (golden.size() != 5504u ||
        athena_bake_content_id(golden.data(), (uint32_t)golden.size()) !=
            0x79B5E5E0u)
    {
        return 1;
    }
    std::error_code error;
    std::filesystem::create_directories(work, error);
    if (error)
    {
        return 1;
    }
    if (execute(baker, input / "paint.athbake", work / "first.athb",
            " --paint") != 0 ||
        !matches_golden(work / "first.athb", golden) ||
        execute(baker, input / "paint.athbake", work / "second.athb",
            " --paint") != 0 ||
        !matches_golden(work / "second.athb", golden) ||
        execute(baker, input / "reverse.athbake", work / "reverse.athb",
            " --paint") != 0 ||
        !matches_golden(work / "reverse.athb", golden) ||
        execute(baker, input / "paint.athbake", work / "profile.athb",
            " --paint --viewport 320x240 --font-size 20") != 0 ||
        !profile_is(work / "profile.athb", 320u, 240u, 20u))
    {
        std::fprintf(stderr, "paint deterministic/profile check failed\n");
        return 1;
    }
    {
        ATHENA_ALIGNAS(64) uint8_t bytes[8192];
        athena_package_t package;
        athena_paint_frame_t frame;
        if (execute(baker, input / "paint.athbake", work / "layout-only.athb",
                " --layout") != 0 ||
            open_file(work / "layout-only.athb", bytes, (uint32_t)sizeof(bytes),
                &package, &frame) != ATHENA_STATUS_UNSUPPORTED_FEATURE)
        {
            std::fprintf(stderr, "paint feature selection check failed\n");
            return 1;
        }
    }
    if (!invalid_input(baker, invalid / "missing-resource.athbake",
            work / "missing.athb") ||
        !invalid_input(baker, invalid / "invalid-url.athbake",
            work / "invalid-url.athb") ||
        !invalid_input(baker, invalid / "invalid-overflow.athbake",
            work / "invalid-overflow.athb") ||
        !invalid_input(baker, input / "paint.athbake", work / "stream-paint.athb",
            " --paint --semantic-stream"))
    {
        std::fprintf(stderr, "paint invalid-input check failed\n");
        return 1;
    }
    std::printf("athena paint bake smoke: success\n");
    return 0;
}
