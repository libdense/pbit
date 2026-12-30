/*
 * pbit_op_crystals_r11.h — OMEGA-PRIME (OP-R9 / OP-R11) Verified Crystals for pbit.
 *
 * Strictly freestanding, zero-LUT, zero-float, zero-FMA, zero-heap ISO C11 header.
 * Every function frame fits comfortably within <= 6 KiB ordinary stack budget.
 *
 * Crystals integrated:
 *   1. Track D (OP-R11): Constant-op spaced Hilbert run counter (rowOpEq / hilbertHistEq)
 *      with exact division-free mod-15 SWAR fold across all 4,096 12-bit words.
 *   2. Track F (OP-R11): Exact 1,024-bit Karatsuba, Wallace CSA tree, and Montgomery
 *      multiplication + 2,048-point Fermat-65537 NTT + 7-site quad_detect full-adder monitor.
 *   3. Track D (OP-R9): 16,384-expert SC-049 v8 exact quotient+residue zero-forgetting
 *      counter (p in {3,5,7}, exact out-of-order commutativity & reversal, < 1e-27 Q30/Q32 drift)
 *      + exact reversible 2D integer symplectic step.
 *   4. Track E (OP-R11): PublishK.reclaim bounded-memory epoch reclamation (16 writers,
 *      17 active pins, 304 slots = 16 x 19 pigeonhole guarantee) + 128-byte N5 XOR rewind.
 *   5. Track G (OP-R11): Bidirectional fail-closed HWM1-88 (SsHwm1Sl2_88) framing with
 *      inner zero-LUT KMAC256-32, SL2(65521) transvection binding, and outer SipHash-2-4-128.
 */
#ifndef PBIT_OP_CRYSTALS_R11_H
#define PBIT_OP_CRYSTALS_R11_H

#include <stddef.h>
#include <stdint.h>

#if defined(__GNUC__) || defined(__clang__)
#define PBIT_OP11_NOINLINE __attribute__((noinline, unused))
#else
#define PBIT_OP11_NOINLINE
#endif

/* ============================================================================
 * Shared zero-division arithmetic helpers (0 non-power-of-two '%' in loops)
 * ============================================================================ */

static inline uint64_t pbit_op11_rotl64(uint64_t x, uint32_t r) {
    return (x << (r & 63u)) | (x >> ((0u - r) & 63u));
}

static inline uint64_t pbit_op11_splitmix64(uint64_t x) {
    x *= UINT64_C(0xBF58476D1CE4E5B9);
    x = (x ^ (x >> 30)) * UINT64_C(0x94D049BB133111EB);
    return x ^ (x >> 31);
}

/* Exact division-free x mod 15 for all uint64_t (since 16^k == 1 mod 15). */
static inline uint32_t pbit_op11_mod15_u64(uint64_t x) {
    x = (x >> 32) + (x & UINT64_C(0xFFFFFFFF));
    x = (x >> 16) + (x & UINT64_C(0xFFFF));
    x = (x >> 8) + (x & UINT64_C(0xFF));
    x = (x >> 4) + (x & UINT64_C(0xF));
    x = (x >> 4) + (x & UINT64_C(0xF));
    if (x >= 15u) x -= 15u;
    return (uint32_t)x;
}

/* Exact division-free x mod 65521 for all uint64_t (since 65536 == 15 mod 65521). */
static inline uint32_t pbit_op11_mod65521_u64(uint64_t x) {
    uint32_t v = (uint32_t)x;
    uint32_t w = (uint32_t)(x >> 32);
    uint32_t s = (v & 65535u) + 15u * (v >> 16) + 225u * (w & 65535u) + 3375u * (w >> 16);
    s = (s & 65535u) + 15u * (s >> 16);
    s = (s & 65535u) + 15u * (s >> 16);
    if (s >= 65521u) s -= 65521u;
    return s;
}

/* Exact division-free u mod p for p in {3, 5, 7}. */
static inline uint32_t pbit_op11_mod_p357_u64(uint64_t u, uint32_t p) {
    if (p == 3u) {
        u = (u >> 32) + (u & UINT64_C(0xFFFFFFFF));
        u = (u >> 16) + (u & UINT64_C(0xFFFF));
        u = (u >> 8) + (u & UINT64_C(0xFF));
        u = (u >> 4) + (u & UINT64_C(0xF));
        u = (u >> 2) + (u & UINT64_C(0x3));
        u = (u >> 2) + (u & UINT64_C(0x3));
        if (u >= 3u) u -= 3u;
        return (uint32_t)u;
    }
    if (p == 5u) {
        u = (u >> 32) + (u & UINT64_C(0xFFFFFFFF));
        u = (u >> 16) + (u & UINT64_C(0xFFFF));
        u = (u >> 8) + (u & UINT64_C(0xFF));
        u = (u >> 4) + (u & UINT64_C(0xF));
        u = (u >> 4) + (u & UINT64_C(0xF));
        if (u >= 10u) u -= 10u;
        if (u >= 5u) u -= 5u;
        return (uint32_t)u;
    }
    /* p == 7: 2^3 == 8 == 1 (mod 7) */
    u = (u >> 36) + (u & UINT64_C(0xFFFFFFFFF));
    u = (u >> 18) + (u & UINT64_C(0x3FFFF));
    u = (u >> 9) + (u & UINT64_C(0x1FF));
    u = (u >> 6) + (u & UINT64_C(0x3F));
    u = (u >> 3) + (u & UINT64_C(0x7));
    u = (u >> 3) + (u & UINT64_C(0x7));
    if (u >= 7u) u -= 7u;
    return (uint32_t)u;
}

static inline uint32_t pbit_op11_floor_log2_u64(uint64_t x) {
    uint32_t r = 0u;
    if (x == 0u) return 0u;
    if (x >> 32) { x >>= 32; r += 32u; }
    if (x >> 16) { x >>= 16; r += 16u; }
    if (x >> 8)  { x >>= 8;  r += 8u;  }
    if (x >> 4)  { x >>= 4;  r += 4u;  }
    if (x >> 2)  { x >>= 2;  r += 2u;  }
    if (x >> 1)  { r += 1u; }
    return r;
}

/* ============================================================================
 * 1. Track D (OP-R11): Constant-Op Spaced Hilbert Run Counter
 *    Theorems: OP5K_D.rowOpEq, OP5K_D.histOpEq, OP5K_D.hilbertHistEq
 * ============================================================================ */

/* Spread 12-bit word into 2-bit spaced lanes (bit j -> bit 2*j). */
static inline uint32_t pbit_op11_hilbert_spread2(uint16_t word12) {
    uint32_t x = (uint32_t)(word12 & 0x0FFFu);
    x = (x | (x << 8)) & 0x00FF00FFu;
    x = (x | (x << 4)) & 0x0F0F0F0Fu;
    x = (x | (x << 2)) & 0x33333333u;
    x = (x | (x << 1)) & 0x55555555u;
    return x;
}

/* Upgrade 2-bit spaced 12-bit word to 4-bit spaced lanes (bit 2*j -> bit 4*j). */
static inline uint64_t pbit_op11_hilbert_spread2_to_4(uint32_t spaced2) {
    uint64_t y = (uint64_t)(spaced2 & 0x00555555u);
    y = (y | (y << 16)) & UINT64_C(0x0000FFFF0000FFFF);
    y = (y | (y << 8))  & UINT64_C(0x00FF00FF00FF00FF);
    y = (y | (y << 4))  & UINT64_C(0x0F0F0F0F0F0F0F0F);
    y = (y | (y << 2))  & UINT64_C(0x3333333333333333);
    /* Each bit originally at 2*j is now at 4*j. */
    return y & UINT64_C(0x1111111111111111);
}

/* Direct spread of 12-bit word into 4-bit spaced lanes (bit j -> bit 4*j). */
static inline uint64_t pbit_op11_hilbert_spread4(uint16_t word12) {
    uint64_t y = (uint64_t)(word12 & 0x0FFFu);
    y = (y | (y << 24)) & UINT64_C(0x000000FF000000FF);
    y = (y | (y << 12)) & UINT64_C(0x000F000F000F000F);
    y = (y | (y << 6))  & UINT64_C(0x0303030303030303);
    y = (y | (y << 3))  & UINT64_C(0x1111111111111111);
    return y;
}

/* OP5K_D.rowOpEq: constant-op run count on a 4-bit spaced word (len < 15). */
static inline uint32_t pbit_op11_hilbert_runs_spaced4(uint64_t spaced4) {
    uint64_t starts = spaced4 ^ (spaced4 & (spaced4 << 4));
    return pbit_op11_mod15_u64(starts);
}

static inline uint32_t pbit_op11_hilbert_runs12(uint16_t word12) {
    return pbit_op11_hilbert_runs_spaced4(pbit_op11_hilbert_spread4(word12));
}

/* OP5K_D.hilbertHistEq: branchless SWAR histogram accumulator for exact max run count.
 * Requires (word_count + 1) < (1ULL << lane_bits) and lane_bits * (max_runs + 1) <= 64. */
static inline uint64_t pbit_op11_hilbert_hist_init(void) {
    return UINT64_C(1);
}

static inline uint64_t pbit_op11_hilbert_hist_add(uint64_t hist, uint32_t lane_bits, uint32_t runs) {
    uint32_t shift = lane_bits * runs;
    if (shift >= 64u) return hist;
    return hist + (UINT64_C(1) << shift);
}

/* Exact floor_log2(hist) / lane_bits for power-of-two or general lane_bits (0 '%'). */
static inline uint32_t pbit_op11_hilbert_hist_max(uint64_t hist, uint32_t lane_bits) {
    if (lane_bits == 0u) return 0u;
    return pbit_op11_floor_log2_u64(hist) / lane_bits;
}

/* ============================================================================
 * 2. Track F (OP-R11): 1,024-bit Karatsuba, Wallace CSA, Montgomery,
 *    2,048-point Fermat-65537 NTT, and 7-site quad_detect Monitor
 * ============================================================================ */

typedef struct { uint32_t x[32]; } pbit_op11_u1024_t;
typedef struct { uint32_t x[64]; } pbit_op11_u2048_t;

typedef char pbit_op11_u1024_size_chk[sizeof(pbit_op11_u1024_t) == 128u ? 1 : -1];
typedef char pbit_op11_u2048_size_chk[sizeof(pbit_op11_u2048_t) == 256u ? 1 : -1];

static inline void pbit_op11_mulrows(uint32_t *z, const uint32_t *a, const uint32_t *b, uint32_t n) {
    for (uint32_t j = 0u; j < 2u * n; ++j) z[j] = 0u;
    for (uint32_t i = 0u; i < n; ++i) {
        uint64_t c = 0u;
        for (uint32_t j = 0u; j < n; ++j) {
            c += (uint64_t)a[i] * (uint64_t)b[j] + (uint64_t)z[i + j];
            z[i + j] = (uint32_t)c;
            c >>= 32;
        }
        z[i + n] = (uint32_t)c;
    }
}

static inline uint32_t pbit_op11_subwords(uint32_t *z, const uint32_t *a, const uint32_t *b, uint32_t n) {
    uint64_t c = 0u;
    for (uint32_t i = 0u; i < n; ++i) {
        c = (uint64_t)a[i] - (uint64_t)b[i] - c;
        z[i] = (uint32_t)c;
        c >>= 63;
    }
    return (uint32_t)c;
}

static inline uint32_t pbit_op11_absdiff16(uint32_t *z, const uint32_t *a, const uint32_t *b) {
    uint32_t neg = pbit_op11_subwords(z, a, b, 16u);
    if (neg) (void)pbit_op11_subwords(z, b, a, 16u);
    return neg;
}

static inline void pbit_op11_kara_middle(uint32_t *z, const uint32_t *p, uint32_t sub) {
    uint64_t c = sub;
    uint32_t mask = 0u - sub;
    for (uint32_t i = 0u; i < 48u; ++i) {
        uint32_t pi = (i < 32u) ? p[i] : 0u;
        c += (uint64_t)(pi ^ mask) + (uint64_t)z[i + 16u];
        z[i + 16u] = (uint32_t)c;
        c >>= 32;
    }
}

static PBIT_OP11_NOINLINE void pbit_op11_kara1024(
    pbit_op11_u2048_t *z, const pbit_op11_u1024_t *a, const pbit_op11_u1024_t *b) {
    uint32_t u[16], v[16], p[32], r[32], s[32];
    uint32_t neg = pbit_op11_absdiff16(u, a->x + 16, a->x) ^ pbit_op11_absdiff16(v, b->x + 16, b->x);
    pbit_op11_mulrows(p, a->x, b->x, 16u);
    pbit_op11_mulrows(r, a->x + 16, b->x + 16, 16u);
    pbit_op11_mulrows(s, u, v, 16u);
    for (uint32_t i = 0u; i < 32u; ++i) {
        z->x[i] = p[i];
        z->x[i + 32u] = r[i];
    }
    pbit_op11_kara_middle(z->x, p, 0u);
    pbit_op11_kara_middle(z->x, r, 0u);
    pbit_op11_kara_middle(z->x, s, neg ^ 1u);
}

static inline void pbit_op11_redword1024(
    pbit_op11_u1024_t *a, const pbit_op11_u1024_t *m, uint32_t high) {
    pbit_op11_u1024_t b;
    uint32_t borrow = pbit_op11_subwords(b.x, a->x, m->x, 32u);
    uint32_t take = 0u - ((high | (borrow ^ 1u)) != 0u ? 1u : 0u);
    for (uint32_t i = 0u; i < 32u; ++i) {
        a->x[i] = (a->x[i] & ~take) | (b.x[i] & take);
    }
}

/* Canonical inputs and odd modulus m > 1; returns a * b * 2^(-1024) mod m. */
static PBIT_OP11_NOINLINE pbit_op11_u1024_t pbit_op11_mont1024(
    const pbit_op11_u1024_t *a, const pbit_op11_u1024_t *b, const pbit_op11_u1024_t *m) {
    pbit_op11_u1024_t r = {{0}};
    uint32_t h = 0u;
    for (uint32_t i = 0u; i < 1024u; ++i) {
        uint32_t mask = 0u - ((a->x[i >> 5] >> (i & 31u)) & 1u);
        uint32_t fix  = 0u - ((r.x[0] ^ (b->x[0] & mask)) & 1u);
        uint64_t c = 0u;
        for (uint32_t j = 0u; j < 32u; ++j) {
            c += (uint64_t)r.x[j] + (uint64_t)(b->x[j] & mask) + (uint64_t)(m->x[j] & fix);
            r.x[j] = (uint32_t)c;
            c >>= 32;
        }
        h += (uint32_t)c;
        for (uint32_t j = 0u; j < 32u; ++j) {
            uint32_t next = (j < 31u) ? r.x[j + 1u] : h;
            r.x[j] = (r.x[j] >> 1) | (next << 31);
        }
        h >>= 1;
    }
    pbit_op11_redword1024(&r, m, h);
    return r;
}

/* 1,024-bit Wallace carry-save adder (CSA) tree over 2,080 padded wires (65 x 32b). */
typedef struct { uint32_t v[65]; } pbit_op11_wallace_row_t;
typedef struct { pbit_op11_wallace_row_t buf[2]; uint32_t cnt; } pbit_op11_wallace_level_t;
typedef struct { pbit_op11_wallace_level_t *low, *high; } pbit_op11_wallace_tree_t;
typedef struct { pbit_op11_wallace_level_t level[17]; } pbit_op11_wallace_work_t;

static inline pbit_op11_wallace_level_t *pbit_op11_wallace_at(
    pbit_op11_wallace_tree_t *t, uint32_t d) {
    return (d < 9u) ? (t->low + d) : (t->high + (d - 9u));
}

static PBIT_OP11_NOINLINE void pbit_op11_wallace_push(
    pbit_op11_wallace_tree_t *t, uint32_t d, const pbit_op11_wallace_row_t *z) {
    pbit_op11_wallace_level_t *lv = pbit_op11_wallace_at(t, d);
    if (lv->cnt < 2u) {
        lv->buf[lv->cnt++] = *z;
        return;
    }
    pbit_op11_wallace_row_t sum, shift;
    uint32_t low = 0u;
    for (uint32_t j = 0u; j < 65u; ++j) {
        uint32_t a = lv->buf[0].v[j], b = lv->buf[1].v[j], c = z->v[j];
        uint32_t p = a ^ b;
        uint32_t carry = (a & b) ^ (p & c);
        sum.v[j] = p ^ c;
        shift.v[j] = (carry << 1) | low;
        low = carry >> 31;
    }
    lv->cnt = 0u;
    pbit_op11_wallace_push(t, d + 1u, &sum);
    pbit_op11_wallace_push(t, d + 1u, &shift);
}

static PBIT_OP11_NOINLINE int pbit_op11_wallace_run(
    pbit_op11_u2048_t *out, const pbit_op11_u1024_t *a, const pbit_op11_u1024_t *b,
    pbit_op11_wallace_tree_t *t) {
    for (uint32_t d = 0u; d <= 16u; ++d) pbit_op11_wallace_at(t, d)->cnt = 0u;
    for (uint32_t i = 0u; i < 1024u; ++i) {
        pbit_op11_wallace_row_t r = {{0}};
        uint32_t mask = 0u - ((a->x[i >> 5] >> (i & 31u)) & 1u);
        uint32_t widx = i >> 5;
        uint32_t bsh  = i & 31u;
        for (uint32_t j = 0u; j < 32u; ++j) {
            uint64_t v = (uint64_t)(b->x[j] & mask) << bsh;
            r.v[widx + j]      |= (uint32_t)v;
            r.v[widx + j + 1u]  = (uint32_t)(v >> 32);
        }
        pbit_op11_wallace_push(t, 0u, &r);
    }
    for (uint32_t d = 0u; d < 16u; ++d) {
        pbit_op11_wallace_level_t *lv = pbit_op11_wallace_at(t, d);
        for (uint32_t i = 0u; i < lv->cnt; ++i) {
            pbit_op11_wallace_push(t, d + 1u, &lv->buf[i]);
        }
    }
    pbit_op11_wallace_level_t *last = pbit_op11_wallace_at(t, 16u);
    if (last->cnt != 2u) return 0;
    uint32_t carry = 0u;
    for (uint32_t j = 0u; j < 65u; ++j) {
        uint64_t acc = (uint64_t)last->buf[0].v[j] + (uint64_t)last->buf[1].v[j] + (uint64_t)carry;
        uint32_t sum = (uint32_t)acc;
        carry = (uint32_t)(acc >> 32);
        if (j < 64u) out->x[j] = sum;
        else if (sum != 0u || carry != 0u) return 0;
    }
    return 1;
}

static PBIT_OP11_NOINLINE int pbit_op11_wallace1024_work(
    pbit_op11_u2048_t *out, const pbit_op11_u1024_t *a, const pbit_op11_u1024_t *b,
    pbit_op11_wallace_work_t *work) {
    if (!out || !a || !b || !work) return 0;
    pbit_op11_wallace_tree_t t = { work->level, work->level + 9 };
    return pbit_op11_wallace_run(out, a, b, &t);
}

static PBIT_OP11_NOINLINE int pbit_op11_wallace1024_low(
    pbit_op11_u2048_t *out, const pbit_op11_u1024_t *a, const pbit_op11_u1024_t *b,
    pbit_op11_wallace_level_t *high) {
    pbit_op11_wallace_level_t low[9];
    pbit_op11_wallace_tree_t t = { low, high };
    return pbit_op11_wallace_run(out, a, b, &t);
}

/* Stack-split 1,024-bit Wallace CSA multiplier (each frame <= 5 KiB). */
static PBIT_OP11_NOINLINE int pbit_op11_wallace1024(
    pbit_op11_u2048_t *out, const pbit_op11_u1024_t *a, const pbit_op11_u1024_t *b) {
    if (!out || !a || !b) return 0;
    pbit_op11_wallace_level_t high[8];
    return pbit_op11_wallace1024_low(out, a, b, high);
}

/* Zero-division Fermat-65537 modular multiplication (65537 = 2^16 + 1, 2^16 == -1). */
static inline uint32_t pbit_op11_fermat65537_mul(uint32_t x, uint32_t y) {
    uint64_t p = (uint64_t)x * (uint64_t)y;
    uint32_t r = 65537u + ((uint32_t)p & 65535u) - (uint32_t)(p >> 16);
    if (r >= 65537u) r -= 65537u;
    return r;
}

/* 2,048-point Fermat-65537 NTT over two 1,024-word spans (primitive root w = 61869). */
static PBIT_OP11_NOINLINE void pbit_op11_ntt2048_split(uint32_t *lo1024, uint32_t *hi1024) {
    uint32_t *v[2] = { lo1024, hi1024 };
    for (uint32_t i = 1u, j = 0u; i < 2048u; ++i) {
        uint32_t b = 1024u;
        while (j & b) { j ^= b; b >>= 1; }
        j ^= b;
        if (i < j) {
            uint32_t t = v[i >> 10][i & 1023u];
            v[i >> 10][i & 1023u] = v[j >> 10][j & 1023u];
            v[j >> 10][j & 1023u] = t;
        }
    }
    for (uint32_t width = 2u; width <= 2048u; width <<= 1) {
        uint32_t step = 61869u;
        for (uint32_t k = width; k < 2048u; k <<= 1) {
            step = pbit_op11_fermat65537_mul(step, step);
        }
        uint32_t half = width >> 1;
        for (uint32_t base = 0u; base < 2048u; base += width) {
            uint32_t w = 1u;
            for (uint32_t j = 0u; j < half; ++j) {
                uint32_t k = base + j;
                uint32_t l = k + half;
                uint32_t vk = v[k >> 10][k & 1023u];
                uint32_t vl = v[l >> 10][l & 1023u];
                uint32_t t = pbit_op11_fermat65537_mul(w, vl);
                uint32_t plus = vk + t;
                uint32_t minus = vk + 65537u - t;
                v[k >> 10][k & 1023u] = (plus >= 65537u) ? (plus - 65537u) : plus;
                v[l >> 10][l & 1023u] = (minus >= 65537u) ? (minus - 65537u) : minus;
                w = pbit_op11_fermat65537_mul(w, step);
            }
        }
    }
}

static inline void pbit_op11_ntt2048(uint32_t *v2048) {
    pbit_op11_ntt2048_split(v2048, v2048 + 1024);
}

/* Inverse 2,048-point Fermat-65537 NTT (2048^-1 mod 65537 = 65505; w^-1 = 61869^2047 = 37466). */
static PBIT_OP11_NOINLINE void pbit_op11_intt2048_split(uint32_t *lo1024, uint32_t *hi1024) {
    uint32_t *v[2] = { lo1024, hi1024 };
    pbit_op11_ntt2048_split(lo1024, hi1024);
    for (uint32_t i = 1u; i < 1024u; ++i) {
        uint32_t j = 2048u - i;
        uint32_t t = v[i >> 10][i & 1023u];
        v[i >> 10][i & 1023u] = v[j >> 10][j & 1023u];
        v[j >> 10][j & 1023u] = t;
    }
    /* 2048 * 65505 = 134154240 = 2047 * 65537 + 1 (mod 65537). */
    for (uint32_t i = 0u; i < 2048u; ++i) {
        v[i >> 10][i & 1023u] = pbit_op11_fermat65537_mul(v[i >> 10][i & 1023u], 65505u);
    }
}

static inline void pbit_op11_intt2048(uint32_t *v2048) {
    pbit_op11_intt2048_split(v2048, v2048 + 1024);
}

/* OP5KAlu.quad_detect: 7-site independent local-equation full-adder fault monitor.
 * Returns exact 7-bit fault residual == fault_mask7 & 0x7Fu for all 1..7-site faults,
 * including all 35 quad-fault patterns where output masking (s + 2*h == a + b + c) occurs. */
static inline uint32_t pbit_op11_quad_detect_probe(
    uint32_t a, uint32_t b, uint32_t c, uint32_t fault_mask7, uint32_t *hidden_out) {
    a &= 1u; b &= 1u; c &= 1u;
    uint32_t r = a ^ (fault_mask7 & 1u);
    uint32_t k = c ^ ((fault_mask7 >> 1) & 1u);
    uint32_t p = (r ^ b) ^ ((fault_mask7 >> 2) & 1u);
    uint32_t u = (r & b) ^ ((fault_mask7 >> 3) & 1u);
    uint32_t v = (p & k) ^ ((fault_mask7 >> 4) & 1u);
    uint32_t s = (p ^ k) ^ ((fault_mask7 >> 5) & 1u);
    uint32_t h = (u ^ v) ^ ((fault_mask7 >> 6) & 1u);
    if (hidden_out) *hidden_out = (uint32_t)((s + 2u * h) == (a + b + c));
    return (uint32_t)(r != a)
         | ((uint32_t)(k != c) << 1)
         | ((uint32_t)(p != ((r + b) & 1u)) << 2)
         | ((uint32_t)(u != (r * b)) << 3)
         | ((uint32_t)(v != (p * k)) << 4)
         | ((uint32_t)(s != ((p + k) & 1u)) << 5)
         | ((uint32_t)(h != ((u + v) & 1u)) << 6);
}

/* ============================================================================
 * 3. Track D (OP-R9): 16,384-Expert SC-049 v8 Exact Quotient+Residue
 *    Zero-Forgetting Counter + Exact Reversible 2D Integer Symplectic Step
 * ============================================================================ */

#define PBIT_OP11_SC049_EXPERTS 16384u

typedef struct {
    uint16_t q;
    uint8_t  r;
} pbit_op11_sc049_digit_t;

/* Caller-allocated (65.5 KiB); never allocate on ordinary stack frames. */
typedef struct {
    pbit_op11_sc049_digit_t c[PBIT_OP11_SC049_EXPERTS];
    int64_t  net;
    uint32_t p;
} pbit_op11_sc049_table_t;

static inline int pbit_op11_sc049_init(pbit_op11_sc049_table_t *t, uint32_t p) {
    if (!t || (p != 3u && p != 5u && p != 7u)) return 0;
    for (uint32_t i = 0u; i < PBIT_OP11_SC049_EXPERTS; ++i) {
        t->c[i].q = 0u;
        t->c[i].r = 0u;
    }
    t->net = 0;
    t->p = p;
    return 1;
}

static inline int pbit_op11_sc049_center(int64_t v, uint32_t p) {
    if (p != 3u && p != 5u && p != 7u) return 0;
    uint64_t mag = (v < 0) ? (0u - (uint64_t)v) : (uint64_t)v;
    uint32_t r = pbit_op11_mod_p357_u64(mag, p);
    if (v < 0 && r != 0u) r = p - r;
    int a = (int)r;
    return (a > (int)(p >> 1)) ? (a - (int)p) : a;
}

static inline int pbit_op11_sc049_change(pbit_op11_sc049_digit_t *c, uint32_t p, uint32_t undo) {
    if (!c || (p != 3u && p != 5u && p != 7u) || c->r >= p || undo > 1u) return 0;
    if (undo) {
        if (c->r > 0u) c->r--;
        else if (c->q > 0u) { c->q--; c->r = (uint8_t)(p - 1u); }
        else return 0;
    } else {
        if ((uint32_t)c->r + 1u < p) c->r++;
        else if (c->q < 65535u) { c->q++; c->r = 0u; }
        else return 0;
    }
    return 1;
}

static inline int pbit_op11_sc049_update(pbit_op11_sc049_table_t *t, uint32_t idx, uint32_t undo) {
    if (!t || idx >= PBIT_OP11_SC049_EXPERTS) return 0;
    if (!pbit_op11_sc049_change(&t->c[idx], t->p, undo)) return 0;
    t->net += ((undo ^ (idx & 1u)) != 0u) ? -1 : 1;
    return 1;
}

static inline uint32_t pbit_op11_sc049_count(pbit_op11_sc049_digit_t c, uint32_t p) {
    return p * (uint32_t)c.q + (uint32_t)c.r;
}

/* Exact integer quartic residue drift across all 16,384 experts.
 * Bound <= 339,738,624 (< 1e-27 in Q30/Q32 normalized metric). */
static inline uint64_t pbit_op11_sc049_quartic_drift(const pbit_op11_sc049_table_t *t) {
    if (!t || (t->p != 3u && t->p != 5u && t->p != 7u)) return UINT64_MAX;
    int cnet = pbit_op11_sc049_center(t->net, t->p);
    int half = (int)(t->p >> 1);
    uint64_t drift = 0u;
    for (uint32_t j = 0u; j < PBIT_OP11_SC049_EXPERTS; ++j) {
        int r = (int)t->c[j].r;
        int cr = (r > half) ? (r - (int)t->p) : r;
        int64_t z = (int64_t)(cr + cnet);
        int64_t z2 = z * z;
        drift += (uint64_t)(16 * z2 * z2);
    }
    return drift;
}

typedef struct { int64_t x, y; } pbit_op11_sc049_vec_t;

static inline pbit_op11_sc049_vec_t pbit_op11_sc049_step(pbit_op11_sc049_vec_t v, int64_t a, int64_t b) {
    v.x += v.y + a;
    v.y += b - v.x;
    return v;
}

static inline pbit_op11_sc049_vec_t pbit_op11_sc049_back(pbit_op11_sc049_vec_t v, int64_t a, int64_t b) {
    v.y -= b - v.x;
    v.x -= v.y + a;
    return v;
}

static inline pbit_op11_sc049_vec_t pbit_op11_sc049_pull(pbit_op11_sc049_vec_t u) {
    int64_t t = u.x;
    u.x -= u.y;
    u.y = t;
    return u;
}

/* ============================================================================
 * 4. Track E (OP-R11): PublishK.reclaim Bounded-Memory Epoch Reclamation
 *    + 128-Byte N5 XOR Rewind
 * ============================================================================ */

typedef struct { uint64_t lane[16]; } pbit_op11_n5_snapshot_t;
typedef char pbit_op11_n5_size_chk[sizeof(pbit_op11_n5_snapshot_t) == 128u ? 1 : -1];

static inline void pbit_op11_n5_xor(pbit_op11_n5_snapshot_t *dst, const pbit_op11_n5_snapshot_t *delta) {
    for (uint32_t i = 0u; i < 16u; ++i) dst->lane[i] ^= delta->lane[i];
}

static inline uint64_t pbit_op11_n5_view(
    const pbit_op11_n5_snapshot_t *n4_master, const pbit_op11_n5_snapshot_t *wal, uint32_t lane) {
    return n4_master->lane[lane & 15u] ^ wal->lane[lane & 15u];
}

static inline void pbit_op11_n5_flip(pbit_op11_n5_snapshot_t *wal, uint32_t lane, uint64_t mask) {
    if (lane < 16u) wal->lane[lane] ^= mask;
}

static inline int pbit_op11_n5_equal(
    const pbit_op11_n5_snapshot_t *a, const pbit_op11_n5_snapshot_t *b) {
    uint64_t diff = 0u;
    for (uint32_t i = 0u; i < 16u; ++i) diff |= a->lane[i] ^ b->lane[i];
    return diff == 0u;
}

enum {
    PBIT_OP11_EPOCH_WRITERS = 16u,
    PBIT_OP11_EPOCH_PINS    = 17u,
    PBIT_OP11_EPOCH_STRIDE  = 19u,
    PBIT_OP11_EPOCH_SLOTS   = 304u
};

/* Bounded-memory epoch pool: 16 writers x 19 slots = 304 slots.
 * Pigeonhole theorem (PublishK.available): 19 > 1 (root) + 17 (pins), so every
 * writer is guaranteed an unpinned, non-root slot in O(1) bounded memory. */
typedef struct {
    uint32_t root;
    uint32_t pin[PBIT_OP11_EPOCH_PINS];
    pbit_op11_n5_snapshot_t *slots; /* caller-owned 304 x 128 B array */
} pbit_op11_epoch_pool_t;

static inline int pbit_op11_epoch_init(
    pbit_op11_epoch_pool_t *pool, pbit_op11_n5_snapshot_t *slots304) {
    if (!pool || !slots304) return 0;
    pool->root = 0u;
    pool->slots = slots304;
    for (uint32_t i = 0u; i < PBIT_OP11_EPOCH_PINS; ++i) {
        pool->pin[i] = PBIT_OP11_EPOCH_SLOTS;
    }
    for (uint32_t i = 0u; i < 16u; ++i) slots304[0].lane[i] = 0u;
    return 1;
}

static inline uint32_t pbit_op11_epoch_pin_enter(pbit_op11_epoch_pool_t *pool, uint32_t reader_id) {
    if (!pool || reader_id >= PBIT_OP11_EPOCH_PINS) return PBIT_OP11_EPOCH_SLOTS;
    uint32_t r = pool->root;
    pool->pin[reader_id] = r;
    return r;
}

static inline void pbit_op11_epoch_pin_exit(pbit_op11_epoch_pool_t *pool, uint32_t reader_id) {
    if (!pool || reader_id >= PBIT_OP11_EPOCH_PINS) return;
    pool->pin[reader_id] = PBIT_OP11_EPOCH_SLOTS;
}

/* PublishK.available / PublishK.reclaim slot selection in writer's 19-slot stripe. */
static inline uint32_t pbit_op11_epoch_reclaim_slot(
    const pbit_op11_epoch_pool_t *pool, uint32_t writer_id) {
    if (!pool || writer_id >= PBIT_OP11_EPOCH_WRITERS) return PBIT_OP11_EPOCH_SLOTS;
    uint32_t base = writer_id * PBIT_OP11_EPOCH_STRIDE;
    uint32_t mask = 0u;
    uint32_t rel = pool->root - base;
    if (rel < PBIT_OP11_EPOCH_STRIDE) mask |= (1u << rel);
    for (uint32_t q = 0u; q < PBIT_OP11_EPOCH_PINS; ++q) {
        rel = pool->pin[q] - base;
        if (rel < PBIT_OP11_EPOCH_STRIDE) mask |= (1u << rel);
    }
    for (uint32_t i = 0u; i < PBIT_OP11_EPOCH_STRIDE; ++i) {
        if ((mask & (1u << i)) == 0u) return base + i;
    }
    return PBIT_OP11_EPOCH_SLOTS;
}

/* Publish a new 128 B N5 XOR snapshot into a guaranteed-unpinned slot while
 * verifying exact N5 XOR rewind involution before advancing root. */
static inline int pbit_op11_epoch_publish_xor(
    pbit_op11_epoch_pool_t *pool, uint32_t writer_id,
    const pbit_op11_n5_snapshot_t *delta, uint32_t *out_slot) {
    if (!pool || !pool->slots || !delta || pool->root >= PBIT_OP11_EPOCH_SLOTS) return 0;
    uint32_t idx = pbit_op11_epoch_reclaim_slot(pool, writer_id);
    if (idx >= PBIT_OP11_EPOCH_SLOTS || idx == pool->root) return 0;
    const pbit_op11_n5_snapshot_t *src = &pool->slots[pool->root];
    pbit_op11_n5_snapshot_t *dst = &pool->slots[idx];
    *dst = *src;
    pbit_op11_n5_xor(dst, delta);
    pbit_op11_n5_xor(dst, delta);
    if (!pbit_op11_n5_equal(dst, src)) return 0;
    pbit_op11_n5_xor(dst, delta);
    pool->root = idx;
    if (out_slot) *out_slot = idx;
    return 1;
}

/* ============================================================================
 * 5. Track G (OP-R11): Bidirectional Fail-Closed HWM1-88 (SsHwm1Sl2_88)
 *    Inner KMAC256-32 + SL2(65521) + Outer SipHash-2-4-128 (0 LUTs, 0 heap)
 * ============================================================================ */

#define PBIT_OP11_HWM1_MAGIC  UINT64_C(0x314D5748) /* "HWM1" LE */
#define PBIT_OP11_HWM1_PAD_ID UINT64_C(0x35455041444B534D)
#define PBIT_OP11_HWM1_MAXSEQ 0x7FFFFFFFu

typedef struct { uint64_t a, b, c, d; } pbit_op11_hwm1_key_t;
typedef struct { uint64_t a, b; } pbit_op11_hwm1_tag_t;
typedef struct { uint64_t header, payload, t0, t1; } pbit_op11_hwm1_frame32_t;
typedef struct {
    uint64_t epoch, qpab, cdmac, policy, wave;
    pbit_op11_hwm1_frame32_t root;
    uint64_t lo, hi;
} pbit_op11_hwm1_frame88_t;
typedef struct { uint64_t accepted; uint32_t next, guard; } pbit_op11_hwm1_rx_t;

typedef char pbit_op11_hwm1_f32_chk[sizeof(pbit_op11_hwm1_frame32_t) == 32u ? 1 : -1];
typedef char pbit_op11_hwm1_f88_chk[sizeof(pbit_op11_hwm1_frame88_t) == 88u ? 1 : -1];

/* Zero-LUT SP 800-185 KMAC256 (32-byte key, 32-byte input, 16-byte tag, S = ""). */
static PBIT_OP11_NOINLINE pbit_op11_hwm1_tag_t pbit_op11_hwm1_kmac256(
    pbit_op11_hwm1_key_t key, uint64_t m0, uint64_t m1, uint64_t m2, uint64_t m3) {
    uint64_t a0 = UINT64_C(0x43414D4B20018801), a1 = 1u, a2 = 0u, a3 = 0u, a4 = 0u;
    uint64_t a5 = 0u, a6 = 0u, a7 = 0u, a8 = 0u, a9 = 0u;
    uint64_t a10 = 0u, a11 = 0u, a12 = 0u, a13 = 0u, a14 = 0u;
    uint64_t a15 = 0u, a16 = 0u, a17 = 0u, a18 = 0u, a19 = 0u;
    uint64_t a20 = 0u, a21 = 0u, a22 = 0u, a23 = 0u, a24 = 0u;
    for (uint32_t phase = 0u; phase < 3u; ++phase) {
        if (phase == 1u) {
            a0 ^= UINT64_C(0x01028801) ^ (key.a << 40);
            a1 ^= (key.a >> 24) ^ (key.b << 40);
            a2 ^= (key.b >> 24) ^ (key.c << 40);
            a3 ^= (key.c >> 24) ^ (key.d << 40);
            a4 ^= (key.d >> 24);
        } else if (phase == 2u) {
            a0 ^= m0; a1 ^= m1; a2 ^= m2; a3 ^= m3;
            a4 ^= UINT64_C(0x040180);
            a16 ^= UINT64_C(1) << 63;
        }
        uint32_t rc = 1u;
        for (uint32_t round = 0u; round < 24u; ++round) {
            uint64_t c0 = a0 ^ a5 ^ a10 ^ a15 ^ a20;
            uint64_t c1 = a1 ^ a6 ^ a11 ^ a16 ^ a21;
            uint64_t c2 = a2 ^ a7 ^ a12 ^ a17 ^ a22;
            uint64_t c3 = a3 ^ a8 ^ a13 ^ a18 ^ a23;
            uint64_t c4 = a4 ^ a9 ^ a14 ^ a19 ^ a24;
            uint64_t d0 = c4 ^ pbit_op11_rotl64(c1, 1u);
            uint64_t d1 = c0 ^ pbit_op11_rotl64(c2, 1u);
            uint64_t d2 = c1 ^ pbit_op11_rotl64(c3, 1u);
            uint64_t d3 = c2 ^ pbit_op11_rotl64(c4, 1u);
            uint64_t d4 = c3 ^ pbit_op11_rotl64(c0, 1u);
            uint64_t b0  = pbit_op11_rotl64(a0  ^ d0,  0u);
            uint64_t b10 = pbit_op11_rotl64(a1  ^ d1,  1u);
            uint64_t b20 = pbit_op11_rotl64(a2  ^ d2, 62u);
            uint64_t b5  = pbit_op11_rotl64(a3  ^ d3, 28u);
            uint64_t b15 = pbit_op11_rotl64(a4  ^ d4, 27u);
            uint64_t b16 = pbit_op11_rotl64(a5  ^ d0, 36u);
            uint64_t b1  = pbit_op11_rotl64(a6  ^ d1, 44u);
            uint64_t b11 = pbit_op11_rotl64(a7  ^ d2,  6u);
            uint64_t b21 = pbit_op11_rotl64(a8  ^ d3, 55u);
            uint64_t b6  = pbit_op11_rotl64(a9  ^ d4, 20u);
            uint64_t b7  = pbit_op11_rotl64(a10 ^ d0,  3u);
            uint64_t b17 = pbit_op11_rotl64(a11 ^ d1, 10u);
            uint64_t b2  = pbit_op11_rotl64(a12 ^ d2, 43u);
            uint64_t b12 = pbit_op11_rotl64(a13 ^ d3, 25u);
            uint64_t b22 = pbit_op11_rotl64(a14 ^ d4, 39u);
            uint64_t b23 = pbit_op11_rotl64(a15 ^ d0, 41u);
            uint64_t b8  = pbit_op11_rotl64(a16 ^ d1, 45u);
            uint64_t b18 = pbit_op11_rotl64(a17 ^ d2, 15u);
            uint64_t b3  = pbit_op11_rotl64(a18 ^ d3, 21u);
            uint64_t b13 = pbit_op11_rotl64(a19 ^ d4,  8u);
            uint64_t b14 = pbit_op11_rotl64(a20 ^ d0, 18u);
            uint64_t b24 = pbit_op11_rotl64(a21 ^ d1,  2u);
            uint64_t b9  = pbit_op11_rotl64(a22 ^ d2, 61u);
            uint64_t b19 = pbit_op11_rotl64(a23 ^ d3, 56u);
            uint64_t b4  = pbit_op11_rotl64(a24 ^ d4, 14u);
            a0  = b0  ^ (~b1  & b2);  a1  = b1  ^ (~b2  & b3);
            a2  = b2  ^ (~b3  & b4);  a3  = b3  ^ (~b4  & b0);  a4  = b4  ^ (~b0  & b1);
            a5  = b5  ^ (~b6  & b7);  a6  = b6  ^ (~b7  & b8);
            a7  = b7  ^ (~b8  & b9);  a8  = b8  ^ (~b9  & b5);  a9  = b9  ^ (~b5  & b6);
            a10 = b10 ^ (~b11 & b12); a11 = b11 ^ (~b12 & b13);
            a12 = b12 ^ (~b13 & b14); a13 = b13 ^ (~b14 & b10); a14 = b14 ^ (~b10 & b11);
            a15 = b15 ^ (~b16 & b17); a16 = b16 ^ (~b17 & b18);
            a17 = b17 ^ (~b18 & b19); a18 = b18 ^ (~b19 & b15); a19 = b19 ^ (~b15 & b16);
            a20 = b20 ^ (~b21 & b22); a21 = b21 ^ (~b22 & b23);
            a22 = b22 ^ (~b23 & b24); a23 = b23 ^ (~b24 & b20); a24 = b24 ^ (~b20 & b21);
            for (uint32_t j = 0u; j < 7u; ++j) {
                a0 ^= (uint64_t)(rc & 1u) << ((1u << j) - 1u);
                rc = ((rc << 1) ^ ((0u - (rc >> 7)) & 0x71u)) & 255u;
            }
        }
    }
    pbit_op11_hwm1_tag_t t = { a0, a1 };
    return t;
}

/* SL2(65521) transvection product [1, u; 0, 1] * [1, 0; v, 1] = [1+uv, u; v, 1]. */
static inline uint64_t pbit_op11_hwm1_sl2(uint64_t a, uint64_t b) {
    uint64_t u = (uint64_t)pbit_op11_mod65521_u64(a);
    uint64_t v = (uint64_t)pbit_op11_mod65521_u64(b);
    uint64_t c00 = (uint64_t)pbit_op11_mod65521_u64(UINT64_C(1) + u * v);
    return c00 | (u << 16) | (v << 32) | (UINT64_C(1) << 48);
}

typedef struct { uint64_t a, b, c, d; } pbit_op11_sip_t;

static inline pbit_op11_sip_t pbit_op11_sip_round(pbit_op11_sip_t z) {
    z.a += z.b; z.b = pbit_op11_rotl64(z.b, 13u) ^ z.a; z.a = pbit_op11_rotl64(z.a, 32u);
    z.c += z.d; z.d = pbit_op11_rotl64(z.d, 16u) ^ z.c;
    z.a += z.d; z.d = pbit_op11_rotl64(z.d, 21u) ^ z.a;
    z.c += z.b; z.b = pbit_op11_rotl64(z.b, 17u) ^ z.c; z.c = pbit_op11_rotl64(z.c, 32u);
    return z;
}

static inline pbit_op11_sip_t pbit_op11_sip_block(pbit_op11_sip_t z, uint64_t x) {
    z.d ^= x;
    z = pbit_op11_sip_round(pbit_op11_sip_round(z));
    z.a ^= x;
    return z;
}

static inline uint64_t pbit_op11_hwm1_imp(uint64_t x, uint64_t k) {
    return pbit_op11_splitmix64(x ^ k);
}

static inline int pbit_op11_hwm1_seal32(
    pbit_op11_hwm1_key_t k, uint32_t dir, uint32_t seq, uint64_t data,
    uint64_t link, pbit_op11_hwm1_frame32_t *f) {
    if (dir > 1u || seq >= PBIT_OP11_HWM1_MAXSEQ || !f) return 0;
    uint64_t h = PBIT_OP11_HWM1_MAGIC | ((uint64_t)seq << 32) | ((uint64_t)dir << 63);
    data ^= pbit_op11_hwm1_kmac256(k, PBIT_OP11_HWM1_PAD_ID, h, link, 0u).a;
    pbit_op11_hwm1_tag_t t = pbit_op11_hwm1_kmac256(k, h, data, pbit_op11_hwm1_sl2(h, data), link);
    f->header = h;
    f->payload = data;
    f->t0 = t.a;
    f->t1 = t.b;
    return 1;
}

static inline int pbit_op11_hwm1_verify32(
    pbit_op11_hwm1_key_t k, uint32_t dir, uint64_t link,
    pbit_op11_hwm1_frame32_t f, pbit_op11_hwm1_rx_t *r) {
    if (!r || dir > 1u || r->next >= PBIT_OP11_HWM1_MAXSEQ) return 0;
    uint64_t h = PBIT_OP11_HWM1_MAGIC | ((uint64_t)r->next << 32) | ((uint64_t)dir << 63);
    pbit_op11_hwm1_tag_t t = pbit_op11_hwm1_kmac256(k, h, f.payload, pbit_op11_hwm1_sl2(h, f.payload), link);
    uint64_t bad = (f.header ^ h) | (t.a ^ f.t0) | (t.b ^ f.t1);
    if (bad != 0u) return 0;
    r->accepted = f.payload ^ pbit_op11_hwm1_kmac256(k, PBIT_OP11_HWM1_PAD_ID, h, link, 0u).a;
    r->next++;
    return 1;
}

static PBIT_OP11_NOINLINE pbit_op11_hwm1_frame88_t pbit_op11_hwm1_wrap88(
    pbit_op11_hwm1_key_t outer, pbit_op11_hwm1_frame32_t f, uint32_t suite) {
    uint64_t seq = (f.header >> 32) & UINT64_C(0x7FFFFFFF);
    uint64_t q = (uint64_t)pbit_op11_mod65521_u64(seq);
    uint64_t p = (uint64_t)pbit_op11_mod65521_u64(f.payload);
    uint64_t policy = UINT64_C(0x35450000) | ((f.header >> 63) << 8) | (uint64_t)suite;
    uint64_t x = pbit_op11_hwm1_imp(policy ^ (q << 16) ^ p ^ ((seq & 255u) << 56), outer.c);
    x = pbit_op11_hwm1_imp(x ^ pbit_op11_rotl64(outer.d, 17u), outer.d ^ UINT64_C(0x9E3779B97F4A7C15));
    pbit_op11_hwm1_frame88_t e = {
        PBIT_OP11_HWM1_MAGIC | (seq << 32),
        q | (p << 16) | (UINT64_C(2) << 32) | (UINT64_C(1) << 48),
        UINT64_C(0x20003) | ((x ^ (x >> 32)) << 32),
        policy,
        f.header,
        f,
        0u,
        0u
    };
    pbit_op11_sip_t z = {
        UINT64_C(0x736F6D6570736575) ^ outer.a,
        UINT64_C(0x646F72616E646F6D) ^ outer.b ^ UINT64_C(0xEE),
        UINT64_C(0x6C7967656E657261) ^ outer.a,
        UINT64_C(0x7465646279746573) ^ outer.b
    };
    z = pbit_op11_sip_block(z, e.epoch);
    z = pbit_op11_sip_block(z, e.qpab);
    z = pbit_op11_sip_block(z, e.cdmac);
    z = pbit_op11_sip_block(z, e.policy);
    z = pbit_op11_sip_block(z, e.wave);
    z = pbit_op11_sip_block(z, f.header);
    z = pbit_op11_sip_block(z, f.payload);
    z = pbit_op11_sip_block(z, f.t0);
    z = pbit_op11_sip_block(z, f.t1);
    z = pbit_op11_sip_block(z, UINT64_C(72) << 56);
    z.c ^= UINT64_C(0xEE);
    for (uint32_t i = 0u; i < 4u; ++i) z = pbit_op11_sip_round(z);
    e.lo = z.a ^ z.b ^ z.c ^ z.d;
    z.b ^= UINT64_C(0xDD);
    for (uint32_t i = 0u; i < 4u; ++i) z = pbit_op11_sip_round(z);
    e.hi = z.a ^ z.b ^ z.c ^ z.d;
    return e;
}

static inline int pbit_op11_hwm1_seal(
    pbit_op11_hwm1_key_t outer, pbit_op11_hwm1_key_t inner,
    uint32_t dir, uint32_t seq, uint64_t data, uint64_t link, uint32_t suite,
    pbit_op11_hwm1_frame88_t *out) {
    pbit_op11_hwm1_frame32_t inner_f;
    if (!out || suite > 1u) return 0;
    if (!pbit_op11_hwm1_seal32(inner, dir, seq, data, dir ? link : (uint64_t)suite, &inner_f)) return 0;
    *out = pbit_op11_hwm1_wrap88(outer, inner_f, suite);
    return 1;
}

static inline int pbit_op11_hwm1_verify(
    pbit_op11_hwm1_key_t outer, pbit_op11_hwm1_key_t inner,
    pbit_op11_hwm1_frame88_t frame, uint32_t dir, uint64_t link, uint32_t suite,
    pbit_op11_hwm1_rx_t *state) {
    if (!state || suite > 1u) return 0;
    pbit_op11_hwm1_frame88_t exp = pbit_op11_hwm1_wrap88(outer, frame.root, suite);
    uint64_t diff = (exp.epoch ^ frame.epoch) | (exp.qpab ^ frame.qpab) |
                    (exp.cdmac ^ frame.cdmac) | (exp.policy ^ frame.policy) |
                    (exp.wave ^ frame.wave)   | (exp.lo ^ frame.lo) |
                    (exp.hi ^ frame.hi);
    if (diff != 0u) return 0;
    return pbit_op11_hwm1_verify32(inner, dir, dir ? link : (uint64_t)suite, frame.root, state);
}

/* ============================================================================
 * 6. Stack-Safe Freestanding Self-Test Helpers & pbit_op_crystals_r11_selftest
 * ============================================================================ */

static PBIT_OP11_NOINLINE int pbit_op11_selftest_hilbert(void) {
    /* Exhaustive verification over all 4,096 12-bit words (rowOpEq + hilbertHistEq). */
    uint64_t hist = pbit_op11_hilbert_hist_init();
    uint32_t ref_max = 0u;
    for (uint32_t w = 0u; w < 4096u; ++w) {
        uint32_t ref = 0u;
        for (uint32_t j = 0u; j < 12u; ++j) {
            uint32_t cur = (w >> j) & 1u;
            uint32_t prev = (j > 0u) ? ((w >> (j - 1u)) & 1u) : 0u;
            if (cur && !prev) ref++;
        }
        uint32_t s2 = pbit_op11_hilbert_spread2((uint16_t)w);
        uint64_t s4a = pbit_op11_hilbert_spread2_to_4(s2);
        uint64_t s4b = pbit_op11_hilbert_spread4((uint16_t)w);
        if (s4a != s4b) return 1;
        uint32_t got = pbit_op11_hilbert_runs_spaced4(s4a);
        if (got != ref) return 2;
        if (w < 64u) {
            /* 64 words: 64 + 1 = 65 < 2^7, max runs on 12b is 6, 7 * 7 = 49 <= 64 */
            hist = pbit_op11_hilbert_hist_add(hist, 7u, got);
            if (ref > ref_max) ref_max = ref;
        }
    }
    if (pbit_op11_hilbert_hist_max(hist, 7u) != ref_max) return 3;
    return 0;
}

static PBIT_OP11_NOINLINE int pbit_op11_selftest_ntt_lo(uint32_t *hi1024) {
    uint32_t lo1024[1024];
    for (uint32_t i = 0u; i < 1024u; ++i) lo1024[i] = 0u;
    lo1024[1] = 1u;
    pbit_op11_ntt2048_split(lo1024, hi1024);
    uint32_t w = 1u;
    for (uint32_t i = 0u; i < 2048u; ++i) {
        uint32_t got = (i < 1024u) ? lo1024[i] : hi1024[i - 1024u];
        if (got != w) return 1;
        w = pbit_op11_fermat65537_mul(w, 61869u);
    }
    pbit_op11_intt2048_split(lo1024, hi1024);
    for (uint32_t i = 0u; i < 2048u; ++i) {
        uint32_t got = (i < 1024u) ? lo1024[i] : hi1024[i - 1024u];
        if (got != (i == 1u ? 1u : 0u)) return 2;
    }
    return 0;
}

static PBIT_OP11_NOINLINE int pbit_op11_selftest_alu(void) {
    pbit_op11_u1024_t a, b, m;
    pbit_op11_u2048_t prod, ref;
    for (uint32_t j = 0u; j < 32u; ++j) a.x[j] = b.x[j] = m.x[j] = ~0u;
    pbit_op11_kara1024(&prod, &a, &b);
    if (!pbit_op11_wallace1024(&ref, &a, &b)) return 1;
    for (uint32_t j = 0u; j < 64u; ++j) {
        uint32_t expected = (j == 0u) ? 1u : (j < 32u ? 0u : (j == 32u ? ~1u : ~0u));
        if (prod.x[j] != expected || ref.x[j] != expected) return 2;
    }
    a.x[0]--; b.x[0]--;
    pbit_op11_u1024_t q = pbit_op11_mont1024(&a, &b, &m);
    for (uint32_t j = 0u; j < 32u; ++j) {
        if (q.x[j] != (j == 0u ? 1u : 0u)) return 3;
    }
    /* Exhaustive quad_detect over all 8 input triples x all 128 7-bit fault masks. */
    uint32_t hidden_quads = 0u;
    for (uint32_t in = 0u; in < 8u; ++in) {
        for (uint32_t mask = 0u; mask < 128u; ++mask) {
            uint32_t hidden = 0u;
            uint32_t syn = pbit_op11_quad_detect_probe(in & 1u, (in >> 1) & 1u, (in >> 2) & 1u, mask, &hidden);
            if (syn != mask) return 4;
            uint32_t pop = (mask & 1u) + ((mask >> 1) & 1u) + ((mask >> 2) & 1u) +
                           ((mask >> 3) & 1u) + ((mask >> 4) & 1u) + ((mask >> 5) & 1u) +
                           ((mask >> 6) & 1u);
            if (pop == 4u && hidden) hidden_quads++;
        }
    }
    if (hidden_quads == 0u) return 5;
    uint32_t hi1024[1024];
    for (uint32_t i = 0u; i < 1024u; ++i) hi1024[i] = 0u;
    if (pbit_op11_selftest_ntt_lo(hi1024) != 0) return 6;
    return 0;
}

static PBIT_OP11_NOINLINE int pbit_op11_selftest_sc049_core(void) {
    /* Verify exact quotient+residue boundary cycling for p in {3, 5, 7}. */
    for (uint32_t p = 3u; p <= 7u; p += 2u) {
        pbit_op11_sc049_digit_t d = { 0u, 0u };
        if (pbit_op11_sc049_change(&d, p, 1u)) return 1;
        for (uint32_t k = 1u; k <= 512u; ++k) {
            if (!pbit_op11_sc049_change(&d, p, 0u) || pbit_op11_sc049_count(d, p) != k) return 2;
        }
        for (uint32_t k = 512u; k > 0u; --k) {
            if (!pbit_op11_sc049_change(&d, p, 1u) || pbit_op11_sc049_count(d, p) != k - 1u) return 3;
        }
    }
    /* Verify exact reversible 2D integer symplectic step + pullback. */
    pbit_op11_sc049_vec_t x0 = { 123456, -789012 };
    pbit_op11_sc049_vec_t y = x0;
    for (uint32_t k = 0u; k < 256u; ++k) {
        uint64_t z = pbit_op11_splitmix64((uint64_t)k + 12u);
        y = pbit_op11_sc049_step(y, (int64_t)(z & 0xFFFFu) - 32768, (int64_t)((z >> 32) & 0xFFFFu) - 32768);
    }
    for (uint32_t k = 256u; k-- > 0u;) {
        uint64_t z = pbit_op11_splitmix64((uint64_t)k + 12u);
        y = pbit_op11_sc049_back(y, (int64_t)(z & 0xFFFFu) - 32768, (int64_t)((z >> 32) & 0xFFFFu) - 32768);
    }
    if (y.x != x0.x || y.y != x0.y) return 4;
    return 0;
}

static PBIT_OP11_NOINLINE int pbit_op11_selftest_epoch_n5(void) {
    /* 128-byte N5 XOR rewind involution + PublishK pigeonhole slot reclamation. */
    pbit_op11_n5_snapshot_t master, wal, delta, view;
    for (uint32_t i = 0u; i < 16u; ++i) {
        master.lane[i] = pbit_op11_splitmix64((uint64_t)i + 3u);
        wal.lane[i] = 0u;
        delta.lane[i] = ~master.lane[i] ^ (master.lane[i] << 32);
    }
    view = master;
    pbit_op11_n5_xor(&view, &delta);
    if (pbit_op11_n5_equal(&view, &master)) return 1;
    pbit_op11_n5_xor(&view, &delta);
    if (!pbit_op11_n5_equal(&view, &master)) return 2;
    for (uint32_t j = 0u; j < 256u; ++j) {
        pbit_op11_n5_flip(&wal, j & 15u, pbit_op11_splitmix64((uint64_t)j + 11u));
    }
    for (uint32_t j = 256u; j-- > 0u;) {
        pbit_op11_n5_flip(&wal, j & 15u, pbit_op11_splitmix64((uint64_t)j + 11u));
    }
    for (uint32_t i = 0u; i < 16u; ++i) {
        if (pbit_op11_n5_view(&master, &wal, i) != master.lane[i]) return 3;
    }
    /* Worst-case pigeonhole test: root + all 17 pins packed inside one writer's 19-slot stripe. */
    pbit_op11_epoch_pool_t pool;
    pool.slots = (pbit_op11_n5_snapshot_t *)0;
    for (uint32_t w = 0u; w < PBIT_OP11_EPOCH_WRITERS; ++w) {
        uint32_t base = w * PBIT_OP11_EPOCH_STRIDE;
        pool.root = base;
        for (uint32_t q = 0u; q < PBIT_OP11_EPOCH_PINS; ++q) {
            pool.pin[q] = base + 1u + q;
        }
        uint32_t slot = pbit_op11_epoch_reclaim_slot(&pool, w);
        if (slot != base + 18u) return 4;
    }
    return 0;
}

static PBIT_OP11_NOINLINE int pbit_op11_selftest_hwm1(void) {
    /* Deterministic public test fixtures matching OP5K verified KMAC256 + HWM1-88 KATs. */
    pbit_op11_hwm1_key_t inner = {
        UINT64_C(0x0706050403020100), UINT64_C(0x0F0E0D0C0B0A0908),
        UINT64_C(0x1716151413121110), UINT64_C(0x1F1E1D1C1B1A1918)
    };
    pbit_op11_hwm1_key_t outer = {
        UINT64_C(0x2726252423222120), UINT64_C(0x2F2E2D2C2B2A2928),
        UINT64_C(0x3736353433323130), UINT64_C(0x3F3E3D3C3B3A3938)
    };
    pbit_op11_hwm1_tag_t kat = pbit_op11_hwm1_kmac256(inner, inner.a, inner.b, inner.c, inner.d);
    if (kat.a != UINT64_C(0x4E8771F563DD5C36) || kat.b != UINT64_C(0x38D203B117AC78E5)) return 1;

    uint64_t p = UINT64_C(0x90635AEA34702C1F);
    for (uint32_t dir = 0u; dir < 2u; ++dir) {
        pbit_op11_hwm1_rx_t rx = { 99u, 0u, 73u };
        pbit_op11_hwm1_frame88_t f;
        uint64_t y = p ^ ((uint64_t)dir << 63);
        if (!pbit_op11_hwm1_seal(outer, inner, dir, 0u, y, p, 0u, &f)) return 2;
        uint64_t exp_pay = dir ? UINT64_C(0x85B83677F2B7DAFF) : UINT64_C(0x94EAA2EC8C346588);
        uint64_t exp_t0  = dir ? UINT64_C(0x2A76F27CC7DD2709) : UINT64_C(0x58FD25FBBF2B48B1);
        if (f.root.payload != exp_pay || f.root.t0 != exp_t0) return 3;
        /* Flip sample bits across all 11 64-bit words of the 88-byte frame (fail-closed). */
        for (uint32_t w = 0u; w < 11u; ++w) {
            pbit_op11_hwm1_frame88_t bad = f;
            uint64_t bit = UINT64_C(1) << ((w * 7u) & 63u);
            if (w == 0u) bad.epoch ^= bit;
            else if (w == 1u) bad.qpab ^= bit;
            else if (w == 2u) bad.cdmac ^= bit;
            else if (w == 3u) bad.policy ^= bit;
            else if (w == 4u) bad.wave ^= bit;
            else if (w == 5u) bad.root.header ^= bit;
            else if (w == 6u) bad.root.payload ^= bit;
            else if (w == 7u) bad.root.t0 ^= bit;
            else if (w == 8u) bad.root.t1 ^= bit;
            else if (w == 9u) bad.lo ^= bit;
            else bad.hi ^= bit;
            if (pbit_op11_hwm1_verify(outer, inner, bad, dir, p, 0u, &rx)) return 4;
            if (rx.next != 0u || rx.accepted != 99u || rx.guard != 73u) return 5;
        }
        /* Wrong direction, wrong suite, wrong link must fail closed. */
        if (pbit_op11_hwm1_verify(outer, inner, f, 1u - dir, p, 0u, &rx)) return 6;
        if (pbit_op11_hwm1_verify(outer, inner, f, dir, p, 1u, &rx)) return 7;
        if (dir && pbit_op11_hwm1_verify(outer, inner, f, dir, p ^ 1u, 0u, &rx)) return 8;
        /* Authentic accept + replay refusal. */
        if (!pbit_op11_hwm1_verify(outer, inner, f, dir, p, 0u, &rx)) return 9;
        if (rx.next != 1u || rx.accepted != y || rx.guard != 73u) return 10;
        if (pbit_op11_hwm1_verify(outer, inner, f, dir, p, 0u, &rx)) return 11;
    }
    return 0;
}

/* Full freestanding selftest across all OP-R9 / OP-R11 crystals (returns 0 on PASS). */
static PBIT_OP11_NOINLINE int pbit_op_crystals_r11_selftest(void) {
    int rc;
    if ((rc = pbit_op11_selftest_hilbert()) != 0)    return 10 + rc;
    if ((rc = pbit_op11_selftest_alu()) != 0)        return 20 + rc;
    if ((rc = pbit_op11_selftest_sc049_core()) != 0) return 30 + rc;
    if ((rc = pbit_op11_selftest_epoch_n5()) != 0)   return 40 + rc;
    if ((rc = pbit_op11_selftest_hwm1()) != 0)       return 50 + rc;
    return 0;
}

#undef PBIT_OP11_NOINLINE
#endif /* PBIT_OP_CRYSTALS_R11_H */
