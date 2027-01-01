#define _POSIX_C_SOURCE 200809L
/*
 * test_pbit_ao_rwxs_w4.c — Wave 4 Colony Wiring Group 1 Verification Harness for pbit
 *
 * Single-TU V1+W3+W4 coexistence: includes `pbit_alpha_omega_waves.h` (V1/V2 + W3) alongside
 * `pbit_ao_rwxs_w4.h` (W4-04 Bell-CHSH Separation + W4-05 Finite Poincare Recurrence O(1)/O(log T)
 * + W4-06 Multi-Step Crooks-Jarzynski Partition Equality & Second Law).
 *
 * Pure-Softspace: 0 LUTs, 0 div/mod, 0 FMA, 0 libm, 0 heap, <= 4 KiB stack/fn,
 * 0 B hot disk, bidirectional fail-closed HWM1-64 + 16 KiB L1d table, 7 destructive NCs.
 */

#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "pbit_alpha_omega_waves.h"
#include "pbit_ao_rwxs_w4.h"

#define PBIT_W4_TASKS 2048u

static PbitW4Hwm1Table16K g_pb_w4_hwm1_tbl;
static PbitW4Schedule g_pb_w4_sched;

static uint64_t read_proc_write_bytes(void) {
    FILE *fp = fopen("/proc/self/io", "r");
    if (fp == NULL) {
        return 0ULL;
    }
    char line[128];
    uint64_t wb = 0ULL;
    while (fgets(line, (int)sizeof(line), fp) != NULL) {
        if (strncmp(line, "write_bytes:", 12u) == 0) {
            wb = (uint64_t)strtoull(line + 12u, NULL, 10);
            break;
        }
    }
    fclose(fp);
    return wb;
}

static uint64_t now_mono_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ((uint64_t)ts.tv_sec * UINT64_C(1000000000)) + (uint64_t)ts.tv_nsec;
}

static inline uint64_t rng_next(uint64_t *st) {
    *st += UINT64_C(0x9E3779B97F4A7C15);
    return pbit_w4_splitmix64(*st);
}

typedef struct {
    uint32_t w404_ok;
    uint32_t w405_ok;
    uint32_t w406_ok;
    uint32_t coexist_ok;
    uint32_t hwm1_tbl_ok;
    uint64_t digest64;
} PbitW4Totals;

static __attribute__((noinline)) void run_w404_step(uint32_t tid,
                                                    uint64_t *rng,
                                                    PbitW4Totals *tot) {
    /* 1. Classical p-bit LHV convex-mixture ceiling |S| <= 2 */
    PbitW4LhvAccum acc;
    pbit_w4_lhv_accum_init(&acc);
    bool det_ok = true;
    for (uint32_t m = 0u; m < 16u; ++m) {
        int64_t a0 = ((m & 1u) != 0u) ? 1LL : -1LL;
        int64_t a1 = ((m & 2u) != 0u) ? 1LL : -1LL;
        int64_t b0 = ((m & 4u) != 0u) ? 1LL : -1LL;
        int64_t b1 = ((m & 8u) != 0u) ? 1LL : -1LL;
        if (!pbit_w4_chsh_verify_deterministic(a0, a1, b0, b1)) {
            det_ok = false;
        }
        uint32_t w = (uint32_t)((rng_next(rng) & 15ULL) + 1ULL);
        pbit_w4_lhv_accum_step(&acc, w, a0, a1, b0, b1);
    }
    bool lhv_ok = det_ok && pbit_w4_lhv_verify_ceiling(&acc);

    /* 2. Quantum Bell-CHSH S^2 = 8 > 4 separation + Tsirelson gap + No-Cloning */
    PbitW4Z8 eig = pbit_w4_z8_zero(), eig_sq = pbit_w4_z8_zero();
    bool tsir_ok = pbit_w4_verify_quantum_chsh_tsirelson(tid & 7u, &eig, &eig_sq);
    bool nc_ok = pbit_w4_verify_nocloning_witness();

    PbitW4Vec4 v;
    for (uint32_t i = 0u; i < 4u; ++i) {
        uint64_t r = rng_next(rng);
        v.v[i].c0 = (int64_t)(r & 15ULL) - 8LL;
        v.v[i].c1 = (int64_t)((r >> 4u) & 15ULL) - 8LL;
        v.v[i].c2 = (int64_t)((r >> 8u) & 15ULL) - 8LL;
        v.v[i].c3 = (int64_t)((r >> 12u) & 15ULL) - 8LL;
    }
    PbitW4Z8 gap = pbit_w4_z8_zero();
    bool gap_ok = pbit_w4_verify_bell_state_tsirelson_gap(&v, &gap);

    if (lhv_ok && tsir_ok && nc_ok && gap_ok) {
        tot->w404_ok += 1u;
    }
    tot->digest64 ^= pbit_w4_rotl64(
        (uint64_t)acc.weighted_chsh ^ (uint64_t)gap.c0 ^ (uint64_t)eig_sq.c0,
        tid & 63u);
}

static __attribute__((noinline)) void run_w405_step(uint32_t tid,
                                                    uint64_t *rng,
                                                    PbitW4Totals *tot) {
    /* 1. Reversible Feistel+shear bijection on Fin(2^8), Brent period finder, O(log T) jump */
    PbitW4BijectionParams bp;
    bp.bits = 8u;
    bp.rounds = (tid & 3u) + 1u;
    bp.key0 = (uint32_t)rng_next(rng);
    bp.key1 = (uint32_t)rng_next(rng);
    bp.key2 = (uint32_t)rng_next(rng);
    bp.key3 = (uint32_t)rng_next(rng);
    bp.shear_mul = (uint32_t)(rng_next(rng) | 1ULL);
    bp.shear_add = (uint32_t)rng_next(rng);

    uint32_t x0 = (uint32_t)(rng_next(rng) & 255ULL);
    uint32_t y1 = pbit_w4_bijection_step(&bp, x0);
    bool inv_ok = (pbit_w4_bijection_inv_step(&bp, y1) == x0);

    PbitW4CycleWitness cw = pbit_w4_brent_bijection(&bp, x0);
    uint64_t big_T = (rng_next(rng) & UINT64_C(0x3FFFFFFFFFF)) + UINT64_C(1000000);
    uint32_t ff = pbit_w4_bijection_fast_forward(&bp, x0, cw.period, big_T);
    uint64_t rem = pbit_w4_u64_mod_nodiv(big_T, (uint64_t)cw.period);
    uint32_t direct = pbit_w4_bijection_iter(&bp, x0, (uint32_t)rem);

    /* Exact Birkhoff shift invariance + fast long-horizon sum check */
    uint64_t obs_key = rng_next(rng);
    uint32_t shift_t = (uint32_t)((rng_next(rng) & 31ULL) + 1ULL);
    bool birk_inv = pbit_w4_birkhoff_verify_invariance(&bp, x0, cw.period, shift_t, obs_key);
    uint32_t short_T = (cw.period * 3u) + (shift_t & 7u);
    int64_t fast_s = pbit_w4_birkhoff_fast_sum(&bp, x0, cw.period, (uint64_t)short_T, obs_key);
    int64_t dir_s = pbit_w4_birkhoff_orbit_sum(&bp, x0, short_T, obs_key);

    /* 2. 2D Symplectic torus shear bijection + Brent recurrence + O(log T) jump */
    PbitW4TorusParams tp;
    tp.half_bits = 4u;
    tp.a = (uint32_t)((rng_next(rng) & 7ULL) + 1ULL);
    tp.b = (uint32_t)((rng_next(rng) & 7ULL) + 1ULL);
    tp.c = (uint32_t)(rng_next(rng) & 15ULL);
    uint32_t tx0 = (uint32_t)(rng_next(rng) & 255ULL);
    bool tinv_ok = (pbit_w4_torus_shear_inv_step(&tp, pbit_w4_torus_shear_step(&tp, tx0)) == tx0);
    PbitW4CycleWitness tcw = pbit_w4_brent_torus(&tp, tx0);
    uint32_t tff = pbit_w4_torus_fast_forward(&tp, tx0, tcw.period, big_T);
    uint32_t tdir = pbit_w4_torus_iter(&tp, tx0,
                                       (uint32_t)pbit_w4_u64_mod_nodiv(big_T, (uint64_t)tcw.period));

    if (inv_ok && (cw.valid_poincare == 1u) && (cw.preperiod_mu == 0u) &&
        (ff == direct) && birk_inv && (fast_s == dir_s) &&
        tinv_ok && (tcw.valid_poincare == 1u) && (tff == tdir)) {
        tot->w405_ok += 1u;
    }
    tot->digest64 ^= pbit_w4_rotl64(
        ((uint64_t)cw.period << 32u) ^ (uint64_t)fast_s ^ (uint64_t)tff,
        (tid + 7u) & 63u);
}

static __attribute__((noinline)) void run_w406_step(uint32_t tid,
                                                    uint64_t *rng,
                                                    PbitW4Totals *tot) {
    /* Multi-step Crooks-Jarzynski on S in {2,3}, T in {2,3} using alternating Glauber & Metropolis */
    uint32_t S = ((tid & 1u) == 0u) ? 2u : 3u;
    uint32_t T = ((tid & 2u) == 0u) ? 2u : 3u;
    memset(&g_pb_w4_sched, 0, sizeof(g_pb_w4_sched));
    g_pb_w4_sched.num_steps = T;
    g_pb_w4_sched.num_states = S;

    for (uint32_t t = 0u; t <= T; ++t) {
        for (uint32_t x = 0u; x < S; ++x) {
            g_pb_w4_sched.weights[t][x] = (rng_next(rng) & 3ULL) + 1ULL; /* 1..4 */
        }
    }

    uint64_t row_d = 128ULL;
    for (uint32_t t = 0u; t < T; ++t) {
        uint64_t min_d = pbit_w4_metropolis_min_row_sum(g_pb_w4_sched.weights[t + 1u], S, 1ULL);
        if (min_d + 16ULL > row_d) {
            row_d = min_d + 16ULL;
        }
    }
    g_pb_w4_sched.row_sum_d = row_d;

    bool built = true;
    for (uint32_t t = 0u; t < T; ++t) {
        if (((t ^ tid) & 1u) == 0u) {
            built = built && pbit_w4_build_glauber_kernel(
                g_pb_w4_sched.weights[t + 1u], S, 1ULL, row_d, g_pb_w4_sched.kernels[t]);
        } else {
            built = built && pbit_w4_build_metropolis_kernel(
                g_pb_w4_sched.weights[t + 1u], S, 1ULL, row_d, g_pb_w4_sched.kernels[t]);
        }
    }

    PbitW4JarzynskiReport rep;
    memset(&rep, 0, sizeof(rep));
    bool sched_ok = built && pbit_w4_verify_schedule(&g_pb_w4_sched);
    bool jarz_ok = sched_ok && pbit_w4_eval_jarzynski_exact(&g_pb_w4_sched, &rep);

    /* Exact Second-Law dissipation on compact 2-state 1-step schedule (fits cleanly in 128-bit) */
    PbitW4Schedule s2;
    memset(&s2, 0, sizeof(s2));
    s2.num_steps = 1u;
    s2.num_states = 2u;
    s2.weights[0][0] = (rng_next(rng) & 1ULL) + 1ULL;
    s2.weights[0][1] = (rng_next(rng) & 1ULL) + 1ULL;
    s2.weights[1][0] = (rng_next(rng) & 1ULL) + 1ULL;
    s2.weights[1][1] = (rng_next(rng) & 1ULL) + 1ULL;
    s2.row_sum_d = 6ULL;
    bool sl_ok = pbit_w4_build_glauber_kernel(s2.weights[1], 2u, 1ULL, s2.row_sum_d, s2.kernels[0]) &&
                 pbit_w4_verify_second_law_exact(&s2, NULL, NULL);

    /* V1 + W3 + W4 single-TU live coexistence + HWM1 table touch + BoN<->NoB */
    uint64_t v1_rot = pbit_rwxs_rotl64(rep.sum_rev_reweighted.lo ^ (uint64_t)tid, 5u);
    PbitW3Z8 w3_z = pbit_w3_z8_make((int64_t)rep.paths_total, 0LL, 0LL, 0LL);
    bool co_ok = (w3_z.a == (int64_t)rep.paths_total) &&
                 pbit_w4_bon_nob_involution_ok(tid) &&
                 (pbit_rwxs_ct_eq64(v1_rot, pbit_rwxs_rotl64(rep.sum_rev_reweighted.lo ^ (uint64_t)tid, 5u)) == 1u);
    bool tbl_ok = pbit_w4_hwm1_table_touch(&g_pb_w4_hwm1_tbl, tid, (uint8_t)(rep.paths_total & 0xFFULL));

    if (jarz_ok && sl_ok) {
        tot->w406_ok += 1u;
    }
    if (co_ok) {
        tot->coexist_ok += 1u;
    }
    if (tbl_ok) {
        tot->hwm1_tbl_ok += 1u;
    }
    tot->digest64 ^= pbit_w4_rotl64(rep.sum_fwd.lo ^ rep.sum_rev_reweighted.lo ^ v1_rot,
                                    (tid + 19u) & 63u);
}

static __attribute__((noinline)) uint32_t run_negative_controls(void) {
    uint32_t nc = 0u;

    /* NC1: W4-04 super-classical |S| > 2 rejected & non-sign LHV assignment fails closed */
    {
        PbitW4LhvAccum bad;
        pbit_w4_lhv_accum_init(&bad);
        pbit_w4_lhv_accum_step(&bad, 4u, 3LL, 1LL, -1LL, 1LL);
        if (!pbit_w4_chsh_verify_deterministic(3LL, 1LL, -1LL, 1LL) &&
            !pbit_w4_lhv_verify_ceiling(&bad) &&
            !pbit_w4_chsh_within_classical_bound(2829LL, 1000ULL)) {
            nc |= (1u << 0u);
        }
    }

    /* NC2: W4-04 No-Cloning rejects non-orthogonal pair & accepts orthogonal pair */
    {
        PbitW4Vec2 k0, k1, kp;
        k0.v[0] = pbit_w4_z8_sqrt2(); k0.v[1] = pbit_w4_z8_zero();
        k1.v[0] = pbit_w4_z8_zero();  k1.v[1] = pbit_w4_z8_sqrt2();
        kp.v[0] = pbit_w4_z8_of_int(1LL); kp.v[1] = pbit_w4_z8_of_int(1LL);
        PbitW4Z8 n2 = pbit_w4_z8_of_int(2LL);
        if (pbit_w4_nocloning_pair_allowed(&k0, &k1, n2) &&
            !pbit_w4_nocloning_pair_allowed(&k0, &kp, n2)) {
            nc |= (1u << 1u);
        }
    }

    /* NC3: W4-05 zero-div divmod p==0 fail-closed & NULL/period==0 fail-closed */
    {
        uint64_t q = 99ULL, r = 99ULL;
        pbit_w4_u64_divmod_nodiv(12345ULL, 0ULL, &q, &r);
        PbitW4CycleWitness cw_null = pbit_w4_brent_bijection(NULL, 7u);
        PbitW4CycleWitness tcw_null = pbit_w4_brent_torus(NULL, 7u);
        PbitW4BijectionParams bp = { 4u, 2u, 1u, 2u, 3u, 4u, 5u, 7u };
        bool birk_zero = !pbit_w4_birkhoff_verify_invariance(&bp, 0u, 0u, 1u, 1ULL);
        if (q == 0ULL && r == 0ULL && cw_null.valid_poincare == 0u &&
            tcw_null.valid_poincare == 0u && birk_zero) {
            nc |= (1u << 2u);
        }
    }

    /* NC4: W4-06 tampered kernel breaks detailed balance, Crooks path equality & Jarzynski */
    {
        PbitW4Schedule bad;
        memset(&bad, 0, sizeof(bad));
        bad.num_steps = 2u;
        bad.num_states = 2u;
        bad.row_sum_d = 10ULL;
        bad.weights[0][0] = 1ULL; bad.weights[0][1] = 3ULL;
        bad.weights[1][0] = 2ULL; bad.weights[1][1] = 2ULL;
        bad.weights[2][0] = 3ULL; bad.weights[2][1] = 1ULL;
        pbit_w4_build_glauber_kernel(bad.weights[1], 2u, 1ULL, 10ULL, bad.kernels[0]);
        pbit_w4_build_glauber_kernel(bad.weights[2], 2u, 1ULL, 10ULL, bad.kernels[1]);
        /* Break detailed balance while preserving row sum = 10 */
        bad.kernels[1][0][1] += 1ULL;
        bad.kernels[1][0][0] -= 1ULL;
        uint32_t p3[3] = { 0u, 0u, 1u };
        PbitW4JarzynskiReport rep;
        bool db_rej = !pbit_w4_verify_schedule(&bad);
        bool cr_rej = !pbit_w4_verify_crooks_path(&bad, p3, NULL);
        bool jz_rej = !pbit_w4_eval_jarzynski_exact(&bad, &rep);
        if (db_rej && cr_rej && jz_rej) {
            nc |= (1u << 3u);
        }
    }

    /* NC5: W4-06 zero weight & undersized row_sum_d fail closed in Glauber & Metropolis builders */
    {
        uint64_t w_zero[2] = { 0ULL, 3ULL };
        uint64_t w_ok[2] = { 3ULL, 5ULL };
        uint64_t k[PBIT_W4_CJ_MAX_STATES][PBIT_W4_CJ_MAX_STATES];
        bool g_z = !pbit_w4_build_glauber_kernel(w_zero, 2u, 1ULL, 16ULL, k);
        bool m_z = !pbit_w4_build_metropolis_kernel(w_zero, 2u, 1ULL, 16ULL, k);
        bool g_small = !pbit_w4_build_glauber_kernel(w_ok, 2u, 1ULL, 7ULL, k); /* 7 < 3+5 */
        bool m_small = !pbit_w4_build_metropolis_kernel(w_ok, 2u, 1ULL, 14ULL, k); /* 14 < 15 */
        if (g_z && m_z && g_small && m_small) {
            nc |= (1u << 4u);
        }
    }

    /* NC6: W4-06 exact Weighted AM-GM holds with strict inequality on non-uniform inputs & equality on uniform */
    {
        uint32_t p_eq[3] = { 2u, 3u, 1u };
        uint64_t a_eq[3] = { 5ULL, 5ULL, 5ULL };
        uint64_t a_ne[3] = { 2ULL, 7ULL, 11ULL };
        PbitW4U128 l1, r1, l2, r2;
        bool ok1 = pbit_w4_verify_weighted_am_gm(p_eq, a_eq, 3u, &l1, &r1);
        bool ok2 = pbit_w4_verify_weighted_am_gm(p_eq, a_ne, 3u, &l2, &r2);
        if (ok1 && pbit_w4_u128_eq(l1, r1) && ok2 && !pbit_w4_u128_eq(l2, r2)) {
            nc |= (1u << 5u);
        }
    }

    /* NC7: Bidirectional HWM1-64 1-bit tamper + wrong dir + wrong opcode + wrong key + replay */
    {
        PbitW4Hwm1State fst;
        pbit_w4_hwm1_state_init(&fst);
        PbitW4Hwm1Frame64 f, bf;
        pbit_w4_hwm1_seal(&f, PBIT_W4_HWM1_DIR_INBOUND, PBIT_W4_OP_CROOKS, 0u,
                          1ULL, 1ULL, 777ULL, 888ULL, PBIT_W4_HWM1_KEY0, PBIT_W4_HWM1_KEY1);
        bf = f;
        bf.payload_lo ^= 1ULL;
        bool v_tamp = pbit_w4_hwm1_verify(&fst, &bf, PBIT_W4_HWM1_DIR_INBOUND,
                                          PBIT_W4_OP_CROOKS, PBIT_W4_HWM1_KEY0, PBIT_W4_HWM1_KEY1);
        bool v_dir  = pbit_w4_hwm1_verify(&fst, &f, PBIT_W4_HWM1_DIR_OUTBOUND,
                                          PBIT_W4_OP_CROOKS, PBIT_W4_HWM1_KEY0, PBIT_W4_HWM1_KEY1);
        bool v_op   = pbit_w4_hwm1_verify(&fst, &f, PBIT_W4_HWM1_DIR_INBOUND,
                                          PBIT_W4_OP_BELL, PBIT_W4_HWM1_KEY0, PBIT_W4_HWM1_KEY1);
        bool v_key  = pbit_w4_hwm1_verify(&fst, &f, PBIT_W4_HWM1_DIR_INBOUND,
                                          PBIT_W4_OP_CROOKS, PBIT_W4_HWM1_KEY0 ^ 1ULL,
                                          PBIT_W4_HWM1_KEY1);
        bool v_ok   = pbit_w4_hwm1_verify(&fst, &f, PBIT_W4_HWM1_DIR_INBOUND,
                                          PBIT_W4_OP_CROOKS, PBIT_W4_HWM1_KEY0, PBIT_W4_HWM1_KEY1);
        bool v_rep  = pbit_w4_hwm1_verify(&fst, &f, PBIT_W4_HWM1_DIR_INBOUND,
                                          PBIT_W4_OP_CROOKS, PBIT_W4_HWM1_KEY0, PBIT_W4_HWM1_KEY1);
        if (!v_tamp && !v_dir && !v_op && !v_key && v_ok && !v_rep &&
            fst.accepted == 1ULL && fst.rejected == 5ULL) {
            nc |= (1u << 6u);
        }
    }

    return nc;
}

int main(void) {
    PbitW4Hwm1State rx, tx;
    pbit_w4_hwm1_state_init(&rx);
    pbit_w4_hwm1_state_init(&tx);

    PbitW4Hwm1Frame64 cmd;
    pbit_w4_hwm1_seal(&cmd, PBIT_W4_HWM1_DIR_INBOUND, PBIT_W4_OP_POINCARE, 0x04u,
                      1ULL, 1ULL, (uint64_t)PBIT_W4_TASKS, UINT64_C(0x404405406),
                      PBIT_W4_HWM1_KEY0, PBIT_W4_HWM1_KEY1);
    if (!pbit_w4_hwm1_verify(&rx, &cmd, PBIT_W4_HWM1_DIR_INBOUND, PBIT_W4_OP_POINCARE,
                             PBIT_W4_HWM1_KEY0, PBIT_W4_HWM1_KEY1)) {
        fprintf(stderr, "FATAL: inbound Wave 4 HWM1 verification failed\n");
        return 1;
    }

    memset(&g_pb_w4_hwm1_tbl, 0, sizeof(g_pb_w4_hwm1_tbl));

    PbitW4Totals tot;
    memset(&tot, 0, sizeof(tot));

    bool v2_self_ok = (pbit_ao_rwxs_v2_live_selfcheck() == 0);

    uint64_t wb0 = read_proc_write_bytes();
    uint64_t t0 = now_mono_ns();

    for (uint32_t tid = 0u; tid < PBIT_W4_TASKS; ++tid) {
        uint64_t rng = UINT64_C(0x5042573420270001) ^ ((uint64_t)tid * UINT64_C(0x9E3779B97F4A7C15));
        run_w404_step(tid, &rng, &tot);
        run_w405_step(tid, &rng, &tot);
        run_w406_step(tid, &rng, &tot);
    }

    uint32_t nc_mask = run_negative_controls();
    bool rt_ok = pbit_w4_hwm1_roundtrip(&rx, &tx, 2ULL, 1ULL, tot.digest64,
                                        (uint64_t)nc_mask, PBIT_W4_HWM1_KEY0,
                                        PBIT_W4_HWM1_KEY1);

    uint64_t t1 = now_mono_ns();
    uint64_t wb1 = read_proc_write_bytes();
    uint64_t hot_disk = (wb1 >= wb0) ? (wb1 - wb0) : 0ULL;

    PbitW4Hwm1Frame64 resp;
    pbit_w4_hwm1_seal(&resp, PBIT_W4_HWM1_DIR_OUTBOUND, PBIT_W4_OP_RESP, nc_mask,
                      3ULL, 1ULL, tot.digest64, hot_disk,
                      PBIT_W4_HWM1_KEY0, PBIT_W4_HWM1_KEY1);
    bool resp_ok = pbit_w4_hwm1_verify(&tx, &resp, PBIT_W4_HWM1_DIR_OUTBOUND,
                                       PBIT_W4_OP_RESP, PBIT_W4_HWM1_KEY0,
                                       PBIT_W4_HWM1_KEY1);

    uint32_t passed = (tot.w404_ok == PBIT_W4_TASKS &&
                       tot.w405_ok == PBIT_W4_TASKS &&
                       tot.w406_ok == PBIT_W4_TASKS &&
                       tot.coexist_ok == PBIT_W4_TASKS &&
                       tot.hwm1_tbl_ok == PBIT_W4_TASKS &&
                       v2_self_ok &&
                       nc_mask == 0x7Fu &&
                       rt_ok &&
                       resp_ok &&
                       hot_disk == 0ULL) ? 1u : 0u;

    printf("PBIT_AO_RWXS_W4_PASSED=%u TASKS=%u HWM1_FRAME_B=%zu\n",
           passed, PBIT_W4_TASKS, sizeof(PbitW4Hwm1Frame64));
    printf("GATES w4_04=%u w4_05=%u w4_06=%u coexist=%u v2_self=%u hwm1_tbl=%u hwm1_rt=%u hwm1_resp=%u nc_mask=0x%x\n",
           tot.w404_ok, tot.w405_ok, tot.w406_ok, tot.coexist_ok, v2_self_ok ? 1u : 0u,
           tot.hwm1_tbl_ok, rt_ok ? 1u : 0u, resp_ok ? 1u : 0u, nc_mask);
    printf("HOT_DISK_BYTES=%" PRIu64 " DIGEST64=0x%016" PRIx64 " HWM1_RESP_MAC=0x%016" PRIx64 "\n",
           hot_disk, tot.digest64, resp.mac64);
    printf("TIMING_HOT_NS=%" PRIu64 "\n", (t1 - t0));

    return passed ? 0 : 2;
}
