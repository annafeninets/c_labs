#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include <math.h>

void SplitPoint(const char* numB1, unsigned int size, char* befPointB1, char* aftPointB1, unsigned int sizeAft) {
    size_t i = 0;
    while (i < size && numB1[i] != '\0' && numB1[i] != '.') {
        befPointB1[i] = numB1[i];
        i++;
    }
    befPointB1[i] = '\0';
    if (numB1[i] == '.') {
        i++;
        size_t j = 0;
        while (i < size && numB1[i] != '\0' && j < sizeAft) {
            aftPointB1[j] = numB1[i];
            i++;
            j++;
        }
        aftPointB1[j] = '\0';
    }
    else {
        aftPointB1[0] = '\0';
    }
}

long long int ToInt(const char* befPointB1, unsigned int size, int b1) {
    long long int intValue = 0;
    for (size_t i = 0; i < size && befPointB1[i] != '\0'; i++) {
        long long int digit;
        if (isdigit(befPointB1[i])) {
            digit = befPointB1[i] - '0';
        }
        else if (islower(befPointB1[i])) {
            digit = befPointB1[i] - 'a' + 10;
        }
        else if (isupper(befPointB1[i])) {
            digit = befPointB1[i] - 'A' + 10;
        }
        else {
            return -1;
        }
        if (digit >= b1) {
            return -1;
        }
        intValue = intValue * b1 + digit;
    }
    return intValue;
}

long double ToDouble(const char* aftPointB1, unsigned int size, int b1) {
    double doubleValue = 0.0;
    double base = b1;
    for (size_t i = 0; i < size && aftPointB1[i] != '\0'; i++) {
        long int digit;
        if (isdigit(aftPointB1[i])) {
            digit = aftPointB1[i] - '0';
        }
        else if (islower(aftPointB1[i])) {
            digit = aftPointB1[i] - 'a' + 10;
        }
        else if (isupper(aftPointB1[i])) {
            digit = aftPointB1[i] - 'A' + 10;
        }
        else {
            return -1;
        }
        if (digit >= b1) {
            return -1;
        }
        doubleValue += digit / base;
        base *= b1;
    }
    return doubleValue;
}

void IntToString(size_t intValue, size_t b2, char* befPointB2, size_t size) {
    size_t index = 0;
    if (intValue == 0) {
        befPointB2[index++] = '0';
    }
    else {
        while (intValue > 0 && index < size - 1) {
            long long int remainder = intValue % b2;
            befPointB2[index++] = (remainder < 10) ? (remainder + '0') : (remainder - 10 + 'a');
            intValue /= b2;
        }
    }

    for (size_t i = 0; i < index / 2; i++) {
        char t = befPointB2[i];
        befPointB2[i] = befPointB2[index - i - 1];
        befPointB2[index - i - 1] = t;
    }
    befPointB2[index] = '\0';
}

void DoubleToString(double doubleValue, size_t b2, char* aftPointB2, size_t size) {
    size_t index = 0;
    aftPointB2[0] = '\0';
    if (doubleValue <= 0) return;
    aftPointB2[index++] = '.';
    for (size_t i = 0; i < 12 && index < size - 1; i++) {
        doubleValue *= b2;
        size_t digit = floor(doubleValue);
        aftPointB2[index++] = (digit < 10) ? (digit + '0') : (digit - 10 + 'a');
        doubleValue -= digit;
    }
    aftPointB2[index] = '\0';
}

int main() {
    int b1, b2;
    if ((scanf("%d%d", &b1, &b2) != 2) || (b1 < 2 || b1 > 16) || (b2 < 2 || b2 > 16)) {
        printf("bad input\n");
        return EXIT_SUCCESS;
    }
    char numB1[1000];
    if (scanf("%999s", numB1) != 1) {
        printf("bad input\n");
        return EXIT_SUCCESS;
    }
    size_t DotLocation = 0, DotCount = 0;
    for (size_t i = 0; i < strlen(numB1); i++) {
        if (numB1[i] == '.'){
            if (DotCount != 0) {
                printf("bad input\n");
                return EXIT_SUCCESS;
            }
            DotLocation = i;
            DotCount++;
            if (DotLocation == 0 || (strlen(numB1) - i - 1) == 0){
                printf("bad input\n");
                return EXIT_SUCCESS;
            }
        }
    }
    if (DotCount > 1) {
        printf("bad input\n");
        return EXIT_SUCCESS;
    }
    char befPointB1[1000];
    char aftPointB1[1000];
    SplitPoint(numB1, 1000, befPointB1, aftPointB1, 1000);
    long long int intValue = ToInt(befPointB1, 1000, b1);
    double doubleValue = ToDouble(aftPointB1, 1000, b1);
    if (intValue < 0  || doubleValue < 0) {
        printf("bad input\n");
        return EXIT_SUCCESS;
    }
    char befPointB2[1000];
    char aftPointB2[1000];
    IntToString(intValue, b2, befPointB2, 1000);
    DoubleToString(doubleValue, b2, aftPointB2, 1000);
    if (strlen(aftPointB1) > 0) {
        printf("%s%s\n", befPointB2, aftPointB2);
    }
    else {
        printf("%s\n", befPointB2);
    }
    return EXIT_SUCCESS;
}
