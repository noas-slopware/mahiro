#!/bin/sh
# compat/test.c must print the same in MachTen (work VM) as on this machine
cd ~/.cache/g4-machten/cross/t; ~/machten/toolchain/mtcc -std=gnu17 -w -o ctest ~/machten/compat/test.c 2>&1 | grep -E 'error|undefined' | head
gcc -w -D_GNU_SOURCE -o ctest.host ~/machten/compat/test.c -lm && LC_ALL=C.UTF-8 ./ctest.host > ct.host
cd ../../emu/vm4; sh put.sh ../../cross/t/ctest; printf 'cd /tmp/u\nLC_ALL=ko_KR.UTF-8; export LC_ALL\n./ctest\n' | timeout 20 sh s.sh sh > ../../cross/t/ct.vm; diff ../../cross/t/ct.host ../../cross/t/ct.vm && echo ALL SAME
