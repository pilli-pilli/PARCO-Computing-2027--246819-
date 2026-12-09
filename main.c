#include "graph.h"
#include <time.h>
#include <omp.h>

static double now_seconds(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec + ts.tv_nsec * 1e-9;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Uso: %s <edge-list> [chunk=50]\n", argv[0]);
        return 1;
    }
    const char *filename = argv[1];
    int chunk_size = (argc >= 3) ? atoi(argv[2]) : 50;
    if (chunk_size <= 0) {
        fprintf(stderr, "[ERROR] chunk must be > 0 (received: %d)\n", chunk_size);
        return 1;
    }


    double pre_start = now_seconds();
    CSRGraph *graph = build_graph_degree_ordered(filename);
    double pre_end = now_seconds();
    if (!graph) { fprintf(stderr, "Errore costruzione grafo\n"); return 1; }
    print_graph_stats(graph);
    fprintf(stderr, "[time] preprocessing: %.4f s\n", pre_end - pre_start);

    long long brute_force_count = count_triangles_bruteforce(graph);
    if (brute_force_count >= 0) {
        fprintf(stderr, "[check] brute-force: %lld triangol\n", brute_force_count);
    } else {
        fprintf(stderr, "[check] brute-force saltato (graph too big)\n");
    }


    double seq_start = now_seconds();
    long long seq_count = count_triangles_seq(graph);
    double seq_end = now_seconds();
    fprintf(stderr, "[result] seq merge-path: %lld triangol (%.4f s)\n", seq_count, seq_end - seq_start);

    if (brute_force_count >= 0 && seq_count != brute_force_count) {
        fprintf(stderr, "[ERROR] seq = %lld != brute-force = %lld\n", seq_count, brute_force_count);
        free_graph(graph);
        return 1;
    }




    int max_threads = omp_get_max_threads();
    fprintf(stderr, "[info] OpenMP max threads = %d, chunk = %d\n", max_threads, chunk_size);


    printf("threads," "merge_static_time_s,merge_static_triangles," "merge_dynamic_time_s,merge_dynamic_triangles,"
           "binary_static_time_s,binary_static_triangles," "binary_dynamic_time_s,binary_dynamic_triangles\n");

    for (int threads = 1; threads <= max_threads; threads *= 2) {
        omp_set_num_threads(threads);


        double merge_static_start = now_seconds();
        long long merge_static_count = count_triangles_omp_static(graph, chunk_size);
        double merge_static_end = now_seconds();

        double merge_dynamic_start = now_seconds();
        long long merge_dynamic_count = count_triangles_omp_dynamic(graph, chunk_size);
        double merge_dynamic_end = now_seconds();


        double binary_static_start = now_seconds();
        long long binary_static_count = count_triangles_omp_binary_static(graph, chunk_size);
        double binary_static_end = now_seconds();


        double binary_dynamic_start = now_seconds();
        long long binary_dynamic_count = count_triangles_omp_binary_dynamic(graph, chunk_size);
        double binary_dynamic_end = now_seconds();

        printf("%d,%.6f,%lld,%.6f,%lld,%.6f,%lld,%.6f,%lld\n", threads,
               merge_static_end   - merge_static_start,   merge_static_count,
               merge_dynamic_end  - merge_dynamic_start,  merge_dynamic_count,
               binary_static_end  - binary_static_start,  binary_static_count,
               binary_dynamic_end - binary_dynamic_start, binary_dynamic_count);

        fprintf(stderr,
                "[threads=%d] merge_static=%lld (%.4fs) | merge_dynamic=%lld (%.4fs) "
                "| binary_static=%lld (%.4fs) | binary_dynamic=%lld (%.4fs)\n", threads,
                merge_static_count,  merge_static_end  - merge_static_start, merge_dynamic_count, merge_dynamic_end - merge_dynamic_start,
                binary_static_count, binary_static_end - binary_static_start, binary_dynamic_count,binary_dynamic_end- binary_dynamic_start);


        if (merge_static_count   != seq_count || merge_dynamic_count  != seq_count || binary_static_count  != seq_count || binary_dynamic_count != seq_count) {
            fprintf(stderr, "[ERROR] conteggi inconsistenti al threads=%d " "(seq=%lld, merge_static=%lld, merge_dynamic=%lld, " "binary_static=%lld, binary_dynamic=%lld)\n",
                    threads, seq_count, merge_static_count, merge_dynamic_count,
                    binary_static_count, binary_dynamic_count);
            free_graph(graph);
            return 1;
        }
    }

    free_graph(graph);
    return 0;
}
