
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <windows.h>

#define NUM_RUNS   20          /* 20 runs  */
#define SMALL_EXP  20          /* n = 2^20 */
#define MEDIUM_EXP 24          /* n = 2^24 */
#ifndef LARGE_EXP
#define LARGE_EXP  28          /* n = 2^28 */
#endif
#define MIN_EXP    24          /* never reduce the large size below 2^24      */
#define REL_TOL    1e-9        /* relative tolerance for correctness check    */

/* x86-64 version, defined in dot_asm.asm */
extern void dot_asm(long long n, const double *A, const double *B, double *sdot);

/* C version */
void dot_c(long long n, const double *A, const double *B, double *sdot)
{
    double sum = 0.0;
    for (long long i = 0; i < n; i++)
        sum += A[i] * B[i];
    *sdot = sum;
}

typedef void (*kernel_fn)(long long, const double *, const double *, double *);

static LARGE_INTEGER g_freq;

static double now_ms(void)
{
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * 1000.0 / (double)g_freq.QuadPart;
}

static uint64_t g_rng = 88172645463325252ULL;
static double rand_double(void)
{
    g_rng ^= g_rng << 13;
    g_rng ^= g_rng >> 7;
    g_rng ^= g_rng << 17;
    return (double)(g_rng >> 11) * (1.0 / 9007199254740992.0);  
}

typedef struct { double avg_ms, min_ms, max_ms, sdot; } result_t;

static result_t time_kernel(kernel_fn k, long long n,
                            const double *A, const double *B)
{
    result_t r = { 0.0, 1e300, 0.0, 0.0 };
    double total = 0.0;
    double sdot = 0.0;                       

    for (int run = 0; run < NUM_RUNS; run++) {
        double t0 = now_ms();
        k(n, A, B, &sdot);                  
        double t1 = now_ms();

        double dt = t1 - t0;
        total += dt;
        if (dt < r.min_ms) r.min_ms = dt;
        if (dt > r.max_ms) r.max_ms = dt;
    }
    r.avg_ms = total / NUM_RUNS;
    r.sdot   = sdot;
    return r;
}

static int is_correct(double ref, double test)
{
    double diff  = fabs(ref - test);
    double scale = fabs(ref) > 1.0 ? fabs(ref) : 1.0;
    return diff <= REL_TOL * scale;
}

static int run_test(int exp_requested, int allow_reduce)
{
    int exp = exp_requested;
    double *A = NULL, *B = NULL;
    long long n = 0;

    for (;;) {
        n = 1LL << exp;
        A = (double *)malloc((size_t)n * sizeof(double));
        B = (double *)malloc((size_t)n * sizeof(double));
        if (A && B) break;
        free(A); free(B); A = B = NULL;
        if (!allow_reduce || exp <= MIN_EXP) {
            printf("  !! cannot allocate vectors for n = 2^%d\n", exp);
            return 0;
        }
        printf("  (n = 2^%d needs %.1f GiB - allocation failed, reducing)\n",
               exp, 2.0 * n * sizeof(double) / (1024.0 * 1024 * 1024));
        exp--;
    }

    printf("\n==================================================================\n");
    printf(" n = 2^%d = %lld   (A and B: %.2f GiB total)\n", exp, n,
           2.0 * n * sizeof(double) / (1024.0 * 1024 * 1024));
    printf("==================================================================\n");

    for (long long i = 0; i < n; i++) { A[i] = rand_double(); B[i] = rand_double(); }

    result_t rc = time_kernel(dot_c,   n, A, B);
    result_t ra = time_kernel(dot_asm, n, A, B);

    double bytes = 2.0 * (double)n * sizeof(double);  
    printf(" C      kernel: sdot = %.10f\n", rc.sdot);
    printf("   time over %d runs: avg = %10.4f ms  min = %10.4f  max = %10.4f  (%.2f GB/s)\n",
           NUM_RUNS, rc.avg_ms, rc.min_ms, rc.max_ms, bytes / (rc.avg_ms * 1e6));
    printf(" x86-64 kernel: sdot = %.10f\n", ra.sdot);
    printf("   time over %d runs: avg = %10.4f ms  min = %10.4f  max = %10.4f  (%.2f GB/s)\n",
           NUM_RUNS, ra.avg_ms, ra.min_ms, ra.max_ms, bytes / (ra.avg_ms * 1e6));

    if (is_correct(rc.sdot, ra.sdot))
        printf(" CORRECTNESS: x86-64 kernel output is CORRECT  (|diff| = %.3e)\n",
               fabs(rc.sdot - ra.sdot));
    else
        printf(" CORRECTNESS: x86-64 kernel output is WRONG    (|diff| = %.3e)\n",
               fabs(rc.sdot - ra.sdot));

    printf(" Speed ratio (C avg / x86-64 avg) = %.3f\n", rc.avg_ms / ra.avg_ms);

    free(A);
    free(B);
    return 1;
}

int main(void)
{
    QueryPerformanceFrequency(&g_freq);

#ifdef _DEBUG
    printf("Build mode: DEBUG\n");
#else
    printf("Build mode: RELEASE\n");
#endif
    printf("Dot product: sdot = sum(A[i]*B[i]), double precision, %d runs each\n",
           NUM_RUNS);

    run_test(SMALL_EXP,  0);
    run_test(MEDIUM_EXP, 0);
    run_test(LARGE_EXP,  1);

    printf("\nDone.\n");
    return 0;
}
