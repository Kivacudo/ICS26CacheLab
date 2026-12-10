/*
 * mul.c - Matrix multiply C = A * B
 *
 * Each multiply function must have a prototype of the form:
 * void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);
 *
 * A multiply function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N]);

/*
 * mul_submit - This is the solution multiply function that you will be
 *     graded on for Part C of the assignment. Do not change the
 *     description string "Multiply submission", as the driver searches
 *     for that string to identify the multiply function to be graded.
 *     C starts out holding garbage, so every element of C must be written.
 */
char mul_submit_desc[] = "Multiply submission";
void mul_submit(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int ii, jj, k;
    int b0, b1, b2, b3;
    int s0, s1, s2, s3, t0, t1, t2, t3, u0, u1, u2, u3;

    /*
     * Fallback for shapes the tiled path does not cover. It reuses s0 as the
     * dot-product accumulator and the loop counters as row/column indices.
     */
    if (M % 4 != 0 || N % 3 == 1 || N < 2) {
        for (ii = 0; ii < N; ii++)
            for (jj = 0; jj < N; jj++) {
                s0 = 0;
                for (k = 0; k < M; k++)
                    s0 += A[ii][k] * B[k][jj];
                C[ii][jj] = s0;
            }
        return;
    }

    /*
     * C is held in registers, so it never competes with A and B for cache
     * lines; only B can be a problem, because a column of B spreads over
     * just eight sets in this cache. Three rows of C per tile divide B's
     * cost by three, and the four values of B[k][jj..jj+3] are hoisted into
     * registers so that B is touched once per k instead of once per k and
     * row. That is 16 ints in all.
     */
    for (ii = 0; ii + 2 < N; ii += 3)
        for (jj = 0; jj + 3 < M; jj += 4) {
            s0 = s1 = s2 = s3 = 0;
            t0 = t1 = t2 = t3 = 0;
            u0 = u1 = u2 = u3 = 0;
            for (k = 0; k < M; k++) {
                b0 = B[k][jj + 0];
                b1 = B[k][jj + 1];
                b2 = B[k][jj + 2];
                b3 = B[k][jj + 3];
                s0 += A[ii][k] * b0;
                s1 += A[ii][k] * b1;
                s2 += A[ii][k] * b2;
                s3 += A[ii][k] * b3;
                t0 += A[ii + 1][k] * b0;
                t1 += A[ii + 1][k] * b1;
                t2 += A[ii + 1][k] * b2;
                t3 += A[ii + 1][k] * b3;
                u0 += A[ii + 2][k] * b0;
                u1 += A[ii + 2][k] * b1;
                u2 += A[ii + 2][k] * b2;
                u3 += A[ii + 2][k] * b3;
            }
            C[ii][jj + 0] = s0;
            C[ii][jj + 1] = s1;
            C[ii][jj + 2] = s2;
            C[ii][jj + 3] = s3;
            C[ii + 1][jj + 0] = t0;
            C[ii + 1][jj + 1] = t1;
            C[ii + 1][jj + 2] = t2;
            C[ii + 1][jj + 3] = t3;
            C[ii + 2][jj + 0] = u0;
            C[ii + 2][jj + 1] = u1;
            C[ii + 2][jj + 2] = u2;
            C[ii + 2][jj + 3] = u3;
        }

    /* N % 3 == 2 leaves exactly two rows, handled as one two-row tile. */
    if (ii < N) {
        for (jj = 0; jj + 3 < M; jj += 4) {
            s0 = s1 = s2 = s3 = 0;
            t0 = t1 = t2 = t3 = 0;
            for (k = 0; k < M; k++) {
                b0 = B[k][jj + 0];
                b1 = B[k][jj + 1];
                b2 = B[k][jj + 2];
                b3 = B[k][jj + 3];
                s0 += A[ii][k] * b0;
                s1 += A[ii][k] * b1;
                s2 += A[ii][k] * b2;
                s3 += A[ii][k] * b3;
                t0 += A[ii + 1][k] * b0;
                t1 += A[ii + 1][k] * b1;
                t2 += A[ii + 1][k] * b2;
                t3 += A[ii + 1][k] * b3;
            }
            C[ii][jj + 0] = s0;
            C[ii][jj + 1] = s1;
            C[ii][jj + 2] = s2;
            C[ii][jj + 3] = s3;
            C[ii + 1][jj + 0] = t0;
            C[ii + 1][jj + 1] = t1;
            C[ii + 1][jj + 2] = t2;
            C[ii + 1][jj + 3] = t3;
        }
    }
}

/*
 * mul - A simple baseline multiply function, not optimized for the cache.
 */
char mul_desc[] = "Simple i-j-k multiply";
void mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            tmp = 0;
            for (k = 0; k < M; k++)
                tmp += A[i][k] * B[k][j];
            C[i][j] = tmp;
        }
    }
}

/*
 * registerFunctions - This function registers your multiply functions
 *     with the driver. At runtime, the driver will evaluate each of the
 *     registered functions and summarize their performance. This is a
 *     handy way to experiment with different multiply strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerMulFunction(mul_submit, mul_submit_desc);

    /* Register any additional multiply functions */
    registerMulFunction(mul, mul_desc);
}

/*
 * is_mul - This helper function checks if C is the product of A and B.
 *     You can check the correctness of your multiply by calling it
 *     before returning from the multiply function.
 */
int is_mul(int M, int N, int A[N][M], int B[M][N], int C[N][N])
{
    int i, j, k, num;

    for (i = 0; i < N; i++) {
        for (j = 0; j < N; j++) {
            num = 0;
            for (k = 0; k < M; k++)
                num += A[i][k] * B[k][j];
            if (num != C[i][j])
                return 0;
        }
    }
    return 1;
}
