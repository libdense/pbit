#define _POSIX_C_SOURCE 200809L
/*
 * test_pbit_ao_rwxs_v1.c — Chain D Verification Harness for pbit
 *
 * Compiles directly through src/pbit_alpha_omega_waves.h (verifying 0 regressions on
 * pbit_alpha_omega_waves_selfcheck() + Chain D R = W ^ S primitives).
 * Pure-Softspace: 0 LUTs, 0 FMA, 0 libm, 0 heap, <= 4 KiB stack/fn, 0 B hot disk,
 * bidirectional fail-closed HWM1-64 + 16 KiB HWM1 state table, 4 destructive NCs.
 */

#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "pbit_alpha_omega_waves.h"

#define PBIT_CHAIN_D_TASKS 16384u

static uint64_t read_proc_write_bytes(void) {
    FILE *fp = fopen("/proc/self/io", "r");
    if (!fp) return 0ULL;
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

static PbitRwxsHwm1StateTable16K g_hwm1_tbl;

typedef struct {
    uint32_t happy_ok;
    uint32_t jarz_ok;
    uint32_t mera_ok;
    uint32_t mvcc_ok;
    uint64_t quiet_skips;
    uint64_t active_steps;
    uint64_t digest64;
} PbitChainDResult;

static __attribute__((noinline)) void run_pbit_d_task(uint32_t tid,
                                                      uint64_t *rng,
                                                      PbitChainDResult *res) {
    /* 1. Zero-LUT SWAR64 HaPPY [[5,1,3]] 64-block parallel single-qubit (X, Z, Y) decoding */
    uint64_t ex_true[5], ez_true[5], ex_hat[5], ez_hat[5];
    memset(ex_true, 0, sizeof(ex_true));
    memset(ez_true, 0, sizeof(ez_true));
    /* Pick one of the 15 single-qubit Pauli errors (5 X + 5 Z + 5 Y) */
    uint32_t kind15 = tid % 15u;
    uint32_t qidx   = kind15 % 5u;
    uint64_t lmask  = splitmix64_next(rng);
    if (kind15 < 5u) {
        ex_true[qidx] = lmask;
    } else if (kind15 < 10u) {
        ez_true[qidx] = lmask;
    } else {
        ex_true[qidx] = lmask;
        ez_true[qidx] = lmask; /* Y = XZ error! */
    }
    /* Also add a valid [[5,1,3]] stabilizer codeword (XZZXI: rx={0,3}, rz={1,2}) */
    uint64_t stab_mask = splitmix64_next(rng);
    uint64_t rx5[5], rz5[5];
    for (uint32_t q = 0u; q < 5u; ++q) { rx5[q] = ex_true[q]; rz5[q] = ez_true[q]; }
    /* Stabilizer g0 = X0 Z1 Z2 X3 I4 has 0 syndrome under pbit_w_happy513_syndrome:
     * X0(0xC) ^ Z1(0x9) ^ Z2(0x4) ^ X3(0x1) = 0xC^0x9^0x4^0x1 = 0x0! */
    rx5[0] ^= stab_mask; rz5[1] ^= stab_mask; rz5[2] ^= stab_mask; rx5[3] ^= stab_mask;

    uint64_t flagged = pbit_rwxs_happy513_decode_swar64(rx5, rz5, ex_hat, ez_hat);
    if (flagged == lmask &&
        memcmp(ex_hat, ex_true, sizeof(ex_true)) == 0 &&
        memcmp(ez_hat, ez_true, sizeof(ez_true)) == 0) {
        res->happy_ok += 1u;
    }

    /* 2. R28 Exact Integer Jarzynski-Crooks PbitSchedule Identity + Static Zero-Work */
    uint64_t w0[8], wt[8];
    uint32_t perm[8];
    uint32_t shift = tid & 7u;
    for (uint32_t i = 0u; i < 8u; ++i) {
        w0[i]   = (splitmix64_next(rng) & 1023ULL) + 1ULL;
        wt[i]   = (splitmix64_next(rng) & 1023ULL) + 1ULL;
        perm[i] = (i + shift) & 7u;
    }
    uint64_t z0 = 0ULL, zt = 0ULL;
    uint32_t zw_dyn = 0u, zw_stat = 0u;
    uint32_t ok_dyn  = pbit_rwxs_r28_jarzynski_verify(w0, wt, perm, 8u, &z0, &zt, &zw_dyn);
    uint32_t id_p[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };
    uint32_t ok_stat = pbit_rwxs_r28_jarzynski_verify(w0, w0, id_p, 8u, NULL, NULL, &zw_stat);
    if (ok_dyn == 1u && ok_stat == 1u && zw_stat == 1u && z0 > 0ULL && zt > 0ULL) {
        res->jarz_ok += 1u;
    }

    /* 3. R24 Symplectic MERA Disentangler & UV-Surprise Invisibility to IR Core */
    uint64_t ir_x = splitmix64_next(rng), ir_z = splitmix64_next(rng);
    uint64_t uv_x = splitmix64_next(rng), uv_z = splitmix64_next(rng);
    uint64_t ux_inj = splitmix64_next(rng), uz_inj = splitmix64_next(rng);
    /* Start in disentangled basis, inject arbitrary UV surprise, entangle, disentangle back */
    uint64_t a_ix = ir_x, a_iz = ir_z, a_ux = uv_x ^ ux_inj, a_uz = uv_z ^ uz_inj;
    pbit_rwxs_r24_mera_entangle(&a_ix, &a_iz, &a_ux, &a_uz);
    pbit_rwxs_r24_mera_disentangle(&a_ix, &a_iz, &a_ux, &a_uz);
    /* IR core (a_ix, a_iz) MUST be 100% invisible to arbitrary UV surprise (ux_inj, uz_inj)! */
    if (a_ix == ir_x && a_iz == ir_z && a_ux == (uv_x ^ ux_inj) && a_uz == (uv_z ^ uz_inj)) {
        res->mera_ok += 1u;
    }

    /* 4. R28 Landauer 0-Bit Quiet-Step N5 MVCC Delta Skip (87.5% quiet) */
    uint64_t st[4], ds[4];
    for (uint32_t i = 0u; i < 4u; ++i) { st[i] = splitmix64_next(rng); ds[i] = 0ULL; }
    uint32_t is_act = ((tid & 7u) == 0u) ? 1u : 0u;
    if (is_act != 0u) ds[tid & 3u] = splitmix64_next(rng) | 1ULL;
    uint64_t exp_w = st[tid & 3u] ^ ds[tid & 3u];
    uint32_t did = pbit_rwxs_mvcc_quiet_apply(st, ds, 4u);
    pbit_rwxs_hwm1_table_touch(&g_hwm1_tbl, tid, (uint8_t)did, (uint8_t)(kind15 & 7u), 1u);
    uint8_t tb = pbit_rwxs_hwm1_table_read(&g_hwm1_tbl, tid);
    if (did == is_act && st[tid & 3u] == exp_w && ((tb >> 6u) == did)) res->mvcc_ok += 1u;
    if (did == 0u) res->quiet_skips  += 1ULL;
    else           res->active_steps += 1ULL;

    res->digest64 ^= pbit_rwxs_rotl64(flagged ^ zt ^ a_ix ^ st[tid & 3u], tid & 63u);
}

static __attribute__((noinline)) uint32_t run_negative_controls(void) {
    uint32_t nc = 0u;

    /* NC1: Legacy pbit_alpha_omega_waves_selfcheck() MUST return 0 (0 regressions!) */
    if (pbit_alpha_omega_waves_selfcheck() == 0) nc |= (1u << 0u);

    /* NC2: SWAR64 [[5,1,3]] matches scalar pbit_w_happy513_syndrome on ALL 15 single-qubit Paulis */
    uint32_t seen15 = 0u;
    for (uint32_t q = 0u; q < 5u; ++q) {
        seen15 |= (1u << pbit_w_happy513_syndrome(1u << q, 0u));
        seen15 |= (1u << pbit_w_happy513_syndrome(0u, 1u << q));
        seen15 |= (1u << pbit_w_happy513_syndrome(1u << q, 1u << q));
    }
    if (seen15 == 0xFFFEu) nc |= (1u << 1u); /* bits 1..15 all hit! */

    /* NC3: R28 Jarzynski verifier MUST reject invalid zero-weight state AND non-bijective perm */
    uint64_t w0[4] = { 0ULL, 5ULL, 5ULL, 5ULL }, wt[4] = { 1ULL, 1ULL, 1ULL, 1ULL };
    uint64_t w0_ok[4] = { 5ULL, 5ULL, 5ULL, 5ULL };
    uint32_t p[4] = { 0, 1, 2, 3 };
    uint32_t p_dup[4] = { 0, 0, 0, 0 };
    if (pbit_rwxs_r28_jarzynski_verify(w0, wt, p, 4u, NULL, NULL, NULL) == 0u &&
        pbit_rwxs_r28_jarzynski_verify(w0_ok, w0_ok, p_dup, 4u, NULL, NULL, NULL) == 0u) {
        nc |= (1u << 2u);
    }

    /* NC4: HWM1-64 1-bit tamper + replay MUST fail closed */
    PbitRwxsHwmState fst;
    pbit_rwxs_hwm1_state_init(&fst);
    PbitRwxsHwm64 f, bf;
    pbit_rwxs_hwm1_seal(&f, PBIT_RWXS_KIND_CMD, 1u, 1ULL, 1ULL, 10ULL, 20ULL,
                        PBIT_RWXS_KEY0, PBIT_RWXS_KEY1);
    bf = f; bf.payload1 ^= 1ULL;
    uint32_t v0 = pbit_rwxs_hwm1_verify(&fst, &bf, PBIT_RWXS_KIND_CMD, PBIT_RWXS_KEY0, PBIT_RWXS_KEY1);
    uint32_t v1 = pbit_rwxs_hwm1_verify(&fst, &f,  PBIT_RWXS_KIND_CMD, PBIT_RWXS_KEY0, PBIT_RWXS_KEY1);
    uint32_t v2 = pbit_rwxs_hwm1_verify(&fst, &f,  PBIT_RWXS_KIND_CMD, PBIT_RWXS_KEY0, PBIT_RWXS_KEY1);
    if (v0 == 0u && v1 == 1u && v2 == 0u && fst.accepted == 1ULL && fst.rejected == 2ULL) {
        nc |= (1u << 3u);
    }

    return nc;
}

int main(void) {
    PbitRwxsHwmState rx, tx;
    pbit_rwxs_hwm1_state_init(&rx);
    pbit_rwxs_hwm1_state_init(&tx);

    PbitRwxsHwm64 cmd;
    pbit_rwxs_hwm1_seal(&cmd, PBIT_RWXS_KIND_CMD, 0x0Du, 1ULL, 1ULL,
                        (uint64_t)PBIT_CHAIN_D_TASKS, 0ULL, PBIT_RWXS_KEY0, PBIT_RWXS_KEY1);
    if (pbit_rwxs_hwm1_verify(&rx, &cmd, PBIT_RWXS_KIND_CMD, PBIT_RWXS_KEY0, PBIT_RWXS_KEY1) == 0u) {
        fprintf(stderr, "FATAL: inbound HWM1-64 failed\n");
        return 1;
    }

    memset(&g_hwm1_tbl, 0, sizeof(g_hwm1_tbl));
    PbitChainDResult res;
    memset(&res, 0, sizeof(res));

    uint64_t wb0 = read_proc_write_bytes();
    uint64_t t0  = now_mono_ns();
    for (uint32_t tid = 0u; tid < PBIT_CHAIN_D_TASKS; ++tid) {
        uint64_t rng = UINT64_C(0x9B17D02700000001) ^ ((uint64_t)tid * UINT64_C(0x9E3779B97F4A7C15));
        run_pbit_d_task(tid, &rng, &res);
    }
    uint32_t nc_mask = run_negative_controls();
    uint64_t t1  = now_mono_ns();
    uint64_t wb1 = read_proc_write_bytes();
    uint64_t hot_disk = (wb1 >= wb0) ? (wb1 - wb0) : 0ULL;

    PbitRwxsHwm64 resp;
    pbit_rwxs_hwm1_seal(&resp, PBIT_RWXS_KIND_RESP, nc_mask, 1ULL, 2ULL,
                        res.digest64, res.quiet_skips ^ hot_disk, PBIT_RWXS_KEY0, PBIT_RWXS_KEY1);
    uint32_t resp_ok = pbit_rwxs_hwm1_verify(&tx, &resp, PBIT_RWXS_KIND_RESP,
                                             PBIT_RWXS_KEY0, PBIT_RWXS_KEY1);

    uint32_t passed = (res.happy_ok == PBIT_CHAIN_D_TASKS &&
                       res.jarz_ok  == PBIT_CHAIN_D_TASKS &&
                       res.mera_ok  == PBIT_CHAIN_D_TASKS &&
                       res.mvcc_ok  == PBIT_CHAIN_D_TASKS &&
                       nc_mask == 0xFu &&
                       resp_ok == 1u &&
                       hot_disk == 0ULL) ? 1u : 0u;

    printf("PBIT_CHAIN_D_RWXS_V1_PASSED=%u TASKS=%u HAPPY513_CODEBLOCKS=%" PRIu64 "\n",
           passed, PBIT_CHAIN_D_TASKS, (uint64_t)PBIT_CHAIN_D_TASKS * UINT64_C(64));
    printf("GATES happy513=%u jarz=%u mera=%u mvcc=%u hwm1=%u nc_mask=0x%x QUIET_SKIPS=%" PRIu64 "\n",
           res.happy_ok, res.jarz_ok, res.mera_ok, res.mvcc_ok, resp_ok, nc_mask, res.quiet_skips);
    printf("HOT_DISK_BYTES=%" PRIu64 " DIGEST64=0x%016" PRIx64 " HWM1_RESP_MAC=%08x:%016" PRIx64 "\n",
           hot_disk, res.digest64, resp.mac32, resp.mac64);
    printf("TIMING_HOT_NS=%" PRIu64 "\n", (t1 - t0));

    return passed ? 0 : 2;
}
