/*
 * Program 2A: Parallel Array Sum with Scatter & Reduce
 * PDC Assignment - Chapter 6
 * Roll No: 23F-0776  Name: Nawal
 *
 * Root creates arr[i] = i+1 for N=1e6
 * MPI_Scatter equal chunks
 * Local sum + MPI_Reduce(MPI_SUM)
 * Verify against N*(N+1)/2
 * Time with MPI_Wtime
 */

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>

#define N 1000000

int main(int argc, char *argv[]) {
    int rank, size;
    int *arr = NULL;
    int *local = NULL;
    int local_n;
    long long local_sum = 0;
    long long global_sum = 0;
    double t_start, t_end;
    long long expected;

    if (MPI_Init(&argc, &argv) != MPI_SUCCESS) {
        fprintf(stderr, "MPI_Init failed\n");
        return 1;
    }

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (N % size != 0) {
        if (rank == 0)
            fprintf(stderr, "N=%d must be divisible by number of processes %d\n", N, size);
        MPI_Finalize();
        return 1;
    }
    local_n = N / size;

    if (rank == 0) {
        arr = (int *)malloc(N * sizeof(int));
        if (!arr) {
            fprintf(stderr, "Root: malloc failed\n");
            MPI_Abort(MPI_COMM_WORLD, 1);
        }
        for (int i = 0; i < N; i++) {
            arr[i] = i + 1;
        }
    }

    local = (int *)malloc(local_n * sizeof(int));
    if (!local) {
        fprintf(stderr, "Process %d: local malloc failed\n", rank);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    /* Barrier so timing starts cleanly for everyone */
    MPI_Barrier(MPI_COMM_WORLD);
    t_start = MPI_Wtime();

    /* Scatter the array */
    if (MPI_Scatter(arr, local_n, MPI_INT,
                    local, local_n, MPI_INT,
                    0, MPI_COMM_WORLD) != MPI_SUCCESS) {
        fprintf(stderr, "Process %d: MPI_Scatter failed\n", rank);
    }

    /* Local sum */
    for (int i = 0; i < local_n; i++) {
        local_sum += local[i];
    }

    /* Reduce global sum to root */
    if (MPI_Reduce(&local_sum, &global_sum, 1, MPI_LONG_LONG, MPI_SUM, 0, MPI_COMM_WORLD) != MPI_SUCCESS) {
        fprintf(stderr, "Process %d: MPI_Reduce failed\n", rank);
    }

    t_end = MPI_Wtime();

    if (rank == 0) {
        expected = (long long)N * (N + 1) / 2;
        printf("N = %d, p = %d\n", N, size);
        printf("Computed sum = %lld\n", global_sum);
        printf("Expected sum = %lld\n", expected);
        if (global_sum == expected) {
            printf("Verification: PASS\n");
        } else {
            printf("Verification: FAIL\n");
        }
        printf("Elapsed time (MPI_Wtime): %.6f seconds\n", t_end - t_start);
        free(arr);
    }

    free(local);
    MPI_Finalize();
    return 0;
}
