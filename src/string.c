/* ============================================================================
 * Kerkil OS - String Functions (string.c)
 * ============================================================================
 */

#include "kernel.h"

/* ============================================================================
 * memset - Preencher memória com valor
 * ============================================================================
 */
void* memset(void* dest, int val, size_t n)
{
    u8* p = (u8*)dest;
    for (size_t i = 0; i < n; i++) {
        p[i] = (u8)val;
    }
    return dest;
}

/* ============================================================================
 * memcpy - Copiar memória
 * ============================================================================
 */
void* memcpy(void* dest, const void* src, size_t n)
{
    u8* d = (u8*)dest;
    const u8* s = (const u8*)src;
    for (size_t i = 0; i < n; i++) {
        d[i] = s[i];
    }
    return dest;
}

/* ============================================================================
 * memcmp - Comparar memória
 * ============================================================================
 */
int memcmp(const void* s1, const void* s2, size_t n)
{
    const u8* p1 = (const u8*)s1;
    const u8* p2 = (const u8*)s2;
    
    for (size_t i = 0; i < n; i++) {
        if (p1[i] != p2[i]) {
            return p1[i] - p2[i];
        }
    }
    return 0;
}

/* ============================================================================
 * strlen - Tamanho da string
 * ============================================================================
 */
size_t strlen(const char* str)
{
    if (!str) return 0;
    
    size_t len = 0;
    while (str[len]) {
        len++;
    }
    return len;
}

/* ============================================================================
 * strcpy - Copiar string
 * ============================================================================
 */
char* strcpy(char* dest, const char* src)
{
    if (!dest || !src) return NULL;
    
    char* d = dest;
    while (*src) {
        *d++ = *src++;
    }
    *d = '\0';
    return dest;
}

/* ============================================================================
 * strcmp - Comparar strings
 * ============================================================================
 */
int strcmp(const char* s1, const char* s2)
{
    if (!s1 || !s2) return 0;
    
    while (*s1 && *s1 == *s2) {
        s1++;
        s2++;
    }
    return *(unsigned char*)s1 - *(unsigned char*)s2;
}
