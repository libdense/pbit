#define _POSIX_C_SOURCE 200809L
/*
 * test_pbit_ao_rwxs_w3.c — Wave 3 Colony Wiring Group 2 Verification Harness for pbit
 *
 * Compiles directly through src/pbit_alpha_omega_waves.h -> pbit_ao_rwxs_v1.h ->
 * pbit_ao_rwxs_w3.h (verifying 0 regressions on v1/v2 + W3-03/W3-04/W3-10).
 * Pure-Softspace: 0 LUTs, 0 div/mod, 0 FMA, 0 libm, 0 heap, <= 4 KiB stack/fn, 0 B hot disk,
 * bidirectional fail-closed HWM1-64 + 16 KiB HWM1 basin table, 7 destructive NCs.
 */

#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "pbit_alpha_omega_waves.h"

#define PBIT_W3_TEST_TASKS 4096u

static uint64_t read_proc_write_bytes(void) {
    FILE *fp = fopen("/proc/self/io", "r");
    if (!fp) { return 0ULL; }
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

static inline uint64_t splitmix64_next(uint64_t *st) {
    uint64_t z = (*st += UINT64_C(0x9E3779B97F4A7C15));
    z = (z ^ (z >> 30u)) * UINT64_C(0xBF58476D1CE4E5B9);
    z = (z ^ (z >> 27u)) * UINT64_C(0x94D049BB133111EB);
    return z ^ (z >> 31u);
}

static PbitW3Hwm1Table16K g_pbit_w3_hwm1_tbl;

typedef struct {
    uint32_t w303_ok;
    uint32_t w304_ok;
    uint32_t w310_ok;
    uint32_t hwm1_tbl_ok;
    uint64_t digest64;
} PbitW3TestResult;

static __attribute__((noinline)) void run_pbit_w303_task(uint32_t tid,
                                                         uint64_t *rng,
                                                         PbitW3TestResult *res) {
    PbitW3Mat4 bell, ph, prm, hq0, pinched, cls;
    bool psi_var = ((tid & 1u) != 0u);
    uint32_t phase_k = (tid >> 1u) & 7u;
    pbit_w3_qce_make_bell_phase(phase_k, psi_var, &bell);

    uint64_t p_rw = 0ULL, p_w = 0ULL;
    bool wit_bell = pbit_w3_qce_entanglement_witness(&bell, &p_rw, &p_w);
    uint64_t p_diag = pbit_w3_qce_mat4_diag_purity(&bell);
    uint64_t p_def  = pbit_w3_qce_decoherence_defect(&bell);
    PbitW3Z8 tr = pbit_w3_qce_mat4_trace(&bell);

    uint32_t phases[4];
    uint64_t r0 = splitmix64_next(rng);
    phases[0] = (uint32_t)(r0 & 7ULL);
    phases[1] = (uint32_t)((r0 >> 3u) & 7ULL);
    phases[2] = (uint32_t)((r0 >> 6u) & 7ULL);
    phases[3] = (uint32_t)((r0 >> 9u) & 7ULL);
    pbit_w3_qce_phase_conj(&bell, phases, &ph);
    uint64_t p_ph = pbit_w3_qce_mat4_purity(&ph);

    uint32_t perm[4] = { 0u, 2u, 1u, 3u }; /* SWAP permutation */
    pbit_w3_qce_perm_conj(&ph, perm, &prm);
    uint64_t p_prm = pbit_w3_qce_mat4_purity(&prm);

    pbit_w3_qce_hadamard_q0_conj(&bell, &hq0);
    uint64_t p_hq0 = pbit_w3_qce_mat4_purity(&hq0);

    pbit_w3_qce_mat4_pinch(&bell, &pinched);
    uint64_t p_pin_rw = 0ULL, p_pin_w = 0ULL;
    bool wit_pin = pbit_w3_qce_entanglement_witness(&pinched, &p_pin_rw, &p_pin_w);

    uint64_t rc = splitmix64_next(rng);
    int64_t c00 = (int64_t)((rc & 63ULL) + 1ULL);
    int64_t c01 = (int64_t)(((rc >> 8u) & 63ULL) + 1ULL);
    int64_t c10 = (int64_t)(((rc >> 16u) & 63ULL) + 1ULL);
    int64_t c11 = (int64_t)(((rc >> 24u) & 63ULL) + 1ULL);
    pbit_w3_qce_make_classical(c00, c01, c10, c11, &cls);
    uint64_t p_cls_rw = 0ULL, p_cls_w = 0ULL;
    bool wit_cls = pbit_w3_qce_entanglement_witness(&cls, &p_cls_rw, &p_cls_w);

    bool ok = pbit_w3_qce_mat4_is_hermitian(&bell) &&
              pbit_w3_qce_mat4_is_hermitian(&ph) &&
              pbit_w3_qce_mat4_is_hermitian(&hq0) &&
              pbit_w3_z8_eq(tr, pbit_w3_z8_from_i64(2)) &&
              wit_bell && (p_rw == 4ULL) && (p_w == 2ULL) &&
              (p_diag == 2ULL) && (p_def == 2ULL) && (p_rw == p_diag + p_def) &&
              (p_ph == p_rw) && (p_prm == p_rw) && (p_hq0 == (p_rw << 2u)) &&
              !wit_pin && (p_pin_rw == 2ULL) && (p_pin_w == 2ULL) &&
              (pbit_w3_qce_decoherence_defect(&pinched) == 0ULL) &&
              !wit_cls && (p_cls_rw <= p_cls_w) &&
              (pbit_w3_qce_decoherence_defect(&cls) == 0ULL);

    if (ok) { res->w303_ok += 1u; }
    res->digest64 ^= pbit_w3_rotl64(p_hq0 ^ p_cls_rw ^ p_cls_w ^ (uint64_t)tr.a, tid & 63u);
}

static __attribute__((noinline)) void run_pbit_w304_task(uint32_t tid,
                                                         uint64_t *rng,
                                                         PbitW3TestResult *res) {
    int64_t xa = (int64_t)((int64_t)(splitmix64_next(rng) & 1023ULL) - 512);
    int64_t xb = (int64_t)((int64_t)(splitmix64_next(rng) & 1023ULL) - 512);
    int64_t xc = (int64_t)((int64_t)(splitmix64_next(rng) & 1023ULL) - 512);
    int64_t xd = (int64_t)((int64_t)(splitmix64_next(rng) & 1023ULL) - 512);
    PbitW3Z8 zx = pbit_w3_z8_make(xa, xb, xc, xd);
    PbitW3Z8 zd = pbit_w3_z8_mul_delta(zx);
    bool delta_ok = pbit_w3_z8_is_div_delta(zd) &&
                    pbit_w3_z8_eq(pbit_w3_z8_div_delta(zd), zx);

    PbitW3State4 st;
    st.a00 = pbit_w3_d8_one();
    st.a01 = pbit_w3_d8_zero();
    st.a10 = pbit_w3_d8_zero();
    st.a11 = pbit_w3_d8_zero();
    uint32_t sde0 = pbit_w3_state4_sde(&st);
    pbit_w3_state4_h0(&st);
    uint32_t sde1 = pbit_w3_state4_sde(&st);
    pbit_w3_state4_t0(&st);
    pbit_w3_state4_h0(&st);
    uint32_t sde2 = pbit_w3_state4_sde(&st);
    pbit_w3_state4_cnot(&st);
    pbit_w3_state4_cnot(&st);
    PbitW3State4 st_chk = st;
    pbit_w3_state4_h1(&st_chk);
    pbit_w3_state4_h1(&st_chk);
    for (uint32_t k = 0u; k < 8u; ++k) {
        pbit_w3_state4_t1(&st_chk);
    }
    bool inv_ok = pbit_w3_d8_eq(st.a00, st_chk.a00) &&
                  pbit_w3_d8_eq(st.a01, st_chk.a01) &&
                  pbit_w3_d8_eq(st.a10, st_chk.a10) &&
                  pbit_w3_d8_eq(st.a11, st_chk.a11);

    uint32_t r_req = (tid & 7u) + 1u;
    uint32_t b_floor = pbit_w3_sde_coupled_budget_floor(sde2, sde0, r_req, 0u);
    bool budget_ok = (sde0 == 0u) && (sde1 == 1u) && (sde2 == 2u) &&
                     pbit_w3_sde_magic_budget_feasible(b_floor, sde2, sde0, r_req, 0u) &&
                     !pbit_w3_sde_magic_budget_feasible(b_floor - 1u, sde2, sde0, r_req, 0u) &&
                     pbit_w3_sde_cut_rank_pigeonhole_ok(r_req, UINT64_C(1) << r_req) &&
                     !pbit_w3_sde_cut_rank_pigeonhole_ok(r_req, (UINT64_C(1) << r_req) + 1ULL);

    int64_t ya = (int64_t)((int64_t)(splitmix64_next(rng) & 1023ULL) - 512);
    int64_t yb = (int64_t)((int64_t)(splitmix64_next(rng) & 1023ULL) - 512);
    int64_t yc = (int64_t)((int64_t)(splitmix64_next(rng) & 1023ULL) - 512);
    int64_t yd = (int64_t)((int64_t)(splitmix64_next(rng) & 1023ULL) - 512);
    PbitW3Z8 zy = pbit_w3_z8_make(ya, yb, yc, yd);
    PbitW3Crt3 cx = pbit_w3_crt3_eval_z8(zx);
    PbitW3Crt3 cy = pbit_w3_crt3_eval_z8(zy);
    PbitW3Crt3 c_add_d = pbit_w3_crt3_eval_z8(pbit_w3_z8_add(zx, zy));
    PbitW3Crt3 c_add_r = pbit_w3_crt3_add(cx, cy);
    PbitW3Crt3 c_mul_d = pbit_w3_crt3_eval_z8(pbit_w3_z8_mul(zx, zy));
    PbitW3Crt3 c_mul_r = pbit_w3_crt3_mul(cx, cy);

    uint64_t raw_v = splitmix64_next(rng) & UINT64_C(0x00000FFFFFFFFFFF);
    PbitW3Crt3 cv = pbit_w3_crt3_eval_z8(pbit_w3_z8_from_i64((int64_t)raw_v));
    uint64_t rec_v = pbit_w3_crt3_reconstruct_u64(cv);

    bool crt_ok = (c_add_d.r0 == c_add_r.r0) && (c_add_d.r1 == c_add_r.r1) &&
                  (c_add_d.r2 == c_add_r.r2) && (c_mul_d.r0 == c_mul_r.r0) &&
                  (c_mul_d.r1 == c_mul_r.r1) && (c_mul_d.r2 == c_mul_r.r2) &&
                  (rec_v == raw_v);

    if (delta_ok && inv_ok && budget_ok && crt_ok) {
        res->w304_ok += 1u;
    }
    res->digest64 ^= pbit_w3_rotl64(rec_v ^ c_mul_r.r0 ^ (c_mul_r.r1 << 16u) ^ (c_mul_r.r2 << 32u),
                                    (tid + 11u) & 63u);
}

static __attribute__((noinline)) void run_pbit_w310_task(uint32_t tid,
                                                         uint64_t *rng,
                                                         PbitW3TestResult *res) {
    /* 1. 1D Haar-Kadanoff RG Pyramid (L in {2, 3, 4, 5}, N <= 32) + Parseval + Semigroup */
    uint32_t L = (tid & 3u) + 2u; /* 2..5 => N in {4, 8, 16, 32} */
    uint32_t n = 1u << L;
    int64_t sig[32], pyr[32], rec[32], scr[32];
    for (uint32_t i = 0u; i < n; ++i) {
        sig[i] = (int64_t)((int64_t)(splitmix64_next(rng) & 2047ULL) - 1024);
    }
    bool fwd_ok = pbit_w3_rg_pyramid_forward(sig, pyr, scr, L);
    bool inv_ok = pbit_w3_rg_pyramid_inverse(pyr, rec, scr, L);
    bool rt_eq  = (memcmp(sig, rec, (size_t)n * sizeof(int64_t)) == 0);

    PbitW3ParsevalReport prep;
    memset(&prep, 0, sizeof(prep));
    bool pv_ok = pbit_w3_rg_parseval_verify(sig, pyr, L, &prep) && (prep.parseval_ok == 1u);

    /* Semigroup composition: RG^(k1+k2) == RG^k2 o RG^k1 */
    uint32_t k1 = 1u;
    uint32_t k2 = L - 1u;
    int64_t c_step1[32], c_comp[32], c_direct[32];
    bool sg_ok = pbit_w3_rg_iter_coarse(sig, c_step1, scr, L, k1) &&
                 pbit_w3_rg_iter_coarse(c_step1, c_comp, scr, L - k1, k2) &&
                 pbit_w3_rg_iter_coarse(sig, c_direct, scr, L, k1 + k2) &&
                 (c_comp[0] == c_direct[0]) && (c_direct[0] == pyr[0]);

    /* 2. RG Fixed-Point Silence Biconditional on Constant Signal */
    int64_t cval = (int64_t)((int64_t)(splitmix64_next(rng) & 255ULL) - 128);
    int64_t csig[16], cpyr[16], cscr[16];
    for (uint32_t i = 0u; i < 16u; ++i) { csig[i] = cval; }
    PbitW3SilenceReport srep;
    memset(&srep, 0, sizeof(srep));
    bool sil_ok = pbit_w3_rg_pyramid_forward(csig, cpyr, cscr, 4u) &&
                  pbit_w3_rg_silence_detect(csig, cpyr, 4u, &srep) &&
                  (srep.is_const_signal == 1u) && (srep.fixed_point_silent == 1u) &&
                  pbit_w3_u128_is_zero(srep.weighted_detail_sq);

    /* 3. 2D Separable 4x4 RG Tile Forward/Inverse + 2D Parseval Conservation */
    int64_t t2d[16], p2d[16], r2d[16], rscr[4], cbuf[4], cscr2[4];
    for (uint32_t i = 0u; i < 16u; ++i) {
        t2d[i] = (int64_t)((int64_t)(splitmix64_next(rng) & 1023ULL) - 512);
    }
    PbitW3Parseval2DReport p2rep;
    memset(&p2rep, 0, sizeof(p2rep));
    bool d2_ok = pbit_w3_rg_2d_fwd(t2d, p2d, rscr, cbuf, cscr2, 2u, 2u) &&
                 pbit_w3_rg_2d_inv(p2d, r2d, rscr, cbuf, cscr2, 2u, 2u) &&
                 (memcmp(t2d, r2d, sizeof(t2d)) == 0) &&
                 pbit_w3_rg_2d_parseval_verify(t2d, p2d, 2u, 2u, &p2rep) &&
                 (p2rep.parseval_ok == 1u);

    /* 4. 2x2 Micro-tile + BoN <-> NoB + Sparse N5 XOR WAL */
    PbitW3Tile2x2 mt, mw, mrec;
    memset(&mrec, 0, sizeof(mrec));
    mt.a = sig[0]; mt.b = sig[1]; mt.c = sig[2]; mt.d = sig[3];
    mw = pbit_w3_rg_tile2x2_fwd(mt);
    bool mt_ok = pbit_w3_rg_tile2x2_inv(mw, &mrec) &&
                 (mrec.a == mt.a && mrec.b == mt.b && mrec.c == mt.c && mrec.d == mt.d) &&
                 pbit_w3_rg_tile2x2_parseval(mt, mw);

    PbitW3CoordPair cp;
    cp.bon = splitmix64_next(rng);
    cp.nob = splitmix64_next(rng);
    PbitW3CoordPair cp2 = pbit_w3_bon_nob_swap(pbit_w3_bon_nob_swap(cp));

    uint64_t slab[4], snap[4];
    for (uint32_t i = 0u; i < 4u; ++i) {
        slab[i] = splitmix64_next(rng);
        snap[i] = slab[i];
    }
    PbitW3N5Wal wal;
    wal.len = 0u; wal.pad = 0u;
    pbit_w3_n5_apply(slab, 4u, tid & 3u, splitmix64_next(rng) | 1ULL, &wal);
    pbit_w3_n5_rollback(slab, 4u, &wal);

    bool ok = fwd_ok && inv_ok && rt_eq && pv_ok && sg_ok && sil_ok && d2_ok && mt_ok &&
              (cp2.bon == cp.bon) && (cp2.nob == cp.nob) &&
              (memcmp(slab, snap, sizeof(slab)) == 0);

    if (ok) { res->w310_ok += 1u; }
    pbit_w3_hwm1_table_touch(&g_pbit_w3_hwm1_tbl, tid, ok ? 2u : 3u, (uint8_t)(L & 7u), 1u);
    if ((pbit_w3_hwm1_table_read(&g_pbit_w3_hwm1_tbl, tid) >> 6u) == 2u) {
        res->hwm1_tbl_ok += 1u;
    }
    res->digest64 ^= pbit_w3_rotl64(prep.rhs_total_energy.lo ^ p2rep.rhs_total_energy.lo ^
                                    (uint64_t)pyr[0] ^ slab[tid & 3u],
                                    (tid + 23u) & 63u);
}

static __attribute__((noinline)) uint32_t run_negative_controls(void) {
    uint32_t nc = 0u;

    /* NC1: Legacy pbit v1 & v2 live selfchecks MUST remain 0 (0 regressions!) */
    if (pbit_alpha_omega_waves_selfcheck() == 0 && pbit_ao_rwxs_v2_live_selfcheck() == 0) {
        nc |= (1u << 0u);
    }

    /* NC2: W3-03 non-Hermitian rejected, classical state not entangled, pinched Bell loses entanglement */
    PbitW3Mat4 bad_h, cls, bell, pin;
    pbit_w3_qce_mat4_zero(&bad_h);
    bad_h.e[0][2] = pbit_w3_z8_zeta8();
    bad_h.e[2][0] = pbit_w3_z8_zeta8();
    pbit_w3_qce_make_classical(2, 4, 6, 8, &cls);
    pbit_w3_qce_make_bell_phase(5u, true, &bell);
    pbit_w3_qce_mat4_pinch(&bell, &pin);
    if (!pbit_w3_qce_mat4_is_hermitian(&bad_h) &&
        !pbit_w3_qce_entanglement_witness(&cls, NULL, NULL) &&
        pbit_w3_qce_entanglement_witness(&bell, NULL, NULL) &&
        !pbit_w3_qce_entanglement_witness(&pin, NULL, NULL)) {
        nc |= (1u << 1u);
    }

    /* NC3: W3-04 2^r + 1 fails pigeonhole & insufficient magic-surprise budget rejected */
    if (!pbit_w3_sde_cut_rank_pigeonhole_ok(4u, 17ULL) &&
        pbit_w3_sde_cut_rank_pigeonhole_ok(4u, 16ULL) &&
        !pbit_w3_sde_magic_budget_feasible(2u, 3u, 0u, 1u, 0u) &&
        pbit_w3_sde_magic_budget_feasible(3u, 3u, 0u, 1u, 0u)) {
        nc |= (1u << 2u);
    }

    /* NC4: W3-10 odd-parity (s, d) fails closed in inverse & tampered pyramid fails Parseval */
    int64_t a_out = 0, b_out = 0;
    bool odd_rej = !pbit_w3_rg_haar_inv1_exact(10, 3, &a_out, &b_out);
    int64_t s4[4] = { 10, 20, -5, 15 }, p4[4], o4[4], scr4[4];
    pbit_w3_rg_pyramid_forward(s4, p4, scr4, 2u);
    p4[1] = pbit_w3_i64_add(p4[1], 1); /* break parity + Parseval energy */
    bool inv_rej = !pbit_w3_rg_pyramid_inverse(p4, o4, scr4, 2u);
    PbitW3ParsevalReport bad_pv;
    pbit_w3_rg_parseval_verify(s4, p4, 2u, &bad_pv);
    PbitW3Tile2x2 bad_t = { 2, 1, 1, 0 }, out_t;
    bool t2_rej = !pbit_w3_rg_tile2x2_inv(bad_t, &out_t);
    if (odd_rej && inv_rej && (bad_pv.parseval_ok == 0u) && t2_rej) {
        nc |= (1u << 3u);
    }

    /* NC5: W3-10 single-sample perturbation breaks silence biconditional (1D & 2D) */
    int64_t ns[8] = { 7, 7, 7, 7, 7, 7, 7, 8 }, np[8], nscr[8];
    pbit_w3_rg_pyramid_forward(ns, np, nscr, 3u);
    PbitW3SilenceReport nsrep;
    pbit_w3_rg_silence_detect(ns, np, 3u, &nsrep);
    int64_t nt2[4] = { 5, 5, 5, 6 }, np2[4], rs2[2], cb2[2], cs2[2];
    pbit_w3_rg_2d_fwd(nt2, np2, rs2, cb2, cs2, 1u, 1u);
    PbitW3Parseval2DReport np2rep;
    pbit_w3_rg_2d_parseval_verify(nt2, np2, 1u, 1u, &np2rep);
    if (nsrep.is_const_signal == 0u && nsrep.fixed_point_silent == 0u &&
        !pbit_w3_u128_is_zero(nsrep.weighted_detail_sq) &&
        np2rep.parseval_ok == 1u && np2rep.tile_silent == 0u) {
        nc |= (1u << 4u);
    }

    /* NC6: W3-10 out-of-range L / k > L / NULL pointers fail closed & N5 WAL OOB ignored */
    bool bad_bounds = !pbit_w3_rg_pyramid_forward(ns, np, nscr, PBIT_W3_RG_MAX_L + 1u) &&
                      !pbit_w3_rg_iter_coarse(ns, np, nscr, 3u, 4u) &&
                      !pbit_w3_rg_step_1d(NULL, np, nscr, 2u);
    uint64_t slab[2] = { UINT64_C(0x1111), UINT64_C(0x2222) };
    PbitW3N5Wal wal;
    wal.len = 0u; wal.pad = 0u;
    pbit_w3_n5_apply(slab, 2u, 5u, UINT64_C(0x9999), &wal);
    if (bad_bounds && wal.len == 0u && slab[0] == UINT64_C(0x1111) && slab[1] == UINT64_C(0x2222)) {
        nc |= (1u << 5u);
    }

    /* NC7: HWM1-64 1-bit tamper + wrong dir + wrong kind + replay MUST fail closed */
    PbitW3Hwm1State fst;
    pbit_w3_hwm1_state_init(&fst);
    PbitW3Hwm1Frame64 f, bf;
    pbit_w3_hwm1_seal(&f, PBIT_W3_KIND_CMD, PBIT_W3_DIR_INBOUND, 0u,
                      1ULL, 1ULL, 300ULL, 400ULL, PBIT_W3_KEY0, PBIT_W3_KEY1);
    bf = f;
    bf.payload1 ^= 1ULL;
    uint32_t v_tamper = pbit_w3_hwm1_verify(&fst, &bf, PBIT_W3_KIND_CMD, PBIT_W3_DIR_INBOUND,
                                            PBIT_W3_KEY0, PBIT_W3_KEY1);
    uint32_t v_dir    = pbit_w3_hwm1_verify(&fst, &f,  PBIT_W3_KIND_CMD, PBIT_W3_DIR_OUTBOUND,
                                            PBIT_W3_KEY0, PBIT_W3_KEY1);
    uint32_t v_kind   = pbit_w3_hwm1_verify(&fst, &f,  PBIT_W3_KIND_RESP, PBIT_W3_DIR_INBOUND,
                                            PBIT_W3_KEY0, PBIT_W3_KEY1);
    uint32_t v_ok     = pbit_w3_hwm1_verify(&fst, &f,  PBIT_W3_KIND_CMD, PBIT_W3_DIR_INBOUND,
                                            PBIT_W3_KEY0, PBIT_W3_KEY1);
    uint32_t v_replay = pbit_w3_hwm1_verify(&fst, &f,  PBIT_W3_KIND_CMD, PBIT_W3_DIR_INBOUND,
                                            PBIT_W3_KEY0, PBIT_W3_KEY1);
    if (v_tamper == 0u && v_dir == 0u && v_kind == 0u && v_ok == 1u && v_replay == 0u &&
        fst.accepted == 1ULL && fst.rejected == 4ULL) {
        nc |= (1u << 6u);
    }

    return nc;
}

int main(void) {
    PbitW3Hwm1State rx, tx;
    pbit_w3_hwm1_state_init(&rx);
    pbit_w3_hwm1_state_init(&tx);

    PbitW3Hwm1Frame64 cmd;
    pbit_w3_hwm1_seal(&cmd, PBIT_W3_KIND_CMD, PBIT_W3_DIR_INBOUND, 0x0Cu, 1ULL, 1ULL,
                      (uint64_t)PBIT_W3_TEST_TASKS, 0x303304310ULL, PBIT_W3_KEY0, PBIT_W3_KEY1);
    if (pbit_w3_hwm1_verify(&rx, &cmd, PBIT_W3_KIND_CMD, PBIT_W3_DIR_INBOUND,
                            PBIT_W3_KEY0, PBIT_W3_KEY1) == 0u) {
        fprintf(stderr, "FATAL: inbound HWM1-64 failed\n");
        return 1;
    }

    memset(&g_pbit_w3_hwm1_tbl, 0, sizeof(g_pbit_w3_hwm1_tbl));
    PbitW3TestResult res;
    memset(&res, 0, sizeof(res));

    uint64_t wb0 = read_proc_write_bytes();
    uint64_t t0  = now_mono_ns();
    for (uint32_t tid = 0u; tid < PBIT_W3_TEST_TASKS; ++tid) {
        uint64_t rng = UINT64_C(0x5042335720270002) ^ ((uint64_t)tid * UINT64_C(0x9E3779B97F4A7C15));
        run_pbit_w303_task(tid, &rng, &res);
        run_pbit_w304_task(tid, &rng, &res);
        run_pbit_w310_task(tid, &rng, &res);
    }
    uint32_t nc_mask = run_negative_controls();
    bool rt_ok = pbit_w3_hwm1_roundtrip(&rx, &tx, 2ULL, 1ULL, 1ULL,
                                        res.digest64, (uint64_t)nc_mask,
                                        PBIT_W3_KEY0, PBIT_W3_KEY1);
    uint64_t t1  = now_mono_ns();
    uint64_t wb1 = read_proc_write_bytes();
    uint64_t hot_disk = (wb1 >= wb0) ? (wb1 - wb0) : 0ULL;

    PbitW3Hwm1Frame64 resp;
    pbit_w3_hwm1_seal(&resp, PBIT_W3_KIND_RESP, PBIT_W3_DIR_OUTBOUND, (nc_mask << 1u),
                      3ULL, 1ULL, res.digest64, hot_disk, PBIT_W3_KEY0, PBIT_W3_KEY1);
    uint32_t resp_ok = pbit_w3_hwm1_verify(&tx, &resp, PBIT_W3_KIND_RESP, PBIT_W3_DIR_OUTBOUND,
                                           PBIT_W3_KEY0, PBIT_W3_KEY1);

    uint32_t passed = (res.w303_ok     == PBIT_W3_TEST_TASKS &&
                       res.w304_ok     == PBIT_W3_TEST_TASKS &&
                       res.w310_ok     == PBIT_W3_TEST_TASKS &&
                       res.hwm1_tbl_ok == PBIT_W3_TEST_TASKS &&
                       nc_mask == 0x7Fu &&
                       rt_ok &&
                       resp_ok == 1u &&
                       hot_disk == 0ULL) ? 1u : 0u;

    printf("PBIT_AO_RWXS_W3_PASSED=%u TASKS=%u\n", passed, PBIT_W3_TEST_TASKS);
    printf("GATES w3_03=%u w3_04=%u w3_10=%u hwm1_tbl=%u hwm1_rt=%u hwm1_resp=%u nc_mask=0x%x\n",
           res.w303_ok, res.w304_ok, res.w310_ok, res.hwm1_tbl_ok,
           rt_ok ? 1u : 0u, resp_ok, nc_mask);
    printf("HOT_DISK_BYTES=%" PRIu64 " DIGEST64=0x%016" PRIx64 " HWM1_RESP_MAC=%08x:%016" PRIx64 "\n",
           hot_disk, res.digest64, resp.mac32, resp.mac64);
    printf("TIMING_HOT_NS=%" PRIu64 "\n", (t1 - t0));

    return passed ? 0 : 2;
}
