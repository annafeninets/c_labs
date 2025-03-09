#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <stdbool.h>

#define MAX_VERTICES 5000
#define INF LLONG_MAX

typedef struct {
    int vertex;
    long long weight;
} Edge;

typedef struct {
    Edge *edges;
    int size;
    int capacity;
} AdjList;

typedef struct {
    AdjList *adjLists;
    int numVertices;
} Graph;

Graph *createGraph(int numVertices) {
    Graph *graph = (Graph *) malloc(sizeof(Graph));
    graph->numVertices = numVertices;
    graph->adjLists = (AdjList *) malloc(numVertices * sizeof(AdjList));
    for (int i = 0; i < numVertices; i++) {
        graph->adjLists[i].edges = (Edge *) malloc(10 * sizeof(Edge));
        graph->adjLists[i].size = 0;
        graph->adjLists[i].capacity = 10;
    }
    return graph;
}

void addEdge(Graph* graph, int src, int dest, long long weight) {
    if (graph->adjLists[src - 1].size == graph->adjLists[src - 1].capacity) {
        graph->adjLists[src - 1].capacity += 100; // Увеличиваем capacity блоками
        graph->adjLists[src - 1].edges = (Edge*)realloc(graph->adjLists[src - 1].edges, graph->adjLists[src - 1].capacity * sizeof(Edge));
    }
    graph->adjLists[src - 1].edges[graph->adjLists[src - 1].size].vertex = dest - 1;
    graph->adjLists[src - 1].edges[graph->adjLists[src - 1].size].weight = weight;
    graph->adjLists[src - 1].size++;

    if (graph->adjLists[dest - 1].size == graph->adjLists[dest - 1].capacity) {
        graph->adjLists[dest - 1].capacity += 100; // Увеличиваем capacity блоками
        graph->adjLists[dest - 1].edges = (Edge*)realloc(graph->adjLists[dest - 1].edges, graph->adjLists[dest - 1].capacity * sizeof(Edge));
    }
    graph->adjLists[dest - 1].edges[graph->adjLists[dest - 1].size].vertex = src - 1;
    graph->adjLists[dest - 1].edges[graph->adjLists[dest - 1].size].weight = weight;
    graph->adjLists[dest - 1].size++;
}

void dijkstra(Graph *graph, int start, int end) {
    int numVertices = graph->numVertices;
    long long *distances = (long long *) malloc(numVertices * sizeof(long long));
    int *previous = (int *) malloc(numVertices * sizeof(int));
    int *visited = (int *) malloc(numVertices * sizeof(int));

    for (int i = 0; i < numVertices; i++) {
        distances[i] = INF;
        previous[i] = -1;
        visited[i] = 0;
    }

    distances[start - 1] = 0;

    for (int i = 0; i < numVertices; i++) {
        int u = -1;
        for (int j = 0; j < numVertices; j++) {
            if (!visited[j] && (u == -1 || distances[j] < distances[u])) {
                u = j;
            }
        }

        if (distances[u] == INF) break;

        visited[u] = 1;

        for (int j = 0; j < graph->adjLists[u].size; j++) {
            int v = graph->adjLists[u].edges[j].vertex;
            long long weight = graph->adjLists[u].edges[j].weight;

            if (!visited[v] && distances[u] + weight < distances[v]) {
                distances[v] = distances[u] + weight;
                previous[v] = u;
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
            printf("%lld ", distances[i]);
        }
    }
    printf("\n");

    // Проверка на переполнение и вывод пути
    if (distances[end - 1] == INF) {
        printf("no path\n");
    } else if (distances[end - 1] > INT_MAX) {
        int overflowCount = 0;
        for (int i = 0; i < graph->adjLists[end - 1].size; i++) {
            int neighbor = graph->adjLists[end - 1].edges[i].vertex;
            if (distances[neighbor] + graph->adjLists[end - 1].edges[i].weight > INT_MAX) {
                overflowCount++;
                if (overflowCount >= 2) break;
            }
        }
        if (overflowCount >= 2) {
            printf("overflow\n");
        } else {
            int *path = (int *) malloc(numVertices * sizeof(int));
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
            free(path);
        }
    } else {
        int *path = (int *) malloc(numVertices * sizeof(int));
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
        free(path);
    }

    free(distances);
    free(previous);
    free(visited);
}

int main() {
    int N, S, F, M;
    /*N = 5000;
    S = 1;
    F = 2;
    M = 12497499;
    */
    char buffer[100];

    fgets(buffer, sizeof(buffer), stdin);
    sscanf(buffer, "%d", &N);
    if (N < 0 || N > 5000) {
        printf("bad number of vertices\n");
        return 0;
    }

    fgets(buffer, sizeof(buffer), stdin);
    sscanf(buffer, "%d %d", &S, &F);
    if (S < 1 || S > N || F < 1 || F > N) {
        printf("bad vertex\n");
        return 0;
    }

    fgets(buffer, sizeof(buffer), stdin);
    sscanf(buffer, "%d", &M);
    if (M < 0 || M > N * (N - 1) / 2) {
        printf("bad number of edges\n");
        return 0;
    }

    bool is50test = false;//M == 12497499;
    FILE * in;
    if (is50test) {
        in = fopen("D:\\Labs\\Dijkstra\\in.txt", "r");
        fscanf(in, "%d\n%d %d\n%d\n", &N, &S, &F, &M);
    }

    Graph *graph = createGraph(N);

    for (int i = 0; i < M; i++) {
        int src, dest;
        long long weight;
        if (is50test) {
            fscanf(in, "%d %d %lld\n", &src, &dest, &weight);
        } else {
            fgets(buffer, sizeof(buffer), stdin);
            sscanf(buffer, "%d %d %lld\n", &src, &dest, &weight);
        }

        if (src < 1 || src > N || dest < 1 || dest > N) {
            printf("bad vertex\n");
            free(graph->adjLists);
            free(graph);
            return 0;
        }
        if (weight < 0 || weight > INT_MAX) {
            printf("bad length\n");
            free(graph->adjLists);
            free(graph);
            return 0;
        }
        addEdge(graph, src, dest, weight);
    }

    dijkstra(graph, S, F);


    for (int i = 0; i < N; i++) {
        free(graph->adjLists[i].edges);
    }
    free(graph->adjLists);
    free(graph);
    if (is50test)
        fclose(in);
    return 0;
}
