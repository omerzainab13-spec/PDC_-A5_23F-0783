/*
 * Program 2C: Matrix-Vector Multiplication with Scatter & Gather
 * PDC Assignment - Chapter 6
 * Roll No: 23F-0776  Name: Nawal
 *
 * M = 8
 * A[i][j] = i + j
 * x[i] = i + 1
 * Root Bcasts x, Scatters rows of A, local mat-vec, Gather into y
 */

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#define M 8

int main(int argc, char *argv[]) {
    int rank, size;
    double *A = NULL;          /* full matrix only on root (row-major) */
    double *x = NULL;          /* vector – broadcast to all */
    double *local_A = NULL;    /* rows assigned to this process */
    double *local_y = NULL;    /* local result vector */
    double *y = NULL;          /* final result only on root */
    int rows_per_proc;
    int i, j;

    if (MPI_Init(&argc, &argv) != MPI_SUCCESS) {
        fprintf(stderr, "MPI_Init failed\n");
        return 1;
    }

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (M % size != 0) {
        if (rank == 0)
            fprintf(stderr, "M=%d must be divisible by p=%d\n", M, size);
        MPI_Finalize();
        return 1;
    }
    rows_per_proc = M / size;

    /* Everyone needs x */
    x = (double *)malloc(M * sizeof(double));
    if (!x) {
        fprintf(stderr, "Process %d: x malloc failed\n", rank);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    if (rank == 0) {
        A = (double *)malloc(M * M * sizeof(double));
        y = (double *)malloc(M * sizeof(double));
        if (!A || !y) {
            fprintf(stderr, "Root: malloc failed\n");
            MPI_Abort(MPI_COMM_WORLD, 1);
        }
        /* Initialize A[i][j] = i + j  and  x[i] = i + 1 */
        for (i = 0; i < M; i++) {
            x[i] = (double)(i + 1);
            for (j = 0; j < M; j++) {
                A[i * M + j] = (double)(i + j);
            }
        }
    }

    /* Broadcast the entire vector x */
    if (MPI_Bcast(x, M, MPI_DOUBLE, 0, MPI_COMM_WORLD) != MPI_SUCCESS) {
        fprintf(stderr, "Process %d: MPI_Bcast of x failed\n", rank);
    }

    /* Allocate local storage */
    local_A = (double *)malloc(rows_per_proc * M * sizeof(double));
    local_y = (double *)malloc(rows_per_proc * sizeof(double));
    if (!local_A || !local_y) {
        fprintf(stderr, "Process %d: local malloc failed\n", rank);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    /* Scatter rows of A */
    if (MPI_Scatter(A, rows_per_proc * M, MPI_DOUBLE,
                    local_A, rows_per_proc * M, MPI_DOUBLE,
                    0, MPI_COMM_WORLD) != MPI_SUCCESS) {
        fprintf(stderr, "Process %d: MPI_Scatter failed\n", rank);
    }

    /* Local matrix-vector multiply */
    for (i = 0; i < rows_per_proc; i++) {
        local_y[i] = 0.0;
        for (j = 0; j < M; j++) {
            local_y[i] += local_A[i * M + j] * x[j];
        }
    }

    /* Gather local results into full y on root */
    if (MPI_Gather(local_y, rows_per_proc, MPI_DOUBLE,
                   y, rows_per_proc, MPI_DOUBLE,
                   0, MPI_COMM_WORLD) != MPI_SUCCESS) {
        fprintf(stderr, "Process %d: MPI_Gather failed\n", rank);
    }

    if (rank == 0) {
        printf("Result vector y = A * x  (p = %d):\n", size);
        for (i = 0; i < M; i++) {
            printf("  y[%d] = %.1f\n", i, y[i]);
        }

        /* Serial verification */
        printf("\nSerial verification:\n");
        int match = 1;
        for (i = 0; i < M; i++) {
            double serial = 0.0;
            for (j = 0; j < M; j++) {
                serial += (double)(i + j) * (double)(j + 1);
            }
            printf("  serial y[%d] = %.1f\n", i, serial);
            if (fabs(serial - y[i]) > 1e-9) match = 0;
        }
        if (match)
            printf("Verification: PASS\n");
        else
            printf("Verification: FAIL\n");

        free(A);
        free(y);
    }

    free(x);
    free(local_A);
    free(local_y);
    MPI_Finalize();
    return 0;
}
