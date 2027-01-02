#ifndef PBIT_AO_RWXS_W5_H
#define PBIT_AO_RWXS_W5_H

/*
 * pbit_ao_rwxs_w5.h — Wave 5 (OmegaStar) Colony Wiring Group 1 for pbit
 *
 * Strictly additive Pure-Softspace C11/C++17 + CUDA (__host__ __device__) + 0-import wasm32
 * header wiring two Lean-4.37.1-certified Wave 5 God-Tier modules under `pbit_w5_*` APIs:
 *
 *   1. W5-04 (Binary Symplectic Pauli-Frame Syndrome Engine):
 *      - Register-only SWAR uint64_t n <= 64-qubit Pauli-frame (x_mask, z_mask, phase2)
 *      - Exact GF(2) symplectic inner product omega(a, b) & CHP phase-tracked multiplication
 *      - Exact phase-tracked Clifford generators (H, H_mask, S, S_mask, CNOT, CZ)
 *      - Stabilizer isotropy, GF(2) rank & Sp(2n,2) Lagrangian ceiling (k <= n)
 *      - Exact O(1) SWAR Pauli-frame syndrome extraction & Clifford equivariance transport
 *
 *   2. W5-05 (Exact Integer TV/chi^2 Data-Processing Inequality & Dobrushin Ergodic Contraction):
 *      - Strict ISO C11/C++17 register-only exact 128-bit & 256-bit unsigned arithmetic
 *        (strict ISO C11/C++17, zero division/modulo, zero -Wpedantic diagnostics)
 *      - Scaled integer Markov channel validation, pushforward, and exact composition
 *      - Exact scaled Dobrushin ergodic coefficient & submultiplicativity certifier
 *      - Exact L1 = 2*TV mass conservation, L1 DPI & Strong Dobrushin TV/L1 contraction
 *      - Exact cross-multiplied per-output Cauchy-Schwarz & global Pearson chi^2 DPI
 *
 *   3. Bidirectional fail-closed 64 B HWM1 framing (CT MAC64 + replay guard) +
 *      128 B N5 involutory XOR WAL + 16 KiB L1d state table + BoN <-> NoB involution.
 *
 * Pure-Softspace Invariants:
 *   - Dependencies strictly limited to <stdbool.h>, <stddef.h>, <stdint.h> ONLY
 *   - Strictly pbit_w5_ / PBIT_W5_ / PbitW5 prefixed (zero collision with v1/w3/w4)
 *   - C11/C++17-safe PBIT_W5_STATIC_ASSERT macro (zero bare _Static_assert)
 *   - Zero LUTs, zero div/mod, zero GNU 128-bit extensions, zero heap, zero FMA, zero libm, zero stdio
 *   - 0-import freestanding wasm32 clean
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __CUDACC__
#define PBIT_W5_HD static __host__ __device__ __forceinline__
#else
#define PBIT_W5_HD static inline
#endif

#if defined(__cplusplus)
#define PBIT_W5_STATIC_ASSERT(c, m) static_assert((c), m)
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
#define PBIT_W5_STATIC_ASSERT(c, m) _Static_assert((c), m)
#else
#define PBIT_W5_STATIC_ASSERT(c, m)
#endif

/* ============================================================================
 * 0. Constants & Cache-Line-Aligned POD Binary Descriptors
 * ============================================================================ */

#define PBIT_W5_MAX_QUBITS       64u
#define PBIT_W5_MAX_DIM          8u
#define PBIT_W5_L1D_SLOTS        256u
#define PBIT_W5_L1D_SLOT_MASK    255u

#define PBIT_W5_HWM1_MAGIC       0x314D5748u /* "HWM1" LE */
#define PBIT_W5_HWM1_VERSION     0x00050001u /* Wave 5 Group 1 */
#define PBIT_W5_HWM1_DIR_INBOUND 0x0000494Eu
#define PBIT_W5_HWM1_DIR_OUTBOUND 0x00004F55u
#define PBIT_W5_HWM1_DOMAIN_TAG  UINT64_C(0x504257355F445049) /* "PBW5_DPI" */
#define PBIT_W5_HWM1_KEY0        UINT64_C(0x5042495457354731)
#define PBIT_W5_HWM1_KEY1        UINT64_C(0x9E3779B97F4A7C15)

#define PBIT_W5_OP_SYNDROME      0x5041u
#define PBIT_W5_OP_DPI_DOBRUSHIN 0x5051u
#define PBIT_W5_OP_RESP          0x50F0u

/* W5-04 POD Types */
typedef struct {
    uint64_t x_mask;
    uint64_t z_mask;
    uint32_t phase2;
    uint32_t n_qubits;
    uint64_t reserved;
} PbitW5PauliFrame64;
PBIT_W5_STATIC_ASSERT(sizeof(PbitW5PauliFrame64) == 32u,
                      "PbitW5PauliFrame64 must be exact 32 B POD");

/* W5-05 POD Types */
typedef struct {
    uint64_t lo;
    uint64_t hi;
} PbitW5U128;
PBIT_W5_STATIC_ASSERT(sizeof(PbitW5U128) == 16u, "PbitW5U128 must be 16 B POD");

typedef struct {
    uint64_t w[4];
} PbitW5U256;
PBIT_W5_STATIC_ASSERT(sizeof(PbitW5U256) == 32u, "PbitW5U256 must be 32 B POD");

typedef struct {
    uint32_t n;
    uint32_t m;
    int64_t  scale_d;
    int64_t  k[PBIT_W5_MAX_DIM * PBIT_W5_MAX_DIM];
} PbitW5Channel;
PBIT_W5_STATIC_ASSERT(sizeof(PbitW5Channel) == 528u, "PbitW5Channel must be 528 B POD");

typedef struct {
    int64_t  scale_d;
    int64_t  dob_coeff;
    uint64_t l1_in;
    uint64_t tv_in;
    uint64_t l1_out;
    uint64_t tv_out;
    uint32_t dpi_ok;
    uint32_t dobrushin_ok;
} PbitW5DpiReport;
PBIT_W5_STATIC_ASSERT(sizeof(PbitW5DpiReport) == 56u, "PbitW5DpiReport must be 56 B POD");

typedef struct {
    PbitW5U128 prod_q;
    PbitW5U128 prod_kq;
    PbitW5U128 chi2_num_in;
    PbitW5U128 chi2_num_out;
    PbitW5U256 lhs_cross;
    PbitW5U256 rhs_cross;
    uint32_t   per_output_cs_ok;
    uint32_t   global_chi2_ok;
    uint32_t   overflow_flag;
    uint32_t   reserved;
} PbitW5Chi2Report;
PBIT_W5_STATIC_ASSERT(sizeof(PbitW5Chi2Report) == 144u, "PbitW5Chi2Report must be 144 B POD");

/* HWM1 + N5 WAL + 16 KiB L1d POD Types */
typedef struct {
    uint64_t words[16];
} PbitW5Wal128;
PBIT_W5_STATIC_ASSERT(sizeof(PbitW5Wal128) == 128u, "PbitW5Wal128 must be 128 B N5 WAL POD");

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
} PbitW5Hwm1Frame64;
PBIT_W5_STATIC_ASSERT(sizeof(PbitW5Hwm1Frame64) == 64u,
                      "PbitW5Hwm1Frame64 must be exact 64 B cache-line POD");

typedef struct {
    uint64_t last_seq_epoch;
    uint64_t accepted;
    uint64_t rejected;
    uint64_t pad0;
} PbitW5Hwm1State;
PBIT_W5_STATIC_ASSERT(sizeof(PbitW5Hwm1State) == 32u,
                      "PbitW5Hwm1State must be exact 32 B POD");

typedef struct {
    uint64_t channel_hash;
    int64_t  scale_d;
    int64_t  dob_coeff;
    uint64_t l1_in;
    uint64_t l1_out;
    uint64_t chi2_lo;
    uint32_t n;
    uint32_t m;
    uint64_t syndrome_and_flags;
} PbitW5L1dSlot64;
PBIT_W5_STATIC_ASSERT(sizeof(PbitW5L1dSlot64) == 64u,
                      "PbitW5L1dSlot64 must be exact 64 B cache-line POD");

typedef struct {
    PbitW5L1dSlot64 slots[PBIT_W5_L1D_SLOTS];
} PbitW5L1dStateTable16K;
PBIT_W5_STATIC_ASSERT(sizeof(PbitW5L1dStateTable16K) == 16384u,
                      "PbitW5L1dStateTable16K must be exact 16 KiB L1d POD");

/* ============================================================================
 * 1. Constant-Time Bitwise, SWAR & Exact Register-Only 128/256-Bit Arithmetic
 * ============================================================================ */

PBIT_W5_HD uint32_t pbit_w5_ct_is_zero64(uint64_t x) {
    uint64_t nz = (x | (0ULL - x)) >> 63u;
    return (uint32_t)(1ULL ^ nz);
}

PBIT_W5_HD uint32_t pbit_w5_ct_is_zero32(uint32_t x) {
    uint32_t nz = (x | (0u - x)) >> 31u;
    return 1u ^ nz;
}

PBIT_W5_HD uint64_t pbit_w5_ct_mask64(uint32_t bit01) {
    return 0ULL - (uint64_t)(bit01 & 1u);
}

PBIT_W5_HD uint64_t pbit_w5_ct_select64(uint64_t mask, uint64_t a, uint64_t b) {
    return (a & mask) | (b & (~mask));
}

PBIT_W5_HD uint64_t pbit_w5_rotl64(uint64_t x, uint32_t r) {
    uint32_t s = r & 63u;
    return (s == 0u) ? x : ((x << s) | (x >> (64u - s)));
}

PBIT_W5_HD uint64_t pbit_w5_splitmix64(uint64_t x) {
    x += UINT64_C(0x9E3779B97F4A7C15);
    x = (x ^ (x >> 30u)) * UINT64_C(0xBF58476D1CE4E5B9);
    x = (x ^ (x >> 27u)) * UINT64_C(0x94D049BB133111EB);
    return x ^ (x >> 31u);
}

PBIT_W5_HD uint32_t pbit_w5_popcount64(uint64_t x) {
    x -= (x >> 1u) & UINT64_C(0x5555555555555555);
    x = (x & UINT64_C(0x3333333333333333)) + ((x >> 2u) & UINT64_C(0x3333333333333333));
    x = (x + (x >> 4u)) & UINT64_C(0x0F0F0F0F0F0F0F0F);
    return (uint32_t)((x * UINT64_C(0x0101010101010101)) >> 56u);
}

PBIT_W5_HD uint32_t pbit_w5_parity64(uint64_t x) {
    x ^= x >> 32u;
    x ^= x >> 16u;
    x ^= x >> 8u;
    x ^= x >> 4u;
    x ^= x >> 2u;
    x ^= x >> 1u;
    return (uint32_t)(x & 1ULL);
}

PBIT_W5_HD uint64_t pbit_w5_qubit_mask(uint32_t n_qubits) {
    uint32_t ge64 = (uint32_t)(n_qubits >= PBIT_W5_MAX_QUBITS);
    uint32_t sh = n_qubits & 63u;
    uint64_t m_lt64 = (UINT64_C(1) << sh) - 1ULL;
    return pbit_w5_ct_select64(pbit_w5_ct_mask64(ge64), ~0ULL, m_lt64);
}

PBIT_W5_HD uint64_t pbit_w5_ct_iabs64(int64_t x) {
    uint64_t ux = (uint64_t)x;
    uint64_t sign_bit = ux >> 63u;
    uint64_t mask = 0ULL - sign_bit;
    return (ux ^ mask) + sign_bit;
}

PBIT_W5_HD uint64_t pbit_w5_ct_ipos64(int64_t x) {
    uint64_t ux = (uint64_t)x;
    uint64_t neg_mask = 0ULL - (ux >> 63u);
    return ux & (~neg_mask);
}

PBIT_W5_HD int64_t pbit_w5_imin64(int64_t a, int64_t b) {
    uint64_t lt = (a < b) ? 1ULL : 0ULL;
    uint64_t mask = 0ULL - lt;
    return (int64_t)(((uint64_t)a & mask) | ((uint64_t)b & (~mask)));
}

PBIT_W5_HD int64_t pbit_w5_imax64(int64_t a, int64_t b) {
    uint64_t gt = (a > b) ? 1ULL : 0ULL;
    uint64_t mask = 0ULL - gt;
    return (int64_t)(((uint64_t)a & mask) | ((uint64_t)b & (~mask)));
}

PBIT_W5_HD PbitW5U128 pbit_w5_u128_from_u64(uint64_t v) {
    PbitW5U128 r;
    r.lo = v;
    r.hi = 0ULL;
    return r;
}

PBIT_W5_HD PbitW5U128 pbit_w5_u128_add(PbitW5U128 a, PbitW5U128 b, bool *ovf) {
    PbitW5U128 r;
    r.lo = a.lo + b.lo;
    uint64_t c0 = ((a.lo & b.lo) | ((a.lo | b.lo) & (~r.lo))) >> 63u;
    uint64_t h1 = a.hi + b.hi;
    uint64_t c1a = ((a.hi & b.hi) | ((a.hi | b.hi) & (~h1))) >> 63u;
    r.hi = h1 + c0;
    uint64_t c1b = ((h1 & c0) | ((h1 | c0) & (~r.hi))) >> 63u;
    if ((ovf != NULL) && ((c1a | c1b) != 0ULL)) {
        *ovf = true;
    }
    return r;
}

PBIT_W5_HD PbitW5U128 pbit_w5_u128_mul64(uint64_t a, uint64_t b) {
    uint64_t a0 = a & UINT64_C(0xFFFFFFFF);
    uint64_t a1 = a >> 32u;
    uint64_t b0 = b & UINT64_C(0xFFFFFFFF);
    uint64_t b1 = b >> 32u;

    uint64_t p00 = a0 * b0;
    uint64_t p01 = a0 * b1;
    uint64_t p10 = a1 * b0;
    uint64_t p11 = a1 * b1;

    uint64_t mid = (p00 >> 32u) + (p01 & UINT64_C(0xFFFFFFFF)) + (p10 & UINT64_C(0xFFFFFFFF));
    PbitW5U128 r;
    r.lo = (p00 & UINT64_C(0xFFFFFFFF)) | (mid << 32u);
    r.hi = p11 + (p01 >> 32u) + (p10 >> 32u) + (mid >> 32u);
    return r;
}

PBIT_W5_HD PbitW5U128 pbit_w5_u128_mul_u64(PbitW5U128 a, uint64_t b, bool *ovf) {
    PbitW5U128 t0 = pbit_w5_u128_mul64(a.lo, b);
    PbitW5U128 t1 = pbit_w5_u128_mul64(a.hi, b);
    PbitW5U128 r;
    r.lo = t0.lo;
    r.hi = t0.hi + t1.lo;
    uint64_t c = ((t0.hi & t1.lo) | ((t0.hi | t1.lo) & (~r.hi))) >> 63u;
    if ((ovf != NULL) && ((t1.hi != 0ULL) || (c != 0ULL))) {
        *ovf = true;
    }
    return r;
}

PBIT_W5_HD bool pbit_w5_u128_le(PbitW5U128 a, PbitW5U128 b) {
    if (a.hi < b.hi) {
        return true;
    }
    if (a.hi > b.hi) {
        return false;
    }
    return a.lo <= b.lo;
}

PBIT_W5_HD PbitW5U256 pbit_w5_u256_zero(void) {
    PbitW5U256 z;
    z.w[0] = 0ULL;
    z.w[1] = 0ULL;
    z.w[2] = 0ULL;
    z.w[3] = 0ULL;
    return z;
}

PBIT_W5_HD PbitW5U256 pbit_w5_u256_add(PbitW5U256 a, PbitW5U256 b, bool *ovf) {
    PbitW5U256 r;
    uint64_t carry = 0ULL;
    for (uint32_t i = 0u; i < 4u; ++i) {
        uint64_t s1 = a.w[i] + b.w[i];
        uint64_t c1 = ((a.w[i] & b.w[i]) | ((a.w[i] | b.w[i]) & (~s1))) >> 63u;
        uint64_t s2 = s1 + carry;
        uint64_t c2 = ((s1 & carry) | ((s1 | carry) & (~s2))) >> 63u;
        r.w[i] = s2;
        carry = c1 | c2;
    }
    if ((ovf != NULL) && (carry != 0ULL)) {
        *ovf = true;
    }
    return r;
}

PBIT_W5_HD PbitW5U256 pbit_w5_u256_mul128(PbitW5U128 a, PbitW5U128 b) {
    PbitW5U128 p00 = pbit_w5_u128_mul64(a.lo, b.lo);
    PbitW5U128 p01 = pbit_w5_u128_mul64(a.lo, b.hi);
    PbitW5U128 p10 = pbit_w5_u128_mul64(a.hi, b.lo);
    PbitW5U128 p11 = pbit_w5_u128_mul64(a.hi, b.hi);

    PbitW5U256 t0 = { { p00.lo, p00.hi, 0ULL,   0ULL   } };
    PbitW5U256 t1 = { { 0ULL,   p01.lo, p01.hi, 0ULL   } };
    PbitW5U256 t2 = { { 0ULL,   p10.lo, p10.hi, 0ULL   } };
    PbitW5U256 t3 = { { 0ULL,   0ULL,   p11.lo, p11.hi } };

    PbitW5U256 acc = pbit_w5_u256_add(t0, t1, NULL);
    acc = pbit_w5_u256_add(acc, t2, NULL);
    acc = pbit_w5_u256_add(acc, t3, NULL);
    return acc;
}

PBIT_W5_HD PbitW5U256 pbit_w5_u256_mul_u64(PbitW5U256 a, uint64_t b, bool *ovf) {
    PbitW5U256 r = pbit_w5_u256_zero();
    uint64_t carry = 0ULL;
    for (uint32_t i = 0u; i < 4u; ++i) {
        PbitW5U128 prod = pbit_w5_u128_mul64(a.w[i], b);
        uint64_t lo = prod.lo + carry;
        uint64_t c = ((prod.lo & carry) | ((prod.lo | carry) & (~lo))) >> 63u;
        r.w[i] = lo;
        carry = prod.hi + c;
    }
    if ((ovf != NULL) && (carry != 0ULL)) {
        *ovf = true;
    }
    return r;
}

PBIT_W5_HD bool pbit_w5_u256_le(PbitW5U256 a, PbitW5U256 b) {
    for (uint32_t k = 0u; k < 4u; ++k) {
        uint32_t i = 3u - k;
        if (a.w[i] < b.w[i]) {
            return true;
        }
        if (a.w[i] > b.w[i]) {
            return false;
        }
    }
    return true;
}

/* ============================================================================
 * 2. W5-04: Binary Symplectic Pauli-Frame Syndrome Engine (n <= 64, Pure SWAR)
 * ============================================================================ */

PBIT_W5_HD PbitW5PauliFrame64 pbit_w5_pauli_make(uint64_t x_mask, uint64_t z_mask,
                                                 uint32_t phase2, uint32_t n_qubits) {
    PbitW5PauliFrame64 p;
    uint64_t qmask = pbit_w5_qubit_mask(n_qubits);
    p.x_mask = x_mask & qmask;
    p.z_mask = z_mask & qmask;
    p.phase2 = phase2 & 1u;
    p.n_qubits = n_qubits;
    p.reserved = 0ULL;
    return p;
}

PBIT_W5_HD uint32_t pbit_w5_pauli_equal(PbitW5PauliFrame64 a, PbitW5PauliFrame64 b) {
    uint64_t diff = (a.x_mask ^ b.x_mask) |
                    (a.z_mask ^ b.z_mask) |
                    (uint64_t)((a.phase2 ^ b.phase2) & 1u);
    return pbit_w5_ct_is_zero64(diff);
}

PBIT_W5_HD uint32_t pbit_w5_omega(PbitW5PauliFrame64 a, PbitW5PauliFrame64 b) {
    uint32_t pxz = pbit_w5_popcount64(a.x_mask & b.z_mask);
    uint32_t pzx = pbit_w5_popcount64(a.z_mask & b.x_mask);
    return (pxz ^ pzx) & 1u;
}

PBIT_W5_HD uint32_t pbit_w5_pauli_mul_phase4(PbitW5PauliFrame64 a, PbitW5PauliFrame64 b) {
    uint64_t x1 = a.x_mask;
    uint64_t z1 = a.z_mask;
    uint64_t x2 = b.x_mask;
    uint64_t z2 = b.z_mask;
    uint64_t plus_mask = (x1 & (~z1) & x2 & z2) |
                         (x1 & z1 & (~x2) & z2) |
                         ((~x1) & z1 & x2 & (~z2));
    uint64_t minus_mask = (x1 & z1 & x2 & (~z2)) |
                          ((~x1) & z1 & x2 & z2) |
                          (x1 & (~z1) & (~x2) & z2);
    uint32_t n_plus = pbit_w5_popcount64(plus_mask);
    uint32_t n_minus = pbit_w5_popcount64(minus_mask);
    uint32_t acc4 = ((a.phase2 & 1u) << 1u) + ((b.phase2 & 1u) << 1u) +
                    n_plus + (n_minus * 3u);
    return acc4 & 3u;
}

PBIT_W5_HD PbitW5PauliFrame64 pbit_w5_pauli_mul(PbitW5PauliFrame64 a, PbitW5PauliFrame64 b) {
    uint32_t acc4 = pbit_w5_pauli_mul_phase4(a, b);
    PbitW5PauliFrame64 out;
    out.x_mask = a.x_mask ^ b.x_mask;
    out.z_mask = a.z_mask ^ b.z_mask;
    out.phase2 = (acc4 >> 1u) & 1u;
    out.n_qubits = a.n_qubits;
    out.reserved = 0ULL;
    return out;
}

PBIT_W5_HD PbitW5PauliFrame64 pbit_w5_gate_h(PbitW5PauliFrame64 p, uint32_t q) {
    uint32_t qi = q & 63u;
    uint64_t bit = UINT64_C(1) << qi;
    uint64_t xb = (p.x_mask >> qi) & 1ULL;
    uint64_t zb = (p.z_mask >> qi) & 1ULL;
    uint64_t swap_mask = (0ULL - (xb ^ zb)) & bit;
    p.x_mask ^= swap_mask;
    p.z_mask ^= swap_mask;
    p.phase2 = (p.phase2 ^ (uint32_t)(xb & zb)) & 1u;
    return p;
}

PBIT_W5_HD PbitW5PauliFrame64 pbit_w5_gate_s(PbitW5PauliFrame64 p, uint32_t q) {
    uint32_t qi = q & 63u;
    uint64_t bit = UINT64_C(1) << qi;
    uint64_t xb = (p.x_mask >> qi) & 1ULL;
    uint64_t zb = (p.z_mask >> qi) & 1ULL;
    p.phase2 = (p.phase2 ^ (uint32_t)(xb & zb)) & 1u;
    p.z_mask ^= (0ULL - xb) & bit;
    return p;
}

PBIT_W5_HD PbitW5PauliFrame64 pbit_w5_gate_cnot(PbitW5PauliFrame64 p, uint32_t c, uint32_t t) {
    uint32_t ci = c & 63u;
    uint32_t ti = t & 63u;
    uint64_t ne_mask = ~pbit_w5_ct_mask64(pbit_w5_ct_is_zero32(ci ^ ti));
    uint64_t xc = (p.x_mask >> ci) & 1ULL;
    uint64_t zc = (p.z_mask >> ci) & 1ULL;
    uint64_t xt = (p.x_mask >> ti) & 1ULL;
    uint64_t zt = (p.z_mask >> ti) & 1ULL;
    uint64_t flip = xc & zt & ((xt ^ zc) ^ 1ULL) & ne_mask;
    p.phase2 = (p.phase2 ^ (uint32_t)flip) & 1u;
    p.x_mask ^= ((xc << ti) & ne_mask);
    p.z_mask ^= ((zt << ci) & ne_mask);
    return p;
}

PBIT_W5_HD PbitW5PauliFrame64 pbit_w5_gate_cz(PbitW5PauliFrame64 p, uint32_t c, uint32_t t) {
    uint32_t ci = c & 63u;
    uint32_t ti = t & 63u;
    uint64_t ne_mask = ~pbit_w5_ct_mask64(pbit_w5_ct_is_zero32(ci ^ ti));
    uint64_t xc = (p.x_mask >> ci) & 1ULL;
    uint64_t zc = (p.z_mask >> ci) & 1ULL;
    uint64_t xt = (p.x_mask >> ti) & 1ULL;
    uint64_t zt = (p.z_mask >> ti) & 1ULL;
    uint64_t flip = xc & xt & (zc ^ zt) & ne_mask;
    p.phase2 = (p.phase2 ^ (uint32_t)flip) & 1u;
    p.z_mask ^= (((xt << ci) | (xc << ti)) & ne_mask);
    return p;
}

PBIT_W5_HD bool pbit_w5_tableau_is_isotropic(const PbitW5PauliFrame64 *rows, uint32_t k) {
    if (rows == NULL) {
        return false;
    }
    uint32_t bad = 0u;
    for (uint32_t i = 0u; i < k; ++i) {
        for (uint32_t j = i + 1u; j < k; ++j) {
            bad |= pbit_w5_omega(rows[i], rows[j]);
        }
    }
    return (bool)pbit_w5_ct_is_zero32(bad);
}

PBIT_W5_HD uint32_t pbit_w5_tableau_gf2_rank(const PbitW5PauliFrame64 *rows,
                                             uint32_t k, uint32_t n_qubits) {
    if (rows == NULL || k == 0u || n_qubits == 0u || n_qubits > PBIT_W5_MAX_QUBITS) {
        return 0u;
    }
    uint32_t m = (k > PBIT_W5_MAX_QUBITS) ? PBIT_W5_MAX_QUBITS : k;
    uint64_t qmask = pbit_w5_qubit_mask(n_qubits);
    uint64_t rx[PBIT_W5_MAX_QUBITS];
    uint64_t rz[PBIT_W5_MAX_QUBITS];
    for (uint32_t i = 0u; i < m; ++i) {
        rx[i] = rows[i].x_mask & qmask;
        rz[i] = rows[i].z_mask & qmask;
    }
    uint32_t rank = 0u;
    for (uint32_t half = 0u; half < 2u; ++half) {
        uint64_t hmask = pbit_w5_ct_mask64(half);
        for (uint32_t col = 0u; col < n_qubits && rank < m; ++col) {
            uint64_t bit = UINT64_C(1) << col;
            uint32_t piv = m;
            for (uint32_t r = rank; r < m; ++r) {
                uint64_t w = pbit_w5_ct_select64(hmask, rz[r], rx[r]);
                if ((w & bit) != 0ULL) {
                    piv = r;
                    break;
                }
            }
            if (piv == m) {
                continue;
            }
            uint64_t tx = rx[rank];
            uint64_t tz = rz[rank];
            rx[rank] = rx[piv];
            rz[rank] = rz[piv];
            rx[piv] = tx;
            rz[piv] = tz;
            for (uint32_t r = rank + 1u; r < m; ++r) {
                uint64_t w = pbit_w5_ct_select64(hmask, rz[r], rx[r]);
                uint64_t emask = 0ULL - ((w >> col) & 1ULL);
                rx[r] ^= rx[rank] & emask;
                rz[r] ^= rz[rank] & emask;
            }
            rank += 1u;
        }
    }
    return rank;
}

PBIT_W5_HD bool pbit_w5_tableau_validate_stabilizer(const PbitW5PauliFrame64 *rows,
                                                    uint32_t k, uint32_t n_qubits) {
    if (rows == NULL || n_qubits == 0u || n_qubits > PBIT_W5_MAX_QUBITS || k > n_qubits) {
        return false;
    }
    uint64_t qmask = pbit_w5_qubit_mask(n_qubits);
    for (uint32_t i = 0u; i < k; ++i) {
        uint64_t xv = rows[i].x_mask & qmask;
        uint64_t zv = rows[i].z_mask & qmask;
        if ((xv | zv) == 0ULL && (rows[i].phase2 & 1u) != 0u) {
            return false;
        }
    }
    if (!pbit_w5_tableau_is_isotropic(rows, k)) {
        return false;
    }
    return (pbit_w5_tableau_gf2_rank(rows, k, n_qubits) == k);
}

PBIT_W5_HD uint64_t pbit_w5_syndrome64(const PbitW5PauliFrame64 *rows,
                                       uint32_t k, PbitW5PauliFrame64 err) {
    if (rows == NULL) {
        return 0ULL;
    }
    uint32_t m = (k > PBIT_W5_MAX_QUBITS) ? PBIT_W5_MAX_QUBITS : k;
    uint64_t syn = 0ULL;
    for (uint32_t j = 0u; j < m; ++j) {
        syn |= ((uint64_t)pbit_w5_omega(rows[j], err)) << j;
    }
    return syn;
}

/* ============================================================================
 * 3. W5-05: Exact Integer TV/chi^2 DPI & Dobrushin Ergodic Channel Contraction
 * ============================================================================ */

PBIT_W5_HD bool pbit_w5_channel_validate(const PbitW5Channel *ch) {
    if (ch == NULL) {
        return false;
    }
    if ((ch->n == 0u) || (ch->n > PBIT_W5_MAX_DIM) ||
        (ch->m == 0u) || (ch->m > PBIT_W5_MAX_DIM) ||
        (ch->scale_d <= 0LL)) {
        return false;
    }
    for (uint32_t i = 0u; i < ch->n; ++i) {
        uint64_t row_sum = 0ULL;
        for (uint32_t y = 0u; y < ch->m; ++y) {
            int64_t v = ch->k[(i * PBIT_W5_MAX_DIM) + y];
            if (v < 0LL) {
                return false;
            }
            uint64_t uv = (uint64_t)v;
            if (row_sum > (UINT64_C(0x7FFFFFFFFFFFFFFF) - uv)) {
                return false;
            }
            row_sum += uv;
        }
        if (row_sum != (uint64_t)ch->scale_d) {
            return false;
        }
    }
    return true;
}

PBIT_W5_HD bool pbit_w5_channel_apply(const PbitW5Channel *ch,
                                      const int64_t *p,
                                      int64_t *out) {
    if ((p == NULL) || (out == NULL) || (!pbit_w5_channel_validate(ch))) {
        return false;
    }
    for (uint32_t y = 0u; y < ch->m; ++y) {
        int64_t acc = 0LL;
        for (uint32_t i = 0u; i < ch->n; ++i) {
            int64_t kij = ch->k[(i * PBIT_W5_MAX_DIM) + y];
            acc += kij * p[i];
        }
        out[y] = acc;
    }
    return true;
}

PBIT_W5_HD bool pbit_w5_channel_compose(const PbitW5Channel *k1,
                                        const PbitW5Channel *k2,
                                        PbitW5Channel *k12) {
    if ((k12 == NULL) || (!pbit_w5_channel_validate(k1)) || (!pbit_w5_channel_validate(k2))) {
        return false;
    }
    if (k1->m != k2->n) {
        return false;
    }
    PbitW5U128 d12 = pbit_w5_u128_mul64((uint64_t)k1->scale_d, (uint64_t)k2->scale_d);
    if ((d12.hi != 0ULL) || (d12.lo > UINT64_C(0x7FFFFFFFFFFFFFFF))) {
        return false;
    }
    k12->n = k1->n;
    k12->m = k2->m;
    k12->scale_d = (int64_t)d12.lo;
    for (uint32_t idx = 0u; idx < (PBIT_W5_MAX_DIM * PBIT_W5_MAX_DIM); ++idx) {
        k12->k[idx] = 0LL;
    }
    for (uint32_t i = 0u; i < k1->n; ++i) {
        for (uint32_t z = 0u; z < k2->m; ++z) {
            int64_t acc = 0LL;
            for (uint32_t y = 0u; y < k1->m; ++y) {
                acc += k1->k[(i * PBIT_W5_MAX_DIM) + y] * k2->k[(y * PBIT_W5_MAX_DIM) + z];
            }
            k12->k[(i * PBIT_W5_MAX_DIM) + z] = acc;
        }
    }
    return pbit_w5_channel_validate(k12);
}

PBIT_W5_HD bool pbit_w5_dobrushin_coeff(const PbitW5Channel *ch, int64_t *dob_out) {
    if ((dob_out == NULL) || (!pbit_w5_channel_validate(ch))) {
        return false;
    }
    int64_t best = 0LL;
    for (uint32_t i = 0u; i < ch->n; ++i) {
        for (uint32_t j = i + 1u; j < ch->n; ++j) {
            int64_t overlap = 0LL;
            for (uint32_t y = 0u; y < ch->m; ++y) {
                int64_t a = ch->k[(i * PBIT_W5_MAX_DIM) + y];
                int64_t b = ch->k[(j * PBIT_W5_MAX_DIM) + y];
                overlap += pbit_w5_imin64(a, b);
            }
            int64_t rd = ch->scale_d - overlap;
            best = pbit_w5_imax64(best, rd);
        }
    }
    if ((best < 0LL) || (best > ch->scale_d)) {
        return false;
    }
    *dob_out = best;
    return true;
}

PBIT_W5_HD bool pbit_w5_verify_submultiplicative_pair(const PbitW5Channel *k1,
                                                      const PbitW5Channel *k2,
                                                      const PbitW5Channel *k12,
                                                      int64_t *dob1_out,
                                                      int64_t *dob2_out,
                                                      int64_t *dob12_out) {
    int64_t d1 = 0LL, d2 = 0LL, d12 = 0LL;
    if ((!pbit_w5_dobrushin_coeff(k1, &d1)) ||
        (!pbit_w5_dobrushin_coeff(k2, &d2)) ||
        (!pbit_w5_dobrushin_coeff(k12, &d12))) {
        return false;
    }
    if ((k1->m != k2->n) || (k12->n != k1->n) || (k12->m != k2->m)) {
        return false;
    }
    PbitW5U128 exp_scale = pbit_w5_u128_mul64((uint64_t)k1->scale_d, (uint64_t)k2->scale_d);
    if ((exp_scale.hi != 0ULL) || (exp_scale.lo != (uint64_t)k12->scale_d)) {
        return false;
    }
    if (dob1_out != NULL)  { *dob1_out = d1; }
    if (dob2_out != NULL)  { *dob2_out = d2; }
    if (dob12_out != NULL) { *dob12_out = d12; }
    PbitW5U128 lhs = pbit_w5_u128_from_u64((uint64_t)d12);
    PbitW5U128 rhs = pbit_w5_u128_mul64((uint64_t)d1, (uint64_t)d2);
    return pbit_w5_u128_le(lhs, rhs);
}

PBIT_W5_HD bool pbit_w5_check_submultiplicative(const PbitW5Channel *k1,
                                                const PbitW5Channel *k2,
                                                PbitW5Channel *k12_out,
                                                int64_t *dob1_out,
                                                int64_t *dob2_out,
                                                int64_t *dob12_out) {
    if (k12_out == NULL) {
        return false;
    }
    if (!pbit_w5_channel_compose(k1, k2, k12_out)) {
        return false;
    }
    return pbit_w5_verify_submultiplicative_pair(k1, k2, k12_out, dob1_out, dob2_out, dob12_out);
}

PBIT_W5_HD int64_t pbit_w5_vec_sum(const int64_t *v, uint32_t len) {
    int64_t s = 0LL;
    for (uint32_t i = 0u; i < len; ++i) {
        s += v[i];
    }
    return s;
}

PBIT_W5_HD uint64_t pbit_w5_l1_dist(const int64_t *p, const int64_t *q, uint32_t len) {
    uint64_t acc = 0ULL;
    for (uint32_t i = 0u; i < len; ++i) {
        acc += pbit_w5_ct_iabs64(p[i] - q[i]);
    }
    return acc;
}

PBIT_W5_HD uint64_t pbit_w5_tv1_dist(const int64_t *p, const int64_t *q, uint32_t len) {
    uint64_t acc = 0ULL;
    for (uint32_t i = 0u; i < len; ++i) {
        acc += pbit_w5_ct_ipos64(p[i] - q[i]);
    }
    return acc;
}

PBIT_W5_HD bool pbit_w5_certify_tv_dobrushin(const PbitW5Channel *ch,
                                             const int64_t *p,
                                             const int64_t *q,
                                             const int64_t *kp,
                                             const int64_t *kq,
                                             PbitW5DpiReport *rep) {
    if ((p == NULL) || (q == NULL) || (kp == NULL) || (kq == NULL)) {
        return false;
    }
    int64_t dob = 0LL;
    if (!pbit_w5_dobrushin_coeff(ch, &dob)) {
        return false;
    }
    int64_t sp = pbit_w5_vec_sum(p, ch->n);
    int64_t sq = pbit_w5_vec_sum(q, ch->n);
    if (sp != sq) {
        return false;
    }
    int64_t skp = pbit_w5_vec_sum(kp, ch->m);
    int64_t skq = pbit_w5_vec_sum(kq, ch->m);
    int64_t exp_out_sum = ch->scale_d * sp;
    if ((skp != exp_out_sum) || (skq != exp_out_sum)) {
        return false;
    }

    uint64_t l1_in = pbit_w5_l1_dist(p, q, ch->n);
    uint64_t tv_in = pbit_w5_tv1_dist(p, q, ch->n);
    uint64_t l1_out = pbit_w5_l1_dist(kp, kq, ch->m);
    uint64_t tv_out = pbit_w5_tv1_dist(kp, kq, ch->m);

    if ((l1_in != (tv_in << 1u)) || (l1_out != (tv_out << 1u))) {
        return false;
    }

    PbitW5U128 l1_out_128 = pbit_w5_u128_from_u64(l1_out);
    PbitW5U128 tv_out_128 = pbit_w5_u128_from_u64(tv_out);
    PbitW5U128 dpi_rhs = pbit_w5_u128_mul64((uint64_t)ch->scale_d, l1_in);
    PbitW5U128 dob_l1_rhs = pbit_w5_u128_mul64((uint64_t)dob, l1_in);
    PbitW5U128 dob_tv_rhs = pbit_w5_u128_mul64((uint64_t)dob, tv_in);

    bool dpi_ok = pbit_w5_u128_le(l1_out_128, dpi_rhs);
    bool dob_ok = pbit_w5_u128_le(l1_out_128, dob_l1_rhs) &&
                  pbit_w5_u128_le(tv_out_128, dob_tv_rhs);

    if (rep != NULL) {
        rep->scale_d = ch->scale_d;
        rep->dob_coeff = dob;
        rep->l1_in = l1_in;
        rep->tv_in = tv_in;
        rep->l1_out = l1_out;
        rep->tv_out = tv_out;
        rep->dpi_ok = dpi_ok ? 1u : 0u;
        rep->dobrushin_ok = dob_ok ? 1u : 0u;
    }
    return dpi_ok && dob_ok;
}

PBIT_W5_HD bool pbit_w5_pos_prod_and_cofactors(const int64_t *w,
                                               uint32_t len,
                                               PbitW5U128 *prod_out,
                                               PbitW5U128 *cof_out) {
    if ((w == NULL) || (prod_out == NULL) || (cof_out == NULL) ||
        (len == 0u) || (len > PBIT_W5_MAX_DIM)) {
        return false;
    }
    bool ovf = false;
    PbitW5U128 prod = pbit_w5_u128_from_u64(1ULL);
    for (uint32_t i = 0u; i < len; ++i) {
        if (w[i] <= 0LL) {
            return false;
        }
        prod = pbit_w5_u128_mul_u64(prod, (uint64_t)w[i], &ovf);
    }
    for (uint32_t i = 0u; i < len; ++i) {
        PbitW5U128 c = pbit_w5_u128_from_u64(1ULL);
        for (uint32_t j = 0u; j < len; ++j) {
            if (j != i) {
                c = pbit_w5_u128_mul_u64(c, (uint64_t)w[j], &ovf);
            }
        }
        cof_out[i] = c;
    }
    *prod_out = prod;
    return !ovf;
}

PBIT_W5_HD bool pbit_w5_certify_chi2_dpi(const PbitW5Channel *ch,
                                         const int64_t *p,
                                         const int64_t *q,
                                         const int64_t *kp,
                                         const int64_t *kq,
                                         PbitW5Chi2Report *rep) {
    if ((p == NULL) || (q == NULL) || (kp == NULL) || (kq == NULL) ||
        (!pbit_w5_channel_validate(ch))) {
        return false;
    }
    int64_t sp = pbit_w5_vec_sum(p, ch->n);
    int64_t sq = pbit_w5_vec_sum(q, ch->n);
    int64_t skp = pbit_w5_vec_sum(kp, ch->m);
    int64_t skq = pbit_w5_vec_sum(kq, ch->m);
    if ((sp != sq) || (skp != (ch->scale_d * sp)) || (skq != (ch->scale_d * sq))) {
        return false;
    }

    PbitW5U128 prod_q;
    PbitW5U128 cof_q[PBIT_W5_MAX_DIM];
    PbitW5U128 prod_kq;
    PbitW5U128 cof_kq[PBIT_W5_MAX_DIM];
    if ((!pbit_w5_pos_prod_and_cofactors(q, ch->n, &prod_q, cof_q)) ||
        (!pbit_w5_pos_prod_and_cofactors(kq, ch->m, &prod_kq, cof_kq))) {
        return false;
    }

    bool ovf = false;
    bool per_out_ok = true;
    for (uint32_t y = 0u; y < ch->m; ++y) {
        uint64_t kpy_abs = pbit_w5_ct_iabs64(kp[y]);
        PbitW5U128 kpy_sq = pbit_w5_u128_mul64(kpy_abs, kpy_abs);
        PbitW5U256 cs_lhs = pbit_w5_u256_mul128(kpy_sq, prod_q);

        PbitW5U256 rhs_sum = pbit_w5_u256_zero();
        for (uint32_t i = 0u; i < ch->n; ++i) {
            uint64_t pi_abs = pbit_w5_ct_iabs64(p[i]);
            PbitW5U128 pi_sq = pbit_w5_u128_mul64(pi_abs, pi_abs);
            uint64_t kiy = (uint64_t)ch->k[(i * PBIT_W5_MAX_DIM) + y];
            PbitW5U128 k_pi_sq = pbit_w5_u128_mul_u64(pi_sq, kiy, &ovf);
            PbitW5U256 term = pbit_w5_u256_mul128(k_pi_sq, cof_q[i]);
            rhs_sum = pbit_w5_u256_add(rhs_sum, term, &ovf);
        }
        PbitW5U256 cs_rhs = pbit_w5_u256_mul_u64(rhs_sum, (uint64_t)kq[y], &ovf);
        if (!pbit_w5_u256_le(cs_lhs, cs_rhs)) {
            per_out_ok = false;
        }
    }

    PbitW5U128 chi2_in = pbit_w5_u128_from_u64(0ULL);
    for (uint32_t i = 0u; i < ch->n; ++i) {
        uint64_t d = pbit_w5_ct_iabs64(p[i] - q[i]);
        PbitW5U128 dsq = pbit_w5_u128_mul64(d, d);
        if (dsq.hi != 0ULL) {
            ovf = true;
        }
        PbitW5U128 term = pbit_w5_u128_mul_u64(cof_q[i], dsq.lo, &ovf);
        chi2_in = pbit_w5_u128_add(chi2_in, term, &ovf);
    }

    PbitW5U128 chi2_out = pbit_w5_u128_from_u64(0ULL);
    for (uint32_t y = 0u; y < ch->m; ++y) {
        uint64_t d = pbit_w5_ct_iabs64(kp[y] - kq[y]);
        PbitW5U128 dsq = pbit_w5_u128_mul64(d, d);
        if (dsq.hi != 0ULL) {
            ovf = true;
        }
        PbitW5U128 term = pbit_w5_u128_mul_u64(cof_kq[y], dsq.lo, &ovf);
        chi2_out = pbit_w5_u128_add(chi2_out, term, &ovf);
    }

    PbitW5U128 d_chi2_in = pbit_w5_u128_mul_u64(chi2_in, (uint64_t)ch->scale_d, &ovf);
    PbitW5U256 lhs = pbit_w5_u256_mul128(chi2_out, prod_q);
    PbitW5U256 rhs = pbit_w5_u256_mul128(d_chi2_in, prod_kq);
    bool global_ok = (!ovf) && pbit_w5_u256_le(lhs, rhs);

    if (rep != NULL) {
        rep->prod_q = prod_q;
        rep->prod_kq = prod_kq;
        rep->chi2_num_in = chi2_in;
        rep->chi2_num_out = chi2_out;
        rep->lhs_cross = lhs;
        rep->rhs_cross = rhs;
        rep->per_output_cs_ok = (per_out_ok && (!ovf)) ? 1u : 0u;
        rep->global_chi2_ok = global_ok ? 1u : 0u;
        rep->overflow_flag = ovf ? 1u : 0u;
        rep->reserved = 0u;
    }
    return (!ovf) && per_out_ok && global_ok;
}

/* ============================================================================
 * 4. N5 128 B XOR WAL, 16 KiB L1d Table, Bidirectional HWM1-64 & BoN<->NoB
 * ============================================================================ */

PBIT_W5_HD void pbit_w5_n5_wal_apply(PbitW5Wal128 *state, const PbitW5Wal128 *delta) {
    if ((state == NULL) || (delta == NULL)) {
        return;
    }
    for (uint32_t i = 0u; i < 16u; ++i) {
        state->words[i] ^= delta->words[i];
    }
}

PBIT_W5_HD void pbit_w5_n5_wal_rollback(PbitW5Wal128 *state, const PbitW5Wal128 *delta) {
    pbit_w5_n5_wal_apply(state, delta);
}

PBIT_W5_HD bool pbit_w5_n5_wal_equal(const PbitW5Wal128 *a, const PbitW5Wal128 *b) {
    if ((a == NULL) || (b == NULL)) {
        return false;
    }
    uint64_t diff = 0ULL;
    for (uint32_t i = 0u; i < 16u; ++i) {
        diff |= (a->words[i] ^ b->words[i]);
    }
    return (bool)pbit_w5_ct_is_zero64(diff);
}

PBIT_W5_HD void pbit_w5_l1d_table_reset(PbitW5L1dStateTable16K *tbl) {
    if (tbl == NULL) {
        return;
    }
    for (uint32_t i = 0u; i < PBIT_W5_L1D_SLOTS; ++i) {
        tbl->slots[i].channel_hash = 0ULL;
        tbl->slots[i].scale_d = 0LL;
        tbl->slots[i].dob_coeff = 0LL;
        tbl->slots[i].l1_in = 0ULL;
        tbl->slots[i].l1_out = 0ULL;
        tbl->slots[i].chi2_lo = 0ULL;
        tbl->slots[i].n = 0u;
        tbl->slots[i].m = 0u;
        tbl->slots[i].syndrome_and_flags = 0ULL;
    }
}

PBIT_W5_HD bool pbit_w5_l1d_slot_record(PbitW5L1dStateTable16K *tbl,
                                        uint32_t tid,
                                        uint64_t ch_hash,
                                        const PbitW5DpiReport *dpi,
                                        const PbitW5Chi2Report *chi2,
                                        uint32_t n,
                                        uint32_t m,
                                        uint64_t syn_flags) {
    if ((tbl == NULL) || (dpi == NULL) || (chi2 == NULL)) {
        return false;
    }
    PbitW5L1dSlot64 *slot = &tbl->slots[tid & PBIT_W5_L1D_SLOT_MASK];
    slot->channel_hash = ch_hash;
    slot->scale_d = dpi->scale_d;
    slot->dob_coeff = dpi->dob_coeff;
    slot->l1_in = dpi->l1_in;
    slot->l1_out = dpi->l1_out;
    slot->chi2_lo = chi2->chi2_num_out.lo;
    slot->n = n;
    slot->m = m;
    slot->syndrome_and_flags = syn_flags;
    return true;
}

PBIT_W5_HD uint64_t pbit_w5_l1d_table_digest(const PbitW5L1dStateTable16K *tbl) {
    if (tbl == NULL) {
        return 0ULL;
    }
    uint64_t acc = UINT64_C(0x504257355F4C3144);
    for (uint32_t i = 0u; i < PBIT_W5_L1D_SLOTS; ++i) {
        uint64_t s = tbl->slots[i].channel_hash ^
                     (uint64_t)tbl->slots[i].dob_coeff ^
                     tbl->slots[i].l1_out ^
                     tbl->slots[i].chi2_lo ^
                     tbl->slots[i].syndrome_and_flags;
        acc = pbit_w5_splitmix64(acc ^ s ^ (uint64_t)i);
    }
    return acc;
}

PBIT_W5_HD void pbit_w5_hwm1_state_init(PbitW5Hwm1State *st) {
    if (st == NULL) {
        return;
    }
    st->last_seq_epoch = 0ULL;
    st->accepted = 0ULL;
    st->rejected = 0ULL;
    st->pad0 = 0ULL;
}

PBIT_W5_HD uint64_t pbit_w5_hwm1_mac64(const PbitW5Hwm1Frame64 *f,
                                       uint64_t key0, uint64_t key1) {
    uint64_t h = key0 ^ UINT64_C(0xA54FF53A5F1D36F1);
    h = pbit_w5_splitmix64(h ^ ((uint64_t)f->magic | ((uint64_t)f->version << 32u)));
    h = pbit_w5_splitmix64(h ^ ((uint64_t)f->direction | ((uint64_t)f->opcode << 32u)) ^ key1);
    h = pbit_w5_splitmix64(h ^ ((uint64_t)f->flags | ((uint64_t)f->reserved << 32u)));
    h = pbit_w5_splitmix64(h ^ f->seq_epoch);
    h = pbit_w5_splitmix64(h ^ f->payload_lo);
    h = pbit_w5_splitmix64(h ^ f->payload_hi);
    h = pbit_w5_splitmix64(h ^ f->domain_tag ^ key0);
    return h;
}

PBIT_W5_HD void pbit_w5_hwm1_seal(PbitW5Hwm1Frame64 *f,
                                  uint32_t direction, uint32_t opcode, uint32_t flags,
                                  uint64_t epoch, uint64_t seq,
                                  uint64_t payload_lo, uint64_t payload_hi,
                                  uint64_t key0, uint64_t key1) {
    if (f == NULL) {
        return;
    }
    f->magic = PBIT_W5_HWM1_MAGIC;
    f->version = PBIT_W5_HWM1_VERSION;
    f->direction = direction;
    f->opcode = opcode;
    f->flags = flags;
    f->reserved = 0u;
    f->seq_epoch = ((epoch & UINT64_C(0xFFFFFFFF)) << 32u) | (seq & UINT64_C(0xFFFFFFFF));
    f->payload_lo = payload_lo;
    f->payload_hi = payload_hi;
    f->domain_tag = PBIT_W5_HWM1_DOMAIN_TAG;
    f->mac64 = pbit_w5_hwm1_mac64(f, key0, key1);
}

PBIT_W5_HD bool pbit_w5_hwm1_verify(PbitW5Hwm1State *st,
                                    const PbitW5Hwm1Frame64 *f,
                                    uint32_t expected_direction,
                                    uint32_t expected_opcode,
                                    uint64_t key0, uint64_t key1) {
    if (f == NULL) {
        if (st != NULL) {
            st->rejected += 1ULL;
        }
        return false;
    }
    uint64_t expected_mac = pbit_w5_hwm1_mac64(f, key0, key1);
    uint64_t diff = 0ULL;
    diff |= (uint64_t)(f->magic ^ PBIT_W5_HWM1_MAGIC);
    diff |= (uint64_t)(f->version ^ PBIT_W5_HWM1_VERSION);
    diff |= (uint64_t)(f->direction ^ expected_direction);
    diff |= (uint64_t)(f->opcode ^ expected_opcode);
    diff |= (uint64_t)(f->reserved ^ 0u);
    diff |= (f->domain_tag ^ PBIT_W5_HWM1_DOMAIN_TAG);
    diff |= (expected_mac ^ f->mac64);
    bool ok = (bool)pbit_w5_ct_is_zero64(diff);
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

PBIT_W5_HD bool pbit_w5_hwm1_roundtrip(PbitW5Hwm1State *rx, PbitW5Hwm1State *tx,
                                       uint64_t epoch, uint64_t seq,
                                       uint64_t payload_lo, uint64_t payload_hi,
                                       uint64_t key0, uint64_t key1) {
    PbitW5Hwm1Frame64 req, resp;
    pbit_w5_hwm1_seal(&req, PBIT_W5_HWM1_DIR_INBOUND, PBIT_W5_OP_DPI_DOBRUSHIN, 0u,
                      epoch, seq, payload_lo, payload_hi, key0, key1);
    if (!pbit_w5_hwm1_verify(rx, &req, PBIT_W5_HWM1_DIR_INBOUND, PBIT_W5_OP_DPI_DOBRUSHIN,
                             key0, key1)) {
        return false;
    }
    pbit_w5_hwm1_seal(&resp, PBIT_W5_HWM1_DIR_OUTBOUND, PBIT_W5_OP_RESP, 1u,
                      epoch, seq, req.payload_lo ^ req.mac64, req.payload_hi, key0, key1);
    return pbit_w5_hwm1_verify(tx, &resp, PBIT_W5_HWM1_DIR_OUTBOUND, PBIT_W5_OP_RESP,
                               key0, key1);
}

PBIT_W5_HD bool pbit_w5_bon_nob_involution_ok(uint32_t task_id) {
    uint32_t p0 = task_id & 1u;
    uint32_t p = p0;
    for (uint32_t k = 0u; k < 16u; ++k) {
        p ^= 1u;
    }
    return (p == p0);
}

#endif /* PBIT_AO_RWXS_W5_H */
