/*
 * solver.c - Cache Lab Bonus: infer an unknown cache's parameters.
 *
 * Strategy, in the order the parameters are recovered:
 *
 *   b  - load block 0, then probe offsets 1, 2, 4, ... . The first power of
 *        two that misses is the block size, because every smaller offset is
 *        still inside block 0.
 *   E  - probe addresses 2^20 apart. b + s <= 7 + 9 = 16, so 2^20 is a
 *        multiple of the whole set period and every probe lands in set 0
 *        with a different tag. Only E lines exist there, so exactly E probes
 *        fit without an eviction.
 *   s  - probe addresses 2^(b+m) apart. They spread over 2^(s-m) sets, so 2E
 *        probes need at most ceil(2E / 2) = E lines per set while m < s, and
 *        all land in a single set once m >= s. The smallest failing m is s.
 *   wa - flush, store, load the same address. The load hits only when a
 *        store miss brought the block in.
 *   policy - fill a set, touch the oldest line, read E-1 fresh blocks, then
 *        re-read the oldest. LRU keeps it, FIFO evicts it (only touched
 *        lines move under LRU), RANDOM mixes the two answers.
 *
 * "Fit" tests use exactly two passes: a second pass over n blocks that all
 * fit has no miss at all, while a second pass over n > E blocks always has
 * at least one, whatever the replacement policy picks. That makes both the
 * E and s tests deterministic, so only the policy test needs repetition.
 */
#include "solver.h"

#define MAX_E 16        /* largest associativity in the graded range */
#define MAX_S 9         /* largest set index width */
#define E_STRIDE_BITS 20  /* >= 7 + 9, so any two such probes differ in tag */
#define POLICY_TRIALS 60

/*
 * blocks_fit - Load n blocks spaced 2^shift apart twice and report whether
 *     they all fit. Both passes start from a flushed cache, so a fit costs
 *     exactly n misses (all in the first pass) and anything else costs more.
 */
static int blocks_fit(int n, int shift)
{
    int pass, j, misses = 0;

    cache_flush();
    for (pass = 0; pass < 2; pass++)
        for (j = 0; j < n; j++)
            if (!cache_load((uint32_t)j << shift))
                misses++;
    return misses == n;
}

void solve(void)
{
    int b, s, E, m, n, policy, write_allocate, j, t;
    int all_hit, all_miss, shift;

    /* ---- b: first power-of-two offset outside block 0 ---- */
    cache_flush();
    cache_load(0);
    b = 0;
    while (b < 31 && cache_load(1u << b))
        b++;

    /* ---- E: how many same-set blocks fit ---- */
    E = 1;
    for (n = 2; n <= MAX_E; n++) {
        if (!blocks_fit(n, E_STRIDE_BITS))
            break;
        E = n;
    }

    /* ---- s: smallest stride exponent that collapses everything into one set ---- */
    s = 0;
    for (m = 0; m <= MAX_S; m++) {
        if (!blocks_fit(2 * E, b + m)) {
            s = m;
            break;
        }
    }

    /* ---- write_allocate: does a store miss bring the block in? ---- */
    cache_flush();
    cache_store(0);
    write_allocate = cache_load(0) ? 1 : 0;

    /* ---- replacement policy ---- */
    if (E == 1) {
        policy = POLICY_LRU;   /* not graded when there is only one line */
    } else {
        shift = b + s;
        all_hit = 1;
        all_miss = 1;
        for (t = 0; t < POLICY_TRIALS; t++) {
            cache_flush();
            for (j = 0; j < E; j++)            /* fill the set, oldest first */
                cache_load((uint32_t)j << shift);
            cache_load(0);                     /* touch the oldest line */
            for (j = E; j < 2 * E - 1; j++)    /* E-1 fresh blocks evict */
                cache_load((uint32_t)j << shift);
            if (cache_load(0))
                all_miss = 0;
            else
                all_hit = 0;
            if (!all_hit && !all_miss)
                break;                          /* both answers: random */
        }
        policy = all_hit ? POLICY_LRU : (all_miss ? POLICY_FIFO : POLICY_RANDOM);
    }

    report(b, s, E, policy, write_allocate);
}
