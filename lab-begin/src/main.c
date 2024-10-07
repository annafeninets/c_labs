#include <stdio.h>
#include <limits.h>

int main() {
    int N;
    if (scanf("%d", &N) != 1 || N < 1 || N > 10) {
        printf("bad input\n");
        return 0;
    }
    int arr[10];
    long long su = 0;
    for (int i = 0; i < N; i++) {
        if (scanf("%d", &arr[i]) != 1) {
            printf("bad input\n");
            return 0;
        }
        su += arr[i];
        if (su > INT_MAX || su < INT_MIN) {
            printf("overflow\n");
            return 0;
        }
    }
    printf("%lld\n", su);
    return 0;
}
