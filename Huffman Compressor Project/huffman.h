#ifndef HUFFMAN_H
#define HUFFMAN_H
// Huffman compressor. Start with main(), then follow compress() or decompress().
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define SYMBOLS 256
#define MAX_ROUNDS 5
#define LIMIT (64u * 1024u * 1024u)
#define PATH_SIZE 4096

typedef struct {
    int byte, left, right;        // -1 in byte means a parent
    unsigned freq;
} Node;

typedef struct {
    unsigned freq[SYMBOLS];
    unsigned size, bits, checksum;
} Round;


extern Node tree[2 * SYMBOLS - 1];
extern char codes[SYMBOLS][SYMBOLS];
extern unsigned char *data;
extern unsigned size, chunk;
extern Round steps[MAX_ROUNDS];
extern int rounds;
int buildTree(Round *r);
unsigned checksum(void);
void prepare(Round *r);
void preview(void);
int compress(int limit);
int decompress(int remaining);
int readFile(const char *name);
int process(char mode, const char *input, const char *folder, int limit);
#endif
