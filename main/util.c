#include "util.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ================= string builder ================= */

void sb_init(sb_t *b) {
    b->cap = 64;
    b->len = 0;
    b->oom = 0;
    b->s = malloc(b->cap);
    if (b->s) b->s[0] = 0;
    else { b->cap = 0; b->oom = 1; }
}

void sb_free(sb_t *b) {
    free(b->s);
    b->s = NULL;
    b->len = b->cap = 0;
    b->oom = 0;
}

void sb_reset(sb_t *b) {
    b->len = 0;
    if (b->s) b->s[0] = 0;
}

static void sb_grow(sb_t *b, size_t need) {
    if (b->oom) return;
    if (!b->s) { b->oom = 1; return; }
    if (b->len + need + 1 <= b->cap) return;
    size_t nc = b->cap ? b->cap : 64;
    while (nc < b->len + need + 1) {
        if (nc > (16u * 1024u * 1024u)) { b->oom = 1; return; }
        nc *= 2;
    }
    char *ns = realloc(b->s, nc);
    if (!ns) { b->oom = 1; return; }
    b->s = ns;
    b->cap = nc;
}

void sb_putc(sb_t *b, char c) {
    sb_grow(b, 1);
    if (b->oom) return;
    b->s[b->len++] = c;
    b->s[b->len] = 0;
}

void sb_addn(sb_t *b, const char *s, size_t n) {
    sb_grow(b, n);
    if (b->oom) return;
    memcpy(b->s + b->len, s, n);
    b->len += n;
    b->s[b->len] = 0;
}

void sb_adds(sb_t *b, const char *s) {
    if (!s) return;
    sb_addn(b, s, strlen(s));
}

void sb_addf(sb_t *b, const char *fmt, ...) {
    char tmp[1024];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(tmp, sizeof tmp, fmt, ap);
    va_end(ap);
    if (n > 0) sb_addn(b, tmp, (size_t)(n < (int)sizeof tmp ? n : (int)sizeof tmp - 1));
}

char *sb_str(sb_t *b) { return b->s ? b->s : (char *)""; }

/* ================= JSON DOM (arena allocated, low memory) ================= */

typedef struct jv_chunk {
    struct jv_chunk *next;
    size_t used, cap;
    char data[];
} jv_chunk_t;

typedef struct jv_key {
    struct jv_key *next;
    char s[];
} jv_key_t;

typedef struct {
    jv_chunk_t *chunks;
    jv_key_t *keys;   /* interned object keys (shared) */
} jv_arena_t;

static void arena_free(jv_arena_t *ar) {
    if (!ar) return;
    jv_chunk_t *c = ar->chunks;
    while (c) { jv_chunk_t *n = c->next; free(c); c = n; }
    free(ar);
}

static void *arena_alloc(jv_arena_t *ar, size_t n) {
    n = (n + 7u) & ~(size_t)7u;
    if (n == 0) n = 8;
    jv_chunk_t *c = ar->chunks;
    if (!c || c->cap - c->used < n) {
        size_t cap = n > 3072 ? n : 3072;
        c = malloc(sizeof(jv_chunk_t) + cap);
        if (!c) return NULL;
        c->next = ar->chunks;
        c->used = 0;
        c->cap = cap;
        ar->chunks = c;
    }
    void *r = c->data + c->used;
    c->used += n;
    return r;
}

static const char *arena_intern(jv_arena_t *ar, const char *s) {
    for (jv_key_t *k = ar->keys; k; k = k->next) if (!strcmp(k->s, s)) return k->s;
    size_t len = strlen(s);
    jv_key_t *k = arena_alloc(ar, sizeof(jv_key_t) + len + 1);
    if (!k) return NULL;
    memcpy(k->s, s, len + 1);
    k->next = ar->keys;
    ar->keys = k;
    return k->s;
}

void jv_free(jv_t *v) {
    if (!v) return;
    arena_free((jv_arena_t *)v->ar);
}

typedef struct {
    char *p;           /* read cursor (buffer is decoded in place) */
    int depth;
    jv_arena_t *ar;
    char *out;         /* last decoded string (points into the input buffer) */
    size_t out_len;
} jp_t;

static void jp_ws(jp_t *p) {
    while (*p->p == ' ' || *p->p == '\n' || *p->p == '\r' || *p->p == '\t') p->p++;
}

static jv_t *jv_new(jp_t *p, int type) {
    jv_t *v = arena_alloc(p->ar, sizeof(jv_t));
    if (!v) return NULL;
    memset(v, 0, sizeof *v);
    v->type = type;
    v->ar = p->ar;
    return v;
}

static void jv_append(jv_t *parent, jv_t *item, const char *key) {
    item->key = key;
    if (!parent->items) { parent->items = item; return; }
    jv_t *t = parent->items;
    while (t->next) t = t->next;
    t->next = item;
}

static int hexv(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static char *put_utf8(char *w, unsigned cp) {
    if (cp < 0x80) *w++ = (char)cp;
    else if (cp < 0x800) {
        *w++ = (char)(0xC0 | (cp >> 6));
        *w++ = (char)(0x80 | (cp & 0x3F));
    } else if (cp < 0x10000) {
        *w++ = (char)(0xE0 | (cp >> 12));
        *w++ = (char)(0x80 | ((cp >> 6) & 0x3F));
        *w++ = (char)(0x80 | (cp & 0x3F));
    } else {
        *w++ = (char)(0xF0 | (cp >> 18));
        *w++ = (char)(0x80 | ((cp >> 12) & 0x3F));
        *w++ = (char)(0x80 | ((cp >> 6) & 0x3F));
        *w++ = (char)(0x80 | (cp & 0x3F));
    }
    return w;
}

/* Decode a JSON string starting at p->p ('"') in place. The decoded bytes are
 * always shorter than the encoded ones, so writing over the input is safe.
 * Returns 1 on success; p->out points at the NUL-terminated result. */
static int jp_read_string(jp_t *p) {
    if (*p->p != '"') return 0;
    char *start = p->p + 1;
    char *w = start;
    char *r = start;
    while (*r && *r != '"') {
        unsigned char c = (unsigned char)*r++;
        if (c == '\\') {
            c = (unsigned char)*r++;
            if (!c) return 0;
            switch (c) {
                case '"': *w++ = '"'; break;
                case '\\': *w++ = '\\'; break;
                case '/': *w++ = '/'; break;
                case 'b': *w++ = '\b'; break;
                case 'f': *w++ = '\f'; break;
                case 'n': *w++ = '\n'; break;
                case 'r': *w++ = '\r'; break;
                case 't': *w++ = '\t'; break;
                case 'u': {
                    unsigned cp = 0;
                    for (int i = 0; i < 4; i++) {
                        int h = hexv(*r++);
                        if (h < 0) return 0;
                        cp = (cp << 4) | (unsigned)h;
                    }
                    if (cp >= 0xD800 && cp <= 0xDBFF && r[0] == '\\' && r[1] == 'u') {
                        r += 2;
                        unsigned lo = 0;
                        for (int i = 0; i < 4; i++) {
                            int h = hexv(*r++);
                            if (h < 0) return 0;
                            lo = (lo << 4) | (unsigned)h;
                        }
                        cp = 0x10000 + ((cp - 0xD800) << 10) + (lo - 0xDC00);
                    }
                    w = put_utf8(w, cp);
                    break;
                }
                default: return 0;
            }
        } else {
            *w++ = (char)c;
        }
    }
    if (*r != '"') return 0;
    p->out = start;
    p->out_len = (size_t)(w - start);
    *w = 0;
    p->p = r + 1;
    return 1;
}

static jv_t *jp_value(jp_t *p) {
    if (p->depth > 24) return NULL;
    jp_ws(p);
    char c = *p->p;
    if (c == '{') {
        p->p++;
        p->depth++;
        jv_t *o = jv_new(p, JV_OBJ);
        if (!o) { p->depth--; return NULL; }
        jp_ws(p);
        if (*p->p == '}') { p->p++; p->depth--; return o; }
        while (*p->p) {
            jp_ws(p);
            if (!jp_read_string(p)) { p->depth--; return NULL; }
            const char *key = arena_intern(p->ar, p->out);
            if (!key) { p->depth--; return NULL; }
            jp_ws(p);
            if (*p->p != ':') { p->depth--; return NULL; }
            p->p++;
            jv_t *val = jp_value(p);
            if (!val) { p->depth--; return NULL; }
            jv_append(o, val, key);
            jp_ws(p);
            if (*p->p == ',') { p->p++; continue; }
            if (*p->p == '}') { p->p++; break; }
            p->depth--;
            return NULL;
        }
        p->depth--;
        return o;
    }
    if (c == '[') {
        p->p++;
        p->depth++;
        jv_t *a = jv_new(p, JV_ARR);
        if (!a) { p->depth--; return NULL; }
        jp_ws(p);
        if (*p->p == ']') { p->p++; p->depth--; return a; }
        while (*p->p) {
            jv_t *val = jp_value(p);
            if (!val) { p->depth--; return NULL; }
            jv_append(a, val, NULL);
            jp_ws(p);
            if (*p->p == ',') { p->p++; continue; }
            if (*p->p == ']') { p->p++; break; }
            p->depth--;
            return NULL;
        }
        p->depth--;
        return a;
    }
    if (c == '"') {
        if (!jp_read_string(p)) return NULL;
        jv_t *v = jv_new(p, JV_STR);
        if (!v) return NULL;
        v->str = p->out;
        return v;
    }
    if (!strncmp(p->p, "true", 4)) { p->p += 4; jv_t *v = jv_new(p, JV_BOOL); if (v) v->num = 1; return v; }
    if (!strncmp(p->p, "false", 5)) { p->p += 5; return jv_new(p, JV_BOOL); }
    if (!strncmp(p->p, "null", 4)) { p->p += 4; return jv_new(p, JV_NULL); }
    {
        char *end = NULL;
        double d = strtod(p->p, &end);
        if (end == p->p) return NULL;
        p->p = end;
        jv_t *v = jv_new(p, JV_NUM);
        if (v) v->num = d;
        return v;
    }
}

jv_t *jv_parse(char *s) {
    if (!s) return NULL;
    jv_arena_t *ar = calloc(1, sizeof *ar);
    if (!ar) return NULL;
    jp_t p;
    memset(&p, 0, sizeof p);
    p.p = s;
    p.ar = ar;
    jv_t *root = jp_value(&p);
    if (!root) { arena_free(ar); return NULL; }
    return root;
}

const jv_t *jv_get(const jv_t *o, const char *key) {
    if (!o || o->type != JV_OBJ) return NULL;
    for (const jv_t *c = o->items; c; c = c->next) {
        if (c->key && !strcmp(c->key, key)) return c;
    }
    return NULL;
}

const char *jv_str(const jv_t *o, const char *key, const char *def) {
    const jv_t *v = jv_get(o, key);
    if (!v) return def;
    if (v->type == JV_STR) return v->str ? v->str : def;
    return def;
}

double jv_num(const jv_t *o, const char *key, double def) {
    const jv_t *v = jv_get(o, key);
    if (!v) return def;
    if (v->type == JV_NUM) return v->num;
    if (v->type == JV_STR) return atof(v->str);
    return def;
}

int jv_bool(const jv_t *o, const char *key, int def) {
    const jv_t *v = jv_get(o, key);
    if (!v) return def;
    if (v->type == JV_BOOL) return v->num != 0;
    if (v->type == JV_NUM) return v->num != 0;
    return def;
}

const jv_t *jv_at(const jv_t *arr, int i) {
    if (!arr || arr->type != JV_ARR || i < 0) return NULL;
    const jv_t *c = arr->items;
    while (c && i-- > 0) c = c->next;
    return c;
}

int jv_len(const jv_t *arr) {
    if (!arr || (arr->type != JV_ARR && arr->type != JV_OBJ)) return 0;
    int n = 0;
    for (const jv_t *c = arr->items; c; c = c->next) n++;
    return n;
}

const jv_t *jv_first(const jv_t *v) { return v ? v->items : NULL; }
const jv_t *jv_next(const jv_t *v) { return v ? v->next : NULL; }
const char *jv_key(const jv_t *v) { return v ? v->key : NULL; }

/* ================= misc ================= */

char *xstrdup(const char *s) {
    if (!s) s = "";
    size_t n = strlen(s);
    char *d = malloc(n + 1);
    if (d) memcpy(d, s, n + 1);
    return d;
}

void str_copy(char *dst, size_t n, const char *src) {
    if (!dst || !n) return;
    if (!src) src = "";
    size_t l = strlen(src);
    if (l >= n) l = n - 1;
    memcpy(dst, src, l);
    dst[l] = 0;
}

void str_to_lower(char *s) {
    for (; s && *s; s++) *s = (char)tolower((unsigned char)*s);
}

int str_contains_ci(const char *hay, const char *needle) {
    if (!hay || !needle) return 0;
    size_t nl = strlen(needle);
    if (!nl) return 1;
    for (; *hay; hay++) {
        size_t i = 0;
        while (i < nl && hay[i] && tolower((unsigned char)hay[i]) == tolower((unsigned char)needle[i])) i++;
        if (i == nl) return 1;
    }
    return 0;
}

void ts_time_part(const char *ts, char *out, size_t n) {
    if (!out || !n) return;
    out[0] = 0;
    if (!ts) return;
    const char *t = strchr(ts, 'T');
    if (t) t++;
    else {
        /* plain "YYYY-MM-DD HH:MM:SS" */
        const char *sp = strchr(ts, ' ');
        t = sp ? sp + 1 : ts;
    }
    str_copy(out, n, t);
    char *dot = strchr(out, '.');
    if (dot) *dot = 0;
    char *z = strchr(out, 'Z');
    if (z) *z = 0;
    char *plus = strchr(out, '+');
    if (plus && plus - out >= 8) *plus = 0;
}

static long long civil_to_days(int y, int m, int d) {
    y -= m <= 2;
    int era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400);
    unsigned doy = (153u * (unsigned)(m + (m > 2 ? -3 : 9)) + 2u) / 5u + (unsigned)d - 1u;
    unsigned doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;
    return (long long)era * 146097LL + (long long)doe - 719468LL;
}

long long parse_unix(const jv_t *o, const char *key) {
    const jv_t *v = jv_get(o, key);
    if (!v) return 0;
    if (v->type == JV_NUM) return (long long)v->num;
    if (v->type == JV_STR && v->str && *v->str) {
        int y, mo, d, h = 0, mi = 0, se = 0;
        if (sscanf(v->str, "%d-%d-%dT%d:%d:%d", &y, &mo, &d, &h, &mi, &se) >= 3 ||
            sscanf(v->str, "%d-%d-%d %d:%d:%d", &y, &mo, &d, &h, &mi, &se) >= 3) {
            if (y < 1970 || mo < 1 || mo > 12 || d < 1 || d > 31) return 0;
            return civil_to_days(y, mo, d) * 86400LL + h * 3600LL + mi * 60LL + se;
        }
    }
    return 0;
}

void json_escape(sb_t *b, const char *s) {
    if (!s) return;
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        switch (c) {
            case '"': sb_adds(b, "\\\""); break;
            case '\\': sb_adds(b, "\\\\"); break;
            case '\n': sb_adds(b, "\\n"); break;
            case '\r': sb_adds(b, "\\r"); break;
            case '\t': sb_adds(b, "\\t"); break;
            default:
                if (c < 0x20) sb_addf(b, "\\u%04x", c);
                else sb_putc(b, (char)c);
        }
    }
}