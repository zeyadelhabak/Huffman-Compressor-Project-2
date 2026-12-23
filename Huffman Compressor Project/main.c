4#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
#include "file_handler.h"
#include "huffman.h"
#include <string.h>

static unsigned long hash(const unsigned char* data, size_t size)
{
    uint32_t h = 2166136261u;

    for (size_t i = 0; i < size; i++)
    {
        h ^= data[i];
        h *= 16777619u;
    }

    return (unsigned long)h;
}

static void print_table(
    const Round* r,
    char codes[SYMBOLS][SYMBOLS])
{
    printf("File size: %" PRIu64 " bytes\n", r->original);

    puts("\nFrequency Table:");
    puts("Byte  Frequency  Code");

    for (int i = 0; i < SYMBOLS; i++)
    {
        if (r->freq[i] > 0)
        {
            printf("%4d  %9" PRIu64 "  %s\n",
                i,
                r->freq[i],
                codes[i]);
        }
    }

    printf("Huffman bits: %" PRIu64 "\n", r->bits);
}

static int prepare_round(
    const unsigned char* data,
    size_t size,
    Round* r,
    char codes[SYMBOLS][SYMBOLS])
{
    TreeArena arena;

    MinHeap heap;

    char path[SYMBOLS];

    r->original = size;

    r->checksum = hash(data, size);

    buildFrequencyTable(data, size, r->freq);

    buildHeapFromFreq(r->freq, &heap, &arena);

    HuffmanNode* root =
        buildHuffmanTree(&heap, &arena);

    if (size > 0 && (!root || root->freq != size))
    {
        return 0;
    }

    generateHuffmanCodes(root, path, 0, codes);
    r->bits = 0;

    for (int i = 0; i < SYMBOLS; i++)
    {
        if (r->freq[i] && !codes[i][0])
        {
            return 0;
        }

        r->bits += r->freq[i] * strlen(codes[i]);
    }

    r->packed = (r->bits + 7) / 8;

    return 1;
}

static unsigned char* encode(
    const unsigned char* data,
    size_t size,
    char codes[SYMBOLS][SYMBOLS],
    size_t packedSize)
{
    unsigned char* out = malloc(packedSize);

    if (!out)
    {
        return NULL;
    }

    size_t pos = 0;

    unsigned buffer = 0;

    unsigned used = 0;


    for (size_t i = 0; i < size; i++)
    {
        const char* code = codes[data[i]];

        for (size_t j = 0; code[j] != '\0'; j++)
        {
            buffer = (buffer << 1) |
                (unsigned)(code[j] - '0');

            used++;

            if (used == 8)
            {
                out[pos++] = (unsigned char)buffer;

                buffer = 0;

                used = 0;
            }
        }
    }

    if (used)
    {
        out[pos++] =
            (unsigned char)(buffer << (8 - used));
    }

    if (pos != packedSize)
    {
        free(out);

        return NULL;
    }

    return out;
}

static int compress_file(
    const char* name,
    const unsigned char* data,
    size_t size,
    const Round* r,
    char codes[SYMBOLS][SYMBOLS])
{
    char packedName[4096];

    char metaName[4096];

    if (strlen(name) > sizeof(packedName) - 5)
    {
        fprintf(stderr, "Input path too long.\n");

        return 1;
    }

    snprintf(
        packedName,
        sizeof(packedName),
        "%s.com",
        name
    );

    snprintf(
        metaName,
        sizeof(metaName),
        "%s.cod",
        name
    );

    int rounds = (r->packed < size) ? 1 : 0;

    unsigned char* packed = NULL;

    if (rounds == 1)
    {
        packed = encode(
            data,
            size,
            codes,
            (size_t)r->packed
        );

        if (!packed)
        {
            fprintf(stderr, "Encoding failed.\n");

            return 1;
        }
    }

    size_t outputSize =
        rounds ? (size_t)r->packed : size;

    int ok = write_file(
        packedName,
        rounds ? packed : data,
        outputSize
    );

    free(packed);

    if (!ok)
    {
        fprintf(
            stderr,
            "Cannot create %s. Check existing outputs.\n",
            packedName
        );

        return 1;
    }

    if (!save_meta(metaName, r, rounds, codes))
    {
        if (remove(packedName) != 0)
        {
            fprintf(
                stderr,
                "Could not remove %s.\n",
                packedName
            );
        }

        fprintf(
            stderr,
            "Cannot create %s. Check existing outputs.\n",
            metaName
        );

        return 1;
    }

    printf(
        "Packed payload: %zu bytes\n",
        outputSize
    );

    printf(
        "Successful rounds: %d\n",
        rounds
    );

    if (rounds == 0)
    {
        puts("Raw storage fallback (no size reduction).");
    }

    printf("Packed file: %s\n", packedName);

    printf("Metadata: %s\n", metaName);

    return 0;
}

int main(int argc, char* argv[])
{
    int preview = (argc == 1);

    if (!preview &&
        (argc != 3 ||
            strcmp(argv[1], "-c") != 0 ||
            !argv[2][0]))
    {
        fprintf(
            stderr,
            "Usage: Application.exe -c inputfile\n"
        );

        return 2;
    }

    const char* input =
        preview ? "Sample.txt" : argv[2];

    size_t fileSize;

    unsigned char* data =
        read_file(input, &fileSize);

    if (!data)
    {
        fprintf(
            stderr,
            "Error reading %s (64 MiB limit).\n",
            input
        );

        return 1;
    }

    printf("File opened successfully\n");
    Round r;
    char codes[SYMBOLS][SYMBOLS] = { 0 };
    if (!prepare_round(
        data,
        fileSize,
        &r,
        codes))
    {
        free(data);

        fprintf(
            stderr,
            "Could not generate Huffman codes.\n"
        );

        return 1;
    }

    print_table(&r, codes);

    int status = 0;

    if (preview)
    {
        puts(
            "Preview only. Use -c Sample.txt "
            "to write both files."
        );
    }
    else
    {
        status = compress_file(
            input,
            data,
            fileSize,
            &r,
            codes
        );
    }
    free(data);

    return status;
}