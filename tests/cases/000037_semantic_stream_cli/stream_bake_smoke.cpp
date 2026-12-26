#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "athena.h"
#include "../../support/path_test.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <vector>

namespace
{
    std::vector<uint8_t> read_bytes(const std::filesystem::path& path)
    {
        std::ifstream stream(path, std::ios::binary);
        return std::vector<uint8_t>(std::istreambuf_iterator<char>(stream),
            std::istreambuf_iterator<char>());
    }

    int execute(const std::filesystem::path& baker,
        const std::filesystem::path& manifest,
        const std::filesystem::path& output, bool stream, uint32_t chunk_bytes)
    {
        char options[96] = {};
        if (stream)
        {
            std::snprintf(options, sizeof(options),
                "--semantic-stream --chunk-bytes %u", (unsigned int)chunk_bytes);
        }
        return athena_test_paths::invoke(baker, manifest, output,
            stream ? options : "--semantic");
    }

    bool same_file(const std::filesystem::path& left,
        const std::filesystem::path& right)
    {
        return read_bytes(left) == read_bytes(right);
    }

    bool remove_output(const std::filesystem::path& output)
    {
        std::error_code error;
        std::filesystem::remove(output, error);
        if (error)
        {
            return false;
        }
        std::filesystem::path sidecar = output;
        sidecar += ".chunks";
        std::filesystem::remove(sidecar, error);
        return !error;
    }
}

int main(int argc, char** argv)
{
    if (argc != 6)
    {
        std::fprintf(stderr,
            "usage: athena_stream_bake_smoke <baker> <input-dir> <stream-golden> <inline-golden> <work-dir>\n");
        return 1;
    }
    const std::filesystem::path baker = argv[1];
    const std::filesystem::path input = argv[2];
    const std::filesystem::path golden = argv[3];
    const std::filesystem::path inline_golden = argv[4];
    const std::filesystem::path work = argv[5];
    if (read_bytes(golden).size() != 1024u ||
        read_bytes(athena_test_paths::suffix(golden, ".chunks")).size() != 1886u ||
        read_bytes(inline_golden).size() != 2624u)
    {
        return 1;
    }
    std::error_code error;
    std::filesystem::create_directories(work, error);
    if (error)
    {
        return 1;
    }
    const std::filesystem::path first = work / "first.athb";
    const std::filesystem::path second = work / "second.athb";
    const std::filesystem::path reverse = work / "reverse.athb";
    if (execute(baker, input / "semantic.athbake", first, true, 256u) != 0 ||
        !same_file(first, golden) || !same_file(athena_test_paths::suffix(first, ".chunks"),
            athena_test_paths::suffix(golden, ".chunks")) ||
        execute(baker, input / "semantic.athbake", second, true, 256u) != 0 ||
        !same_file(second, golden) || !same_file(athena_test_paths::suffix(second, ".chunks"),
            athena_test_paths::suffix(golden, ".chunks")) ||
        execute(baker, input / "reverse.athbake", reverse, true, 256u) != 0 ||
        !same_file(reverse, golden) || !same_file(athena_test_paths::suffix(reverse, ".chunks"),
            athena_test_paths::suffix(golden, ".chunks")))
    {
        return 1;
    }

    const std::filesystem::path small_a = work / "small-a.athb";
    const std::filesystem::path small_b = work / "small-b.athb";
    if (execute(baker, input / "semantic.athbake", small_a, true, 128u) != 0 ||
        execute(baker, input / "semantic.athbake", small_b, true, 128u) != 0 ||
        !same_file(small_a, small_b) ||
        !same_file(athena_test_paths::suffix(small_a, ".chunks"),
            athena_test_paths::suffix(small_b, ".chunks")))
    {
        return 1;
    }

    if (execute(baker, input / "semantic.athbake", first, false, 0u) != 0 ||
        !same_file(first, inline_golden) ||
        std::filesystem::exists(athena_test_paths::suffix(first, ".chunks")))
    {
        return 1;
    }

    const char* invalid_sizes[] = {"0", "65536", "1"};
    for (const char* size : invalid_sizes)
    {
        const std::filesystem::path output = work / "invalid.athb";
        if (!remove_output(output))
        {
            return 1;
        }
        const uint32_t value = (uint32_t)std::strtoul(size, 0, 10);
        if ((execute(baker, input / "semantic.athbake", output, true, value) == 0) ||
            std::filesystem::exists(output) ||
            std::filesystem::exists(athena_test_paths::suffix(output, ".chunks")))
        {
            std::fprintf(stderr, "stream chunk-size check failed: %s\n", size);
            return 1;
        }
    }
    std::printf("athena semantic stream bake smoke: success\n");
    return 0;
}
