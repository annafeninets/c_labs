#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define MAX_N 5000
#define MAX_LENGTH UINT32_MAX

typedef struct {
    uint16_t u, v;
    uint32_t w;
} Edge;

static uint16_t parent[MAX_N];
static uint8_t rank[MAX_N];
unsigned component_count;

int find_parent(unsigned i) {
    if (parent[i] != i) {
        parent[i] = find_parent(parent[i]);  // Сжатие пути
    }
    return parent[i];
}

void union_sets(unsigned x, unsigned y) {
    unsigned x_root = find_parent(x);
    unsigned y_root = find_parent(y);

    if (x_root == y_root) return;  // Уже в одном множестве

    if (rank[x_root] < rank[y_root]) {
        parent[x_root] = y_root;
    } else if (rank[x_root] > rank[y_root]) {
        parent[y_root] = x_root;
    } else {
        parent[y_root] = x_root;
        rank[x_root]++;
    }
    component_count--;
}

int compare(const void* a, const void* b) {
    return ((Edge*)a)->w - ((Edge*)b)->w;
}

int main() {
    unsigned N, M;

    if (scanf("%u", &N) != 1) {
        printf("bad number of lines\n");
        return 0;
    }
    if (N > MAX_N) {
        printf("bad number of vertices\n");
        return 0;
    }

    if (scanf("%u", &M) != 1) {
        printf("bad number of lines\n");
        return 0;
    }
    if (M > N * (N - 1) / 2) {
        printf("bad number of edges\n");
        return 0;
    }

    Edge* edges = (Edge*)malloc(M * sizeof(Edge));
    if (!edges) {
        printf("memory allocation failed\n");
        return 0;
    }

    unsigned edge_count = 0;
    for (unsigned i = 0; i < M; i++) {
        uint16_t u, v;
        unsigned long long w;

        if (scanf("%hu %hu %llu", &u, &v, &w) != 3) {
            printf("bad number of lines\n");
            free(edges);
            return 0;
        }

        if (u < 1 || u > N || v < 1 || v > N) {
            printf("bad vertex\n");
            free(edges);
            return 0;
        }

        if (w > MAX_LENGTH) {
            printf("bad length\n");
            free(edges);
            return 0;
        }

        edges[edge_count].u = u - 1;
        edges[edge_count].v = v - 1;
        edges[edge_count].w = w;
        edge_count++;
    }

    if (N == 0 || (N > 1 && edge_count < N - 1)) {
        printf("no spanning tree\n");
        free(edges);
        return 0;
    }

    if (N == 1) {
        free(edges);
        return 0;
    }

    qsort(edges, edge_count, sizeof(Edge), compare);

    for (unsigned i = 0; i < N; i++) {
        parent[i] = i;
        rank[i] = 0;
    }
    component_count = N;

    Edge* mst = (Edge*)malloc((N-1) * sizeof(Edge));
    if (!mst) {
        printf("memory allocation failed\n");
        free(edges);
        return 0;
    }

    unsigned mst_size = 0;

    for (unsigned i = 0; i < edge_count && mst_size < N-1; i++) {
        if (find_parent(edges[i].u) != find_parent(edges[i].v)) {
            union_sets(edges[i].u, edges[i].v);
            mst[mst_size].u = edges[i].u + 1;
            mst[mst_size].v = edges[i].v + 1;
            mst[mst_size].w = edges[i].w;
            mst_size++;
        }
    }

    // Проверка связности графа
    if (component_count != 1) {
        printf("no spanning tree\n");
    } else {
        for (unsigned i = 0; i < mst_size; i++) {
            printf("%u %u\n", mst[i].u, mst[i].v);
        }
    }

    free(edges);
    free(mst);
    return 0;
}
