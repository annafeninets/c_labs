#define _CRT_SECURE_NO_WARNINGS
#define BASE 3
#define BUFFERSIZE 256
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

unsigned int compute_hash(const char * haystack, unsigned long long int haystackLen, unsigned int length) {
    unsigned long long int hash = 0, pow = 1;
    for (unsigned long long int j = length; j < haystackLen+length; j++) {
        hash += ((unsigned int)haystack[j] % BASE) * pow;
        pow *= BASE;
    }
    return hash;
}

unsigned int id= 0;

void rabin_karp_search(const char* needle, unsigned int needle_hash, const char * haystack, unsigned int needleLen, unsigned int haystackLen) {
        for (unsigned int i = 0; i <= haystackLen - needleLen; i++) {
        unsigned long long int current_hash = compute_hash(haystack, needleLen, i);
        if (current_hash == needle_hash) {
            for (unsigned int j = 0; j < needleLen; j++) {
                printf("%u ", i + j + 1 + id);
                if (haystack[i + j] != needle[j]) {
                    break;
                }
            }
        }
    }
    id+=needleLen;
}

int main() {
    char haystack[BUFFERSIZE+1] = {0};
    char needle[BUFFERSIZE+1] = {0};
    if (fgets(needle, sizeof(needle), stdin) == NULL) {
        return EXIT_FAILURE;
    }
    unsigned long long int needleLen = strlen(needle);

    if (needleLen > 0 && needle[needleLen - 1] == '\n') {
        needle[needleLen - 1] = '\0';
        needleLen--;
    }
    unsigned int needle_hash = compute_hash(needle, needleLen, 0);
    printf("%u ", needle_hash);
    while (fgets(haystack, BUFFERSIZE, stdin) != NULL) {
        unsigned int haystackLen = strlen(haystack);
        rabin_karp_search(needle, needle_hash, haystack, needleLen, haystackLen);
    }
    return 0;
}
