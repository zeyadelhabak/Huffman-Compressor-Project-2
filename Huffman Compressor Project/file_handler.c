#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
#include "file_handler.h"

unsigned char* read_file(const char* name, size_t* n)
{
    FILE* f = fopen(name, "rb");

    if (!f)
        return NULL;

    // Get file size
    long len;

    if (fseek(f, 0, SEEK_END) != 0 ||
        (len = ftell(f)) < 0 ||
        (unsigned long)len > MAXFILE ||
        fseek(f, 0, SEEK_SET) != 0)
    {
        fclose(f);
        return NULL;
    }

    *n = (size_t)len;

    // Allocate memory for file data
    unsigned char* data = malloc(*n ? *n : 1);

    if (!data)
    {
        fclose(f);
        return NULL;
    }

    // Read the file in chunks
    size_t bufferSize = 65536;
    size_t pos = 0;

    while (pos < *n)
    {
        size_t chunk = *n - pos;

        if (chunk > bufferSize)
            chunk = bufferSize;

        size_t got = fread(data + pos, 1, chunk, f);

        if (got != chunk)
        {
            free(data);
            fclose(f);
            return NULL;
        }

        pos += got;
    }

    fclose(f);

    return data;
}

// Day 2. Only call this for a new file created by this program.
static int finish_file(FILE* f, const char* name, int ok)
{
    if (ferror(f))
        ok = 0;

    if (fclose(f) != 0)
        ok = 0;

    if (!ok)
        remove(name);

    return ok;
}

// Create the binary .com file without overwriting existing data.
int write_file(const char* name, const unsigned char* data, size_t size)
{
    FILE* f = fopen(name, "wbx");
    if (!f)
        return 0;

    int ok = (fwrite(data, 1, size, f) == size);
    return finish_file(f, name, ok);
}

// Write one code per observed byte in ascending byte order.
static int write_code_table(FILE* f, const Round* r,
    char codes[SYMBOLS][SYMBOLS])
{
    for (int i = 0; i < SYMBOLS; i++)
    {
        if (r->freq[i] > 0)
        {
            if (fprintf(f, "%d %s\n", i, codes[i]) < 0)
                return 0;
        }
    }
    return 1;
}

// Write the text .cod file in the Day 2 HUFFMAN_HEAP_3 format.
int save_meta(const char* name, const Round* r, int rounds,
    char codes[SYMBOLS][SYMBOLS])
{
    if (rounds != 0 && rounds != 1)
        return 0;

    FILE* f = fopen(name, "wx");
    if (!f)
        return 0;

    int ok = fprintf(f, "HUFFMAN_HEAP_3 %d %" PRIu64 " %lu\n",
        rounds, r->original, r->checksum) > 0;

    // A raw copy (zero rounds) has no compression record.
    if (ok && rounds == 1)
    {
        ok = fprintf(f, "%" PRIu64 " %" PRIu64 " %" PRIu64 " %lu\n",
            r->original, r->bits, r->packed, r->checksum) > 0;
    }

    // Keep all 256 counts, including zero frequencies.
    for (int i = 0; i < SYMBOLS && ok; i++)
    {
        char separator = (i == SYMBOLS - 1) ? '\n' : ' ';
        ok = fprintf(f, "%" PRIu64 "%c", r->freq[i], separator) > 0;
    }

    if (ok)
        ok = write_code_table(f, r, codes);

    return finish_file(f, name, ok);
}