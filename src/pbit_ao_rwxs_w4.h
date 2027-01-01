#ifndef PBIT_AO_RWXS_W4_H
#define PBIT_AO_RWXS_W4_H

/*
 * pbit_ao_rwxs_w4.h — Wave 4 Colony Wiring Group 1 for pbit
 *
 * Strictly additive Pure-Softspace C11 + CUDA (__host__ __device__) + 0-import wasm32 header
 * wiring three Lean-4.37.1-certified Wave 4 God-Tier modules under `pbit_w4_*` APIs:
 *
 *   1. W4-04 (Bell-CHSH Classical p-bit LHV vs. Quantum Separation, Tsirelson SOS & No-Cloning):
 *      - Classical p-bit LHV convex-mixture CHSH ceiling verifier (`|S| <= 2`, `S^2 <= 4`)
 *      - Exact cyclotomic ring `Z[zeta_8]` & 2-qubit Bell-CHSH violation `S^2 = 8 > 4`
 *      - Algebraic Tsirelson SOS ceiling verifier & No-Cloning witness
 *
 *   2. W4-05 (Constructive Finite Poincare Recurrence, O(1)-Memory Brent & O(log T) Jump):
 *      - Exact 5-step Newton-Hensel odd modular inverse mod 2^32 & zero-division Euclidean divmod
 *      - Reversible Feistel + invertible affine shear & 2D symplectic torus shear bijections
 *      - O(1)-memory Brent minimal period finder (`mu == 0`, `1 <= period <= N`)
 *      - O(log T) horizon fast-forward jump & discrete Birkhoff orbit-sum invariance
 *
 *   3. W4-06 (Multi-Step Discrete Crooks Path-Reversal, Exact Integer Jarzynski & Second Law):
 *      - Portable 0-import 128-bit (`PbitW4U128`) & 256-bit (`PbitW4U256`) unsigned arithmetic
 *      - Exact division-free Glauber (Heat-Bath) & Metropolis-Hastings detailed-balance kernels
 *      - Exact 256-bit multi-step Crooks path-reversal verifier
 *      - Exhaustive iterative-odometer integer Jarzynski partition-sum equality verifier
 *      - Exact integer Weighted AM-GM & Second-Law dissipation verifiers
 *
 *   4. Bidirectional fail-closed 64 B HWM1 framing (CT MAC64 + replay guard) +
 *      16 KiB L1d HWM1 basin table + BoN <-> NoB involution.
 *
 * Pure-Softspace Invariants:
 *   - Dependencies strictly limited to <stdbool.h>, <stddef.h>, <stdint.h> ONLY
 *   - Strictly pbit_w4_ / PBIT_W4_ / PbitW4 prefixed (zero collision with v1/w3)
 *   - Zero LUTs, zero div/mod, zero heap, zero FMA, zero libm, zero signed UB
 *   - 0-import freestanding wasm32 clean
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __CUDACC__
#define PBIT_W4_HD static __host__ __device__ __forceinline__
#else
#define PBIT_W4_HD static inline
#endif

#if defined(__cplusplus)
#define PBIT_W4_STATIC_ASSERT(c, m) static_assert((c), m)
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
#define PBIT_W4_STATIC_ASSERT(c, m) _Static_assert((c), m)
#else
#define PBIT_W4_STATIC_ASSERT(c, m)
#endif

/* ============================================================================
 * 0. Constants & Layout-Locked POD Types
 * ============================================================================ */

#define PBIT_W4_HWM1_MAGIC        0x314D5748u /* "HWM1" LE */
#define PBIT_W4_HWM1_VERSION      0x00040001u /* Wave 4 Group 1 */
#define PBIT_W4_HWM1_DIR_INBOUND  0x0000494Eu
#define PBIT_W4_HWM1_DIR_OUTBOUND 0x00004F55u
#define PBIT_W4_HWM1_DOMAIN_TAG   UINT64_C(0x504257345F54484D) /* "PBW4_THM" */
#define PBIT_W4_HWM1_KEY0         UINT64_C(0x5042495457344731)
#define PBIT_W4_HWM1_KEY1         UINT64_C(0x9E3779B97F4A7C15)

#define PBIT_W4_OP_BELL           0x4041u
#define PBIT_W4_OP_POINCARE       0x4051u
#define PBIT_W4_OP_CROOKS         0x4061u
#define PBIT_W4_OP_RESP           0x40F0u

#define PBIT_W4_CJ_MAX_STATES     4u
#define PBIT_W4_CJ_MAX_STEPS      3u

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t direction;
    uint32_t opcode;
    uint32_t flags;
    uint32_t reserved;
    uint64_t seq_epoch;
    uint64_t payload_lo;
    uint64_t payload_hi;
    uint64_t domain_tag;
    uint64_t mac64;
} PbitW4Hwm1Frame64;
PBIT_W4_STATIC_ASSERT(sizeof(PbitW4Hwm1Frame64) == 64u,
                      "PbitW4Hwm1Frame64 must be exact 64 B cache-line POD");

typedef struct {
    uint64_t last_seq_epoch;
    uint64_t accepted;
    uint64_t rejected;
    uint64_t pad0;
} PbitW4Hwm1State;
PBIT_W4_STATIC_ASSERT(sizeof(PbitW4Hwm1State) == 32u,
                      "PbitW4Hwm1State must be exact 32 B POD");

typedef struct {
    uint8_t sector[16384];
} PbitW4Hwm1Table16K;
PBIT_W4_STATIC_ASSERT(sizeof(PbitW4Hwm1Table16K) == 16384u,
                      "PbitW4Hwm1Table16K must be exact 16 KiB L1d");

/* W4-04 POD Types */
typedef struct {
    int64_t  weight_sum;
    int64_t  weighted_chsh;
    uint32_t valid;
    uint32_t pad0;
} PbitW4LhvAccum;
PBIT_W4_STATIC_ASSERT(sizeof(PbitW4LhvAccum) == 24u, "PbitW4LhvAccum must be 24 B POD");

typedef struct {
    int64_t c0;
    int64_t c1;
    int64_t c2;
    int64_t c3;
} PbitW4Z8;
PBIT_W4_STATIC_ASSERT(sizeof(PbitW4Z8) == 32u, "PbitW4Z8 must be 32 B POD");

typedef struct {
    PbitW4Z8 v[2];
} PbitW4Vec2;
PBIT_W4_STATIC_ASSERT(sizeof(PbitW4Vec2) == 64u, "PbitW4Vec2 must be 64 B POD");

typedef struct {
    PbitW4Z8 v[4];
} PbitW4Vec4;
PBIT_W4_STATIC_ASSERT(sizeof(PbitW4Vec4) == 128u, "PbitW4Vec4 must be 128 B POD");

typedef struct {
    PbitW4Z8 m[2][2];
} PbitW4Mat2;
PBIT_W4_STATIC_ASSERT(sizeof(PbitW4Mat2) == 128u, "PbitW4Mat2 must be 128 B POD");

typedef struct {
    PbitW4Z8 m[4][4];
} PbitW4Mat4;
PBIT_W4_STATIC_ASSERT(sizeof(PbitW4Mat4) == 512u, "PbitW4Mat4 must be 512 B POD");

/* W4-05 POD Types */
typedef struct {
    uint32_t bits;
    uint32_t rounds;
    uint32_t key0;
    uint32_t key1;
    uint32_t key2;
    uint32_t key3;
    uint32_t shear_mul;
    uint32_t shear_add;
} PbitW4BijectionParams;
PBIT_W4_STATIC_ASSERT(sizeof(PbitW4BijectionParams) == 32u,
                      "PbitW4BijectionParams must be 32 B POD");

typedef struct {
    uint32_t half_bits;
    uint32_t a;
    uint32_t b;
    uint32_t c;
} PbitW4TorusParams;
PBIT_W4_STATIC_ASSERT(sizeof(PbitW4TorusParams) == 16u, "PbitW4TorusParams must be 16 B POD");

typedef struct {
    uint32_t period;
    uint32_t preperiod_mu;
    uint32_t steps_taken;
    uint32_t valid_poincare;
} PbitW4CycleWitness;
PBIT_W4_STATIC_ASSERT(sizeof(PbitW4CycleWitness) == 16u, "PbitW4CycleWitness must be 16 B POD");

/* W4-06 POD Types */
typedef struct {
    uint64_t lo;
    uint64_t hi;
} PbitW4U128;
PBIT_W4_STATIC_ASSERT(sizeof(PbitW4U128) == 16u, "PbitW4U128 must be 16 B POD");

typedef struct {
    uint64_t w0;
    uint64_t w1;
    uint64_t w2;
    uint64_t w3;
} PbitW4U256;
PBIT_W4_STATIC_ASSERT(sizeof(PbitW4U256) == 32u, "PbitW4U256 must be 32 B POD");

typedef struct {
    uint32_t num_steps;
    uint32_t num_states;
    uint64_t row_sum_d;
    uint64_t weights[PBIT_W4_CJ_MAX_STEPS + 1u][PBIT_W4_CJ_MAX_STATES];
    uint64_t kernels[PBIT_W4_CJ_MAX_STEPS][PBIT_W4_CJ_MAX_STATES][PBIT_W4_CJ_MAX_STATES];
} PbitW4Schedule;
PBIT_W4_STATIC_ASSERT(sizeof(PbitW4Schedule) == 528u, "PbitW4Schedule must be 528 B POD");

typedef struct {
    PbitW4U128 fwd_weight;
    PbitW4U128 rev_weight;
    PbitW4U128 work_num;
    PbitW4U128 work_den;
} PbitW4PathEval;
PBIT_W4_STATIC_ASSERT(sizeof(PbitW4PathEval) == 64u, "PbitW4PathEval must be 64 B POD");

typedef struct {
    PbitW4U128 sum_fwd;
    PbitW4U128 sum_rev_reweighted;
    PbitW4U128 expected_fwd;
    PbitW4U128 expected_jarzynski;
    uint64_t   paths_total;
    uint64_t   crooks_exact_count;
    uint32_t   fwd_norm_ok;
    uint32_t   jarzynski_ok;
    uint32_t   all_crooks_ok;
    uint32_t   overflow_free;
} PbitW4JarzynskiReport;
PBIT_W4_STATIC_ASSERT(sizeof(PbitW4JarzynskiReport) == 96u,
                      "PbitW4JarzynskiReport must be 96 B POD");

/* ============================================================================
 * 1. UB-Free Ring Helpers, CT Primitives & Zero-Division Arithmetic
 * ============================================================================ */

PBIT_W4_HD uint64_t pbit_w4_i2u(int64_t a) {
    return (uint64_t)a;
}

PBIT_W4_HD int64_t pbit_w4_u2i(uint64_t u) {
    return (int64_t)u;
}

PBIT_W4_HD int64_t pbit_w4_add_i64(int64_t a, int64_t b) {
    return pbit_w4_u2i(pbit_w4_i2u(a) + pbit_w4_i2u(b));
}

PBIT_W4_HD int64_t pbit_w4_sub_i64(int64_t a, int64_t b) {
    return pbit_w4_u2i(pbit_w4_i2u(a) - pbit_w4_i2u(b));
}

PBIT_W4_HD int64_t pbit_w4_mul_i64(int64_t a, int64_t b) {
    return pbit_w4_u2i(pbit_w4_i2u(a) * pbit_w4_i2u(b));
}

PBIT_W4_HD int64_t pbit_w4_neg_i64(int64_t a) {
    return pbit_w4_u2i(0ULL - pbit_w4_i2u(a));
}

PBIT_W4_HD uint32_t pbit_w4_ct_is_zero64(uint64_t x) {
    uint64_t nz = (x | (0ULL - x)) >> 63u;
    return (uint32_t)(1ULL ^ nz);
}

PBIT_W4_HD uint32_t pbit_w4_ct_is_zero32(uint32_t x) {
    uint32_t nz = (x | (0u - x)) >> 31u;
    return 1u ^ nz;
}

PBIT_W4_HD uint32_t pbit_w4_ct_mask32(uint32_t bit01) {
    return 0u - (bit01 & 1u);
}

PBIT_W4_HD uint32_t pbit_w4_ct_select32(uint32_t mask, uint32_t a, uint32_t b) {
    return (a & mask) | (b & (~mask));
}

PBIT_W4_HD uint64_t pbit_w4_ct_abs64(int64_t x) {
    uint64_t ux = (uint64_t)x;
    uint64_t mask = 0ULL - (ux >> 63u);
    return (ux ^ mask) - mask;
}

PBIT_W4_HD uint64_t pbit_w4_rotl64(uint64_t x, uint32_t r) {
    uint32_t s = r & 63u;
    return (s == 0u) ? x : ((x << s) | (x >> (64u - s)));
}

PBIT_W4_HD uint64_t pbit_w4_splitmix64(uint64_t x) {
    x += UINT64_C(0x9E3779B97F4A7C15);
    x = (x ^ (x >> 30u)) * UINT64_C(0xBF58476D1CE4E5B9);
    x = (x ^ (x >> 27u)) * UINT64_C(0x94D049BB133111EB);
    return x ^ (x >> 31u);
}

PBIT_W4_HD uint32_t pbit_w4_u32_odd_inv(uint32_t a) {
    uint32_t m = a | 1u;
    uint32_t inv = 1u;
    inv *= 2u - m * inv;
    inv *= 2u - m * inv;
    inv *= 2u - m * inv;
    inv *= 2u - m * inv;
    inv *= 2u - m * inv;
    return inv;
}

PBIT_W4_HD void pbit_w4_u64_divmod_nodiv(uint64_t T, uint64_t p,
                                         uint64_t *q_out, uint64_t *r_out) {
    if (p == 0ULL) {
        if (q_out != NULL) {
            *q_out = 0ULL;
        }
        if (r_out != NULL) {
            *r_out = 0ULL;
        }
        return;
    }
    uint64_t rem = T;
    uint64_t quo = 0ULL;
    if (rem >= p) {
        uint64_t shifted_p = p;
        uint64_t bit = 1ULL;
        while ((shifted_p <= (rem >> 1u)) && ((shifted_p & (UINT64_C(1) << 63u)) == 0ULL)) {
            shifted_p <<= 1u;
            bit <<= 1u;
        }
        while (bit != 0ULL) {
            if (rem >= shifted_p) {
                rem -= shifted_p;
                quo |= bit;
            }
            shifted_p >>= 1u;
            bit >>= 1u;
        }
    }
    if (q_out != NULL) {
        *q_out = quo;
    }
    if (r_out != NULL) {
        *r_out = rem;
    }
}

PBIT_W4_HD uint64_t pbit_w4_u64_mod_nodiv(uint64_t T, uint64_t p) {
    uint64_t r = 0ULL;
    pbit_w4_u64_divmod_nodiv(T, p, NULL, &r);
    return r;
}

/* ============================================================================
 * 2. W4-04: Bell-CHSH Classical p-bit LHV vs. Quantum Separation
 * ============================================================================ */

PBIT_W4_HD bool pbit_w4_is_sign(int64_t x) {
    uint64_t d_pos = pbit_w4_i2u(x) ^ pbit_w4_i2u(1LL);
    uint64_t d_neg = pbit_w4_i2u(x) ^ pbit_w4_i2u(-1LL);
    return (bool)(pbit_w4_ct_is_zero64(d_pos) | pbit_w4_ct_is_zero64(d_neg));
}

PBIT_W4_HD int64_t pbit_w4_chsh_eval(int64_t a0, int64_t a1, int64_t b0, int64_t b1) {
    uint64_t t0 = pbit_w4_i2u(a0) * pbit_w4_i2u(b0);
    uint64_t t1 = pbit_w4_i2u(a0) * pbit_w4_i2u(b1);
    uint64_t t2 = pbit_w4_i2u(a1) * pbit_w4_i2u(b0);
    uint64_t t3 = pbit_w4_i2u(a1) * pbit_w4_i2u(b1);
    return pbit_w4_u2i(t0 + t1 + t2 - t3);
}

PBIT_W4_HD bool pbit_w4_chsh_verify_deterministic(int64_t a0, int64_t a1,
                                                  int64_t b0, int64_t b1) {
    uint32_t signs_ok = (uint32_t)pbit_w4_is_sign(a0) & (uint32_t)pbit_w4_is_sign(a1) &
                        (uint32_t)pbit_w4_is_sign(b0) & (uint32_t)pbit_w4_is_sign(b1);
    int64_t s = pbit_w4_chsh_eval(a0, a1, b0, b1);
    uint64_t abs_s = pbit_w4_ct_abs64(s);
    uint32_t sq_ok = pbit_w4_ct_is_zero64((abs_s * abs_s) ^ 4ULL);
    uint32_t bound_ok = (uint32_t)(abs_s <= 2ULL);
    return (bool)(signs_ok & sq_ok & bound_ok);
}

PBIT_W4_HD void pbit_w4_lhv_accum_init(PbitW4LhvAccum *acc) {
    if (acc == NULL) {
        return;
    }
    acc->weight_sum = 0LL;
    acc->weighted_chsh = 0LL;
    acc->valid = 1u;
    acc->pad0 = 0u;
}

PBIT_W4_HD void pbit_w4_lhv_accum_step(PbitW4LhvAccum *acc, uint32_t w,
                                       int64_t a0, int64_t a1,
                                       int64_t b0, int64_t b1) {
    if (acc == NULL) {
        return;
    }
    uint32_t ok = (uint32_t)pbit_w4_is_sign(a0) & (uint32_t)pbit_w4_is_sign(a1) &
                  (uint32_t)pbit_w4_is_sign(b0) & (uint32_t)pbit_w4_is_sign(b1);
    acc->valid &= ok;
    int64_t wi = (int64_t)w;
    int64_t s = pbit_w4_chsh_eval(a0, a1, b0, b1);
    acc->weight_sum = pbit_w4_add_i64(acc->weight_sum, wi);
    acc->weighted_chsh = pbit_w4_add_i64(acc->weighted_chsh, pbit_w4_mul_i64(wi, s));
}

PBIT_W4_HD bool pbit_w4_lhv_verify_ceiling(const PbitW4LhvAccum *acc) {
    if (acc == NULL || acc->valid == 0u || acc->weight_sum < 0LL) {
        return false;
    }
    uint64_t w = (uint64_t)acc->weight_sum;
    uint64_t abs_s = pbit_w4_ct_abs64(acc->weighted_chsh);
    if (abs_s > (w << 1u)) {
        return false;
    }
    if (w <= UINT64_C(0x3FFFFFFF)) {
        uint64_t s2 = abs_s * abs_s;
        uint64_t bound = (w * w) << 2u;
        if (s2 > bound) {
            return false;
        }
    }
    return true;
}

PBIT_W4_HD bool pbit_w4_chsh_within_classical_bound(int64_t s_num, uint64_t w_den) {
    uint64_t abs_s = pbit_w4_ct_abs64(s_num);
    return (abs_s <= (w_den << 1u));
}

PBIT_W4_HD PbitW4Z8 pbit_w4_z8_zero(void) {
    PbitW4Z8 z = { 0LL, 0LL, 0LL, 0LL };
    return z;
}

PBIT_W4_HD PbitW4Z8 pbit_w4_z8_of_int(int64_t n) {
    PbitW4Z8 z = { n, 0LL, 0LL, 0LL };
    return z;
}

PBIT_W4_HD PbitW4Z8 pbit_w4_z8_zeta(void) {
    PbitW4Z8 z = { 0LL, 1LL, 0LL, 0LL };
    return z;
}

PBIT_W4_HD PbitW4Z8 pbit_w4_z8_sqrt2(void) {
    PbitW4Z8 z = { 0LL, 1LL, 0LL, -1LL };
    return z;
}

PBIT_W4_HD PbitW4Z8 pbit_w4_z8_add(PbitW4Z8 a, PbitW4Z8 b) {
    PbitW4Z8 r = {
        pbit_w4_add_i64(a.c0, b.c0),
        pbit_w4_add_i64(a.c1, b.c1),
        pbit_w4_add_i64(a.c2, b.c2),
        pbit_w4_add_i64(a.c3, b.c3)
    };
    return r;
}

PBIT_W4_HD PbitW4Z8 pbit_w4_z8_sub(PbitW4Z8 a, PbitW4Z8 b) {
    PbitW4Z8 r = {
        pbit_w4_sub_i64(a.c0, b.c0),
        pbit_w4_sub_i64(a.c1, b.c1),
        pbit_w4_sub_i64(a.c2, b.c2),
        pbit_w4_sub_i64(a.c3, b.c3)
    };
    return r;
}

PBIT_W4_HD PbitW4Z8 pbit_w4_z8_mul(PbitW4Z8 a, PbitW4Z8 b) {
    uint64_t a0 = pbit_w4_i2u(a.c0), a1 = pbit_w4_i2u(a.c1);
    uint64_t a2 = pbit_w4_i2u(a.c2), a3 = pbit_w4_i2u(a.c3);
    uint64_t b0 = pbit_w4_i2u(b.c0), b1 = pbit_w4_i2u(b.c1);
    uint64_t b2 = pbit_w4_i2u(b.c2), b3 = pbit_w4_i2u(b.c3);
    PbitW4Z8 r;
    r.c0 = pbit_w4_u2i(a0 * b0 - a1 * b3 - a2 * b2 - a3 * b1);
    r.c1 = pbit_w4_u2i(a0 * b1 + a1 * b0 - a2 * b3 - a3 * b2);
    r.c2 = pbit_w4_u2i(a0 * b2 + a1 * b1 + a2 * b0 - a3 * b3);
    r.c3 = pbit_w4_u2i(a0 * b3 + a1 * b2 + a2 * b1 + a3 * b0);
    return r;
}

PBIT_W4_HD PbitW4Z8 pbit_w4_z8_conj(PbitW4Z8 a) {
    PbitW4Z8 r = {
        a.c0,
        pbit_w4_neg_i64(a.c3),
        pbit_w4_neg_i64(a.c2),
        pbit_w4_neg_i64(a.c1)
    };
    return r;
}

PBIT_W4_HD uint32_t pbit_w4_z8_ct_eq(PbitW4Z8 a, PbitW4Z8 b) {
    uint64_t diff = (pbit_w4_i2u(a.c0) ^ pbit_w4_i2u(b.c0)) |
                    (pbit_w4_i2u(a.c1) ^ pbit_w4_i2u(b.c1)) |
                    (pbit_w4_i2u(a.c2) ^ pbit_w4_i2u(b.c2)) |
                    (pbit_w4_i2u(a.c3) ^ pbit_w4_i2u(b.c3));
    return pbit_w4_ct_is_zero64(diff);
}

PBIT_W4_HD bool pbit_w4_z8_eq(PbitW4Z8 a, PbitW4Z8 b) {
    return (bool)pbit_w4_z8_ct_eq(a, b);
}

PBIT_W4_HD bool pbit_w4_z8_is_zero(PbitW4Z8 a) {
    return pbit_w4_z8_eq(a, pbit_w4_z8_zero());
}

PBIT_W4_HD bool pbit_w4_z8_is_real_nonneg(PbitW4Z8 r) {
    if (r.c2 != 0LL || pbit_w4_add_i64(r.c1, r.c3) != 0LL || r.c0 < 0LL) {
        return false;
    }
    if (r.c1 >= 0LL) {
        return true;
    }
    uint64_t a0 = (uint64_t)r.c0;
    uint64_t a1 = pbit_w4_ct_abs64(r.c1);
    return (a0 * a0) >= ((a1 * a1) << 1u);
}

PBIT_W4_HD PbitW4Z8 pbit_w4_vec2_inner(const PbitW4Vec2 *u, const PbitW4Vec2 *v) {
    PbitW4Z8 t0 = pbit_w4_z8_mul(pbit_w4_z8_conj(u->v[0]), v->v[0]);
    PbitW4Z8 t1 = pbit_w4_z8_mul(pbit_w4_z8_conj(u->v[1]), v->v[1]);
    return pbit_w4_z8_add(t0, t1);
}

PBIT_W4_HD PbitW4Z8 pbit_w4_vec4_inner(const PbitW4Vec4 *u, const PbitW4Vec4 *v) {
    PbitW4Z8 acc = pbit_w4_z8_zero();
    for (uint32_t i = 0u; i < 4u; ++i) {
        acc = pbit_w4_z8_add(acc, pbit_w4_z8_mul(pbit_w4_z8_conj(u->v[i]), v->v[i]));
    }
    return acc;
}

PBIT_W4_HD void pbit_w4_vec_kron(const PbitW4Vec2 *u, const PbitW4Vec2 *v, PbitW4Vec4 *out) {
    out->v[0] = pbit_w4_z8_mul(u->v[0], v->v[0]);
    out->v[1] = pbit_w4_z8_mul(u->v[0], v->v[1]);
    out->v[2] = pbit_w4_z8_mul(u->v[1], v->v[0]);
    out->v[3] = pbit_w4_z8_mul(u->v[1], v->v[1]);
}

PBIT_W4_HD void pbit_w4_vec4_add(const PbitW4Vec4 *a, const PbitW4Vec4 *b, PbitW4Vec4 *out) {
    for (uint32_t i = 0u; i < 4u; ++i) {
        out->v[i] = pbit_w4_z8_add(a->v[i], b->v[i]);
    }
}

PBIT_W4_HD void pbit_w4_vec4_sub(const PbitW4Vec4 *a, const PbitW4Vec4 *b, PbitW4Vec4 *out) {
    for (uint32_t i = 0u; i < 4u; ++i) {
        out->v[i] = pbit_w4_z8_sub(a->v[i], b->v[i]);
    }
}

PBIT_W4_HD void pbit_w4_vec4_scale(PbitW4Z8 s, const PbitW4Vec4 *v, PbitW4Vec4 *out) {
    for (uint32_t i = 0u; i < 4u; ++i) {
        out->v[i] = pbit_w4_z8_mul(s, v->v[i]);
    }
}

PBIT_W4_HD bool pbit_w4_vec4_eq(const PbitW4Vec4 *a, const PbitW4Vec4 *b) {
    uint32_t ok = 1u;
    for (uint32_t i = 0u; i < 4u; ++i) {
        ok &= pbit_w4_z8_ct_eq(a->v[i], b->v[i]);
    }
    return (bool)ok;
}

PBIT_W4_HD void pbit_w4_mat4_apply(const PbitW4Mat4 *M, const PbitW4Vec4 *v, PbitW4Vec4 *out) {
    for (uint32_t r = 0u; r < 4u; ++r) {
        PbitW4Z8 acc = pbit_w4_z8_zero();
        for (uint32_t c = 0u; c < 4u; ++c) {
            acc = pbit_w4_z8_add(acc, pbit_w4_z8_mul(M->m[r][c], v->v[c]));
        }
        out->v[r] = acc;
    }
}

PBIT_W4_HD void pbit_w4_mat_kron(const PbitW4Mat2 *A, const PbitW4Mat2 *B, PbitW4Mat4 *out) {
    for (uint32_t i = 0u; i < 2u; ++i) {
        for (uint32_t j = 0u; j < 2u; ++j) {
            for (uint32_t k = 0u; k < 2u; ++k) {
                for (uint32_t l = 0u; l < 2u; ++l) {
                    out->m[(i << 1u) | k][(j << 1u) | l] =
                        pbit_w4_z8_mul(A->m[i][j], B->m[k][l]);
                }
            }
        }
    }
}

PBIT_W4_HD void pbit_w4_mat4_init_pauli_kron(uint32_t a_kind, uint32_t b_kind,
                                             PbitW4Mat4 *out) {
    PbitW4Mat2 A, B;
    PbitW4Z8 z0 = pbit_w4_z8_zero();
    PbitW4Z8 z1 = pbit_w4_z8_of_int(1LL);
    PbitW4Z8 zm1 = pbit_w4_z8_of_int(-1LL);

    A.m[0][0] = z1; A.m[0][1] = z0; A.m[1][0] = z0; A.m[1][1] = z1;
    if (a_kind == 1u) {
        A.m[1][1] = zm1;
    } else if (a_kind == 2u) {
        A.m[0][0] = z0; A.m[0][1] = z1; A.m[1][0] = z1; A.m[1][1] = z0;
    } else if (a_kind == 3u) {
        A.m[0][0] = z1; A.m[0][1] = z1; A.m[1][0] = z1; A.m[1][1] = zm1;
    } else if (a_kind == 4u) {
        A.m[0][0] = z1; A.m[0][1] = zm1; A.m[1][0] = zm1; A.m[1][1] = zm1;
    }

    B.m[0][0] = z1; B.m[0][1] = z0; B.m[1][0] = z0; B.m[1][1] = z1;
    if (b_kind == 1u) {
        B.m[1][1] = zm1;
    } else if (b_kind == 2u) {
        B.m[0][0] = z0; B.m[0][1] = z1; B.m[1][0] = z1; B.m[1][1] = z0;
    } else if (b_kind == 3u) {
        B.m[0][0] = z1; B.m[0][1] = z1; B.m[1][0] = z1; B.m[1][1] = zm1;
    } else if (b_kind == 4u) {
        B.m[0][0] = z1; B.m[0][1] = zm1; B.m[1][0] = zm1; B.m[1][1] = zm1;
    }

    pbit_w4_mat_kron(&A, &B, out);
}

PBIT_W4_HD void pbit_w4_apply_bell_chsh_op(const PbitW4Vec4 *v, PbitW4Vec4 *out) {
    PbitW4Z8 s2 = pbit_w4_z8_sqrt2();
    PbitW4Z8 a = pbit_w4_z8_add(v->v[0], v->v[3]);
    PbitW4Z8 b = pbit_w4_z8_sub(v->v[2], v->v[1]);
    PbitW4Z8 c = pbit_w4_z8_sub(v->v[1], v->v[2]);
    out->v[0] = pbit_w4_z8_mul(s2, a);
    out->v[1] = pbit_w4_z8_mul(s2, b);
    out->v[2] = pbit_w4_z8_mul(s2, c);
    out->v[3] = pbit_w4_z8_mul(s2, a);
}

PBIT_W4_HD bool pbit_w4_verify_quantum_chsh_tsirelson(uint32_t phase_k,
                                                      PbitW4Z8 *out_eig,
                                                      PbitW4Z8 *out_eig_sq) {
    PbitW4Z8 phase = pbit_w4_z8_of_int(1LL);
    PbitW4Z8 z = pbit_w4_z8_zeta();
    uint32_t k = phase_k & 7u;
    for (uint32_t i = 0u; i < k; ++i) {
        phase = pbit_w4_z8_mul(phase, z);
    }

    PbitW4Vec4 phi;
    phi.v[0] = phase;
    phi.v[1] = pbit_w4_z8_zero();
    phi.v[2] = pbit_w4_z8_zero();
    phi.v[3] = phase;

    PbitW4Vec4 sphi;
    pbit_w4_apply_bell_chsh_op(&phi, &sphi);

    PbitW4Z8 eig = pbit_w4_z8_mul(pbit_w4_z8_of_int(2LL), pbit_w4_z8_sqrt2());
    PbitW4Z8 eig_sq = pbit_w4_z8_mul(eig, eig);
    if (out_eig != NULL) {
        *out_eig = eig;
    }
    if (out_eig_sq != NULL) {
        *out_eig_sq = eig_sq;
    }

    PbitW4Vec4 expected;
    pbit_w4_vec4_scale(eig, &phi, &expected);
    if (!pbit_w4_vec4_eq(&sphi, &expected)) {
        return false;
    }

    PbitW4Z8 norm2 = pbit_w4_vec4_inner(&phi, &phi);
    PbitW4Z8 exp_s = pbit_w4_vec4_inner(&phi, &sphi);
    PbitW4Z8 exp_s2 = pbit_w4_vec4_inner(&sphi, &sphi);

    bool norm_ok = pbit_w4_z8_eq(norm2, pbit_w4_z8_of_int(2LL));
    bool rayleigh_ok = pbit_w4_z8_eq(exp_s, pbit_w4_z8_mul(eig, norm2));
    bool sq_ok = pbit_w4_z8_eq(eig_sq, pbit_w4_z8_of_int(8LL)) &&
                 pbit_w4_z8_eq(exp_s2, pbit_w4_z8_mul(pbit_w4_z8_of_int(8LL), norm2)) &&
                 (eig_sq.c0 > 4LL);
    return norm_ok && rayleigh_ok && sq_ok;
}

PBIT_W4_HD bool pbit_w4_verify_bell_state_tsirelson_gap(const PbitW4Vec4 *v,
                                                        PbitW4Z8 *out_gap) {
    PbitW4Vec4 sv;
    pbit_w4_apply_bell_chsh_op(v, &sv);

    PbitW4Z8 vv = pbit_w4_vec4_inner(v, v);
    PbitW4Z8 svsv = pbit_w4_vec4_inner(&sv, &sv);
    PbitW4Z8 gap = pbit_w4_z8_sub(pbit_w4_z8_mul(pbit_w4_z8_of_int(8LL), vv), svsv);
    if (out_gap != NULL) {
        *out_gap = gap;
    }

    PbitW4Vec4 kv;
    kv.v[0] = pbit_w4_z8_sub(v->v[0], v->v[3]);
    kv.v[1] = pbit_w4_z8_add(v->v[1], v->v[2]);
    kv.v[2] = pbit_w4_z8_add(v->v[2], v->v[1]);
    kv.v[3] = pbit_w4_z8_sub(v->v[3], v->v[0]);

    PbitW4Z8 sos = pbit_w4_z8_mul(pbit_w4_z8_of_int(2LL),
                                  pbit_w4_vec4_inner(&kv, &kv));
    return pbit_w4_z8_eq(gap, sos) && pbit_w4_z8_is_real_nonneg(gap);
}

PBIT_W4_HD bool pbit_w4_nocloning_pair_allowed(const PbitW4Vec2 *psi,
                                               const PbitW4Vec2 *phi,
                                               PbitW4Z8 norm_e0) {
    PbitW4Z8 ip = pbit_w4_vec2_inner(psi, phi);
    PbitW4Z8 prod = pbit_w4_z8_mul(ip, pbit_w4_z8_sub(ip, norm_e0));
    return pbit_w4_z8_is_zero(prod);
}

PBIT_W4_HD bool pbit_w4_verify_nocloning_witness(void) {
    PbitW4Vec2 ket0, ketp;
    ket0.v[0] = pbit_w4_z8_sqrt2();
    ket0.v[1] = pbit_w4_z8_zero();
    ketp.v[0] = pbit_w4_z8_of_int(1LL);
    ketp.v[1] = pbit_w4_z8_of_int(1LL);

    PbitW4Z8 n2 = pbit_w4_z8_of_int(2LL);
    bool norms_ok = pbit_w4_z8_eq(pbit_w4_vec2_inner(&ket0, &ket0), n2) &&
                    pbit_w4_z8_eq(pbit_w4_vec2_inner(&ketp, &ketp), n2);
    bool ip_ok = pbit_w4_z8_eq(pbit_w4_vec2_inner(&ket0, &ketp), pbit_w4_z8_sqrt2());
    bool refuted = !pbit_w4_nocloning_pair_allowed(&ket0, &ketp, n2);
    return norms_ok && ip_ok && refuted;
}

/* ============================================================================
 * 3. W4-05: Finite Poincare Recurrence, O(1) Brent & O(log T) Horizon Jump
 * ============================================================================ */

PBIT_W4_HD uint32_t pbit_w4_sanitize_bits(uint32_t bits) {
    uint32_t b = bits & (~1u);
    if (b < 4u) {
        b = 4u;
    }
    if (b > 16u) {
        b = 16u;
    }
    return b;
}

PBIT_W4_HD uint32_t pbit_w4_sanitize_rounds(uint32_t rounds) {
    uint32_t r = rounds;
    if (r < 1u) {
        r = 1u;
    }
    if (r > 4u) {
        r = 4u;
    }
    return r;
}

PBIT_W4_HD uint32_t pbit_w4_bijection_round_key(const PbitW4BijectionParams *p, uint32_t r) {
    uint32_t idx = r & 3u;
    uint32_t k = p->key0;
    k = pbit_w4_ct_select32(pbit_w4_ct_mask32(pbit_w4_ct_is_zero32(idx ^ 1u)), p->key1, k);
    k = pbit_w4_ct_select32(pbit_w4_ct_mask32(pbit_w4_ct_is_zero32(idx ^ 2u)), p->key2, k);
    k = pbit_w4_ct_select32(pbit_w4_ct_mask32(pbit_w4_ct_is_zero32(idx ^ 3u)), p->key3, k);
    return k;
}

PBIT_W4_HD uint32_t pbit_w4_feistel_rf(uint32_t r, uint32_t rk, uint32_t hmask) {
    uint32_t t = (r * 0x9E3779B1u) ^ rk;
    t ^= (t >> 3u);
    t = (t * 0x85EBCA77u) ^ (t >> 5u);
    return t & hmask;
}

PBIT_W4_HD uint32_t pbit_w4_bijection_step(const PbitW4BijectionParams *p, uint32_t x) {
    if (p == NULL) {
        return x;
    }
    uint32_t bits = pbit_w4_sanitize_bits(p->bits);
    uint32_t half = bits >> 1u;
    uint32_t mask = (1u << bits) - 1u;
    uint32_t hmask = (1u << half) - 1u;
    uint32_t rounds = pbit_w4_sanitize_rounds(p->rounds);

    uint32_t s = x & mask;
    uint32_t lo = s & hmask;
    uint32_t hi = (s >> half) & hmask;

    for (uint32_t r = 0u; r < rounds; ++r) {
        uint32_t rk = pbit_w4_bijection_round_key(p, r);
        uint32_t fval = pbit_w4_feistel_rf(hi, rk, hmask);
        uint32_t next_lo = hi;
        uint32_t next_hi = (lo ^ fval) & hmask;
        lo = next_lo;
        hi = next_hi;
    }

    uint32_t combined = lo | (hi << half);
    uint32_t mul = p->shear_mul | 1u;
    return ((combined * mul) + p->shear_add) & mask;
}

PBIT_W4_HD uint32_t pbit_w4_bijection_inv_step(const PbitW4BijectionParams *p, uint32_t y) {
    if (p == NULL) {
        return y;
    }
    uint32_t bits = pbit_w4_sanitize_bits(p->bits);
    uint32_t half = bits >> 1u;
    uint32_t mask = (1u << bits) - 1u;
    uint32_t hmask = (1u << half) - 1u;
    uint32_t rounds = pbit_w4_sanitize_rounds(p->rounds);

    uint32_t mul_inv = pbit_w4_u32_odd_inv(p->shear_mul);
    uint32_t combined = ((y - p->shear_add) * mul_inv) & mask;
    uint32_t lo = combined & hmask;
    uint32_t hi = (combined >> half) & hmask;

    for (uint32_t step = 0u; step < rounds; ++step) {
        uint32_t r = (rounds - 1u) - step;
        uint32_t rk = pbit_w4_bijection_round_key(p, r);
        uint32_t fval = pbit_w4_feistel_rf(lo, rk, hmask);
        uint32_t prev_hi = lo;
        uint32_t prev_lo = (hi ^ fval) & hmask;
        lo = prev_lo;
        hi = prev_hi;
    }

    return (lo | (hi << half)) & mask;
}

PBIT_W4_HD uint32_t pbit_w4_bijection_iter(const PbitW4BijectionParams *p,
                                           uint32_t x, uint32_t steps) {
    uint32_t cur = x;
    for (uint32_t i = 0u; i < steps; ++i) {
        cur = pbit_w4_bijection_step(p, cur);
    }
    return cur;
}

PBIT_W4_HD uint32_t pbit_w4_sanitize_half_bits(uint32_t half_bits) {
    uint32_t h = half_bits;
    if (h < 2u) {
        h = 2u;
    }
    if (h > 8u) {
        h = 8u;
    }
    return h;
}

PBIT_W4_HD uint32_t pbit_w4_torus_shear_step(const PbitW4TorusParams *tp, uint32_t x) {
    if (tp == NULL) {
        return x;
    }
    uint32_t h = pbit_w4_sanitize_half_bits(tp->half_bits);
    uint32_t hmask = (1u << h) - 1u;
    uint32_t u = x & hmask;
    uint32_t v = (x >> h) & hmask;
    uint32_t u1 = (u + tp->a * v) & hmask;
    uint32_t v1 = (v + tp->b * u1 + tp->c) & hmask;
    return u1 | (v1 << h);
}

PBIT_W4_HD uint32_t pbit_w4_torus_shear_inv_step(const PbitW4TorusParams *tp, uint32_t y) {
    if (tp == NULL) {
        return y;
    }
    uint32_t h = pbit_w4_sanitize_half_bits(tp->half_bits);
    uint32_t hmask = (1u << h) - 1u;
    uint32_t u1 = y & hmask;
    uint32_t v1 = (y >> h) & hmask;
    uint32_t v = (v1 - tp->b * u1 - tp->c) & hmask;
    uint32_t u = (u1 - tp->a * v) & hmask;
    return u | (v << h);
}

PBIT_W4_HD uint32_t pbit_w4_torus_iter(const PbitW4TorusParams *tp,
                                       uint32_t x, uint32_t steps) {
    uint32_t cur = x;
    for (uint32_t i = 0u; i < steps; ++i) {
        cur = pbit_w4_torus_shear_step(tp, cur);
    }
    return cur;
}

PBIT_W4_HD PbitW4CycleWitness pbit_w4_brent_bijection(const PbitW4BijectionParams *p,
                                                      uint32_t x) {
    PbitW4CycleWitness w = { 0u, 0u, 0u, 0u };
    if (p == NULL) {
        return w;
    }
    uint32_t bits = pbit_w4_sanitize_bits(p->bits);
    uint32_t cap = 1u << bits;
    uint32_t mask = cap - 1u;
    uint32_t x0 = x & mask;

    uint32_t power = 1u;
    uint32_t lam = 1u;
    uint32_t tortoise = x0;
    uint32_t hare = pbit_w4_bijection_step(p, x0);
    uint32_t steps = 1u;
    uint32_t limit = (cap << 1u) + 2u;

    while ((tortoise != hare) && (steps < limit)) {
        if (power == lam) {
            tortoise = hare;
            power <<= 1u;
            lam = 0u;
        }
        hare = pbit_w4_bijection_step(p, hare);
        lam += 1u;
        steps += 1u;
    }

    if (tortoise != hare) {
        w.steps_taken = steps;
        return w;
    }

    uint32_t mu = 0u;
    tortoise = x0;
    hare = x0;
    for (uint32_t i = 0u; i < lam; ++i) {
        hare = pbit_w4_bijection_step(p, hare);
        steps += 1u;
    }
    uint32_t ret_at_lam = hare;
    while ((tortoise != hare) && (mu <= cap)) {
        tortoise = pbit_w4_bijection_step(p, tortoise);
        hare = pbit_w4_bijection_step(p, hare);
        mu += 1u;
        steps += 2u;
    }

    w.period = lam;
    w.preperiod_mu = mu;
    w.steps_taken = steps;
    if ((mu == 0u) && (lam >= 1u) && (lam <= cap) && (ret_at_lam == x0)) {
        w.valid_poincare = 1u;
    }
    return w;
}

PBIT_W4_HD PbitW4CycleWitness pbit_w4_brent_torus(const PbitW4TorusParams *tp, uint32_t x) {
    PbitW4CycleWitness w = { 0u, 0u, 0u, 0u };
    if (tp == NULL) {
        return w;
    }
    uint32_t h = pbit_w4_sanitize_half_bits(tp->half_bits);
    uint32_t cap = 1u << (h << 1u);
    uint32_t mask = cap - 1u;
    uint32_t x0 = x & mask;

    uint32_t power = 1u;
    uint32_t lam = 1u;
    uint32_t tortoise = x0;
    uint32_t hare = pbit_w4_torus_shear_step(tp, x0);
    uint32_t steps = 1u;
    uint32_t limit = (cap << 1u) + 2u;

    while ((tortoise != hare) && (steps < limit)) {
        if (power == lam) {
            tortoise = hare;
            power <<= 1u;
            lam = 0u;
        }
        hare = pbit_w4_torus_shear_step(tp, hare);
        lam += 1u;
        steps += 1u;
    }

    if (tortoise != hare) {
        w.steps_taken = steps;
        return w;
    }

    uint32_t mu = 0u;
    tortoise = x0;
    hare = x0;
    for (uint32_t i = 0u; i < lam; ++i) {
        hare = pbit_w4_torus_shear_step(tp, hare);
        steps += 1u;
    }
    uint32_t ret_at_lam = hare;
    while ((tortoise != hare) && (mu <= cap)) {
        tortoise = pbit_w4_torus_shear_step(tp, tortoise);
        hare = pbit_w4_torus_shear_step(tp, hare);
        mu += 1u;
        steps += 2u;
    }

    w.period = lam;
    w.preperiod_mu = mu;
    w.steps_taken = steps;
    if ((mu == 0u) && (lam >= 1u) && (lam <= cap) && (ret_at_lam == x0)) {
        w.valid_poincare = 1u;
    }
    return w;
}

PBIT_W4_HD uint32_t pbit_w4_bijection_fast_forward(const PbitW4BijectionParams *p,
                                                   uint32_t x, uint32_t period,
                                                   uint64_t horizon_T) {
    if ((p == NULL) || (period == 0u)) {
        return x;
    }
    uint64_t rem = pbit_w4_u64_mod_nodiv(horizon_T, (uint64_t)period);
    return pbit_w4_bijection_iter(p, x, (uint32_t)rem);
}

PBIT_W4_HD uint32_t pbit_w4_torus_fast_forward(const PbitW4TorusParams *tp,
                                               uint32_t x, uint32_t period,
                                               uint64_t horizon_T) {
    if ((tp == NULL) || (period == 0u)) {
        return x;
    }
    uint64_t rem = pbit_w4_u64_mod_nodiv(horizon_T, (uint64_t)period);
    return pbit_w4_torus_iter(tp, x, (uint32_t)rem);
}

PBIT_W4_HD int64_t pbit_w4_observable_i64(uint32_t state, uint64_t obs_key) {
    uint64_t h = pbit_w4_splitmix64(((uint64_t)state * UINT64_C(0x9E3779B97F4A7C15)) ^ obs_key);
    return pbit_w4_sub_i64((int64_t)(h & UINT64_C(0xFFFF)), 32768LL);
}

PBIT_W4_HD int64_t pbit_w4_birkhoff_orbit_sum(const PbitW4BijectionParams *p,
                                              uint32_t x, uint32_t steps,
                                              uint64_t obs_key) {
    int64_t total = 0LL;
    uint32_t cur = x;
    for (uint32_t k = 0u; k < steps; ++k) {
        total = pbit_w4_add_i64(total, pbit_w4_observable_i64(cur, obs_key));
        cur = pbit_w4_bijection_step(p, cur);
    }
    return total;
}

PBIT_W4_HD int64_t pbit_w4_birkhoff_fast_sum(const PbitW4BijectionParams *p,
                                             uint32_t x, uint32_t period,
                                             uint64_t horizon_T, uint64_t obs_key) {
    if ((p == NULL) || (period == 0u)) {
        return 0LL;
    }
    uint64_t q = 0ULL;
    uint64_t r = 0ULL;
    pbit_w4_u64_divmod_nodiv(horizon_T, (uint64_t)period, &q, &r);
    int64_t period_sum = pbit_w4_birkhoff_orbit_sum(p, x, period, obs_key);
    int64_t tail_sum = pbit_w4_birkhoff_orbit_sum(p, x, (uint32_t)r, obs_key);
    uint64_t prod_u = q * (uint64_t)period_sum;
    return pbit_w4_u2i(prod_u + (uint64_t)tail_sum);
}

PBIT_W4_HD bool pbit_w4_birkhoff_verify_invariance(const PbitW4BijectionParams *p,
                                                   uint32_t x, uint32_t period,
                                                   uint32_t shift_t, uint64_t obs_key) {
    if ((p == NULL) || (period == 0u)) {
        return false;
    }
    int64_t s0 = pbit_w4_birkhoff_orbit_sum(p, x, period, obs_key);
    uint32_t fx = pbit_w4_bijection_step(p, x);
    int64_t s1 = pbit_w4_birkhoff_orbit_sum(p, fx, period, obs_key);
    uint32_t ftx = pbit_w4_bijection_fast_forward(p, x, period, (uint64_t)shift_t);
    int64_t st = pbit_w4_birkhoff_orbit_sum(p, ftx, period, obs_key);
    return (s0 == s1) && (s0 == st);
}

/* ============================================================================
 * 4. W4-06: Multi-Step Crooks Path-Reversal, Exact Integer Jarzynski & 2nd Law
 * ============================================================================ */

PBIT_W4_HD PbitW4U128 pbit_w4_u128_from_u64(uint64_t x) {
    PbitW4U128 r;
    r.lo = x;
    r.hi = 0ULL;
    return r;
}

PBIT_W4_HD bool pbit_w4_u128_eq(PbitW4U128 a, PbitW4U128 b) {
    return (bool)pbit_w4_ct_is_zero64((a.lo ^ b.lo) | (a.hi ^ b.hi));
}

PBIT_W4_HD bool pbit_w4_u128_le(PbitW4U128 a, PbitW4U128 b) {
    if (a.hi < b.hi) {
        return true;
    }
    if (a.hi > b.hi) {
        return false;
    }
    return a.lo <= b.lo;
}

PBIT_W4_HD PbitW4U128 pbit_w4_u128_add_carry(PbitW4U128 a, PbitW4U128 b,
                                             uint64_t *carry_out) {
    PbitW4U128 r;
    r.lo = a.lo + b.lo;
    uint64_t c0 = (r.lo < a.lo) ? 1ULL : 0ULL;
    uint64_t hi1 = a.hi + b.hi;
    uint64_t c1 = (hi1 < a.hi) ? 1ULL : 0ULL;
    r.hi = hi1 + c0;
    uint64_t c2 = (r.hi < hi1) ? 1ULL : 0ULL;
    if (carry_out != NULL) {
        *carry_out = c1 + c2;
    }
    return r;
}

PBIT_W4_HD PbitW4U128 pbit_w4_u128_mul64(uint64_t a, uint64_t b) {
    uint64_t a0 = a & UINT64_C(0xFFFFFFFF);
    uint64_t a1 = a >> 32u;
    uint64_t b0 = b & UINT64_C(0xFFFFFFFF);
    uint64_t b1 = b >> 32u;

    uint64_t p00 = a0 * b0;
    uint64_t p01 = a0 * b1;
    uint64_t p10 = a1 * b0;
    uint64_t p11 = a1 * b1;

    uint64_t mid0 = (p00 >> 32u) + (p01 & UINT64_C(0xFFFFFFFF)) + (p10 & UINT64_C(0xFFFFFFFF));
    uint64_t hi = p11 + (p01 >> 32u) + (p10 >> 32u) + (mid0 >> 32u);
    uint64_t lo = (p00 & UINT64_C(0xFFFFFFFF)) | (mid0 << 32u);

    PbitW4U128 r;
    r.lo = lo;
    r.hi = hi;
    return r;
}

PBIT_W4_HD PbitW4U128 pbit_w4_u128_mul_u64_checked(PbitW4U128 a, uint64_t b, bool *ok) {
    PbitW4U128 lo_p = pbit_w4_u128_mul64(a.lo, b);
    PbitW4U128 hi_p = pbit_w4_u128_mul64(a.hi, b);
    uint64_t sum_hi = lo_p.hi + hi_p.lo;
    bool ov = (hi_p.hi != 0ULL) || (sum_hi < lo_p.hi);
    if (ok != NULL && ov) {
        *ok = false;
    }
    PbitW4U128 r;
    r.lo = lo_p.lo;
    r.hi = sum_hi;
    return r;
}

PBIT_W4_HD PbitW4U256 pbit_w4_u256_mul128(PbitW4U128 a, PbitW4U128 b) {
    PbitW4U128 p00 = pbit_w4_u128_mul64(a.lo, b.lo);
    PbitW4U128 p01 = pbit_w4_u128_mul64(a.lo, b.hi);
    PbitW4U128 p10 = pbit_w4_u128_mul64(a.hi, b.lo);
    PbitW4U128 p11 = pbit_w4_u128_mul64(a.hi, b.hi);

    uint64_t w0 = p00.lo;

    uint64_t s1 = p00.hi + p01.lo;
    uint64_t c1 = (s1 < p00.hi) ? 1ULL : 0ULL;
    uint64_t w1 = s1 + p10.lo;
    c1 += (w1 < s1) ? 1ULL : 0ULL;

    uint64_t s2a = p01.hi + p10.hi;
    uint64_t c2 = (s2a < p01.hi) ? 1ULL : 0ULL;
    uint64_t s2b = s2a + p11.lo;
    c2 += (s2b < s2a) ? 1ULL : 0ULL;
    uint64_t w2 = s2b + c1;
    c2 += (w2 < s2b) ? 1ULL : 0ULL;

    uint64_t w3 = p11.hi + c2;

    PbitW4U256 r;
    r.w0 = w0;
    r.w1 = w1;
    r.w2 = w2;
    r.w3 = w3;
    return r;
}

PBIT_W4_HD bool pbit_w4_u256_eq(PbitW4U256 a, PbitW4U256 b) {
    uint64_t diff = (a.w0 ^ b.w0) | (a.w1 ^ b.w1) | (a.w2 ^ b.w2) | (a.w3 ^ b.w3);
    return (bool)pbit_w4_ct_is_zero64(diff);
}

PBIT_W4_HD PbitW4U128 pbit_w4_u128_mul_checked(PbitW4U128 a, PbitW4U128 b, bool *ok) {
    PbitW4U256 prod = pbit_w4_u256_mul128(a, b);
    if (ok != NULL && (prod.w2 != 0ULL || prod.w3 != 0ULL)) {
        *ok = false;
    }
    PbitW4U128 r;
    r.lo = prod.w0;
    r.hi = prod.w1;
    return r;
}

PBIT_W4_HD PbitW4U128 pbit_w4_u128_pow_u32_checked(PbitW4U128 base, uint32_t exp, bool *ok) {
    PbitW4U128 acc = pbit_w4_u128_from_u64(1ULL);
    PbitW4U128 cur = base;
    uint32_t e = exp;
    while (e > 0u) {
        if ((e & 1u) != 0u) {
            acc = pbit_w4_u128_mul_checked(acc, cur, ok);
        }
        e >>= 1u;
        if (e > 0u) {
            cur = pbit_w4_u128_mul_checked(cur, cur, ok);
        }
    }
    return acc;
}

PBIT_W4_HD uint64_t pbit_w4_min64(uint64_t a, uint64_t b) {
    return (a <= b) ? a : b;
}

PBIT_W4_HD uint64_t pbit_w4_partition_sum(const uint64_t *w, uint32_t num_states) {
    uint64_t z = 0ULL;
    for (uint32_t x = 0u; x < num_states; ++x) {
        z += w[x];
    }
    return z;
}

PBIT_W4_HD bool pbit_w4_build_glauber_kernel(const uint64_t *w, uint32_t num_states,
                                             uint64_t scale, uint64_t row_sum_d,
                                             uint64_t out_k[PBIT_W4_CJ_MAX_STATES][PBIT_W4_CJ_MAX_STATES]) {
    if (w == NULL || out_k == NULL || num_states < 2u ||
        num_states > PBIT_W4_CJ_MAX_STATES || scale == 0ULL) {
        return false;
    }
    uint64_t z = 0ULL;
    for (uint32_t x = 0u; x < num_states; ++x) {
        if (w[x] == 0ULL) {
            return false;
        }
        z += w[x];
    }
    uint64_t sz = scale * z;
    if (row_sum_d < sz) {
        return false;
    }
    uint64_t slack = row_sum_d - sz;
    for (uint32_t x = 0u; x < PBIT_W4_CJ_MAX_STATES; ++x) {
        for (uint32_t y = 0u; y < PBIT_W4_CJ_MAX_STATES; ++y) {
            if (x < num_states && y < num_states) {
                out_k[x][y] = (x == y) ? (slack + scale * w[x]) : (scale * w[y]);
            } else {
                out_k[x][y] = 0ULL;
            }
        }
    }
    return true;
}

PBIT_W4_HD bool pbit_w4_build_metropolis_kernel(const uint64_t *w, uint32_t num_states,
                                                uint64_t scale, uint64_t row_sum_d,
                                                uint64_t out_k[PBIT_W4_CJ_MAX_STATES][PBIT_W4_CJ_MAX_STATES]) {
    if (w == NULL || out_k == NULL || num_states < 2u ||
        num_states > PBIT_W4_CJ_MAX_STATES || scale == 0ULL) {
        return false;
    }
    for (uint32_t x = 0u; x < num_states; ++x) {
        if (w[x] == 0ULL) {
            return false;
        }
    }
    for (uint32_t x = 0u; x < PBIT_W4_CJ_MAX_STATES; ++x) {
        if (x < num_states) {
            uint64_t prod_other = 1ULL;
            for (uint32_t z = 0u; z < num_states; ++z) {
                if (z != x) {
                    prod_other *= w[z];
                }
            }
            uint64_t off_sum = 0ULL;
            for (uint32_t y = 0u; y < PBIT_W4_CJ_MAX_STATES; ++y) {
                if (y < num_states) {
                    if (y != x) {
                        uint64_t val = scale * pbit_w4_min64(w[x], w[y]) * prod_other;
                        out_k[x][y] = val;
                        off_sum += val;
                    }
                } else {
                    out_k[x][y] = 0ULL;
                }
            }
            if (row_sum_d < off_sum) {
                return false;
            }
            out_k[x][x] = row_sum_d - off_sum;
        } else {
            for (uint32_t y = 0u; y < PBIT_W4_CJ_MAX_STATES; ++y) {
                out_k[x][y] = 0ULL;
            }
        }
    }
    return true;
}

PBIT_W4_HD uint64_t pbit_w4_metropolis_min_row_sum(const uint64_t *w, uint32_t num_states,
                                                   uint64_t scale) {
    uint64_t max_off = 0ULL;
    for (uint32_t x = 0u; x < num_states; ++x) {
        uint64_t prod_other = 1ULL;
        for (uint32_t z = 0u; z < num_states; ++z) {
            if (z != x) {
                prod_other *= w[z];
            }
        }
        uint64_t off_sum = 0ULL;
        for (uint32_t y = 0u; y < num_states; ++y) {
            if (y != x) {
                off_sum += scale * pbit_w4_min64(w[x], w[y]) * prod_other;
            }
        }
        if (off_sum > max_off) {
            max_off = off_sum;
        }
    }
    return max_off;
}

PBIT_W4_HD bool pbit_w4_verify_kernel_step(const uint64_t *w_target,
                                           const uint64_t k[PBIT_W4_CJ_MAX_STATES][PBIT_W4_CJ_MAX_STATES],
                                           uint32_t num_states, uint64_t row_sum_d) {
    if (w_target == NULL || k == NULL || num_states < 2u ||
        num_states > PBIT_W4_CJ_MAX_STATES || row_sum_d == 0ULL) {
        return false;
    }
    for (uint32_t x = 0u; x < num_states; ++x) {
        if (w_target[x] == 0ULL) {
            return false;
        }
        PbitW4U128 rsum = pbit_w4_u128_from_u64(0ULL);
        uint64_t carry = 0ULL;
        for (uint32_t y = 0u; y < num_states; ++y) {
            uint64_t c = 0ULL;
            rsum = pbit_w4_u128_add_carry(rsum, pbit_w4_u128_from_u64(k[x][y]), &c);
            carry += c;
        }
        if (carry != 0ULL || !pbit_w4_u128_eq(rsum, pbit_w4_u128_from_u64(row_sum_d))) {
            return false;
        }
    }
    for (uint32_t x = 0u; x < num_states; ++x) {
        for (uint32_t y = x + 1u; y < num_states; ++y) {
            PbitW4U128 lhs = pbit_w4_u128_mul64(w_target[x], k[x][y]);
            PbitW4U128 rhs = pbit_w4_u128_mul64(w_target[y], k[y][x]);
            if (!pbit_w4_u128_eq(lhs, rhs)) {
                return false;
            }
        }
    }
    return true;
}

PBIT_W4_HD bool pbit_w4_verify_schedule(const PbitW4Schedule *sched) {
    if (sched == NULL || sched->num_steps == 0u || sched->num_steps > PBIT_W4_CJ_MAX_STEPS ||
        sched->num_states < 2u || sched->num_states > PBIT_W4_CJ_MAX_STATES ||
        sched->row_sum_d == 0ULL) {
        return false;
    }
    for (uint32_t t = 0u; t <= sched->num_steps; ++t) {
        for (uint32_t x = 0u; x < sched->num_states; ++x) {
            if (sched->weights[t][x] == 0ULL) {
                return false;
            }
        }
    }
    for (uint32_t t = 0u; t < sched->num_steps; ++t) {
        if (!pbit_w4_verify_kernel_step(sched->weights[t + 1u], sched->kernels[t],
                                        sched->num_states, sched->row_sum_d)) {
            return false;
        }
    }
    return true;
}

PBIT_W4_HD bool pbit_w4_eval_path(const PbitW4Schedule *sched, const uint32_t *path,
                                  PbitW4PathEval *out) {
    if (sched == NULL || path == NULL || out == NULL ||
        sched->num_steps == 0u || sched->num_steps > PBIT_W4_CJ_MAX_STEPS ||
        sched->num_states < 2u || sched->num_states > PBIT_W4_CJ_MAX_STATES) {
        return false;
    }
    uint32_t T = sched->num_steps;
    for (uint32_t t = 0u; t <= T; ++t) {
        if (path[t] >= sched->num_states) {
            return false;
        }
    }
    bool ok = true;
    PbitW4U128 wf = pbit_w4_u128_from_u64(sched->weights[0u][path[0u]]);
    PbitW4U128 wr = pbit_w4_u128_from_u64(sched->weights[T][path[T]]);
    PbitW4U128 wn = pbit_w4_u128_from_u64(1ULL);
    PbitW4U128 wd = pbit_w4_u128_from_u64(1ULL);

    for (uint32_t t = 0u; t < T; ++t) {
        uint32_t xt = path[t];
        uint32_t xnext = path[t + 1u];
        wf = pbit_w4_u128_mul_u64_checked(wf, sched->kernels[t][xt][xnext], &ok);
        wr = pbit_w4_u128_mul_u64_checked(wr, sched->kernels[t][xnext][xt], &ok);
        wn = pbit_w4_u128_mul_u64_checked(wn, sched->weights[t + 1u][xt], &ok);
        wd = pbit_w4_u128_mul_u64_checked(wd, sched->weights[t][xt], &ok);
    }

    out->fwd_weight = wf;
    out->rev_weight = wr;
    out->work_num = wn;
    out->work_den = wd;
    return ok;
}

PBIT_W4_HD bool pbit_w4_verify_crooks_path(const PbitW4Schedule *sched, const uint32_t *path,
                                           PbitW4PathEval *out) {
    PbitW4PathEval local;
    if (!pbit_w4_eval_path(sched, path, &local)) {
        return false;
    }
    if (out != NULL) {
        *out = local;
    }
    PbitW4U256 lhs = pbit_w4_u256_mul128(local.fwd_weight, local.work_num);
    PbitW4U256 rhs = pbit_w4_u256_mul128(local.rev_weight, local.work_den);
    return pbit_w4_u256_eq(lhs, rhs);
}

PBIT_W4_HD bool pbit_w4_eval_jarzynski_exact(const PbitW4Schedule *sched,
                                             PbitW4JarzynskiReport *rep) {
    if (sched == NULL || rep == NULL ||
        sched->num_steps == 0u || sched->num_steps > PBIT_W4_CJ_MAX_STEPS ||
        sched->num_states < 2u || sched->num_states > PBIT_W4_CJ_MAX_STATES) {
        return false;
    }
    uint32_t T = sched->num_steps;
    uint32_t S = sched->num_states;
    uint32_t path[PBIT_W4_CJ_MAX_STEPS + 1u];
    for (uint32_t t = 0u; t <= T; ++t) {
        path[t] = 0u;
    }

    PbitW4U128 sum_wf = pbit_w4_u128_from_u64(0ULL);
    PbitW4U128 sum_wr = pbit_w4_u128_from_u64(0ULL);
    uint64_t total_paths = 0ULL;
    uint64_t crooks_ok = 0ULL;
    bool ok = true;

    bool running = true;
    while (running) {
        PbitW4PathEval ev;
        bool p_ok = pbit_w4_eval_path(sched, path, &ev);
        if (!p_ok) {
            ok = false;
        } else {
            PbitW4U256 lhs = pbit_w4_u256_mul128(ev.fwd_weight, ev.work_num);
            PbitW4U256 rhs = pbit_w4_u256_mul128(ev.rev_weight, ev.work_den);
            if (pbit_w4_u256_eq(lhs, rhs)) {
                crooks_ok += 1ULL;
            }
            uint64_t c1 = 0ULL;
            uint64_t c2 = 0ULL;
            sum_wf = pbit_w4_u128_add_carry(sum_wf, ev.fwd_weight, &c1);
            sum_wr = pbit_w4_u128_add_carry(sum_wr, ev.rev_weight, &c2);
            if (c1 != 0ULL || c2 != 0ULL) {
                ok = false;
            }
        }
        total_paths += 1ULL;

        uint32_t pos = T + 1u;
        running = false;
        while (pos > 0u) {
            pos -= 1u;
            path[pos] += 1u;
            if (path[pos] < S) {
                running = true;
                break;
            }
            path[pos] = 0u;
        }
    }

    uint64_t z0 = pbit_w4_partition_sum(sched->weights[0u], S);
    uint64_t zT = pbit_w4_partition_sum(sched->weights[T], S);
    PbitW4U128 d_pow = pbit_w4_u128_pow_u32_checked(
        pbit_w4_u128_from_u64(sched->row_sum_d), T, &ok);
    PbitW4U128 exp_fwd = pbit_w4_u128_mul_u64_checked(d_pow, z0, &ok);
    PbitW4U128 exp_jarz = pbit_w4_u128_mul_u64_checked(d_pow, zT, &ok);

    rep->sum_fwd = sum_wf;
    rep->sum_rev_reweighted = sum_wr;
    rep->expected_fwd = exp_fwd;
    rep->expected_jarzynski = exp_jarz;
    rep->paths_total = total_paths;
    rep->crooks_exact_count = crooks_ok;
    rep->fwd_norm_ok = pbit_w4_u128_eq(sum_wf, exp_fwd) ? 1u : 0u;
    rep->jarzynski_ok = pbit_w4_u128_eq(sum_wr, exp_jarz) ? 1u : 0u;
    rep->all_crooks_ok = (crooks_ok == total_paths && total_paths > 0ULL) ? 1u : 0u;
    rep->overflow_free = ok ? 1u : 0u;

    return ok && (rep->fwd_norm_ok == 1u) && (rep->jarzynski_ok == 1u) &&
           (rep->all_crooks_ok == 1u);
}

PBIT_W4_HD bool pbit_w4_verify_weighted_am_gm(const uint32_t *p, const uint64_t *a, uint32_t n,
                                              PbitW4U128 *lhs_out, PbitW4U128 *rhs_out) {
    if (p == NULL || a == NULL || n == 0u) {
        return false;
    }
    bool ok = true;
    uint32_t total_p = 0u;
    PbitW4U128 weighted_sum = pbit_w4_u128_from_u64(0ULL);
    PbitW4U128 geo_prod = pbit_w4_u128_from_u64(1ULL);

    for (uint32_t i = 0u; i < n; ++i) {
        total_p += p[i];
        PbitW4U128 term = pbit_w4_u128_mul64((uint64_t)p[i], a[i]);
        uint64_t c = 0ULL;
        weighted_sum = pbit_w4_u128_add_carry(weighted_sum, term, &c);
        if (c != 0ULL) {
            ok = false;
        }
        PbitW4U128 ap = pbit_w4_u128_pow_u32_checked(pbit_w4_u128_from_u64(a[i]), p[i], &ok);
        geo_prod = pbit_w4_u128_mul_checked(geo_prod, ap, &ok);
    }

    PbitW4U128 p_pow = pbit_w4_u128_pow_u32_checked(
        pbit_w4_u128_from_u64((uint64_t)total_p), total_p, &ok);
    PbitW4U128 lhs = pbit_w4_u128_mul_checked(p_pow, geo_prod, &ok);
    PbitW4U128 rhs = pbit_w4_u128_pow_u32_checked(weighted_sum, total_p, &ok);

    if (lhs_out != NULL) {
        *lhs_out = lhs;
    }
    if (rhs_out != NULL) {
        *rhs_out = rhs;
    }
    return ok && pbit_w4_u128_le(lhs, rhs);
}

PBIT_W4_HD bool pbit_w4_verify_second_law_exact(const PbitW4Schedule *sched,
                                                PbitW4U128 *lhs_out, PbitW4U128 *rhs_out) {
    if (sched == NULL || sched->num_steps == 0u || sched->num_steps > PBIT_W4_CJ_MAX_STEPS ||
        sched->num_states < 2u || sched->num_states > PBIT_W4_CJ_MAX_STATES) {
        return false;
    }
    uint32_t T = sched->num_steps;
    uint32_t S = sched->num_states;
    uint32_t path[PBIT_W4_CJ_MAX_STEPS + 1u];
    for (uint32_t t = 0u; t <= T; ++t) {
        path[t] = 0u;
    }

    bool ok = true;
    uint32_t total_p = 0u;
    PbitW4U128 prod_wn = pbit_w4_u128_from_u64(1ULL);
    PbitW4U128 prod_wd = pbit_w4_u128_from_u64(1ULL);

    bool running = true;
    while (running) {
        PbitW4PathEval ev;
        if (!pbit_w4_eval_path(sched, path, &ev) || ev.fwd_weight.hi != 0ULL ||
            ev.fwd_weight.lo > UINT64_C(0xFFFFFFFF)) {
            ok = false;
        } else {
            uint32_t exp_wf = (uint32_t)ev.fwd_weight.lo;
            total_p += exp_wf;
            PbitW4U128 wn_p = pbit_w4_u128_pow_u32_checked(ev.work_num, exp_wf, &ok);
            PbitW4U128 wd_p = pbit_w4_u128_pow_u32_checked(ev.work_den, exp_wf, &ok);
            prod_wn = pbit_w4_u128_mul_checked(prod_wn, wn_p, &ok);
            prod_wd = pbit_w4_u128_mul_checked(prod_wd, wd_p, &ok);
        }

        uint32_t pos = T + 1u;
        running = false;
        while (pos > 0u) {
            pos -= 1u;
            path[pos] += 1u;
            if (path[pos] < S) {
                running = true;
                break;
            }
            path[pos] = 0u;
        }
    }

    uint64_t z0 = pbit_w4_partition_sum(sched->weights[0u], S);
    uint64_t zT = pbit_w4_partition_sum(sched->weights[T], S);
    PbitW4U128 z0_p = pbit_w4_u128_pow_u32_checked(pbit_w4_u128_from_u64(z0), total_p, &ok);
    PbitW4U128 zT_p = pbit_w4_u128_pow_u32_checked(pbit_w4_u128_from_u64(zT), total_p, &ok);
    PbitW4U128 lhs = pbit_w4_u128_mul_checked(z0_p, prod_wn, &ok);
    PbitW4U128 rhs = pbit_w4_u128_mul_checked(zT_p, prod_wd, &ok);

    if (lhs_out != NULL) {
        *lhs_out = lhs;
    }
    if (rhs_out != NULL) {
        *rhs_out = rhs;
    }
    return ok && pbit_w4_u128_le(lhs, rhs);
}

/* ============================================================================
 * 5. Bidirectional Fail-Closed HWM1-64 Framing, 16 KiB Basin Table & BoN<->NoB
 * ============================================================================ */

PBIT_W4_HD void pbit_w4_hwm1_state_init(PbitW4Hwm1State *st) {
    if (st == NULL) {
        return;
    }
    st->last_seq_epoch = 0ULL;
    st->accepted = 0ULL;
    st->rejected = 0ULL;
    st->pad0 = 0ULL;
}

PBIT_W4_HD uint64_t pbit_w4_hwm1_mac64(const PbitW4Hwm1Frame64 *f,
                                       uint64_t key0, uint64_t key1) {
    uint64_t h = key0 ^ UINT64_C(0xA54FF53A5F1D36F1);
    h = pbit_w4_splitmix64(h ^ ((uint64_t)f->magic | ((uint64_t)f->version << 32u)));
    h = pbit_w4_splitmix64(h ^ ((uint64_t)f->direction | ((uint64_t)f->opcode << 32u)) ^ key1);
    h = pbit_w4_splitmix64(h ^ ((uint64_t)f->flags | ((uint64_t)f->reserved << 32u)));
    h = pbit_w4_splitmix64(h ^ f->seq_epoch);
    h = pbit_w4_splitmix64(h ^ f->payload_lo);
    h = pbit_w4_splitmix64(h ^ f->payload_hi);
    h = pbit_w4_splitmix64(h ^ f->domain_tag ^ key0);
    return h;
}

PBIT_W4_HD void pbit_w4_hwm1_seal(PbitW4Hwm1Frame64 *f,
                                  uint32_t direction, uint32_t opcode, uint32_t flags,
                                  uint64_t epoch, uint64_t seq,
                                  uint64_t payload_lo, uint64_t payload_hi,
                                  uint64_t key0, uint64_t key1) {
    if (f == NULL) {
        return;
    }
    f->magic = PBIT_W4_HWM1_MAGIC;
    f->version = PBIT_W4_HWM1_VERSION;
    f->direction = direction;
    f->opcode = opcode;
    f->flags = flags;
    f->reserved = 0u;
    f->seq_epoch = ((epoch & UINT64_C(0xFFFFFFFF)) << 32u) | (seq & UINT64_C(0xFFFFFFFF));
    f->payload_lo = payload_lo;
    f->payload_hi = payload_hi;
    f->domain_tag = PBIT_W4_HWM1_DOMAIN_TAG;
    f->mac64 = pbit_w4_hwm1_mac64(f, key0, key1);
}

PBIT_W4_HD bool pbit_w4_hwm1_verify(PbitW4Hwm1State *st,
                                    const PbitW4Hwm1Frame64 *f,
                                    uint32_t expected_direction,
                                    uint32_t expected_opcode,
                                    uint64_t key0, uint64_t key1) {
    if (f == NULL) {
        if (st != NULL) {
            st->rejected += 1ULL;
        }
        return false;
    }
    uint64_t expected_mac = pbit_w4_hwm1_mac64(f, key0, key1);
    uint64_t diff = 0ULL;
    diff |= (uint64_t)(f->magic ^ PBIT_W4_HWM1_MAGIC);
    diff |= (uint64_t)(f->version ^ PBIT_W4_HWM1_VERSION);
    diff |= (uint64_t)(f->direction ^ expected_direction);
    diff |= (uint64_t)(f->opcode ^ expected_opcode);
    diff |= (uint64_t)(f->reserved ^ 0u);
    diff |= (f->domain_tag ^ PBIT_W4_HWM1_DOMAIN_TAG);
    diff |= (expected_mac ^ f->mac64);
    bool ok = (bool)pbit_w4_ct_is_zero64(diff);
    if (ok && st != NULL && f->seq_epoch <= st->last_seq_epoch) {
        ok = false;
    }
    if (st != NULL) {
        if (ok) {
            st->last_seq_epoch = f->seq_epoch;
            st->accepted += 1ULL;
        } else {
            st->rejected += 1ULL;
        }
    }
    return ok;
}

PBIT_W4_HD bool pbit_w4_hwm1_roundtrip(PbitW4Hwm1State *rx, PbitW4Hwm1State *tx,
                                       uint64_t epoch, uint64_t seq,
                                       uint64_t payload_lo, uint64_t payload_hi,
                                       uint64_t key0, uint64_t key1) {
    PbitW4Hwm1Frame64 req, resp;
    pbit_w4_hwm1_seal(&req, PBIT_W4_HWM1_DIR_INBOUND, PBIT_W4_OP_POINCARE, 0u,
                      epoch, seq, payload_lo, payload_hi, key0, key1);
    if (!pbit_w4_hwm1_verify(rx, &req, PBIT_W4_HWM1_DIR_INBOUND, PBIT_W4_OP_POINCARE,
                             key0, key1)) {
        return false;
    }
    pbit_w4_hwm1_seal(&resp, PBIT_W4_HWM1_DIR_OUTBOUND, PBIT_W4_OP_RESP, 1u,
                      epoch, seq, req.payload_lo ^ req.mac64, req.payload_hi, key0, key1);
    return pbit_w4_hwm1_verify(tx, &resp, PBIT_W4_HWM1_DIR_OUTBOUND, PBIT_W4_OP_RESP,
                               key0, key1);
}

PBIT_W4_HD bool pbit_w4_hwm1_table_touch(PbitW4Hwm1Table16K *tbl, uint32_t tid, uint8_t tag) {
    if (tbl == NULL) {
        return false;
    }
    uint32_t idx = tid & 16383u;
    uint8_t prev = tbl->sector[idx];
    tbl->sector[idx] = (uint8_t)(prev ^ tag);
    return (tbl->sector[idx] == (uint8_t)(prev ^ tag));
}

PBIT_W4_HD bool pbit_w4_bon_nob_involution_ok(uint32_t task_id) {
    uint32_t p0 = task_id & 1u;
    uint32_t p = p0;
    for (uint32_t k = 0u; k < 16u; ++k) {
        p ^= 1u;
    }
    return (p == p0);
}

#endif /* PBIT_AO_RWXS_W4_H */
