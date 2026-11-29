/*
 * Program 1A: Point-to-Point Message Chain
 * PDC Assignment - Chapter 6
 * Roll No: 23F-0776  Name: Nawal
 *
 * Exactly 4 processes:
 * P0: x=42 -> send to P1
 * P1: recv, *2 -> send to P2
 * P2: recv, +10 -> send to P3
 * P3: recv and print final value
 * Expected: 42 -> 84 -> 94
 */

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    int rank, size;
    int x;
    MPI_Status status;
    int tag = 100;  /* single tag for the chain */

    /* Initialize the MPI environment */
    if (MPI_Init(&argc, &argv) != MPI_SUCCESS) {
        fprintf(stderr, "Error: MPI_Init failed\n");
        return 1;
    }

    /* Get rank and size */
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    if (size != 4) {
        if (rank == 0) {
            fprintf(stderr, "Error: This program requires exactly 4 processes. Use: mpirun -np 4 ./1A_message_chain\n");
        }
        MPI_Finalize();
        return 1;
    }

    if (rank == 0) {
        x = 42;
        printf("Process %d: initialized x = %d, sending to Process 1\n", rank, x);
        /* Send to process 1 */
        if (MPI_Send(&x, 1, MPI_INT, 1, tag, MPI_COMM_WORLD) != MPI_SUCCESS) {
            fprintf(stderr, "Process %d: MPI_Send failed\n", rank);
        }
    }
    else if (rank == 1) {
        /* Receive from process 0 */
        if (MPI_Recv(&x, 1, MPI_INT, 0, tag, MPI_COMM_WORLD, &status) != MPI_SUCCESS) {
            fprintf(stderr, "Process %d: MPI_Recv failed\n", rank);
        }
        printf("Process %d: received %d from Process 0, multiplying by 2\n", rank, x);
        x = x * 2;
        printf("Process %d: sending %d to Process 2\n", rank, x);
        /* Send to process 2 */
        if (MPI_Send(&x, 1, MPI_INT, 2, tag, MPI_COMM_WORLD) != MPI_SUCCESS) {
            fprintf(stderr, "Process %d: MPI_Send failed\n", rank);
        }
    }
    else if (rank == 2) {
        /* Receive from process 1 */
        if (MPI_Recv(&x, 1, MPI_INT, 1, tag, MPI_COMM_WORLD, &status) != MPI_SUCCESS) {
            fprintf(stderr, "Process %d: MPI_Recv failed\n", rank);
        }
        printf("Process %d: received %d from Process 1, adding 10\n", rank, x);
        x = x + 10;
        printf("Process %d: sending %d to Process 3\n", rank, x);
        /* Send to process 3 */
        if (MPI_Send(&x, 1, MPI_INT, 3, tag, MPI_COMM_WORLD) != MPI_SUCCESS) {
            fprintf(stderr, "Process %d: MPI_Send failed\n", rank);
        }
    }
    else if (rank == 3) {
        /* Receive from process 2 */
        if (MPI_Recv(&x, 1, MPI_INT, 2, tag, MPI_COMM_WORLD, &status) != MPI_SUCCESS) {
            fprintf(stderr, "Process %d: MPI_Recv failed\n", rank);
        }
        printf("Process %d: received final value %d from Process 2\n", rank, x);
        printf(">>> FINAL RESULT = %d (expected 94)\n", x);
    }

    /* Terminate MPI */
    MPI_Finalize();
    return 0;
}
