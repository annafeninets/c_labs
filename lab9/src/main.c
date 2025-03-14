#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#define MAX_VERTICES 5000
#define INF UINT_MAX
#define SMALL_GRAPH_THRESHOLD 100

typedef struct __attribute__((packed)) {
    unsigned int vertex : 12;  
    unsigned int weight : 20;  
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

Edge smallGraphEdges[SMALL_GRAPH_THRESHOLD][SMALL_GRAPH_THRESHOLD * 2];
AdjList smallGraphAdjLists[SMALL_GRAPH_THRESHOLD];
Graph smallGraph;

Graph* createGraph(int numVertices) {
    Graph* graph;
    if (numVertices < SMALL_GRAPH_THRESHOLD) {
        graph = &smallGraph;
        graph->numVertices = numVertices;
        graph->adjLists = smallGraphAdjLists;
        for (int i = 0; i < numVertices; i++) {
            graph->adjLists[i].edges = smallGraphEdges[i];
            graph->adjLists[i].size = 0;
            graph->adjLists[i].capacity = SMALL_GRAPH_THRESHOLD * 2;
        }
    } else {
        graph = (Graph*)malloc(sizeof(Graph));
        graph->numVertices = numVertices;
        graph->adjLists = (AdjList*)malloc(numVertices * sizeof(AdjList));
        for (int i = 0; i < numVertices; i++) {
            graph->adjLists[i].edges = (Edge*)malloc(10 * sizeof(Edge));
            graph->adjLists[i].size = 0;
            graph->adjLists[i].capacity = 10;
        }
    }
    return graph;
}

void addEdge(Graph* graph, int src, int dest, long long weight) {
    if (weight > 1048575) {
        printf("bad length\n");
        return;
    }

    if (graph->adjLists[src - 1].size == graph->adjLists[src - 1].capacity) {
        if (graph->numVertices >= SMALL_GRAPH_THRESHOLD) {
            graph->adjLists[src - 1].capacity *= 2;
            graph->adjLists[src - 1].edges = (Edge*)realloc(graph->adjLists[src - 1].edges, graph->adjLists[src - 1].capacity * sizeof(Edge));
        }
    }
    graph->adjLists[src - 1].edges[graph->adjLists[src - 1].size].vertex = dest - 1;
    graph->adjLists[src - 1].edges[graph->adjLists[src - 1].size].weight = weight;
    graph->adjLists[src - 1].size++;

    if (graph->adjLists[dest - 1].size == graph->adjLists[dest - 1].capacity) {
        if (graph->numVertices >= SMALL_GRAPH_THRESHOLD) {
            graph->adjLists[dest - 1].capacity *= 2;
            graph->adjLists[dest - 1].edges = (Edge*)realloc(graph->adjLists[dest - 1].edges, graph->adjLists[dest - 1].capacity * sizeof(Edge));
        }
    }
    graph->adjLists[dest - 1].edges[graph->adjLists[dest - 1].size].vertex = src - 1;
    graph->adjLists[dest - 1].edges[graph->adjLists[dest - 1].size].weight = weight;
    graph->adjLists[dest - 1].size++;
}

void dijkstra(Graph* graph, int start, int end) {
    int numVertices = graph->numVertices;

    unsigned int* distances = (unsigned int*)malloc(numVertices * sizeof(unsigned int));
    int* previous = (int*)malloc(numVertices * sizeof(int));
    unsigned char* visited = (unsigned char*)calloc((numVertices + 7) / 8, sizeof(unsigned char));
    int* path = (int*)malloc(numVertices * sizeof(int));

    for (int i = 0; i < numVertices; i++) {
        distances[i] = INF;
        previous[i] = -1;
    }

    distances[start - 1] = 0;

    for (int i = 0; i < numVertices; i++) {
        int u = -1;
        for (int j = 0; j < numVertices; j++) {
            if (!(visited[j / 8] & (1 << (j % 8))) && (u == -1 || distances[j] < distances[u])) {
                u = j;
            }
        }

        if (distances[u] == INF) break;

        visited[u / 8] |= (1 << (u % 8));

        for (int j = 0; j < graph->adjLists[u].size; j++) {
            int v = graph->adjLists[u].edges[j].vertex;
            unsigned int weight = graph->adjLists[u].edges[j].weight;

            if (!(visited[v / 8] & (1 << (v % 8))) && distances[u] + weight < distances[v]) {
                distances[v] = distances[u] + weight;
                previous[v] = u;
            }
        }
    }

    // Вывод расстояний
    for (int i = 0; i < numVertices; i++) {
        if (distances[i] == INF) {
            printf("oo ");
        } else if (distances[i] > 1048575) {
            printf("INT_MAX+ ");
        } else {
            printf("%u ", distances[i]);
        }
    }
    printf("\n");

    // Проверка на переполнение и вывод пути
    if (distances[end - 1] == INF) {
        printf("no path\n");
    } else if (distances[end - 1] > 1048575) {
        int overflowCount = 0;
        for (int i = 0; i < graph->adjLists[end - 1].size; i++) {
            int neighbor = graph->adjLists[end - 1].edges[i].vertex;
            if (distances[neighbor] + graph->adjLists[end - 1].edges[i].weight > 1048575) {
                overflowCount++;
                if (overflowCount >= 2) break;
            }
        }
        if (overflowCount >= 2) {
            printf("overflow\n");
        } else {
            int pathLength = 0;
            int current = end - 1;
            while (current != -1) {
                path[pathLength++] = current + 1;
                current = previous[current];
            }
            for (int i = 0; i < pathLength; i++) {
                printf("%d ", path[i]);
            }
            printf("\n");
        }
    } else {
        int pathLength = 0;
        int current = end - 1;
        while (current != -1) {
            path[pathLength++] = current + 1;
            current = previous[current];
        }
        for (int i = 0; i < pathLength; i++) {
            printf("%d ", path[i]);
        }
        printf("\n");
    }
    free(distances);
    free(previous);
    free(visited);
    free(path);
}

int main() {
    int N, S, F, M;
    char buffer[100];

    char* res = fgets(buffer, sizeof(buffer), stdin);
    if (res == NULL) {
        // oops
        return 0;
    }

    sscanf(buffer, "%d", &N);
    if (N < 0 || N > 5000) {
        printf("bad number of vertices\n");
        return 0;
    }

    res = fgets(buffer, sizeof(buffer), stdin);
    if (res == NULL) {
        return 0;  //oops
    }

    sscanf(buffer, "%d %d", &S, &F);
    if (S < 1 || S > N || F < 1 || F > N) {
        printf("bad vertex\n");
        return 0;
    }

    res = fgets(buffer, sizeof(buffer), stdin);
    if (res == NULL) {
        // oops
        return 0;
    }

    sscanf(buffer, "%d", &M);
    if (M < 0 || M > N * (N - 1) / 2) {
        printf("bad number of edges\n");
        return 0;
    }

    Graph* graph = createGraph(N);

    for (int i = 0; i < M; i++) {
        int src, dest;
        long long weight;
        res = fgets(buffer, sizeof(buffer), stdin);
        if (res == NULL) {
            if (N >= SMALL_GRAPH_THRESHOLD) {
                for (int k = 0; k < N; k++) {
                    free(graph->adjLists[k].edges);
                }
                free(graph->adjLists);
                free(graph);
            }
            return 0;
        }
        sscanf(buffer, "%d %d %lld", &src, &dest, &weight);
        if (src < 1 || src > N || dest < 1 || dest > N) {
            printf("bad vertex\n");
            if (N >= SMALL_GRAPH_THRESHOLD) {
                for (int k = 0; k < N; k++) {
                    free(graph->adjLists[k].edges);
                }
                free(graph->adjLists);
                free(graph);
            }
            return 0;
        }
        if (weight < 0 || weight > 1048575) {
            printf("bad length\n");
            if (N >= SMALL_GRAPH_THRESHOLD) {
                for (int k = 0; k < N; k++) {
                    free(graph->adjLists[k].edges);
                }
                free(graph->adjLists);
                free(graph);
            }
            return 0;
        }
        addEdge(graph, src, dest, weight);
    }

    dijkstra(graph, S, F);

    if (N >= SMALL_GRAPH_THRESHOLD) {
        for (int i = 0; i < N; i++) {
            free(graph->adjLists[i].edges);
        }
        free(graph->adjLists);
        free(graph);
    }
    return 0;
}
