/*
 * trans.c - Matrix transpose B = A^T
 *
 * Each transpose function must have a prototype of the form:
 * void trans(int M, int N, int A[N][M], int B[M][N]);
 *
 * A transpose function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_transpose(int M, int N, int A[N][M], int B[M][N]);

/*
 * transpose_submit - This is the solution transpose function that you
 *     will be graded on for Part B of the assignment. Do not change
 *     the description string "Transpose submission", as the driver
 *     searches for that string to identify the transpose function to
 *     be graded.
 *
 * The cache is 32 sets x 1 line x 32 bytes, so one line holds eight ints
 * and a line's set is (4*row + col/8) mod 32 for both A and B (the two
 * matrices are 256 KiB apart, which is a multiple of the 1 KiB cache).
 * `t` is the only non-loop variable: eight ints, one line of A.
 */
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, k, l;
    int t[8];

    if (M == 32 && N == 32) {
        /*
         * 8x8 tiles. One row of a tile is exactly one line of A, so read the
         * whole row into registers before writing B: on the diagonal tiles
         * A and B share a set, and touching B mid-row would evict the A line
         * that the rest of the row still needs.
         */
        for (i = 0; i < 32; i += 8) {
            for (j = 0; j < 32; j += 8) {
                for (k = i; k < i + 8; k++) {
                    for (l = 0; l < 8; l++)
                        t[l] = A[k][j + l];
                    for (l = 0; l < 8; l++)
                        B[j + l][k] = t[l];
                }
            }
        }
    } else if (M == 64 && N == 64) {
        /*
         * A row of 64 ints spans eight lines, so rows i and i+4 land on the
         * same four sets: an 8x8 tile cannot be held row by row. Work in the
         * four 4x4 quadrants instead, parking the top-right quadrant
         * (transposed) in the bottom-left slot of the same B tile and
         * swapping it into place while the bottom half of A is read.
         */
        for (i = 0; i < 64; i += 8) {
            for (j = 0; j < 64; j += 8) {
                for (k = i; k < i + 4; k++) {
                    for (l = 0; l < 8; l++)
                        t[l] = A[k][j + l];
                    B[j + 0][k] = t[0];
                    B[j + 1][k] = t[1];
                    B[j + 2][k] = t[2];
                    B[j + 3][k] = t[3];
                    B[j + 0][k + 4] = t[4];
                    B[j + 1][k + 4] = t[5];
                    B[j + 2][k + 4] = t[6];
                    B[j + 3][k + 4] = t[7];
                }
                for (k = j; k < j + 4; k++) {
                    t[0] = B[k][i + 4];
                    t[1] = B[k][i + 5];
                    t[2] = B[k][i + 6];
                    t[3] = B[k][i + 7];
                    t[4] = A[i + 4][k];
                    t[5] = A[i + 5][k];
                    t[6] = A[i + 6][k];
                    t[7] = A[i + 7][k];
                    B[k][i + 4] = t[4];
                    B[k][i + 5] = t[5];
                    B[k][i + 6] = t[6];
                    B[k][i + 7] = t[7];
                    B[k + 4][i + 0] = t[0];
                    B[k + 4][i + 1] = t[1];
                    B[k + 4][i + 2] = t[2];
                    B[k + 4][i + 3] = t[3];
                }
                for (k = i + 4; k < i + 8; k++) {
                    for (l = 4; l < 8; l++)
                        t[l] = A[k][j + l];
                    B[j + 4][k] = t[4];
                    B[j + 5][k] = t[5];
                    B[j + 6][k] = t[6];
                    B[j + 7][k] = t[7];
                }
            }
        }
    } else {
        /*
         * Generic fallback, also used for 61x67. Eight columns is one line of
         * A, and 24 rows keeps the next group of A rows from colliding with
         * the eight B lines the current group feeds. The height was picked by
         * measuring 8, 12, 16, 18, 20, 22, 24, 26, 28, 30, 32 and 64; the row
         * segment of A is buffered in registers so the A reads finish before
         * B is touched.
         */
        for (i = 0; i < N; i += 24) {
            for (j = 0; j < M; j += 8) {
                for (k = i; k < i + 24 && k < N; k++) {
                    int n = (j + 8 <= M) ? 8 : (M - j);
                    for (l = 0; l < n; l++)
                        t[l] = A[k][j + l];
                    for (l = 0; l < n; l++)
                        B[j + l][k] = t[l];
                }
            }
        }
    }
}

/*
 * You can define additional transpose functions below. We've defined
 * a simple one below to help you get started.
 */

/*
 * trans - A simple baseline transpose function, not optimized for the cache.
 */
char trans_desc[] = "Simple row-wise scan transpose";
void trans(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; j++) {
            tmp = A[i][j];
            B[j][i] = tmp;
        }
    }

}

/*
 * registerFunctions - This function registers your transpose
 *     functions with the driver.  At runtime, the driver will
 *     evaluate each of the registered functions and summarize their
 *     performance. This is a handy way to experiment with different
 *     transpose strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerTransFunction(transpose_submit, transpose_submit_desc);

    /* Register any additional transpose functions */
    registerTransFunction(trans, trans_desc);

}

/*
 * is_transpose - This helper function checks if B is the transpose of
 *     A. You can check the correctness of your transpose by calling
 *     it before returning from the transpose function.
 */
int is_transpose(int M, int N, int A[N][M], int B[M][N])
{
    int i, j;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; ++j) {
            if (A[i][j] != B[j][i]) {
                return 0;
            }
        }
    }
    return 1;
}
