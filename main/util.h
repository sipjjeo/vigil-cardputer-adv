#ifndef VIGIL_UTIL_H
#define VIGIL_UTIL_H

#include <stddef.h>
#include <stdint.h>

/* ---- string builder (OOM-safe: on allocation failure the builder stops
 * appending and sets oom=1; callers can still read what was built) ---- */
typedef struct {
    char *s;
    size_t len, cap;
    int oom;
} sb_t;

void sb_init(sb_t *b);
void sb_free(sb_t *b);
void sb_reset(sb_t *b);
void sb_putc(sb_t *b, char c);
void sb_adds(sb_t *b, const char *s);
void sb_addn(sb_t *b, const char *s, size_t n);
void sb_addf(sb_t *b, const char *fmt, ...);
char *sb_str(sb_t *b);

/* ---- minimal JSON DOM ----
 * All nodes, keys and strings of one parse live in a single arena; jv_free()
 * releases the whole tree at once. Children are a sibling linked list:
 * use jv_first()/jv_next()/jv_key() to iterate an object or array.
 * jv_free() must be called on the root returned by jv_parse() only. */
typedef enum { JV_NULL, JV_BOOL, JV_NUM, JV_STR, JV_ARR, JV_OBJ } jv_type_t;
typedef struct jv jv_t;
struct jv {
    double num;        /* JV_NUM value */
    char *str;         /* JV_STR value (arena-owned) */
    const char *key;   /* member key when this node is inside an object */
    jv_t *items;       /* first child */
    jv_t *next;        /* next sibling */
    void *ar;          /* owning arena */
    int type;          /* jv_type_t */
};

/* Parse JSON in place: the buffer s is modified (strings are unescaped and
 * NUL-terminated in place) and jv_str() results point into it, so s must stay
 * alive and untouched until jv_free() has been called on the root. */
jv_t *jv_parse(char *s);
void jv_free(jv_t *v);
const jv_t *jv_get(const jv_t *o, const char *key);
const char *jv_str(const jv_t *o, const char *key, const char *def);
double jv_num(const jv_t *o, const char *key, double def);
int jv_bool(const jv_t *o, const char *key, int def);
const jv_t *jv_at(const jv_t *arr, int i);
int jv_len(const jv_t *arr);
const jv_t *jv_first(const jv_t *v);
const jv_t *jv_next(const jv_t *v);
const char *jv_key(const jv_t *v);

/* ---- misc ---- */
char *xstrdup(const char *s);
void str_copy(char *dst, size_t n, const char *src);
void str_to_lower(char *s);
int str_contains_ci(const char *hay, const char *needle);
/* Extract an RFC3339 timestamp "HH:MM:SS" local-ish slice (just takes the time part). */
void ts_time_part(const char *ts, char *out, size_t n);
/* Seconds since epoch for unix fields or RFC3339 string. Returns 0 if unknown. */
long long parse_unix(const jv_t *o, const char *key);
/* Small text helpers for building request bodies. */
void json_escape(sb_t *b, const char *s);

#endif