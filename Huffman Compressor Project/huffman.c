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