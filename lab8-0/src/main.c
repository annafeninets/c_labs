#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <tgmath.h>

#define MAX_N 5000
#define MAX_LENGTH UINT32_MAX
#define M_PI 3.14159265359

typedef struct {
    uint16_t u, v;
    uint32_t w;
} Edge;

static uint16_t parent[MAX_N];
static uint8_t rank[MAX_N];
unsigned component_count;

int find_parent(unsigned i) {
    if (parent[i] != i) {
        parent[i] = find_parent(parent[i]);
    }
    return parent[i];
}

void union_sets(unsigned x, unsigned y) {
    unsigned x_root = find_parent(x);
    unsigned y_root = find_parent(y);

    if (x_root == y_root) return;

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

void generate_svg(Edge* edges, unsigned edge_count, Edge* mst, unsigned mst_size, unsigned N) {
    FILE* fp = fopen("result.svg", "w");
    if (!fp) return;

    float radius = 200;
    float center_x = 250;
    float center_y = 250;

    // Находим максимальный вес для нормализации
    uint32_t max_weight = 0;
    for (unsigned i = 0; i < edge_count; i++) {
        if (edges[i].w > max_weight) max_weight = edges[i].w;
    }

    fprintf(fp, "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n");
    fprintf(fp, "<svg width=\"500\" height=\"500\" xmlns=\"http://www.w3.org/2000/svg\">\n");

    // Определение анимации
    fprintf(fp, "<style>\n");
    fprintf(fp, "  .mst-edge { animation: pulse 2s infinite; }\n");
    fprintf(fp, "  @keyframes pulse {\n");
    fprintf(fp, "    0%% { stroke-opacity: 1; }\n");
    fprintf(fp, "    50%% { stroke-opacity: 0.5; }\n");
    fprintf(fp, "    100%% { stroke-opacity: 1; }\n");
    fprintf(fp, "  }\n");
    fprintf(fp, "</style>\n");

    // Все рёбра серым цветом с весами
    for (unsigned i = 0; i < edge_count; i++) {
        float x1 = center_x + radius * cos(2 * M_PI * edges[i].u / N);
        float y1 = center_y + radius * sin(2 * M_PI * edges[i].u / N);
        float x2 = center_x + radius * cos(2 * M_PI * edges[i].v / N);
        float y2 = center_y + radius * sin(2 * M_PI * edges[i].v / N);

        fprintf(fp, "<line x1=\"%.1f\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\" "
                "stroke=\"gray\" stroke-width=\"1\" opacity=\"0.3\"/>\n",
                x1, y1, x2, y2);

        // Вес ребра в середине
        float text_x = (x1 + x2) / 2;
        float text_y = (y1 + y2) / 2;
        fprintf(fp, "<text x=\"%.1f\" y=\"%.1f\" font-size=\"10\" fill=\"gray\" "
                "text-anchor=\"middle\">%u</text>\n",
                text_x, text_y, edges[i].w);
    }

    // Рёбра MST с градацией цвета и толщины
    for (unsigned i = 0; i < mst_size; i++) {
        float x1 = center_x + radius * cos(2 * M_PI * (mst[i].u-1) / N);
        float y1 = center_y + radius * sin(2 * M_PI * (mst[i].u-1) / N);
        float x2 = center_x + radius * cos(2 * M_PI * (mst[i].v-1) / N);
        float y2 = center_y + radius * sin(2 * M_PI * (mst[i].v-1) / N);

        // Нормализованная толщина (от 2 до 6)
        float thickness = 2 + 4 * ((float)mst[i].w / max_weight);

        // Цвет от красного (малый вес) к синему (большой вес)
        int r = 255 * (1 - (float)mst[i].w / max_weight);
        int b = 255 * ((float)mst[i].w / max_weight);

        fprintf(fp, "<line x1=\"%.1f\" y1=\"%.1f\" x2=\"%.1f\" y2=\"%.1f\" "
                "stroke=\"rgb(%d,0,%d)\" stroke-width=\"%.1f\" class=\"mst-edge\"/>\n",
                x1, y1, x2, y2, r, b, thickness);

        // Вес ребра
        float text_x = (x1 + x2) / 2;
        float text_y = (y1 + y2) / 2;
        fprintf(fp, "<text x=\"%.1f\" y=\"%.1f\" font-size=\"12\" fill=\"white\" "
                "text-anchor=\"middle\">%u</text>\n",
                text_x, text_y, mst[i].w);
    }

    // Вершины
    for (unsigned i = 0; i < N; i++) {
        float x = center_x + radius * cos(2 * M_PI * i / N);
        float y = center_y + radius * sin(2 * M_PI * i / N);
        fprintf(fp, "<circle cx=\"%.1f\" cy=\"%.1f\" r=\"5\" fill=\"black\"/>\n", x, y);
        fprintf(fp, "<text x=\"%.1f\" y=\"%.1f\" font-size=\"12\" fill=\"white\" "
                "text-anchor=\"middle\" dy=\"4\">%u</text>\n",
                x, y, i+1);
    }

    fprintf(fp, "</svg>");
    fclose(fp);
}

int main(int argc, char* argv[]) {
    unsigned N, M;
    int generate_graph = (argc > 1 && strcmp(argv[1], "-g") == 0);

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

    if (component_count != 1) {
        printf("no spanning tree\n");
    } else {
        for (unsigned i = 0; i < mst_size; i++) {
            printf("%u %u\n", mst[i].u, mst[i].v);
        }
        if (generate_graph) {
            generate_svg(edges, edge_count, mst, mst_size, N);
        }
    }

    free(edges);
    free(mst);
    return 0;
}
