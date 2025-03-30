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
        graph->adjMatrix[i] = (uint32_t*)calloc(numVertices, sizeof(uint32_t));
        if (!graph->adjMatrix[i]) {
            for (int j = 0; j < i; j++) free(graph->adjMatrix[j]);
            free(graph->adjMatrix);
            free(graph);
            return NULL;
        }
    }
    return graph;
}

void addEdge(Graph* graph, int src, int dest, unsigned int weight) {
    graph->adjMatrix[src - 1][dest - 1] = weight;
    graph->adjMatrix[dest - 1][src - 1] = weight;
}

void dijkstra(Graph* graph, int start, int end, FILE* htmlFile) {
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
            if (!(visited[v / 8] & (1 << (v % 8))) && graph->adjMatrix[u][v] != 0) {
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

    for (int i = 0; i < numVertices; i++) {
        if (distances[i] == INF) printf("oo ");
        else if (distances[i] > INT_MAX) printf("INT_MAX+ ");
        else printf("%u ", distances[i]);
    }
    printf("\n");

    int path[numVertices];
    int pathLength = 0;
    if (distances[end - 1] == INF && start != end) {
        printf("no path\n");
    } else {
        int current = end - 1;
        while (current != -1 && pathLength < numVertices) {
            path[pathLength++] = current + 1;
            if (current == previous[current]) break;
            current = previous[current];
        }

        int overflowCount = 0;
        for (int i = 0; i < numVertices; i++) {
            if (graph->adjMatrix[end - 1][i] != 0) {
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

    if (htmlFile) {
        int pathEdges[numVertices][numVertices];
        memset(pathEdges, 0, sizeof(pathEdges));
        if (distances[end - 1] != INF || start == end) {
            for (int i = 0; i < pathLength - 1; i++) {
                int src = path[i] - 1;
                int dest = path[i + 1] - 1;
                pathEdges[src][dest] = 1;
                pathEdges[dest][src] = 1;
            }
        }

        fprintf(htmlFile, "<!DOCTYPE html>\n<html>\n<head>\n<title>Dijkstra Result</title>\n");
        fprintf(htmlFile, "<link href=\"https://fonts.googleapis.com/css2?family=Roboto:wght@400&display=swap\" rel=\"stylesheet\">\n");
        fprintf(htmlFile, "<link href=\"https://fonts.googleapis.com/css2?family=Playwrite+HU:wght@400&display=swap\" rel=\"stylesheet\">\n");
        fprintf(htmlFile, "<style>\n");
        fprintf(htmlFile, "body { background-image: url('back1.jpg'); background-size: 1300px 600px; background-repeat: no-repeat; }\n");
        fprintf(htmlFile, "table.adj-matrix { border-collapse: collapse; margin-left: 750px; margin-top: 30px; }\n");
        fprintf(htmlFile, "table.distances { border-collapse: collapse; margin-left: 200px; margin-top: 40px; }\n");
        fprintf(htmlFile, "td, th { border: 1px solid black; padding: 5px; text-align: center; }\n");
        fprintf(htmlFile, "th { background-color: #8f6d6d; }\n");
        fprintf(htmlFile, "td { background-color: #f0f0f0; }\n");
        // Стиль для рёбер пути
        fprintf(htmlFile, ".path-edge { background-color: rgba(209, 168, 168, 0.73); }\n");
        fprintf(htmlFile, "th { font-family: 'Roboto', sans-serif; }\n");
        fprintf(htmlFile, "h2.adj-matrix { color: #333; margin-left: 800px; margin-top: 30px; }\n");
        fprintf(htmlFile, "h2 { font-family: 'Playwrite HU', cursive; }\n");
        fprintf(htmlFile, "h2.distances { color: rgba(103, 65, 65, 0.86); margin-left: 130px; margin-top: 60px; }\n");
        fprintf(htmlFile, "</style>\n</head>\n<body>\n");

        fprintf(htmlFile, "<h2 class=\"adj-matrix\">Adjacency Matrix</h2>\n<table class=\"adj-matrix\">\n<tr><th></th>");
        for (int i = 0; i < numVertices; i++) fprintf(htmlFile, "<th>%d</th>", i + 1);
        fprintf(htmlFile, "</tr>\n");
        for (int i = 0; i < numVertices; i++) {
            fprintf(htmlFile, "<tr><th>%d</th>", i + 1);
            for (int j = 0; j < numVertices; j++) {
                if (pathEdges[i][j]) {
                    fprintf(htmlFile, "<td class=\"path-edge\">");
                } else {
                    fprintf(htmlFile, "<td>");
                }
                if (graph->adjMatrix[i][j] == 0 && i != j) fprintf(htmlFile, "INF");
                else fprintf(htmlFile, "%u", graph->adjMatrix[i][j]);
                fprintf(htmlFile, "</td>");
            }
            fprintf(htmlFile, "</tr>\n");
        }
        fprintf(htmlFile, "</table>\n");

        fprintf(htmlFile, "<h2 class=\"distances\">Distances from Start Vertex %d</h2>\n<table class=\"distances\">\n<tr><th>Vertex</th><th>Distance</th></tr>\n", start);
        for (int i = 0; i < numVertices; i++) {
            fprintf(htmlFile, "<tr><td>%d</td><td>", i + 1);
            if (distances[i] == INF) fprintf(htmlFile, "INF");
            else if (distances[i] > INT_MAX) fprintf(htmlFile, "INT_MAX+");
            else fprintf(htmlFile, "%u", distances[i]);
            fprintf(htmlFile, "</td></tr>\n");
        }
        fprintf(htmlFile, "</table>\n</body>\n</html>");
    }
}

int main(int argc, char* argv[]) {
    int N, S, F, M;
    char buffer[100];
    FILE* htmlFile = NULL;

    if (argc == 3 && strcmp(argv[1], "-p") == 0) {
        htmlFile = fopen(argv[2], "w");
        if (!htmlFile) {
            printf("Failed to open file %s\n", argv[2]);
            return 1;
        }
    }

    if (!fgets(buffer, sizeof(buffer), stdin) || sscanf(buffer, "%d", &N) != 1 || N < 0 || N > MAX_VERTICES) {
        printf("bad number of vertices\n");
        if (htmlFile) fclose(htmlFile);
        return 0;
    }

    if (!fgets(buffer, sizeof(buffer), stdin) || sscanf(buffer, "%d %d", &S, &F) != 2 ||
        S < 1 || S > N || F < 1 || F > N) {
        printf("bad vertex\n");
        if (htmlFile) fclose(htmlFile);
        return 0;
    }

    if (!fgets(buffer, sizeof(buffer), stdin) || sscanf(buffer, "%d", &M) != 1 ||
        M < 0 || M > N * (N - 1) / 2) {
        printf("bad number of edges\n");
        if (htmlFile) fclose(htmlFile);
        return 0;
    }

    Graph* graph = createGraph(N);
    if (!graph) {
        printf("memory allocation failed\n");
        if (htmlFile) fclose(htmlFile);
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

    dijkstra(graph, S, F, htmlFile);

cleanup:
    for (int i = 0; i < N; i++) {
        free(graph->adjMatrix[i]);
    }
    free(graph->adjMatrix);
    free(graph);
    if (htmlFile) fclose(htmlFile);
    return 0;
}
