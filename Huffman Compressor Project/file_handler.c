#include "huffman.h"


static int saveTable(const char *name)
{
    FILE *fp = fopen(name, "wbx");  
    if (!fp)
        return 0;
    fprintf(fp, "HUF4 %d\n", rounds);
    int tables = rounds ? rounds : 1;
    for (int i = 0; i < tables; i++) {
        Round *r = &steps[i];
        buildTree(r);
        int count = 0;
        for (int j = 0; j < SYMBOLS; j++)
            if (r->freq[j])
                count++;
        fprintf(fp, "%u %u %d\n", r->size, r->checksum, count);
        for (int j = 0; j < SYMBOLS; j++)
            if (r->freq[j])
                fprintf(fp, "%d %u %s\n", j, r->freq[j], codes[j]);
    }
    long bytes = ftell(fp);
    int error = ferror(fp);
    if (fclose(fp) != 0 || error || bytes < 0) {
        remove(name);
        return 0;
    }
    unsigned total = size + (unsigned)bytes;
    printf("Rounds: %d. Final data: %u bytes.\n", rounds, size);
    printf("Metadata: %ld bytes. Total: %u bytes.\n", bytes, total);
    if (steps[0].size)
        printf("Saving including metadata: %.2f%%\n", 100.0 - 100.0 * total / steps[0].size);
    return 1;
}

static int readRound(FILE *fp, Round *r)
{
    unsigned long long original, check, count;
    if (fscanf(fp, "%10llu %10llu %10llu", &original, &check, &count) != 3)
        return 0;
    if (original > LIMIT || check > UINT32_MAX || count > SYMBOLS)
        return 0;
    r->size = (unsigned)original;
    r->checksum = (unsigned)check;

    char saved[SYMBOLS][SYMBOLS];
    unsigned total = 0;
    memset(r->freq, 0, sizeof(r->freq));
    for (unsigned i = 0; i < count; i++) {
        unsigned long long byte, freq;
        if (fscanf(fp, "%10llu %10llu", &byte, &freq) != 2)
            return 0;
        if (byte >= SYMBOLS || r->freq[byte] || !freq || freq > original - total)
            return 0;
        if (fscanf(fp, " %255[01]", saved[byte]) != 1)
            return 0;
        r->freq[byte] = (unsigned)freq;
        total += (unsigned)freq;
    }
    if (total != original)
        return 0;
    buildTree(r);
    for (int i = 0; i < SYMBOLS; i++)
        if (r->freq[i] && strcmp(codes[i], saved[i]) != 0)
            return 0;
    return 1;
}

static int readOldTable(FILE *fp)
{
    unsigned long long expected, firstHash;
    if (fscanf(fp, "%10llu %10llu", &expected, &firstHash) != 2 ||
        expected > LIMIT || firstHash > UINT32_MAX)
        return 0;
    int tables = rounds ? rounds : 1;
    for (int i = 0; i < tables; i++) {
        Round *r = &steps[i];
        unsigned long long original = expected, bits = 0, packed = 0, check = firstHash;
        if (rounds && fscanf(fp, "%10llu %10llu %10llu %10llu",
                             &original, &bits, &packed, &check) != 4)
            return 0;
        if (original != expected || check > UINT32_MAX || (i == 0 && check != firstHash))
            return 0;
        r->size = (unsigned)original;
        r->checksum = (unsigned)check;
        for (int j = 0; j < SYMBOLS; j++) {
            unsigned long long freq;
            if (fscanf(fp, "%10llu", &freq) != 1 || freq > expected)
                return 0;
            expected -= freq;
            r->freq[j] = (unsigned)freq;
        }
        buildTree(r);
        if (expected || (rounds && (r->bits != bits || (bits + 7) / 8 != packed)))
            return 0;
        for (int j = 0; j < SYMBOLS; j++) {
            if (!r->freq[j])
                continue;
            int byte;
            char code[SYMBOLS];
            if (fscanf(fp, "%4d %255[01]", &byte, code) != 2 ||
                byte != j || strcmp(code, codes[j]) != 0)
                return 0;
        }
        expected = packed;
    }
    return 1;
}

static int loadTable(const char *name)
{
    FILE *fp = fopen(name, "rb");
    if (!fp)
        return 0;
    long length = -1;
    if (fseek(fp, 0, SEEK_END) == 0)
        length = ftell(fp);
    if (length < 1 || length > 1048576) {
        fclose(fp);
        return 0;
    }
    rewind(fp);
    char format[20], extra;
    int ok = fscanf(fp, "%19s %2d", format, &rounds) == 2;
    if (!ok || rounds < 0 || rounds > MAX_ROUNDS)
        ok = 0;
    else if (strcmp(format, "HUFFMAN_HEAP_3") == 0)
        ok = readOldTable(fp);
    else if (strcmp(format, "HUF4") == 0) {
        int tables = rounds ? rounds : 1;
        for (int i = 0; i < tables && ok; i++)
            ok = readRound(fp, &steps[i]);
    }
    else
        ok = 0;
    if (ok)
        ok = fscanf(fp, " %c", &extra) == EOF && !ferror(fp);
    fclose(fp);
    return ok;
}


unsigned chunk = 65536;

int readFile(const char *name)
{
    FILE *fp = fopen(name, "rb");
    if (!fp)
        return 0;
    long length = -1;
    if (fseek(fp, 0, SEEK_END) == 0)
        length = ftell(fp);
    if (length < 0 || length > (long)LIMIT) {
        fclose(fp);
        return 0;
    }
    rewind(fp);
    size = (unsigned)length;
    data = malloc(size + 1);
    unsigned done = 0;
    while (data && done < size) {
        unsigned n = size - done;
        if (n > chunk)
            n = chunk;
        if (fread(data + done, 1, n, fp) != n)
            break;
        done += n;
    }
    int ok = data && done == size && fgetc(fp) == EOF && !ferror(fp);
    fclose(fp);
    return ok;
}

static int writeFile(const char *name)
{
    FILE *fp = fopen(name, "wbx");
    if (!fp)
        return 0;
    size_t written = fwrite(data, 1, size, fp);
    if (fclose(fp) != 0 || written != size) {
        remove(name);
        return 0;
    }
    return 1;
}

int process(char mode, const char *input, const char *folder, int limit)
{
    char base[PATH_SIZE], target[PATH_SIZE], packed[PATH_SIZE], table[PATH_SIZE];
    size_t n = strlen(input);
    if (!n || n > PATH_SIZE - 5)
        return 0;
    strcpy(base, input);
#ifdef _WIN32
    if (mode == 'd' && n >= 4 && _stricmp(base + n - 4, ".com") == 0)
#else
    if (mode == 'd' && n >= 4 && strcmp(base + n - 4, ".com") == 0)
#endif
        base[n - 4] = '\0';


    const char *name = base;
    for (int i = 0; base[i]; i++)
        if (base[i] == '/' || base[i] == '\\')
            name = base + i + 1;

    if (!*name || !strcmp(name, ".") || !strcmp(name, ".."))
        return 0;
    strcpy(target, base);
    if (folder) {
        if (!*folder)
            return 0;
        char last = folder[strlen(folder) - 1];
        const char *sep = (last == '/' || last == '\\') ? "" : "/";
        int len = snprintf(target, PATH_SIZE, "%s%s%s", folder, sep, name);
        if (len < 0 || len > PATH_SIZE - 5)
            return 0;
    }

    const char *stem = mode == 'c' ? target : base;
    strcpy(packed, stem);
    strcat(packed, ".com");
    strcpy(table, stem);
    strcat(table, ".cod");

    if (mode == 'c') {
        if (!readFile(base) || !compress(limit) || !writeFile(packed))
            return 0;
        if (!saveTable(table)) {
            remove(packed);
            return 0;
        }
        return 1;
    }

    if (!loadTable(table) || !readFile(packed) || !decompress(rounds))
        return 0;
    if (rounds == 0) {
        Round raw;
        prepare(&raw);
        if (size != steps[0].size || raw.checksum != steps[0].checksum ||
            memcmp(raw.freq, steps[0].freq, sizeof(raw.freq)) != 0)
            return 0;
    }
    return writeFile(target);
}

