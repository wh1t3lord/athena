#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#define ATHENA_BAKER_ENABLED 1
#include "athena.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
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
        const std::filesystem::path& output)
    {
        std::string command = "\"" + baker.string() + "\" --manifest \"" +
            manifest.string() + "\" --output \"" + output.string() + "\" --semantic";
#if defined(_WIN32)
        command = "\"" + command + "\"";
#endif
        return std::system(command.c_str());
    }

    bool matches_golden(const std::filesystem::path& path,
        const std::vector<uint8_t>& golden)
    {
        const std::vector<uint8_t> bytes = read_bytes(path);
        return bytes == golden && bytes.size() == 2624u &&
            athena_bake_content_id(bytes.data(), (uint32_t)bytes.size()) ==
                0x9AD323B7u;
    }
}

int main(int argc, char** argv)
{
    if (argc != 5)
    {
        std::fprintf(stderr,
            "usage: athena_semantic_bake_smoke <athena_bake> <input-dir> <golden> <work-dir>\n");
        return 1;
    }
    const std::filesystem::path baker = argv[1];
    const std::filesystem::path input = argv[2];
    const std::vector<uint8_t> golden = read_bytes(argv[3]);
    if ((golden.size() != 2624u) ||
        (athena_bake_content_id(golden.data(), (uint32_t)golden.size()) !=
            0x9AD323B7u))
    {
        return 1;
    }
    std::error_code error;
    std::filesystem::create_directories(argv[4], error);
    if (error)
    {
        return 1;
    }
    const std::filesystem::path work = argv[4];
    if (execute(baker, input / "semantic.athbake", work / "first.athb") != 0 ||
        !matches_golden(work / "first.athb", golden) ||
        execute(baker, input / "semantic.athbake", work / "second.athb") != 0 ||
        !matches_golden(work / "second.athb", golden) ||
        execute(baker, input / "reverse.athbake", work / "reverse.athb") != 0 ||
        !matches_golden(work / "reverse.athb", golden))
    {
        return 1;
    }

    const char* invalid[] = {
        "html-error.athbake",
        "duplicate-error.athbake",
        "selector-error.athbake",
        "value-error.athbake",
        "nesting-error.athbake"
    };
    for (const char* name : invalid)
    {
        const std::filesystem::path output = work / "invalid.athb";
        std::filesystem::remove(output, error);
        if (error || execute(baker, input / name, output) == 0 ||
            std::filesystem::exists(output))
        {
            std::fprintf(stderr, "semantic invalid-input check failed: %s\n", name);
            return 1;
        }
    }
    std::printf("athena semantic bake smoke: success\n");
    return 0;
}
