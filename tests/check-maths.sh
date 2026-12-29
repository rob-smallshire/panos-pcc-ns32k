#!/bin/sh
# Check the mathematical library on this computer: the exact functions against its own library, and the output of
# tests/panos/maths.c, which run-panos.sh then expects on Panos. With "accuracy", also measure the errors of the others.
#   tests/check-maths.sh [accuracy | update]
set -eu
cd "$(dirname "$0")/.."
work_dirpath=build/maths
mkdir -p $work_dirpath/include
same() { cmp $work_dirpath/$1.out tests/panos/$1.expected || exit 1; echo "$2: ok"; }
cp lib/include/math.h lib/include/tgmath.h $work_dirpath/include
cc="cc -O1 -w -fPIC -fno-builtin -ffp-contract=off -I $work_dirpath/include -I lib -D_RENAMED(name)="
for name in cmath cexp chyper ctrig cgamma; do
    # The functions get names of their own here, beside this computer's
    sed -nE 's/^(double|float|int|long|long long) (_?[a-z0-9]+)\(.*/#define \2 my_\2/p' lib/$name.c
done | sort -u > $work_dirpath/names.h
echo "#define signgam my_signgam" >> $work_dirpath/names.h
for name in cmath cexp chyper ctrig cgamma; do
    $cc -include $work_dirpath/names.h -c lib/$name.c -o $work_dirpath/$name.o
done
objects="$work_dirpath/cmath.o $work_dirpath/cexp.o $work_dirpath/chyper.o $work_dirpath/ctrig.o $work_dirpath/cgamma.o"
echo "int _ieee = IEEE;" > $work_dirpath/ieee.c
$cc -DIEEE=0 $work_dirpath/ieee.c tests/panos/maths.c lib/cmath.c lib/cexp.c lib/chyper.c lib/ctrig.c lib/cgamma.c -o $work_dirpath/maths
$work_dirpath/maths > $work_dirpath/maths.out
if [ "${1:-}" = update ]; then cp $work_dirpath/maths.out tests/panos/maths.expected; fi
same maths maths
# The same with infinities for results that are too large, as a program compiled with --ieee has them
$cc -DIEEE=1 -D__PCC_ieee__=1 $work_dirpath/ieee.c tests/panos/maths.c lib/cmath.c lib/cexp.c lib/chyper.c lib/ctrig.c lib/cgamma.c -o $work_dirpath/mathsi
$work_dirpath/mathsi > $work_dirpath/mathsi.out
if [ "${1:-}" = update ]; then cp $work_dirpath/mathsi.out tests/panos/mathsi.expected; fi
same mathsi "maths with --ieee"
# and against the library of the computer that made ieee.expected
$cc -DIEEE=1 -D__PCC_ieee__=1 $work_dirpath/ieee.c tests/panos/ieee.c lib/cmath.c lib/cexp.c lib/chyper.c lib/ctrig.c lib/cgamma.c -o $work_dirpath/ieee
$work_dirpath/ieee > $work_dirpath/ieee.out
if [ "${1:-}" = update ]; then
    cc -O1 -w -ffp-contract=off tests/panos/ieee.c -lm -o $work_dirpath/ieee-host
    $work_dirpath/ieee-host > tests/panos/ieee.expected
fi
same ieee "infinities and NaNs"
cc -O2 -w -fno-builtin -ffp-contract=off -DIEEE=0 $work_dirpath/ieee.c tests/maths/exact.c $objects -lm -o $work_dirpath/exact
$work_dirpath/exact 1000000
if [ "${1:-}" = accuracy ]; then
    cc -O2 -w -fno-builtin -ffp-contract=off -DIEEE=0 $work_dirpath/ieee.c tests/maths/accuracy.c $objects -lm -o $work_dirpath/accuracy
    $work_dirpath/accuracy 2000 > $work_dirpath/accuracy.txt
    uv run --quiet --no-project --with mpmath python tests/maths/accuracy.py $work_dirpath/accuracy.txt
    cc -shared -fPIC -DIEEE=0 $work_dirpath/ieee.c $objects -lm -o $work_dirpath/maths.so
    uv run --quiet --no-project --with mpmath python tests/maths/near.py $work_dirpath/maths.so
fi
