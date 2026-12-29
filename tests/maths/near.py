"""Measure sin, cos and tan next to multiples of pi/2, where the reduction of the argument is hardest: near.py LIBRARY"""
import ctypes
import math
import sys

import mpmath
from mpmath import mp, mpf

mp.prec = 1300          # enough for the largest double
LIMIT = 0.8             # ulp


def error(value, exact):
    return float(abs(mpf(value) - exact) / mpf(2) ** (math.frexp(float(exact))[1] - 53))


def main():
    library = ctypes.CDLL(sys.argv[1])
    arguments = [6381956970095103 * 2.0 ** 797, 1e22, 2.0 ** 1000]
    for n in [*range(1, 400), *range(1000, 1000000, 997), *(2 ** k + j for k in range(8, 40) for j in (-1, 0, 1))]:
        multiple = float(n * mp.pi / 2)
        for x in (multiple, math.nextafter(multiple, 0), math.nextafter(multiple, math.inf), multiple * (1 + 2 ** -30), multiple * (1 - 2 ** -18)):
            arguments += [x, -x]
    failed = False
    for name in ("sin", "cos", "tan"):
        function = getattr(library, "my_" + name)
        function.restype, function.argtypes = ctypes.c_double, [ctypes.c_double]
        worst, x = max((error(function(x), getattr(mpmath, name)(mpf(x))), x) for x in arguments)
        print(f"{name:7} worst {worst:12.4g} ulp at {x!r}, next to a multiple of pi/2")
        failed |= worst > LIMIT
    sys.exit(failed)


main()
