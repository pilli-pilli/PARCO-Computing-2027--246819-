#ifndef GRAPH_H
#define GRAPH_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>


typedef struct {
  int num_vertices;
  long long num_undirected_edges;   /* archi dopo dedup/self-loop removal */
  long long num_directed_edges;     /* archi orientati = lunghezza di neighbor_ids */
  int *row_start;
  int *neighbor_ids;
} CSRGraph;


CSRGraph *build_graph_degree_ordered(const char *filename);

void print_graph_stats(const CSRGraph *graph);
void free_graph(CSRGraph *graph);


long long merge_intersect(const int *list_a, int len_a, const int *list_b, int len_b);


long long count_triangles_bruteforce(const CSRGraph *graph);
long long count_triangles_seq(const CSRGraph *graph);
long long count_triangles_omp_static(const CSRGraph *graph, int chunk);
long long count_triangles_omp_dynamic(const CSRGraph *graph, int chunk);

long long binary_intersect(const int *sorted_list_a, int len_a, const int *sorted_list_b, int len_b);

long long count_triangles_omp_binary_static(const CSRGraph *graph, int chunk);
long long count_triangles_omp_binary_dynamic(const CSRGraph *graph, int chunk);


#endif
