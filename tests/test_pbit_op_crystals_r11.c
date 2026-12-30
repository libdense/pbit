/*
 * test_pbit_op_crystals_r11.c — Comprehensive verification of OMEGA-PRIME
 * (OP-R9 / OP-R11) crystals wired into pbit via src/pbit_op_crystals_r11.h.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../src/pbit_core.c"

#define CHECK(cond, msg) do {                                            \
    if (!(cond)) {                                                       \
        fprintf(stderr, "FAIL [%s:%d]: %s\n", __FILE__, __LINE__, msg);  \
        return 1;                                                        \
    }                                                                    \
} while (0)

static uint32_t test_xorshift32(uint32_t *s) {
    uint32_t x = *s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x;
    return x;
}

static int test_hilbert_track_d(void) {
    /* All 4,096 12-bit words: exact run count + 64-batch hilbertHistEq max check. */
    uint32_t verified = 0u;
    for (uint32_t batch = 0u; batch < 64u; ++batch) {
        uint64_t hist = pbit_op11_hilbert_hist_init();
        uint32_t ref_max = 0u;
        for (uint32_t k = 0u; k < 64u; ++k) {
            uint32_t w = batch * 64u + k;
            uint32_t ref = 0u;
            for (uint32_t j = 0u; j < 12u; ++j) {
                uint32_t cur = (w >> j) & 1u;
                uint32_t prev = (j > 0u) ? ((w >> (j - 1u)) & 1u) : 0u;
                if (cur && !prev) ref++;
            }
            uint32_t s2 = pbit_op11_hilbert_spread2((uint16_t)w);
            uint64_t s4a = pbit_op11_hilbert_spread2_to_4(s2);
            uint64_t s4b = pbit_op11_hilbert_spread4((uint16_t)w);
            CHECK(s4a == s4b, "spread2_to_4 == spread4");
            uint32_t r1 = pbit_op11_hilbert_runs_spaced4(s4a);
            uint32_t r2 = pbit_op_hilbert_runs12_live((uint16_t)w);
            CHECK(r1 == ref && r2 == ref, "Hilbert constant-op run count matches reference");
            hist = pbit_op_hilbert_hist_step_live(hist, 7u, (uint16_t)w);
            if (ref > ref_max) ref_max = ref;
            verified++;
        }
        CHECK(pbit_op_hilbert_hist_max_live(hist, 7u) == ref_max, "hilbertHistEq max matches");
    }
    CHECK(verified == 4096u, "all 4,096 12-bit words verified");
    return 0;
}

static int u1024_lt(const pbit_op11_u1024_t *a, const pbit_op11_u1024_t *b) {
    for (uint32_t i = 32u; i-- > 0u;) {
        if (a->x[i] != b->x[i]) return a->x[i] < b->x[i];
    }
    return 0;
}

static int test_alu_ntt_quad_track_f(void) {
    uint32_t seed = 0x51A70123u;
    pbit_op11_wallace_work_t *ww = (pbit_op11_wallace_work_t *)calloc(1u, sizeof(*ww));
    CHECK(ww != NULL, "calloc wallace work");

    /* 1. Karatsuba vs. Wallace CSA + schoolbook across 32 random 1,024-bit pairs. */
    for (uint32_t t = 0u; t < 32u; ++t) {
        pbit_op11_u1024_t a, b;
        pbit_op11_u2048_t pk, pw1, pw2, ps;
        for (uint32_t j = 0u; j < 32u; ++j) {
            a.x[j] = (t == 0u) ? ~0u : (t == 1u ? (j == 31u ? 0x80000000u : 0u) : test_xorshift32(&seed));
            b.x[j] = (t == 0u) ? ~0u : (t == 1u ? (j == 0u ? 1u : 0u) : test_xorshift32(&seed));
        }
        pbit_op_kara1024_live(&pk, &a, &b);
        CHECK(pbit_op11_wallace1024_work(&pw1, &a, &b, ww), "wallace1024_work ok");
        if (t < 4u) {
            CHECK(pbit_op_wallace1024_live(&pw2, &a, &b), "wallace1024 stack-split live ok");
            CHECK(memcmp(&pk, &pw2, sizeof(pk)) == 0, "kara1024 == wallace1024");
        }
        pbit_op11_mulrows(ps.x, a.x, b.x, 32u);
        CHECK(memcmp(&pk, &ps, sizeof(pk)) == 0, "kara1024 == schoolbook");
        CHECK(memcmp(&pw1, &ps, sizeof(pw1)) == 0, "wallace1024_work == schoolbook");
    }
    free(ww);

    /* 2. Montgomery 1,024-bit exact identities:
     *    For odd m = 2^1024 - 1, 2^1024 == 1 (mod m), so mont(a, b, m) == (a*b) mod m! */
    pbit_op11_u1024_t m_all1;
    for (uint32_t j = 0u; j < 32u; ++j) m_all1.x[j] = ~0u;
    for (uint32_t t = 0u; t < 16u; ++t) {
        pbit_op11_u1024_t a, b;
        for (uint32_t j = 0u; j < 32u; ++j) {
            a.x[j] = test_xorshift32(&seed);
            b.x[j] = test_xorshift32(&seed);
        }
        a.x[31] &= 0x7FFFFFFFu;
        b.x[31] &= 0x7FFFFFFFu;
        CHECK(u1024_lt(&a, &m_all1) && u1024_lt(&b, &m_all1), "canonical inputs < m");
        pbit_op11_u1024_t r;
        pbit_op_mont1024_live(&r, &a, &b, &m_all1);
        /* Compute exact (a*b) mod (2^1024 - 1) = (lo + hi + carry) mod (2^1024 - 1). */
        pbit_op11_u2048_t prod;
        pbit_op11_kara1024(&prod, &a, &b);
        pbit_op11_u1024_t fold;
        uint64_t c = 0u;
        for (uint32_t j = 0u; j < 32u; ++j) {
            c += (uint64_t)prod.x[j] + (uint64_t)prod.x[j + 32u];
            fold.x[j] = (uint32_t)c;
            c >>= 32;
        }
        for (uint32_t j = 0u; j < 32u && c; ++j) {
            c += (uint64_t)fold.x[j];
            fold.x[j] = (uint32_t)c;
            c >>= 32;
        }
        if (memcmp(&fold, &m_all1, sizeof(fold)) == 0) {
            memset(&fold, 0, sizeof(fold));
        }
        CHECK(memcmp(&r, &fold, sizeof(r)) == 0, "mont1024 matches exact (a*b) mod (2^1024-1)");
    }

    /* 3. 2,048-point Fermat-65537 NTT: impulse, exact round-trip, and cyclic convolution. */
    uint32_t *va = (uint32_t *)calloc(2048u, sizeof(uint32_t));
    uint32_t *vb = (uint32_t *)calloc(2048u, sizeof(uint32_t));
    uint32_t *fa = (uint32_t *)calloc(2048u, sizeof(uint32_t));
    uint32_t *fb = (uint32_t *)calloc(2048u, sizeof(uint32_t));
    CHECK(va && vb && fa && fb, "calloc NTT buffers");

    /* Impulse response check */
    va[1] = 1u;
    pbit_op_ntt2048_live(va, 0u);
    uint32_t w = 1u;
    for (uint32_t i = 0u; i < 2048u; ++i) {
        CHECK(va[i] == w, "NTT impulse matches powers of 61869 mod 65537");
        w = pbit_op11_fermat65537_mul(w, 61869u);
    }

    /* Random round-trip + cyclic convolution against direct schoolbook reference */
    for (uint32_t i = 0u; i < 2048u; ++i) {
        va[i] = (i < 64u) ? (test_xorshift32(&seed) % 65537u) : 0u;
        vb[i] = (i < 64u) ? (test_xorshift32(&seed) % 65537u) : 0u;
        fa[i] = va[i];
        fb[i] = vb[i];
    }
    pbit_op_ntt2048_live(fa, 0u);
    pbit_op_ntt2048_live(fb, 0u);
    for (uint32_t i = 0u; i < 2048u; ++i) {
        fa[i] = pbit_op11_fermat65537_mul(fa[i], fb[i]);
    }
    pbit_op_ntt2048_live(fa, 1u);
    for (uint32_t k = 0u; k < 256u; ++k) {
        uint32_t ref = 0u;
        for (uint32_t i = 0u; i < 64u; ++i) {
            uint32_t j = (k + 2048u - i) & 2047u;
            if (j < 64u) {
                uint32_t prod = pbit_op11_fermat65537_mul(va[i], vb[j]);
                ref += prod;
                if (ref >= 65537u) ref -= 65537u;
            }
        }
        CHECK(fa[k] == ref, "NTT cyclic convolution matches exact schoolbook mod 65537");
    }
    free(va); free(vb); free(fa); free(fb);

    /* 4. quad_detect 7-site monitor: all 35 quad faults x 8 inputs + random sweep. */
    uint32_t quad_total = 0u, quad_hidden = 0u;
    for (uint32_t in = 0u; in < 8u; ++in) {
        for (uint32_t f = 1u; f <= 8u; f <<= 1) {
            for (uint32_t g = f << 1; g <= 16u; g <<= 1) {
                for (uint32_t h = g << 1; h <= 32u; h <<= 1) {
                    for (uint32_t l = h << 1; l <= 64u; l <<= 1) {
                        uint32_t flags = f | g | h | l;
                        uint32_t hidden = 0u;
                        uint32_t syn = pbit_op_quad_detect_live(
                            in & 1u, (in >> 1) & 1u, (in >> 2) & 1u, flags, &hidden);
                        CHECK(syn == flags, "quad_detect catches 100% of quad faults");
                        quad_total++;
                        quad_hidden += hidden;
                    }
                }
            }
        }
    }
    CHECK(quad_total == 8u * 35u && quad_hidden > 0u, "all 280 quad-fault cases verified");
    return 0;
}

static int test_sc049_16384_track_d_r9(void) {
    /* 1. Full 16-bit quotient + residue cycling across p in {3, 5, 7}. */
    for (uint32_t p = 3u; p <= 7u; p += 2u) {
        pbit_op11_sc049_digit_t d = { 0u, 0u };
        CHECK(!pbit_op11_sc049_change(&d, p, 1u), "underflow refused");
        uint32_t max_k = 65536u * p - 1u;
        for (uint32_t k = 1u; k <= max_k; ++k) {
            CHECK(pbit_op11_sc049_change(&d, p, 0u) && pbit_op11_sc049_count(d, p) == k,
                  "forward quotient+residue step exact");
        }
        CHECK(!pbit_op11_sc049_change(&d, p, 0u) && pbit_op11_sc049_count(d, p) == max_k,
              "overflow refused");
        for (uint32_t k = max_k; k > 0u; --k) {
            CHECK(pbit_op11_sc049_change(&d, p, 1u) && pbit_op11_sc049_count(d, p) == k - 1u,
                  "backward quotient+residue step exact");
        }
    }

    /* 2. 16,384-expert out-of-order commutativity, drift bound, and exact zero-forgetting reversal. */
    pbit_op11_sc049_table_t *ta = (pbit_op11_sc049_table_t *)calloc(1u, sizeof(*ta));
    pbit_op11_sc049_table_t *tb = (pbit_op11_sc049_table_t *)calloc(1u, sizeof(*tb));
    CHECK(ta != NULL && tb != NULL, "calloc SC-049 tables");

    for (uint32_t p = 3u; p <= 7u; p += 2u) {
        CHECK(pbit_op_sc049_init_live(ta, p) && pbit_op_sc049_init_live(tb, p), "sc049 init live");
        for (uint32_t t = 0u; t < 262144u; ++t) {
            uint32_t u = (t * 174293u + 787u) & 262143u;
            uint32_t ia = (uint32_t)pbit_op11_splitmix64((uint64_t)t + 112u) & 16383u;
            uint32_t ib = (uint32_t)pbit_op11_splitmix64((uint64_t)u + 112u) & 16383u;
            CHECK(pbit_op_sc049_update_live(ta, ia, 0u), "update ta live");
            CHECK(pbit_op_sc049_update_live(tb, ib, 0u), "update tb live");
        }
        int64_t net = 0;
        uint64_t sum = 0u;
        for (uint32_t j = 0u; j < PBIT_OP11_SC049_EXPERTS; ++j) {
            uint32_t xa = pbit_op11_sc049_count(ta->c[j], p);
            uint32_t xb = pbit_op11_sc049_count(tb->c[j], p);
            CHECK(ta->c[j].r < p && xa == xb, "out-of-order commutativity exact");
            sum += xa;
            net += (j & 1u) ? -(int64_t)xa : (int64_t)xa;
        }
        CHECK(net == ta->net && net == tb->net, "signed net conserved");
        CHECK(sum == 262144u, "total expert count conserved");
        uint64_t drift = pbit_op_sc049_quartic_drift_live(ta);
        CHECK(drift <= UINT64_C(339738624), "quartic drift within OP-R9 <1e-27 Q30/Q32 bound");

        for (uint32_t t = 262144u; t-- > 0u;) {
            uint32_t u = (t * 174293u + 787u) & 262143u;
            uint32_t ia = (uint32_t)pbit_op11_splitmix64((uint64_t)t + 112u) & 16383u;
            uint32_t ib = (uint32_t)pbit_op11_splitmix64((uint64_t)u + 112u) & 16383u;
            CHECK(pbit_op_sc049_update_live(ta, ia, 1u), "undo ta live");
            CHECK(pbit_op_sc049_update_live(tb, ib, 1u), "undo tb live");
        }
        CHECK(ta->net == 0 && tb->net == 0, "net rewound to 0");
        for (uint32_t j = 0u; j < PBIT_OP11_SC049_EXPERTS; ++j) {
            CHECK(pbit_op11_sc049_count(ta->c[j], p) == 0u &&
                  pbit_op11_sc049_count(tb->c[j], p) == 0u,
                  "all 16,384 experts rewound to 0");
        }
    }
    free(ta);
    free(tb);

    /* 3. Exact reversible 2D integer symplectic step + pullback adjoint check. */
    for (uint32_t t = 0u; t < 1024u; ++t) {
        uint64_t h = pbit_op11_splitmix64((uint64_t)t + 555u);
        pbit_op11_sc049_vec_t x = { (int64_t)(h & 0xFFFFFFu), (int64_t)((h >> 24) & 0xFFFFFFu) };
        pbit_op11_sc049_vec_t u = { (int64_t)(h & 0xFFFFu), (int64_t)(h >> 48) };
        pbit_op11_sc049_vec_t v = { u.y, -u.x };
        pbit_op11_sc049_vec_t ei = { 1, 0 }, ej = { 0, 1 };
        pbit_op11_sc049_vec_t y = x, a = u, b = v;
        for (uint32_t k = 0u; k < 512u; ++k) {
            uint64_t z = pbit_op11_splitmix64(512ULL * t + k + 12u);
            y = pbit_op11_sc049_step(y, (int64_t)(z & 0xFFFFFFu) - 8388608, (int64_t)(z >> 40) - 8388608);
            ei = pbit_op11_sc049_step(ei, 0, 0);
            ej = pbit_op11_sc049_step(ej, 0, 0);
        }
        for (uint32_t k = 512u; k-- > 0u;) {
            uint64_t z = pbit_op11_splitmix64(512ULL * t + k + 12u);
            y = pbit_op11_sc049_back(y, (int64_t)(z & 0xFFFFFFu) - 8388608, (int64_t)(z >> 40) - 8388608);
            a = pbit_op11_sc049_pull(a);
            b = pbit_op11_sc049_pull(b);
        }
        CHECK(y.x == x.x && y.y == x.y, "symplectic step/back exact inverse");
        CHECK(a.x == u.x * ei.x + u.y * ei.y && a.y == u.x * ej.x + u.y * ej.y, "pull adjoint a exact");
        CHECK(b.x == v.x * ei.x + v.y * ei.y && b.y == v.x * ej.x + v.y * ej.y, "pull adjoint b exact");
    }
    return 0;
}

static int test_epoch_reclaim_n5_track_e(void) {
    pbit_op11_n5_snapshot_t *slots = (pbit_op11_n5_snapshot_t *)calloc(
        PBIT_OP11_EPOCH_SLOTS, sizeof(pbit_op11_n5_snapshot_t));
    CHECK(slots != NULL, "calloc 304 epoch slots");

    pbit_op11_epoch_pool_t pool;
    CHECK(pbit_op_epoch_init_live(&pool, slots), "epoch pool init live");
    pbit_op11_n5_snapshot_t initial = slots[0];
    pbit_op11_n5_snapshot_t saved_pins[PBIT_OP11_EPOCH_PINS];
    uint32_t pin_slots[PBIT_OP11_EPOCH_PINS];

    /* Pin reader 0 permanently at epoch 0 (simulates stalled observer; PublishK.reclaim). */
    pin_slots[0] = pbit_op_epoch_pin_enter_live(&pool, 0u);
    saved_pins[0] = slots[pin_slots[0]];
    for (uint32_t q = 1u; q < PBIT_OP11_EPOCH_PINS; ++q) {
        pin_slots[q] = PBIT_OP11_EPOCH_SLOTS;
    }

    pbit_op11_n5_snapshot_t total_delta = {{0}};
    for (uint32_t step = 0u; step < 16384u; ++step) {
        uint32_t writer = step & 15u;
        pbit_op11_n5_snapshot_t delta;
        for (uint32_t i = 0u; i < 16u; ++i) {
            delta.lane[i] = pbit_op11_splitmix64(((uint64_t)step << 4) + i + 1u);
        }
        uint32_t published = PBIT_OP11_EPOCH_SLOTS;
        CHECK(pbit_op_epoch_publish_xor_live(&pool, writer, &delta, &published),
              "epoch_publish_xor_live succeeds with bounded 304 slots");
        CHECK(published < PBIT_OP11_EPOCH_SLOTS && published != pin_slots[0],
              "published slot never clobbers pinned observer");
        pbit_op11_n5_xor(&total_delta, &delta);

        /* Rotate readers 1..16 across live epochs and verify every active pin stays intact. */
        uint32_t r = 1u + (step & 15u);
        if (pin_slots[r] < PBIT_OP11_EPOCH_SLOTS) {
            CHECK(pbit_op11_n5_equal(&slots[pin_slots[r]], &saved_pins[r]),
                  "pinned reader snapshot preserved bit-for-bit across epochs");
            pbit_op_epoch_pin_exit_live(&pool, r);
        }
        pin_slots[r] = pbit_op_epoch_pin_enter_live(&pool, r);
        saved_pins[r] = slots[pin_slots[r]];
    }

    /* Stalled reader 0 at slot 0 is STILL bit-identical after 16,384 commits! */
    CHECK(pbit_op11_n5_equal(&slots[pin_slots[0]], &saved_pins[0]),
          "stalled reader 0 untouched after 16,384 commits");
    for (uint32_t q = 1u; q < PBIT_OP11_EPOCH_PINS; ++q) {
        if (pin_slots[q] < PBIT_OP11_EPOCH_SLOTS) {
            CHECK(pbit_op11_n5_equal(&slots[pin_slots[q]], &saved_pins[q]),
                  "active pinned reader intact");
            pbit_op_epoch_pin_exit_live(&pool, q);
        }
    }
    pbit_op_epoch_pin_exit_live(&pool, 0u);

    /* Exact 128 B N5 XOR rewind from latest root recovers initial master bit-for-bit. */
    pbit_op11_n5_snapshot_t rewound = slots[pool.root];
    pbit_op11_n5_xor(&rewound, &total_delta);
    CHECK(memcmp(&rewound, &initial, 128u) == 0, "128 B N5 XOR rewind memcmp == 0");

    free(slots);
    return 0;
}

static int test_hwm1_88_bidirectional_track_g(void) {
    pbit_op11_hwm1_key_t k_in  = {
        UINT64_C(0x0706050403020100), UINT64_C(0x0F0E0D0C0B0A0908),
        UINT64_C(0x1716151413121110), UINT64_C(0x1F1E1D1C1B1A1918)
    };
    pbit_op11_hwm1_key_t k_out = {
        UINT64_C(0x2726252423222120), UINT64_C(0x2F2E2D2C2B2A2928),
        UINT64_C(0x3736353433323130), UINT64_C(0x3F3E3D3C3B3A3938)
    };

    /* 1. Exhaustive 704/704 single-bit tamper rejection in BOTH directions (dir=0, dir=1). */
    uint64_t p = UINT64_C(0x90635AEA34702C1F);
    for (uint32_t dir = 0u; dir < 2u; ++dir) {
        pbit_op11_hwm1_rx_t rx = { 99u, 0u, 52u };
        pbit_op11_hwm1_rx_t snapshot = rx;
        pbit_op11_hwm1_frame88_t frame;
        uint64_t y = p ^ ((uint64_t)dir << 63);
        CHECK(pbit_op_hwm1_seal_live(k_out, k_in, dir, 0u, y, p, 0u, &frame), "seal88 live ok");
        for (uint32_t bit = 0u; bit < 704u; ++bit) {
            pbit_op11_hwm1_frame88_t mut = frame;
            uint8_t *bytes = (uint8_t *)&mut;
            bytes[bit >> 3] ^= (uint8_t)(1u << (bit & 7u));
            CHECK(!pbit_op_hwm1_verify_live(k_out, k_in, mut, dir, p, 0u, &rx),
                  "single-bit tamper rejected");
            CHECK(memcmp(&rx, &snapshot, sizeof(rx)) == 0,
                  "fail-closed rx unchanged on tamper");
        }
        /* Wrong key, wrong direction, wrong suite, wrong link */
        pbit_op11_hwm1_key_t bad_in = k_in; bad_in.d ^= 1u;
        pbit_op11_hwm1_key_t bad_out = k_out; bad_out.a ^= 1u;
        CHECK(!pbit_op_hwm1_verify_live(k_out, bad_in, frame, dir, p, 0u, &rx), "bad inner key rejected");
        CHECK(!pbit_op_hwm1_verify_live(bad_out, k_in, frame, dir, p, 0u, &rx), "bad outer key rejected");
        CHECK(!pbit_op_hwm1_verify_live(k_out, k_in, frame, 1u - dir, p, 0u, &rx), "wrong dir rejected");
        CHECK(!pbit_op_hwm1_verify_live(k_out, k_in, frame, dir, p, 1u, &rx), "wrong suite rejected");
        if (dir) {
            CHECK(!pbit_op_hwm1_verify_live(k_out, k_in, frame, dir, p ^ 1u, 0u, &rx), "wrong link rejected");
        }
        CHECK(memcmp(&rx, &snapshot, sizeof(rx)) == 0, "rx unchanged after all rejections");

        /* Authentic accept + immediate replay rejection */
        CHECK(pbit_op_hwm1_verify_live(k_out, k_in, frame, dir, p, 0u, &rx), "authentic accept");
        CHECK(rx.next == 1u && rx.accepted == y && rx.guard == 52u, "rx state updated");
        CHECK(!pbit_op_hwm1_verify_live(k_out, k_in, frame, dir, p, 0u, &rx), "replay rejected");
        CHECK(rx.next == 1u && rx.accepted == y && rx.guard == 52u, "rx unchanged on replay");
    }

    /* 2. Two-hop bidirectional relay across 64 sequence numbers + sequence ceiling gate. */
    pbit_op11_hwm1_key_t a = k_in, b = {7, 11, 13, 17}, c = {19, 23, 29, 31}, d = {37, 41, 43, 47};
    pbit_op11_hwm1_rx_t rx_in = {0, 0, 1}, rx_mid = {0, 0, 2}, rx_back = {0, 0, 3}, rx_out = {0, 0, 4};
    for (uint32_t seq = 0u; seq < 64u; ++seq) {
        uint64_t x = UINT64_C(0xABCD3456) * (uint64_t)(seq + 1u);
        pbit_op11_hwm1_frame88_t f0, f1, f2, f3;
        CHECK(pbit_op_hwm1_seal_live(b, a, 0u, seq, x, 0u, 0u, &f0), "hop1 req seal");
        CHECK(pbit_op_hwm1_verify_live(b, a, f0, 0u, 0u, 0u, &rx_in) && rx_in.accepted == x, "hop1 req verify");
        CHECK(pbit_op_hwm1_seal_live(d, c, 0u, seq, rx_in.accepted, 0u, 0u, &f1), "hop2 req seal");
        CHECK(!pbit_op_hwm1_verify_live(d, c, f0, 0u, 0u, 0u, &rx_mid), "cross-hop frame refused");
        CHECK(pbit_op_hwm1_verify_live(d, c, f1, 0u, 0u, 0u, &rx_mid) && rx_mid.accepted == x, "hop2 req verify");
        CHECK(pbit_op_hwm1_seal_live(d, c, 1u, seq, ~rx_mid.accepted, rx_mid.accepted, 0u, &f2), "hop2 rep seal");
        CHECK(!pbit_op_hwm1_verify_live(d, c, f2, 1u, x + 1u, 0u, &rx_back), "wrong reply link refused");
        CHECK(pbit_op_hwm1_verify_live(d, c, f2, 1u, x, 0u, &rx_back) && rx_back.accepted == ~x, "hop2 rep verify");
        CHECK(pbit_op_hwm1_seal_live(b, a, 1u, seq, rx_back.accepted, rx_in.accepted, 0u, &f3), "hop1 rep seal");
        CHECK(pbit_op_hwm1_verify_live(b, a, f3, 1u, x, 0u, &rx_out) && rx_out.accepted == ~x, "hop1 rep verify");
    }
    pbit_op11_hwm1_frame88_t maxf;
    CHECK(pbit_op_hwm1_seal_live(b, a, 0u, 0x7FFFFFFEu, 9u, 0u, 0u, &maxf), "seq max-1 allowed");
    CHECK(!pbit_op_hwm1_seal_live(b, a, 0u, 0x7FFFFFFFu, 8u, 0u, 0u, &maxf), "seq ceiling fail-closed");

    /* 3. Live pbit_core 64-byte HWM1 seal + fail-closed verify round-trip */
    pbit_init(1000ULL, 0x51A701239E3779B9ULL);
    uint64_t bsink = pbit_probe_batch(7ULL, 1000ULL, 64u, NULL, NULL);
    PbitHwm1Frame64 f64;
    pbit_hwm1_seal_frame(7ULL, 1000ULL, 64ULL, bsink, &f64);
    CHECK(pbit_hwm1_verify_frame(&f64, bsink) == 1, "pbit_hwm1_verify_frame authentic");
    f64.daat_seal[2] ^= 1ULL;
    CHECK(pbit_hwm1_verify_frame(&f64, bsink) == 0, "pbit_hwm1_verify_frame rejects tamper");

    /* 4. Live pbit_rewind fail-closed vault tamper check */
    CHECK(pbit_write(0ULL, 12345ULL, 0xCAFEBABE12345678ULL, PBIT_N3A_DIRECT) == 0, "pbit_write ok");
    uint32_t slot = g_undo[g_undo_len - 1u].slot_idx;
    g_vault[slot].carrier.lane[0] ^= 1u;
    CHECK(pbit_rewind(1u) == -1, "pbit_rewind fails closed on tampered vault");
    g_vault[slot].carrier.lane[0] ^= 1u;
    CHECK(pbit_rewind(1u) == 1, "pbit_rewind succeeds on authentic vault");
    return 0;
}

int main(void) {
    /* Verify zero ABI regression on core pbit selftest */
    PbitSelftestReport *core_rep = pbit_selftest(1000ULL);
    CHECK(core_rep->passed == 1u && core_rep->selftest_hash == 0xad7e6e0eu, "core pbit_selftest parity");
    int rc = pbit_op_crystals_r11_selftest_live();
    CHECK(rc == 0, "pbit_op_crystals_r11_selftest_live()");
    if (test_hilbert_track_d() != 0) return 2;
    if (test_alu_ntt_quad_track_f() != 0) return 3;
    if (test_sc049_16384_track_d_r9() != 0) return 4;
    if (test_epoch_reclaim_n5_track_e() != 0) return 5;
    if (test_hwm1_88_bidirectional_track_g() != 0) return 6;
    printf("PBIT_OP_CRYSTALS_R11_ALL_PASS (hilbert=4096 alu=1024b ntt=2048pt sc049=16384 epoch=304x128B hwm1_88=704/704x2)\n");
    return 0;
}
