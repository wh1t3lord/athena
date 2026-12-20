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

    bool rebuild(const std::filesystem::path& baker,
        const std::filesystem::path& manifest,
        const std::filesystem::path& output,
        const std::vector<uint8_t>& golden)
    {
        std::string command = "\"" + baker.string() + "\" --manifest \"" +
            manifest.string() + "\" --output \"" + output.string() + "\"";
#if defined(_WIN32)
        command = "\"" + command + "\"";
#endif
        if (std::system(command.c_str()) != 0)
        {
            return false;
        }
        const std::vector<uint8_t> rebuilt = read_bytes(output);
        if ((rebuilt.size() != 384u) || (rebuilt != golden))
        {
            return false;
        }
        return athena_bake_content_id(rebuilt.data(),
            (uint32_t)rebuilt.size()) == 0x0A6184C2u;
    }
}

int main(int argc, char** argv)
{
    if (argc != 5)
    {
        std::fprintf(stderr,
            "usage: athena_golden_rebuild_smoke <athena_bake> <golden> <manifest> <work-dir>\n");
        return 1;
    }
    const std::vector<uint8_t> golden = read_bytes(argv[2]);
    if ((golden.size() != 384u) ||
        (athena_bake_content_id(golden.data(), (uint32_t)golden.size()) !=
            0x0A6184C2u))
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
    if (!rebuild(argv[1], argv[3], work / "first.athb", golden) ||
        !rebuild(argv[1], argv[3], work / "second.athb", golden))
    {
        return 1;
    }
    std::printf("athena golden rebuild smoke: success\n");
    return 0;
}
