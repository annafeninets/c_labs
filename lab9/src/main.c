#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

#define MAX_VERTICES 5000
#define INF UINT_MAX

typedef struct {
    unsigned int vertex : 13;
    unsigned int weight : 31;
} Edge;

typedef struct {
    Edge* edges;
    unsigned int size : 13;
    unsigned int capacity : 13;
} AdjList;

typedef struct {
    AdjList* adjLists;
    Edge* edgePool;
    unsigned int numVertices : 13;
} Graph;

Graph* createGraph(int numVertices, int numEdges) {
    Graph* graph = (Graph*)malloc(sizeof(Graph));
    if (!graph) {
        printf("Memory allocation failed for graph\n");
        return NULL;
    }
    graph->numVertices = numVertices;
    
    graph->adjLists = (AdjList*)calloc(numVertices, sizeof(AdjList));
    if (!graph->adjLists) {
        printf("Memory allocation failed for adjLists\n");
        free(graph);
        return NULL;
    }
    graph->edgePool = (Edge*)malloc(2 * numEdges * sizeof(Edge));
    if (!graph->edgePool) {
        printf("Memory allocation failed for edgePool\n");
        free(graph->adjLists);
        free(graph);
        return NULL;
    }
    
    int edgesPerVertex = (2 * numEdges) / numVertices + 1;
    Edge* current = graph->edgePool;
    for (int i = 0; i < numVertices; i++) {
        graph->adjLists[i].edges = current;
        graph->adjLists[i].size = 0;
        graph->adjLists[i].capacity = edgesPerVertex;
        current += edgesPerVertex;
    }
    
    return graph;
}

void addEdge(Graph* graph, int src, int dest, long long weight) {
    int srcIdx = src - 1;
    int destIdx = dest - 1;
    
    AdjList* srcList = &graph->adjLists[srcIdx];
    if (srcList->size < srcList->capacity) {
        srcList->edges[srcList->size].vertex = destIdx;
        srcList->edges[srcList->size].weight = (unsigned int)weight;
        srcList->size++;
    }
    
    AdjList* destList = &graph->adjLists[destIdx];
    if (destList->size < destList->capacity) {
        destList->edges[destList->size].vertex = srcIdx;
        destList->edges[destList->size].weight = (unsigned int)weight;
        destList->size++;
    }
}

int dijkstra(Graph* graph, int start, int end) {
    int numVertices = graph->numVertices;
    unsigned int* distances = (unsigned int*)malloc(numVertices * sizeof(unsigned int));
    int* previous = (int*)malloc(numVertices * sizeof(int));
    unsigned char* visited = (unsigned char*)calloc((numVertices + 7) / 8, sizeof(unsigned char));
    int* path = (int*)malloc(numVertices * sizeof(int));

    if (!distances || !previous || !visited || !path) {
        printf("Memory allocation failed in dijkstra\n");
        free(distances);
        free(previous);
        free(visited);
        free(path);
        return 0; // Changed from 1 to 0
    }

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
        if (u == -1 || distances[u] == INF) break;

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

    for (int i = 0; i < numVertices; i++) {
        if (distances[i] == INF) printf("oo ");
        else if (distances[i] > INT_MAX) printf("INT_MAX+ ");
        else printf("%u ", distances[i]);
    }
    printf("\n");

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
            int pathLength = 0;
            int current = end - 1;
            while (current != -1) {
                path[pathLength++] = current + 1;
                current = previous[current];
            }
            for (int i = 0; i < pathLength; i++) { // Forward printing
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
        for (int i = 0; i < pathLength; i++) { // Forward printing
            printf("%d ", path[i]);
        }
        printf("\n");
    }

    free(distances);
    free(previous);
    free(visited);
    free(path);
    return 0;
}

int main() {
    int N, S, F, M;
    char buffer[100];
    Graph* graph = NULL;

    if (!fgets(buffer, sizeof(buffer), stdin)) {
        printf("Error: Failed to read number of vertices\n");
        return 0; // Changed from 1 to 0
    }
    if (sscanf(buffer, "%d", &N) != 1 || N < 0 || N > MAX_VERTICES) {
        printf("bad number of vertices\n");
        return 0; // Changed from 1 to 0
    }

    if (!fgets(buffer, sizeof(buffer), stdin)) {
        printf("Error: Failed to read start and end vertices\n");
        return 0; // Changed from 1 to 0
    }
    if (sscanf(buffer, "%d %d", &S, &F) != 2 || S < 1 || S > N || F < 1 || F > N) {
        printf("bad vertex\n");
        return 0; // Changed from 1 to 0
    }

    if (!fgets(buffer, sizeof(buffer), stdin)) {
        printf("Error: Failed to read number of edges\n");
        return 0; // Changed from 1 to 0
    }
    if (sscanf(buffer, "%d", &M) != 1 || M < 0 || M > N * (N - 1) / 2) {
        printf("bad number of edges\n");
        return 0; // Changed from 1 to 0
    }

    graph = createGraph(N, M);
    if (!graph) {
        return 0; // Changed from 1 to 0
    }

    for (int i = 0; i < M; i++) {
        int src, dest;
        long long weight;
        if (!fgets(buffer, sizeof(buffer), stdin)) {
            printf("Error: Failed to read edge %d\n", i + 1);
            free(graph->edgePool);
            free(graph->adjLists);
            free(graph);
            return 0; // Changed from 1 to 0
        }
        if (sscanf(buffer, "%d %d %lld", &src, &dest, &weight) != 3) {
            printf("Error: Invalid edge format at line %d\n", i + 4);
            free(graph->edgePool);
            free(graph->adjLists);
            free(graph);
            return 0; // Changed from 1 to 0
        }
        if (src < 1 || src > N || dest < 1 || dest > N) {
            printf("bad vertex\n");
            free(graph->edgePool);
            free(graph->adjLists);
            free(graph);
            return 0; // Changed from 1 to 0
        }
        if (weight < 0 || weight > INT_MAX) {
            printf("bad length\n");
            free(graph->edgePool);
            free(graph->adjLists);
            free(graph);
            return 0; // Changed from 1 to 0
        }
        addEdge(graph, src, dest, weight);
    }

    if (dijkstra(graph, S, F) != 0) {
        free(graph->edgePool);
        free(graph->adjLists);
        free(graph);
        return 0; // Changed from 1 to 0
    }

    free(graph->edgePool);
    free(graph->adjLists);
    free(graph);
    return 0;
}
