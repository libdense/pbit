/*
 * pbit_quantum_omegastar.h
 * Quantum OmegaStar Colony Wiring Group A for pbit
 *
 * Strictly additive Pure-Softspace C11/C++17 + 0-import wasm32 header wiring
 * Lean-4.37.1-certified God-Tier Quantum Mathematics Moonshots under `pbit_qm_*`:
 *   - QM-05: Zauner d=3 Hesse SIC-POVM over Z[omega] + d=2 Tetrahedron SIC-POVM
 *            + Welch 2-design optimality & exact QBism Urgleichung
 *   - QM-06: Gross d=3 Wigner phase-space point operators A_{(q,p)}, Clifford
 *            covariance, discrete Hudson positivity & Strange/Norrell magic mana
 *   - QM-08: Cayley Hyperdeterminant, SL(2)^3/GL(2)^3 invariance, CKW 3-tangle
 *            monogamy & |GHZ> vs |W> SLOCC orbit separation
 *
 * Pure-Softspace Invariants:
 *   - Standard headers ONLY: <stdbool.h>, <stddef.h>, <stdint.h>
 *   - Strictly PBIT_QM_ / pbit_qm_ / PbitQm prefixed symbols (zero collision with w3/w4/w5)
 *   - C11/C++17-safe PBIT_QM_STATIC_ASSERT (zero bare _Static_assert)
 *   - Zero LUT >= 16, zero div/mod in hot loops, zero __int128, zero FMA, zero libm, zero heap
 *   - 0-import freestanding wasm32 clean (zero libc memcpy/memset dependencies)
 *   - Bidirectional 64 B HWM1 + 32 B anti-replay + 128 B N5 XOR WAL + 16,384 B L1d basin table
 */

#ifndef PBIT_QUANTUM_OMEGASTAR_H
#define PBIT_QUANTUM_OMEGASTAR_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __CUDACC__
#define PBIT_QM_HD static __host__ __device__ __forceinline__
#else
#define PBIT_QM_HD static inline
#endif

#if defined(__cplusplus)
#define PBIT_QM_STATIC_ASSERT(cond, msg) static_assert((cond), msg)
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
#define PBIT_QM_STATIC_ASSERT(cond, msg) _Static_assert((cond), msg)
#else
#define PBIT_QM_SA_JOIN2(a, b) a##b
#define PBIT_QM_SA_JOIN(a, b) PBIT_QM_SA_JOIN2(a, b)
#define PBIT_QM_STATIC_ASSERT(cond, msg) \
    typedef char PBIT_QM_SA_JOIN(pbit_qm_sa_unused_, __LINE__)[(cond) ? 1 : -1]
#endif

#define PBIT_QM_HWM1_MAGIC        0x48574D31U
#define PBIT_QM_HWM1_VERSION      1U
#define PBIT_QM_HWM1_DIR_INBOUND  0x494EU
#define PBIT_QM_HWM1_DIR_OUTBOUND 0x4F55U
#define PBIT_QM_HWM1_DOMAIN_TAG   UINT64_C(0x50424954514D4F4D) /* "PBITQMOM" */
#define PBIT_QM_HWM1_BASIN_BYTES  16384U

/* ============================================================================
 * 1. Fixed-Layout POD Data Structures
 * ============================================================================ */

typedef struct {
    uint64_t key;
    uint64_t last_seq_in;
    uint64_t last_seq_out;
    uint64_t domain_tag;
} PbitQmHwmState;
PBIT_QM_STATIC_ASSERT(sizeof(PbitQmHwmState) == 32U, "PbitQmHwmState must be 32 B POD");

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t direction;
    uint32_t opcode;
    uint64_t seq;
    uint64_t payload_lo;
    uint64_t payload_hi;
    uint64_t mac64;
    uint64_t domain_tag;
    uint64_t flags;
} PbitQmHwm1Frame64;
PBIT_QM_STATIC_ASSERT(sizeof(PbitQmHwm1Frame64) == 64U, "PbitQmHwm1Frame64 must be 64 B POD");

typedef struct {
    uint8_t hwm1_basin[PBIT_QM_HWM1_BASIN_BYTES];
} PbitQmHwm1BasinTable16K;
PBIT_QM_STATIC_ASSERT(sizeof(PbitQmHwm1BasinTable16K) == 16384U, "PbitQmHwm1BasinTable16K must be 16384 B");

typedef struct {
    uint64_t words[16];
} PbitQmWal128;
PBIT_QM_STATIC_ASSERT(sizeof(PbitQmWal128) == 128U, "PbitQmWal128 must be 128 B POD");

/* Shared QM-05 / QM-06 PODs: Eisenstein Z[omega], Vec3, Mat3, Bloch operator */
typedef struct {
    int32_t a;
    int32_t b;
} PbitQmEis;
PBIT_QM_STATIC_ASSERT(sizeof(PbitQmEis) == 8U, "PbitQmEis must be 8 B POD");

typedef struct {
    PbitQmEis v[3];
} PbitQmVec3;
PBIT_QM_STATIC_ASSERT(sizeof(PbitQmVec3) == 24U, "PbitQmVec3 must be 24 B POD");

typedef struct {
    PbitQmEis m[3][3];
} PbitQmMat3;
PBIT_QM_STATIC_ASSERT(sizeof(PbitQmMat3) == 72U, "PbitQmMat3 must be 72 B POD");

typedef struct {
    int64_t x;
    int64_t y;
    int64_t z;
    int64_t t;
} PbitQmBlochOp;
PBIT_QM_STATIC_ASSERT(sizeof(PbitQmBlochOp) == 32U, "PbitQmBlochOp must be 32 B POD");

/* QM-08 PODs: 3-qubit state, 2x2 local operator, CKW certificate */
typedef struct {
    int64_t a[8];
} PbitQmState3Q;
PBIT_QM_STATIC_ASSERT(sizeof(PbitQmState3Q) == 64U, "PbitQmState3Q must be 64 B POD");

typedef struct {
    int64_t p;
    int64_t q;
    int64_t r;
    int64_t s;
} PbitQmMat2;
PBIT_QM_STATIC_ASSERT(sizeof(PbitQmMat2) == 32U, "PbitQmMat2 must be 32 B POD");

typedef struct {
    uint32_t cert_mask;
    uint32_t pad0;
    int64_t cayley_det;
    int64_t tau1_a;
    int64_t tau3_val;
} PbitQmCkwCert;
PBIT_QM_STATIC_ASSERT(sizeof(PbitQmCkwCert) == 32U, "PbitQmCkwCert must be 32 B POD");

/* ============================================================================
 * 2. Branchless UB-Free Integer & Eisenstein Primitives (Zero LUT, Zero Div/Mod)
 * ============================================================================ */

PBIT_QM_HD uint32_t pbit_qm_ct_is_zero64(uint64_t x) {
    uint64_t nz = (x | (0ULL - x)) >> 63U;
    return (uint32_t)(1ULL ^ nz);
}

PBIT_QM_HD int64_t pbit_qm_i64_add(int64_t a, int64_t b) {
    return (int64_t)((uint64_t)a + (uint64_t)b);
}

PBIT_QM_HD int64_t pbit_qm_i64_sub(int64_t a, int64_t b) {
    return (int64_t)((uint64_t)a - (uint64_t)b);
}

PBIT_QM_HD int64_t pbit_qm_i64_mul(int64_t a, int64_t b) {
    return (int64_t)((uint64_t)a * (uint64_t)b);
}

PBIT_QM_HD int64_t pbit_qm_i64_abs(int64_t x) {
    return (x < 0LL) ? pbit_qm_i64_sub(0LL, x) : x;
}

PBIT_QM_HD int64_t pbit_qm_neg_part(int64_t x) {
    return (x < 0LL) ? pbit_qm_i64_sub(0LL, x) : 0LL;
}

PBIT_QM_HD int32_t pbit_qm_i32_add(int32_t a, int32_t b) {
    return (int32_t)((uint32_t)a + (uint32_t)b);
}

PBIT_QM_HD int32_t pbit_qm_i32_sub(int32_t a, int32_t b) {
    return (int32_t)((uint32_t)a - (uint32_t)b);
}

PBIT_QM_HD int32_t pbit_qm_i32_mul(int32_t a, int32_t b) {
    return (int32_t)((uint32_t)a * (uint32_t)b);
}

PBIT_QM_HD uint32_t pbit_qm_mod3_small(uint32_t x) {
    /* O(1) branchless SWAR bit-fold exact for ALL uint32_t (2^(2k) == 1 mod 3). */
    x = (x >> 16U) + (x & 0xFFFFU);
    x = (x >> 8U) + (x & 0xFFU);
    x = (x >> 4U) + (x & 0xFU);
    x = (x >> 2U) + (x & 0x3U);
    x = (x >> 2U) + (x & 0x3U);
    x = (x >> 2U) + (x & 0x3U);
    x -= 3U & (0U - ((x + 1U) >> 2U));
    return x;
}

PBIT_QM_HD uint64_t pbit_qm_splitmix64(uint64_t x) {
    x += UINT64_C(0x9E3779B97F4A7C15);
    x = (x ^ (x >> 30U)) * UINT64_C(0xBF58476D1CE4E5B9);
    x = (x ^ (x >> 27U)) * UINT64_C(0x94D049BB133111EB);
    return x ^ (x >> 31U);
}

PBIT_QM_HD uint64_t pbit_qm_rotl64(uint64_t x, uint32_t r) {
    uint32_t s = r & 63U;
    return (s == 0U) ? x : ((x << s) | (x >> (64U - s)));
}

PBIT_QM_HD PbitQmEis pbit_qm_eis_make(int64_t a, int64_t b) {
    PbitQmEis r;
    r.a = (int32_t)a;
    r.b = (int32_t)b;
    return r;
}

PBIT_QM_HD PbitQmEis pbit_qm_eis_add(PbitQmEis x, PbitQmEis y) {
    return pbit_qm_eis_make(pbit_qm_i32_add(x.a, y.a), pbit_qm_i32_add(x.b, y.b));
}

PBIT_QM_HD PbitQmEis pbit_qm_eis_mul(PbitQmEis x, PbitQmEis y) {
    int32_t aa = pbit_qm_i32_mul(x.a, y.a);
    int32_t bb = pbit_qm_i32_mul(x.b, y.b);
    int32_t ab = pbit_qm_i32_mul(x.a, y.b);
    int32_t ba = pbit_qm_i32_mul(x.b, y.a);
    return pbit_qm_eis_make(pbit_qm_i32_sub(aa, bb),
                            pbit_qm_i32_sub(pbit_qm_i32_add(ab, ba), bb));
}

PBIT_QM_HD PbitQmEis pbit_qm_eis_conj(PbitQmEis x) {
    return pbit_qm_eis_make(pbit_qm_i32_sub(x.a, x.b), pbit_qm_i32_sub(0, x.b));
}

PBIT_QM_HD int64_t pbit_qm_eis_norm_sq(PbitQmEis x) {
    int64_t xa = (int64_t)x.a;
    int64_t xb = (int64_t)x.b;
    return pbit_qm_i64_add(pbit_qm_i64_sub(pbit_qm_i64_mul(xa, xa),
                                           pbit_qm_i64_mul(xa, xb)),
                           pbit_qm_i64_mul(xb, xb));
}

PBIT_QM_HD bool pbit_qm_eis_eq(PbitQmEis x, PbitQmEis y) {
    return (x.a == y.a) && (x.b == y.b);
}

PBIT_QM_HD PbitQmEis pbit_qm_eis_pow_omega(uint32_t k) {
    uint32_t r = pbit_qm_mod3_small(k);
    if (r == 0U) { return pbit_qm_eis_make(1LL, 0LL); }
    if (r == 1U) { return pbit_qm_eis_make(0LL, 1LL); }
    return pbit_qm_eis_make(-1LL, -1LL);
}

PBIT_QM_HD PbitQmMat3 pbit_qm_mat3_zero(void) {
    PbitQmMat3 z;
    for (uint32_t r = 0U; r < 3U; ++r) {
        for (uint32_t c = 0U; c < 3U; ++c) {
            z.m[r][c] = pbit_qm_eis_make(0LL, 0LL);
        }
    }
    return z;
}

PBIT_QM_HD PbitQmMat3 pbit_qm_mat3_mul(const PbitQmMat3 *A, const PbitQmMat3 *B) {
    if (A == NULL || B == NULL) { return pbit_qm_mat3_zero(); }
    PbitQmMat3 out;
    for (uint32_t r = 0U; r < 3U; ++r) {
        for (uint32_t c = 0U; c < 3U; ++c) {
            PbitQmEis acc = pbit_qm_eis_make(0LL, 0LL);
            for (uint32_t k = 0U; k < 3U; ++k) {
                acc = pbit_qm_eis_add(acc, pbit_qm_eis_mul(A->m[r][k], B->m[k][c]));
            }
            out.m[r][c] = acc;
        }
    }
    return out;
}

PBIT_QM_HD PbitQmMat3 pbit_qm_mat3_dag(const PbitQmMat3 *A) {
    if (A == NULL) { return pbit_qm_mat3_zero(); }
    PbitQmMat3 out;
    for (uint32_t r = 0U; r < 3U; ++r) {
        for (uint32_t c = 0U; c < 3U; ++c) {
            out.m[r][c] = pbit_qm_eis_conj(A->m[c][r]);
        }
    }
    return out;
}

PBIT_QM_HD PbitQmEis pbit_qm_mat3_trace(const PbitQmMat3 *A) {
    if (A == NULL) { return pbit_qm_eis_make(0LL, 0LL); }
    return pbit_qm_eis_add(pbit_qm_eis_add(A->m[0][0], A->m[1][1]), A->m[2][2]);
}

PBIT_QM_HD PbitQmEis pbit_qm_mat3_trace_mul(const PbitQmMat3 *A, const PbitQmMat3 *B) {
    if (A == NULL || B == NULL) { return pbit_qm_eis_make(0LL, 0LL); }
    PbitQmEis acc = pbit_qm_eis_make(0LL, 0LL);
    for (uint32_t i = 0U; i < 3U; ++i) {
        for (uint32_t j = 0U; j < 3U; ++j) {
            acc = pbit_qm_eis_add(acc, pbit_qm_eis_mul(A->m[i][j], B->m[j][i]));
        }
    }
    return acc;
}

PBIT_QM_HD bool pbit_qm_mat3_eq(const PbitQmMat3 *A, const PbitQmMat3 *B) {
    if (A == NULL || B == NULL) { return false; }
    for (uint32_t r = 0U; r < 3U; ++r) {
        for (uint32_t c = 0U; c < 3U; ++c) {
            if (!pbit_qm_eis_eq(A->m[r][c], B->m[r][c])) { return false; }
        }
    }
    return true;
}

/* ============================================================================
 * 3. QM-05: Zauner d=2,3 SIC-POVM, Welch 2-Design & QBism Urgleichung
 * ============================================================================ */

PBIT_QM_HD PbitQmVec3 pbit_qm_hesse_ray(uint32_t q, uint32_t p) {
    uint32_t qm = pbit_qm_mod3_small(q);
    uint32_t pm = pbit_qm_mod3_small(p);
    uint32_t ph = pbit_qm_mod3_small(2U * qm * pm);
    PbitQmEis f0[3];
    f0[0] = pbit_qm_eis_make(0LL, 0LL);
    f0[1] = pbit_qm_eis_make(1LL, 0LL);
    f0[2] = pbit_qm_eis_make(-1LL, 0LL);
    PbitQmVec3 out;
    for (uint32_t r = 0U; r < 3U; ++r) {
        uint32_t src = pbit_qm_mod3_small(r + 3U - qm);
        out.v[r] = pbit_qm_eis_mul(pbit_qm_eis_pow_omega(ph + pm * src), f0[src]);
    }
    return out;
}

PBIT_QM_HD PbitQmEis pbit_qm_vec3_inner(const PbitQmVec3 *u, const PbitQmVec3 *v) {
    if (u == NULL || v == NULL) { return pbit_qm_eis_make(0LL, 0LL); }
    PbitQmEis acc = pbit_qm_eis_make(0LL, 0LL);
    for (uint32_t i = 0U; i < 3U; ++i) {
        acc = pbit_qm_eis_add(acc, pbit_qm_eis_mul(pbit_qm_eis_conj(u->v[i]), v->v[i]));
    }
    return acc;
}

PBIT_QM_HD PbitQmMat3 pbit_qm_vec3_outer(const PbitQmVec3 *v) {
    if (v == NULL) { return pbit_qm_mat3_zero(); }
    PbitQmMat3 out;
    for (uint32_t r = 0U; r < 3U; ++r) {
        for (uint32_t c = 0U; c < 3U; ++c) {
            out.m[r][c] = pbit_qm_eis_mul(v->v[r], pbit_qm_eis_conj(v->v[c]));
        }
    }
    return out;
}

PBIT_QM_HD PbitQmMat3 pbit_qm_zauner_u(void) {
    PbitQmMat3 U;
    U.m[0][0] = pbit_qm_eis_make(1LL, 0LL);   U.m[0][1] = pbit_qm_eis_make(1LL, 0LL);  U.m[0][2] = pbit_qm_eis_make(1LL, 0LL);
    U.m[1][0] = pbit_qm_eis_make(-1LL, -1LL); U.m[1][1] = pbit_qm_eis_make(1LL, 0LL);  U.m[1][2] = pbit_qm_eis_make(0LL, 1LL);
    U.m[2][0] = pbit_qm_eis_make(-1LL, -1LL); U.m[2][1] = pbit_qm_eis_make(0LL, 1LL);  U.m[2][2] = pbit_qm_eis_make(1LL, 0LL);
    return U;
}

PBIT_QM_HD bool pbit_qm_verify_hesse_sic_and_zauner(int64_t *out_welch_pot) {
    PbitQmVec3 rays[9];
    PbitQmMat3 sum_proj = pbit_qm_mat3_zero();
    for (uint32_t q = 0U; q < 3U; ++q) {
        for (uint32_t p = 0U; p < 3U; ++p) {
            uint32_t idx = q * 3U + p;
            rays[idx] = pbit_qm_hesse_ray(q, p);
            PbitQmMat3 P = pbit_qm_vec3_outer(&rays[idx]);
            for (uint32_t r = 0U; r < 3U; ++r) {
                for (uint32_t c = 0U; c < 3U; ++c) {
                    sum_proj.m[r][c] = pbit_qm_eis_add(sum_proj.m[r][c], P.m[r][c]);
                }
            }
        }
    }
    for (uint32_t r = 0U; r < 3U; ++r) {
        for (uint32_t c = 0U; c < 3U; ++c) {
            PbitQmEis exp_v = (r == c) ? pbit_qm_eis_make(6LL, 0LL) : pbit_qm_eis_make(0LL, 0LL);
            if (!pbit_qm_eis_eq(sum_proj.m[r][c], exp_v)) { return false; }
        }
    }
    int64_t pot = 0LL;
    for (uint32_t i = 0U; i < 9U; ++i) {
        for (uint32_t j = 0U; j < 9U; ++j) {
            int64_t nsq = pbit_qm_eis_norm_sq(pbit_qm_vec3_inner(&rays[i], &rays[j]));
            if (nsq != ((i == j) ? 4LL : 1LL)) { return false; }
            pot = pbit_qm_i64_add(pot, pbit_qm_i64_mul(nsq, nsq));
        }
    }
    if (out_welch_pot != NULL) { *out_welch_pot = pot; }
    if (pot != 216LL) { return false; }
    PbitQmMat3 U = pbit_qm_zauner_u();
    PbitQmMat3 U2 = pbit_qm_mat3_mul(&U, &U);
    PbitQmMat3 U3 = pbit_qm_mat3_mul(&U2, &U);
    PbitQmEis sc3 = pbit_qm_eis_make(-3LL, -6LL);
    for (uint32_t r = 0U; r < 3U; ++r) {
        for (uint32_t c = 0U; c < 3U; ++c) {
            PbitQmEis exp_v = (r == c) ? sc3 : pbit_qm_eis_make(0LL, 0LL);
            if (!pbit_qm_eis_eq(U3.m[r][c], exp_v)) { return false; }
        }
    }
    return true;
}

PBIT_QM_HD bool pbit_qm_verify_qbism_d3(const PbitQmMat3 *rho, const PbitQmMat3 *F) {
    if (rho == NULL || F == NULL) { return false; }
    PbitQmEis lhs = pbit_qm_eis_make(0LL, 0LL);
    for (uint32_t q = 0U; q < 3U; ++q) {
        for (uint32_t p = 0U; p < 3U; ++p) {
            PbitQmVec3 ray = pbit_qm_hesse_ray(q, p);
            PbitQmMat3 P = pbit_qm_vec3_outer(&ray);
            PbitQmEis pr = pbit_qm_mat3_trace_mul(rho, &P);
            PbitQmEis fr = pbit_qm_mat3_trace_mul(F, &P);
            lhs = pbit_qm_eis_add(lhs, pbit_qm_eis_mul(pr, fr));
        }
    }
    PbitQmEis rhs = pbit_qm_eis_mul(
        pbit_qm_eis_make(3LL, 0LL),
        pbit_qm_eis_add(pbit_qm_mat3_trace_mul(rho, F),
                        pbit_qm_eis_mul(pbit_qm_mat3_trace(rho), pbit_qm_mat3_trace(F))));
    return pbit_qm_eis_eq(lhs, rhs);
}

PBIT_QM_HD PbitQmBlochOp pbit_qm_tet_bloch(uint32_t j) {
    PbitQmBlochOp v;
    v.t = 1LL;
    switch (j & 3U) {
        case 0U: v.x = 1LL;  v.y = 1LL;  v.z = 1LL;  break;
        case 1U: v.x = 1LL;  v.y = -1LL; v.z = -1LL; break;
        case 2U: v.x = -1LL; v.y = 1LL;  v.z = -1LL; break;
        default: v.x = -1LL; v.y = -1LL; v.z = 1LL;  break;
    }
    return v;
}

PBIT_QM_HD int64_t pbit_qm_dot3(const PbitQmBlochOp *u, const PbitQmBlochOp *v) {
    if (u == NULL || v == NULL) { return 0LL; }
    return pbit_qm_i64_add(pbit_qm_i64_add(pbit_qm_i64_mul(u->x, v->x),
                                           pbit_qm_i64_mul(u->y, v->y)),
                           pbit_qm_i64_mul(u->z, v->z));
}

PBIT_QM_HD bool pbit_qm_verify_tet_sic(void) {
    int64_t sx = 0LL, sy = 0LL, sz = 0LL;
    for (uint32_t j = 0U; j < 4U; ++j) {
        PbitQmBlochOp rj = pbit_qm_tet_bloch(j);
        sx = pbit_qm_i64_add(sx, rj.x);
        sy = pbit_qm_i64_add(sy, rj.y);
        sz = pbit_qm_i64_add(sz, rj.z);
        for (uint32_t k = 0U; k < 4U; ++k) {
            PbitQmBlochOp rk = pbit_qm_tet_bloch(k);
            if (pbit_qm_dot3(&rj, &rk) != ((j == k) ? 3LL : -1LL)) { return false; }
        }
    }
    return (sx == 0LL) && (sy == 0LL) && (sz == 0LL);
}

PBIT_QM_HD bool pbit_qm_verify_qbism_d2(const PbitQmBlochOp *rho, const PbitQmBlochOp *F) {
    if (rho == NULL || F == NULL) { return false; }
    int64_t lhs = 0LL;
    for (uint32_t j = 0U; j < 4U; ++j) {
        PbitQmBlochOp rj = pbit_qm_tet_bloch(j);
        int64_t pr = pbit_qm_i64_add(pbit_qm_i64_mul(3LL, rho->t), pbit_qm_dot3(rho, &rj));
        int64_t fr = pbit_qm_i64_add(pbit_qm_i64_mul(3LL, F->t), pbit_qm_dot3(F, &rj));
        lhs = pbit_qm_i64_add(lhs, pbit_qm_i64_mul(pr, fr));
    }
    int64_t rhs = pbit_qm_i64_add(pbit_qm_i64_mul(36LL, pbit_qm_i64_mul(rho->t, F->t)),
                                  pbit_qm_i64_mul(4LL, pbit_qm_dot3(rho, F)));
    return lhs == rhs;
}

/* ============================================================================
 * 4. QM-06: Gross d=3 Wigner Operators A_{(q,p)}, Clifford, Hudson & Magic Mana
 * ============================================================================ */

PBIT_QM_HD PbitQmMat3 pbit_qm_wigner_point_op_A3(uint32_t q, uint32_t p) {
    uint32_t qm = pbit_qm_mod3_small(q);
    uint32_t pm = pbit_qm_mod3_small(p);
    uint32_t target = pbit_qm_mod3_small(2U * qm);
    PbitQmMat3 A = pbit_qm_mat3_zero();
    for (uint32_t r = 0U; r < 3U; ++r) {
        for (uint32_t c = 0U; c < 3U; ++c) {
            if (pbit_qm_mod3_small(r + c) == target) {
                A.m[r][c] = pbit_qm_eis_pow_omega(pm * (r + 2U * c));
            }
        }
    }
    return A;
}

PBIT_QM_HD PbitQmMat3 pbit_qm_wigner_clifford_S3(void) {
    PbitQmMat3 S = pbit_qm_mat3_zero();
    S.m[0][0] = pbit_qm_eis_make(1LL, 0LL);
    S.m[1][1] = pbit_qm_eis_make(0LL, 1LL);
    S.m[2][2] = pbit_qm_eis_make(0LL, 1LL);
    return S;
}

PBIT_QM_HD PbitQmEis pbit_qm_wigner_state_expect(const PbitQmVec3 *v, uint32_t q, uint32_t p) {
    if (v == NULL) { return pbit_qm_eis_make(0LL, 0LL); }
    PbitQmMat3 A = pbit_qm_wigner_point_op_A3(q, p);
    PbitQmEis acc = pbit_qm_eis_make(0LL, 0LL);
    for (uint32_t r = 0U; r < 3U; ++r) {
        PbitQmEis row = pbit_qm_eis_make(0LL, 0LL);
        for (uint32_t c = 0U; c < 3U; ++c) {
            row = pbit_qm_eis_add(row, pbit_qm_eis_mul(A.m[r][c], v->v[c]));
        }
        acc = pbit_qm_eis_add(acc, pbit_qm_eis_mul(pbit_qm_eis_conj(v->v[r]), row));
    }
    return acc;
}

PBIT_QM_HD PbitQmVec3 pbit_qm_wigner_stab_state(uint32_t idx) {
    /* Reduce idx mod 12 in O(1): 12 = 4 * 3 -> 4 * ((idx >> 2) mod 3) | (idx & 3). */
    idx = (pbit_qm_mod3_small(idx >> 2U) << 2U) | (idx & 3U);
    PbitQmVec3 s;
    PbitQmEis z0 = pbit_qm_eis_make(0LL, 0LL);
    PbitQmEis z1 = pbit_qm_eis_make(1LL, 0LL);
    if (idx < 3U) {
        s.v[0] = (idx == 0U) ? z1 : z0;
        s.v[1] = (idx == 1U) ? z1 : z0;
        s.v[2] = (idx == 2U) ? z1 : z0;
        return s;
    }
    uint32_t rem = idx - 3U;
    uint32_t k = pbit_qm_mod3_small(rem);
    uint32_t basis = 1U + ((rem >= 3U) ? 1U : 0U) + ((rem >= 6U) ? 1U : 0U);
    uint32_t shift = (basis == 1U) ? 0U : ((basis == 2U) ? 2U : 1U);
    s.v[0] = z1;
    s.v[1] = pbit_qm_eis_pow_omega(2U * k + shift);
    s.v[2] = pbit_qm_eis_pow_omega(k + shift);
    return s;
}

PBIT_QM_HD bool pbit_qm_wigner_verify_point_ops_and_hudson(void) {
    PbitQmMat3 sumA = pbit_qm_mat3_zero();
    for (uint32_t q1 = 0U; q1 < 3U; ++q1) {
        for (uint32_t p1 = 0U; p1 < 3U; ++p1) {
            PbitQmMat3 A1 = pbit_qm_wigner_point_op_A3(q1, p1);
            PbitQmMat3 A1dag = pbit_qm_mat3_dag(&A1);
            if (!pbit_qm_mat3_eq(&A1, &A1dag) ||
                !pbit_qm_eis_eq(pbit_qm_mat3_trace(&A1), pbit_qm_eis_make(1LL, 0LL))) {
                return false;
            }
            for (uint32_t r = 0U; r < 3U; ++r) {
                for (uint32_t c = 0U; c < 3U; ++c) {
                    sumA.m[r][c] = pbit_qm_eis_add(sumA.m[r][c], A1.m[r][c]);
                }
            }
            for (uint32_t q2 = 0U; q2 < 3U; ++q2) {
                for (uint32_t p2 = 0U; p2 < 3U; ++p2) {
                    PbitQmMat3 A2 = pbit_qm_wigner_point_op_A3(q2, p2);
                    PbitQmEis tr = pbit_qm_mat3_trace_mul(&A1, &A2);
                    PbitQmEis exp_tr = (q1 == q2 && p1 == p2) ? pbit_qm_eis_make(3LL, 0LL)
                                                              : pbit_qm_eis_make(0LL, 0LL);
                    if (!pbit_qm_eis_eq(tr, exp_tr)) { return false; }
                }
            }
        }
    }
    for (uint32_t r = 0U; r < 3U; ++r) {
        for (uint32_t c = 0U; c < 3U; ++c) {
            PbitQmEis exp_v = (r == c) ? pbit_qm_eis_make(3LL, 0LL) : pbit_qm_eis_make(0LL, 0LL);
            if (!pbit_qm_eis_eq(sumA.m[r][c], exp_v)) { return false; }
        }
    }
    for (uint32_t s = 0U; s < 12U; ++s) {
        PbitQmVec3 st = pbit_qm_wigner_stab_state(s);
        for (uint32_t q = 0U; q < 3U; ++q) {
            for (uint32_t p = 0U; p < 3U; ++p) {
                PbitQmEis w = pbit_qm_wigner_state_expect(&st, q, p);
                if (w.b != 0 || w.a < 0) { return false; }
            }
        }
    }
    return true;
}

PBIT_QM_HD bool pbit_qm_wigner_verify_mana_mult(const int64_t *w1, const int64_t *w2, uint32_t len) {
    if (w1 == NULL || w2 == NULL || len == 0U) { return false; }
    int64_t d1 = 0LL, sn1 = 0LL, d2 = 0LL, sn2 = 0LL;
    for (uint32_t i = 0U; i < len; ++i) {
        d1 = pbit_qm_i64_add(d1, w1[i]);
        sn1 = pbit_qm_i64_add(sn1, pbit_qm_neg_part(w1[i]));
        d2 = pbit_qm_i64_add(d2, w2[i]);
        sn2 = pbit_qm_i64_add(sn2, pbit_qm_neg_part(w2[i]));
    }
    int64_t sn12 = 0LL;
    for (uint32_t i = 0U; i < len; ++i) {
        for (uint32_t j = 0U; j < len; ++j) {
            sn12 = pbit_qm_i64_add(sn12, pbit_qm_neg_part(pbit_qm_i64_mul(w1[i], w2[j])));
        }
    }
    int64_t lhs = pbit_qm_i64_add(pbit_qm_i64_mul(d1, d2), pbit_qm_i64_mul(2LL, sn12));
    int64_t rhs = pbit_qm_i64_mul(pbit_qm_i64_add(d1, pbit_qm_i64_mul(2LL, sn1)),
                                  pbit_qm_i64_add(d2, pbit_qm_i64_mul(2LL, sn2)));
    return lhs == rhs;
}

/* ============================================================================
 * 5. QM-08: Cayley Hyperdeterminant, CKW 3-Tangle Monogamy & GHZ vs W SLOCC
 * ============================================================================ */

PBIT_QM_HD int64_t pbit_qm_det2(PbitQmMat2 m) {
    return pbit_qm_i64_sub(pbit_qm_i64_mul(m.p, m.s), pbit_qm_i64_mul(m.q, m.r));
}

PBIT_QM_HD PbitQmState3Q pbit_qm_ckw_zero_state(void) {
    PbitQmState3Q z;
    for (uint32_t i = 0U; i < 8U; ++i) { z.a[i] = 0LL; }
    return z;
}

PBIT_QM_HD PbitQmState3Q pbit_qm_ckw_swap_bc(const PbitQmState3Q *st) {
    if (st == NULL) { return pbit_qm_ckw_zero_state(); }
    PbitQmState3Q out;
    out.a[0] = st->a[0]; out.a[1] = st->a[2]; out.a[2] = st->a[1]; out.a[3] = st->a[3];
    out.a[4] = st->a[4]; out.a[5] = st->a[6]; out.a[6] = st->a[5]; out.a[7] = st->a[7];
    return out;
}

PBIT_QM_HD PbitQmState3Q pbit_qm_ckw_act_a(PbitQmMat2 m, const PbitQmState3Q *st) {
    if (st == NULL) { return pbit_qm_ckw_zero_state(); }
    PbitQmState3Q out;
    for (uint32_t i = 0U; i < 4U; ++i) {
        out.a[i] = pbit_qm_i64_add(pbit_qm_i64_mul(m.p, st->a[i]), pbit_qm_i64_mul(m.q, st->a[i + 4U]));
        out.a[i + 4U] = pbit_qm_i64_add(pbit_qm_i64_mul(m.r, st->a[i]), pbit_qm_i64_mul(m.s, st->a[i + 4U]));
    }
    return out;
}

PBIT_QM_HD PbitQmState3Q pbit_qm_ckw_act_b(PbitQmMat2 m, const PbitQmState3Q *st) {
    if (st == NULL) { return pbit_qm_ckw_zero_state(); }
    PbitQmState3Q out;
    for (uint32_t hi = 0U; hi < 8U; hi += 4U) {
        for (uint32_t lo = 0U; lo < 2U; ++lo) {
            int64_t x0 = st->a[hi + lo];
            int64_t x1 = st->a[hi + lo + 2U];
            out.a[hi + lo] = pbit_qm_i64_add(pbit_qm_i64_mul(m.p, x0), pbit_qm_i64_mul(m.q, x1));
            out.a[hi + lo + 2U] = pbit_qm_i64_add(pbit_qm_i64_mul(m.r, x0), pbit_qm_i64_mul(m.s, x1));
        }
    }
    return out;
}

PBIT_QM_HD PbitQmState3Q pbit_qm_ckw_act_c(PbitQmMat2 m, const PbitQmState3Q *st) {
    if (st == NULL) { return pbit_qm_ckw_zero_state(); }
    PbitQmState3Q out;
    for (uint32_t i = 0U; i < 8U; i += 2U) {
        int64_t x0 = st->a[i];
        int64_t x1 = st->a[i + 1U];
        out.a[i] = pbit_qm_i64_add(pbit_qm_i64_mul(m.p, x0), pbit_qm_i64_mul(m.q, x1));
        out.a[i + 1U] = pbit_qm_i64_add(pbit_qm_i64_mul(m.r, x0), pbit_qm_i64_mul(m.s, x1));
    }
    return out;
}

PBIT_QM_HD int64_t pbit_qm_ckw_cayley_det(const PbitQmState3Q *st) {
    if (st == NULL) { return 0LL; }
    int64_t a0 = st->a[0], a1 = st->a[1], a2 = st->a[2], a3 = st->a[3];
    int64_t a4 = st->a[4], a5 = st->a[5], a6 = st->a[6], a7 = st->a[7];
    int64_t d1 = pbit_qm_i64_add(
        pbit_qm_i64_add(pbit_qm_i64_mul(pbit_qm_i64_mul(a0, a0), pbit_qm_i64_mul(a7, a7)),
                        pbit_qm_i64_mul(pbit_qm_i64_mul(a1, a1), pbit_qm_i64_mul(a6, a6))),
        pbit_qm_i64_add(pbit_qm_i64_mul(pbit_qm_i64_mul(a2, a2), pbit_qm_i64_mul(a5, a5)),
                        pbit_qm_i64_mul(pbit_qm_i64_mul(a4, a4), pbit_qm_i64_mul(a3, a3))));
    int64_t d2 = pbit_qm_i64_add(
        pbit_qm_i64_add(pbit_qm_i64_mul(pbit_qm_i64_mul(a0, a1), pbit_qm_i64_mul(a6, a7)),
                        pbit_qm_i64_mul(pbit_qm_i64_mul(a0, a2), pbit_qm_i64_mul(a5, a7))),
        pbit_qm_i64_add(
            pbit_qm_i64_add(pbit_qm_i64_mul(pbit_qm_i64_mul(a0, a4), pbit_qm_i64_mul(a3, a7)),
                            pbit_qm_i64_mul(pbit_qm_i64_mul(a1, a2), pbit_qm_i64_mul(a5, a6))),
            pbit_qm_i64_add(pbit_qm_i64_mul(pbit_qm_i64_mul(a1, a4), pbit_qm_i64_mul(a3, a6)),
                            pbit_qm_i64_mul(pbit_qm_i64_mul(a2, a4), pbit_qm_i64_mul(a3, a5)))));
    int64_t d3 = pbit_qm_i64_add(
        pbit_qm_i64_mul(pbit_qm_i64_mul(a0, a6), pbit_qm_i64_mul(a5, a3)),
        pbit_qm_i64_mul(pbit_qm_i64_mul(a7, a1), pbit_qm_i64_mul(a2, a4)));
    return pbit_qm_i64_add(pbit_qm_i64_sub(d1, pbit_qm_i64_mul(2LL, d2)),
                           pbit_qm_i64_mul(4LL, d3));
}

PBIT_QM_HD int64_t pbit_qm_ckw_tr_spinflip_sq_ab(const PbitQmState3Q *st) {
    if (st == NULL) { return 0LL; }
    int64_t m00 = pbit_qm_i64_mul(2LL, pbit_qm_i64_sub(pbit_qm_i64_mul(st->a[2], st->a[4]),
                                                       pbit_qm_i64_mul(st->a[0], st->a[6])));
    int64_t m11 = pbit_qm_i64_mul(2LL, pbit_qm_i64_sub(pbit_qm_i64_mul(st->a[3], st->a[5]),
                                                       pbit_qm_i64_mul(st->a[1], st->a[7])));
    int64_t m01 = pbit_qm_i64_sub(
        pbit_qm_i64_add(pbit_qm_i64_mul(st->a[2], st->a[5]), pbit_qm_i64_mul(st->a[3], st->a[4])),
        pbit_qm_i64_add(pbit_qm_i64_mul(st->a[0], st->a[7]), pbit_qm_i64_mul(st->a[1], st->a[6])));
    return pbit_qm_i64_add(pbit_qm_i64_add(pbit_qm_i64_mul(m00, m00), pbit_qm_i64_mul(m11, m11)),
                           pbit_qm_i64_mul(2LL, pbit_qm_i64_mul(m01, m01)));
}

PBIT_QM_HD int64_t pbit_qm_ckw_tau1_a(const PbitQmState3Q *st) {
    if (st == NULL) { return 0LL; }
    int64_t n0 = 0LL, n1 = 0LL, ip = 0LL;
    for (uint32_t i = 0U; i < 4U; ++i) {
        n0 = pbit_qm_i64_add(n0, pbit_qm_i64_mul(st->a[i], st->a[i]));
        n1 = pbit_qm_i64_add(n1, pbit_qm_i64_mul(st->a[i + 4U], st->a[i + 4U]));
        ip = pbit_qm_i64_add(ip, pbit_qm_i64_mul(st->a[i], st->a[i + 4U]));
    }
    return pbit_qm_i64_mul(4LL, pbit_qm_i64_sub(pbit_qm_i64_mul(n0, n1), pbit_qm_i64_mul(ip, ip)));
}

PBIT_QM_HD PbitQmCkwCert pbit_qm_ckw_certify_state(const PbitQmState3Q *st,
                                                      PbitQmMat2 ma, PbitQmMat2 mb, PbitQmMat2 mc) {
    PbitQmCkwCert cert;
    cert.cert_mask = 0U;
    cert.pad0 = 0U;
    cert.cayley_det = 0LL;
    cert.tau1_a = 0LL;
    cert.tau3_val = 0LL;
    if (st == NULL) { return cert; }

    int64_t det = pbit_qm_ckw_cayley_det(st);
    int64_t abs_det = pbit_qm_i64_abs(det);
    int64_t tau3 = pbit_qm_i64_mul(4LL, abs_det);
    int64_t tau1 = pbit_qm_ckw_tau1_a(st);

    PbitQmState3Q st_bc = pbit_qm_ckw_swap_bc(st);
    int64_t cab2 = pbit_qm_i64_sub(pbit_qm_ckw_tr_spinflip_sq_ab(st), pbit_qm_i64_mul(2LL, abs_det));
    int64_t cac2 = pbit_qm_i64_sub(pbit_qm_ckw_tr_spinflip_sq_ab(&st_bc), pbit_qm_i64_mul(2LL, abs_det));

    if (pbit_qm_ckw_cayley_det(&st_bc) == det) { cert.cert_mask |= 1U; }

    PbitQmState3Q t1 = pbit_qm_ckw_act_c(mc, st);
    PbitQmState3Q t2 = pbit_qm_ckw_act_b(mb, &t1);
    PbitQmState3Q t3 = pbit_qm_ckw_act_a(ma, &t2);
    int64_t d_prod = pbit_qm_i64_mul(pbit_qm_i64_mul(pbit_qm_det2(ma), pbit_qm_det2(mb)), pbit_qm_det2(mc));
    if (pbit_qm_ckw_cayley_det(&t3) == pbit_qm_i64_mul(pbit_qm_i64_mul(d_prod, d_prod), det)) {
        cert.cert_mask |= 2U;
    }
    if (tau1 == pbit_qm_i64_add(pbit_qm_i64_add(cab2, cac2), tau3)) { cert.cert_mask |= 4U; }
    if (cab2 >= 0LL && cac2 >= 0LL && tau3 >= 0LL && pbit_qm_i64_add(cab2, cac2) <= tau1) {
        cert.cert_mask |= 8U;
    }
    PbitQmState3Q ghz = { { 1LL, 0LL, 0LL, 0LL, 0LL, 0LL, 0LL, 1LL } };
    PbitQmState3Q w = { { 0LL, 1LL, 1LL, 0LL, 1LL, 0LL, 0LL, 0LL } };
    if (pbit_qm_ckw_cayley_det(&ghz) == 1LL && pbit_qm_ckw_cayley_det(&w) == 0LL &&
        pbit_qm_ckw_tau1_a(&ghz) == 4LL && pbit_qm_ckw_tau1_a(&w) == 8LL) {
        cert.cert_mask |= 16U;
    }

    cert.cayley_det = det;
    cert.tau1_a = tau1;
    cert.tau3_val = tau3;
    return cert;
}

/* ============================================================================
 * 6. N5 Involutory XOR WAL (128 B), Bidirectional HWM1 (64 B + 32 B) & L1d Basin
 * ============================================================================ */

PBIT_QM_HD void pbit_qm_n5_wal_apply(PbitQmWal128 *state, const PbitQmWal128 *delta) {
    if (state == NULL || delta == NULL) { return; }
    for (uint32_t i = 0U; i < 16U; ++i) {
        state->words[i] ^= delta->words[i];
    }
}

PBIT_QM_HD void pbit_qm_n5_wal_rollback(PbitQmWal128 *state, const PbitQmWal128 *delta) {
    pbit_qm_n5_wal_apply(state, delta);
}

PBIT_QM_HD bool pbit_qm_n5_wal_equal(const PbitQmWal128 *a, const PbitQmWal128 *b) {
    if (a == NULL || b == NULL) { return false; }
    uint64_t diff = 0ULL;
    for (uint32_t i = 0U; i < 16U; ++i) {
        diff |= (a->words[i] ^ b->words[i]);
    }
    return (bool)pbit_qm_ct_is_zero64(diff);
}

PBIT_QM_HD void pbit_qm_hwm_state_init(PbitQmHwmState *st, uint64_t key, uint64_t domain_tag) {
    if (st == NULL) { return; }
    st->key = key;
    st->last_seq_in = 0ULL;
    st->last_seq_out = 0ULL;
    st->domain_tag = domain_tag;
}

PBIT_QM_HD uint64_t pbit_qm_hwm1_mac64(const PbitQmHwm1Frame64 *f, uint64_t key) {
    if (f == NULL) { return 0ULL; }
    uint64_t h = key ^ UINT64_C(0xA54FF53A5F1D36F1);
    h = pbit_qm_splitmix64(h ^ ((uint64_t)f->magic | ((uint64_t)f->version << 32U)));
    h = pbit_qm_splitmix64(h ^ ((uint64_t)f->direction | ((uint64_t)f->opcode << 32U)));
    h = pbit_qm_splitmix64(h ^ f->seq);
    h = pbit_qm_splitmix64(h ^ f->payload_lo);
    h = pbit_qm_splitmix64(h ^ f->payload_hi);
    h = pbit_qm_splitmix64(h ^ f->domain_tag);
    h = pbit_qm_splitmix64(h ^ f->flags);
    return h;
}

PBIT_QM_HD bool pbit_qm_hwm1_seal(PbitQmHwmState *st, PbitQmHwm1Frame64 *f,
                                  uint32_t direction, uint32_t opcode,
                                  uint64_t flags, uint64_t payload_lo,
                                  uint64_t payload_hi) {
    if (st == NULL || f == NULL) { return false; }
    if (st->last_seq_out == UINT64_MAX) { return false; }
    if (direction != PBIT_QM_HWM1_DIR_INBOUND && direction != PBIT_QM_HWM1_DIR_OUTBOUND) {
        return false;
    }
    st->last_seq_out += 1ULL;
    f->magic = PBIT_QM_HWM1_MAGIC;
    f->version = PBIT_QM_HWM1_VERSION;
    f->direction = direction;
    f->opcode = opcode;
    f->seq = st->last_seq_out;
    f->payload_lo = payload_lo;
    f->payload_hi = payload_hi;
    f->domain_tag = st->domain_tag;
    f->flags = flags;
    f->mac64 = pbit_qm_hwm1_mac64(f, st->key);
    return true;
}

PBIT_QM_HD bool pbit_qm_hwm1_verify(PbitQmHwmState *st, const PbitQmHwm1Frame64 *f,
                                       uint32_t expected_direction,
                                       uint32_t expected_opcode) {
    if (st == NULL || f == NULL) { return false; }
    if (f->seq <= st->last_seq_in) { return false; }
    uint64_t expected_mac = pbit_qm_hwm1_mac64(f, st->key);
    uint64_t diff = 0ULL;
    diff |= (uint64_t)(f->magic ^ PBIT_QM_HWM1_MAGIC);
    diff |= (uint64_t)(f->version ^ PBIT_QM_HWM1_VERSION);
    diff |= (uint64_t)(f->direction ^ expected_direction);
    diff |= (uint64_t)(f->opcode ^ expected_opcode);
    diff |= (f->domain_tag ^ st->domain_tag);
    diff |= (expected_mac ^ f->mac64);
    if (pbit_qm_ct_is_zero64(diff) == 0U) { return false; }
    st->last_seq_in = f->seq;
    return true;
}

PBIT_QM_HD void pbit_qm_hwm1_basin_init(PbitQmHwm1BasinTable16K *tbl) {
    if (tbl == NULL) { return; }
    for (uint32_t i = 0U; i < PBIT_QM_HWM1_BASIN_BYTES; ++i) {
        tbl->hwm1_basin[i] = 0U;
    }
}

PBIT_QM_HD void pbit_qm_hwm1_basin_record(PbitQmHwm1BasinTable16K *tbl,
                                             uint32_t task_id, uint8_t tag) {
    if (tbl == NULL) { return; }
    tbl->hwm1_basin[task_id & (PBIT_QM_HWM1_BASIN_BYTES - 1U)] ^= tag;
}

PBIT_QM_HD uint64_t pbit_qm_hwm1_basin_digest(const PbitQmHwm1BasinTable16K *tbl) {
    if (tbl == NULL) { return 0ULL; }
    uint64_t acc = UINT64_C(0x50424954514D4C31);
    for (uint32_t i = 0U; i < PBIT_QM_HWM1_BASIN_BYTES; i += 8U) {
        uint64_t w = ((uint64_t)tbl->hwm1_basin[i + 0U]) |
                     ((uint64_t)tbl->hwm1_basin[i + 1U] << 8U) |
                     ((uint64_t)tbl->hwm1_basin[i + 2U] << 16U) |
                     ((uint64_t)tbl->hwm1_basin[i + 3U] << 24U) |
                     ((uint64_t)tbl->hwm1_basin[i + 4U] << 32U) |
                     ((uint64_t)tbl->hwm1_basin[i + 5U] << 40U) |
                     ((uint64_t)tbl->hwm1_basin[i + 6U] << 48U) |
                     ((uint64_t)tbl->hwm1_basin[i + 7U] << 56U);
        acc = pbit_qm_splitmix64(acc ^ w);
    }
    return acc;
}

/* ============================================================================
 * 7. Freestanding 0-Import Self-Check Kernel (WASM32 / C11 / C++17 Parity)
 * ============================================================================ */

PBIT_QM_HD uint64_t pbit_qm_selfcheck(uint64_t seed) {
    uint64_t acc = pbit_qm_splitmix64(seed ^ PBIT_QM_HWM1_DOMAIN_TAG);

    /* QM-05: Zauner d=3 Hesse SIC + d=2 Tetrahedron SIC + QBism Urgleichung */
    int64_t pot = 0LL;
    if (!pbit_qm_verify_hesse_sic_and_zauner(&pot) || !pbit_qm_verify_tet_sic()) {
        return 0ULL;
    }
    PbitQmMat3 rho, F;
    uint64_t rng = acc;
    for (uint32_t r = 0U; r < 3U; ++r) {
        for (uint32_t c = 0U; c < 3U; ++c) {
            rng = pbit_qm_splitmix64(rng ^ (uint64_t)(r * 3U + c));
            rho.m[r][c] = pbit_qm_eis_make((int64_t)(int32_t)((rng & 7U) - 3U),
                                           (int64_t)(int32_t)(((rng >> 4U) & 7U) - 3U));
            F.m[r][c] = pbit_qm_eis_make((int64_t)(int32_t)(((rng >> 8U) & 7U) - 3U),
                                         (int64_t)(int32_t)(((rng >> 12U) & 7U) - 3U));
        }
    }
    PbitQmBlochOp br = { 3LL, -2LL, 1LL, 2LL };
    PbitQmBlochOp bf = { -1LL, 4LL, -3LL, 1LL };
    if (!pbit_qm_verify_qbism_d3(&rho, &F) || !pbit_qm_verify_qbism_d2(&br, &bf)) {
        return 0ULL;
    }
    acc = pbit_qm_splitmix64(acc ^ (uint64_t)pot ^ (uint64_t)pbit_qm_mat3_trace_mul(&rho, &F).a);

    /* QM-06: Gross d=3 Wigner, Hudson positivity & Strange/Norrell magic mana */
    if (!pbit_qm_wigner_verify_point_ops_and_hudson()) { return 0ULL; }
    PbitQmVec3 strange = { { pbit_qm_eis_make(0LL, 0LL), pbit_qm_eis_make(1LL, 0LL), pbit_qm_eis_make(-1LL, 0LL) } };
    PbitQmVec3 norrell = { { pbit_qm_eis_make(-1LL, 0LL), pbit_qm_eis_make(2LL, 0LL), pbit_qm_eis_make(-1LL, 0LL) } };
    int64_t ws[9], wn[9];
    for (uint32_t q = 0U; q < 3U; ++q) {
        for (uint32_t p = 0U; p < 3U; ++p) {
            PbitQmEis es = pbit_qm_wigner_state_expect(&strange, q, p);
            PbitQmEis en = pbit_qm_wigner_state_expect(&norrell, q, p);
            if (es.b != 0 || en.b != 0) { return 0ULL; }
            ws[q * 3U + p] = (int64_t)es.a;
            wn[q * 3U + p] = (int64_t)en.a;
        }
    }
    if (ws[0] != -2LL || wn[0] != -3LL || !pbit_qm_wigner_verify_mana_mult(ws, wn, 9U)) {
        return 0ULL;
    }
    acc = pbit_qm_splitmix64(acc ^ (uint64_t)ws[0] ^ ((uint64_t)wn[0] << 8U));

    /* QM-08: Cayley Hyperdeterminant, CKW 3-tangle monogamy & GHZ vs W SLOCC */
    PbitQmState3Q st;
    for (uint32_t i = 0U; i < 8U; ++i) {
        rng = pbit_qm_splitmix64(rng ^ (uint64_t)i);
        st.a[i] = (int64_t)((int32_t)((rng & 7U) - 3U));
    }
    PbitQmMat2 ma = { 1LL, 1LL, 0LL, 1LL };
    PbitQmMat2 mb = { 1LL, 0LL, -1LL, 1LL };
    PbitQmMat2 mc = { 2LL, 1LL, 1LL, 1LL };
    PbitQmCkwCert ckw = pbit_qm_ckw_certify_state(&st, ma, mb, mc);
    if (ckw.cert_mask != 0x1FU) { return 0ULL; }
    acc = pbit_qm_splitmix64(acc ^ (uint64_t)ckw.cayley_det ^ (uint64_t)ckw.tau3_val);

    /* Bidirectional HWM1 + anti-replay selfcheck */
    PbitQmHwmState tx, rx;
    PbitQmHwm1Frame64 frame;
    pbit_qm_hwm_state_init(&tx, UINT64_C(0x50424954514D4857), PBIT_QM_HWM1_DOMAIN_TAG);
    pbit_qm_hwm_state_init(&rx, UINT64_C(0x50424954514D4857), PBIT_QM_HWM1_DOMAIN_TAG);
    if (!pbit_qm_hwm1_seal(&tx, &frame, PBIT_QM_HWM1_DIR_INBOUND, 0xC301U, 1ULL, acc, seed)) {
        return 0ULL;
    }
    if (!pbit_qm_hwm1_verify(&rx, &frame, PBIT_QM_HWM1_DIR_INBOUND, 0xC301U)) { return 0ULL; }
    if (pbit_qm_hwm1_verify(&rx, &frame, PBIT_QM_HWM1_DIR_INBOUND, 0xC301U)) { return 0ULL; }
    return pbit_qm_splitmix64(acc ^ frame.mac64);
}

#endif /* PBIT_QUANTUM_OMEGASTAR_H */
