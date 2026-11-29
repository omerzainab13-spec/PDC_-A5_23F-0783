/*
 * Program 1B Version 1: Ring with Blocking Sends (Deadlock-Free)
 * PDC Assignment - Chapter 6
 * Roll No: 23F-0776  Name: Nawal
 *
 * Each process sends its rank to the next process (rank+1)%p
 * and receives from the previous process (rank-1+p)%p.
 * Even ranks send first, odd ranks receive first to avoid deadlock.
 */

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    int rank, size;
    int send_val, recv_val;
    int next, prev;
    MPI_Status status;
    int tag = 200;

    if (MPI_Init(&argc, &argv) != MPI_SUCCESS) {
        fprintf(stderr, "Error: MPI_Init failed\n");
        return 1;
    }

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    next = (rank + 1) % size;
    prev = (rank - 1 + size) % size;
    send_val = rank;  /* each process sends its own rank */

    /*
     * Deadlock avoidance strategy (commented as required):
     * Even-ranked processes perform Send first then Recv.
     * Odd-ranked processes perform Recv first then Send.
     * This breaks the cyclic wait that would occur if all processes
     * issued Send before Recv in a ring with blocking operations.
     */
    if (rank % 2 == 0) {
        /* Even rank: send first */
        if (MPI_Send(&send_val, 1, MPI_INT, next, tag, MPI_COMM_WORLD) != MPI_SUCCESS) {
            fprintf(stderr, "Process %d: MPI_Send failed\n", rank);
        }
        if (MPI_Recv(&recv_val, 1, MPI_INT, prev, tag, MPI_COMM_WORLD, &status) != MPI_SUCCESS) {
            fprintf(stderr, "Process %d: MPI_Recv failed\n", rank);
        }
    } else {
        /* Odd rank: receive first */
        if (MPI_Recv(&recv_val, 1, MPI_INT, prev, tag, MPI_COMM_WORLD, &status) != MPI_SUCCESS) {
            fprintf(stderr, "Process %d: MPI_Recv failed\n", rank);
        }
        if (MPI_Send(&send_val, 1, MPI_INT, next, tag, MPI_COMM_WORLD) != MPI_SUCCESS) {
            fprintf(stderr, "Process %d: MPI_Send failed\n", rank);
        }
    }

    printf("Process %d: sent %d to P%d, received %d from P%d\n",
           rank, send_val, next, recv_val, prev);

    MPI_Finalize();
    return 0;
}
