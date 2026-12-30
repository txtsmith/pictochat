// flags: -O4,p
#include "include/nds/types.h"
#include "include/msl_decimal.h"

// Whether rounding d to digits significant digits goes up (1) or down (-1);
// an exact half rounds to even.
int __must_round(const decimal *d, int digits)
{
    const unsigned char *i = d->sig.text + digits;

    if (*i > 5)
        return 1;
    if (*i < 5)
        return -1;
    {
        const unsigned char *e = d->sig.text + d->sig.length;
        for (i++; i < e; i++)
            if (*i != 0)
                return 1;
    }
    if (d->sig.text[digits - 1] & 1)
        return 1;
    return -1;
}

// Adds one in the last kept digit of d, carrying leftwards.
void __dorounddecup(decimal *d, int digits)
{
    unsigned char *b = d->sig.text;
    unsigned char *i = b + digits - 1;

    for (;;) {
        if (*i < 9) {
            (*i)++;
            break;
        }
        if (i == b) {
            *i = 1;
            d->exp++;
            break;
        }
        *i-- = 0;
    }
}

// Rounds d to digits significant digits.
void __rounddec(decimal *d, int digits)
{
    if (digits > 0 && digits < d->sig.length) {
        int roundUp = __must_round(d, digits);
        d->sig.length = digits;
        if (roundUp >= 0)
            __dorounddecup(d, digits);
    }
}

// Converts an unsigned 64-bit integer to decimal digits.
void __ull2dec(decimal *result, unsigned long long val)
{
    result->sign = 0;
    result->sig.length = 0;
    for (; val != 0; val /= 10)
        result->sig.text[result->sig.length++] = val % 10;
    {
        unsigned char *i = result->sig.text;
        unsigned char *j = i + result->sig.length - 1;
        for (; i < j; i++, j--) {
            unsigned char t = *i;
            *i = *j;
            *j = t;
        }
    }
    result->exp = result->sig.length - 1;
}

// result = x * y, long multiplication on the digit strings.
void __timesdec(decimal *result, const decimal *x, const decimal *y)
{
    unsigned long accumulator = 0;
    unsigned char mantissa[2 * SIGDIGLEN];
    int i = x->sig.length + y->sig.length - 1;
    unsigned char *ip = mantissa + i + 1;
    unsigned char *ep = ip;

    result->sign = 0;
    for (; i > 0; --i) {
        int k = y->sig.length - 1;
        int j = i - k - 1;
        int l;
        int t;
        const unsigned char *jp, *kp;

        if (j < 0) {
            j = 0;
            k = i - 1;
        }
        jp = x->sig.text + j;
        kp = y->sig.text + k;
        l = k + 1;
        t = x->sig.length - j;
        if (l > t)
            l = t;
        for (; l > 0; --l, ++jp, --kp)
            accumulator += *jp * *kp;
        *--ip = (unsigned char)(accumulator % 10);
        accumulator /= 10;
    }
    result->exp = (short)(x->exp + y->exp);
    if (accumulator > 0) {
        *--ip = (unsigned char)accumulator;
        result->exp++;
    }
    for (i = 0; i < SIGDIGLEN && ip < ep; ++i, ++ip)
        result->sig.text[i] = *ip;
    result->sig.length = (unsigned char)i;
    if (ip < ep && *ip >= 5) {
        if (*ip == 5) {
            unsigned char *jp = ip + 1;
            for (; jp < ep; ++jp)
                if (*jp != 0)
                    goto round;
            if ((*(ip - 1) & 1) == 0)
                return;
        }
round:
        __dorounddecup(result, result->sig.length);
    }
}

// Builds a decimal from a string of digit characters, rounding to SIGDIGLEN
// digits. The comparisons with 5 (not '5') are in the original library too.
void __str2dec(decimal *d, const char *s, short exp)
{
    int i;

    d->exp = exp;
    d->sign = 0;
    for (i = 0; i < SIGDIGLEN && *s; )
        d->sig.text[i++] = *s++ - '0';
    d->sig.length = i;
    if (*s != 0) {
        if (*s < 5)
            return;
        if (*s > 5)
            goto round;
        {
            const char *p = s + 1;
            for (; *p != 0; p++)
                if (*p != '0')
                    goto round;
            if ((d->sig.text[i - 1] & 1) == 0)
                return;
        }
round:
        __dorounddecup(d, d->sig.length);
    }
}

void __num2dec_internal(decimal *d, double x);   // __num2dec_internal

extern int __fpclassifyd(double x);
extern int __signbitd(double x);
extern double frexp(double x, int *exponent);
extern double ldexp(double x, int n);
extern int __count_bits64(u64 x);         // bits set in x

extern const char G_0236a0a4[], G_0236a0d4[], G_0236a0fc[], G_0236a114[], G_0236a124[], G_0236a12c[], G_0236a134[], G_0236a13c[], G_0236a144[], G_0236a148[],
    G_0236a14c[], G_0236a150[], G_0236a154[], G_0236a158[], G_0236a15c[], G_0236a160[], G_0236a164[], G_0236a168[], G_0236a16c[], G_0236a170[], G_0236a174[];

// The digits of a power of two; small and common ones come from a table.
void __two_exp(decimal *result, int exponent)
{
    decimal half;
    decimal temp;

    switch (exponent) {
    case -64: __str2dec(result, G_0236a0a4, -20); return;
    case -53: __str2dec(result, G_0236a0d4, -16); return;
    case -32: __str2dec(result, G_0236a0fc, -10); return;
    case -16: __str2dec(result, G_0236a114, -5); return;
    case -8: __str2dec(result, G_0236a124, -3); return;
    case -7: __str2dec(result, G_0236a12c, -3); return;
    case -6: __str2dec(result, G_0236a134, -2); return;
    case -5: __str2dec(result, G_0236a13c, -2); return;
    case -4: __str2dec(result, G_0236a144, -2); return;
    case -3: __str2dec(result, G_0236a148, -1); return;
    case -2: __str2dec(result, G_0236a14c, -1); return;
    case -1: __str2dec(result, G_0236a150, -1); return;
    case 0: __str2dec(result, G_0236a154, 0); return;
    case 1: __str2dec(result, G_0236a158, 0); return;
    case 2: __str2dec(result, G_0236a15c, 0); return;
    case 3: __str2dec(result, G_0236a160, 0); return;
    case 4: __str2dec(result, G_0236a164, 1); return;
    case 5: __str2dec(result, G_0236a168, 1); return;
    case 6: __str2dec(result, G_0236a16c, 1); return;
    case 7: __str2dec(result, G_0236a170, 2); return;
    case 8: __str2dec(result, G_0236a174, 2); return;
    }
    __two_exp(&half, (int)(((exponent & 0x80000000) >> 31) + exponent) >> 1);
    __timesdec(result, &half, &half);
    if (exponent & 1) {
        temp = *result;
        if (exponent > 0) {
            __str2dec(&half, G_0236a158, 0);
        } else {
            __str2dec(&half, G_0236a150, -1);
        }
        __timesdec(result, &temp, &half);
    }
}

// The decimal digits of a double.
void __num2dec_internal(decimal *d, double x)
{
    char sign = __signbitd(x) != 0;

    if (x == 0) {
        d->sign = sign;
        d->exp = 0;
        d->sig.length = 1;
        d->sig.text[0] = 0;
        return;
    }
    if (__fpclassifyd(x) <= 2) {
        d->sign = sign;
        d->exp = 0;
        d->sig.length = 1;
        d->sig.text[0] = __fpclassifyd(x) == 1 ? 'N' : 'I';
        return;
    }
    if (sign) {
        x = -x;
    }
    {
        int exp;
        double frac = frexp(x, &exp);
        double copy = frac;
        u64 bits = *(u64 *)&copy | 0x10000000000000ULL;
        int digits = 53 - __count_bits64((bits & -bits) - 1);
        decimal integer;
        decimal pow2;

        __two_exp(&pow2, exp - digits);
        __ull2dec(&integer, (u64)ldexp(frac, digits));
        __timesdec(d, &integer, &pow2);
        d->sign = sign;
    }
}

// Converts x to f->digits significant decimal digits, as ASCII.
void __num2dec(const decform *f, double x, decimal *d)
{
    short digits = f->digits;
    int i;

    __num2dec_internal(d, x);
    if (d->sig.text[0] > 9)     // infinity or NaN
        return;
    if (digits > SIGDIGLEN)
        digits = SIGDIGLEN;
    __rounddec(d, digits);
    while (d->sig.length < digits)
        d->sig.text[d->sig.length++] = 0;
    d->exp -= d->sig.length - 1;
    for (i = 0; i < d->sig.length; i++)
        d->sig.text[i] += '0';
}
