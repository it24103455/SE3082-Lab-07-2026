/*
 * Exercise 3: Replace Send/Recv with Gather
 *
 * Distribution uses MPI_Scatter. The partial sums are collected on root
 * with a single MPI_Gather call, and root adds them up manually.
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

    /* Only root allocates the full array and the all_sums array */
    int *array = NULL;
    long long *all_sums = NULL;
    if (rank == 0) {
        array = (int *)malloc(N * sizeof(int));
        if (array == NULL) {
            fprintf(stderr, "Root: unable to allocate the full array.\\n");
            MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
            return EXIT_FAILURE;
        }
        for (int i = 0; i < N; i++)
            array[i] = i + 1;
        all_sums = (long long *)malloc((size_t)size * sizeof(long long));
        if (all_sums == NULL) {
            fprintf(stderr, "Root: unable to allocate gathered sums.\\n");
            MPI_Abort(MPI_COMM_WORLD, EXIT_FAILURE);
            return EXIT_FAILURE;
        }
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

    printf("  Rank %d: local_sum = %lld\n", rank, local_sum);

    /*
     * GATHER: every process sends 1 value (its local_sum); root places
     * them in all_sums[] in rank order. Gather performs no computation.
     */
    MPI_Gather(&local_sum, 1, MPI_LONG_LONG_INT,
               all_sums, 1, MPI_LONG_LONG_INT,
               0, MPI_COMM_WORLD);

    if (rank == 0) {
        /* Root still has to add the gathered values itself */
        long long total_sum = 0;
        for (int r = 0; r < size; r++)
            total_sum += all_sums[r];

        double elapsed = MPI_Wtime() - start;
        long long expected = (long long)N * (N + 1) / 2;
        printf("\n[Gather] Total sum   = %lld\n", total_sum);
        printf("[Gather] Expected    = %lld\n", expected);
        printf("[Gather] Correct?    = %s\n", total_sum == expected ? "YES" : "NO");
        printf("[Gather] Time        = %.4f sec\n", elapsed);

        free(all_sums);
        free(array);
    }

    free(local_chunk);
    MPI_Finalize();
    return 0;
}
