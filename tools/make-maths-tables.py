#!/usr/bin/env python3
"""Make lib/maths_tables.h: the tables and polynomials of exp, log, pow, tan, sinh, tanh and sqrt.

    uv run --no-project --with mpmath python tools/make-maths-tables.py > lib/maths_tables.h

The polynomials and the quotient are nearly those with the smallest largest error, found by Lawson's method: least squares, with the
weights raised again and again where the error is large. What they are for is told in cexp.c, ctrig.c and cmath.c.
"""
import struct
import sys

from mpmath import atanh, exp, floor, log, matrix, mp, mpf, pi, qr_solve, sinh, sqrt, tan, tanh

mp.prec = 200
ln2 = log(2)


def double(x):
    return repr(float(x))


def high_bits(x, bits):
    """X without the last bits of its low word: the first BITS bits of the 53 are left"""
    pattern = struct.unpack("<Q", struct.pack("<d", float(x)))[0]
    return mpf(struct.unpack("<d", struct.pack("<Q", pattern >> (53 - bits) << (53 - bits)))[0])


def fit(function, weight, low, high, terms, below=0):
    """Coefficients of a polynomial with TERMS terms over 1 + a polynomial with BELOW terms, on LOW to HIGH, and the largest error"""
    count = 80
    points = [(low + high) / 2 + (high - low) / 2 * mp.cos(pi * (i + 0.5) / count) for i in range(count)]
    values = [function(x) for x in points]
    lawson = [mpf(1)] * count
    under = [mpf(1)] * count
    best = None
    for _ in range(60):
        rows, right = matrix(count, terms + below), matrix(count, 1)
        for i, x in enumerate(points):
            scale = sqrt(lawson[i]) * weight(x) / under[i]
            for j in range(terms):
                rows[i, j] = scale * x**j
            for j in range(below):
                rows[i, terms + j] = -scale * values[i] * x ** (j + 1)
            right[i] = scale * values[i]
        solution = [mpf(float(c)) for c in qr_solve(rows, right)[0]]
        errors = []
        for i, x in enumerate(points):
            under[i] = 1 + sum(solution[terms + j] * x ** (j + 1) for j in range(below))
            errors.append(abs(sum(solution[j] * x**j for j in range(terms)) / under[i] - values[i]) * weight(x))
        if best is None or max(errors) < best[0]:
            best = max(errors), solution
        total = sum(e * w for e, w in zip(errors, lawson))
        lawson = [w * e / total * count + mpf(10) ** -12 for e, w in zip(errors, lawson)]
    print(f"error {float(best[0]):.2g}", file=sys.stderr)
    return best[1]


def defines(prefix, first, coefficients):
    for i, c in enumerate(coefficients):
        print(f"#define {prefix}{first + i} {double(c)}")


def table(name, values, per_line):
    print(f"static const double {name}[] = {{")
    for i in range(0, len(values), per_line):
        print("\t" + " ".join(double(v) + "," for v in values[i:i + per_line]))
    print("};")


print("/* Made by tools/make-maths-tables.py. Each module defines what it wants before it includes this. */")

print("#ifdef WANT_EXP")
print("/* 2^(i/64), and what that number lacks */")
powers = [exp(ln2 * i / 64) for i in range(64)]
table("exp_table", [v for p in powers for v in (mpf(float(p)), p - mpf(float(p)))], 2)
step = ln2 / 64
print(f"#define EXP_STEPS {double(1 / step)}\n/* ln 2 / 64, first 32 bits and the rest */")
print(f"#define EXP_STEP_HIGH {double(high_bits(step, 32))}\n#define EXP_STEP_LOW {double(step - high_bits(step, 32))}")
print(f"#define LN2_64 {double(step)}")
end = step / 2 * mpf("1.001")
print("/* (exp(r) - 1 - r) / r^2 */")
defines("EXP_C", 2, fit(lambda r: (exp(r) - 1 - r) / r**2 if abs(r) > 1e-15 else mpf(0.5) + r / 6, lambda r: r**2 + mpf(10) ** -12, -end, end, 4))
print("#endif")

print("#ifdef WANT_LOG")
FIRST, LAST = 23, 45     # the middles of the intervals are FIRST/32 to LAST/32
print("/* ln(i/32), first 30 bits or so and the rest, for i from 23 */")
values = []
for i in range(FIRST, LAST + 1):
    whole = log(mpf(i) / 32)
    first = floor(whole * 2**32 + 0.5) / mpf(2) ** 32
    values += [first, whole - first]
table("log_table", values, 2)
print(f"#define LOG_FIRST {FIRST}\n/* ln 2, first 32 bits and the rest */")
print(f"#define LN2_HIGH {double(high_bits(ln2, 32))}\n#define LN2_LOW {double(ln2 - high_bits(ln2, 32))}")
first = high_bits(1 / ln2, 29)
print(f"#define IVLN2_HIGH {double(first)}\n#define IVLN2_LOW {double(1 / ln2 - first)}")
print("/* 32/i to 8 bits, for log2 and log10 */")
inverses = [floor(mpf(32) / i * 2 ** (7 if i <= 32 else 8) + 0.5) / 2 ** (7 if i <= 32 else 8) for i in range(FIRST, LAST + 1)]
table("log_inverses", inverses, 4)
for base in 2, 10:
    print(f"/* log{base}(e) and log{base}(2), first some bits and the rest, and the same for minus log{base} of those numbers */")
    first = high_bits(1 / log(base), 26)
    values = [first, 1 / log(base) - first]
    for whole in [ln2 / log(base)] + [-log(c) / log(base) for c in inverses]:
        first = floor(whole * 2**41 + 0.5) / mpf(2) ** 41
        values += [first, whole - first]
    table(f"log{base}_table", values, 2)
print("/* (ln(1 + r) - r) / r^2, by powers of r */")
largest = max(max(abs((mpf(i) / 32 + e) * c - 1) for e in (mpf(1) / 64, -mpf(1) / 64)) for i, c in zip(range(FIRST, LAST + 1), inverses))
print(f"r to {float(largest):.4f}", file=sys.stderr)
series = lambda r: -sum((-r) ** n / (n + 2) for n in range(40))
defines("LOGR_C", 2, fit(series, lambda r: abs(r) + largest / 100, -largest, largest, 8))
largest = max(mpf(1) / 64 / (2 * mpf(i) / 32 - mpf(1) / 64) for i in range(FIRST, LAST + 1)) ** 2
rest = lambda z: 2 * (atanh(sqrt(z)) / sqrt(z) - 1) / z
print("/* 2 (atanh(s) - s) / s^3, by powers of z = s^2: for log, and one more for pow */")
defines("LOG_C", 1, fit(rest, lambda z: z + largest / 100, largest / 10**6, largest, 3))
near = (mpf(5) / 64 / (2 - mpf(5) / 64)) ** 2
print("/* the same for log where |x - 1| <= 5/64 */")
defines("LOG_D", 1, fit(rest, lambda z: z + near / 100, near / 10**6, near, 5))
defines("POW_C", 1, fit(rest, lambda z: z + largest / 100, largest / 10**6, largest, 4))
print("#endif")

print("#ifdef WANT_TAN")
print("/* (tan(x) - x - x^3/3) / x^5, by powers of z = x^2 */")
largest = (pi / 4 * mpf("1.0001")) ** 2
solution = fit(lambda z: (tan(sqrt(z)) / sqrt(z) - 1 - z / 3) / z**2, lambda z: z**2 + largest**2 / 10**6, largest / 10**5, largest, 3, 3)
defines("TAN_P", 0, solution[:3])
defines("TAN_Q", 1, solution[3:])
print("#endif")

print("#ifdef WANT_SINH")
print("/* (sinh(x) - x) / x^3 up to 1, and (tanh(x) - x) / x^3 up to 0.7, by powers of z = x^2 */")
defines("SINH_C", 1, fit(lambda z: (sinh(sqrt(z)) / sqrt(z) - 1) / z, lambda z: z + mpf(1) / 1000, mpf(10) ** -5, mpf("1.0001"), 7))
largest = mpf("0.7001") ** 2
solution = fit(lambda z: (tanh(sqrt(z)) / sqrt(z) - 1) / z, lambda z: z + largest / 1000, largest / 10**5, largest, 3, 3)
defines("TANH_P", 0, solution[:3])
defines("TANH_Q", 1, solution[3:])
print("#endif")

print("#ifdef WANT_SQRT")
print("/* The high word of a root is half that of the number and this, by the last bit of the exponent and 5 of the fraction */")
seeds = []
for index in range(64):
    high = (1023 if index >> 5 else 1024) << 20 | (index & 31) << 15 | 0x4000
    number = struct.unpack("<d", struct.pack("<Q", high << 32))[0]
    seeds.append((struct.unpack("<Q", struct.pack("<d", float(sqrt(number))))[0] >> 32) - (high >> 1))
print("static const int sqrt_seeds[] = {")
for i in range(0, 64, 8):
    print("\t" + " ".join(f"{seed}," for seed in seeds[i:i + 8]))
print("};\n#endif")
