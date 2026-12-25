#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include "athena.h"
#include "apps/common/navigation.hpp"
#include "apps/conformance/visual.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

namespace
{
    struct case_record
    {
        std::string id;
        std::string target;
        std::string directory;
        std::string mode;
        std::string purpose;
    };

    std::string trim(std::string value)
    {
        const std::string whitespace = " \t\r\n";
        const std::size_t first = value.find_first_not_of(whitespace);
        if (first == std::string::npos)
        {
            return {};
        }
        const std::size_t last = value.find_last_not_of(whitespace);
        return value.substr(first, last - first + 1u);
    }

    std::vector<std::string> split(const std::string& line)
    {
        std::vector<std::string> parts;
        std::size_t begin = 0u;
        for (;;)
        {
            const std::size_t separator = line.find('|', begin);
            parts.push_back(line.substr(
                begin, separator == std::string::npos
                           ? std::string::npos
                           : separator - begin));
            if (separator == std::string::npos)
            {
                break;
            }
            begin = separator + 1u;
        }
        return parts;
    }

    bool load_cases(const std::string& root,
                    std::vector<case_record>& cases,
                    std::string& error)
    {
        const std::string manifest_path = root + "/tests/manifest.txt";
        std::ifstream input(manifest_path);
        if (!input)
        {
            error = "cannot open " + manifest_path;
            return false;
        }

        std::string line;
        std::size_t line_number = 0u;
        while (std::getline(input, line))
        {
            ++line_number;
            line = trim(line);
            if (line.empty() || line.front() == '#')
            {
                continue;
            }
            const std::vector<std::string> parts = split(line);
            if (parts.size() != 5u)
            {
                error = "invalid record at manifest line " +
                        std::to_string(line_number);
                return false;
            }
            case_record record;
            record.id = trim(parts[0]);
            record.target = trim(parts[1]);
            record.directory = trim(parts[2]);
            record.mode = trim(parts[3]);
            record.purpose = trim(parts[4]);
            if ((record.id.size() != 6u) ||
                !std::all_of(record.id.begin(), record.id.end(), [](char c) {
                    return c >= '0' && c <= '9';
                }))
            {
                error = "invalid test ID at manifest line " +
                        std::to_string(line_number);
                return false;
            }
            const auto duplicate = std::find_if(
                cases.begin(), cases.end(), [&](const case_record& existing) {
                    return existing.id == record.id ||
                           existing.target == record.target;
                });
            if (duplicate != cases.end())
            {
                error = "duplicate test ID or target: " + record.id;
                return false;
            }
            cases.push_back(record);
        }
        if (cases.empty() || cases.size() > 65535u)
        {
            error = "manifest must contain between 1 and 65535 cases";
            return false;
        }
        return true;
    }

    bool validate_cases(const std::string& root,
                        const std::vector<case_record>& cases,
                        std::string& error)
    {
        for (const case_record& record : cases)
        {
            const std::string readme_path = root + "/tests/cases/" +
                                            record.directory + "/README.md";
            std::ifstream readme(readme_path);
            if (!readme)
            {
                error = "cannot open " + readme_path;
                return false;
            }
            const std::string contents(
                (std::istreambuf_iterator<char>(readme)),
                std::istreambuf_iterator<char>());
            const std::array<const char*, 4u> required = {
                "What is tested",
                "Expected behavior",
                "Pass criteria",
                "Run"};
            for (const char* section : required)
            {
                if (contents.find(section) == std::string::npos)
                {
                    error = readme_path + ": missing section " + section;
                    return false;
                }
            }
        }
        return true;
    }

    void print_case(const case_record& record)
    {
        std::cout << record.id << " | " << record.target << " | "
                  << record.mode << " | " << record.purpose << '\n';
    }

    bool smoke_navigation(std::size_t count)
    {
        athena::apps::case_navigation navigation;
        navigation.reset(static_cast<std::uint16_t>(count));
        navigation.next();
        if (navigation.index() != 1u)
        {
            return false;
        }
        navigation.previous();
        if (navigation.index() != 0u)
        {
            return false;
        }
        navigation.previous();
        if (navigation.index() != count - 1u)
        {
            return false;
        }
        navigation.next();
        if (navigation.index() != 0u)
        {
            return false;
        }
        if (navigation.update(1, 1000u) != 1u || navigation.index() != 1u)
        {
            return false;
        }
        if (navigation.update(1, 1200u) != 0u)
        {
            return false;
        }
        if (navigation.update(1, 1350u) != 1u || navigation.index() != 2u)
        {
            return false;
        }
        if (navigation.update(1, 1530u) != 2u || navigation.index() != 4u)
        {
            return false;
        }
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
    std::string root = ".";
    std::string mode = "--list";
    std::string case_id;
    std::string ppm_path;
    athena::apps::visual_view view = athena::apps::visual_view::athena;
    bool view_selected = false;

    for (int index = 1; index < argc; ++index)
    {
        const std::string argument = argv[index];
        if (argument == "--root" && index + 1 < argc)
        {
            root = argv[++index];
        }
        else if (argument == "--case" && index + 1 < argc)
        {
            mode = argument;
            case_id = argv[++index];
        }
        else if (argument == "--view" && index + 1 < argc)
        {
            const std::string selected = argv[++index];
            view_selected = true;
            if (selected == "athena") view = athena::apps::visual_view::athena;
            else if (selected == "brave") view = athena::apps::visual_view::brave;
            else if (selected == "diff") view = athena::apps::visual_view::diff;
            else
            {
                std::cerr << "unknown visual view: " << selected << '\n';
                return 2;
            }
        }
        else if (argument == "--ppm" && index + 1 < argc)
        {
            ppm_path = argv[++index];
        }
        else if (argument == "--list" || argument == "--smoke" ||
                 argument == "--help")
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

    if (mode == "--help")
    {
        print_help();
        return 0;
    }
    if ((mode != "--case") && (view_selected || !ppm_path.empty()))
    {
        std::cerr << "--view and --ppm require --case 000047\n";
        return 2;
    }

    std::vector<case_record> cases;
    std::string error;
    if (!load_cases(root, cases, error) ||
        !validate_cases(root, cases, error))
    {
        std::cerr << "athena_conformance: " << error << '\n';
        return 1;
    }

    if (mode == "--case")
    {
        const auto found = std::find_if(
            cases.begin(), cases.end(), [&](const case_record& record) {
                return record.id == case_id;
            });
        if (found == cases.end())
        {
            std::cerr << "case not found: " << case_id << '\n';
            return 1;
        }
        if ((case_id >= "000047") && (case_id <= "000058"))
        {
            return athena::apps::run_visual(root, view, ppm_path, false,
                (uint16_t)std::stoul(case_id), (uint16_t)cases.size()) ? 0 : 1;
        }
        print_case(*found);
        return 0;
    }

    if (mode == "--smoke")
    {
        if (!smoke_navigation(cases.size()))
        {
            std::cerr << "navigation smoke failed\n";
            return 1;
        }
        const auto visual = std::find_if(cases.begin(), cases.end(),
            [](const case_record& record) { return record.id == "000047"; });
        if (visual == cases.end() || !athena::apps::run_visual(root,
                athena::apps::visual_view::athena, {}, true, 47u,
                (uint16_t)cases.size()) || !athena::apps::run_visual(root,
                athena::apps::visual_view::athena, {}, true, 51u,
                (uint16_t)cases.size()))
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

    for (const case_record& record : cases)
    {
        print_case(record);
    }
    return 0;
}
