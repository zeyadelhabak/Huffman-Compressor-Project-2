#ifndef FILE_HANDLER_H
#define FILE_HANDLER_H

#include <stddef.h>

#define MAXFILE (64u * 1024u * 1024u)

unsigned char* read_file(const char* name, size_t* n);

#endif