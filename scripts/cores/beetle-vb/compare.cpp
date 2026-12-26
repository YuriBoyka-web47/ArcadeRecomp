// the old SoftFloat path and the new one, as the processor uses them: must give the same register and the same flags
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
extern "C" {
#include "fpu-new/softfloat.h"
}
#include "v810_fp_ops.h"
enum { F_RES = 32, F_INV = 1, F_DIV = 2, F_OVF = 4, F_UND = 8, F_INX = 16 };
struct R { uint32_t value; unsigned flags; bool written; };
static bool bad(uint32_t v) { if (!(v & 0x7fffffff)) return false; const unsigned e = (v >> 23) & 0xff; return e == 0 || e == 0xff; }
static bool sub(uint32_t v) { return ((v >> 23) & 0xff) == 0 && (v & 0x7fffff); }
static unsigned oldflags() { unsigned f = 0; if (float_exception_flags & float_flag_invalid) f |= F_INV; if (float_exception_flags & float_flag_divbyzero) f |= F_DIV;
    if (float_exception_flags & float_flag_overflow) f |= F_OVF; if (float_exception_flags & float_flag_underflow) f |= F_UND; if (float_exception_flags & float_flag_inexact) f |= F_INX; return f; }
static R old_math(int op, uint32_t a, uint32_t b)
{
    if (bad(a) || bad(b)) return { 0, F_RES, false };
    float_exception_flags = 0;
    uint32_t r = op == 0 ? float32_add(a, b) : op == 1 ? float32_sub(a, b) : op == 2 ? float32_mul(a, b) : float32_div(a, b);
    if (sub(r)) float_exception_flags |= float_flag_underflow | float_flag_inexact;
    const unsigned f = oldflags();
    if (f & (F_INV | F_DIV)) return { 0, f, false };
    if (f & F_UND) r &= 0x80000000;
    return { r, f, true };
}
static R new_math(V810_FP_Ops &o, int op, uint32_t a, uint32_t b)
{
    o.clear_flags();
    const uint32_t r = op == 0 ? o.add(a, b) : op == 1 ? o.sub(a, b) : op == 2 ? o.mul(a, b) : o.div(a, b);
    unsigned f = 0; const unsigned g = o.get_flags();
    if (g & V810_FP_Ops::flag_reserved) return { 0, F_RES, false };
    if (g & V810_FP_Ops::flag_invalid) f |= F_INV; if (g & V810_FP_Ops::flag_divbyzero) f |= F_DIV; if (g & V810_FP_Ops::flag_overflow) f |= F_OVF;
    if (g & V810_FP_Ops::flag_underflow) f |= F_UND; if (g & V810_FP_Ops::flag_inexact) f |= F_INX;
    if (f & (F_INV | F_DIV)) return { 0, f, false };
    return { r, f, true };
}
static uint64_t seed = 88172645463325252ull;
static uint32_t rnd() { seed ^= seed << 13; seed ^= seed >> 7; seed ^= seed << 17; return (uint32_t)(seed >> 16); }
static uint32_t pick()
{
    static const uint32_t special[] = { 0, 0x80000000, 0x3f800000, 0xbf800000, 0x00800000, 0x80800000, 0x7f7fffff, 0xff7fffff, 0x7f800000, 0xff800000, 0x7fc00000, 0x00000001, 0x007fffff, 0x3f000000, 0x40000000, 0x4b800000, 0x4f000000, 0xcf000000, 0x4effffff };
    const uint32_t k = rnd() % 16;
    if (k == 0) return special[rnd() % (sizeof special / sizeof *special)];
    if (k < 5) return (rnd() & 0x807fffff) | ((120 + rnd() % 16) << 23);      // near 1: sums that cancel
    if (k < 7) return (rnd() & 0x807fffff) | ((1 + rnd() % 8) << 23);          // tiny
    if (k < 9) return (rnd() & 0x807fffff) | ((247 + rnd() % 8) << 23);        // huge
    return rnd();
}
int main(int argc, char **argv)
{
    const long n = argc > 1 ? atol(argv[1]) : 1000000;
    V810_FP_Ops o;
    long diff[8] = {}, over = 0, under = 0, inexact = 0, reserved = 0, shown = 0;
    static const char *names[] = { "add", "sub", "mul", "div", "cmp", "itof", "ftoi", "trunc" };
    for (long i = 0; i < n; i++) {
        const uint32_t a = pick(), b = pick();
        for (int op = 0; op < 4; op++) {
            const R x = old_math(op, a, b), y = new_math(o, op, a, b);
            over += !!(x.flags & F_OVF); under += !!(x.flags & F_UND); inexact += !!(x.flags & F_INX); reserved += !!(x.flags & F_RES);
            if (x.flags != y.flags || x.written != y.written || (x.written && x.value != y.value)) {
                diff[op]++;
                if (shown++ < 12) printf("%s %08x %08x: old %08x flags %02x %d, new %08x flags %02x %d\n", names[op], a, b, x.value, x.flags, x.written, y.value, y.flags, y.written);
            }
        }
        {   // compare: -1, 0, 1 or reserved
            int x = 9, y;
            if (!bad(a) && !bad(b)) x = float32_eq(a, b) ? 0 : float32_lt(a, b) ? -1 : 1;
            o.clear_flags(); y = o.cmp(a, b); if (o.get_flags() & V810_FP_Ops::flag_reserved) y = 9;
            if (x != y) { diff[4]++; if (shown++ < 12) printf("cmp %08x %08x: old %d new %d\n", a, b, x, y); }
        }
        {   // integer to float
            float_exception_flags = 0; const uint32_t x = int32_to_float32((int32_t)a); const unsigned fx = oldflags();
            o.clear_flags(); const uint32_t y = o.itof(a); const unsigned g = o.get_flags();
            if (x != y || !!(fx & F_INX) != !!(g & V810_FP_Ops::flag_inexact)) { diff[5]++; if (shown++ < 12) printf("itof %08x: old %08x %02x new %08x %02x\n", a, x, fx, y, g); }
        }
        for (int t = 0; t < 2; t++) {   // float to integer, to nearest and cut off
            R x = { 0, F_RES, false }, y = { 0, F_RES, false };
            if (!bad(a)) { float_exception_flags = 0; const uint32_t r = t ? (uint32_t)float32_to_int32_round_to_zero(a) : (uint32_t)float32_to_int32(a); const unsigned f = oldflags(); x = { r, f, !(f & (F_INV | F_DIV)) }; if (!x.written) x.value = 0; }
            o.clear_flags(); const uint32_t r = o.ftoi(a, t != 0); const unsigned g = o.get_flags();
            if (!(g & V810_FP_Ops::flag_reserved)) { unsigned f = 0; if (g & V810_FP_Ops::flag_invalid) f |= F_INV; if (g & V810_FP_Ops::flag_inexact) f |= F_INX; y = { r, f, !(f & F_INV) }; if (!y.written) y.value = 0; }
            if (x.flags != y.flags || x.written != y.written || x.value != y.value) { diff[6 + t]++; if (shown++ < 12) printf("%s %08x: old %08x %02x new %08x %02x\n", names[6 + t], a, x.value, x.flags, y.value, y.flags); }
        }
    }
    printf("%ld pairs; of the sums, products and quotients: %ld overflow, %ld underflow, %ld not exact, %ld reserved\n", n, over, under, inexact, reserved);
    long all = 0;
    for (int i = 0; i < 8; i++) { printf("%s: %ld differ\n", names[i], diff[i]); all += diff[i]; }
    return all ? 1 : 0;
}
