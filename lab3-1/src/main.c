#include <stdio.h>
#include <stdlib.h>
#include <math.h>

// Структура для стека в нерекурсивной версии (4.1)
typedef struct {
    int low;
    int high;
} StackFrame;

void swap(int* a, int* b) {
    int temp = *a;
    *a = *b;
    *b = temp;
}

void insSort(int arr[], int low, int high) {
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

    int i = low - 1;
    for (int j = low; j < high; j++) {
        if (arr[j] <= pivot) {
            i++;
            if (i != j) {
                swap(&arr[i], &arr[j]);
            }
        }
    }
    i++;
    if (i != high) {
        swap(&arr[i], &arr[high]);
    }
    return i;
}

void heapify(int arr[], int n, int i) {
    int largest = i;
    int left = 2 * i + 1;
    int right = 2 * i + 2;

    if (left < n && arr[left] > arr[largest]) {
        largest = left;
    }
    if (right < n && arr[right] > arr[largest]) {
        largest = right;
    }
    if (largest != i) {
        swap(&arr[i], &arr[largest]);
        heapify(arr, n, largest);
    }
}

void heapSort(int arr[], int low, int high) {
    int n = high - low + 1;
    for (int i = n / 2 - 1; i >= 0; i--) {
        heapify(arr + low, n, i);
    }

    for (int i = n - 1; i > 0; i--) {
        swap(&arr[low], &arr[low + i]);
        heapify(arr + low, i, 0);
    }
}

void quickSort(int arr[], int low, int high) {
    StackFrame stack[64];
    int top = -1;
    // Замена __builtin_clz на log2 (4.5)
    int depthLimit = 2 * (int)log2(high - low + 1);
    int depth = 0;

    stack[++top] = (StackFrame){low, high};

    while (top >= 0) {
        low = stack[top].low;
        high = stack[top].high;
        top--;

        if (high - low <= 16) {
            insSort(arr, low, high);
            continue;
        }

        if (depth++ > depthLimit) {
            heapSort(arr, low, high);
            continue;
        }

        int pi = partition(arr, low, high);

        if (pi - low < high - pi) {
            if (high > pi + 1) {
                stack[++top] = (StackFrame){pi + 1, high};
            }
            if (pi - 1 > low) {
                stack[++top] = (StackFrame){low, pi - 1};
            }
        } else {
            if (pi - 1 > low) {
                stack[++top] = (StackFrame){low, pi - 1};
            }
            if (high > pi + 1) {
                stack[++top] = (StackFrame){pi + 1, high};
            }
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
