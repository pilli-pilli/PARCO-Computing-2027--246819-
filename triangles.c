#include "graph.h"


long long merge_intersect(const int *list_a, int len_a, const int *list_b, int len_b) {
    int pos_a = 0, pos_b = 0;
    long long common_count = 0;
    while (pos_a < len_a && pos_b < len_b) {
        int val_a = list_a[pos_a];
        int val_b = list_b[pos_b];
        if (val_a < val_b) pos_a++;
        else if (val_a > val_b) pos_b++;
        else { common_count++; pos_a++; pos_b++; }
    }
    return common_count;
}


long long count_triangles_seq(const CSRGraph *graph) {
    long long total_triangles = 0;

    for (int src = 0; src < graph->num_vertices; src++) {
        int src_begin = graph->row_start[src];
        int src_end = graph->row_start[src + 1];

        for (int edge_idx = src_begin; edge_idx < src_end; edge_idx++) {
            int dst = graph->neighbor_ids[edge_idx];
            int dst_begin = graph->row_start[dst];
            int dst_end = graph->row_start[dst + 1];

            total_triangles += merge_intersect(&graph->neighbor_ids[src_begin], src_end - src_begin, &graph->neighbor_ids[dst_begin], dst_end - dst_begin);
        }
    }
    return total_triangles;
}


long long count_triangles_omp_static(const CSRGraph *graph, int chunk) {
    long long total_triangles = 0;

    #pragma omp parallel for schedule(static, chunk) reduction(+:total_triangles)
    for (int src = 0; src < graph->num_vertices; src++) {
        int src_begin = graph->row_start[src];
        int src_end = graph->row_start[src + 1];

        for (int edge_idx = src_begin; edge_idx < src_end; edge_idx++) {
            int dst = graph->neighbor_ids[edge_idx];
            int dst_begin = graph->row_start[dst];
            int dst_end = graph->row_start[dst + 1];

            total_triangles += merge_intersect(&graph->neighbor_ids[src_begin], src_end - src_begin, &graph->neighbor_ids[dst_begin], dst_end - dst_begin);
        }
    }
    return total_triangles;
}

long long count_triangles_omp_dynamic(const CSRGraph *graph, int chunk){
    long long total_triangles = 0;

   #pragma omp parallel for schedule(dynamic, chunk) reduction(+:total_triangles)
   for (int src = 0; src < graph->num_vertices; src++){
	int src_begin = graph->row_start[src];
	int src_end = graph->row_start[src + 1];

	for (int edge_idx = src_begin; edge_idx < src_end; edge_idx++){
	    int dst = graph->neighbor_ids[edge_idx];
	    int dst_begin = graph->row_start[dst];
	    int dst_end = graph->row_start[dst + 1];

	    total_triangles += merge_intersect(&graph->neighbor_ids[src_begin], src_end - src_begin, &graph->neighbor_ids[dst_begin], dst_end - dst_begin);
	}
   }
   return total_triangles;
}

long long count_triangles_bruteforce(const CSRGraph *graph) {
    int n = graph->num_vertices;
    if ((long long)n * n > (long long)1e8) return -1;

    char *adjacency_matrix = calloc((size_t)n * n, sizeof(char));
    for (int src = 0; src < n; src++) {
        for (int e = graph->row_start[src]; e < graph->row_start[src + 1]; e++) {
            int dst = graph->neighbor_ids[e];
            adjacency_matrix[(size_t)src * n + dst] = 1;
            adjacency_matrix[(size_t)dst * n + src] = 1;
        }
    }

    long long triangle_count = 0;
    for (int a = 0; a < n; a++){
        for (int b = a + 1; b < n; b++){
            if (adjacency_matrix[(size_t)a * n + b]){
                for (int c = b + 1; c < n; c++){
                    if (adjacency_matrix[(size_t)a * n + c] && adjacency_matrix[(size_t)b * n + c]){
                        triangle_count++;
                    }
		}
	    }
	}
    }

    free(adjacency_matrix);
    return triangle_count;
}


static int binary_search_contains(const int *sorted_array, int length, int target){
	int low = 0;
	int high = length -1;
	while(low <= high){
		int middle = low + (high - low)/2;
		if (sorted_array[middle] == target){
			return 1;
		}
		if(sorted_array[middle] < target){
			low = middle+1;
		} else {
			high = middle -1;
		}
	}
	return 0;
}


long long binary_intersect(const int *sorted_list_a, int len_a, const int *sorted_list_b, int len_b){
	const int *shorter_list;
	const int *longer_list;
	int shorter_length;
	int longer_length;

	if(len_a <= len_b){
		shorter_list = sorted_list_a;
		shorter_length = len_a;
		longer_list = sorted_list_b;
		longer_length = len_b;
	} else {
		shorter_list = sorted_list_b;
		shorter_length = len_b;
		longer_list = sorted_list_a;
		longer_length = len_a;
	}

	long long common_count = 0;
	for(int i = 0; i < shorter_length; i++){
		if(binary_search_contains(longer_list, longer_length, shorter_list[i])){
			common_count++;
		}
	}
	return common_count;
}


long long count_triangles_omp_binary_static(const CSRGraph *graph, int chunk){
	long long total_triangles = 0;

	#pragma omp parallel for schedule(static, chunk) reduction(+:total_triangles)
	for(int src = 0; src < graph->num_vertices; src++){
		int src_begin = graph->row_start[src];
		int src_end = graph->row_start[src + 1];


		for(int edge_idx = src_begin; edge_idx < src_end; edge_idx++){
			int dst = graph->neighbor_ids[edge_idx];
			int dst_begin = graph->row_start[dst];
			int dst_end = graph->row_start[dst + 1];

			total_triangles += binary_intersect(&graph->neighbor_ids[src_begin], src_end - src_begin, &graph->neighbor_ids[dst_begin], dst_end - dst_begin);
		}
	}
	return total_triangles;
}


long long count_triangles_omp_binary_dynamic(const CSRGraph *graph, int chunk){
	long long total_triangles = 0;

	#pragma omp parallel for schedule(dynamic, chunk) reduction(+:total_triangles)
	for(int src = 0; src < graph->num_vertices; src++){
		int src_begin = graph->row_start[src];
		int src_end = graph->row_start[src + 1];

		for(int edge_idx = src_begin; edge_idx < src_end; edge_idx++){
			int dst = graph->neighbor_ids[edge_idx];
			int dst_begin = graph->row_start[dst];
			int dst_end = graph->row_start[dst + 1];

			total_triangles += binary_intersect(&graph->neighbor_ids[src_begin], src_end - src_begin, &graph->neighbor_ids[dst_begin], dst_end - dst_begin);
		}
	}
	return total_triangles;
}


