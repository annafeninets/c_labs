#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <stdint.h>

#define MAX_VERTICES 5000
#define INF UINT_MAX

typedef struct {
    uint32_t** adjMatrix; 
    unsigned int numVertices;
} Graph;

Graph* createGraph(int numVertices) {
    Graph* graph = (Graph*)malloc(sizeof(Graph));
    if (!graph) return NULL;

    graph->numVertices = numVertices;
    graph->adjMatrix = (uint32_t**)malloc(numVertices * sizeof(uint32_t*));
    if (!graph->adjMatrix) {
        free(graph);
        return NULL;
    }

    for (int i = 0; i < numVertices; i++) {
        graph->adjMatrix[i] = (uint32_t*)malloc(numVertices * sizeof(uint32_t));
        if (!graph->adjMatrix[i]) {
            for (int j = 0; j < i; j++) {
                free(graph->adjMatrix[j]);
            }
            free(graph->adjMatrix);
            free(graph);
            return NULL;
        }
        for (int j = 0; j < numVertices; j++) {
            graph->adjMatrix[i][j] = (i == j) ? 0 : INF; 
        }
    }
    return graph;
}

void addEdge(Graph* graph, int src, int dest, unsigned int weight) {
    graph->adjMatrix[src - 1][dest - 1] = weight;
    graph->adjMatrix[dest - 1][src - 1] = weight; 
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

        for (int v = 0; v < numVertices; v++) {
            if (!(visited[v / 8] & (1 << (v % 8))) && graph->adjMatrix[u][v] != INF) {
                unsigned int weight = graph->adjMatrix[u][v];
                unsigned int newDist = (distances[u] == INF || weight > INF - distances[u])
                    ? INF : distances[u] + weight;
                if (newDist < distances[v] || (distances[v] == INF && previous[v] == -1)) {
                    distances[v] = newDist;
                    previous[v] = u;
                }
            }
        }
    }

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

    // Проверка пути и переполнения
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
        for (int i = 0; i < numVertices; i++) {
            if (graph->adjMatrix[end - 1][i] != INF && graph->adjMatrix[end - 1][i] != 0) {
                if (distances[i] > (unsigned int)INT_MAX - graph->adjMatrix[end - 1][i]) {
                    overflowCount++;
                    if (overflowCount >= 2) break;
                }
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
        free(graph->adjMatrix[i]);
    }
    free(graph->adjMatrix);
    free(graph);
    return 0;
}
