#ifndef HUFFMAN_H
#define HUFFMAN_H

#include <stddef.h>
#include <stdint.h>

#define SYMBOLS 256
#define HEAP_CAPACITY SYMBOLS


typedef struct huffmanNode
{
    int byte;
    uint64_t freq;
    unsigned order;

    struct huffmanNode* left;
    struct huffmanNode* right;

} HuffmanNode;


typedef struct
{
    HuffmanNode* nodes[HEAP_CAPACITY];
    int size;

} MinHeap;


typedef struct
{
    HuffmanNode nodes[2 * SYMBOLS - 1];
    unsigned used;

} TreeArena;

// Frequency Table Function
void buildFrequencyTable(
    const unsigned char* data,
    size_t size,
    uint64_t freq[SYMBOLS]
);


// Min Heap Functions

void swap(HuffmanNode** a, HuffmanNode** b);

void heapifyUp(MinHeap* heap, int index);

void heapifyDown(MinHeap* heap, int index);

void insertHeap(MinHeap* heap, HuffmanNode* node);

HuffmanNode* removeMin(MinHeap* heap);

int isHeapEmpty(const MinHeap* heap);


// Create Huffman Node

HuffmanNode* createNode(
    TreeArena* arena,
    int byte,
    uint64_t freq,
    HuffmanNode* left,
    HuffmanNode* right
);


// Build Min Heap

void buildHeapFromFreq(
    const uint64_t freq[SYMBOLS],
    MinHeap* heap,
    TreeArena* arena
);


// Build Huffman Tree

HuffmanNode* buildHuffmanTree(
    MinHeap* heap,
    TreeArena* arena
);


// Generate Huffman Codes

void generateHuffmanCodes(
    HuffmanNode* root,
    char* path,
    unsigned depth,
    char codes[SYMBOLS][SYMBOLS]
);

// Compression Round Information

typedef struct
{
    uint64_t freq[SYMBOLS];

    uint64_t original;

    uint64_t bits;

    uint64_t packed;

    unsigned long checksum;

} Round;

#endif