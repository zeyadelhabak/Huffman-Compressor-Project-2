#define _CRT_SECURE_NO_WARNINGS

#include <stdio.h>
#include <stdlib.h>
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