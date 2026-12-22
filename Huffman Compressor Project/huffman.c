#include "huffman.h"
#include <string.h>

void buildFrequencyTable(
    const unsigned char* data,
    size_t size,
    uint64_t freq[SYMBOLS])
{
    memset(freq, 0, SYMBOLS * sizeof(*freq));

    for (size_t i = 0; i < size; i++)
    {
        freq[data[i]]++;
    }
}
void swap(HuffmanNode** a, HuffmanNode** b) {
    HuffmanNode* temp = *a;
    *a = *b;s
    *b = temp;
}
static int less(
    const HuffmanNode* a,
    const HuffmanNode* b)
{
    if (a->freq != b->freq)
    {
        return a->freq < b->freq;
    }

    return a->order < b->order;
}

void heapifyUp(MinHeap* heap, int index)
{
    while (index > 0) {
        int parent = (index - 1) / 2;
        if (!less(
            heap->nodes[index],
            heap->nodes[parent]))
        {
            break;
        }
        swap(
            &heap->nodes[index],
            &heap->nodes[parent]
        );

        index = parent;
    }
}

void heapifyDown(MinHeap* heap, int index)
{
    while (1)
    {
        int left = 2 * index + 1;
        int right = left + 1;
        int smallest = index;

        if (left < heap->size &&
            less(heap->nodes[left],
                heap->nodes[smallest]))
        {
            smallest = left;
        }

        if (right < heap->size &&
            less(heap->nodes[right],
                heap->nodes[smallest]))
        {
            smallest = right;
        }

        if (smallest == index)
        {
            break;
        }

        swap(
            &heap->nodes[index],
            &heap->nodes[smallest]
        );

        index = smallest;
    }
}

void insertHeap(
    MinHeap* heap,
    HuffmanNode* node)
{
    if (!node || heap->size >= HEAP_CAPACITY)
    {
        return;
    }

    heap->nodes[heap->size] = node;

    heap->size++;

    heapifyUp(heap, heap->size - 1);
}
int isHeapEmpty(const MinHeap* heap)
{
    return heap->size == 0;
}
HuffmanNode* removeMin(MinHeap* heap)
{
    if (isHeapEmpty(heap))
    {
        return NULL;
    }

    HuffmanNode* minimum = heap->nodes[0];

    heap->size--;

    if (heap->size > 0)
    {
        heap->nodes[0] =
            heap->nodes[heap->size];

        heapifyDown(heap, 0);
    }

    heap->nodes[heap->size] = NULL;

    return minimum;
}
HuffmanNode* createNode(
    TreeArena* arena,
    int byte,
    uint64_t freq,
    HuffmanNode* left,
    HuffmanNode* right)
{
    if (arena->used >= 2 * SYMBOLS - 1)
    {
        return NULL;
    }

    HuffmanNode* node =
        &arena->nodes[arena->used];

    node->order = arena->used;

    arena->used++;

    node->byte = byte;

    node->freq = freq;

    node->left = left;

    node->right = right;

    return node;
}
void buildHeapFromFreq(
    const uint64_t freq[SYMBOLS],
    MinHeap* heap,
    TreeArena* arena)
{
    heap->size = 0;

    arena->used = 0;

    for (int i = 0; i < SYMBOLS; i++)
    {
        if (freq[i] == 0)
        {
            continue;
        }

        HuffmanNode* leaf = createNode(
            arena,
            i,
            freq[i],
            NULL,
            NULL
        );

        insertHeap(heap, leaf);
    }
}
HuffmanNode* buildHuffmanTree(
    MinHeap* heap,
    TreeArena* arena)
{
    while (heap->size > 1)
    {
        HuffmanNode* left = removeMin(heap);
        HuffmanNode* right = removeMin(heap);
        if (UINT64_MAX - left->freq < right->freq)
        {
            return NULL;
        }
        uint64_t sum =
            left->freq + right->freq;
        HuffmanNode* parent = createNode(
            arena,
            -1,
            sum,
            left,
            right
        );

        if (!parent)
        {
            return NULL;
        }

        insertHeap(heap, parent);
    }
    return removeMin(heap);
}
void generateHuffmanCodes(
    HuffmanNode* root,
    char* path,
    unsigned depth,
    char codes[SYMBOLS][SYMBOLS])
{
    if (!root)
    {
        return;
    }

    if (!root->left && !root->right)
    {
        if (depth == 0)
        {
            path[depth++] = '0';
        }
        path[depth] = '\0';
        memcpy(
            codes[root->byte],
            path,
            depth + 1
        );

        return;
    }

    path[depth] = '0';

    generateHuffmanCodes(
        root->left,
        path,
        depth + 1,
        codes
    );

    path[depth] = '1';

    generateHuffmanCodes(
        root->right,
        path,
        depth + 1,
        codes
    );
}