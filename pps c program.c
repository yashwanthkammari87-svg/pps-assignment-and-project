#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define MAXD 400
#define MAXS 100
#define MAXIN 12000
#define MAX_EXP 10000UL
#define ROOT_DECIMALS 20   /* max digits after the decimal point for root */

/* scale = number of digits after the decimal point (0 for plain integers).
   Only root produces scale > 0, and such a result can only be the final answer. */
typedef struct { int sign, len, scale, d[MAXD]; } Big;
static Big st[MAXS];
static int top = -1;

Big zero(void) { Big z = {0}; z.sign = 1; z.len = 1; return z; }
int iszero(const Big *a) { return a->len == 1 && a->d[0] == 0; }
void norm(Big *a) {
    while (a->len > 1 && a->d[a->len - 1] == 0) a->len--;
    if (iszero(a)) a->sign = 1;
}
int parse(const char *s, Big *a) {
    int i, n = (int)strlen(s), start = 0;
    *a = zero();
    if (s[0] == '-' || s[0] == '+') {
        if (s[0] == '-') a->sign = -1;
        start = 1;
    }
    if (start == n || n - start > MAXD) return 0;
    for (i = start; i < n; i++) if (!isdigit((unsigned char)s[i])) return 0;
    while (start < n - 1 && s[start] == '0') start++;
    a->len = n - start;
    for (i = 0; i < a->len; i++) a->d[i] = s[n - 1 - i] - '0';
    norm(a);
    return 1;
}
int cmpabs(const Big *a, const Big *b) {
    int i;
    if (a->len != b->len) return a->len > b->len ? 1 : -1;
    for (i = a->len - 1; i >= 0; i--)
        if (a->d[i] != b->d[i]) return a->d[i] > b->d[i] ? 1 : -1;
    return 0;
}
int cmpbig(const Big *a, const Big *b) {
    if (a->sign != b->sign) return a->sign > b->sign ? 1 : -1;
    return a->sign * cmpabs(a, b);
}
int addabs(const Big *a, const Big *b, Big *r) {
    int i, carry = 0, sum;
    *r = zero(); r->len = a->len > b->len ? a->len : b->len;
    for (i = 0; i < r->len; i++) {
        sum = carry + (i < a->len ? a->d[i] : 0) + (i < b->len ? b->d[i] : 0);
        r->d[i] = sum % 10; carry = sum / 10;
    }
    if (carry) {
        if (r->len == MAXD) return 0;
        r->d[r->len++] = carry;
    }
    norm(r); return 1;
}
/* Requires |a| >= |b|. */
void subabs(const Big *a, const Big *b, Big *r) {
    int i, borrow = 0, v;
    *r = zero(); r->len = a->len;
    for (i = 0; i < a->len; i++) {
        v = a->d[i] - borrow - (i < b->len ? b->d[i] : 0);
        borrow = 0;
        if (v < 0) { v += 10; borrow = 1; }
        r->d[i] = v;
    }
    norm(r);
}
int addbig(const Big *a, const Big *b, Big *r) {
    int c;
    if (a->sign == b->sign) {
        if (!addabs(a, b, r)) return 0;
        r->sign = a->sign;
    } else {
        c = cmpabs(a, b);
        if (c == 0) *r = zero();
        else if (c > 0) { subabs(a, b, r); r->sign = a->sign; }
        else { subabs(b, a, r); r->sign = b->sign; }
    }
    norm(r); return 1;
}
void negate(Big *a) { if (!iszero(a)) a->sign = -a->sign; }
int subbig(const Big *a, const Big *b, Big *r) {
    Big t = *b; negate(&t); return addbig(a, &t, r);
}
int mulbig(const Big *a, const Big *b, Big *r) {
    int i, j, v, carry;
    *r = zero();
    for (i = 0; i < a->len; i++) {
        carry = 0;
        for (j = 0; j < b->len; j++) {
            if (i + j >= MAXD) {
                if (a->d[i] && b->d[j]) return 0;
                continue;
            }
            v = r->d[i+j] + a->d[i] * b->d[j] + carry;
            r->d[i+j] = v % 10; carry = v / 10;
        }
        j = i + b->len;
        while (carry) {
            if (j >= MAXD) return 0;
            v = r->d[j] + carry; r->d[j] = v % 10; carry = v / 10; j++;
        }
    }
    r->len = a->len + b->len;
    if (r->len > MAXD) r->len = MAXD;
    r->sign = a->sign * b->sign; norm(r); return 1;
}
void mul10add(Big *a, int digit) {
    int i, carry = digit;
    for (i = 0; i < a->len; i++) {
        int v = a->d[i] * 10 + carry; a->d[i] = v % 10; carry = v / 10;
    }
    if (carry && a->len < MAXD) a->d[a->len++] = carry;
    norm(a);
}
void divabs(const Big *a, const Big *b, Big *q, Big *rem) {
    int i, k;
    *q = zero(); *rem = zero(); q->len = a->len;
    for (i = a->len - 1; i >= 0; i--) {
        mul10add(rem, a->d[i]); k = 0;
        while (cmpabs(rem, b) >= 0) { Big next; subabs(rem, b, &next); *rem = next; k++; }
        q->d[i] = k;
    }
    norm(q); norm(rem);
}
int divmodbig(const Big *a, const Big *b, Big *q, Big *r) {
    Big aa = *a, bb = *b;
    if (iszero(b)) return 0;
    aa.sign = bb.sign = 1; divabs(&aa, &bb, q, r);
    if (!iszero(q)) q->sign = a->sign * b->sign;
    if (!iszero(r)) r->sign = a->sign;
    norm(q); norm(r); return 1;
}
int to_exponent(const Big *a, unsigned long *value) {
    int i; unsigned long n = 0;
    if (a->sign < 0) return 0;
    for (i = a->len - 1; i >= 0; i--) {
        if (n > (MAX_EXP - (unsigned long)a->d[i]) / 10UL) return 0;
        n = n * 10UL + (unsigned long)a->d[i];
    }
    if (n > MAX_EXP) return 0;
    *value = n; return 1;
}
int powbig(const Big *base, const Big *exponent, Big *result) {
    Big b = *base, r = zero(), temp;
    unsigned long e;
    if (!to_exponent(exponent, &e)) return -1;
    r.d[0] = 1;
    while (e) {
        if (e & 1UL) { if (!mulbig(&r, &b, &temp)) return 0; r = temp; }
        e >>= 1;
        if (e) { if (!mulbig(&b, &b, &temp)) return 0; b = temp; }
    }
    *result = r; return 1;
}
/* Returns 1 when base^exponent fits within limit, otherwise 0. */
int power_leq(const Big *base, unsigned long exponent, const Big *limit) {
    Big result = zero(), b = *base, temp;
    result.d[0] = 1;
    while (exponent) {
        if (exponent & 1UL) {
            if (!mulbig(&result, &b, &temp)) return 0;
            result = temp;
            if (cmpabs(&result, limit) > 0) return 0;
        }
        exponent >>= 1;
        if (exponent) {
            if (!mulbig(&b, &b, &temp)) return 0;
            b = temp;
            if (cmpabs(&b, limit) > 0) return 0;
        }
    }
    return cmpabs(&result, limit) <= 0;
}

/* Multiply a non-negative Big by 10^n (shift digits up). */
void shift10(Big *a, int n) {
    int i;
    if (iszero(a) || n == 0) return;
    for (i = a->len - 1; i >= 0; i--) a->d[i + n] = a->d[i];
    for (i = 0; i < n; i++) a->d[i] = 0;
    a->len += n;
}

/* nth root with decimals: result is trunc(abs(n)^(1/degree)) to as many as
   ROOT_DECIMALS places (fewer if the 400-digit limit requires it), with
   trailing zeros dropped, so exact roots stay integers (125 3 root -> 5).
   Method: floor(root(n * 10^(k*d))) is the root scaled by 10^d.
   Negative inputs are accepted only for odd degrees. */
int rootbig(const Big *n, const Big *degree, Big *result) {
    Big value = *n, low, high, mid, diff, half, rem, one, two, temp;
    unsigned long k;
    int d, hi_digits;

    if (!to_exponent(degree, &k) || k == 0) return -1;
    if (n->sign < 0 && k % 2UL == 0) return -1;

    value.sign = 1;
    if (iszero(&value)) { *result = zero(); return 1; }
    if (k == 1) { *result = *n; return 1; }

    /* Choose the number of decimals so the scaled value fits in MAXD digits. */
    for (d = ROOT_DECIMALS; d > 0 && (unsigned long)value.len + k * (unsigned long)d > MAXD; d--) ;
    shift10(&value, (int)(k * (unsigned long)d));

    one = zero(); one.d[0] = 1;
    two = zero(); two.d[0] = 2;

    /* Upper bound: root <= 10^ceil(len/k), which has far fewer digits than value. */
    hi_digits = (int)(((unsigned long)value.len + k - 1) / k);
    low = zero();
    high = zero(); high.len = hi_digits + 1; high.d[hi_digits] = 1;

    while (cmpabs(&low, &high) <= 0) {
        /* mid = low + (high - low) / 2 avoids a possible extra digit. */
        if (!subbig(&high, &low, &diff)) return 0;
        if (!divmodbig(&diff, &two, &half, &rem)) return 0;
        if (!addbig(&low, &half, &mid)) return 0;

        if (power_leq(&mid, k, &value)) {
            if (!addbig(&mid, &one, &low)) return 0;
            temp = mid;
        } else {
            if (iszero(&mid)) break;
            if (!subbig(&mid, &one, &high)) return 0;
        }
    }

    *result = temp;
    result->scale = d;
    /* Drop trailing fractional zeros only when the root is exact
       (exact roots become plain integers or short decimals). */
    if (powbig(result, degree, &temp) != 1 || cmpabs(&temp, &value) != 0) d = -1;
    while (d >= 0 && result->scale > 0 && result->d[0] == 0 && result->len > 1) {
        int i;
        for (i = 1; i < result->len; i++) result->d[i - 1] = result->d[i];
        result->len--; result->scale--;
    }
    if (n->sign < 0 && !iszero(result)) result->sign = -1;
    return 1;
}


/* ---------- logarithm: x base log  ->  log_base(x) ---------- */
#define LOG_DEC   20   /* decimals printed                              */
#define LOG_GUARD 10   /* extra decimals used to detect boundary cases  */
#define LOG_FIX   50   /* fixed-point digits used during the iteration  */
#define LOG_BITS  120  /* binary digits of the fraction (2^-120 < 1e-36)*/
#define LOG_MAXB  150  /* longest base for which decimals are computed  */

/* Drop the n lowest digits of a non-negative Big (truncating divide by 10^n). */
void shiftdown(Big *a, int n) {
    int i;
    if (n <= 0) return;
    if (n >= a->len) { *a = zero(); return; }
    for (i = n; i < a->len; i++) a->d[i - n] = a->d[i];
    for (i = a->len - n; i < a->len; i++) a->d[i] = 0;
    a->len -= n;
    norm(a);
}
Big ulong_to_big(unsigned long v) {
    Big r = zero(); int i = 0;
    do { r.d[i++] = (int)(v % 10UL); v /= 10UL; } while (v);
    r.len = i; return r;
}
void strip_zeros(Big *r) {
    int i;
    while (r->scale > 0 && r->d[0] == 0 && r->len > 1) {
        for (i = 1; i < r->len; i++) r->d[i - 1] = r->d[i];
        r->d[--r->len] = 0; r->scale--;
    }
}
/* Is M / 10^LOG_DEC exactly log_b(x)?  Only terminating decimals p/q with
   q = 2^i * 5^j can be exact, so test x^q == b^p for those small q. */
int log_is_exact(const Big *x, const Big *b, const Big *M) {
    Big scale = zero(), qb, prod, p, rem, px, pb;
    unsigned long q, t;
    scale.d[0] = 1; shift10(&scale, LOG_DEC);
    for (q = 1; q <= 1000UL; q++) {
        t = q;
        while (t % 2UL == 0) t /= 2UL;
        while (t % 5UL == 0) t /= 5UL;
        if (t != 1UL) continue;
        qb = ulong_to_big(q);
        if (!mulbig(M, &qb, &prod)) continue;
        if (!divmodbig(&prod, &scale, &p, &rem) || !iszero(&rem)) continue;
        if (powbig(x, &qb, &px) != 1 || powbig(b, &p, &pb) != 1) continue;
        if (cmpabs(&px, &pb) == 0) return 1;
    }
    return 0;
}
/* log_base(x), truncated to LOG_DEC decimals. Returns -1 if x <= 0 or base < 2,
   0 on overflow, 1 on success.
   Integer part: largest n with base^n <= x.  Fraction: the remaining value
   y = x / base^n lies in [1, base); repeated squaring gives its binary digits
   (square y; if y >= base the next bit is 1 and y is divided by base),
   computed in fixed point with far more digits than are printed.
   Exact results (e.g. 8 2 log = 3, 8 4 log = 1.5) are detected and printed
   without padding. */
int logbig(const Big *x, const Big *base, Big *result) {
    Big bn, t, q, r, y, bs, F, pw, G, Gt, Mt, Mr, nb, one, tmp, five, rem;
    int n = 0, i, bit, digit, near, all0 = 1, all9 = 1;

    if (x->sign < 0 || iszero(x) || base->sign < 0) return -1;
    if (base->len == 1 && base->d[0] < 2) return -1;

    bn = zero(); bn.d[0] = 1;
    while (mulbig(&bn, base, &t) && cmpabs(&t, x) <= 0) { bn = t; n++; }
    nb = ulong_to_big((unsigned long)n);
    if (cmpabs(&bn, x) == 0 || base->len > LOG_MAXB) { *result = nb; return 1; }

    /* y = x / base^n in fixed point (scaled by 10^LOG_FIX), by long division. */
    if (!divmodbig(x, &bn, &y, &r)) return 0;
    for (i = 0; i < LOG_FIX; i++) {
        mul10add(&r, 0); digit = 0;
        while (cmpabs(&r, &bn) >= 0) { subabs(&r, &bn, &tmp); r = tmp; digit++; }
        mul10add(&y, digit);
    }
    bs = *base; shift10(&bs, LOG_FIX);
    one = zero(); one.d[0] = 1;

    F = zero();
    for (i = 0; i < LOG_BITS; i++) {
        if (!mulbig(&y, &y, &t)) return 0;
        shiftdown(&t, LOG_FIX); y = t;
        bit = cmpabs(&y, &bs) >= 0;
        if (bit) { if (!divmodbig(&y, base, &q, &rem)) return 0; y = q; }
        if (!addbig(&F, &F, &tmp)) return 0;
        F = tmp;
        if (bit) { if (!addbig(&F, &one, &tmp)) return 0; F = tmp; }
    }
    /* G = floor(F / 2^LOG_BITS * 10^(LOG_DEC+LOG_GUARD)) */
    pw = one;
    for (i = 0; i < LOG_BITS; i++) {
        if (!addbig(&pw, &pw, &tmp)) return 0;
        pw = tmp;
    }
    shift10(&F, LOG_DEC + LOG_GUARD);
    if (!divmodbig(&F, &pw, &G, &rem)) return 0;
    shift10(&nb, LOG_DEC + LOG_GUARD);
    if (!addbig(&nb, &G, &Gt)) return 0;          /* integer + fraction, scaled */

    Mt = Gt; shiftdown(&Mt, LOG_GUARD);            /* truncated */
    five = zero(); five.d[0] = 5; shift10(&five, LOG_GUARD - 1);
    if (!addbig(&Gt, &five, &tmp)) return 0;
    Mr = tmp; shiftdown(&Mr, LOG_GUARD);           /* rounded (for exactness test) */

    for (i = 0; i < LOG_GUARD; i++) {
        digit = i < Gt.len ? Gt.d[i] : 0;
        if (digit != 0) all0 = 0;
        if (digit != 9) all9 = 0;
    }
    near = all0 || all9;                           /* too close to a digit boundary */

    if (near && log_is_exact(x, base, &Mr)) { *result = Mr; result->scale = LOG_DEC; strip_zeros(result); }
    else { *result = Mt; result->scale = LOG_DEC; }
    return 1;
}

int push(Big x) { if (top >= MAXS - 1) return 0; st[++top] = x; return 1; }
int pop(Big *x) { if (top < 0) return 0; *x = st[top--]; return 1; }
int isoperator(const char *s) { return s[1] == '\0' && strchr("+-*/%^<>", s[0]) != NULL; }
void printbig(const Big *a) {
    int i, top_i = a->len > a->scale + 1 ? a->len : a->scale + 1;
    if (a->sign < 0) putchar('-');
    for (i = top_i - 1; i >= 0; i--) {
        putchar('0' + (i < a->len ? a->d[i] : 0));
        if (i == a->scale && a->scale > 0) putchar('.');
    }
}
int evaluate(char *line, Big *answer) {
    char *token = strtok(line, " \t\r\n");
    Big x, y, z, n, rem; int p;
    top = -1;
    while (token) {
        if (strcmp(token, "root") == 0) {
            if (!pop(&y) || !pop(&x)) {
                puts("Error: insufficient operands."); return 0;
            }
            if (x.scale || y.scale) {
                puts("Error: a decimal result can only be the final value."); return 0;
            }
            p = rootbig(&x, &y, &z);
            if (p == -1) {
                puts("Error: root degree must be positive; negative numbers require an odd degree.");
                return 0;
            }
            if (!p) {
                puts("Error: result exceeds the 400-digit limit."); return 0;
            }
            if (!push(z)) { puts("Error: stack capacity exceeded."); return 0; }
        } else if (strcmp(token, "log") == 0) {
            if (!pop(&y) || !pop(&x)) {
                puts("Error: insufficient operands."); return 0;
            }
            if (x.scale || y.scale) {
                puts("Error: a decimal result can only be the final value."); return 0;
            }
            p = logbig(&x, &y, &z);
            if (p == -1) {
                puts("Error: log needs a positive number and an integer base of at least 2.");
                return 0;
            }
            if (!p) { puts("Error: result exceeds the 400-digit limit."); return 0; }
            if (!push(z)) { puts("Error: stack capacity exceeded."); return 0; }
        } else if (isoperator(token)) {
            if (!pop(&y) || !pop(&x)) { puts("Error: insufficient operands."); return 0; }
            if (x.scale || y.scale) {
                puts("Error: a decimal result can only be the final value."); return 0;
            }
            switch (token[0]) {
                case '+': p = addbig(&x, &y, &z); break;
                case '-': p = subbig(&x, &y, &z); break;
                case '*': p = mulbig(&x, &y, &z); break;
                case '/': case '%':
                    if (!divmodbig(&x, &y, &z, &rem)) { puts("Error: division by zero."); return 0; }
                    if (token[0] == '%') z = rem;
                    p = 1; break;
                case '^':
                    p = powbig(&x, &y, &z);
                    if (p == -1) { printf("Error: exponent must be between 0 and %lu.\n", MAX_EXP); return 0; }
                    break;
                case '>': z = zero(); z.d[0] = cmpbig(&x, &y) > 0; p = 1; break;
                case '<': z = zero(); z.d[0] = cmpbig(&x, &y) < 0; p = 1; break;
                default: p = 0;
            }
            if (!p) { puts("Error: result exceeds the 400-digit limit."); return 0; }
            if (!push(z)) { puts("Error: stack capacity exceeded."); return 0; }
        } else {
            if (!parse(token, &n)) { printf("Error: invalid number or digit limit: %s\n", token); return 0; }
            if (!push(n)) { puts("Error: stack capacity exceeded."); return 0; }
        }
        token = strtok(NULL, " \t\r\n");
    }
    if (top != 0) { puts("Error: invalid postfix expression."); return 0; }
    pop(answer); return 1;
}
int main(void) {
    char line[MAXIN]; Big result;
    int status;
    puts("POSTFIX EVALUATOR WITH BIG INTEGERS");
    puts("Operators: +  -  *  /  %  ^  >  <  root  log");
    puts("Nth root: number degree root (example: 125 3 root)");
    puts("Logarithm: number base log (example: 8 2 log)");
    printf("Enter postfix expression: ");
    if (!fgets(line, sizeof line, stdin)) { puts("Error: no input."); return 1; }
    status = evaluate(line, &result);
    if (status == 1) { printf("Result: "); printbig(&result); putchar('\n'); }
    return status ? 0 : 1;
}
