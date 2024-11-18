#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <tgmath.h>
#define BASE 3
#define BUFFERSIZE 8192

unsigned long long int_pow(int base, int exp) {
    unsigned long long result = 1;
    for (int i = 0; i < exp; i++) {
        result *= base;
    }
    return result;
}

unsigned long long compute_hash(const char *str, unsigned long long int length) {
    unsigned long long hash = 0;
    int i = 0;
    while (i < length) {
        long long int char_len = 1;
        hash += (((unsigned char)str[i]) % BASE) * pow(BASE, i / char_len);
        fprintf(stderr,"%d: %llu ", (unsigned char)str[i], hash);
        i += char_len;
    }
    return hash;
}

void rabin_karp_search(const char *pattern, const char *text) {
    long long int m = strlen(pattern);
    long long int n = strlen(text);
    unsigned long long pattern_hash = compute_hash(pattern, m);
    unsigned long long current_hash = compute_hash(text, m);
    printf("%llu", pattern_hash);
    int i = 0;
    while (i <= n - m) {
        if (current_hash == pattern_hash) {
            for (int j = 0; j < m; j++) {
                printf(" %d", i + j + 1);
            }
        }
        if (i < n - m) {
            current_hash -= (((unsigned char)text[i]) % BASE) * int_pow(BASE, 0);
            current_hash /= BASE;
            current_hash += (((unsigned char)text[i + m]) % BASE) * int_pow(BASE, m - 1);
        }
        int char_len = 1;
        i += char_len;
    }
    printf("\n");
}
int main() {
    char haystack[BUFFERSIZE] = {0};
    char needle[BUFFERSIZE] = {0};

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
