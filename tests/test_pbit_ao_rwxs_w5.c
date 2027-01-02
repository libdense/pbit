#define _POSIX_C_SOURCE 200809L
/*
 * test_pbit_ao_rwxs_w5.c — Wave 5 (OmegaStar) Colony Wiring Group 1 Harness for pbit
 *
 * Single-TU W3+W4+W5 coexistence: includes `pbit_ao_rwxs_w3.h`, `pbit_ao_rwxs_w4.h`,
 * and `pbit_ao_rwxs_w5.h` (W5-04 Binary Symplectic Pauli-Frame Syndrome Engine +
 * W5-05 Exact Integer TV/chi^2 Data-Processing Inequality & Dobrushin Ergodic Contraction).
 *
 * Pure-Softspace: 0 LUTs, 0 div/mod, 0 FMA, 0 libm, 0 heap, <= 4 KiB stack/fn, 0 B hot disk,
 * bidirectional fail-closed HWM1-64 + 128 B N5 XOR WAL + 16 KiB L1d table, 8 destructive NCs.
 */

#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "pbit_ao_rwxs_w3.h"
#include "pbit_ao_rwxs_w4.h"
#include "pbit_ao_rwxs_w5.h"

#define PBIT_W5_TASKS 2048u

static PbitW5L1dStateTable16K g_pb_w5_l1d_tbl;
static PbitW5Channel          g_pb_w5_k1;
static PbitW5Channel          g_pb_w5_k2;
static PbitW5Channel          g_pb_w5_k12;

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
    return pbit_w5_splitmix64(*st);
}

typedef struct {
    uint32_t w504_ok;
    uint32_t w505_tv_ok;
    uint32_t w505_chi2_ok;
    uint32_t w505_sub_ok;
    uint32_t wal_ok;
    uint32_t coexist_ok;
    uint32_t l1d_ok;
    uint64_t digest64;
    uint64_t last_syn;
} PbitW5Totals;

static __attribute__((noinline)) void build_random_channel(uint64_t *rng,
                                                           uint32_t n,
                                                           uint32_t m,
                                                           int64_t scale_d,
                                                           PbitW5Channel *ch) {
    ch->n = n;
    ch->m = m;
    ch->scale_d = scale_d;
    for (uint32_t idx = 0u; idx < PBIT_W5_MAX_DIM * PBIT_W5_MAX_DIM; ++idx) {
        ch->k[idx] = 0LL;
    }
    for (uint32_t i = 0u; i < n; ++i) {
        int64_t rem = scale_d - (int64_t)m; /* reserve >= 1 per entry for strict positivity */
        for (uint32_t y = 0u; y < m; ++y) {
            int64_t v = 1LL;
            if (y + 1u == m) {
                v += rem;
                rem = 0LL;
            } else if (rem > 0LL) {
                int64_t take = (int64_t)(rng_next(rng) & 7ULL);
                if (take > rem) {
                    take = rem;
                }
                v += take;
                rem -= take;
            }
            ch->k[(i * PBIT_W5_MAX_DIM) + y] = v;
        }
    }
}

static __attribute__((noinline)) void run_w504_step(uint32_t tid,
                                                    uint64_t *rng,
                                                    PbitW5Totals *tot) {
    const uint32_t n = 6u;
    PbitW5PauliFrame64 stab[6];
    for (uint32_t i = 0u; i < n; ++i) {
        stab[i] = pbit_w5_pauli_make(0ULL, UINT64_C(1) << i, (tid >> i) & 1u, n);
    }

    uint64_t ex = rng_next(rng) & 63ULL;
    uint64_t ez = rng_next(rng) & 63ULL;
    PbitW5PauliFrame64 err = pbit_w5_pauli_make(ex, ez, 0u, n);
    uint64_t syn0 = pbit_w5_syndrome64(stab, n, err);

    for (uint32_t step = 0u; step < 8u; ++step) {
        uint32_t q0 = (uint32_t)((rng_next(rng) + step) & 3ULL);
        uint32_t q1 = q0 + 1u + (step & 1u);
        uint32_t kind = step & 3u;
        if (kind == 0u) {
            for (uint32_t j = 0u; j < n; ++j) {
                stab[j] = pbit_w5_gate_h(stab[j], q0);
            }
            err = pbit_w5_gate_h(err, q0);
        } else if (kind == 1u) {
            for (uint32_t j = 0u; j < n; ++j) {
                stab[j] = pbit_w5_gate_s(stab[j], q0);
            }
            err = pbit_w5_gate_s(err, q0);
        } else if (kind == 2u) {
            for (uint32_t j = 0u; j < n; ++j) {
                stab[j] = pbit_w5_gate_cnot(stab[j], q0, q1);
            }
            err = pbit_w5_gate_cnot(err, q0, q1);
        } else {
            for (uint32_t j = 0u; j < n; ++j) {
                stab[j] = pbit_w5_gate_cz(stab[j], q0, q1);
            }
            err = pbit_w5_gate_cz(err, q0, q1);
        }
    }

    bool valid = pbit_w5_tableau_validate_stabilizer(stab, n, n);
    uint64_t syn1 = pbit_w5_syndrome64(stab, n, err);
    uint32_t p4 = pbit_w5_pauli_mul_phase4(stab[0], stab[1]);
    PbitW5PauliFrame64 prod = pbit_w5_pauli_mul(stab[0], stab[1]);
    bool mul_ok = ((p4 & 1u) == 0u) && (pbit_w5_omega(prod, stab[2]) == 0u);

    if (valid && (syn0 == syn1) && mul_ok) {
        tot->w504_ok += 1u;
    }
    tot->last_syn = syn1;
    tot->digest64 ^= pbit_w5_rotl64(syn1 ^ stab[0].x_mask ^ stab[5].z_mask, tid & 63u);
}

static __attribute__((noinline)) void run_w505_step(uint32_t tid,
                                                    uint64_t *rng,
                                                    PbitW5Totals *tot) {
    /* Build two strictly positive Markov channels K1 (4->4, D=16) and K2 (4->4, D=16) */
    const uint32_t n = 4u;
    const uint32_t m = 4u;
    build_random_channel(rng, n, m, 16LL, &g_pb_w5_k1);
    build_random_channel(rng, m, m, 16LL, &g_pb_w5_k2);

    /* Two strictly positive integer probability vectors p, q of equal total mass = 24 */
    int64_t p[PBIT_W5_MAX_DIM] = { 0LL };
    int64_t q[PBIT_W5_MAX_DIM] = { 0LL };
    int64_t rem_p = 20LL, rem_q = 20LL;
    for (uint32_t i = 0u; i < n; ++i) {
        if (i + 1u == n) {
            p[i] = 1LL + rem_p;
            q[i] = 1LL + rem_q;
        } else {
            int64_t tp = (int64_t)(rng_next(rng) & 7ULL);
            int64_t tq = (int64_t)(rng_next(rng) & 7ULL);
            if (tp > rem_p) { tp = rem_p; }
            if (tq > rem_q) { tq = rem_q; }
            p[i] = 1LL + tp; rem_p -= tp;
            q[i] = 1LL + tq; rem_q -= tq;
        }
    }

    int64_t kp[PBIT_W5_MAX_DIM] = { 0LL };
    int64_t kq[PBIT_W5_MAX_DIM] = { 0LL };
    bool app_ok = pbit_w5_channel_apply(&g_pb_w5_k1, p, kp) &&
                  pbit_w5_channel_apply(&g_pb_w5_k1, q, kq);

    PbitW5DpiReport dpi;
    memset(&dpi, 0, sizeof(dpi));
    bool tv_ok = app_ok && pbit_w5_certify_tv_dobrushin(&g_pb_w5_k1, p, q, kp, kq, &dpi);

    PbitW5Chi2Report chi2;
    memset(&chi2, 0, sizeof(chi2));
    bool chi2_ok = app_ok && pbit_w5_certify_chi2_dpi(&g_pb_w5_k1, p, q, kp, kq, &chi2);

    int64_t dob1 = 0LL, dob2 = 0LL, dob12 = 0LL;
    bool sub_ok = pbit_w5_check_submultiplicative(&g_pb_w5_k1, &g_pb_w5_k2, &g_pb_w5_k12,
                                                  &dob1, &dob2, &dob12);

    /* N5 128 B XOR WAL apply + rollback */
    PbitW5Wal128 w0, wcur, wdelta;
    for (uint32_t i = 0u; i < 16u; ++i) {
        w0.words[i] = rng_next(rng);
        wcur.words[i] = w0.words[i];
        wdelta.words[i] = rng_next(rng);
    }
    pbit_w5_n5_wal_apply(&wcur, &wdelta);
    pbit_w5_n5_wal_rollback(&wcur, &wdelta);
    bool wal_ok = pbit_w5_n5_wal_equal(&w0, &wcur);

    /* W3 + W4 + W5 single-TU live coexistence */
    PbitW3Z8 w3_z = pbit_w3_z8_make((int64_t)dpi.l1_out, 0LL, 0LL, 0LL);
    uint32_t odd_a = ((uint32_t)tid << 1u) | 1u;
    uint32_t w4_inv = pbit_w4_u32_odd_inv(odd_a);
    bool co_ok = (w3_z.a == (int64_t)dpi.l1_out) &&
                 ((odd_a * w4_inv) == 1u) &&
                 pbit_w5_bon_nob_involution_ok(tid);

    uint64_t ch_hash = pbit_w5_splitmix64((uint64_t)dob12 ^ dpi.l1_out ^ chi2.chi2_num_out.lo);
    bool l1d_ok = pbit_w5_l1d_slot_record(&g_pb_w5_l1d_tbl, tid, ch_hash, &dpi, &chi2,
                                          n, m, tot->last_syn ^ ((uint64_t)sub_ok << 32u));

    if (tv_ok)   { tot->w505_tv_ok += 1u; }
    if (chi2_ok) { tot->w505_chi2_ok += 1u; }
    if (sub_ok)  { tot->w505_sub_ok += 1u; }
    if (wal_ok)  { tot->wal_ok += 1u; }
    if (co_ok)   { tot->coexist_ok += 1u; }
    if (l1d_ok)  { tot->l1d_ok += 1u; }
    tot->digest64 ^= pbit_w5_rotl64(ch_hash ^ (uint64_t)dob1 ^ (uint64_t)w4_inv,
                                    (tid + 13u) & 63u);
}

static __attribute__((noinline)) uint32_t run_negative_controls(void) {
    uint32_t nc = 0u;

    /* NC1: W5-04 anticommuting generators & k > n ceiling rejected */
    {
        PbitW5PauliFrame64 bad[2];
        bad[0] = pbit_w5_pauli_make(1ULL, 0ULL, 0u, 2u);
        bad[1] = pbit_w5_pauli_make(0ULL, 1ULL, 0u, 2u);
        PbitW5PauliFrame64 over[3];
        over[0] = pbit_w5_pauli_make(0ULL, 1ULL, 0u, 2u);
        over[1] = pbit_w5_pauli_make(0ULL, 2ULL, 0u, 2u);
        over[2] = pbit_w5_pauli_make(0ULL, 3ULL, 0u, 2u);
        if (!pbit_w5_tableau_validate_stabilizer(bad, 2u, 2u) &&
            !pbit_w5_tableau_validate_stabilizer(over, 3u, 2u)) {
            nc |= (1u << 0u);
        }
    }

    /* NC2: W5-05 negative entry or bad row sum fails channel validation */
    {
        PbitW5Channel bad_neg, bad_sum;
        memset(&bad_neg, 0, sizeof(bad_neg));
        bad_neg.n = 2u; bad_neg.m = 2u; bad_neg.scale_d = 4LL;
        bad_neg.k[0] = 5LL; bad_neg.k[1] = -1LL;
        bad_neg.k[PBIT_W5_MAX_DIM + 0u] = 2LL; bad_neg.k[PBIT_W5_MAX_DIM + 1u] = 2LL;

        memset(&bad_sum, 0, sizeof(bad_sum));
        bad_sum.n = 2u; bad_sum.m = 2u; bad_sum.scale_d = 4LL;
        bad_sum.k[0] = 2LL; bad_sum.k[1] = 1LL; /* sum = 3 != 4 */
        bad_sum.k[PBIT_W5_MAX_DIM + 0u] = 2LL; bad_sum.k[PBIT_W5_MAX_DIM + 1u] = 2LL;

        if (!pbit_w5_channel_validate(&bad_neg) && !pbit_w5_channel_validate(&bad_sum)) {
            nc |= (1u << 1u);
        }
    }

    /* NC3: W5-05 mismatched mass vectors p, q rejected by TV/Dobrushin certifier */
    {
        PbitW5Channel ch;
        memset(&ch, 0, sizeof(ch));
        ch.n = 2u; ch.m = 2u; ch.scale_d = 4LL;
        ch.k[0] = 3LL; ch.k[1] = 1LL;
        ch.k[PBIT_W5_MAX_DIM + 0u] = 1LL; ch.k[PBIT_W5_MAX_DIM + 1u] = 3LL;
        int64_t p[2] = { 3LL, 1LL };
        int64_t q[2] = { 2LL, 1LL }; /* mass 3 != 4 */
        int64_t kp[2], kq[2];
        pbit_w5_channel_apply(&ch, p, kp);
        pbit_w5_channel_apply(&ch, q, kq);
        if (!pbit_w5_certify_tv_dobrushin(&ch, p, q, kp, kq, NULL)) {
            nc |= (1u << 2u);
        }
    }

    /* NC4: W5-05 inflated fake output kp violating Dobrushin bound fails closed */
    {
        PbitW5Channel ch;
        memset(&ch, 0, sizeof(ch));
        ch.n = 2u; ch.m = 2u; ch.scale_d = 4LL;
        ch.k[0] = 2LL; ch.k[1] = 2LL; /* constant channel: dob == 0! */
        ch.k[PBIT_W5_MAX_DIM + 0u] = 2LL; ch.k[PBIT_W5_MAX_DIM + 1u] = 2LL;
        int64_t p[2] = { 4LL, 0LL };
        int64_t q[2] = { 0LL, 4LL };
        int64_t fake_kp[2] = { 10LL, 6LL }; /* preserves mass 16, violates dob==0 contraction */
        int64_t real_kq[2] = { 8LL, 8LL };
        if (!pbit_w5_certify_tv_dobrushin(&ch, p, q, fake_kp, real_kq, NULL)) {
            nc |= (1u << 3u);
        }
    }

    /* NC5: W5-05 zero-mass reference q[i] == 0 fails closed in chi^2 DPI certifier */
    {
        PbitW5Channel ch;
        memset(&ch, 0, sizeof(ch));
        ch.n = 2u; ch.m = 2u; ch.scale_d = 4LL;
        ch.k[0] = 3LL; ch.k[1] = 1LL;
        ch.k[PBIT_W5_MAX_DIM + 0u] = 1LL; ch.k[PBIT_W5_MAX_DIM + 1u] = 3LL;
        int64_t p[2] = { 2LL, 2LL };
        int64_t q[2] = { 4LL, 0LL }; /* q[1] == 0 -> must fail closed */
        int64_t kp[2], kq[2];
        pbit_w5_channel_apply(&ch, p, kp);
        pbit_w5_channel_apply(&ch, q, kq);
        if (!pbit_w5_certify_chi2_dpi(&ch, p, q, kp, kq, NULL)) {
            nc |= (1u << 4u);
        }
    }

    /* NC6: W5-05 tampered chi^2 output violating Cauchy-Schwarz DPI fails closed */
    {
        PbitW5Channel ch;
        memset(&ch, 0, sizeof(ch));
        ch.n = 2u; ch.m = 2u; ch.scale_d = 4LL;
        ch.k[0] = 2LL; ch.k[1] = 2LL;
        ch.k[PBIT_W5_MAX_DIM + 0u] = 2LL; ch.k[PBIT_W5_MAX_DIM + 1u] = 2LL;
        int64_t p[2] = { 3LL, 1LL };
        int64_t q[2] = { 2LL, 2LL };
        int64_t fake_kp[2] = { 15LL, 1LL }; /* mass 16, huge chi^2 > input chi^2 */
        int64_t real_kq[2] = { 8LL, 8LL };
        if (!pbit_w5_certify_chi2_dpi(&ch, p, q, fake_kp, real_kq, NULL)) {
            nc |= (1u << 5u);
        }
    }

    /* NC7: W5-05 mismatched inner dimensions fail channel composition & Dobrushin pair check */
    {
        PbitW5Channel a, b, out;
        memset(&a, 0, sizeof(a));
        memset(&b, 0, sizeof(b));
        a.n = 2u; a.m = 3u; a.scale_d = 3LL;
        a.k[0] = 1LL; a.k[1] = 1LL; a.k[2] = 1LL;
        a.k[PBIT_W5_MAX_DIM + 0u] = 1LL; a.k[PBIT_W5_MAX_DIM + 1u] = 1LL; a.k[PBIT_W5_MAX_DIM + 2u] = 1LL;
        b.n = 2u; b.m = 2u; b.scale_d = 2LL; /* a.m=3 != b.n=2 */
        b.k[0] = 1LL; b.k[1] = 1LL;
        b.k[PBIT_W5_MAX_DIM + 0u] = 1LL; b.k[PBIT_W5_MAX_DIM + 1u] = 1LL;
        if (!pbit_w5_channel_compose(&a, &b, &out) &&
            !pbit_w5_check_submultiplicative(&a, &b, &out, NULL, NULL, NULL)) {
            nc |= (1u << 6u);
        }
    }

    /* NC8: Bidirectional HWM1-64 1-bit tamper + wrong dir + wrong opcode + wrong key + replay */
    {
        PbitW5Hwm1State fst;
        pbit_w5_hwm1_state_init(&fst);
        PbitW5Hwm1Frame64 f, bf;
        pbit_w5_hwm1_seal(&f, PBIT_W5_HWM1_DIR_INBOUND, PBIT_W5_OP_DPI_DOBRUSHIN, 0u,
                          1ULL, 1ULL, 777ULL, 888ULL, PBIT_W5_HWM1_KEY0, PBIT_W5_HWM1_KEY1);
        bf = f;
        bf.payload_lo ^= 1ULL;
        bool v_tamp = pbit_w5_hwm1_verify(&fst, &bf, PBIT_W5_HWM1_DIR_INBOUND,
                                          PBIT_W5_OP_DPI_DOBRUSHIN, PBIT_W5_HWM1_KEY0,
                                          PBIT_W5_HWM1_KEY1);
        bool v_dir  = pbit_w5_hwm1_verify(&fst, &f, PBIT_W5_HWM1_DIR_OUTBOUND,
                                          PBIT_W5_OP_DPI_DOBRUSHIN, PBIT_W5_HWM1_KEY0,
                                          PBIT_W5_HWM1_KEY1);
        bool v_op   = pbit_w5_hwm1_verify(&fst, &f, PBIT_W5_HWM1_DIR_INBOUND,
                                          PBIT_W5_OP_SYNDROME, PBIT_W5_HWM1_KEY0,
                                          PBIT_W5_HWM1_KEY1);
        bool v_key  = pbit_w5_hwm1_verify(&fst, &f, PBIT_W5_HWM1_DIR_INBOUND,
                                          PBIT_W5_OP_DPI_DOBRUSHIN, PBIT_W5_HWM1_KEY0 ^ 1ULL,
                                          PBIT_W5_HWM1_KEY1);
        bool v_ok   = pbit_w5_hwm1_verify(&fst, &f, PBIT_W5_HWM1_DIR_INBOUND,
                                          PBIT_W5_OP_DPI_DOBRUSHIN, PBIT_W5_HWM1_KEY0,
                                          PBIT_W5_HWM1_KEY1);
        bool v_rep  = pbit_w5_hwm1_verify(&fst, &f, PBIT_W5_HWM1_DIR_INBOUND,
                                          PBIT_W5_OP_DPI_DOBRUSHIN, PBIT_W5_HWM1_KEY0,
                                          PBIT_W5_HWM1_KEY1);
        if (!v_tamp && !v_dir && !v_op && !v_key && v_ok && !v_rep &&
            fst.accepted == 1ULL && fst.rejected == 5ULL) {
            nc |= (1u << 7u);
        }
    }

    return nc;
}

int main(void) {
    PbitW5Hwm1State rx, tx;
    pbit_w5_hwm1_state_init(&rx);
    pbit_w5_hwm1_state_init(&tx);

    PbitW5Hwm1Frame64 cmd;
    pbit_w5_hwm1_seal(&cmd, PBIT_W5_HWM1_DIR_INBOUND, PBIT_W5_OP_DPI_DOBRUSHIN, 0x05u,
                      1ULL, 1ULL, (uint64_t)PBIT_W5_TASKS, UINT64_C(0x504505),
                      PBIT_W5_HWM1_KEY0, PBIT_W5_HWM1_KEY1);
    bool in_ok = pbit_w5_hwm1_verify(&rx, &cmd, PBIT_W5_HWM1_DIR_INBOUND,
                                     PBIT_W5_OP_DPI_DOBRUSHIN, PBIT_W5_HWM1_KEY0,
                                     PBIT_W5_HWM1_KEY1);
    if (!in_ok) {
        fprintf(stderr, "FATAL: inbound Wave 5 HWM1 verification failed\n");
        return 1;
    }

    pbit_w5_l1d_table_reset(&g_pb_w5_l1d_tbl);
    PbitW5Totals tot;
    memset(&tot, 0, sizeof(tot));

    uint64_t wb0 = read_proc_write_bytes();
    uint64_t t0 = now_mono_ns();

    for (uint32_t tid = 0u; tid < PBIT_W5_TASKS; ++tid) {
        uint64_t rng = UINT64_C(0x5042573520270001) ^ ((uint64_t)tid * UINT64_C(0x9E3779B97F4A7C15));
        run_w504_step(tid, &rng, &tot);
        run_w505_step(tid, &rng, &tot);
    }

    tot.digest64 ^= pbit_w5_l1d_table_digest(&g_pb_w5_l1d_tbl);
    uint32_t nc_mask = run_negative_controls();
    bool rt_ok = pbit_w5_hwm1_roundtrip(&rx, &tx, 2ULL, 1ULL, tot.digest64,
                                        (uint64_t)nc_mask, PBIT_W5_HWM1_KEY0,
                                        PBIT_W5_HWM1_KEY1);

    uint64_t t1 = now_mono_ns();
    uint64_t wb1 = read_proc_write_bytes();
    uint64_t hot_disk = (wb1 >= wb0) ? (wb1 - wb0) : 0ULL;

    PbitW5Hwm1Frame64 resp;
    pbit_w5_hwm1_seal(&resp, PBIT_W5_HWM1_DIR_OUTBOUND, PBIT_W5_OP_RESP, nc_mask,
                      3ULL, 1ULL, tot.digest64, hot_disk,
                      PBIT_W5_HWM1_KEY0, PBIT_W5_HWM1_KEY1);
    bool resp_ok = pbit_w5_hwm1_verify(&tx, &resp, PBIT_W5_HWM1_DIR_OUTBOUND,
                                       PBIT_W5_OP_RESP, PBIT_W5_HWM1_KEY0,
                                       PBIT_W5_HWM1_KEY1);
    uint32_t hwm1_bidir_ok = (in_ok && rt_ok && resp_ok && ((nc_mask & (1u << 7u)) != 0u)) ? 1u : 0u;
    uint32_t nc_pass = pbit_w5_popcount64((uint64_t)nc_mask);

    uint32_t passed = (tot.w504_ok == PBIT_W5_TASKS &&
                       tot.w505_tv_ok == PBIT_W5_TASKS &&
                       tot.w505_chi2_ok == PBIT_W5_TASKS &&
                       tot.w505_sub_ok == PBIT_W5_TASKS &&
                       tot.wal_ok == PBIT_W5_TASKS &&
                       tot.coexist_ok == PBIT_W5_TASKS &&
                       tot.l1d_ok == PBIT_W5_TASKS &&
                       nc_mask == 0xFFu &&
                       hwm1_bidir_ok == 1u &&
                       hot_disk == 0ULL) ? 1u : 0u;

    printf("PBIT_AO_RWXS_W5_PASSED=%u TASKS=%u HWM1_FRAME_B=%zu HWM1_BIDIR_OK=%u NC_PASS=%u/8\n",
           passed, PBIT_W5_TASKS, sizeof(PbitW5Hwm1Frame64), hwm1_bidir_ok, nc_pass);
    printf("GATES w5_04=%u w5_05_tv=%u w5_05_chi2=%u w5_05_sub=%u wal=%u coexist=%u l1d=%u nc_mask=0x%x\n",
           tot.w504_ok, tot.w505_tv_ok, tot.w505_chi2_ok, tot.w505_sub_ok,
           tot.wal_ok, tot.coexist_ok, tot.l1d_ok, nc_mask);
    printf("HOT_DISK_BYTES=%" PRIu64 " DIGEST64=0x%016" PRIx64 " HWM1_RESP_MAC=0x%016" PRIx64 "\n",
           hot_disk, tot.digest64, resp.mac64);
    printf("TIMING_HOT_NS=%" PRIu64 "\n", (t1 - t0));

    return passed ? 0 : 2;
}
