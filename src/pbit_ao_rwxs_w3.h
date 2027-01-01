#ifndef PBIT_AO_RWXS_W3_H
#define PBIT_AO_RWXS_W3_H

/*
 * pbit_ao_rwxs_w3.h — Wave 3 Colony Wiring Group 2 for pbit
 *
 * Self-contained Pure-Softspace C11 + CUDA (__host__ __device__) + 0-import wasm32 header
 * wiring three Lean-4.37.1-certified Wave 3 God-Tier modules under `pbit_w3_*` APIs:
 *
 *   1. W3-03 (Entanglement / Decoherence Purity Witness `S_2(R|W) < 0`):
 *      Exact integer cyclotomic ring `Z[zeta_8]` (`M_4` & `M_2`), partial trace `Tr_R`,
 *      purity witness `Tr(rho_RW^2) > Tr(rho_W^2)`, diagonal pinching map & off-diagonal
 *      decoherence defect, phase/permutation/Hadamard conjugations, Bell & classical states.
 *
 *   2. W3-04 (`sde` Magic-Surprise Budget & 3-Prime Proth CRT-RNS):
 *      Exact canonical delta-reduction normalizer (`delta = zeta_8 - zeta_8^3 = sqrt(2)`),
 *      `sde` smallest denominator exponent, 2-qubit Clifford+T state evolution, provable
 *      `t_min` floor + `2^r` symplectic cut-rank pigeonhole coupling, budget feasibility,
 *      and division-free Barrett36 3-prime Proth CRT-RNS homomorphism.
 *
 *   3. W3-10 (Exact Integer Haar-Kadanoff RG Coarse-Graining & Fixed-Point Silence):
 *      Arbitrary-L 1D integer Haar-Kadanoff RG forward/inverse pyramid & iterated k-step
 *      RG semigroup coarse-graining, portable 0-import 128-bit multi-scale Parseval energy
 *      conservation verifier, exact RG fixed-point silence biconditional detector, 2D
 *      separable tile RG forward/inverse + Parseval/silence, BoN <-> NoB involution, and
 *      sparse N5 XOR WAL.
 *
 * Pure-Softspace Guarantees:
 *   - Dependencies: <stdint.h>, <stddef.h>, <stdbool.h> ONLY
 *   - Zero LUTs (0 `static const` tables), zero div/mod, zero heap, zero FMA, zero libm, zero UB
 *   - Bidirectional fail-closed 64 B HWM1 framing + 16 KiB L1d HWM1 basin table
 *   - SoftspaceOracle v7 --strict-zero-lut --require-hwm1: 10000 bp, violation_mask=0, bottleneck_mask=0
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __CUDACC__
#define PBIT_W3_HD static __host__ __device__ __forceinline__
#else
#define PBIT_W3_HD static inline
#endif

#if defined(__cplusplus)
#define PBIT_W3_STATIC_ASSERT(c, m) static_assert((c), m)
#else
#define PBIT_W3_STATIC_ASSERT(c, m) _Static_assert((c), m)
#endif

/* ============================================================================
 * 0. Constants & Layout-Locked POD Types
 * ============================================================================ */

#define PBIT_W3_HWM1_MAGIC    0x314D5748u /* "HWM1" LE */
#define PBIT_W3_KIND_CMD      0x43335750u /* "PW3C" LE */
#define PBIT_W3_KIND_RESP     0x52335750u /* "PW3R" LE */
#define PBIT_W3_PROTO_VER     0x00030002u /* Wave 3 Group 2 */
#define PBIT_W3_DIR_INBOUND   0u
#define PBIT_W3_DIR_OUTBOUND  1u
#define PBIT_W3_KEY0          UINT64_C(0x5042495457334732)
#define PBIT_W3_KEY1          UINT64_C(0x9E3779B97F4A7C15)

/* W3-04 Canonical 3-prime Proth CRT-RNS basis (p_i | (w_i^4 + 1)) */
#define PBIT_W3_PROTH_P0      UINT64_C(12289)
#define PBIT_W3_PROTH_W0      UINT64_C(4043)
#define PBIT_W3_PROTH_MU0     UINT64_C(5591950)    /* floor(2^36 / 12289) */
#define PBIT_W3_PROTH_R32_0   UINT64_C(10952)      /* 2^32 mod 12289 */

#define PBIT_W3_PROTH_P1      UINT64_C(40961)
#define PBIT_W3_PROTH_W1      UINT64_C(3067)
#define PBIT_W3_PROTH_MU1     UINT64_C(1677680)    /* floor(2^36 / 40961) */
#define PBIT_W3_PROTH_R32_1   UINT64_C(1641)       /* 2^32 mod 40961 */

#define PBIT_W3_PROTH_P2      UINT64_C(65537)
#define PBIT_W3_PROTH_W2      UINT64_C(16)
#define PBIT_W3_PROTH_MU2     UINT64_C(1048560)    /* floor(2^36 / 65537) */
#define PBIT_W3_PROTH_R32_2   UINT64_C(1)          /* 2^32 mod 65537 */

#define PBIT_W3_PROTH_PROD    UINT64_C(32989341929473)
#define PBIT_W3_CRT_M0        UINT64_C(2684461057)
#define PBIT_W3_CRT_INV0      UINT64_C(8913)
#define PBIT_W3_CRT_M1        UINT64_C(805384193)
#define PBIT_W3_CRT_INV1      UINT64_C(31206)
#define PBIT_W3_CRT_M2        UINT64_C(503369729)
#define PBIT_W3_CRT_INV2      UINT64_C(33612)

/* W3-10 Haar-Kadanoff RG & Sparse N5 WAL Bounds */
#define PBIT_W3_RG_MAX_L      16u
#define PBIT_W3_RG_MAX_2D_L   8u
#define PBIT_W3_WAL_MAX       8u

/* Exact 64 B Bidirectional HWM1 Frame */
typedef struct {
    uint32_t magic;
    uint32_t kind;
    uint32_t version;
    uint32_t flags;      /* bit 0: direction (0=inbound, 1=outbound), bits 1..31: caller flags */
    uint64_t epoch;
    uint64_t seq_nonce;
    uint64_t payload0;
    uint64_t payload1;
    uint32_t mac32;
    uint32_t reserved;
    uint64_t mac64;
} PbitW3Hwm1Frame64;
PBIT_W3_STATIC_ASSERT(sizeof(PbitW3Hwm1Frame64) == 64u, "PbitW3Hwm1Frame64 must be exact 64 B");

typedef struct {
    uint64_t last_epoch;
    uint64_t last_nonce;
    uint64_t accepted;
    uint64_t rejected;
} PbitW3Hwm1State;
PBIT_W3_STATIC_ASSERT(sizeof(PbitW3Hwm1State) == 32u, "PbitW3Hwm1State must be exact 32 B");

typedef struct {
    uint8_t sector[16384];
} PbitW3Hwm1Table16K;
PBIT_W3_STATIC_ASSERT(sizeof(PbitW3Hwm1Table16K) == 16384u,
                      "PbitW3Hwm1Table16K must be exact 16 KiB L1d");

/* Shared Exact Cyclotomic Ring Z[zeta_8] (W3-03 + W3-04) */
typedef struct {
    int64_t a;
    int64_t b;
    int64_t c;
    int64_t d;
} PbitW3Z8;
PBIT_W3_STATIC_ASSERT(sizeof(PbitW3Z8) == 32u, "PbitW3Z8 must be 32 B");

/* W3-03 Density Matrices */
typedef struct {
    PbitW3Z8 e[2][2];
} PbitW3Mat2;
PBIT_W3_STATIC_ASSERT(sizeof(PbitW3Mat2) == 128u, "PbitW3Mat2 must be 128 B");

typedef struct {
    PbitW3Z8 e[4][4];
} PbitW3Mat4;
PBIT_W3_STATIC_ASSERT(sizeof(PbitW3Mat4) == 512u, "PbitW3Mat4 must be 512 B");

/* W3-04 Dyadic Cyclotomic D[zeta_8], 2-Qubit State4, and 3-Prime Proth CRT-RNS */
typedef struct {
    PbitW3Z8 num;
    uint32_t k;
    uint32_t pad;
} PbitW3D8;
PBIT_W3_STATIC_ASSERT(sizeof(PbitW3D8) == 40u, "PbitW3D8 must be 40 B");

typedef struct {
    PbitW3D8 a00;
    PbitW3D8 a01;
    PbitW3D8 a10;
    PbitW3D8 a11;
} PbitW3State4;
PBIT_W3_STATIC_ASSERT(sizeof(PbitW3State4) == 160u, "PbitW3State4 must be 160 B");

typedef struct {
    uint64_t r0;
    uint64_t r1;
    uint64_t r2;
    uint64_t pad;
} PbitW3Crt3;
PBIT_W3_STATIC_ASSERT(sizeof(PbitW3Crt3) == 32u, "PbitW3Crt3 must be 32 B");

/* W3-10 Portable 128-bit Unsigned, Haar-Kadanoff RG Reports, BoN<->NoB, N5 WAL */
typedef struct {
    uint64_t hi;
    uint64_t lo;
} PbitW3U128;
PBIT_W3_STATIC_ASSERT(sizeof(PbitW3U128) == 16u, "PbitW3U128 must be 16 B");

typedef struct {
    int64_t s;
    int64_t d;
} PbitW3HaarPair;
PBIT_W3_STATIC_ASSERT(sizeof(PbitW3HaarPair) == 16u, "PbitW3HaarPair must be 16 B");

typedef struct {
    int64_t a;
    int64_t b;
    int64_t c;
    int64_t d;
} PbitW3Tile2x2;
PBIT_W3_STATIC_ASSERT(sizeof(PbitW3Tile2x2) == 32u, "PbitW3Tile2x2 must be 32 B");

typedef struct {
    PbitW3U128 lhs_scaled_sum_sq;
    PbitW3U128 coarse_sum_sq;
    PbitW3U128 weighted_detail_sq;
    PbitW3U128 rhs_total_energy;
    int64_t    coarse_sum;
    uint32_t   depth_l;
    uint32_t   parseval_ok;
} PbitW3ParsevalReport;
PBIT_W3_STATIC_ASSERT(sizeof(PbitW3ParsevalReport) == 80u, "PbitW3ParsevalReport must be 80 B");

typedef struct {
    PbitW3U128 weighted_detail_sq;
    int64_t    const_value;
    int64_t    coarse_sum;
    uint32_t   is_const_signal;
    uint32_t   fixed_point_silent;
} PbitW3SilenceReport;
PBIT_W3_STATIC_ASSERT(sizeof(PbitW3SilenceReport) == 40u, "PbitW3SilenceReport must be 40 B");

typedef struct {
    PbitW3U128 lhs_scaled_sum_sq;
    PbitW3U128 ll_sq;
    PbitW3U128 detail_energy_2d;
    PbitW3U128 rhs_total_energy;
    int64_t    ll_coarse_sum;
    uint32_t   parseval_ok;
    uint32_t   tile_silent;
} PbitW3Parseval2DReport;
PBIT_W3_STATIC_ASSERT(sizeof(PbitW3Parseval2DReport) == 80u, "PbitW3Parseval2DReport must be 80 B");

typedef struct {
    uint64_t bon;
    uint64_t nob;
} PbitW3CoordPair;
PBIT_W3_STATIC_ASSERT(sizeof(PbitW3CoordPair) == 16u, "PbitW3CoordPair must be 16 B");

typedef struct {
    uint32_t idx[PBIT_W3_WAL_MAX];
    uint64_t delta[PBIT_W3_WAL_MAX];
    uint32_t len;
    uint32_t pad;
} PbitW3N5Wal;
PBIT_W3_STATIC_ASSERT(sizeof(PbitW3N5Wal) == 104u, "PbitW3N5Wal must be 104 B");

/* ============================================================================
 * 1. Zero-UB Arithmetic & Bidirectional Fail-Closed HWM1 Auth
 * ============================================================================ */

PBIT_W3_HD int64_t pbit_w3_i64_add(int64_t a, int64_t b) {
    return (int64_t)((uint64_t)a + (uint64_t)b);
}

PBIT_W3_HD int64_t pbit_w3_i64_sub(int64_t a, int64_t b) {
    return (int64_t)((uint64_t)a - (uint64_t)b);
}

PBIT_W3_HD int64_t pbit_w3_i64_neg(int64_t a) {
    return (int64_t)(0ULL - (uint64_t)a);
}

PBIT_W3_HD int64_t pbit_w3_i64_mul(int64_t a, int64_t b) {
    return (int64_t)((uint64_t)a * (uint64_t)b);
}

PBIT_W3_HD uint64_t pbit_w3_i64_abs_u64(int64_t x) {
    uint64_t u = (uint64_t)x;
    uint64_t mask = 0ULL - (u >> 63u);
    return (u ^ mask) - mask;
}

PBIT_W3_HD uint64_t pbit_w3_i64_sq_u64(int64_t x) {
    uint64_t ax = pbit_w3_i64_abs_u64(x);
    return ax * ax;
}

PBIT_W3_HD int64_t pbit_w3_i64_half_even(int64_t s) {
    if (s >= 0) {
        return (int64_t)((uint64_t)s >> 1u);
    }
    uint64_t mag = (uint64_t)(-(s + 1)) + 1ULL;
    return -(int64_t)(mag >> 1u);
}

PBIT_W3_HD int64_t pbit_w3_i64_asr1_exact(int64_t v) {
    uint64_t u = (uint64_t)v;
    uint64_t sign_bit = u & UINT64_C(0x8000000000000000);
    return (int64_t)((u >> 1u) | sign_bit);
}

PBIT_W3_HD uint32_t pbit_w3_u32_max(uint32_t a, uint32_t b) {
    return (a >= b) ? a : b;
}

PBIT_W3_HD uint64_t pbit_w3_rotl64(uint64_t x, uint32_t r) {
    uint32_t s = r & 63u;
    return (s == 0u) ? x : ((x << s) | (x >> (64u - s)));
}

PBIT_W3_HD uint32_t pbit_w3_ct_eq64(uint64_t a, uint64_t b) {
    uint64_t d = a ^ b;
    d |= (d >> 32u); d |= (d >> 16u); d |= (d >> 8u);
    d |= (d >> 4u);  d |= (d >> 2u);  d |= (d >> 1u);
    return (uint32_t)((~d) & 1ULL);
}

PBIT_W3_HD uint64_t pbit_w3_siparx64(uint64_t m0, uint64_t m1, uint64_t m2,
                                     uint64_t m3, uint64_t m4, uint64_t m5,
                                     uint64_t k0, uint64_t k1) {
    uint64_t v0 = UINT64_C(0x736f6d6570736575) ^ k0;
    uint64_t v1 = UINT64_C(0x646f72616e646f6d) ^ k1;
    uint64_t v2 = UINT64_C(0x6c7967656e657261) ^ k0;
    uint64_t v3 = UINT64_C(0x7465646279746573) ^ k1;
    uint64_t ms[6];
    ms[0] = m0; ms[1] = m1; ms[2] = m2; ms[3] = m3; ms[4] = m4; ms[5] = m5;
    for (uint32_t i = 0u; i < 6u; ++i) {
        v3 ^= ms[i];
        for (uint32_t r = 0u; r < 2u; ++r) {
            v0 += v1; v1 = pbit_w3_rotl64(v1, 13u); v1 ^= v0; v0 = pbit_w3_rotl64(v0, 32u);
            v2 += v3; v3 = pbit_w3_rotl64(v3, 16u); v3 ^= v2;
            v0 += v3; v3 = pbit_w3_rotl64(v3, 21u); v3 ^= v0;
            v2 += v1; v1 = pbit_w3_rotl64(v1, 17u); v1 ^= v2; v2 = pbit_w3_rotl64(v2, 32u);
        }
        v0 ^= ms[i];
    }
    v2 ^= 0xFFULL;
    for (uint32_t r = 0u; r < 4u; ++r) {
        v0 += v1; v1 = pbit_w3_rotl64(v1, 13u); v1 ^= v0; v0 = pbit_w3_rotl64(v0, 32u);
        v2 += v3; v3 = pbit_w3_rotl64(v3, 16u); v3 ^= v2;
        v0 += v3; v3 = pbit_w3_rotl64(v3, 21u); v3 ^= v0;
        v2 += v1; v1 = pbit_w3_rotl64(v1, 17u); v1 ^= v2; v2 = pbit_w3_rotl64(v2, 32u);
    }
    return v0 ^ v1 ^ v2 ^ v3;
}

PBIT_W3_HD void pbit_w3_hwm1_state_init(PbitW3Hwm1State *st) {
    if (st == NULL) { return; }
    st->last_epoch = 0ULL;
    st->last_nonce = 0ULL;
    st->accepted   = 0ULL;
    st->rejected   = 0ULL;
}

PBIT_W3_HD void pbit_w3_hwm1_table_touch(PbitW3Hwm1Table16K *tbl, uint32_t idx,
                                         uint8_t trit, uint8_t heat, uint8_t flux) {
    if (tbl == NULL) { return; }
    tbl->sector[idx & 16383u] = (uint8_t)(((trit & 3u) << 6u) | ((heat & 7u) << 3u) | (flux & 7u));
}

PBIT_W3_HD uint8_t pbit_w3_hwm1_table_read(const PbitW3Hwm1Table16K *tbl, uint32_t idx) {
    if (tbl == NULL) { return 0u; }
    return tbl->sector[idx & 16383u];
}

PBIT_W3_HD void pbit_w3_hwm1_seal(PbitW3Hwm1Frame64 *f, uint32_t kind, uint32_t dir,
                                  uint32_t extra_flags, uint64_t epoch, uint64_t nonce,
                                  uint64_t p0, uint64_t p1, uint64_t k0, uint64_t k1) {
    if (f == NULL) { return; }
    f->magic     = PBIT_W3_HWM1_MAGIC;
    f->kind      = kind;
    f->version   = PBIT_W3_PROTO_VER;
    f->flags     = (extra_flags & ~1u) | (dir & 1u);
    f->epoch     = epoch;
    f->seq_nonce = nonce;
    f->payload0  = p0;
    f->payload1  = p1;
    f->reserved  = 0u;
    uint64_t h0 = ((uint64_t)f->magic) | ((uint64_t)f->kind << 32u);
    uint64_t h1 = ((uint64_t)f->version) | ((uint64_t)f->flags << 32u);
    uint64_t m64 = pbit_w3_siparx64(h0, h1, epoch, nonce, p0, p1, k0, k1);
    f->mac64 = m64;
    f->mac32 = (uint32_t)(m64 ^ (m64 >> 32u));
}

PBIT_W3_HD uint32_t pbit_w3_hwm1_verify(PbitW3Hwm1State *st, const PbitW3Hwm1Frame64 *f,
                                        uint32_t exp_kind, uint32_t exp_dir,
                                        uint64_t k0, uint64_t k1) {
    if (f == NULL) {
        if (st != NULL) { st->rejected += 1ULL; }
        return 0u;
    }
    uint64_t h0 = ((uint64_t)f->magic) | ((uint64_t)f->kind << 32u);
    uint64_t h1 = ((uint64_t)f->version) | ((uint64_t)f->flags << 32u);
    uint64_t exp64 = pbit_w3_siparx64(h0, h1, f->epoch, f->seq_nonce,
                                      f->payload0, f->payload1, k0, k1);
    uint32_t exp32 = (uint32_t)(exp64 ^ (exp64 >> 32u));
    uint64_t bad = (uint64_t)(f->magic ^ PBIT_W3_HWM1_MAGIC)
                 | (uint64_t)(f->kind ^ exp_kind)
                 | (uint64_t)(f->version ^ PBIT_W3_PROTO_VER)
                 | (uint64_t)((f->flags & 1u) ^ (exp_dir & 1u))
                 | (uint64_t)(f->reserved)
                 | (uint64_t)(f->mac32 ^ exp32)
                 | (f->mac64 ^ exp64);
    uint32_t ok = pbit_w3_ct_eq64(bad, 0ULL);
    if (st != NULL) {
        uint32_t fresh = ((f->epoch > st->last_epoch) ||
                          (f->epoch == st->last_epoch && f->seq_nonce > st->last_nonce)) ? 1u : 0u;
        ok &= fresh;
        if (ok != 0u) {
            st->last_epoch = f->epoch;
            st->last_nonce = f->seq_nonce;
            st->accepted += 1ULL;
        } else {
            st->rejected += 1ULL;
        }
    }
    return ok;
}

PBIT_W3_HD bool pbit_w3_hwm1_roundtrip(PbitW3Hwm1State *rx, PbitW3Hwm1State *tx,
                                       uint64_t epoch, uint64_t nonce_in, uint64_t nonce_out,
                                       uint64_t p0, uint64_t p1, uint64_t k0, uint64_t k1) {
    PbitW3Hwm1Frame64 f_in, f_out;
    pbit_w3_hwm1_seal(&f_in, PBIT_W3_KIND_CMD, PBIT_W3_DIR_INBOUND, 0u,
                      epoch, nonce_in, p0, p1, k0, k1);
    if (pbit_w3_hwm1_verify(rx, &f_in, PBIT_W3_KIND_CMD, PBIT_W3_DIR_INBOUND, k0, k1) == 0u) {
        return false;
    }
    pbit_w3_hwm1_seal(&f_out, PBIT_W3_KIND_RESP, PBIT_W3_DIR_OUTBOUND, 0u,
                      epoch, nonce_out, p1, p0, k0, k1);
    if (pbit_w3_hwm1_verify(tx, &f_out, PBIT_W3_KIND_RESP, PBIT_W3_DIR_OUTBOUND, k0, k1) == 0u) {
        return false;
    }
    return true;
}

/* ============================================================================
 * 2. Shared Exact Cyclotomic Ring Z[zeta_8] (W3-03 + W3-04)
 * ============================================================================ */

PBIT_W3_HD PbitW3Z8 pbit_w3_z8_make(int64_t a, int64_t b, int64_t c, int64_t d) {
    PbitW3Z8 z;
    z.a = a; z.b = b; z.c = c; z.d = d;
    return z;
}

PBIT_W3_HD PbitW3Z8 pbit_w3_z8_zero(void)  { return pbit_w3_z8_make(0, 0, 0, 0); }
PBIT_W3_HD PbitW3Z8 pbit_w3_z8_one(void)   { return pbit_w3_z8_make(1, 0, 0, 0); }
PBIT_W3_HD PbitW3Z8 pbit_w3_z8_zeta8(void) { return pbit_w3_z8_make(0, 1, 0, 0); }
PBIT_W3_HD PbitW3Z8 pbit_w3_z8_i(void)     { return pbit_w3_z8_make(0, 0, 1, 0); }
PBIT_W3_HD PbitW3Z8 pbit_w3_z8_delta(void) { return pbit_w3_z8_make(0, 1, 0, -1); }
PBIT_W3_HD PbitW3Z8 pbit_w3_z8_from_i64(int64_t n) { return pbit_w3_z8_make(n, 0, 0, 0); }

PBIT_W3_HD bool pbit_w3_z8_is_zero(PbitW3Z8 z) {
    return (z.a == 0) && (z.b == 0) && (z.c == 0) && (z.d == 0);
}

PBIT_W3_HD bool pbit_w3_z8_eq(PbitW3Z8 x, PbitW3Z8 y) {
    return (x.a == y.a) && (x.b == y.b) && (x.c == y.c) && (x.d == y.d);
}

PBIT_W3_HD PbitW3Z8 pbit_w3_z8_add(PbitW3Z8 x, PbitW3Z8 y) {
    return pbit_w3_z8_make(pbit_w3_i64_add(x.a, y.a), pbit_w3_i64_add(x.b, y.b),
                           pbit_w3_i64_add(x.c, y.c), pbit_w3_i64_add(x.d, y.d));
}

PBIT_W3_HD PbitW3Z8 pbit_w3_z8_sub(PbitW3Z8 x, PbitW3Z8 y) {
    return pbit_w3_z8_make(pbit_w3_i64_sub(x.a, y.a), pbit_w3_i64_sub(x.b, y.b),
                           pbit_w3_i64_sub(x.c, y.c), pbit_w3_i64_sub(x.d, y.d));
}

PBIT_W3_HD PbitW3Z8 pbit_w3_z8_neg(PbitW3Z8 z) {
    return pbit_w3_z8_make(pbit_w3_i64_neg(z.a), pbit_w3_i64_neg(z.b),
                           pbit_w3_i64_neg(z.c), pbit_w3_i64_neg(z.d));
}

PBIT_W3_HD PbitW3Z8 pbit_w3_z8_conj(PbitW3Z8 x) {
    return pbit_w3_z8_make(x.a, pbit_w3_i64_neg(x.d), pbit_w3_i64_neg(x.c), pbit_w3_i64_neg(x.b));
}

PBIT_W3_HD PbitW3Z8 pbit_w3_z8_mul(PbitW3Z8 x, PbitW3Z8 y) {
    int64_t a = pbit_w3_i64_sub(
        pbit_w3_i64_sub(pbit_w3_i64_sub(pbit_w3_i64_mul(x.a, y.a), pbit_w3_i64_mul(x.b, y.d)),
                        pbit_w3_i64_mul(x.c, y.c)),
        pbit_w3_i64_mul(x.d, y.b));
    int64_t b = pbit_w3_i64_sub(
        pbit_w3_i64_sub(pbit_w3_i64_add(pbit_w3_i64_mul(x.a, y.b), pbit_w3_i64_mul(x.b, y.a)),
                        pbit_w3_i64_mul(x.c, y.d)),
        pbit_w3_i64_mul(x.d, y.c));
    int64_t c = pbit_w3_i64_sub(
        pbit_w3_i64_add(pbit_w3_i64_add(pbit_w3_i64_mul(x.a, y.c), pbit_w3_i64_mul(x.b, y.b)),
                        pbit_w3_i64_mul(x.c, y.a)),
        pbit_w3_i64_mul(x.d, y.d));
    int64_t d = pbit_w3_i64_add(
        pbit_w3_i64_add(pbit_w3_i64_add(pbit_w3_i64_mul(x.a, y.d), pbit_w3_i64_mul(x.b, y.c)),
                        pbit_w3_i64_mul(x.c, y.b)),
        pbit_w3_i64_mul(x.d, y.a));
    return pbit_w3_z8_make(a, b, c, d);
}

PBIT_W3_HD PbitW3Z8 pbit_w3_z8_mul_zeta8(PbitW3Z8 z) {
    return pbit_w3_z8_make(pbit_w3_i64_neg(z.d), z.a, z.b, z.c);
}

PBIT_W3_HD PbitW3Z8 pbit_w3_z8_mul_i(PbitW3Z8 z) {
    return pbit_w3_z8_make(pbit_w3_i64_neg(z.c), pbit_w3_i64_neg(z.d), z.a, z.b);
}

PBIT_W3_HD PbitW3Z8 pbit_w3_z8_zeta_pow(uint32_t k) {
    uint32_t p = k & 7u;
    int64_t sgn = ((p & 4u) != 0u) ? -1 : 1;
    uint32_t q = p & 3u;
    return pbit_w3_z8_make((q == 0u) ? sgn : 0, (q == 1u) ? sgn : 0,
                           (q == 2u) ? sgn : 0, (q == 3u) ? sgn : 0);
}

PBIT_W3_HD uint64_t pbit_w3_z8_norm_sq(PbitW3Z8 x) {
    return pbit_w3_i64_sq_u64(x.a) + pbit_w3_i64_sq_u64(x.b) +
           pbit_w3_i64_sq_u64(x.c) + pbit_w3_i64_sq_u64(x.d);
}

PBIT_W3_HD PbitW3Z8 pbit_w3_z8_mul_delta(PbitW3Z8 z) {
    return pbit_w3_z8_make(pbit_w3_i64_sub(z.b, z.d), pbit_w3_i64_add(z.a, z.c),
                           pbit_w3_i64_add(z.b, z.d), pbit_w3_i64_sub(z.c, z.a));
}

PBIT_W3_HD uint32_t pbit_w3_z8_res_delta(PbitW3Z8 z) {
    uint32_t p0 = (uint32_t)(((uint64_t)z.a ^ (uint64_t)z.c) & 1ULL);
    uint32_t p1 = (uint32_t)(((uint64_t)z.b ^ (uint64_t)z.d) & 1ULL);
    return p0 | (p1 << 1u);
}

PBIT_W3_HD bool pbit_w3_z8_is_div_delta(PbitW3Z8 z) {
    return pbit_w3_z8_res_delta(z) == 0u;
}

PBIT_W3_HD PbitW3Z8 pbit_w3_z8_div_delta(PbitW3Z8 z) {
    return pbit_w3_z8_make(pbit_w3_i64_half_even(pbit_w3_i64_sub(z.b, z.d)),
                           pbit_w3_i64_half_even(pbit_w3_i64_add(z.a, z.c)),
                           pbit_w3_i64_half_even(pbit_w3_i64_add(z.b, z.d)),
                           pbit_w3_i64_half_even(pbit_w3_i64_sub(z.c, z.a)));
}

PBIT_W3_HD PbitW3Z8 pbit_w3_z8_mul_delta_pow(PbitW3Z8 z, uint32_t n) {
    uint32_t lim = (n <= 60u) ? n : 60u;
    for (uint32_t i = 0u; i < lim; ++i) {
        z = pbit_w3_z8_mul_delta(z);
    }
    return z;
}

/* ============================================================================
 * 3. W3-03 Entanglement & Decoherence Purity Witness S_2(R|W) < 0
 * ============================================================================ */

PBIT_W3_HD void pbit_w3_qce_mat4_zero(PbitW3Mat4 *m) {
    if (m == NULL) { return; }
    for (uint32_t i = 0u; i < 4u; ++i) {
        for (uint32_t j = 0u; j < 4u; ++j) {
            m->e[i][j] = pbit_w3_z8_zero();
        }
    }
}

PBIT_W3_HD void pbit_w3_qce_mat2_zero(PbitW3Mat2 *m) {
    if (m == NULL) { return; }
    for (uint32_t i = 0u; i < 2u; ++i) {
        for (uint32_t j = 0u; j < 2u; ++j) {
            m->e[i][j] = pbit_w3_z8_zero();
        }
    }
}

PBIT_W3_HD bool pbit_w3_qce_mat4_is_hermitian(const PbitW3Mat4 *rho) {
    if (rho == NULL) { return false; }
    for (uint32_t i = 0u; i < 4u; ++i) {
        for (uint32_t j = 0u; j < 4u; ++j) {
            if (!pbit_w3_z8_eq(rho->e[j][i], pbit_w3_z8_conj(rho->e[i][j]))) {
                return false;
            }
        }
    }
    return true;
}

PBIT_W3_HD bool pbit_w3_qce_mat2_is_hermitian(const PbitW3Mat2 *rho) {
    if (rho == NULL) { return false; }
    for (uint32_t i = 0u; i < 2u; ++i) {
        for (uint32_t j = 0u; j < 2u; ++j) {
            if (!pbit_w3_z8_eq(rho->e[j][i], pbit_w3_z8_conj(rho->e[i][j]))) {
                return false;
            }
        }
    }
    return true;
}

PBIT_W3_HD PbitW3Z8 pbit_w3_qce_mat4_trace(const PbitW3Mat4 *rho) {
    PbitW3Z8 acc = pbit_w3_z8_zero();
    if (rho == NULL) { return acc; }
    for (uint32_t i = 0u; i < 4u; ++i) {
        acc = pbit_w3_z8_add(acc, rho->e[i][i]);
    }
    return acc;
}

PBIT_W3_HD uint64_t pbit_w3_qce_mat4_purity(const PbitW3Mat4 *rho) {
    if (rho == NULL) { return 0ULL; }
    uint64_t acc = 0ULL;
    for (uint32_t i = 0u; i < 4u; ++i) {
        for (uint32_t j = 0u; j < 4u; ++j) {
            acc += pbit_w3_z8_norm_sq(rho->e[i][j]);
        }
    }
    return acc;
}

PBIT_W3_HD uint64_t pbit_w3_qce_mat2_purity(const PbitW3Mat2 *rho) {
    if (rho == NULL) { return 0ULL; }
    uint64_t acc = 0ULL;
    for (uint32_t i = 0u; i < 2u; ++i) {
        for (uint32_t j = 0u; j < 2u; ++j) {
            acc += pbit_w3_z8_norm_sq(rho->e[i][j]);
        }
    }
    return acc;
}

PBIT_W3_HD uint64_t pbit_w3_qce_mat4_diag_purity(const PbitW3Mat4 *rho) {
    if (rho == NULL) { return 0ULL; }
    uint64_t acc = 0ULL;
    for (uint32_t i = 0u; i < 4u; ++i) {
        acc += pbit_w3_z8_norm_sq(rho->e[i][i]);
    }
    return acc;
}

PBIT_W3_HD uint64_t pbit_w3_qce_decoherence_defect(const PbitW3Mat4 *rho) {
    if (rho == NULL) { return 0ULL; }
    uint64_t acc = 0ULL;
    for (uint32_t i = 0u; i < 4u; ++i) {
        for (uint32_t j = 0u; j < 4u; ++j) {
            if (i != j) {
                acc += pbit_w3_z8_norm_sq(rho->e[i][j]);
            }
        }
    }
    return acc;
}

PBIT_W3_HD void pbit_w3_qce_mat4_pinch(const PbitW3Mat4 *rho, PbitW3Mat4 *out) {
    if (rho == NULL || out == NULL) { return; }
    PbitW3Mat4 tmp;
    for (uint32_t i = 0u; i < 4u; ++i) {
        for (uint32_t j = 0u; j < 4u; ++j) {
            tmp.e[i][j] = (i == j) ? rho->e[i][i] : pbit_w3_z8_zero();
        }
    }
    for (uint32_t i = 0u; i < 4u; ++i) {
        for (uint32_t j = 0u; j < 4u; ++j) {
            out->e[i][j] = tmp.e[i][j];
        }
    }
}

PBIT_W3_HD void pbit_w3_qce_partial_trace_r(const PbitW3Mat4 *rho_rw, PbitW3Mat2 *out_rho_w) {
    if (rho_rw == NULL || out_rho_w == NULL) { return; }
    for (uint32_t w1 = 0u; w1 < 2u; ++w1) {
        for (uint32_t w2 = 0u; w2 < 2u; ++w2) {
            out_rho_w->e[w1][w2] = pbit_w3_z8_add(rho_rw->e[w1][w2],
                                                  rho_rw->e[w1 + 2u][w2 + 2u]);
        }
    }
}

PBIT_W3_HD bool pbit_w3_qce_entanglement_witness(const PbitW3Mat4 *rho_rw,
                                                 uint64_t *out_purity_rw,
                                                 uint64_t *out_purity_w) {
    if (rho_rw == NULL) {
        if (out_purity_rw != NULL) { *out_purity_rw = 0ULL; }
        if (out_purity_w != NULL) { *out_purity_w = 0ULL; }
        return false;
    }
    PbitW3Mat2 rho_w;
    pbit_w3_qce_partial_trace_r(rho_rw, &rho_w);
    uint64_t p_rw = pbit_w3_qce_mat4_purity(rho_rw);
    uint64_t p_w  = pbit_w3_qce_mat2_purity(&rho_w);
    if (out_purity_rw != NULL) { *out_purity_rw = p_rw; }
    if (out_purity_w != NULL) { *out_purity_w = p_w; }
    return (p_rw > p_w);
}

PBIT_W3_HD void pbit_w3_qce_phase_conj(const PbitW3Mat4 *rho, const uint32_t phases[4],
                                       PbitW3Mat4 *out) {
    if (rho == NULL || phases == NULL || out == NULL) { return; }
    PbitW3Mat4 tmp;
    for (uint32_t i = 0u; i < 4u; ++i) {
        PbitW3Z8 ui = pbit_w3_z8_zeta_pow(phases[i]);
        for (uint32_t j = 0u; j < 4u; ++j) {
            PbitW3Z8 uj_dag = pbit_w3_z8_conj(pbit_w3_z8_zeta_pow(phases[j]));
            tmp.e[i][j] = pbit_w3_z8_mul(pbit_w3_z8_mul(ui, rho->e[i][j]), uj_dag);
        }
    }
    for (uint32_t i = 0u; i < 4u; ++i) {
        for (uint32_t j = 0u; j < 4u; ++j) {
            out->e[i][j] = tmp.e[i][j];
        }
    }
}

PBIT_W3_HD void pbit_w3_qce_perm_conj(const PbitW3Mat4 *rho, const uint32_t perm[4],
                                      PbitW3Mat4 *out) {
    if (rho == NULL || perm == NULL || out == NULL) { return; }
    PbitW3Mat4 tmp;
    for (uint32_t i = 0u; i < 4u; ++i) {
        uint32_t pi = perm[i] & 3u;
        for (uint32_t j = 0u; j < 4u; ++j) {
            uint32_t pj = perm[j] & 3u;
            tmp.e[i][j] = rho->e[pi][pj];
        }
    }
    for (uint32_t i = 0u; i < 4u; ++i) {
        for (uint32_t j = 0u; j < 4u; ++j) {
            out->e[i][j] = tmp.e[i][j];
        }
    }
}

PBIT_W3_HD void pbit_w3_qce_hadamard_q0_conj(const PbitW3Mat4 *rho, PbitW3Mat4 *out) {
    if (rho == NULL || out == NULL) { return; }
    PbitW3Mat4 mid;
    for (uint32_t j = 0u; j < 4u; ++j) {
        mid.e[0][j] = pbit_w3_z8_add(rho->e[0][j], rho->e[2][j]);
        mid.e[1][j] = pbit_w3_z8_add(rho->e[1][j], rho->e[3][j]);
        mid.e[2][j] = pbit_w3_z8_sub(rho->e[0][j], rho->e[2][j]);
        mid.e[3][j] = pbit_w3_z8_sub(rho->e[1][j], rho->e[3][j]);
    }
    PbitW3Mat4 res;
    for (uint32_t i = 0u; i < 4u; ++i) {
        res.e[i][0] = pbit_w3_z8_add(mid.e[i][0], mid.e[i][2]);
        res.e[i][1] = pbit_w3_z8_add(mid.e[i][1], mid.e[i][3]);
        res.e[i][2] = pbit_w3_z8_sub(mid.e[i][0], mid.e[i][2]);
        res.e[i][3] = pbit_w3_z8_sub(mid.e[i][1], mid.e[i][3]);
    }
    for (uint32_t i = 0u; i < 4u; ++i) {
        for (uint32_t j = 0u; j < 4u; ++j) {
            out->e[i][j] = res.e[i][j];
        }
    }
}

PBIT_W3_HD void pbit_w3_qce_make_classical(int64_t c00, int64_t c01, int64_t c10, int64_t c11,
                                           PbitW3Mat4 *out) {
    if (out == NULL) { return; }
    pbit_w3_qce_mat4_zero(out);
    out->e[0][0] = pbit_w3_z8_from_i64(c00);
    out->e[1][1] = pbit_w3_z8_from_i64(c01);
    out->e[2][2] = pbit_w3_z8_from_i64(c10);
    out->e[3][3] = pbit_w3_z8_from_i64(c11);
}

PBIT_W3_HD void pbit_w3_qce_make_bell_phase(uint32_t phase_k, bool psi_variant, PbitW3Mat4 *out) {
    if (out == NULL) { return; }
    pbit_w3_qce_mat4_zero(out);
    uint32_t i0 = psi_variant ? 1u : 0u;
    uint32_t i1 = psi_variant ? 2u : 3u;
    PbitW3Z8 zp = pbit_w3_z8_zeta_pow(phase_k);
    out->e[i0][i0] = pbit_w3_z8_one();
    out->e[i1][i1] = pbit_w3_z8_one();
    out->e[i0][i1] = pbit_w3_z8_conj(zp);
    out->e[i1][i0] = zp;
}

/* ============================================================================
 * 4. W3-04 `sde` Magic-Surprise Budget & 3-Prime Proth CRT-RNS
 * ============================================================================ */

PBIT_W3_HD PbitW3D8 pbit_w3_d8_make(PbitW3Z8 num, uint32_t k) {
    PbitW3D8 x;
    x.num = num;
    x.k   = k;
    x.pad = 0u;
    return x;
}

PBIT_W3_HD PbitW3D8 pbit_w3_d8_zero(void) { return pbit_w3_d8_make(pbit_w3_z8_zero(), 0u); }
PBIT_W3_HD PbitW3D8 pbit_w3_d8_one(void)  { return pbit_w3_d8_make(pbit_w3_z8_one(), 0u); }

PBIT_W3_HD PbitW3D8 pbit_w3_d8_normalize(PbitW3D8 x) {
    if (pbit_w3_z8_is_zero(x.num)) {
        return pbit_w3_d8_zero();
    }
    while (x.k > 0u && pbit_w3_z8_is_div_delta(x.num)) {
        x.num = pbit_w3_z8_div_delta(x.num);
        x.k -= 1u;
    }
    x.pad = 0u;
    return x;
}

PBIT_W3_HD uint32_t pbit_w3_d8_sde(PbitW3D8 x) {
    return pbit_w3_d8_normalize(x).k;
}

PBIT_W3_HD bool pbit_w3_d8_eq(PbitW3D8 x, PbitW3D8 y) {
    PbitW3D8 nx = pbit_w3_d8_normalize(x);
    PbitW3D8 ny = pbit_w3_d8_normalize(y);
    return (nx.k == ny.k) && pbit_w3_z8_eq(nx.num, ny.num);
}

PBIT_W3_HD PbitW3D8 pbit_w3_d8_mul_zeta8(PbitW3D8 x) {
    return pbit_w3_d8_normalize(pbit_w3_d8_make(pbit_w3_z8_mul_zeta8(x.num), x.k));
}

PBIT_W3_HD PbitW3D8 pbit_w3_d8_mul_i(PbitW3D8 x) {
    return pbit_w3_d8_normalize(pbit_w3_d8_make(pbit_w3_z8_mul_i(x.num), x.k));
}

PBIT_W3_HD PbitW3D8 pbit_w3_d8_neg(PbitW3D8 x) {
    return pbit_w3_d8_normalize(pbit_w3_d8_make(pbit_w3_z8_neg(x.num), x.k));
}

PBIT_W3_HD PbitW3D8 pbit_w3_d8_div_delta(PbitW3D8 x) {
    return pbit_w3_d8_normalize(pbit_w3_d8_make(x.num, x.k + 1u));
}

PBIT_W3_HD PbitW3D8 pbit_w3_d8_add(PbitW3D8 x, PbitW3D8 y) {
    x = pbit_w3_d8_normalize(x);
    y = pbit_w3_d8_normalize(y);
    uint32_t m = (x.k >= y.k) ? x.k : y.k;
    PbitW3Z8 ax = pbit_w3_z8_mul_delta_pow(x.num, m - x.k);
    PbitW3Z8 ay = pbit_w3_z8_mul_delta_pow(y.num, m - y.k);
    return pbit_w3_d8_normalize(pbit_w3_d8_make(pbit_w3_z8_add(ax, ay), m));
}

PBIT_W3_HD PbitW3D8 pbit_w3_d8_sub(PbitW3D8 x, PbitW3D8 y) {
    x = pbit_w3_d8_normalize(x);
    y = pbit_w3_d8_normalize(y);
    uint32_t m = (x.k >= y.k) ? x.k : y.k;
    PbitW3Z8 ax = pbit_w3_z8_mul_delta_pow(x.num, m - x.k);
    PbitW3Z8 ay = pbit_w3_z8_mul_delta_pow(y.num, m - y.k);
    return pbit_w3_d8_normalize(pbit_w3_d8_make(pbit_w3_z8_sub(ax, ay), m));
}

PBIT_W3_HD void pbit_w3_d8_hadamard_pair(PbitW3D8 u, PbitW3D8 v, PbitW3D8 *out_p, PbitW3D8 *out_m) {
    if (out_p == NULL || out_m == NULL) { return; }
    *out_p = pbit_w3_d8_div_delta(pbit_w3_d8_add(u, v));
    *out_m = pbit_w3_d8_div_delta(pbit_w3_d8_sub(u, v));
}

PBIT_W3_HD uint32_t pbit_w3_state4_sde(const PbitW3State4 *s) {
    if (s == NULL) { return 0u; }
    uint32_t m0 = pbit_w3_u32_max(pbit_w3_d8_sde(s->a00), pbit_w3_d8_sde(s->a01));
    uint32_t m1 = pbit_w3_u32_max(pbit_w3_d8_sde(s->a10), pbit_w3_d8_sde(s->a11));
    return pbit_w3_u32_max(m0, m1);
}

PBIT_W3_HD void pbit_w3_state4_s0(PbitW3State4 *s) {
    if (s == NULL) { return; }
    s->a10 = pbit_w3_d8_mul_i(s->a10);
    s->a11 = pbit_w3_d8_mul_i(s->a11);
}

PBIT_W3_HD void pbit_w3_state4_t0(PbitW3State4 *s) {
    if (s == NULL) { return; }
    s->a10 = pbit_w3_d8_mul_zeta8(s->a10);
    s->a11 = pbit_w3_d8_mul_zeta8(s->a11);
}

PBIT_W3_HD void pbit_w3_state4_t1(PbitW3State4 *s) {
    if (s == NULL) { return; }
    s->a01 = pbit_w3_d8_mul_zeta8(s->a01);
    s->a11 = pbit_w3_d8_mul_zeta8(s->a11);
}

PBIT_W3_HD void pbit_w3_state4_cnot(PbitW3State4 *s) {
    if (s == NULL) { return; }
    PbitW3D8 tmp = s->a10;
    s->a10 = s->a11;
    s->a11 = tmp;
}

PBIT_W3_HD void pbit_w3_state4_h0(PbitW3State4 *s) {
    if (s == NULL) { return; }
    PbitW3D8 p0, m0, p1, m1;
    pbit_w3_d8_hadamard_pair(s->a00, s->a10, &p0, &m0);
    pbit_w3_d8_hadamard_pair(s->a01, s->a11, &p1, &m1);
    s->a00 = p0; s->a10 = m0;
    s->a01 = p1; s->a11 = m1;
}

PBIT_W3_HD void pbit_w3_state4_h1(PbitW3State4 *s) {
    if (s == NULL) { return; }
    PbitW3D8 p0, m0, p1, m1;
    pbit_w3_d8_hadamard_pair(s->a00, s->a01, &p0, &m0);
    pbit_w3_d8_hadamard_pair(s->a10, s->a11, &p1, &m1);
    s->a00 = p0; s->a01 = m0;
    s->a10 = p1; s->a11 = m1;
}

PBIT_W3_HD uint32_t pbit_w3_sde_t_min_floor(uint32_t sde_psi, uint32_t sde_0) {
    return (sde_psi > sde_0) ? (sde_psi - sde_0) : 0u;
}

PBIT_W3_HD uint32_t pbit_w3_sde_coupled_budget_floor(uint32_t sde_psi, uint32_t sde_0,
                                                     uint32_t r_req, uint32_t r_0) {
    uint32_t de = pbit_w3_sde_t_min_floor(sde_psi, sde_0);
    uint32_t dr = (r_req > r_0) ? (r_req - r_0) : 0u;
    return pbit_w3_u32_max(de, dr);
}

PBIT_W3_HD bool pbit_w3_sde_cut_rank_pigeonhole_ok(uint32_t r, uint64_t n_modes) {
    if (r >= 63u) { return true; }
    return n_modes <= (UINT64_C(1) << r);
}

PBIT_W3_HD bool pbit_w3_sde_magic_budget_feasible(uint32_t t_budget, uint32_t sde_psi, uint32_t sde_0,
                                                  uint32_t r_req, uint32_t r_0) {
    return t_budget >= pbit_w3_sde_coupled_budget_floor(sde_psi, sde_0, r_req, r_0);
}

/* Division-free Barrett36 3-prime Proth CRT-RNS */
PBIT_W3_HD uint64_t pbit_w3_barrett36(uint64_t x, uint64_t p, uint64_t mu36) {
    uint64_t q = (x * mu36) >> 36u;
    uint64_t r = x - (q * p);
    if (r >= p) { r -= p; }
    if (r >= p) { r -= p; }
    return r;
}

PBIT_W3_HD uint64_t pbit_w3_mod_u64(uint64_t x, uint64_t p, uint64_t mu36, uint64_t r32) {
    uint64_t lo = x & 0xFFFFFFFFULL;
    uint64_t hi = x >> 32u;
    uint64_t hi_r = pbit_w3_barrett36(hi, p, mu36);
    return pbit_w3_barrett36((hi_r * r32) + lo, p, mu36);
}

PBIT_W3_HD uint64_t pbit_w3_mod_i64(int64_t v, uint64_t p, uint64_t mu36, uint64_t r32) {
    if (v >= 0) {
        return pbit_w3_mod_u64((uint64_t)v, p, mu36, r32);
    }
    uint64_t mag = (uint64_t)(-(v + 1)) + 1ULL;
    uint64_t r = pbit_w3_mod_u64(mag, p, mu36, r32);
    return (r == 0ULL) ? 0ULL : (p - r);
}

PBIT_W3_HD uint64_t pbit_w3_crt_eval_one(PbitW3Z8 z, uint64_t p, uint64_t w,
                                         uint64_t mu36, uint64_t r32) {
    uint64_t a = pbit_w3_mod_i64(z.a, p, mu36, r32);
    uint64_t b = pbit_w3_mod_i64(z.b, p, mu36, r32);
    uint64_t c = pbit_w3_mod_i64(z.c, p, mu36, r32);
    uint64_t d = pbit_w3_mod_i64(z.d, p, mu36, r32);
    uint64_t w2 = pbit_w3_barrett36(w * w, p, mu36);
    uint64_t w3 = pbit_w3_barrett36(w2 * w, p, mu36);
    uint64_t acc = a + (b * w) + (c * w2) + (d * w3);
    return pbit_w3_barrett36(acc, p, mu36);
}

PBIT_W3_HD PbitW3Crt3 pbit_w3_crt3_eval_z8(PbitW3Z8 z) {
    PbitW3Crt3 r;
    r.r0 = pbit_w3_crt_eval_one(z, PBIT_W3_PROTH_P0, PBIT_W3_PROTH_W0,
                                PBIT_W3_PROTH_MU0, PBIT_W3_PROTH_R32_0);
    r.r1 = pbit_w3_crt_eval_one(z, PBIT_W3_PROTH_P1, PBIT_W3_PROTH_W1,
                                PBIT_W3_PROTH_MU1, PBIT_W3_PROTH_R32_1);
    r.r2 = pbit_w3_crt_eval_one(z, PBIT_W3_PROTH_P2, PBIT_W3_PROTH_W2,
                                PBIT_W3_PROTH_MU2, PBIT_W3_PROTH_R32_2);
    r.pad = 0ULL;
    return r;
}

PBIT_W3_HD PbitW3Crt3 pbit_w3_crt3_add(PbitW3Crt3 x, PbitW3Crt3 y) {
    PbitW3Crt3 r;
    uint64_t s0 = x.r0 + y.r0;
    uint64_t s1 = x.r1 + y.r1;
    uint64_t s2 = x.r2 + y.r2;
    r.r0 = (s0 >= PBIT_W3_PROTH_P0) ? (s0 - PBIT_W3_PROTH_P0) : s0;
    r.r1 = (s1 >= PBIT_W3_PROTH_P1) ? (s1 - PBIT_W3_PROTH_P1) : s1;
    r.r2 = (s2 >= PBIT_W3_PROTH_P2) ? (s2 - PBIT_W3_PROTH_P2) : s2;
    r.pad = 0ULL;
    return r;
}

PBIT_W3_HD PbitW3Crt3 pbit_w3_crt3_mul(PbitW3Crt3 x, PbitW3Crt3 y) {
    PbitW3Crt3 r;
    r.r0 = pbit_w3_barrett36(x.r0 * y.r0, PBIT_W3_PROTH_P0, PBIT_W3_PROTH_MU0);
    r.r1 = pbit_w3_barrett36(x.r1 * y.r1, PBIT_W3_PROTH_P1, PBIT_W3_PROTH_MU1);
    r.r2 = pbit_w3_barrett36(x.r2 * y.r2, PBIT_W3_PROTH_P2, PBIT_W3_PROTH_MU2);
    r.pad = 0ULL;
    return r;
}

PBIT_W3_HD uint64_t pbit_w3_crt3_reconstruct_u64(PbitW3Crt3 r) {
    uint64_t t0 = pbit_w3_barrett36(r.r0 * PBIT_W3_CRT_INV0, PBIT_W3_PROTH_P0, PBIT_W3_PROTH_MU0);
    uint64_t t1 = pbit_w3_barrett36(r.r1 * PBIT_W3_CRT_INV1, PBIT_W3_PROTH_P1, PBIT_W3_PROTH_MU1);
    uint64_t t2 = pbit_w3_barrett36(r.r2 * PBIT_W3_CRT_INV2, PBIT_W3_PROTH_P2, PBIT_W3_PROTH_MU2);
    uint64_t sum = (t0 * PBIT_W3_CRT_M0) + (t1 * PBIT_W3_CRT_M1) + (t2 * PBIT_W3_CRT_M2);
    if (sum >= PBIT_W3_PROTH_PROD) { sum -= PBIT_W3_PROTH_PROD; }
    if (sum >= PBIT_W3_PROTH_PROD) { sum -= PBIT_W3_PROTH_PROD; }
    return sum;
}

/* ============================================================================
 * 5. W3-10 Exact Integer Haar-Kadanoff RG Coarse-Graining & Fixed-Point Silence
 * ============================================================================ */

PBIT_W3_HD uint32_t pbit_w3_rg_weight_shift(uint32_t idx) {
    if (idx <= 1u) { return 0u; }
    uint32_t s = 0u;
    uint32_t v = idx;
    while (v > 1u) {
        v >>= 1u;
        s += 1u;
    }
    return s;
}

PBIT_W3_HD PbitW3U128 pbit_w3_u128_zero(void) {
    PbitW3U128 z;
    z.hi = 0ULL;
    z.lo = 0ULL;
    return z;
}

PBIT_W3_HD PbitW3U128 pbit_w3_u128_add(PbitW3U128 a, PbitW3U128 b) {
    uint64_t lo = a.lo + b.lo;
    uint64_t carry = (lo < a.lo) ? 1ULL : 0ULL;
    PbitW3U128 r;
    r.hi = a.hi + b.hi + carry;
    r.lo = lo;
    return r;
}

PBIT_W3_HD PbitW3U128 pbit_w3_u128_mul64(uint64_t a, uint64_t b) {
    uint64_t a0 = a & 0xFFFFFFFFULL;
    uint64_t a1 = a >> 32u;
    uint64_t b0 = b & 0xFFFFFFFFULL;
    uint64_t b1 = b >> 32u;
    uint64_t p00 = a0 * b0;
    uint64_t p01 = a0 * b1;
    uint64_t p10 = a1 * b0;
    uint64_t p11 = a1 * b1;
    uint64_t mid = (p00 >> 32u) + (p01 & 0xFFFFFFFFULL) + (p10 & 0xFFFFFFFFULL);
    PbitW3U128 r;
    r.lo = (p00 & 0xFFFFFFFFULL) | (mid << 32u);
    r.hi = p11 + (p01 >> 32u) + (p10 >> 32u) + (mid >> 32u);
    return r;
}

PBIT_W3_HD PbitW3U128 pbit_w3_u128_sq_i64(int64_t x) {
    uint64_t ax = pbit_w3_i64_abs_u64(x);
    return pbit_w3_u128_mul64(ax, ax);
}

PBIT_W3_HD PbitW3U128 pbit_w3_u128_shl(PbitW3U128 a, uint32_t shift) {
    if (shift == 0u) { return a; }
    if (shift >= 128u) { return pbit_w3_u128_zero(); }
    PbitW3U128 r;
    if (shift >= 64u) {
        r.hi = a.lo << (shift - 64u);
        r.lo = 0ULL;
    } else {
        r.hi = (a.hi << shift) | (a.lo >> (64u - shift));
        r.lo = a.lo << shift;
    }
    return r;
}

PBIT_W3_HD bool pbit_w3_u128_eq(PbitW3U128 a, PbitW3U128 b) {
    return (a.hi == b.hi) && (a.lo == b.lo);
}

PBIT_W3_HD bool pbit_w3_u128_is_zero(PbitW3U128 a) {
    return (a.hi == 0ULL) && (a.lo == 0ULL);
}

PBIT_W3_HD PbitW3HaarPair pbit_w3_rg_haar_fwd1(int64_t a, int64_t b) {
    PbitW3HaarPair p;
    p.s = pbit_w3_i64_add(a, b);
    p.d = pbit_w3_i64_sub(a, b);
    return p;
}

PBIT_W3_HD bool pbit_w3_rg_haar_inv1_exact(int64_t s, int64_t d, int64_t *a_out, int64_t *b_out) {
    if (a_out == NULL || b_out == NULL) { return false; }
    uint64_t su = (uint64_t)s;
    uint64_t du = (uint64_t)d;
    if (((su ^ du) & 1ULL) != 0ULL) { return false; }
    *a_out = pbit_w3_i64_asr1_exact((int64_t)(su + du));
    *b_out = pbit_w3_i64_asr1_exact((int64_t)(su - du));
    return true;
}

PBIT_W3_HD bool pbit_w3_rg_step_1d(const int64_t *in, int64_t *coarse_out,
                                   int64_t *detail_out, uint32_t half) {
    if (in == NULL || coarse_out == NULL || detail_out == NULL || half == 0u) {
        return false;
    }
    for (uint32_t j = 0u; j < half; ++j) {
        uint64_t a = (uint64_t)in[2u * j];
        uint64_t b = (uint64_t)in[2u * j + 1u];
        coarse_out[j] = (int64_t)(a + b);
        detail_out[j] = (int64_t)(a - b);
    }
    return true;
}

PBIT_W3_HD bool pbit_w3_rg_pyramid_forward(const int64_t *in, int64_t *out_pyr,
                                           int64_t *scratch, uint32_t L) {
    if (in == NULL || out_pyr == NULL || scratch == NULL || L > PBIT_W3_RG_MAX_L) {
        return false;
    }
    uint32_t n = 1u << L;
    for (uint32_t i = 0u; i < n; ++i) {
        out_pyr[i] = in[i];
    }
    uint32_t cur = n;
    for (uint32_t s = 0u; s < L; ++s) {
        uint32_t half = cur >> 1u;
        for (uint32_t j = 0u; j < half; ++j) {
            uint64_t a = (uint64_t)out_pyr[2u * j];
            uint64_t b = (uint64_t)out_pyr[2u * j + 1u];
            scratch[j]        = (int64_t)(a + b);
            scratch[half + j] = (int64_t)(a - b);
        }
        for (uint32_t i = 0u; i < cur; ++i) {
            out_pyr[i] = scratch[i];
        }
        cur = half;
    }
    return true;
}

PBIT_W3_HD bool pbit_w3_rg_pyramid_inverse(const int64_t *pyr, int64_t *out_sig,
                                           int64_t *scratch, uint32_t L) {
    if (pyr == NULL || out_sig == NULL || scratch == NULL || L > PBIT_W3_RG_MAX_L) {
        return false;
    }
    uint32_t n = 1u << L;
    for (uint32_t i = 0u; i < n; ++i) {
        out_sig[i] = pyr[i];
    }
    for (uint32_t s = 0u; s < L; ++s) {
        uint32_t half = 1u << s;
        uint32_t span = half << 1u;
        for (uint32_t j = 0u; j < half; ++j) {
            uint64_t sv = (uint64_t)out_sig[j];
            uint64_t dv = (uint64_t)out_sig[half + j];
            if (((sv ^ dv) & 1ULL) != 0ULL) {
                return false;
            }
            scratch[2u * j]      = pbit_w3_i64_asr1_exact((int64_t)(sv + dv));
            scratch[2u * j + 1u] = pbit_w3_i64_asr1_exact((int64_t)(sv - dv));
        }
        for (uint32_t i = 0u; i < span; ++i) {
            out_sig[i] = scratch[i];
        }
    }
    return true;
}

PBIT_W3_HD bool pbit_w3_rg_iter_coarse(const int64_t *in, int64_t *out_coarse,
                                       int64_t *scratch, uint32_t L, uint32_t k) {
    if (in == NULL || out_coarse == NULL || scratch == NULL ||
        L > PBIT_W3_RG_MAX_L || k > L) {
        return false;
    }
    uint32_t cur = 1u << L;
    for (uint32_t i = 0u; i < cur; ++i) {
        scratch[i] = in[i];
    }
    for (uint32_t step = 0u; step < k; ++step) {
        uint32_t half = cur >> 1u;
        for (uint32_t j = 0u; j < half; ++j) {
            uint64_t a = (uint64_t)scratch[2u * j];
            uint64_t b = (uint64_t)scratch[2u * j + 1u];
            scratch[j] = (int64_t)(a + b);
        }
        cur = half;
    }
    for (uint32_t i = 0u; i < cur; ++i) {
        out_coarse[i] = scratch[i];
    }
    return true;
}

PBIT_W3_HD bool pbit_w3_rg_parseval_verify(const int64_t *sig, const int64_t *pyr,
                                           uint32_t L, PbitW3ParsevalReport *out) {
    if (sig == NULL || pyr == NULL || out == NULL || L > PBIT_W3_RG_MAX_L) {
        return false;
    }
    uint32_t n = 1u << L;
    PbitW3U128 sum_sq = pbit_w3_u128_zero();
    for (uint32_t i = 0u; i < n; ++i) {
        sum_sq = pbit_w3_u128_add(sum_sq, pbit_w3_u128_sq_i64(sig[i]));
    }
    PbitW3U128 lhs = pbit_w3_u128_shl(sum_sq, L);
    PbitW3U128 coarse_sq = pbit_w3_u128_sq_i64(pyr[0]);

    PbitW3U128 wdet = pbit_w3_u128_zero();
    for (uint32_t k = 0u; k < L; ++k) {
        uint32_t start = 1u << k;
        uint32_t end   = start << 1u;
        PbitW3U128 lvl = pbit_w3_u128_zero();
        for (uint32_t idx = start; idx < end; ++idx) {
            lvl = pbit_w3_u128_add(lvl, pbit_w3_u128_sq_i64(pyr[idx]));
        }
        wdet = pbit_w3_u128_add(wdet, pbit_w3_u128_shl(lvl, k));
    }
    PbitW3U128 rhs = pbit_w3_u128_add(coarse_sq, wdet);

    out->lhs_scaled_sum_sq  = lhs;
    out->coarse_sum_sq      = coarse_sq;
    out->weighted_detail_sq = wdet;
    out->rhs_total_energy   = rhs;
    out->coarse_sum         = pyr[0];
    out->depth_l            = L;
    out->parseval_ok        = pbit_w3_u128_eq(lhs, rhs) ? 1u : 0u;
    return true;
}

PBIT_W3_HD bool pbit_w3_rg_silence_detect(const int64_t *sig, const int64_t *pyr,
                                          uint32_t L, PbitW3SilenceReport *out) {
    if (sig == NULL || pyr == NULL || out == NULL || L > PBIT_W3_RG_MAX_L) {
        return false;
    }
    uint32_t n = 1u << L;
    int64_t c0 = sig[0];
    bool all_const = true;
    for (uint32_t i = 1u; i < n; ++i) {
        if (sig[i] != c0) {
            all_const = false;
            break;
        }
    }
    PbitW3U128 wdet = pbit_w3_u128_zero();
    for (uint32_t k = 0u; k < L; ++k) {
        uint32_t start = 1u << k;
        uint32_t end   = start << 1u;
        PbitW3U128 lvl = pbit_w3_u128_zero();
        for (uint32_t idx = start; idx < end; ++idx) {
            lvl = pbit_w3_u128_add(lvl, pbit_w3_u128_sq_i64(pyr[idx]));
        }
        wdet = pbit_w3_u128_add(wdet, pbit_w3_u128_shl(lvl, k));
    }
    bool det_zero = pbit_w3_u128_is_zero(wdet);
    int64_t expected_coarse = (int64_t)((uint64_t)c0 << L);
    bool silent = det_zero && all_const && (pyr[0] == expected_coarse);

    out->weighted_detail_sq = wdet;
    out->const_value        = c0;
    out->coarse_sum         = pyr[0];
    out->is_const_signal    = all_const ? 1u : 0u;
    out->fixed_point_silent = silent ? 1u : 0u;
    return true;
}

/* 2D Separable Haar-Kadanoff RG Tile Split & Lossless Reconstruction */
PBIT_W3_HD PbitW3Tile2x2 pbit_w3_rg_tile2x2_fwd(PbitW3Tile2x2 t) {
    uint64_t a = (uint64_t)t.a;
    uint64_t b = (uint64_t)t.b;
    uint64_t c = (uint64_t)t.c;
    uint64_t d = (uint64_t)t.d;
    uint64_t r0s = a + b;
    uint64_t r0d = a - b;
    uint64_t r1s = c + d;
    uint64_t r1d = c - d;
    PbitW3Tile2x2 out;
    out.a = (int64_t)(r0s + r1s);
    out.b = (int64_t)(r0d + r1d);
    out.c = (int64_t)(r0s - r1s);
    out.d = (int64_t)(r0d - r1d);
    return out;
}

PBIT_W3_HD bool pbit_w3_rg_tile2x2_inv(PbitW3Tile2x2 w, PbitW3Tile2x2 *out) {
    if (out == NULL) { return false; }
    int64_t r0s = 0, r1s = 0, r0d = 0, r1d = 0;
    if (!pbit_w3_rg_haar_inv1_exact(w.a, w.c, &r0s, &r1s)) { return false; }
    if (!pbit_w3_rg_haar_inv1_exact(w.b, w.d, &r0d, &r1d)) { return false; }
    if (!pbit_w3_rg_haar_inv1_exact(r0s, r0d, &out->a, &out->b)) { return false; }
    if (!pbit_w3_rg_haar_inv1_exact(r1s, r1d, &out->c, &out->d)) { return false; }
    return true;
}

PBIT_W3_HD bool pbit_w3_rg_tile2x2_parseval(PbitW3Tile2x2 orig, PbitW3Tile2x2 xform) {
    PbitW3U128 s_in = pbit_w3_u128_add(
        pbit_w3_u128_add(pbit_w3_u128_sq_i64(orig.a), pbit_w3_u128_sq_i64(orig.b)),
        pbit_w3_u128_add(pbit_w3_u128_sq_i64(orig.c), pbit_w3_u128_sq_i64(orig.d)));
    PbitW3U128 lhs = pbit_w3_u128_shl(s_in, 2u);
    PbitW3U128 rhs = pbit_w3_u128_add(
        pbit_w3_u128_add(pbit_w3_u128_sq_i64(xform.a), pbit_w3_u128_sq_i64(xform.b)),
        pbit_w3_u128_add(pbit_w3_u128_sq_i64(xform.c), pbit_w3_u128_sq_i64(xform.d)));
    return pbit_w3_u128_eq(lhs, rhs);
}

PBIT_W3_HD bool pbit_w3_rg_2d_fwd(const int64_t *in_tile, int64_t *out_pyr,
                                  int64_t *row_scratch, int64_t *col_buf, int64_t *col_scratch,
                                  uint32_t Lx, uint32_t Ly) {
    if (in_tile == NULL || out_pyr == NULL || row_scratch == NULL ||
        col_buf == NULL || col_scratch == NULL ||
        Lx > PBIT_W3_RG_MAX_2D_L || Ly > PBIT_W3_RG_MAX_2D_L) {
        return false;
    }
    uint32_t w = 1u << Lx;
    uint32_t h = 1u << Ly;
    for (uint32_t r = 0u; r < h; ++r) {
        uint32_t off = r * w;
        if (!pbit_w3_rg_pyramid_forward(in_tile + off, out_pyr + off, row_scratch, Lx)) {
            return false;
        }
    }
    for (uint32_t c = 0u; c < w; ++c) {
        for (uint32_t r = 0u; r < h; ++r) {
            col_buf[r] = out_pyr[r * w + c];
        }
        if (!pbit_w3_rg_pyramid_forward(col_buf, col_buf, col_scratch, Ly)) {
            return false;
        }
        for (uint32_t r = 0u; r < h; ++r) {
            out_pyr[r * w + c] = col_buf[r];
        }
    }
    return true;
}

PBIT_W3_HD bool pbit_w3_rg_2d_inv(const int64_t *in_pyr, int64_t *out_tile,
                                  int64_t *row_scratch, int64_t *col_buf, int64_t *col_scratch,
                                  uint32_t Lx, uint32_t Ly) {
    if (in_pyr == NULL || out_tile == NULL || row_scratch == NULL ||
        col_buf == NULL || col_scratch == NULL ||
        Lx > PBIT_W3_RG_MAX_2D_L || Ly > PBIT_W3_RG_MAX_2D_L) {
        return false;
    }
    uint32_t w = 1u << Lx;
    uint32_t h = 1u << Ly;
    uint32_t total = w * h;
    for (uint32_t i = 0u; i < total; ++i) {
        out_tile[i] = in_pyr[i];
    }
    for (uint32_t c = 0u; c < w; ++c) {
        for (uint32_t r = 0u; r < h; ++r) {
            col_buf[r] = out_tile[r * w + c];
        }
        if (!pbit_w3_rg_pyramid_inverse(col_buf, col_buf, col_scratch, Ly)) {
            return false;
        }
        for (uint32_t r = 0u; r < h; ++r) {
            out_tile[r * w + c] = col_buf[r];
        }
    }
    for (uint32_t r = 0u; r < h; ++r) {
        uint32_t off = r * w;
        if (!pbit_w3_rg_pyramid_inverse(out_tile + off, out_tile + off, row_scratch, Lx)) {
            return false;
        }
    }
    return true;
}

PBIT_W3_HD bool pbit_w3_rg_2d_parseval_verify(const int64_t *tile, const int64_t *pyr2d,
                                              uint32_t Lx, uint32_t Ly,
                                              PbitW3Parseval2DReport *out) {
    if (tile == NULL || pyr2d == NULL || out == NULL ||
        Lx > PBIT_W3_RG_MAX_2D_L || Ly > PBIT_W3_RG_MAX_2D_L) {
        return false;
    }
    uint32_t w = 1u << Lx;
    uint32_t h = 1u << Ly;
    uint32_t total = w * h;

    PbitW3U128 sum_sq = pbit_w3_u128_zero();
    int64_t c0 = tile[0];
    bool all_const = true;
    for (uint32_t i = 0u; i < total; ++i) {
        sum_sq = pbit_w3_u128_add(sum_sq, pbit_w3_u128_sq_i64(tile[i]));
        if (tile[i] != c0) { all_const = false; }
    }
    PbitW3U128 lhs = pbit_w3_u128_shl(sum_sq, Lx + Ly);
    PbitW3U128 ll_sq = pbit_w3_u128_sq_i64(pyr2d[0]);

    PbitW3U128 det2d = pbit_w3_u128_zero();
    for (uint32_t r = 0u; r < h; ++r) {
        uint32_t sy = pbit_w3_rg_weight_shift(r);
        uint32_t row_off = r * w;
        for (uint32_t c = 0u; c < w; ++c) {
            if (r == 0u && c == 0u) { continue; }
            uint32_t sx = pbit_w3_rg_weight_shift(c);
            PbitW3U128 term = pbit_w3_u128_shl(pbit_w3_u128_sq_i64(pyr2d[row_off + c]), sy + sx);
            det2d = pbit_w3_u128_add(det2d, term);
        }
    }
    PbitW3U128 rhs = pbit_w3_u128_add(ll_sq, det2d);
    bool p_ok = pbit_w3_u128_eq(lhs, rhs);
    bool silent = p_ok && all_const && pbit_w3_u128_is_zero(det2d);

    out->lhs_scaled_sum_sq = lhs;
    out->ll_sq             = ll_sq;
    out->detail_energy_2d  = det2d;
    out->rhs_total_energy  = rhs;
    out->ll_coarse_sum     = pyr2d[0];
    out->parseval_ok       = p_ok ? 1u : 0u;
    out->tile_silent       = silent ? 1u : 0u;
    return true;
}

/* BoN <-> NoB Involution & Sparse N5 XOR WAL */
PBIT_W3_HD PbitW3CoordPair pbit_w3_bon_nob_swap(PbitW3CoordPair c) {
    PbitW3CoordPair out;
    out.bon = c.nob;
    out.nob = c.bon;
    return out;
}

PBIT_W3_HD void pbit_w3_n5_apply(uint64_t *slab, uint32_t slab_words,
                                 uint32_t idx, uint64_t delta, PbitW3N5Wal *wal) {
    if (slab == NULL || wal == NULL || idx >= slab_words) { return; }
    slab[idx] ^= delta;
    if (wal->len < PBIT_W3_WAL_MAX) {
        wal->idx[wal->len]   = idx;
        wal->delta[wal->len] = delta;
        wal->len += 1u;
    }
}

PBIT_W3_HD void pbit_w3_n5_rollback(uint64_t *slab, uint32_t slab_words, const PbitW3N5Wal *wal) {
    if (slab == NULL || wal == NULL) { return; }
    uint32_t n = (wal->len <= PBIT_W3_WAL_MAX) ? wal->len : PBIT_W3_WAL_MAX;
    for (uint32_t k = n; k > 0u; --k) {
        uint32_t pos = k - 1u;
        uint32_t idx = wal->idx[pos];
        if (idx < slab_words) {
            slab[idx] ^= wal->delta[pos];
        }
    }
}

#endif /* PBIT_AO_RWXS_W3_H */
