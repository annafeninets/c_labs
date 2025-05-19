#define _CRT_SECURE_NO_WARNINGS
#define BASE 3
#define BLOCKSIZE 1024
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

unsigned int compute_hash(const char *buffer, unsigned int start, unsigned int len) {
    unsigned long long int hash = 0, pow = 1;
    for (unsigned int j = 0; j < len; j++) {
        hash += ((unsigned int)buffer[start + j] % BASE) * pow;
        pow *= BASE;
    }
    return (unsigned int)hash;
}

unsigned int update_hash(unsigned int old_hash, char old_char, char new_char, unsigned long long pow_base) {
    unsigned int new_hash = old_hash;
    new_hash -= (unsigned int)old_char % BASE;
    new_hash /= BASE;
    new_hash += ((unsigned int)new_char % BASE) * pow_base;
    return new_hash;
}

void rabin_karp_search(const char *needle, unsigned int needle_hash, const char *buffer, unsigned int needleLen, unsigned int bufferLen, unsigned long long *id) {
    if (bufferLen < needleLen) return;

    unsigned long long pow_base = 1;
    for (unsigned int i = 0; i < needleLen; i++) {
        pow_base *= BASE;
    }
    pow_base /= BASE;

    unsigned int current_hash = compute_hash(buffer, 0, needleLen);
    for (unsigned int i = 0; i <= bufferLen - needleLen; i++) {
        if (current_hash == needle_hash) {
            for (unsigned int j = 0; j < needleLen; j++) {
                printf("%llu ", (unsigned long long)i + j + 1 + *id);
                if (buffer[i + j] != needle[j]) {
                    break;
                }
            }
        }
        if (i < bufferLen - needleLen) {
            current_hash = update_hash(current_hash, buffer[i], buffer[i + needleLen], pow_base);
        }
    }
    *id += (unsigned long long)(bufferLen - needleLen + 1);
}

int main(int argc, char *argv[]) {
    char needle[BLOCKSIZE + 1] = {0};
    char buffer[2 * BLOCKSIZE] = {0}; // Extra space for overlap
    unsigned long long id = 0;
    unsigned int needleLen = 0;
    unsigned int needle_hash = 0;

    if (argc == 1) {
        if (fgets(needle, sizeof(needle), stdin) == NULL) {
            return EXIT_FAILURE;
        }
        needleLen = strlen(needle);
        if (needleLen > 0 && needle[needleLen - 1] == '\n') {
            needle[needleLen - 1] = '\0';
            needleLen--;
        }
    } else if (argc == 2) {
        needleLen = strlen(argv[1]);
        if (needleLen >= sizeof(needle)) {
            fprintf(stderr, "Pattern too long\n");
            return EXIT_FAILURE;
        }
        strncpy(needle, argv[1], needleLen);
        needle[needleLen] = '\0';
    } else {
        fprintf(stderr, "Usage: %s [pattern]\n", argv[0]);
        return EXIT_FAILURE;
    }

    if (needleLen == 0) {
        printf("0 ");
        return 0;
    }

    needle_hash = compute_hash(needle, 0, needleLen);
    printf("%u ", needle_hash);

    clock_t start_time = clock();

    size_t bytes_read;
    size_t prev_bytes = 0;
    char *current_buffer = buffer;

    while ((bytes_read = fread(current_buffer, 1, BLOCKSIZE, stdin)) > 0) {
        unsigned int total_len = prev_bytes + bytes_read;

        rabin_karp_search(needle, needle_hash, buffer, needleLen, total_len, &id);

        if (needleLen > 1 && total_len >= needleLen) {
            memmove(buffer, buffer + total_len - (needleLen - 1), needleLen - 1);
            prev_bytes = needleLen - 1;
        } else {
            prev_bytes = 0;
        }

        current_buffer = buffer + prev_bytes;
    }

    clock_t end_time = clock();
    double time_spent = (double)(end_time - start_time) / CLOCKS_PER_SEC;
    fprintf(stderr, "Time: %.6f\n", time_spent);

    return 0;
}
