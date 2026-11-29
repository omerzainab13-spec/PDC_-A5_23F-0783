/*
 * Program 1B Version 2: Ring with Non-Blocking Sends (Safe)
 * PDC Assignment - Chapter 6
 * Roll No: 23F-0776  Name: Nawal
 *
 * Uses MPI_Isend / MPI_Irecv + MPI_Waitall.
 * Safe for any number of processes; no deadlock possible.
 */

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    int rank, size;
    int send_val, recv_val;
    int next, prev;
    MPI_Request requests[2];
    MPI_Status statuses[2];
    int tag = 201;

    if (MPI_Init(&argc, &argv) != MPI_SUCCESS) {
        fprintf(stderr, "Error: MPI_Init failed\n");
        return 1;
    }

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    next = (rank + 1) % size;
    prev = (rank - 1 + size) % size;
    send_val = rank;

    /* Post non-blocking receive first (good practice) */
    if (MPI_Irecv(&recv_val, 1, MPI_INT, prev, tag, MPI_COMM_WORLD, &requests[0]) != MPI_SUCCESS) {
        fprintf(stderr, "Process %d: MPI_Irecv failed\n", rank);
    }

    /* Post non-blocking send */
    if (MPI_Isend(&send_val, 1, MPI_INT, next, tag, MPI_COMM_WORLD, &requests[1]) != MPI_SUCCESS) {
        fprintf(stderr, "Process %d: MPI_Isend failed\n", rank);
    }

    /* Wait for both operations to complete */
    if (MPI_Waitall(2, requests, statuses) != MPI_SUCCESS) {
        fprintf(stderr, "Process %d: MPI_Waitall failed\n", rank);
    }

    printf("Process %d: sent %d to P%d, received %d from P%d\n",
           rank, send_val, next, recv_val, prev);

    MPI_Finalize();
    return 0;
}
