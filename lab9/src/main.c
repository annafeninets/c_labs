#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#define MAX_VERTICES 5000
#define INF UINT_MAX
#define INITIAL_CAPACITY 1

typedef struct __attribute__((packed)) {
    unsigned int vertex : 13;  
    unsigned int weight : 31;  
} Edge;

typedef struct {
    Edge* edges;
    unsigned int size;
    unsigned int capacity;
} AdjList;

typedef struct {
    AdjList* adjLists;
    unsigned int numVertices;
} Graph;

Graph* createGraph(int numVertices) {
    Graph* graph = (Graph*)malloc(sizeof(Graph));
    if (!graph) return NULL;
    
    graph->numVertices = numVertices;
    graph->adjLists = (AdjList*)malloc(numVertices * sizeof(AdjList));
    if (!graph->adjLists) {
        free(graph);
        return NULL;
    }
    
    for (int i = 0; i < numVertices; i++) {
        graph->adjLists[i].edges = (Edge*)malloc(INITIAL_CAPACITY * sizeof(Edge));
        if (!graph->adjLists[i].edges) {
            for (int j = 0; j < i; j++) {
                free(graph->adjLists[j].edges);
            }
            free(graph->adjLists);
            free(graph);
            return NULL;
        }
        graph->adjLists[i].size = 0;
        graph->adjLists[i].capacity = INITIAL_CAPACITY;
    }
    return graph;
}

void addEdge(Graph* graph, int src, int dest, unsigned int weight) {
    AdjList* list = &graph->adjLists[src - 1];
    if (list->size == list->capacity) {
        unsigned int newCapacity = list->capacity * 2;
        Edge* newEdges = (Edge*)realloc(list->edges, newCapacity * sizeof(Edge));
        if (!newEdges) return;
        list->edges = newEdges;
        list->capacity = newCapacity;
    }
    list->edges[list->size].vertex = dest - 1;
    list->edges[list->size].weight = weight;
    list->size++;

    list = &graph->adjLists[dest - 1];
    if (list->size == list->capacity) {
        unsigned int newCapacity = list->capacity * 2;
        Edge* newEdges = (Edge*)realloc(list->edges, newCapacity * sizeof(Edge));
        if (!newEdges) return;
        list->edges = newEdges;
        list->capacity = newCapacity;
    }
    list->edges[list->size].vertex = src - 1;
    list->edges[list->size].weight = weight;
    list->size++;
}

void dijkstra(Graph* graph, int start, int end) {
    int numVertices = graph->numVertices;
    unsigned int distances[numVertices];
    int previous[numVertices];
    unsigned char visited[(numVertices + 7) / 8];

    for (int i = 0; i < numVertices; i++) {
        distances[i] = INF;
        previous[i] = -1;
    }
    distances[start - 1] = 0;
    previous[start - 1] = start - 1;
    memset(visited, 0, (numVertices + 7) / 8);

    for (int i = 0; i < numVertices; i++) {
        int u = -1;
        for (int j = 0; j < numVertices; j++) {
            if (!(visited[j / 8] & (1 << (j % 8))) && (u == -1 || distances[j] < distances[u])) {
                u = j;
            }
        }

        if (u == -1 || distances[u] == INF) break;

        visited[u / 8] |= (1 << (u % 8));

        for (unsigned int j = 0; j < graph->adjLists[u].size; j++) {
            int v = graph->adjLists[u].edges[j].vertex;
            unsigned int weight = graph->adjLists[u].edges[j].weight;

            if (!(visited[v / 8] & (1 << (v % 8)))) {
                unsigned int newDist = (distances[u] == INF || weight > INF - distances[u]) 
                    ? INF : distances[u] + weight;
                if (newDist < distances[v] || (distances[v] == INF && previous[v] == -1)) {
                    distances[v] = newDist;
                    previous[v] = u;
                }
            }
        }
    }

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

    if (distances[end - 1] == INF && start != end) {
        printf("no path\n");
    } else {
        int path[numVertices];
        int pathLength = 0, current = end - 1;
        while (current != -1 && pathLength < numVertices) {
            path[pathLength++] = current + 1;
            if (current == previous[current]) break;
            current = previous[current];
        }

        int overflowCount = 0;
        for (unsigned int i = 0; i < graph->adjLists[end - 1].size; i++) {
            int neighbor = graph->adjLists[end - 1].edges[i].vertex;
            if (distances[neighbor] > (unsigned int)INT_MAX - graph->adjLists[end - 1].edges[i].weight) {
                overflowCount++;
                if (overflowCount >= 2) break;
            }
        }

        if (overflowCount >= 2 && pathLength > 2) {
            printf("overflow\n");
        } else {
            for (int i = 0; i < pathLength; i++) {
                printf("%d ", path[i]);
            }
            printf("\n");
        }
    }
}

int main() {
    int N, S, F, M;
    char buffer[100];

    if (!fgets(buffer, sizeof(buffer), stdin) || sscanf(buffer, "%d", &N) != 1 || N < 0 || N > MAX_VERTICES) {
        printf("bad number of vertices\n");
        return 0;
    }

    if (!fgets(buffer, sizeof(buffer), stdin) || sscanf(buffer, "%d %d", &S, &F) != 2 || 
        S < 1 || S > N || F < 1 || F > N) {
        printf("bad vertex\n");
        return 0;
    }

    if (!fgets(buffer, sizeof(buffer), stdin) || sscanf(buffer, "%d", &M) != 1 || 
        M < 0 || M > N * (N - 1) / 2) {
        printf("bad number of edges\n");
        return 0;
    }

    Graph* graph = createGraph(N);
    if (!graph) {
        printf("memory allocation failed\n");
        return 0;
    }

    for (int i = 0; i < M; i++) {
        int src, dest;
        long long weight;
        if (!fgets(buffer, sizeof(buffer), stdin) || sscanf(buffer, "%d %d %lld", &src, &dest, &weight) != 3) {
            printf("bad input\n");
            goto cleanup;
        }
        if (src < 1 || src > N || dest < 1 || dest > N) {
            printf("bad vertex\n");
            goto cleanup;
        }
        if (weight < 0 || weight > INT_MAX) {
            printf("bad length\n");
            goto cleanup;
        }
        addEdge(graph, src, dest, (unsigned int)weight);
    }

    dijkstra(graph, S, F);

cleanup:
    for (int i = 0; i < N; i++) {
        free(graph->adjLists[i].edges);
    }
    free(graph->adjLists);
    free(graph);
    return 0;
}
