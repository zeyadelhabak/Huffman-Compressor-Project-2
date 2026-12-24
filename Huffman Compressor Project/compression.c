#include "huffman.h"

// 3. The program handles one input at a time.
unsigned char *data;
unsigned size;
Round steps[MAX_ROUNDS];
int rounds;

unsigned checksum(void)
{
    uint32_t value = 2166136261u;
    for (unsigned i = 0; i < size; i++) {
        value ^= data[i];
        value *= 16777619u;
    }
    return value;
}

void prepare(Round *r)
{
    r->size = size;
    r->checksum = checksum();
    memset(r->freq, 0, sizeof(r->freq));
    for (unsigned i = 0; i < size; i++)
        r->freq[data[i]]++;
    buildTree(r);
}

void preview(void)
{
    Round r;
    prepare(&r);
    puts("Byte  Frequency  Code");
    for (int i = 0; i < SYMBOLS; i++)
        if (r.freq[i])
            printf("%4d  %9u  %s\n", i, r.freq[i], codes[i]);
    printf("Original: %u bytes\nHuffman bits: %u\n", size, r.bits);
    printf("Packed data: %u bytes before metadata\n", (r.bits + 7) / 8);
}

// 4. Compress one round, then try the next one.
int compress(int limit)
{
    if (rounds == limit)
        return 1;
    Round *r = &steps[rounds];
    prepare(r);
    if (rounds == 0)
        printf("Original: %u bytes\nHuffman bits: %u\n", size, r->bits);
    unsigned packed = (r->bits + 7) / 8;
    if (packed >= size)
        return 1;

    // calloc makes every bit zero. We only set the ones.
    unsigned char *out = calloc(packed, 1);
    if (!out)
        return 0;
    unsigned bit = 0;
    for (unsigned i = 0; i < size; i++) {
        const char *code = codes[data[i]];
        for (int j = 0; code[j]; j++) {
            if (code[j] == '1')
                out[bit / 8] |= (unsigned char)(1u << (7 - bit % 8));
            bit++;
        }
    }

    free(data);
    data = out;
    size = packed;
    rounds++;
    printf("Round %d: %u bytes\n", rounds, size);
    return compress(limit);
}

// 5. Read exactly the valid bits and undo the last round first.
int decompress(int remaining)
{
    if (remaining == 0)
        return 1;
    Round *r = &steps[remaining - 1];
    int root = buildTree(r);
    if (root < 0 || size >= r->size || size != (r->bits + 7) / 8)
        return 0;
    unsigned padding = size * 8 - r->bits;
    if (data[size - 1] & ((1u << padding) - 1))
        return 0;

    unsigned char *out = malloc(r->size);
    if (!out)
        return 0;
    unsigned written = 0, i;
    int node = root;
    for (i = 0; i < r->bits; i++) {
        int bit = (data[i / 8] >> (7 - i % 8)) & 1;
        if (tree[root].byte == -1)
            node = bit ? tree[node].right : tree[node].left;
        else if (bit != 0)
            break;

        if (tree[node].byte != -1) {
            if (written == r->size)
                break;
            out[written++] = (unsigned char)tree[node].byte;
            node = root;
        }
    }
    free(data);
    data = out;
    size = written;
    if (i != r->bits || node != root || size != r->size || checksum() != r->checksum)
        return 0;
    return decompress(remaining - 1);
}

