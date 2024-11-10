#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define BASE 3
#define BUFFERSIZE 256

unsigned long long int_pow(int base, int exp) {
    unsigned long long result = 1;
    for (int i = 0; i < exp; i++) {
        result *= base;
    }
    return result;
}

unsigned long long compute_hash(const char *str, int length) {
    unsigned long long hash = 0;
    for (int i = 0; i < length; i++) {
        hash += ((unsigned char)str[i] % BASE) * int_pow(BASE, i);
    }
    return hash;
}

void rabin_karp_search(const char *pattern, const char *text) {
    int m = strlen(pattern);
    int n = strlen(text);
    unsigned long long pattern_hash = compute_hash(pattern, m);
    unsigned long long current_hash = compute_hash(text, m);

    for (int i = 0; i <= n - m; i++) {
        if (current_hash == pattern_hash) {
            int match = 1;
            for (int j = 0; j < m; j++) {
                if (text[i + j] != pattern[j]) {
                    match = 0;
                    break;
                }
            }
            if (match) {
                printf("%d ", i);
            }
        }
        if (i < n - m) {
            current_hash -= (text[i] % BASE) * int_pow(BASE, 0);
            current_hash /= BASE;
            current_hash += (text[i + m] % BASE) * int_pow(BASE, m - 1);
        }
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
