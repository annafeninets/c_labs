#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#define MAX_VERTICES 5000
#define INF UINT_MAX
#define SMALL_GRAPH_THRESHOLD 100

typedef struct __attribute__((packed)) {
    unsigned int vertex : 13; 
    unsigned int weight : 31; 
} Edge;

typedef struct __attribute__((packed)) {
    Edge* edges;
    unsigned int size : 13;     
    unsigned int capacity : 13; 
} AdjList;

typedef struct __attribute__((packed)) {
    AdjList* adjLists;
    unsigned int numVertices : 13; 
} Graph;

typedef struct {
    unsigned int distance;
    unsigned int vertex;
} HeapNode;

typedef struct {
    HeapNode* nodes;
    int* pos; 
    int size;
    int capacity;
} MinHeap;

MinHeap* createHeap(int capacity) {
    MinHeap* heap = (MinHeap*)malloc(sizeof(MinHeap));
    if (!heap) {
        fprintf(stderr, "Memory allocation failed for heap\n");
        return NULL;
    }
    heap->nodes = (HeapNode*)malloc(capacity * sizeof(HeapNode));
    if (!heap->nodes) {
        fprintf(stderr, "Memory allocation failed for heap nodes\n");
        free(heap);
        return NULL;
    }
    heap->pos = (int*)malloc(capacity * sizeof(int));
    if (!heap->pos) {
        fprintf(stderr, "Memory allocation failed for heap positions\n");
        free(heap->nodes);
        free(heap);
        return NULL;
    }
    heap->size = 0;
    heap->capacity = capacity;
    for (int i = 0; i < capacity; i++) {
        heap->pos[i] = -1; 
    }
    return heap;
}

void swap(MinHeap* heap, int i, int j) {
    HeapNode temp = heap->nodes[i];
    heap->nodes[i] = heap->nodes[j];
    heap->nodes[j] = temp;

    heap->pos[heap->nodes[i].vertex] = i;
    heap->pos[heap->nodes[j].vertex] = j;
}

void heapify(MinHeap* heap, int idx) {
    int smallest = idx;
    int left = 2 * idx + 1;
    int right = 2 * idx + 2;

    if (left < heap->size && heap->nodes[left].distance < heap->nodes[smallest].distance)
        smallest = left;

    if (right < heap->size && heap->nodes[right].distance < heap->nodes[smallest].distance)
        smallest = right;

    if (smallest != idx) {
        swap(heap, idx, smallest);
        heapify(heap, smallest);
    }
}

HeapNode extractMin(MinHeap* heap) {
    HeapNode minNode = heap->nodes[0];
    heap->nodes[0] = heap->nodes[heap->size - 1];
    heap->pos[heap->nodes[0].vertex] = 0; 
    heap->pos[minNode.vertex] = -1; 
    heap->size--;
    heapify(heap, 0);
    return minNode;
}

void decreaseKey(MinHeap* heap, unsigned int vertex, unsigned int distance) {
    int i = heap->pos[vertex];
    if (i == -1 || heap->nodes[i].distance <= distance) {
        return; 
    }

    heap->nodes[i].distance = distance;

    while (i != 0 && heap->nodes[(i - 1) / 2].distance > heap->nodes[i].distance) {
        swap(heap, (i - 1) / 2, i);
        i = (i - 1) / 2;
    }
}

void insertHeap(MinHeap* heap, unsigned int distance, unsigned int vertex) {
    if (heap->size == heap->capacity) {
        return; 
    }

    int i = heap->size;
    heap->nodes[i].distance = distance;
    heap->nodes[i].vertex = vertex;
    heap->pos[vertex] = i; 
    heap->size++;
    while (i != 0 && heap->nodes[(i - 1) / 2].distance > heap->nodes[i].distance) {
        swap(heap, (i - 1) / 2, i);
        i = (i - 1) / 2;
    }
}
void freeHeap(MinHeap* heap) {
    free(heap->nodes);
    free(heap->pos);
    free(heap);
}

Graph* createGraph(int numVertices) {
    Graph* graph = (Graph*)malloc(sizeof(Graph));
    if (!graph) {
        fprintf(stderr, "Memory allocation failed for graph\n");
        return NULL;
    }
    graph->numVertices = numVertices;
    graph->adjLists = (AdjList*)malloc(numVertices * sizeof(AdjList));
    if (!graph->adjLists) {
        fprintf(stderr, "Memory allocation failed for adjacency lists\n");
        free(graph);
        return NULL;
    }
    for (int i = 0; i < numVertices; i++) {
        graph->adjLists[i].edges = NULL;
        graph->adjLists[i].size = 0;
        graph->adjLists[i].capacity = 0;
    }
    return graph;
}

void addEdge(Graph* graph, int src, int dest, unsigned int weight) {
    if (graph->adjLists[src - 1].size == graph->adjLists[src - 1].capacity) {
        graph->adjLists[src - 1].capacity = graph->adjLists[src - 1].capacity == 0 ? 1 : graph->adjLists[src - 1].capacity * 2;
        graph->adjLists[src - 1].edges = (Edge*)realloc(graph->adjLists[src - 1].edges, graph->adjLists[src - 1].capacity * sizeof(Edge));
        if (!graph->adjLists[src - 1].edges) {
            fprintf(stderr, "Memory allocation failed for edges\n");
            for (int i = 0; i < graph->numVertices; i++) {
                if (graph->adjLists[i].edges) {
                    free(graph->adjLists[i].edges);
                }
            }
            free(graph->adjLists);
            free(graph);
            exit(EXIT_FAILURE);
        }
    }
    graph->adjLists[src - 1].edges[graph->adjLists[src - 1].size].vertex = dest - 1;
    graph->adjLists[src - 1].edges[graph->adjLists[src - 1].size].weight = weight;
    graph->adjLists[src - 1].size++;

    if (graph->adjLists[dest - 1].size == graph->adjLists[dest - 1].capacity) {
        graph->adjLists[dest - 1].capacity = graph->adjLists[dest - 1].capacity == 0 ? 1 : graph->adjLists[dest - 1].capacity * 2;
        graph->adjLists[dest - 1].edges = (Edge*)realloc(graph->adjLists[dest - 1].edges, graph->adjLists[dest - 1].capacity * sizeof(Edge));
        if (!graph->adjLists[dest - 1].edges) {
            fprintf(stderr, "Memory allocation failed for edges\n");
            for (int i = 0; i < graph->numVertices; i++) {
                if (graph->adjLists[i].edges) {
                    free(graph->adjLists[i].edges);
                }
            }
            free(graph->adjLists);
            free(graph);
            exit(EXIT_FAILURE);
        }
    }
    graph->adjLists[dest - 1].edges[graph->adjLists[dest - 1].size].vertex = src - 1;
    graph->adjLists[dest - 1].edges[graph->adjLists[dest - 1].size].weight = weight;
    graph->adjLists[dest - 1].size++;
}

void setBit(unsigned char* bitArray, int index) {
    bitArray[index / 8] |= (1 << (index % 8));
}

int getBit(unsigned char* bitArray, int index) {
    return (bitArray[index / 8] & (1 << (index % 8))) != 0;
}

void dijkstraCommon(Graph* graph, int start, int end, unsigned int* distances, unsigned int* previous, unsigned char* visited) {
    int numVertices = graph->numVertices;

    distances[start - 1] = 0;

    MinHeap* heap = createHeap(numVertices);
    if (!heap) {
        fprintf(stderr, "Failed to create heap\n");
        return;
    }
    insertHeap(heap, 0, start - 1);

    while (heap->size > 0) {
        HeapNode minNode = extractMin(heap);
        unsigned int u = minNode.vertex;

        if (getBit(visited, u)) continue; 
        setBit(visited, u);

        for (int j = 0; j < graph->adjLists[u].size; j++) {
            unsigned int v = graph->adjLists[u].edges[j].vertex;
            unsigned int weight = graph->adjLists[u].edges[j].weight;

            if (!getBit(visited, v)) {
                unsigned int newDistance = distances[u] + weight;
                if (newDistance < distances[v]) {
                    distances[v] = newDistance;
                    previous[v] = u;
                    if (heap->pos[v] == -1) {
                        insertHeap(heap, distances[v], v);
                    } else {
                        decreaseKey(heap, v, distances[v]);
                    }
                }
            }
        }
    }

    freeHeap(heap);
}

void printResults(Graph* graph, int start, int end, unsigned int* distances, unsigned int* previous) {
    int numVertices = graph->numVertices;

    // Вывод расстояний
    for (int i = 0; i < numVertices; i++) {
        if (distances[i] == INF) {
            printf("oo ");
        } else if (distances[i] > INT_MAX) {
            printf("INT_MAX+ ");
        } else {
            printf("%u ", distances[i]);
        }
    }
    printf("\n");

    // Проверка на переполнение и вывод пути
    if (distances[end - 1] == INF) {
        printf("no path\n");
    } else if (distances[end - 1] > INT_MAX) {
        unsigned int overflowCount = 0;
        for (int i = 0; i < graph->adjLists[end - 1].size; i++) {
            unsigned int neighbor = graph->adjLists[end - 1].edges[i].vertex;
            if (distances[neighbor] + graph->adjLists[end - 1].edges[i].weight > INT_MAX) {
                overflowCount++;
                if (overflowCount >= 2) break;
            }
        }
        if (overflowCount >= 2) {
            printf("overflow\n");
        } else {
            unsigned int* path = (unsigned int*)malloc(numVertices * sizeof(unsigned int));
            if (!path) {
                fprintf(stderr, "Memory allocation failed for path\n");
                return;
            }
            unsigned int pathLength = 0;
            unsigned int current = end - 1;
            while (current != -1) {
                path[pathLength++] = current + 1;
                current = previous[current];
            }
            for (int i = 0; i < pathLength; i++) {
                printf("%u ", path[i]);
            }
            printf("\n");
            free(path);
        }
    } else {
        unsigned int* path = (unsigned int*)malloc(numVertices * sizeof(unsigned int));
        if (!path) {
            fprintf(stderr, "Memory allocation failed for path\n");
            return;
        }
        int pathLength = 0;
        int current = end - 1;
        while (current != UINT_MAX) {
            path[pathLength++] = current + 1;
            current = previous[current];
        }
        for (int i = 0; i < pathLength; i++) {
            printf("%u ", path[i]);
        }
        printf("\n");
        free(path);
    }
}

void dijkstra(Graph* graph, int start, int end) {
    int numVertices = graph->numVertices;
    unsigned int stack_distances[SMALL_GRAPH_THRESHOLD];
    unsigned int stack_previous[SMALL_GRAPH_THRESHOLD];
    unsigned char stack_visited[(SMALL_GRAPH_THRESHOLD + 7) / 8];

    unsigned int* distances;
    unsigned int* previous;
    unsigned char* visited;

    if (numVertices <= SMALL_GRAPH_THRESHOLD) {
        distances = stack_distances;
        previous = stack_previous;
        visited = stack_visited;
    } else {
        distances = (unsigned int*)malloc(numVertices * sizeof(unsigned int));
        previous = (unsigned int*)malloc(numVertices * sizeof(unsigned int));
        visited = (unsigned char*)calloc((numVertices + 7) / 8, sizeof(unsigned char));
        if (!distances || !previous || !visited) {
            fprintf(stderr, "Memory allocation failed for distances, previous, or visited\n");
            if (distances) free(distances);
            if (previous) free(previous);
            if (visited) free(visited);
            return;
        }
    }

    for (int i = 0; i < numVertices; i++) {
        distances[i] = INF;
        previous[i] = UINT_MAX;
    }

    dijkstraCommon(graph, start, end, distances, previous, visited);

    printResults(graph, start, end, distances, previous);

    if (numVertices > SMALL_GRAPH_THRESHOLD) {
        free(distances);
        free(previous);
        free(visited);
    }
}

int main() {
    int N, S, F, M;
    char buffer[20];
    char* res = fgets(buffer, sizeof(buffer), stdin);
    if (res == NULL) {
        // oops
    }

    sscanf(buffer, "%d", &N);
    if (N < 0 || N > 5000) {
        printf("bad number of vertices\n");
        return 0;
    }

    res = fgets(buffer, sizeof(buffer), stdin);
    if (res == NULL) {
        // oops
    }

    sscanf(buffer, "%d %d", &S, &F);
    if (S < 1 || S > N || F < 1 || F > N) {
        printf("bad vertex\n");
        return 0;
    }

    res = fgets(buffer, sizeof(buffer), stdin);
    if (res == NULL) {
        // oops
    }

    sscanf(buffer, "%d", &M);
    if (M < 0 || M > N * (N - 1) / 2) {
        printf("bad number of edges\n");
        return 0;
    }

    Graph* graph = createGraph(N);
    if (!graph) {
        return 0;
    }

    for (int i = 0; i < M; i++) {
        int src, dest;
        long long weight;
        res = fgets(buffer, sizeof(buffer), stdin);
        if (res == NULL) {
            // oops
        }
        sscanf(buffer, "%d %d %lld", &src, &dest, &weight);
        if (src < 1 || src > N || dest < 1 || dest > N) {
            printf("bad vertex\n");
            for (int k = 0; k < N; k++)
                if (graph->adjLists[k].edges)
                    free(graph->adjLists[k].edges);
            free(graph->adjLists);
            free(graph);
            return 0;
        }
        if (weight < 0 || weight > INT_MAX) {
            printf("bad length\n");
            for (int k = 0; k < N; k++)
                if (graph->adjLists[k].edges)
                    free(graph->adjLists[k].edges);
            free(graph->adjLists);
            free(graph);
            return 0;
        }
        addEdge(graph, src, dest, weight);
    }

    dijkstra(graph, S, F);

    for (int i = 0; i < N; i++) {
        if (graph->adjLists[i].edges)
            free(graph->adjLists[i].edges);
    }
    free(graph->adjLists);
    free(graph);
    return 0;
}
