/*
 * Exercise 6: Prefix Sums with Scan
 *
 * MPI_Scan with MPI_SUM gives each rank the cumulative sum of the
 * local sums of ranks 0..rank. The last rank's prefix_sum is the total.
 */
#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

#define N 1000000

int main(int argc, char **argv) {
    MPI_Init(&argc, &argv);

    int rank, size;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    
    /* N must be evenly divisible so every process receives the same chunk. */
    if (N % size != 0) {
        if (rank == 0)
            fprintf(stderr, "Error: process count (%d) must evenly divide N (%d).\\n", size, N);
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        return EXIT_FAILURE;
    }

    int chunk_size = N / size;

    int *array = NULL;
    if (rank == 0) {
        array = (int *)malloc(N * sizeof(int));
        if (array == NULL) {
            fprintf(stderr, "Root: unable to allocate the full array.\\n");
            MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
            return EXIT_FAILURE;
        }
        for (int i = 0; i < N; i++)
            array[i] = i + 1;
        printf("Root filled array with values 1 to %d\n", N);
    }

    int *local_chunk = (int *)malloc((size_t)chunk_size * sizeof(int));
    if (local_chunk == NULL) {
        fprintf(stderr, "Rank %d: unable to allocate local chunk.\\n", rank);
        MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
        return EXIT_FAILURE;
    }

    double start = MPI_Wtime();

    MPI_Scatter(array, chunk_size, MPI_INT,
                local_chunk, chunk_size, MPI_INT,
                0, MPI_COMM_WORLD);

    long long local_sum = 0;
    for (int i = 0; i < chunk_size; i++)
        local_sum += local_chunk[i];

    /*
     * SCAN: prefix reduction. Rank r receives
     *   local_sum_0 + local_sum_1 + ... + local_sum_r
     */
    long long prefix_sum = 0;
    MPI_Scan(&local_sum, &prefix_sum, 1, MPI_LONG_LONG_INT,
             MPI_SUM, MPI_COMM_WORLD);

    double elapsed = MPI_Wtime() - start;

    /* Total of all chunks that come before this process */
    long long sum_before_me = prefix_sum - local_sum;

    /* Verification bonus: sum of 1..K is K*(K+1)/2 */
    long long K = (long long)(rank + 1) * chunk_size;
    long long expected_prefix = K * (K + 1) / 2;

    printf("  Rank %d: local_sum = %lld, prefix_sum = %lld, sum_before_me = %lld, "
           "prefix check (K=%lld) = %s\n",
           rank, local_sum, prefix_sum, sum_before_me, K,
           prefix_sum == expected_prefix ? "OK" : "WRONG");

    /* The last rank holds the global total */
    if (rank == size - 1) {
        long long expected = (long long)N * (N + 1) / 2;
        printf("\n[Scan] Last rank (%d) prefix_sum = %lld\n", rank, prefix_sum);
        printf("[Scan] Expected total        = %lld\n", expected);
        printf("[Scan] Correct?              = %s\n", prefix_sum == expected ? "YES" : "NO");
        printf("[Scan] Time                  = %.4f sec\n", elapsed);
    }

    if (rank == 0)
        free(array);
    free(local_chunk);
    MPI_Finalize();
    return 0;
}
