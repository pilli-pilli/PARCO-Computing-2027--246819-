#include "graph.h"


typedef struct { int endpoint_a, endpoint_b; } Edge;


typedef struct { int vertex_id, degree; } VertexDegree;

static int cmp_edge(const void *p, const void *q) {
    const Edge *e1 = p, *e2 = q;
    if (e1->endpoint_a != e2->endpoint_a)
        return (e1->endpoint_a < e2->endpoint_a) ? -1 : 1;
    if (e1->endpoint_b != e2->endpoint_b)
        return (e1->endpoint_b < e2->endpoint_b) ? -1 : 1;
    return 0;
}

static int cmp_vertex_degree(const void *p, const void *q) {
    const VertexDegree *v1 = p, *v2 = q;
    if (v1->degree    != v2->degree)    return (v1->degree    < v2->degree) ? -1 : 1;
    if (v1->vertex_id != v2->vertex_id) return (v1->vertex_id < v2->vertex_id) ? -1 : 1;
    return 0;
}

CSRGraph *build_graph_degree_ordered(const char *filename) {
    FILE *fp = fopen(filename, "r");
    if (!fp) { perror("fopen"); return NULL; }


    long long capacity = 1024;
    long long num_edges = 0;
    int *src_arr = malloc(capacity * sizeof(int));
    int *dst_arr = malloc(capacity * sizeof(int));
    int max_vertex_id = -1;
    int u, v;

    while (fscanf(fp, "%d %d", &u, &v) == 2) {
        if (num_edges == capacity) {
            capacity *= 2;
            src_arr = realloc(src_arr, capacity * sizeof(int));
            dst_arr = realloc(dst_arr, capacity * sizeof(int));
        }
        src_arr[num_edges] = u;
        dst_arr[num_edges] = v;
        num_edges++;
        if (u > max_vertex_id) max_vertex_id = u;
        if (v > max_vertex_id) max_vertex_id = v;
    }
    fclose(fp);
    if (num_edges == 0) {
        free(src_arr); free(dst_arr);
        fprintf(stderr, "[pre] empty file or unreadable\n");
        return NULL;
    }
    int num_vertices = max_vertex_id + 1;
    fprintf(stderr, "[pre] letto %lld archi, vertici (max id + 1) = %d\n",
            num_edges, num_vertices);


    long long write_idx = 0;
    for (long long i = 0; i < num_edges; i++) {
        int a = src_arr[i], b = dst_arr[i];
        if (a == b) continue;
        if (a > b) { int t = a; a = b; b = t; }
        src_arr[write_idx] = a;
        dst_arr[write_idx] = b;
        write_idx++;
    }
    num_edges = write_idx;


    Edge *edge_buf = malloc(num_edges * sizeof(Edge));
    for (long long i = 0; i < num_edges; i++) {
        edge_buf[i].endpoint_a = src_arr[i];
        edge_buf[i].endpoint_b = dst_arr[i];
    }
    qsort(edge_buf, num_edges, sizeof(Edge), cmp_edge);

    write_idx = 0;
    for (long long i = 0; i < num_edges; i++) {
        if (write_idx > 0 &&
            edge_buf[i].endpoint_a == edge_buf[write_idx - 1].endpoint_a &&
            edge_buf[i].endpoint_b == edge_buf[write_idx - 1].endpoint_b) {
            continue;
        }
        edge_buf[write_idx++] = edge_buf[i];
    }
    num_edges = write_idx;
    fprintf(stderr, "[pre] dopo dedup + self-loop removal: %lld archi\n", num_edges);


    int *degree = calloc(num_vertices, sizeof(int));
    for (long long i = 0; i < num_edges; i++) {
        degree[edge_buf[i].endpoint_a]++;
        degree[edge_buf[i].endpoint_b]++;
    }


    VertexDegree *order_buf = malloc(num_vertices * sizeof(VertexDegree));
    for (int i = 0; i < num_vertices; i++) {
        order_buf[i].vertex_id = i;
        order_buf[i].degree = degree[i];
    }
    qsort(order_buf, num_vertices, sizeof(VertexDegree), cmp_vertex_degree);

    int *rank = malloc(num_vertices * sizeof(int));
    for (int pos = 0; pos < num_vertices; pos++) {
        rank[order_buf[pos].vertex_id] = pos;
    }


    Edge *oriented = malloc(num_edges * sizeof(Edge));
    for (long long i = 0; i < num_edges; i++) {
        int ra = rank[edge_buf[i].endpoint_a];
        int rb = rank[edge_buf[i].endpoint_b];
        if (ra < rb) { oriented[i].endpoint_a = ra; oriented[i].endpoint_b = rb; }
        else { oriented[i].endpoint_a = rb; oriented[i].endpoint_b = ra; }
    }
    qsort(oriented, num_edges, sizeof(Edge), cmp_edge);

    int *row_start = calloc(num_vertices + 1, sizeof(int));
    for (long long i = 0; i < num_edges; i++) {
        row_start[oriented[i].endpoint_a + 1]++;
    }
    for (int i = 1; i <= num_vertices; i++) {
        row_start[i] += row_start[i - 1];
    }

    int *neighbor_ids = malloc(num_edges * sizeof(int));
    int *next_position = malloc(num_vertices * sizeof(int));
    memcpy(next_position, row_start, num_vertices * sizeof(int));
    for (long long i = 0; i < num_edges; i++) {
        int src = oriented[i].endpoint_a;
        neighbor_ids[next_position[src]++] = oriented[i].endpoint_b;
    }


    free(next_position);
    free(oriented);
    free(edge_buf);
    free(order_buf);
    free(rank);
    free(degree);
    free(src_arr);
    free(dst_arr);

    CSRGraph *graph = malloc(sizeof(CSRGraph));
    graph->num_vertices = num_vertices;
    graph->num_undirected_edges = num_edges;
    graph->num_directed_edges = num_edges;
    graph->row_start = row_start;
    graph->neighbor_ids = neighbor_ids;
    return graph;
}

void print_graph_stats(const CSRGraph *graph) {
    fprintf(stderr,
            "[stats] vertici = %d | archi non orientati = %lld | archi orientati = %lld\n",
            graph->num_vertices,
            graph->num_undirected_edges,
            graph->num_directed_edges
	   );
}

void free_graph(CSRGraph *graph) {
    if (!graph) return;
    free(graph->row_start);
    free(graph->neighbor_ids);
    free(graph);
}
