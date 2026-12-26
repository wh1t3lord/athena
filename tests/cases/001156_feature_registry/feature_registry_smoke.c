#if defined(_MSC_VER)
    #define _CRT_SECURE_NO_WARNINGS
#endif
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define REGISTRY_LINE_CAP 4096u
#define REGISTRY_PATH_CAP 2048u
#define REGISTRY_INPUT_CAP 65535u
#define REGISTRY_REQUIRED 0x3FFFu

typedef struct registry_case_t
{
    uint16_t present;
    char id[7];
    char key[192];
    char family[32];
    char feature[192];
    char status[96];
    char reason[160];
    char behavior[640];
    char reference[640];
    char profiles[640];
    char html[96];
    char css[96];
    char html_hash[11];
    char css_hash[11];
    char evidence[256];
    char evidence_case[96];
} registry_case_t;

static int copy_text(char* destination, size_t capacity, const char* source)
{
    size_t length = strlen(source);
    if (length >= capacity) return 0;
    memcpy(destination, source, length + 1u);
    return 1;
}

static int join_path(char* destination, size_t capacity, const char* root, const char* relative)
{
    size_t root_size = strlen(root);
    size_t relative_size = strlen(relative);
    int slash = root_size != 0u && root[root_size - 1u] != '/' && root[root_size - 1u] != '\\';
    if (root_size + relative_size + (size_t)slash + 1u > capacity) return 0;
    if (destination != root) memcpy(destination, root, root_size);
    if (slash) destination[root_size++] = '/';
    memcpy(destination + root_size, relative, relative_size + 1u);
    return 1;
}

static int relative_path(const char* path)
{
    if (path[0] == '\0' || path[0] == '/' || path[0] == '\\' ||
        (isalpha((unsigned char)path[0]) && path[1] == ':'))
        return 0;
    if (strstr(path, "..") != 0 || strchr(path, '\\') != 0) return 0;
    return strncmp(path, "input/", 6u) == 0 || strncmp(path, "golden/", 7u) == 0 ||
        strncmp(path, "evidence/", 9u) == 0;
}

static int parse_hex(const char* text, uint32_t* value)
{
    uint32_t result = 0u;
    unsigned int index;
    if (text[0] != '0' || text[1] != 'x' || strlen(text) != 10u) return 0;
    for (index = 2u; index < 10u; ++index)
    {
        unsigned int digit = (unsigned char)text[index];
        uint32_t nibble;
        if (digit >= '0' && digit <= '9') nibble = digit - '0';
        else if (digit >= 'A' && digit <= 'F') nibble = digit - 'A' + 10u;
        else return 0;
        result = (result << 4u) | nibble;
    }
    *value = result;
    return 1;
}

static int store_field(registry_case_t* item, uint16_t bit, char* destination,
    size_t capacity, const char* value)
{
    if ((item->present & bit) != 0u) return 0;
    if (!copy_text(destination, capacity, value)) return 0;
    item->present = (uint16_t)(item->present | bit);
    return 1;
}

static int parse_case_line(registry_case_t* item, const char* line)
{
    const char* equals = strchr(line, '=');
    size_t key_size;
    const char* value;
    if (equals == 0 || equals == line) return 0;
    key_size = (size_t)(equals - line);
    value = equals + 1;
#define REGISTRY_FIELD(name, bit, field) \
    if (key_size == sizeof(name) - 1u && memcmp(line, name, key_size) == 0) \
        return store_field(item, bit, item->field, sizeof(item->field), value)
    if (key_size == 6u && memcmp(line, "schema", 6u) == 0)
    {
        if ((item->present & 1u) != 0u || strcmp(value, "1") != 0) return 0;
        item->present |= 1u;
        return 1;
    }
    REGISTRY_FIELD("id", 0x0002u, id);
    REGISTRY_FIELD("key", 0x0004u, key);
    REGISTRY_FIELD("family", 0x0008u, family);
    REGISTRY_FIELD("feature", 0x0010u, feature);
    REGISTRY_FIELD("status", 0x0020u, status);
    REGISTRY_FIELD("reason", 0x0040u, reason);
    REGISTRY_FIELD("behavior", 0x0080u, behavior);
    REGISTRY_FIELD("reference", 0x0100u, reference);
    REGISTRY_FIELD("profiles", 0x0200u, profiles);
    REGISTRY_FIELD("html", 0x0400u, html);
    REGISTRY_FIELD("css", 0x0800u, css);
    REGISTRY_FIELD("html_fnv1a", 0x1000u, html_hash);
    REGISTRY_FIELD("css_fnv1a", 0x2000u, css_hash);
    REGISTRY_FIELD("evidence", 0x4000u, evidence);
    REGISTRY_FIELD("evidence_case", 0x8000u, evidence_case);
#undef REGISTRY_FIELD
    if (key_size == 6u && memcmp(line, "reason", 6u) == 0 && value[0] == '\0')
    {
        item->present |= 0x0040u;
        return 1;
    }
    if (key_size == 8u && memcmp(line, "evidence", 8u) == 0 && value[0] == '\0')
    {
        item->present |= 0x4000u;
        return 1;
    }
    return 0;
}

static int read_manifest(const char* path, registry_case_t* item)
{
    FILE* file = fopen(path, "rb");
    char line[REGISTRY_LINE_CAP];
    if (file == 0)
    {
        printf("cannot open feature manifest: %s\n", path);
        return 0;
    }
    memset(item, 0, sizeof(*item));
    while (fgets(line, (int)sizeof(line), file) != 0)
    {
        size_t length = strlen(line);
        int valid;
        if (length == 0u) continue;
        if (length + 1u == sizeof(line) && line[length - 1u] != '\n' && !feof(file))
        {
            fclose(file);
            return 0;
        }
        while (length != 0u && (line[length - 1u] == '\n' || line[length - 1u] == '\r'))
            line[--length] = '\0';
        if (length == 0u) continue;
        valid = parse_case_line(item, line);
        if (!valid)
        {
            printf("invalid feature manifest line: %s: %s\n", path, line);
            fclose(file);
            return 0;
        }
    }
    if (ferror(file) != 0)
    {
        fclose(file);
        return 0;
    }
    fclose(file);
    if ((item->present & REGISTRY_REQUIRED) != REGISTRY_REQUIRED)
    {
        printf("feature manifest required mask: %s: 0x%04X\n", path,
            (unsigned int)item->present);
        return 0;
    }
    return 1;
}

static uint32_t hash_stream(FILE* file, uint32_t* byte_count)
{
    uint32_t hash = 2166136261u;
    unsigned char bytes[1024];
    size_t count;
    uint32_t total = 0u;
    *byte_count = 0u;
    if (fseek(file, 0L, SEEK_SET) != 0) return 0u;
    while ((count = fread(bytes, 1u, sizeof(bytes), file)) != 0u)
    {
        size_t index;
        total += (uint32_t)count;
        if (total > REGISTRY_INPUT_CAP)
        {
            *byte_count = total;
            return 0u;
        }
        for (index = 0u; index < count; ++index)
            hash = (hash ^ bytes[index]) * 16777619u;
    }
    *byte_count = total;
    return hash;
}

static int hash_file(const char* path, uint32_t* hash, uint32_t* byte_count)
{
    FILE* file = fopen(path, "rb");
    if (file == 0) return 0;
    *hash = hash_stream(file, byte_count);
    if (*byte_count > REGISTRY_INPUT_CAP || ferror(file) != 0)
    {
        fclose(file);
        return 0;
    }
    fclose(file);
    return 1;
}

static int read_sections(const char* path, const char* id)
{
    const char* const headings[] = {
        "## What is tested", "## Expected behavior", "## Pass criteria", "## Run"
    };
    uint16_t found = 0u;
    unsigned int line_number = 0u;
    char line[REGISTRY_LINE_CAP];
    FILE* file = fopen(path, "rb");
    if (file == 0) return 0;
    while (fgets(line, (int)sizeof(line), file) != 0)
    {
        size_t index;
        size_t length = strlen(line);
        while (length != 0u && (line[length - 1u] == '\n' || line[length - 1u] == '\r'))
            line[--length] = '\0';
        ++line_number;
        if (line_number == 1u)
        {
            char prefix[16];
            prefix[0] = '#'; prefix[1] = ' ';
            memcpy(prefix + 2, id, 6u);
            prefix[8] = ' '; prefix[9] = '\0';
            if (strncmp(line, prefix, 9u) != 0)
            {
                fclose(file);
                return 0;
            }
        }
        for (index = 0u; index < 4u; ++index)
        {
            if (strcmp(line, headings[index]) == 0)
                found = (uint16_t)(found | (uint16_t)(1u << index));
        }
    }
    fclose(file);
    return found == 15u;
}

static int evidence_file(const char* directory, const char* evidence_case,
    const char* evidence)
{
    char path[REGISTRY_PATH_CAP];
    char base[REGISTRY_PATH_CAP];
    char line[REGISTRY_LINE_CAP];
    const char* slash = strrchr(directory, '/');
    const char* windows_slash = strrchr(directory, '\\');
    size_t base_size;
    size_t index;
    FILE* file;
    int pass = 0;
    if (windows_slash != 0 && (slash == 0 || windows_slash > slash)) slash = windows_slash;
    base_size = slash == 0 ? strlen(directory) : (size_t)(slash - directory);
    if (base_size >= sizeof(base)) return 0;
    memcpy(base, directory, base_size);
    base[base_size] = '\0';
    if (evidence_case[0] != '\0')
    {
        if (slash == 0 || strlen(evidence_case) < 8u || evidence_case[6] != '_') return 0;
        for (index = 0u; evidence_case[index] != '\0'; ++index)
        {
            const unsigned char value = (unsigned char)evidence_case[index];
            if ((index < 6u && !isdigit(value)) ||
                (index >= 7u && !isalnum(value) && value != '_')) return 0;
        }
        if (!join_path(base, sizeof(base), base, evidence_case)) return 0;
    }
    if (!relative_path(evidence) || !join_path(path, sizeof(path), base, evidence)) return 0;
    file = fopen(path, "rb");
    if (file == 0) return 0;
    while (fgets(line, (int)sizeof(line), file) != 0)
    {
        if (strstr(line, "status=PASS") != 0 || strstr(line, "\"status\": \"PASS\"") != 0 ||
            strstr(line, "different_pixels=0") != 0 || strstr(line, "\"different_pixels\": 0") != 0)
            pass = 1;
    }
    fclose(file);
    return pass;
}

static int validate_case(const char* directory, const char* expected_id,
    int verbose, unsigned int* status_kind)
{
    char path[REGISTRY_PATH_CAP];
    const char* name = strrchr(directory, '/');
    const char* windows_name = strrchr(directory, '\\');
    registry_case_t item;
    uint32_t expected;
    uint32_t actual;
    uint32_t bytes;
    if (windows_name != 0 && (name == 0 || windows_name > name)) name = windows_name;
    name = name == 0 ? directory : name + 1;
    if (strlen(name) < 7u || !join_path(path, sizeof(path), directory, "case.txt") ||
        !read_manifest(path, &item))
    {
        printf("registry metadata unreadable: %s\n", directory);
        return 0;
    }
    if (strcmp(item.id, expected_id) != 0 || strcmp(item.key, name) != 0 ||
        strncmp(item.key, item.id, 6u) != 0 || item.key[6] != '_')
    {
        printf("registry identity mismatch: %s\n", directory);
        return 0;
    }
    if (item.family[0] == '\0' || item.feature[0] == '\0' || item.behavior[0] == '\0' ||
        item.profiles[0] == '\0' || strncmp(item.reference, "https://", 8u) != 0 ||
        !relative_path(item.html) || !relative_path(item.css))
    {
        printf("registry required field mismatch: %s\n", directory);
        return 0;
    }
    if (!parse_hex(item.html_hash, &expected))
    {
        printf("registry HTML hash mismatch: %s\n", directory);
        return 0;
    }
    if (!join_path(path, sizeof(path), directory, item.html) || !hash_file(path, &actual, &bytes) ||
        actual != expected || bytes == 0u)
    {
        printf("registry HTML input mismatch: %s\n", directory);
        return 0;
    }
    if (!parse_hex(item.css_hash, &expected))
    {
        printf("registry CSS hash mismatch: %s\n", directory);
        return 0;
    }
    if (!join_path(path, sizeof(path), directory, item.css) || !hash_file(path, &actual, &bytes) ||
        actual != expected)
    {
        printf("registry CSS input mismatch: %s\n", directory);
        return 0;
    }
    if (!join_path(path, sizeof(path), directory, "README.md") || !read_sections(path, item.id))
    {
        printf("registry README mismatch: %s\n", directory);
        return 0;
    }
    if (strcmp(item.status, "IMPLEMENTING") == 0)
    {
        *status_kind = 0u;
    }
    else if (strcmp(item.status, "PASS") == 0)
    {
        *status_kind = 1u;
        if (!evidence_file(directory, item.evidence_case, item.evidence))
        {
            printf("registry PASS lacks evidence: %s\n", directory);
            return 0;
        }
    }
    else if (strcmp(item.status, "FAIL") == 0)
    {
        *status_kind = 3u;
    }
    else if (strncmp(item.status, "N/A:", 4u) == 0 && item.status[4] != '\0')
    {
        *status_kind = 2u;
        if (strcmp(item.reason, item.status + 4) != 0)
        {
            printf("registry N/A reason mismatch: %s\n", directory);
            return 0;
        }
    }
    else
    {
        printf("registry status mismatch: %s\n", directory);
        return 0;
    }
    if (verbose)
        printf("%s | %s | %s | metadata valid\n", item.id, item.feature, item.status);
    if (*status_kind == 3u)
    {
        printf("registry contains an explicit behavior FAIL: %s\n", directory);
        return 0;
    }
    return 1;
}

static int self_test(void)
{
    registry_case_t item;
    uint32_t value = 0u;
    uint32_t bytes = 0u;
    char long_root[REGISTRY_PATH_CAP + 16u];
    char joined[64];
    FILE* file;
    unsigned int checks = 0u;
    memset(&item, 0, sizeof(item));
    if (!parse_case_line(&item, "schema=1") || parse_case_line(&item, "schema=1") ||
        parse_case_line(&item, "unknown=value")) return 0;
    ++checks;
    if (!parse_hex("0x1840DDC5", &value) || value != 0x1840DDC5u ||
        parse_hex("1840DDC5", &value) || parse_hex("0x1840ddc5", &value)) return 0;
    ++checks;
    if (!relative_path("input/index.html") || relative_path("../secret") ||
        relative_path("C:/secret") || relative_path("input/../secret")) return 0;
    ++checks;
    memset(long_root, 'a', sizeof(long_root));
    long_root[sizeof(long_root) - 1u] = '\0';
    if (join_path(joined, sizeof(joined), long_root, "case.txt") ||
        !join_path(joined, sizeof(joined), "tests", "case.txt")) return 0;
    ++checks;
    file = tmpfile();
    if (file == 0) return 0;
    if (fwrite("a", 1u, 1u, file) != 1u)
    {
        fclose(file);
        return 0;
    }
    value = hash_stream(file, &bytes);
    fclose(file);
    if (value != 0xE40C292Cu || bytes != 1u) return 0;
    ++checks;
    printf("feature registry self-test: %u bounded parser/hash/path checks: success\n", checks);
    return 1;
}

static int run_all(const char* root, const char* registry)
{
    char path[REGISTRY_PATH_CAP];
    char directory[REGISTRY_PATH_CAP];
    char line[REGISTRY_LINE_CAP];
    FILE* file;
    unsigned int total = 0u;
    unsigned int implementing = 0u;
    unsigned int evidence = 0u;
    unsigned int excluded = 0u;
    if (!join_path(path, sizeof(path), root, registry))
    {
        printf("feature registry path exceeds capacity\n");
        return 0;
    }
    file = fopen(path, "rb");
    if (file == 0)
    {
        printf("feature registry cannot open: %s\n", path);
        return 0;
    }
    while (fgets(line, (int)sizeof(line), file) != 0)
    {
        char* fields[6];
        unsigned int count = 0u;
        char* token;
        unsigned int kind = 0u;
        size_t length = strlen(line);
        while (length != 0u && (line[length - 1u] == '\n' || line[length - 1u] == '\r'))
            line[--length] = '\0';
        if (length == 0u || line[0] == '#') continue;
        token = strtok(line, "|");
        while (token != 0 && count < 7u)
        {
            if (count < 6u) fields[count] = token;
            ++count;
            token = strtok(0, "|");
        }
        if (count != 6u || total == 65535u)
        {
            printf("feature registry malformed row or capacity: %s\n", line);
            fclose(file);
            return 0;
        }
        if (!join_path(directory, sizeof(directory), root, "cases") ||
            !join_path(directory, sizeof(directory), directory, fields[2]))
        {
            printf("feature registry case path exceeds capacity\n");
            fclose(file);
            return 0;
        }
        if (!validate_case(directory, fields[1], 0, &kind))
        {
            fclose(file);
            return 0;
        }
        ++total;
        if (kind == 0u) ++implementing;
        else if (kind == 1u) ++evidence;
        else if (kind == 2u) ++excluded;
    }
    fclose(file);
    printf("feature registry: %u cases; %u implementing, %u PASS with evidence, %u N/A: metadata PASS\n",
        total, implementing, evidence, excluded);
    printf("feature registry: metadata checks are not full HTML/CSS/RML conformance claims\n");
    return total != 0u;
}

int main(int argc, char** argv)
{
    unsigned int kind = 0u;
    if (argc == 2 && strcmp(argv[1], "--self-test") == 0)
        return self_test() ? 0 : 2;
    if (argc == 3 && strcmp(argv[1], "--case") == 0)
    {
        const char* name = strrchr(argv[2], '/');
        const char* windows_name = strrchr(argv[2], '\\');
        char id[7];
        if (windows_name != 0 && (name == 0 || windows_name > name)) name = windows_name;
        name = name == 0 ? argv[2] : name + 1;
        if (strlen(name) < 7u) return 2;
        memcpy(id, name, 6u);
        id[6] = '\0';
        return validate_case(argv[2], id, 1, &kind) ? 0 : 2;
    }
    if (argc == 4 && strcmp(argv[1], "--all") == 0)
        return run_all(argv[2], argv[3]) ? 0 : 2;
    printf("usage: athena_feature_registry_smoke --case DIRECTORY | --all ROOT REGISTRY | --self-test\n");
    return 1;
}
