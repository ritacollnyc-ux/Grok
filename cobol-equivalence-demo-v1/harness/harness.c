/* cobol-equivalence-demo-v1 harness.
 *
 * This is one possible implementation of a checker for the sealed claim.
 * It is not the only possible implementation.
 *
 * It reads the sealed claim JSON, checks the claim SHA-256 against the
 * hash sealed into this file, reads the derived fixed-input file, checks
 * that file's SHA-256 against the hash recorded inside the claim, runs one
 * candidate on each in-domain input using integer cents, and prints
 * ACCEPT or REJECT for each input and overall.
 *
 * It does not read the COBOL source. The COBOL is not executed.
 *
 * Usage: harness CLAIM_JSON FIXED_INPUTS CANDIDATE
 *   CANDIDATE is "correct", "ge", or "rate15".
 *
 * Exit status: 0 overall ACCEPT, 1 overall REJECT, 2 claim or input hash rejected.
 *
 * The SHA-256 implementation below is a small public-domain style
 * implementation written for this demo from the FIPS 180-4 algorithm.
 * Standard library only.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdarg.h>

/* Sealed SHA-256 of claim/cobol_equivalence_claim_v1.json.
 * Filled in after the claim is written. */
static const char EXPECTED_CLAIM_SHA256[] = "56574c339757fa1d0215a7c623e7f332a955c2ee9ea839be24798786b4ef6c14";

typedef struct {
    uint32_t state[8];
    uint64_t bitlen;
    uint8_t data[64];
    size_t datalen;
} sha256_ctx;

static const uint32_t K[64] = {
    0x428a2f98u,0x71374491u,0xb5c0fbcfu,0xe9b5dba5u,0x3956c25bu,0x59f111f1u,0x923f82a4u,0xab1c5ed5u,
    0xd807aa98u,0x12835b01u,0x243185beu,0x550c7dc3u,0x72be5d74u,0x80deb1feu,0x9bdc06a7u,0xc19bf174u,
    0xe49b69c1u,0xefbe4786u,0x0fc19dc6u,0x240ca1ccu,0x2de92c6fu,0x4a7484aau,0x5cb0a9dcu,0x76f988dau,
    0x983e5152u,0xa831c66du,0xb00327c8u,0xbf597fc7u,0xc6e00bf3u,0xd5a79147u,0x06ca6351u,0x14292967u,
    0x27b70a85u,0x2e1b2138u,0x4d2c6dfcu,0x53380d13u,0x650a7354u,0x766a0abbu,0x81c2c92eu,0x92722c85u,
    0xa2bfe8a1u,0xa81a664bu,0xc24b8b70u,0xc76c51a3u,0xd192e819u,0xd6990624u,0xf40e3585u,0x106aa070u,
    0x19a4c116u,0x1e376c08u,0x2748774cu,0x34b0bcb5u,0x391c0cb3u,0x4ed8aa4au,0x5b9cca4fu,0x682e6ff3u,
    0x748f82eeu,0x78a5636fu,0x84c87814u,0x8cc70208u,0x90befffau,0xa4506cebu,0xbef9a3f7u,0xc67178f2u
};

static uint32_t rotr(uint32_t x, uint32_t n) { return (x >> n) | (x << (32 - n)); }

static void sha256_transform(sha256_ctx *ctx, const uint8_t data[64]) {
    uint32_t m[64], a, b, c, d, e, f, g, h, t1, t2;
    for (int i = 0, j = 0; i < 16; i++, j += 4)
        m[i] = ((uint32_t)data[j] << 24) | ((uint32_t)data[j+1] << 16) | ((uint32_t)data[j+2] << 8) | (uint32_t)data[j+3];
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = rotr(m[i-15], 7) ^ rotr(m[i-15], 18) ^ (m[i-15] >> 3);
        uint32_t s1 = rotr(m[i-2], 17) ^ rotr(m[i-2], 19) ^ (m[i-2] >> 10);
        m[i] = m[i-16] + s0 + m[i-7] + s1;
    }
    a = ctx->state[0]; b = ctx->state[1]; c = ctx->state[2]; d = ctx->state[3];
    e = ctx->state[4]; f = ctx->state[5]; g = ctx->state[6]; h = ctx->state[7];
    for (int i = 0; i < 64; i++) {
        uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
        uint32_t ch = (e & f) ^ ((~e) & g);
        t1 = h + S1 + ch + K[i] + m[i];
        uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
        uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        t2 = S0 + maj;
        h = g; g = f; f = e; e = d + t1;
        d = c; c = b; b = a; a = t1 + t2;
    }
    ctx->state[0] += a; ctx->state[1] += b; ctx->state[2] += c; ctx->state[3] += d;
    ctx->state[4] += e; ctx->state[5] += f; ctx->state[6] += g; ctx->state[7] += h;
}

static void sha256_init(sha256_ctx *ctx) {
    ctx->datalen = 0;
    ctx->bitlen = 0;
    ctx->state[0] = 0x6a09e667u; ctx->state[1] = 0xbb67ae85u;
    ctx->state[2] = 0x3c6ef372u; ctx->state[3] = 0xa54ff53au;
    ctx->state[4] = 0x510e527fu; ctx->state[5] = 0x9b05688cu;
    ctx->state[6] = 0x1f83d9abu; ctx->state[7] = 0x5be0cd19u;
}

static void sha256_update(sha256_ctx *ctx, const uint8_t *data, size_t len) {
    for (size_t i = 0; i < len; i++) {
        ctx->data[ctx->datalen++] = data[i];
        if (ctx->datalen == 64) {
            sha256_transform(ctx, ctx->data);
            ctx->bitlen += 512;
            ctx->datalen = 0;
        }
    }
}

static void sha256_final(sha256_ctx *ctx, uint8_t hash[32]) {
    size_t i = ctx->datalen;
    if (ctx->datalen < 56) {
        ctx->data[i++] = 0x80;
        while (i < 56) ctx->data[i++] = 0x00;
    } else {
        ctx->data[i++] = 0x80;
        while (i < 64) ctx->data[i++] = 0x00;
        sha256_transform(ctx, ctx->data);
        memset(ctx->data, 0, 56);
    }
    ctx->bitlen += (uint64_t)ctx->datalen * 8;
    for (int j = 0; j < 8; j++)
        ctx->data[63 - j] = (uint8_t)(ctx->bitlen >> (8 * j));
    sha256_transform(ctx, ctx->data);
    for (int j = 0; j < 8; j++) {
        hash[j*4]   = (uint8_t)(ctx->state[j] >> 24);
        hash[j*4+1] = (uint8_t)(ctx->state[j] >> 16);
        hash[j*4+2] = (uint8_t)(ctx->state[j] >> 8);
        hash[j*4+3] = (uint8_t)(ctx->state[j]);
    }
}


typedef struct { char *buf; size_t len; size_t cap; } memout;

static void mo_init(memout *m) {
    m->cap = 4096;
    m->len = 0;
    m->buf = malloc(m->cap);
    if (m->buf) m->buf[0] = 0;
}

static void mo_printf(memout *m, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    va_list aq;
    va_copy(aq, ap);
    int n = vsnprintf(NULL, 0, fmt, aq);
    va_end(aq);
    if (n < 0) { va_end(ap); return; }
    if (m->len + (size_t)n + 1 > m->cap) {
        size_t nc = m->cap;
        while (m->len + (size_t)n + 1 > nc) nc *= 2;
        char *nb = realloc(m->buf, nc);
        if (!nb) { va_end(ap); return; }
        m->buf = nb;
        m->cap = nc;
    }
    vsnprintf(m->buf + m->len, m->cap - m->len, fmt, ap);
    va_end(ap);
    m->len += (size_t)n;
}

static int sha256_file(const char *path, char out_hex[65]) {
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    sha256_ctx ctx;
    sha256_init(&ctx);
    uint8_t buf[4096];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0)
        sha256_update(&ctx, buf, n);
    if (ferror(f)) { fclose(f); return -1; }
    fclose(f);
    uint8_t hash[32];
    sha256_final(&ctx, hash);
    for (int i = 0; i < 32; i++)
        sprintf(out_hex + i*2, "%02x", hash[i]);
    out_hex[64] = 0;
    return 0;
}

static void sha256_mem(const char *data, size_t len, char out_hex[65]) {
    sha256_ctx ctx;
    sha256_init(&ctx);
    sha256_update(&ctx, (const uint8_t *)data, len);
    uint8_t hash[32];
    sha256_final(&ctx, hash);
    for (int i = 0; i < 32; i++)
        sprintf(out_hex + i*2, "%02x", hash[i]);
    out_hex[64] = 0;
}

static char *read_all(const char *path, size_t *len_out) {
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long n = ftell(f);
    if (n < 0) { fclose(f); return NULL; }
    rewind(f);
    char *buf = malloc((size_t)n + 1);
    if (!buf) { fclose(f); return NULL; }
    if (fread(buf, 1, (size_t)n, f) != (size_t)n) { free(buf); fclose(f); return NULL; }
    fclose(f);
    buf[n] = 0;
    *len_out = (size_t)n;
    return buf;
}

/* Find "key": "value" and copy value. Returns 1 on success. */
static int json_string_field(const char *json, const char *key, char *out, size_t outsz) {
    char pat[128];
    snprintf(pat, sizeof pat, "\"%s\"", key);
    const char *p = strstr(json, pat);
    if (!p) return 0;
    p += strlen(pat);
    while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t') p++;
    if (*p != ':') return 0;
    p++;
    while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t') p++;
    if (*p != '"') return 0;
    p++;
    size_t i = 0;
    while (*p && *p != '"') {
        if (i + 1 >= outsz) return 0;
        out[i++] = *p++;
    }
    if (*p != '"') return 0;
    out[i] = 0;
    return 1;
}

static long long candidate_correct(long long income) {
    if (income > 100000) return income * 10; /* dollars * 0.10 = cents * 10 */
    return 0;
}

static long long candidate_ge(long long income) {
    if (income >= 100000) return income * 10;
    return 0;
}

static long long candidate_rate15(long long income) {
    if (income > 100000) return income * 15; /* 0.15 instead of 0.10 */
    return 0;
}

typedef long long (*candidate_fn)(long long);

static candidate_fn pick_candidate(const char *name) {
    if (strcmp(name, "correct") == 0) return candidate_correct;
    if (strcmp(name, "ge") == 0) return candidate_ge;
    if (strcmp(name, "rate15") == 0) return candidate_rate15;
    return NULL;
}

int main(int argc, char **argv) {
    if (argc != 4) {
        fprintf(stderr, "usage: %s CLAIM_JSON FIXED_INPUTS CANDIDATE\n", argv[0]);
        return 2;
    }
    const char *claim_path = argv[1];
    const char *inputs_path = argv[2];
    const char *cand_name = argv[3];
    candidate_fn cand = pick_candidate(cand_name);
    if (!cand) {
        fprintf(stderr, "unknown candidate: %s\n", cand_name);
        return 2;
    }

    char claim_hash[65], inputs_hash[65];
    if (sha256_file(claim_path, claim_hash) != 0) {
        fprintf(stderr, "cannot read claim: %s\n", claim_path);
        return 2;
    }
    if (sha256_file(inputs_path, inputs_hash) != 0) {
        fprintf(stderr, "cannot read fixed inputs: %s\n", inputs_path);
        return 2;
    }

    size_t claim_len = 0;
    char *claim = read_all(claim_path, &claim_len);
    if (!claim) {
        fprintf(stderr, "cannot read claim\n");
        return 2;
    }

    char recorded_inputs_hash[80];
    if (!json_string_field(claim, "fixed_inputs_sha256", recorded_inputs_hash, sizeof recorded_inputs_hash)) {
        fprintf(stderr, "claim does not record fixed_inputs_sha256\n");
        free(claim);
        return 2;
    }

    memout mout;
    mo_init(&mout);
    if (!mout.buf) { free(claim); return 2; }
    memout *mem = &mout;

    mo_printf(mem, "cobol-equivalence-demo-v1 findings\n");
    mo_printf(mem, "referee: this harness. Constraint Engine v2 reads timeline and prime claims, not this composition type, and was not used.\n");
    mo_printf(mem, "implementation_note: this harness is one possible implementation, not the only one.\n");
    mo_printf(mem, "candidate: %s\n", cand_name);
    mo_printf(mem, "claim_sha256: %s\n", claim_hash);
    mo_printf(mem, "expected_claim_sha256: %s\n", EXPECTED_CLAIM_SHA256);

    int claim_ok = strcmp(claim_hash, EXPECTED_CLAIM_SHA256) == 0;
    mo_printf(mem, "claim_hash_check: %s\n", claim_ok ? "ACCEPT" : "REJECT");
    mo_printf(mem, "fixed_inputs_sha256: %s\n", inputs_hash);
    mo_printf(mem, "claim_recorded_fixed_inputs_sha256: %s\n", recorded_inputs_hash);
    int inputs_ok = strcmp(inputs_hash, recorded_inputs_hash) == 0;
    mo_printf(mem, "fixed_inputs_hash_check: %s\n", inputs_ok ? "ACCEPT" : "REJECT");

    int overall_reject = 0;
    int hash_reject = 0;
    if (!claim_ok || !inputs_ok) {
        hash_reject = 1;
        overall_reject = 1;
        mo_printf(mem, "overall: REJECT\n");
        mo_printf(mem, "reason: sealed claim or fixed-input hash mismatch; candidates were not run.\n");
    } else {
        FILE *in = fopen(inputs_path, "rb");
        if (!in) {
            /* buffer output needs no close */
            free(mout.buf);
            free(claim);
            return 2;
        }
        char line[256];
        int rows = 0;
        while (fgets(line, sizeof line, in)) {
            if (line[0] == '#' || line[0] == '\n' || line[0] == '\r') continue;
            char id[32], income_text[64], branch[32];
            int in_domain = 0;
            long long expected = 0;
            int n = sscanf(line, "%31s %63s %d %lld %31s", id, income_text, &in_domain, &expected, branch);
            if (n < 3) continue;
            rows++;
            if (!in_domain) {
                mo_printf(mem, "%s income=%s OUT_OF_DOMAIN not scored as a candidate result\n", id, income_text);
                continue;
            }
            if (n < 5) {
                mo_printf(mem, "%s PARSE_ERROR REJECT\n", id);
                overall_reject = 1;
                continue;
            }
            char *end = NULL;
            long long income = strtoll(income_text, &end, 10);
            if (!end || *end != '\0') {
                mo_printf(mem, "%s income=%s NOT_INTEGER REJECT\n", id, income_text);
                overall_reject = 1;
                continue;
            }
            long long got = cand(income);
            int ok = (got == expected);
            if (!ok) overall_reject = 1;
            mo_printf(mem, "%s income=%s expected_cents=%lld candidate_cents=%lld %s\n",
                    id, income_text, expected, got, ok ? "ACCEPT" : "REJECT");
        }
        fclose(in);
        mo_printf(mem, "scored_rows_seen: %d\n", rows);
        mo_printf(mem, "overall: %s\n", overall_reject ? "REJECT" : "ACCEPT");
    }

    char findings_hash[65];
    sha256_mem(mout.buf, mout.len, findings_hash);
    fwrite(mout.buf, 1, mout.len, stdout);
    printf("findings_sha256: %s\n", findings_hash);

    free(mout.buf);
    free(claim);
    if (hash_reject) return 2;
    return overall_reject ? 1 : 0;
}
