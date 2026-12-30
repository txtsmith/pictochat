// flags: -O4,p

extern int __fpclassifyd(double x);
extern double copysign(double x, double y);

#define two54 1.80143985094819840000e+16   // 0x43500000 00000000
#define twom54 5.55111512312578270212e-17  // 0x3c900000 00000000
#define huge 1.0e+300
#define tiny 1.0e-300

#define __HI(x) (((int *)&(x))[1])
#define __LO(x) (((int *)&(x))[0])

// fdlibm ldexp: x times two to the power n.
double ldexp(double x, int n)
{
    int k;
    int hx;
    int lx;

    if (__fpclassifyd(x) <= 2 || x == 0.0) {
        return x;
    }
    hx = __HI(x);
    lx = __LO(x);
    k = (hx & 0x7ff00000) >> 20;
    if (k == 0) {
        if ((lx | (hx & 0x7fffffff)) == 0) {
            return x;
        }
        x *= two54;
        hx = __HI(x);
        k = ((hx & 0x7ff00000) >> 20) - 54;
        if (n < -50000) {
            return tiny * x;
        }
    }
    if (k == 0x7ff) {
        return x + x;
    }
    k = k + n;
    if (k > 0x7fe) {
        return huge * copysign(huge, x);
    }
    if (k > 0) {
        __HI(x) = (hx & 0x800fffff) | (k << 20);
        return x;
    }
    if (k <= -54) {
        if (n > 50000) {
            return huge * copysign(huge, x);
        }
        return tiny * copysign(tiny, x);
    }
    k += 54;
    __HI(x) = (hx & 0x800fffff) | (k << 20);
    return x * twom54;
}
