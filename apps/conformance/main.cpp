#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "athena.h"
#include "apps/common/navigation.hpp"
#include "apps/common/text.hpp"
#include "apps/conformance/visual.hpp"

#include <array>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

namespace
{
    using case_record = athena::apps::conformance_case_record;

    template <size_t Capacity>
    bool assign_trimmed(athena::apps::text<Capacity>& output,
        const char* source, size_t size)
    {
        if (!output.assign(source, size)) return false;
        output.trim();
        return true;
    }

    uint16_t split_record(char* line, athena_text_view_t* parts, uint16_t capacity)
    {
        uint16_t count = 0u;
        size_t begin = 0u;
        for (;;)
        {
            if (count >= capacity) return 0u;
            const char* separator = std::strchr(line + begin, '|');
            parts[count].data = line + begin;
            parts[count].size = separator != nullptr ?
                static_cast<uint32_t>(separator - (line + begin)) :
                static_cast<uint32_t>(std::strlen(line + begin));
            ++count;
            if (separator == nullptr) return count;
            begin = static_cast<size_t>(separator - line) + 1u;
        }
    }

    bool load_cases(const std::filesystem::path& root,
        std::vector<case_record>& cases, athena::apps::text<4096u>& error)
    {
        std::ifstream input(root / "tests/manifest.txt");
        if (!input)
        {
            (void)error.assign("cannot open tests/manifest.txt");
            return false;
        }

        athena::apps::text<4096u> line;
        size_t line_number = 0u;
        while (input.getline(line.data, 4096))
        {
            ++line_number;
            line.size = static_cast<uint16_t>(std::strlen(line.data));
            line.trim();
            if (line.empty() || line.data[0] == '#') continue;
            athena_text_view_t parts[5];
            if (split_record(line.data, parts, 5u) != 5u)
            {
                (void)error.append_format("invalid record at manifest line %u",
                    static_cast<unsigned int>(line_number));
                return false;
            }
            case_record record;
            if (!assign_trimmed(record.id, parts[0].data, parts[0].size) ||
                !assign_trimmed(record.target, parts[1].data, parts[1].size) ||
                !assign_trimmed(record.directory, parts[2].data, parts[2].size) ||
                !assign_trimmed(record.mode, parts[3].data, parts[3].size) ||
                !assign_trimmed(record.purpose, parts[4].data, parts[4].size))
            {
                (void)error.append_format("oversized field at manifest line %u",
                    static_cast<unsigned int>(line_number));
                return false;
            }
            if (record.id.size != 6u)
            {
                (void)error.append_format("invalid test ID at manifest line %u",
                    static_cast<unsigned int>(line_number));
                return false;
            }
            for (uint16_t index = 0u; index < 6u; ++index)
            {
                if (record.id.data[index] < '0' || record.id.data[index] > '9')
                {
                    (void)error.append_format("invalid test ID at manifest line %u",
                        static_cast<unsigned int>(line_number));
                    return false;
                }
            }
            bool duplicate = false;
            for (const case_record& existing : cases)
                duplicate = duplicate || existing.id.equal(record.id) ||
                    existing.target.equal(record.target);
            if (duplicate)
            {
                (void)error.append_format("duplicate test ID or target: %s", record.id.data);
                return false;
            }
            cases.push_back(record);
        }
        if (input.bad() || (input.fail() && !input.eof()))
        {
            (void)error.assign("manifest line exceeds 4095 bytes");
            return false;
        }
        if (cases.empty() || cases.size() > 65535u)
        {
            (void)error.assign("manifest must contain between 1 and 65535 cases");
            return false;
        }
        return true;
    }

    bool validate_cases(const std::filesystem::path& root,
        const std::vector<case_record>& cases, athena::apps::text<4096u>& error)
    {
        for (const case_record& record : cases)
        {
            const std::filesystem::path readme_path = root / "tests/cases" /
                record.directory.data / "README.md";
            std::ifstream readme(readme_path);
            if (!readme)
            {
                (void)error.append_format("cannot open README for case %s", record.id.data);
                return false;
            }
            const std::vector<uint8_t> contents((std::istreambuf_iterator<char>(readme)),
                std::istreambuf_iterator<char>());
            const std::array<const char*, 4u> required = {
                "What is tested", "Expected behavior", "Pass criteria", "Run"};
            for (const char* section : required)
            {
                if (!athena::apps::contains_bytes(contents, section))
                {
                    (void)error.append_format("case %s: missing section %s",
                        record.id.data, section);
                    return false;
                }
            }
        }
        return true;
    }

    void print_case(const case_record& record)
    {
        std::cout << record.id.data << " | " << record.target.data << " | "
                  << record.mode.data << " | " << record.purpose.data << '\n';
    }

    bool smoke_navigation(size_t count)
    {
        athena::apps::case_navigation navigation;
        navigation.reset(static_cast<std::uint16_t>(count));
        navigation.next();
        if (navigation.index() != 1u) return false;
        navigation.previous();
        if (navigation.index() != 0u) return false;
        navigation.previous();
        if (navigation.index() != count - 1u) return false;
        navigation.next();
        if (navigation.index() != 0u) return false;
        if (navigation.update(1, 1000u) != 1u || navigation.index() != 1u) return false;
        if (navigation.update(1, 1200u) != 0u) return false;
        if (navigation.update(1, 1350u) != 1u || navigation.index() != 2u) return false;
        if (navigation.update(1, 1530u) != 2u || navigation.index() != 4u) return false;
        navigation.update(0, 1600u);
        return navigation.update(-1, 2000u) == 1u && navigation.index() == 3u;
    }

    void print_help()
    {
        std::cout << "athena_conformance [--root PATH] [--list | --case ID | "
                     "--smoke] [--view athena|brave|diff] [--ppm PATH]\n"
                     "  --list       List ordered test cases (default)\n"
                     "  --case ID    Show one numbered case or the 000047 visual comparison\n"
                     "  --smoke      Validate manifest, rendering, native window and navigation\n"
                     "  --view       Select left visual view (with --case)\n"
                     "  --ppm        Export selected view instead of opening a window\n";
    }
}

int main(int argc, char** argv)
{
    std::filesystem::path root = ".";
    const char* mode = "--list";
    athena::apps::text<7u> case_id;
    std::filesystem::path ppm_path;
    athena::apps::visual_view view = athena::apps::visual_view::athena;
    bool view_selected = false;

    for (int index = 1; index < argc; ++index)
    {
        const char* argument = argv[index];
        if (std::strcmp(argument, "--root") == 0 && index + 1 < argc)
        {
            root = argv[++index];
        }
        else if (std::strcmp(argument, "--case") == 0 && index + 1 < argc)
        {
            mode = argument;
            if (!case_id.assign(argv[++index]))
            {
                std::cerr << "case ID must contain six digits\n";
                return 2;
            }
        }
        else if (std::strcmp(argument, "--view") == 0 && index + 1 < argc)
        {
            const char* selected = argv[++index];
            view_selected = true;
            if (std::strcmp(selected, "athena") == 0) view = athena::apps::visual_view::athena;
            else if (std::strcmp(selected, "brave") == 0) view = athena::apps::visual_view::brave;
            else if (std::strcmp(selected, "diff") == 0) view = athena::apps::visual_view::diff;
            else
            {
                std::cerr << "unknown visual view: " << selected << '\n';
                return 2;
            }
        }
        else if (std::strcmp(argument, "--ppm") == 0 && index + 1 < argc)
        {
            ppm_path = argv[++index];
        }
        else if (std::strcmp(argument, "--list") == 0 ||
            std::strcmp(argument, "--smoke") == 0 || std::strcmp(argument, "--help") == 0)
        {
            mode = argument;
        }
        else
        {
            std::cerr << "unknown or incomplete argument: " << argument << '\n';
            print_help();
            return 2;
        }
    }

    if (std::strcmp(mode, "--help") == 0)
    {
        print_help();
        return 0;
    }
    if (std::strcmp(mode, "--case") != 0 && (view_selected || !ppm_path.empty()))
    {
        std::cerr << "--view and --ppm require --case\n";
        return 2;
    }

    std::vector<case_record> cases;
    athena::apps::text<4096u> error;
    if (!load_cases(root, cases, error) || !validate_cases(root, cases, error))
    {
        std::cerr << "athena_conformance: " << error.data << '\n';
        return 1;
    }

    if (std::strcmp(mode, "--case") == 0)
    {
        size_t found = 0u;
        while (found < cases.size() && !cases[found].id.equal(case_id)) ++found;
        if (found == cases.size())
        {
            std::cerr << "case not found: " << case_id.data << '\n';
            return 1;
        }
        uint16_t numeric_id = 0u;
        for (uint16_t index = 0u; index < 6u; ++index)
            numeric_id = static_cast<uint16_t>(numeric_id * 10u + case_id.data[index] - '0');
        return athena::apps::run_visual(root, view, ppm_path, false,
            numeric_id, cases) ? 0 : 1;
    }

    if (std::strcmp(mode, "--smoke") == 0)
    {
        if (!smoke_navigation(cases.size()))
        {
            std::cerr << "navigation smoke failed\n";
            return 1;
        }
        size_t visual = 0u;
        while (visual < cases.size() && !cases[visual].id.equal("000047")) ++visual;
        if (visual == cases.size() || !athena::apps::run_visual(root,
                athena::apps::visual_view::athena, {}, true, 47u, cases) ||
            !athena::apps::run_visual(root, athena::apps::visual_view::athena,
                {}, true, 51u, cases) || !athena::apps::run_visual(root,
                athena::apps::visual_view::athena, {}, true, 62u, cases))
        {
            std::cerr << "visual smoke failed\n";
            return 1;
        }
        const athena_version_t version = athena_get_version();
        std::cout << "Athena " << version.major << '.' << version.minor << '.'
                  << version.patch << '\n'
                  << "conformance smoke: " << cases.size()
                  << " cases, README validation and held-key repeat: success\n";
        return 0;
    }

    for (const case_record& record : cases) print_case(record);
    return 0;
}
