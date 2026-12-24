#include "huffman.h"

// 1. Min heap. Each number in the heap is an index into tree[].
Node tree[2 * SYMBOLS - 1];
static int heap[SYMBOLS + 1];
static int heapSize, used;
char codes[SYMBOLS][SYMBOLS];
static char path[SYMBOLS];

static int smaller(int a, int b)
{
    if (tree[a].freq == tree[b].freq)
        return a < b;            // lower index = created earlier
    return tree[a].freq < tree[b].freq;
}

static void insert(int byte, unsigned freq, int left, int right)
{
    int id = used++;
    tree[id].byte = byte;
    tree[id].freq = freq;
    tree[id].left = left;
    tree[id].right = right;

    // Heapify up. Make room for the new node.
    int i = ++heapSize;
    while (i > 1 && smaller(id, heap[i / 2])) {
        heap[i] = heap[i / 2];
        i = i / 2;
    }
    heap[i] = id;
}

static int removeMin(void)
{
    int first = heap[1];
    int last = heap[heapSize--];

    // Heapify down. Move the smaller child up.
    int i = 1;
    while (2 * i <= heapSize) {
        int child = 2 * i;
        if (child < heapSize && smaller(heap[child + 1], heap[child]))
            child++;
        if (!smaller(heap[child], last))
            break;
        heap[i] = heap[child];
        i = child;
    }
    heap[i] = last;
    return first;
}

// 2. Build the tree, then follow left = 0 and right = 1.
static void makeCodes(int id, int depth)
{
    if (tree[id].byte != -1) {
        if (depth == 0) {        // only one distinct byte
            path[0] = '0';
            depth = 1;
        }
        path[depth] = '\0';
        strcpy(codes[tree[id].byte], path);
        return;
    }
    path[depth] = '0';
    makeCodes(tree[id].left, depth + 1);
    path[depth] = '1';
    makeCodes(tree[id].right, depth + 1);
}

int buildTree(Round *r)
{
    heapSize = 0;
    used = 0;
    for (int i = 0; i < SYMBOLS; i++)
        if (r->freq[i] > 0)
            insert(i, r->freq[i], -1, -1);

    while (heapSize > 1) {
        int left = removeMin();
        int right = removeMin();
        insert(-1, tree[left].freq + tree[right].freq, left, right);
    }

    r->bits = 0;
    if (heapSize == 0)
        return -1;
    int root = heap[1];
    makeCodes(root, 0);
    for (int i = 0; i < SYMBOLS; i++)
        r->bits += r->freq[i] * (unsigned)strlen(codes[i]);
    return root;
}

