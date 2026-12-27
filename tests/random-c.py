#!/usr/bin/env python3
"""Write a random C program that avoids undefined behaviour, to compare compilers with."""
import random
import sys

TYPES = ["signed char", "unsigned char", "short", "unsigned short", "int", "unsigned int"]


def main():
    seed = int(sys.argv[1])
    types = TYPES + (["long long", "unsigned long long"] if len(sys.argv) > 2 else [])
    r = random.Random(seed)
    names = []
    print('#include "testio.h"')
    for i in range(6):
        t = r.choice(types)
        print(f"{r.choice(['', 'static '])}{t} g{i} = ({t}){r.randint(-2**31 + 1, 2**31 - 1)};")
        names.append(f"g{i}")
    for i in range(3):
        t = r.choice(types)
        print(f"static {t} a{i}[8] = {{ {', '.join(str(r.randint(0, 127)) for _ in range(8))} }};")

    def constant():
        return str(r.choice([0, 1, 2, 7, 8, -8, -9, 64, 127, 128, 255, 256, 32767, 65535, r.randint(-2**31 + 1, 2**31 - 1)]))

    def expression(depth, scope):
        def sub():
            return expression(depth - 1, scope)
        if depth == 0 or r.random() < 0.08:
            return r.choice([r.choice(scope), r.choice(scope), f"({constant()})"])
        kind = r.randrange(12)
        if kind < 5:
            return f"({sub()} {r.choice(['+', '-', '*', '&', '|', '^'])} {sub()})"
        if kind == 5:
            return f"({sub()} {r.choice(['<<', '>>'])} ({sub()} & 7))"
        if kind == 6:
            return f"({sub()} {r.choice(['/', '%'])} (({sub()} & 0xfff) + 1))"
        if kind == 7:
            return f"({sub()} {r.choice(['<', '<=', '>', '>=', '==', '!=', '&&', '||'])} {sub()})"
        if kind == 8:
            return f"({r.choice(['-', '~', '!'])}{sub()})"
        if kind == 9:
            return f"(({r.choice(types)}){sub()})"
        if kind == 10:
            return f"({sub()} ? {sub()} : {sub()})"
        return f"a{r.randrange(3)}[{sub()} & 7]"

    for f in range(4):
        parameters = [r.choice(types) for _ in range(3)]
        print(f"static {r.choice(['', 'inline '])}{r.choice(types)} f{f}({', '.join(f'{t} p{i}' for i, t in enumerate(parameters))})\n{{\n\tint i;")
        scope = names + ["p0", "p1", "p2"]
        for i in range(4):
            print(f"\t{r.choice(types)} v{i} = {expression(2, scope)};")
            scope.append(f"v{i}")
        print(f"\tfor (i = 0; i < {r.randint(1, 4)}; i++) {{")
        for _ in range(5):
            target = r.choice(scope + [f"a{r.randrange(3)}[{expression(1, scope)} & 7]"])
            operator = r.choice(["=", "=", "+=", "-=", "^=", "|=", "&=", "*="])
            statement = f"{target} {operator} {expression(3, scope + ['i'])};"
            if r.random() < 0.3:
                statement = f"if ({expression(2, scope)}) {statement}"
            print("\t\t" + statement)
            if r.random() < 0.25:
                first, step = r.choice([0, 0, 1, 10, -3, -1000, constant()]), r.choice([1, 1, 1, 2, 5, 300])
                values = sorted({int(first) + step * r.randrange(12) for _ in range(r.randint(1, 14))} | set(r.sample([-70000, 5000, 99999], r.randrange(3))))
                values = [value for value in values if -2**31 < value < 2**31]
                r.shuffle(values)
                print(f"\t\tswitch ({r.choice([expression(2, scope), f'{int(first)} + (int)({expression(1, scope)} & 15) * {step}'])}) {{")
                for value in values:
                    print(f"\t\tcase {value}: {r.choice(scope)} {r.choice(['=', '+=', '^='])} {expression(1, scope + ['i'])};{r.choice([' break;', ' break;', '', ' continue;'])}")
                print("\t\t" + r.choice(["", f"default: {r.choice(scope)} += 3;"]) + "}")
            # Functions change globals, so a call must not share an expression with anything they change
            if f and r.random() < 0.3:
                arguments = ", ".join(expression(2, scope) for _ in range(3))
                print(f"\t\tv{r.randrange(4)} = f{r.randrange(f)}({arguments});")
        print(f"\t}}\n\treturn {expression(3, scope)};\n}}")
    print("int main(void)\n{\n\tint i, j;\n\tfor (i = 0; i < 4; i++) {")
    for f in range(4):
        print(f'\t\tshow("f{f}", (int)f{f}(i, i * {r.randint(-9999, 9999)}, {constant()}));')
    print("\t}")
    for name in names:
        print(f'\tshow("{name}", (int){name});')
    print('\tfor (i = j = 0; i < 8; i++) j = j * 31 + (int)a0[i] + 7 * (int)a1[i] + 13 * (int)a2[i];\n\tshow("arrays", j);\n\treturn 0;\n}')


main()
