4#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>

#include "file_handler.h"
#include "huffman.h"

int main()
{
    size_t fileSize;

    
    unsigned char* data = read_file("Sample.txt", &fileSize);

    if (!data)
    {
        printf("Error reading file\n");
        return 1;
    }

    printf("File opened successfully\n");
    printf("File size: %zu bytes\n", fileSize);

   
    uint64_t freq[SYMBOLS];

    buildFrequencyTable(data, fileSize, freq);

   
    printf("\nFrequency Table:\n");

    for (int i = 0; i < SYMBOLS; i++)
    {
        if (freq[i] > 0)
        {
            printf("Byte %d: %" PRIu64 "\n", i, freq[i]);
        }
    }

    
    free(data);

    return 0;
}