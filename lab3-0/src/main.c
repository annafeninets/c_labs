#include <stdio.h>
#include <stdlib.h>

void swap(int* a, int* b) {
    int t = *a;
    *a = *b;
    *b = t;
}

void sift_down(int arr[], size_t start, size_t count) {
    size_t st = start;
    while ((2 * st + 1) < count) {
        size_t i = 2 * st + 1; 
        size_t sw_id = st; 
        if (arr[sw_id] < arr[i]) sw_id = i; 
        if (i + 1 < count && arr[sw_id] < arr[i + 1]) sw_id = i + 1; 
        if (sw_id == st) return; 
        swap(&arr[st], &arr[sw_id]); 
        st = sw_id; 
    }
}

void heapSort(int arr[], int n)
{
    for (int i = n / 2 - 1; i >= 0; i--){
        sift_down(arr, n, i);
    }
    for (int i=n-1; i>=0; i--)
    {
        swap(&arr[0], &arr[i]);
        sift_down(arr, i, 0);
    }
}

int main() {
    int N;
    if (scanf("%d", &N) != 1) {
        return 1;
    }
    if (N < 0 || N > 2000000) {
        return 1;
    }
    int *arr = malloc(N * sizeof(int));
    if (arr == NULL) {
        return 1;
    }
    for (int i = 0; i < N; i++) {
        if (scanf("%d", &arr[i]) != 1) {
            free(arr);
            return 1;
        }
    }
    heapSort(arr, N);
    for (int i = 0; i < N; i++) {
        printf("%d", arr[i]);
        if (i < N - 1) {
            printf(" ");
        }
    }
    printf("\n");
    free(arr);
    return 0;
}

