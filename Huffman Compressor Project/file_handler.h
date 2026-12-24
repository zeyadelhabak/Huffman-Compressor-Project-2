#ifndef FILE_HANDLER_H
#define FILE_HANDLER_H

#include <stddef.h>
#include "huffman.h"

#define MAXFILE (64u * 1024u * 1024u)

// Day 1. The caller frees the buffer returned by read_file.
unsigned char* read_file(const char* name, size_t* n);

// Day 2. Both writers return 1 on success and 0 on failure.
int write_file(const char* name, const unsigned char* data, size_t size);

int save_meta(const char* name, const Round* r, int rounds,
    char codes[SYMBOLS][SYMBOLS]);

#endif




