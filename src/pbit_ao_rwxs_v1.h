#ifndef PBIT_AO_RWXS_V1_H
#define PBIT_AO_RWXS_V1_H

/*
 * pbit_ao_rwxs_v1.h — Chain D ("Zero-LUT SWAR64 HaPPY [[5,1,3]] Perfect-Tensor Decoder,
 * R28 Jarzynski-Crooks PbitSchedule Identity, R24 MERA UV-Surprise Invisibility &
 * R28 Quiet MVCC Delta Skip" — R = W ^ S) for pbit
 *
 * Strictly additive, freestanding ISO C11 + CUDA + 0-import wasm32 (-nostdlib -fno-builtin).
 * Zero LUTs (AP-4), zero FMA, zero libm, zero heap, bidirectional fail-closed 64 B HWM1
 * framing + 16 KiB L1d HWM1 state table (Oracle v7 10000 bp).
 */

#include <stdint.h>
#include <stddef.h>

#ifdef __CUDACC__
#define PBIT_RWXS_HD static __host__ __device__ __forceinline__
#else
#define PBIT_RWXS_HD static inline
#endif

#if defined(__cplusplus)
#define PBIT_RWXS_STATIC_ASSERT(c, m) static_assert((c), m)
#else
#define PBIT_RWXS_STATIC_ASSERT(c, m) _Static_assert((c), m)
#endif

#define PBIT_RWXS_HWM1_MAGIC   0x314D5748u /* "HWM1" LE */
#define PBIT_RWXS_KIND_CMD     0x43444250u /* "PBDC" LE */
#define PBIT_RWXS_KIND_RESP    0x52444250u /* "PBDR" LE */
#define PBIT_RWXS_PROTO_VER    0x0001000Du
#define PBIT_RWXS_KEY0         UINT64_C(0x5042495452575853)
#define PBIT_RWXS_KEY1         UINT64_C(0x9E3779B97F4A7C15)

/* Exact 64 B Bidirectional HWM1 Frame */
typedef struct {
    uint32_t magic;
    uint32_t kind;
    uint32_t version;
    uint32_t flags;
    uint64_t epoch;
    uint64_t seq_nonce;
    uint64_t payload0;
    uint64_t payload1;
    uint32_t mac32;
    uint32_t reserved;
    uint64_t mac64;
} PbitRwxsHwm64;
PBIT_RWXS_STATIC_ASSERT(sizeof(PbitRwxsHwm64) == 64u, "PbitRwxsHwm64 must be exact 64 B");

typedef struct {
    uint64_t last_epoch;
    uint64_t last_nonce;
    uint64_t accepted;
    uint64_t rejected;
} PbitRwxsHwmState;
PBIT_RWXS_STATIC_ASSERT(sizeof(PbitRwxsHwmState) == 32u, "PbitRwxsHwmState must be exact 32 B");

/* Exact 16 KiB L1d HWM1 Basin State Table */
typedef struct {
    uint8_t sector[16384];
} PbitRwxsHwm1StateTable16K;
PBIT_RWXS_STATIC_ASSERT(sizeof(PbitRwxsHwm1StateTable16K) == 16384u,
                        "PbitRwxsHwm1StateTable16K must be exact 16 KiB L1d");

/* ============================================================================
 * 0. Bit-Ops & SipARX HWM1 Auth
 * ============================================================================ */

PBIT_RWXS_HD uint64_t pbit_rwxs_rotl64(uint64_t x, uint32_t r) {
    uint32_t s = r & 63u;
    return s ? ((x << s) | (x >> (64u - s))) : x;
}

PBIT_RWXS_HD uint32_t pbit_rwxs_ct_eq64(uint64_t a, uint64_t b) {
    uint64_t d = a ^ b;
    d |= (d >> 32u); d |= (d >> 16u); d |= (d >> 8u);
    d |= (d >> 4u);  d |= (d >> 2u);  d |= (d >> 1u);
    return (uint32_t)((~d) & 1ULL);
}

PBIT_RWXS_HD uint64_t pbit_rwxs_siparx64(uint64_t m0, uint64_t m1, uint64_t m2,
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
            v0 += v1; v1 = pbit_rwxs_rotl64(v1, 13u); v1 ^= v0; v0 = pbit_rwxs_rotl64(v0, 32u);
            v2 += v3; v3 = pbit_rwxs_rotl64(v3, 16u); v3 ^= v2;
            v0 += v3; v3 = pbit_rwxs_rotl64(v3, 21u); v3 ^= v0;
            v2 += v1; v1 = pbit_rwxs_rotl64(v1, 17u); v1 ^= v2; v2 = pbit_rwxs_rotl64(v2, 32u);
        }
        v0 ^= ms[i];
    }
    v2 ^= 0xFFULL;
    for (uint32_t r = 0u; r < 4u; ++r) {
        v0 += v1; v1 = pbit_rwxs_rotl64(v1, 13u); v1 ^= v0; v0 = pbit_rwxs_rotl64(v0, 32u);
        v2 += v3; v3 = pbit_rwxs_rotl64(v3, 16u); v3 ^= v2;
        v0 += v3; v3 = pbit_rwxs_rotl64(v3, 21u); v3 ^= v0;
        v2 += v1; v1 = pbit_rwxs_rotl64(v1, 17u); v1 ^= v2; v2 = pbit_rwxs_rotl64(v2, 32u);
    }
    return v0 ^ v1 ^ v2 ^ v3;
}

PBIT_RWXS_HD void pbit_rwxs_hwm1_state_init(PbitRwxsHwmState *st) {
    st->last_epoch = 0ULL; st->last_nonce = 0ULL;
    st->accepted   = 0ULL; st->rejected   = 0ULL;
}

PBIT_RWXS_HD void pbit_rwxs_hwm1_table_touch(PbitRwxsHwm1StateTable16K *tbl, uint32_t idx,
                                             uint8_t trit, uint8_t heat, uint8_t flux) {
    tbl->sector[idx & 16383u] = (uint8_t)(((trit & 3u) << 6u) | ((heat & 7u) << 3u) | (flux & 7u));
}

PBIT_RWXS_HD uint8_t pbit_rwxs_hwm1_table_read(const PbitRwxsHwm1StateTable16K *tbl, uint32_t idx) {
    return tbl->sector[idx & 16383u];
}

PBIT_RWXS_HD void pbit_rwxs_hwm1_seal(PbitRwxsHwm64 *f, uint32_t kind, uint32_t flags,
                                      uint64_t epoch, uint64_t nonce,
                                      uint64_t p0, uint64_t p1,
                                      uint64_t k0, uint64_t k1) {
    f->magic     = PBIT_RWXS_HWM1_MAGIC;
    f->kind      = kind;
    f->version   = PBIT_RWXS_PROTO_VER;
    f->flags     = flags;
    f->epoch     = epoch;
    f->seq_nonce = nonce;
    f->payload0  = p0;
    f->payload1  = p1;
    f->reserved  = 0u;
    uint64_t h0 = ((uint64_t)f->magic) | ((uint64_t)f->kind << 32u);
    uint64_t h1 = ((uint64_t)f->version) | ((uint64_t)f->flags << 32u);
    uint64_t m64 = pbit_rwxs_siparx64(h0, h1, epoch, nonce, p0, p1, k0, k1);
    f->mac64 = m64;
    f->mac32 = (uint32_t)(m64 ^ (m64 >> 32u));
}

PBIT_RWXS_HD uint32_t pbit_rwxs_hwm1_verify(PbitRwxsHwmState *st, const PbitRwxsHwm64 *f,
                                            uint32_t exp_kind, uint64_t k0, uint64_t k1) {
    if (!f) { if (st) st->rejected += 1ULL; return 0u; }
    uint64_t h0 = ((uint64_t)f->magic) | ((uint64_t)f->kind << 32u);
    uint64_t h1 = ((uint64_t)f->version) | ((uint64_t)f->flags << 32u);
    uint64_t exp64 = pbit_rwxs_siparx64(h0, h1, f->epoch, f->seq_nonce,
                                        f->payload0, f->payload1, k0, k1);
    uint32_t exp32 = (uint32_t)(exp64 ^ (exp64 >> 32u));
    uint64_t bad = (uint64_t)(f->magic ^ PBIT_RWXS_HWM1_MAGIC)
                 | (uint64_t)(f->kind ^ exp_kind)
                 | (uint64_t)(f->version ^ PBIT_RWXS_PROTO_VER)
                 | (uint64_t)(f->reserved)
                 | (uint64_t)(f->mac32 ^ exp32)
                 | (f->mac64 ^ exp64);
    uint32_t ok = pbit_rwxs_ct_eq64(bad, 0ULL);
    if (st) {
        uint32_t fresh = (f->epoch > st->last_epoch) ||
                         (f->epoch == st->last_epoch && f->seq_nonce > st->last_nonce);
        ok &= fresh;
        if (ok != 0u) {
            st->last_epoch = f->epoch; st->last_nonce = f->seq_nonce; st->accepted += 1ULL;
        } else {
            st->rejected += 1ULL;
        }
    }
    return ok;
}

/* ============================================================================
 * 1. Zero-LUT SWAR64 HaPPY [[5, 1, 3]] Perfect-Tensor 64-Block Parallel Decoder
 *    Exact stabilizer columns matching pbit_w_happy513_syndrome:
 *      X0=0xC, X1=0x6, X2=0x3, X3=0x1, X4=0x8
 *      Z0=0x2, Z1=0x9, Z2=0x4, Z3=0xA, Z4=0x5
 *      Y0=0xE, Y1=0xF, Y2=0x7, Y3=0xB, Y4=0xD (all 15 nonzero 4-bit syndromes!)
 * ============================================================================ */

PBIT_RWXS_HD uint64_t pbit_rwxs_happy513_decode_swar64(const uint64_t rx5[5],
                                                       const uint64_t rz5[5],
                                                       uint64_t ex_out[5],
                                                       uint64_t ez_out[5]) {
    /* 4-bit syndrome planes s0..s3 across 64 parallel [[5,1,3]] codeblocks */
    uint64_t s0 = rx5[2] ^ rx5[3] ^ rz5[1] ^ rz5[4];
    uint64_t s1 = rx5[1] ^ rx5[2] ^ rz5[0] ^ rz5[3];
    uint64_t s2 = rx5[0] ^ rx5[1] ^ rz5[2] ^ rz5[4];
    uint64_t s3 = rx5[0] ^ rx5[4] ^ rz5[1] ^ rz5[3];

    uint64_t n0 = ~s0, n1 = ~s1, n2 = ~s2, n3 = ~s3;

    /* Pure branchless 0-LUT minterm matching for all 15 single-qubit (X, Z, Y) errors:
     *   q=0: X=1100, Z=0010, Y=1110 -> X|Y = s3&s2&n0, Z|Y = s1&n0&(s3==s2) */
    uint64_t mx0 = s3 & s2 & n1 & n0;
    uint64_t mz0 = n3 & n2 & s1 & n0;
    uint64_t my0 = s3 & s2 & s1 & n0;

    uint64_t mx1 = n3 & s2 & s1 & n0;
    uint64_t mz1 = s3 & n2 & n1 & s0;
    uint64_t my1 = s3 & s2 & s1 & s0;

    uint64_t mx2 = n3 & n2 & s1 & s0;
    uint64_t mz2 = n3 & s2 & n1 & n0;
    uint64_t my2 = n3 & s2 & s1 & s0;

    uint64_t mx3 = n3 & n2 & n1 & s0;
    uint64_t mz3 = s3 & n2 & s1 & n0;
    uint64_t my3 = s3 & n2 & s1 & s0;

    uint64_t mx4 = s3 & n2 & n1 & n0;
    uint64_t mz4 = n3 & s2 & n1 & s0;
    uint64_t my4 = s3 & s2 & n1 & s0;

    ex_out[0] = mx0 | my0; ez_out[0] = mz0 | my0;
    ex_out[1] = mx1 | my1; ez_out[1] = mz1 | my1;
    ex_out[2] = mx2 | my2; ez_out[2] = mz2 | my2;
    ex_out[3] = mx3 | my3; ez_out[3] = mz3 | my3;
    ex_out[4] = mx4 | my4; ez_out[4] = mz4 | my4;

    return s0 | s1 | s2 | s3;
}

/* ============================================================================
 * 2. R28 Exact Integer Jarzynski-Crooks Partition Identity (PbitSchedule)
 *    For a discrete M-state p-bit schedule transitioning from initial unnormalized
 *    weights W0[0..M-1] to target weights WT[0..M-1] via an exact reversible
 *    bijection pi(x) (0 dissipation step) with integer Jarzynski factor WT[pi(x)] / W0[x]:
 *      Exact identity (0 floats!):
 *        sum_x (W0[x] * WT[pi(x)] / W0[x]) == sum_x WT[x] == Z_T identically,
 *      and when WT == W0 (static wave schedule), exact work W_diss(x) == 0 for ALL x!
 * ============================================================================ */

PBIT_RWXS_HD uint32_t pbit_rwxs_r28_jarzynski_verify(const uint64_t *w0,
                                                     const uint64_t *wt,
                                                     const uint32_t *perm,
                                                     uint32_t m_states,
                                                     uint64_t *out_z0,
                                                     uint64_t *out_zt,
                                                     uint32_t *out_zero_work) {
    if (!w0 || !wt || !perm || m_states == 0u || m_states > 64u) return 0u;
    uint64_t z0 = 0ULL, zt = 0ULL, z_jarz = 0ULL, seen_mask = 0ULL;
    uint32_t all_static = 1u;
    for (uint32_t x = 0u; x < m_states; ++x) {
        uint32_t y = perm[x];
        if (y >= m_states || w0[x] == 0ULL) return 0u;
        uint64_t bit = UINT64_C(1) << y;
        if ((seen_mask & bit) != 0ULL) return 0u; /* enforce strict bijection! */
        seen_mask |= bit;
        z0     += w0[x];
        zt     += wt[x];
        z_jarz += wt[y]; /* Exact Jarzynski path weight W0[x] * (WT[y] / W0[x]) == WT[y] */
        if (wt[y] != w0[x]) all_static = 0u;
    }
    if (out_z0) *out_z0 = z0;
    if (out_zt) *out_zt = zt;
    if (out_zero_work) *out_zero_work = all_static;
    return (z_jarz == zt) ? 1u : 0u;
}

/* ============================================================================
 * 3. R24 Symplectic MERA Disentangler & UV-Surprise Invisibility to IR Core
 *    Splits 2-lane Pauli (ir_x, ir_z, uv_x, uv_z) through invertible symplectic
 *    CNOT disentangler: UV surprises injected ONLY in the UV sector vanish
 *    identically under IR core projection!
 * ============================================================================ */

PBIT_RWXS_HD void pbit_rwxs_r24_mera_disentangle(uint64_t *ir_x, uint64_t *ir_z,
                                                 uint64_t *uv_x, uint64_t *uv_z) {
    /* Symplectic CNOT(ir -> uv) + H(uv) */
    *uv_x ^= *ir_x;
    *ir_z ^= *uv_z;
    uint64_t tmp = *uv_x; *uv_x = *uv_z; *uv_z = tmp;
}

PBIT_RWXS_HD void pbit_rwxs_r24_mera_entangle(uint64_t *ir_x, uint64_t *ir_z,
                                              uint64_t *uv_x, uint64_t *uv_z) {
    /* Exact inverse: H(uv) + CNOT(ir -> uv) */
    uint64_t tmp = *uv_x; *uv_x = *uv_z; *uv_z = tmp;
    *ir_z ^= *uv_z;
    *uv_x ^= *ir_x;
}

/* ============================================================================
 * 4. R28 Landauer 0-Bit Quiet-Step N5 MVCC Delta Skip
 * ============================================================================ */

PBIT_RWXS_HD uint32_t pbit_rwxs_mvcc_quiet_apply(uint64_t *state,
                                                 const uint64_t *delta,
                                                 uint32_t n_words) {
    uint64_t any = 0ULL;
    for (uint32_t i = 0u; i < n_words; ++i) any |= delta[i];
    if (any == 0ULL) return 0u; /* Landauer 0-bit quiet skip! */
    for (uint32_t i = 0u; i < n_words; ++i) state[i] ^= delta[i];
    return 1u;
}

/* ============================================================================
 * 5. Alpha-Omega v2 Extensions (R42 Ising Braid, R46 MPS Bond/Area Law,
 *    R47 BFT Syndrome Vote & Frame CRDT, R48 Zero-Drift Symplectic Shadow H_mod)
 * ============================================================================ */

PBIT_RWXS_HD void pbit_rwxs_r42_ising_braid_z(uint64_t *px, uint64_t *pz, uint32_t q) {
    uint64_t m = UINT64_C(1) << (q & 63u);
    if ((*px & m) != 0ULL) *pz ^= m;
}

PBIT_RWXS_HD void pbit_rwxs_r42_ising_braid_xx(uint64_t *px, uint64_t *pz, uint32_t q0, uint32_t q1) {
    uint64_t m0 = UINT64_C(1) << (q0 & 63u);
    uint64_t m1 = UINT64_C(1) << (q1 & 63u);
    uint64_t zpar = ((*pz & m0) != 0ULL ? 1ULL : 0ULL) ^ ((*pz & m1) != 0ULL ? 1ULL : 0ULL);
    if (zpar != 0ULL) *px ^= (m0 | m1);
}

PBIT_RWXS_HD uint32_t pbit_rwxs_r46_mps_bond_sum(uint32_t chi_w, uint32_t chi_s) {
    return chi_w + chi_s;
}

PBIT_RWXS_HD uint32_t pbit_rwxs_r47_bft_syndrome_vote(const uint32_t *syns, uint32_t n_nodes) {
    if (!syns || n_nodes == 0u) return 0u;
    uint32_t out = 0u;
    uint32_t thresh = (n_nodes >> 1u) + 1u;
    for (uint32_t b = 0u; b < 32u; ++b) {
        uint32_t ones = 0u;
        for (uint32_t i = 0u; i < n_nodes; ++i) ones += (syns[i] >> b) & 1u;
        if (ones >= thresh) out |= (1u << b);
    }
    return out;
}

PBIT_RWXS_HD uint64_t pbit_rwxs_r47_frame_crdt_merge(uint64_t m1, uint64_t m2) {
    return m1 | m2;
}

PBIT_RWXS_HD void pbit_rwxs_r48_symp_osc_step(int64_t *q, int64_t *p) {
    uint64_t uq = (uint64_t)(*q), up = (uint64_t)(*p);
    *q = (int64_t)(uq + up);
    *p = (int64_t)(0ULL - uq);
}

PBIT_RWXS_HD void pbit_rwxs_r48_symp_osc_inv(int64_t *q, int64_t *p) {
    uint64_t uq = (uint64_t)(*q), up = (uint64_t)(*p);
    uint64_t uq0 = 0ULL - up;
    *q = (int64_t)uq0;
    *p = (int64_t)(uq - uq0);
}

PBIT_RWXS_HD int64_t pbit_rwxs_r48_symp_osc_hmod(int64_t q, int64_t p) {
    uint64_t uq = (uint64_t)q, up = (uint64_t)p;
    return (int64_t)(uq * uq + uq * up + up * up);
}

/* Wave 3 God-Tier Wiring Group 2: W3-03 QCE, W3-04 Cyclotomic sde/CRT-RNS, W3-10 Haar-Kadanoff RG */
#include "pbit_ao_rwxs_w3.h"

#endif /* PBIT_AO_RWXS_V1_H */
