#include <stdio.h>
#include <stdlib.h>

void swap(int* a, int* b) {
    int temp = *a;
    *a = *b;
    *b = temp;
}

void insertionSort(int arr[], int low, int high) {
    for (int i = low + 1; i <= high; i++) {
        int key = arr[i];
        int j = i - 1;
        while (j >= low && arr[j] > key) {
            arr[j + 1] = arr[j];
            j--;
        }
        arr[j + 1] = key;
    }
}

int medianOfThree(int arr[], int low, int high) {
    int n = high - low + 1;
    int a = low + n/4;
    int b = low + n/2;
    int c = low + (3*n)/4;

    if (arr[a] > arr[b]) {
        if (arr[b] > arr[c]) return b;
        if (arr[a] > arr[c]) return c;
        return a;
    }
    if (arr[a] > arr[c]) return a;
    if (arr[b] > arr[c]) return c;
    return b;
}

int partition(int arr[], int low, int high) {
    int pivotIdx = medianOfThree(arr, low, high);
    int pivot = arr[pivotIdx];
    swap(&arr[pivotIdx], &arr[high]);

    int i = low;
    for (int j = low; j < high; j++) {
        if (arr[j] <= pivot) {
            swap(&arr[i], &arr[j]);
            i++;
        }
    }
    swap(&arr[i], &arr[high]);
    return i;
}

void quickSort(int arr[], int low, int high) {
    while (low < high) {
        if (high - low <= 10) {
            insertionSort(arr, low, high);
            return;
        }

        int pi = partition(arr, low, high);
        if (pi - low < high - pi) {
            quickSort(arr, low, pi - 1);
            low = pi + 1;
        } else {
            quickSort(arr, pi + 1, high);
            high = pi - 1;
        }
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

    int* arr = (int*)malloc(N * sizeof(int));
    if (arr == NULL) {
        return 1;
    }

    for (int i = 0; i < N; i++) {
        if (scanf("%d", &arr[i]) != 1) {
            free(arr);
            return 1;
        }
    }

    quickSort(arr, 0, N-1);

    for (int i = 0; i < N; i++) {
        printf("%d", arr[i]);
        if (i < N-1) printf(" ");
    }
    printf("\n");

    free(arr);
    return 0;
}
