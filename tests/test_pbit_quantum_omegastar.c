#define _POSIX_C_SOURCE 200809L
/*
 * test_pbit_quantum_omegastar.c
 * Quantum OmegaStar Colony Wiring Group A Harness for pbit
 *
 * Single-TU coexistence: includes `pbit_ao_rwxs_w3.h`, `pbit_ao_rwxs_w4.h`,
 * `pbit_ao_rwxs_w5.h`, and `pbit_quantum_omegastar.h` (QM-05, QM-06, QM-08).
 *
 * Pure-Softspace: 4,096 deterministic tasks, 8/8 destructive NCs, HOT_DISK_BYTES=0,
 * bidirectional fail-closed HWM1-64 + 32 B anti-replay + 128 B N5 WAL + 16,384 B L1d basin,
 * single canonical stdout line with DIGEST64=0x...
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "pbit_ao_rwxs_w3.h"
#include "pbit_ao_rwxs_w4.h"
#include "pbit_ao_rwxs_w5.h"
#include "pbit_quantum_omegastar.h"

#define PBIT_QM_TASKS 4096U

#if defined(__GNUC__) || defined(__clang__)
#define PBIT_QM_NOINLINE __attribute__((noinline))
#else
#define PBIT_QM_NOINLINE
#endif

static PbitQmHwm1BasinTable16K g_pb_qm_basin;

static uint64_t read_proc_write_bytes(void) {
    FILE *fp = fopen("/proc/self/io", "r");
    if (fp == NULL) {
        return 0ULL;
    }
    char line[128];
    uint64_t wb = 0ULL;
    while (fgets(line, (int)sizeof(line), fp) != NULL) {
        if (strncmp(line, "write_bytes:", 12U) == 0) {
            wb = (uint64_t)strtoull(line + 12U, NULL, 10);
            break;
        }
    }
    fclose(fp);
    return wb;
}

typedef struct {
    uint32_t qm05_ok;
    uint32_t qm06_ok;
    uint32_t qm08_ok;
    uint32_t wal_ok;
    uint32_t coexist_ok;
    uint64_t digest64;
} PbitQmTotals;

static PBIT_QM_NOINLINE void run_qm_task(uint32_t tid, uint64_t h0, uint64_t h1,
                                         PbitQmTotals *tot) {
    /* QM-05: d=3 Hesse SIC QBism Urgleichung + d=2 Tetrahedron SIC QBism Urgleichung */
    PbitQmMat3 rho, F;
    uint64_t r = h0;
    for (uint32_t i = 0U; i < 3U; ++i) {
        for (uint32_t j = 0U; j < 3U; ++j) {
            r = pbit_qm_splitmix64(r ^ (uint64_t)(i * 3U + j));
            rho.m[i][j] = pbit_qm_eis_make((int64_t)(int32_t)((r & 7U) - 3U),
                                           (int64_t)(int32_t)(((r >> 4U) & 7U) - 3U));
            F.m[i][j] = pbit_qm_eis_make((int64_t)(int32_t)(((r >> 8U) & 7U) - 3U),
                                         (int64_t)(int32_t)(((r >> 12U) & 7U) - 3U));
        }
    }
    PbitQmBlochOp br = {
        (int64_t)(int32_t)((h0 & 7U) - 3U),
        (int64_t)(int32_t)(((h0 >> 4U) & 7U) - 3U),
        (int64_t)(int32_t)(((h0 >> 8U) & 7U) - 3U),
        (int64_t)(int32_t)(((h0 >> 12U) & 3U) + 1U)
    };
    PbitQmBlochOp bf = {
        (int64_t)(int32_t)((h1 & 7U) - 3U),
        (int64_t)(int32_t)(((h1 >> 4U) & 7U) - 3U),
        (int64_t)(int32_t)(((h1 >> 8U) & 7U) - 3U),
        (int64_t)(int32_t)(((h1 >> 12U) & 3U) + 1U)
    };
    if (pbit_qm_verify_qbism_d3(&rho, &F) && pbit_qm_verify_qbism_d2(&br, &bf)) {
        tot->qm05_ok += 1U;
    }

    /* QM-06: Gross d=3 Wigner, Clifford S3 covariance, Hudson & Strange/Norrell mana mult */
    uint32_t q = pbit_qm_mod3_small((uint32_t)(h1 & 7U));
    uint32_t p = pbit_qm_mod3_small((uint32_t)((h1 >> 3U) & 7U));
    PbitQmMat3 Aqp = pbit_qm_wigner_point_op_A3(q, p);
    PbitQmMat3 S3 = pbit_qm_wigner_clifford_S3();
    PbitQmMat3 S3dag = pbit_qm_mat3_dag(&S3);
    PbitQmMat3 tmp = pbit_qm_mat3_mul(&S3, &Aqp);
    PbitQmMat3 conj_A = pbit_qm_mat3_mul(&tmp, &S3dag);
    PbitQmMat3 target_A = pbit_qm_wigner_point_op_A3(q, pbit_qm_mod3_small(p + 2U * q));
    bool cov_ok = pbit_qm_mat3_eq(&conj_A, &target_A);

    uint32_t sidx = tid & 15U;
    if (sidx >= 12U) { sidx -= 12U; }
    PbitQmVec3 st_vec = pbit_qm_wigner_stab_state(sidx);
    PbitQmEis w_st = pbit_qm_wigner_state_expect(&st_vec, q, p);
    bool hud_ok = (w_st.b == 0 && w_st.a >= 0);

    int64_t ws[9] = { -2LL, 1LL, 1LL, 1LL, 1LL, 1LL, 1LL, 1LL, 1LL };
    int64_t wn[9] = { -3LL, 2LL, 2LL, 2LL, 2LL, 2LL, 2LL, 2LL, 2LL };
    int64_t sc = (int64_t)((tid & 3U) + 1U);
    for (uint32_t i = 0U; i < 9U; ++i) {
        ws[i] = pbit_qm_i64_mul(ws[i], sc);
    }
    if (cov_ok && hud_ok && pbit_qm_wigner_verify_mana_mult(ws, wn, 9U)) {
        tot->qm06_ok += 1U;
    }

    /* QM-08: Cayley Hyperdeterminant, SL(2)^3/GL(2)^3 invariance, CKW 3-tangle & GHZ/W */
    PbitQmState3Q st3;
    uint64_t rs = h1;
    for (uint32_t i = 0U; i < 8U; ++i) {
        rs = pbit_qm_splitmix64(rs ^ (uint64_t)i);
        st3.a[i] = (int64_t)((int32_t)((rs & 7U) - 3U));
    }
    PbitQmMat2 ma = { 1LL, (int64_t)((int32_t)((tid & 3U) - 1U)), 0LL, 1LL };
    PbitQmMat2 mb = { 1LL, 0LL, (int64_t)((int32_t)(((tid + 1U) & 3U) - 1U)), 1LL };
    PbitQmMat2 mc = { 2LL, 1LL, 1LL, 2LL };
    PbitQmCkwCert ckw = pbit_qm_ckw_certify_state(&st3, ma, mb, mc);
    if (ckw.cert_mask == 0x1FU) { tot->qm08_ok += 1U; }

    /* N5 128 B involutory XOR WAL rollback */
    PbitQmWal128 w0, wcur, wdelta;
    for (uint32_t i = 0U; i < 16U; ++i) {
        w0.words[i] = pbit_qm_splitmix64(h0 ^ (uint64_t)i);
        wcur.words[i] = w0.words[i];
        wdelta.words[i] = pbit_qm_splitmix64(h1 ^ ((uint64_t)i << 8U));
    }
    pbit_qm_n5_wal_apply(&wcur, &wdelta);
    pbit_qm_n5_wal_rollback(&wcur, &wdelta);
    if (pbit_qm_n5_wal_equal(&w0, &wcur)) { tot->wal_ok += 1U; }

    /* Live W3 + W4 + W5 + QM single-TU coexistence */
    PbitW3Z8 w3_z = pbit_w3_z8_make(ckw.cayley_det, 0LL, 0LL, 0LL);
    uint32_t odd_a = (tid << 1U) | 1U;
    uint32_t w4_inv = pbit_w4_u32_odd_inv(odd_a);
    PbitW5PauliFrame64 w5_a = pbit_w5_pauli_make(1ULL, 0ULL, 0U, 4U);
    PbitW5PauliFrame64 w5_b = pbit_w5_pauli_make(0ULL, 1ULL, 0U, 4U);
    bool co_ok = (w3_z.a == ckw.cayley_det) && ((odd_a * w4_inv) == 1U) &&
                 (pbit_w5_omega(w5_a, w5_b) == 1U) && pbit_w5_bon_nob_involution_ok(tid);
    if (co_ok) { tot->coexist_ok += 1U; }

    uint8_t tag = (uint8_t)((ckw.cert_mask & 0x1FU) ^ (((uint32_t)w_st.a & 7U) << 5U));
    pbit_qm_hwm1_basin_record(&g_pb_qm_basin, tid, tag);

    tot->digest64 ^= pbit_qm_rotl64((uint64_t)ckw.cayley_det ^ (uint64_t)ckw.tau3_val ^
                                    (uint64_t)pbit_qm_mat3_trace_mul(&rho, &F).a ^
                                    (uint64_t)w4_inv, tid & 63U);
}

static PBIT_QM_NOINLINE uint32_t run_negative_controls(void) {
    uint32_t nc = 0U;

    /* NC1 (QM-05): Tampered d=2 Bloch vector breaks dot = -1 equiangularity */
    {
        PbitQmBlochOp r0 = pbit_qm_tet_bloch(0U);
        PbitQmBlochOp r1 = pbit_qm_tet_bloch(1U);
        r1.z += 1LL;
        if (pbit_qm_dot3(&r0, &r1) != -1LL) { nc |= (1U << 0U); }
    }

    /* NC2 (QM-05): Non-equiangular tampered d=3 Hesse ray breaks |<phi_0|phi_1>|^2 == 1 */
    {
        PbitQmVec3 v0 = pbit_qm_hesse_ray(0U, 0U);
        PbitQmVec3 v1 = pbit_qm_hesse_ray(0U, 1U);
        v1.v[0] = pbit_qm_eis_make(3LL, 0LL);
        v0.v[0] = pbit_qm_eis_make(1LL, 0LL);
        if (pbit_qm_eis_norm_sq(pbit_qm_vec3_inner(&v0, &v1)) != 1LL) { nc |= (1U << 1U); }
    }

    /* NC3 (QM-06): Strange magic state violates Hudson positivity (Wigner(0,0) == -2) */
    {
        PbitQmVec3 strange = { { pbit_qm_eis_make(0LL, 0LL), pbit_qm_eis_make(1LL, 0LL), pbit_qm_eis_make(-1LL, 0LL) } };
        PbitQmEis w0 = pbit_qm_wigner_state_expect(&strange, 0U, 0U);
        if (w0.b == 0 && w0.a == -2) { nc |= (1U << 2U); }
    }

    /* NC4 (QM-06): Norrell magic state violates Hudson positivity (Wigner(0,0) == -3) */
    {
        PbitQmVec3 norrell = { { pbit_qm_eis_make(-1LL, 0LL), pbit_qm_eis_make(2LL, 0LL), pbit_qm_eis_make(-1LL, 0LL) } };
        PbitQmEis w0 = pbit_qm_wigner_state_expect(&norrell, 0U, 0U);
        if (w0.b == 0 && w0.a == -3) { nc |= (1U << 3U); }
    }

    /* NC5 (QM-08): |W> has Det == 0 while |GHZ> has Det == 1 (disjoint SLOCC orbits) */
    {
        PbitQmState3Q ghz = { { 1LL, 0LL, 0LL, 0LL, 0LL, 0LL, 0LL, 1LL } };
        PbitQmState3Q w = { { 0LL, 1LL, 1LL, 0LL, 1LL, 0LL, 0LL, 0LL } };
        if (pbit_qm_ckw_cayley_det(&ghz) == 1LL && pbit_qm_ckw_cayley_det(&w) == 0LL) {
            nc |= (1U << 4U);
        }
    }

    /* NC6 (QM-08): Singular matrix det=0 collapses Cayley hyperdeterminant to 0 */
    {
        PbitQmState3Q ghz = { { 1LL, 0LL, 0LL, 0LL, 0LL, 0LL, 0LL, 1LL } };
        PbitQmMat2 sing = { 1LL, 1LL, 1LL, 1LL };
        PbitQmState3Q collapsed = pbit_qm_ckw_act_a(sing, &ghz);
        if (pbit_qm_det2(sing) == 0LL && pbit_qm_ckw_cayley_det(&collapsed) == 0LL) {
            nc |= (1U << 5U);
        }
    }

    /* NC7: Wrong N5 WAL delta fails rollback equality */
    {
        PbitQmWal128 w0, w1, d0, d1;
        memset(&w0, 0, sizeof(w0));
        memset(&w1, 0, sizeof(w1));
        memset(&d0, 0, sizeof(d0));
        memset(&d1, 0, sizeof(d1));
        d0.words[5] = UINT64_C(0xDEADBEEF12345678);
        d1.words[5] = UINT64_C(0xDEADBEEF12345679);
        pbit_qm_n5_wal_apply(&w1, &d0);
        pbit_qm_n5_wal_rollback(&w1, &d1);
        if (!pbit_qm_n5_wal_equal(&w0, &w1)) { nc |= (1U << 6U); }
    }

    /* NC8: Bidirectional HWM1-64 tamper + wrong dir + wrong opcode + wrong key + replay */
    {
        PbitQmHwmState tx, rx, bad_key;
        PbitQmHwm1Frame64 f, bf;
        pbit_qm_hwm_state_init(&tx, UINT64_C(0x50424954514D4B45), PBIT_QM_HWM1_DOMAIN_TAG);
        pbit_qm_hwm_state_init(&rx, UINT64_C(0x50424954514D4B45), PBIT_QM_HWM1_DOMAIN_TAG);
        pbit_qm_hwm_state_init(&bad_key, UINT64_C(0x50424954514D4B44), PBIT_QM_HWM1_DOMAIN_TAG);
        bool s_ok = pbit_qm_hwm1_seal(&tx, &f, PBIT_QM_HWM1_DIR_INBOUND, 0xC301U, 1ULL, 55ULL, 66ULL);
        bf = f;
        bf.payload_lo ^= 1ULL;
        bool v_tamp = pbit_qm_hwm1_verify(&rx, &bf, PBIT_QM_HWM1_DIR_INBOUND, 0xC301U);
        bool v_dir  = pbit_qm_hwm1_verify(&rx, &f, PBIT_QM_HWM1_DIR_OUTBOUND, 0xC301U);
        bool v_op   = pbit_qm_hwm1_verify(&rx, &f, PBIT_QM_HWM1_DIR_INBOUND, 0xC302U);
        bool v_key  = pbit_qm_hwm1_verify(&bad_key, &f, PBIT_QM_HWM1_DIR_INBOUND, 0xC301U);
        bool v_ok   = pbit_qm_hwm1_verify(&rx, &f, PBIT_QM_HWM1_DIR_INBOUND, 0xC301U);
        bool v_rep  = pbit_qm_hwm1_verify(&rx, &f, PBIT_QM_HWM1_DIR_INBOUND, 0xC301U);
        PbitQmHwmState wrap_st;
        pbit_qm_hwm_state_init(&wrap_st, UINT64_C(0x50424954514D4B45), PBIT_QM_HWM1_DOMAIN_TAG);
        wrap_st.last_seq_out = UINT64_MAX;
        bool v_wrap = pbit_qm_hwm1_seal(&wrap_st, &bf, PBIT_QM_HWM1_DIR_INBOUND, 0xC301U, 1ULL, 0ULL, 0ULL);
        PbitQmVec3 st_big = pbit_qm_wigner_stab_state(1200000007U);
        PbitQmEis w_big = pbit_qm_wigner_state_expect(&st_big, UINT32_MAX, UINT32_MAX - 1U);
        bool edge_ok = (pbit_qm_mod3_small(UINT32_MAX) == 0U) &&
                       (pbit_qm_mod3_small(UINT32_MAX - 1U) == 2U) &&
                       (w_big.b == 0 && w_big.a >= 0) &&
                       (pbit_qm_hwm1_mac64(NULL, 1ULL) == 0ULL) &&
                       (pbit_qm_ckw_cayley_det(NULL) == 0LL) &&
                       !pbit_qm_mat3_eq(NULL, NULL);
        if (s_ok && !v_tamp && !v_dir && !v_op && !v_key && v_ok && !v_rep && !v_wrap && edge_ok) {
            nc |= (1U << 7U);
        }
    }

    return nc;
}

int main(void) {
    PbitQmHwmState tx, rx;
    pbit_qm_hwm_state_init(&tx, UINT64_C(0x50424954514D4857), PBIT_QM_HWM1_DOMAIN_TAG);
    pbit_qm_hwm_state_init(&rx, UINT64_C(0x50424954514D4857), PBIT_QM_HWM1_DOMAIN_TAG);

    PbitQmHwm1Frame64 cmd;
    bool in_seal = pbit_qm_hwm1_seal(&tx, &cmd, PBIT_QM_HWM1_DIR_INBOUND, 0xC301U,
                                     1ULL, (uint64_t)PBIT_QM_TASKS, UINT64_C(0x050608));
    bool in_ok = in_seal && pbit_qm_hwm1_verify(&rx, &cmd, PBIT_QM_HWM1_DIR_INBOUND, 0xC301U);
    if (!in_ok) {
        return 1;
    }

    pbit_qm_hwm1_basin_init(&g_pb_qm_basin);
    PbitQmTotals tot;
    memset(&tot, 0, sizeof(tot));

    uint64_t wb0 = read_proc_write_bytes();

    uint64_t self_h = pbit_qm_selfcheck(UINT64_C(0x50424954514D0001));
    int64_t welch_pot = 0LL;
    bool sic_ok = pbit_qm_verify_hesse_sic_and_zauner(&welch_pot) && pbit_qm_verify_tet_sic();
    bool hud_ok = pbit_qm_wigner_verify_point_ops_and_hudson();

    for (uint32_t tid = 0U; tid < PBIT_QM_TASKS; ++tid) {
        uint64_t h0 = pbit_qm_splitmix64(UINT64_C(0x50424954514D0011) ^ ((uint64_t)tid * UINT64_C(0x9E3779B97F4A7C15)));
        uint64_t h1 = pbit_qm_splitmix64(h0 ^ UINT64_C(0xBF58476D1CE4E5B9));
        run_qm_task(tid, h0, h1, &tot);
    }

    tot.digest64 ^= pbit_qm_hwm1_basin_digest(&g_pb_qm_basin) ^ self_h ^ (uint64_t)welch_pot;
    uint32_t nc_mask = run_negative_controls();

    uint64_t wb1 = read_proc_write_bytes();
    uint64_t hot_disk = (wb1 >= wb0) ? (wb1 - wb0) : 0ULL;

    PbitQmHwm1Frame64 resp;
    bool out_seal = pbit_qm_hwm1_seal(&rx, &resp, PBIT_QM_HWM1_DIR_OUTBOUND, 0xC3F0U,
                                      (uint64_t)nc_mask, tot.digest64, hot_disk);
    bool out_ok = out_seal && pbit_qm_hwm1_verify(&tx, &resp, PBIT_QM_HWM1_DIR_OUTBOUND, 0xC3F0U);
    uint32_t hwm1_ok = (in_ok && out_ok && ((nc_mask & (1U << 7U)) != 0U)) ? 1U : 0U;
    uint32_t nc_pass = pbit_w5_popcount64((uint64_t)nc_mask);

    uint32_t passed = (self_h != 0ULL && sic_ok && welch_pot == 216LL && hud_ok &&
                       tot.qm05_ok == PBIT_QM_TASKS &&
                       tot.qm06_ok == PBIT_QM_TASKS &&
                       tot.qm08_ok == PBIT_QM_TASKS &&
                       tot.wal_ok == PBIT_QM_TASKS &&
                       tot.coexist_ok == PBIT_QM_TASKS &&
                       nc_mask == 0xFFU &&
                       hwm1_ok == 1U &&
                       hot_disk == 0ULL) ? 1U : 0U;

    printf("PBIT_QM_PASSED=%u TASKS=%u QM05=%u QM06=%u QM08=%u WAL=%u COEXIST=%u NC=%u/8 HWM1_BIDIR=%u HOT_DISK_BYTES=%llu DIGEST64=0x%016llx\n",
           passed, PBIT_QM_TASKS, tot.qm05_ok, tot.qm06_ok, tot.qm08_ok,
           tot.wal_ok, tot.coexist_ok, nc_pass, hwm1_ok,
           (unsigned long long)hot_disk, (unsigned long long)tot.digest64);

    return passed ? 0 : 2;
}
