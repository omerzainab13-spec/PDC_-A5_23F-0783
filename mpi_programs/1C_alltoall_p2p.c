/*
 * Program 1C: Bidirectional / All-to-All Exchange using only MPI_Send / MPI_Recv
 * PDC Assignment - Chapter 6
 * Roll No: 23F-0776  Name: Nawal
 *
 * Each process starts with local_data[i] = rank * 10 + i
 * Sends local_data[j] to process j (for j != rank)
 * Receives into recv_buf[j] from process j
 * After exchange: process j's recv_buf[i] should equal i*10 + j
 *
 * Deadlock avoidance: processes with lower rank send first to higher ranks,
 * higher ranks receive first from lower ranks. (ordered pairwise exchange)
 */

#include <mpi.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[]) {
    int rank, size;
    int i, j;
    int *local_data = NULL;
    int *recv_buf = NULL;
    MPI_Status status;

    if (MPI_Init(&argc, &argv) != MPI_SUCCESS) {
        fprintf(stderr, "Error: MPI_Init failed\n");
        return 1;
    }

    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    local_data = (int *)malloc(size * sizeof(int));
    recv_buf   = (int *)malloc(size * sizeof(int));
    if (!local_data || !recv_buf) {
        fprintf(stderr, "Process %d: memory allocation failed\n", rank);
        MPI_Finalize();
        return 1;
    }

    /* Initialize local_data[i] = rank * 10 + i */
    for (i = 0; i < size; i++) {
        local_data[i] = rank * 10 + i;
        recv_buf[i] = -1;  /* sentinel */
    }
    /* Own value stays in place */
    recv_buf[rank] = local_data[rank];

    /*
     * Deadlock-free strategy (commented as required):
     * We perform pairwise exchanges ordered by rank.
     * For every pair (r1, r2) with r1 < r2:
     *   - the lower-ranked process sends first, then receives
     *   - the higher-ranked process receives first, then sends
     * This breaks potential cyclic waits that would arise if every
     * process simply looped "send to all then receive from all".
     * Tag is formed as (sender_rank * size + receiver_rank) so each
     * directed message has a unique tag.
     */
    for (j = 0; j < size; j++) {
        if (j == rank) continue;

        int tag_to_j   = rank * size + j;   /* tag used when I send to j */
        int tag_from_j = j * size + rank;   /* tag used when j sends to me */

        if (rank < j) {
            /* I am lower rank: Send first, then Receive */
            if (MPI_Send(&local_data[j], 1, MPI_INT, j, tag_to_j, MPI_COMM_WORLD) != MPI_SUCCESS) {
                fprintf(stderr, "P%d: Send to %d failed\n", rank, j);
            }
            if (MPI_Recv(&recv_buf[j], 1, MPI_INT, j, tag_from_j, MPI_COMM_WORLD, &status) != MPI_SUCCESS) {
                fprintf(stderr, "P%d: Recv from %d failed\n", rank, j);
            }
        } else {
            /* I am higher rank: Receive first, then Send */
            if (MPI_Recv(&recv_buf[j], 1, MPI_INT, j, tag_from_j, MPI_COMM_WORLD, &status) != MPI_SUCCESS) {
                fprintf(stderr, "P%d: Recv from %d failed\n", rank, j);
            }
            if (MPI_Send(&local_data[j], 1, MPI_INT, j, tag_to_j, MPI_COMM_WORLD) != MPI_SUCCESS) {
                fprintf(stderr, "P%d: Send to %d failed\n", rank, j);
            }
        }
    }

    /* Print full recv_buf */
    printf("Process %d recv_buf: [", rank);
    for (i = 0; i < size; i++) {
        printf("%d", recv_buf[i]);
        if (i < size - 1) printf(", ");
    }
    printf("]\n");

    /* Local verification */
    int ok = 1;
    for (i = 0; i < size; i++) {
        int expected = i * 10 + rank;
        if (recv_buf[i] != expected) {
            ok = 0;
            printf("Process %d: MISMATCH at index %d: got %d, expected %d\n",
                   rank, i, recv_buf[i], expected);
        }
    }
    if (ok) {
        printf("Process %d: verification PASSED\n", rank);
    }

    free(local_data);
    free(recv_buf);
    MPI_Finalize();
    return 0;
}
