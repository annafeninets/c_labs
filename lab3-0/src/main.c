#include <stdio.h>
#include <stdlib.h>

void swap(int* a, int* b) {
    int t = *a;
    *a = *b;
    *b = t;
}

void sift_down(int *arr, int size, int i) {
    while (2 * i + 1 < size) {
        int idl = 2 * i + 1;       
        int idr = 2 * i + 2;      
        int id_sw = idl;
        if (idr < size && arr[idr] > arr[idl]) {
            id_sw = idr;
        }
        if (arr[i] < arr[id_sw]) {
            swap(&arr[i], &arr[id_sw]);
            i = id_sw;
        } else {
            break; 
        }
    }
}

void heapSort(int *arr, int size) {
    for(int j = size/2-1; j >= 0; j--) {
        sift_down(arr, size, j);
    }
    for (int i = size-1; i >= 0; i--) {
        swap(&arr[i], &arr[0]);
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
