#include <stddef.h>

// Minimal freestanding runtime for the kernel's queue and task operations.
void *memcpy(void *dest, const void *src, size_t count)
{
    unsigned char *d = dest;
    const unsigned char *s = src;
    while (count--) *d++ = *s++;
    return dest;
}

void *memset(void *dest, int value, size_t count)
{
    unsigned char *d = dest;
    while (count--) *d++ = (unsigned char)value;
    return dest;
}
