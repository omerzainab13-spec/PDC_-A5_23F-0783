/*
 * Program 2B: Broadcast + Gather - Distributed Prime Counter
 * PDC Assignment - Chapter 6
 * Roll No: 23F-0776  Name: Nawal
 *
 * Root reads a,b from command line, packs into 2-element array,
 * broadcasts with one MPI_Bcast.
 * Each process counts primes in its sub-range.
 * MPI_Gather collects local counts; root prints them and total.
 *
 * Usage: mpirun -np 4 ./2B_prime_counter 2 100000
 */

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <stdbool.h>

/* Simple primality test */
static bool is_prime(int n) {
    if (n <= 1) return false;
    if (n <= 3) return true;
    if (n % 2 == 0 || n % 3 == 0) return false;
    for (int i = 5; i * i <= n; i += 6) {
        if (n % i == 0 || n % (i + 2) == 0) return false;
    }
    return true;
}

int main(int argc, char *argv[]) {
    int rank, size;
    int bounds[2];          /* [0]=a, [1]=b  – packed for single Bcast */
    int a, b;
    int local_count = 0;
    int *counts = NULL;
    int total = 0;
    int start, end, chunk;

    if (MPI_Init(&argc, &argv) != MPI_SUCCESS) {
        fprintf(stderr, "MPI_Init failed\n");
        return 1;
    }

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (rank == 0) {
        if (argc < 3) {
            fprintf(stderr, "Usage: %s <a> <b>\n", argv[0]);
            MPI_Abort(MPI_COMM_WORLD, 1);
        }
        bounds[0] = atoi(argv[1]);
        bounds[1] = atoi(argv[2]);
        if (bounds[0] > bounds[1]) {
            fprintf(stderr, "Error: a must be <= b\n");
            MPI_Abort(MPI_COMM_WORLD, 1);
        }
    }

    /* One MPI_Bcast of the 2-element array */
    if (MPI_Bcast(bounds, 2, MPI_INT, 0, MPI_COMM_WORLD) != MPI_SUCCESS) {
        fprintf(stderr, "Process %d: MPI_Bcast failed\n", rank);
    }

    a = bounds[0];
    b = bounds[1];

    /* Split range [a,b] into size chunks (last process may get remainder) */
    int range = b - a + 1;
    chunk = range / size;
    start = a + rank * chunk;
    end   = (rank == size - 1) ? b : (start + chunk - 1);

    /* Count primes in [start, end] */
    for (int n = start; n <= end; n++) {
        if (is_prime(n)) local_count++;
    }

    if (rank == 0) {
        counts = (int *)malloc(size * sizeof(int));
        if (!counts) {
            fprintf(stderr, "Root: malloc failed\n");
            MPI_Abort(MPI_COMM_WORLD, 1);
        }
    }

    /* Gather all local counts to root */
    if (MPI_Gather(&local_count, 1, MPI_INT,
                   counts, 1, MPI_INT,
                   0, MPI_COMM_WORLD) != MPI_SUCCESS) {
        fprintf(stderr, "Process %d: MPI_Gather failed\n", rank);
    }

    if (rank == 0) {
        printf("Prime counts per process for range [%d, %d] with p=%d:\n", a, b, size);
        for (int r = 0; r < size; r++) {
            printf("  Process %d: %d primes\n", r, counts[r]);
            total += counts[r];
        }
        printf("Total primes between %d and %d: %d\n", a, b, total);
        /* Known value: number of primes <= 100000 is 9592; between 2 and 100000 inclusive is also 9592 */
        free(counts);
    }

    MPI_Finalize();
    return 0;
}
