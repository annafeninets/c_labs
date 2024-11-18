#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define BASE 3
#define BUFFERSIZE 256 


unsigned long long int_pow(int base, int exp) {
    unsigned long long result = 1;
    for (long long int i = 0; i < exp; i++) {
        result *= base;
    }
    return result;
}

unsigned long long compute_hash(const char *str, int length) {
    unsigned long long hash = 0;
    for (long long int i = 0; i < length; i++) {
        hash += (unsigned char)str[i] * int_pow(BASE, i);
    }
    return hash;
}
void rabin_karp_search(const char *pattern, const char *text) {
    long long int m = strlen(pattern); 
    long long int n = strlen(text);
    unsigned long long pattern_hash = compute_hash(pattern, m); 
    unsigned long long current_hash = compute_hash(text, m); 
    printf("%llu", pattern_hash); 
    for (long long int i = 0; i <= n - m; i++) {
        if (current_hash == pattern_hash) {
            long long int j;
            for (j = 0; j < m; j++) {
                if (text[i + j] != pattern[j]) {
                    break; 
                }
            }
            if (j == m) { 
                for (long long int k = 0; k < m; k++) {
                    printf(" %lld", i + k + 1);
                }
            }
        }

        if (i < n - m) {
            current_hash -= (unsigned char)text[i] * int_pow(BASE, 0);
            current_hash /= BASE;
            current_hash += (unsigned char)text[i + m] * int_pow(BASE, m - 1);
        }
    }
    printf("\n");
}

int main() {
    char haystack[BUFFERSIZE+1] = {0}; 
    char needle[BUFFERSIZE+1] = {0};
    if (fgets(needle, BUFFERSIZE, stdin) == NULL) {
        return EXIT_FAILURE;
    }
    size_t needleLen = strlen(needle);
    if (needle[needleLen - 1] == '\n') {
        needle[needleLen - 1] = '\0';
    }

    size_t total_length = 0;
    while (fgets(haystack + total_length, BUFFERSIZE - total_length, stdin)) {
        total_length += strlen(haystack + total_length);
        if (haystack[total_length - 1] == '\n') {
            haystack[total_length - 1] = '\0'; 
            break;
        }
    }

    rabin_karp_search(needle, haystack);
    return 0;
}
