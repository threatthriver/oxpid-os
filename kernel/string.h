#ifndef BITLANG_STRING_H
#define BITLANG_STRING_H

#include "types.h"

size_t strlen(const char *s);
int    strcmp(const char *a, const char *b);
int    strncmp(const char *a, const char *b, size_t n);
char  *strncpy_safe(char *dst, const char *src, size_t dst_size);
void  *memset(void *dst, int val, size_t n);
void   utoa(uint32_t value, char *buf, uint32_t base);
uint32_t atoi_u32(const char *s);
bool   is_space(char c);

#endif /* BITLANG_STRING_H */
