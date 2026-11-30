#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
tmp=$(mktemp -d);trap 'rm -rf "$tmp"' EXIT
for i in 1 2 3; do
 case $i in 1) name=A_UART;; 2) name=B_SPI;; 3) name=C_I2C;; esac
 ${CC:-cc} -std=c11 -O2 -Wall -Wextra -Wno-unused-function -Wno-unused-variable -Wno-misleading-indentation -DLAB_ACTIVITY=$i -Ifirmware firmware/lab.c host_tests/test_lab.c -o "$tmp/test$i"
 "$tmp/test$i" > "host_tests/$name.txt"
 cat "host_tests/$name.txt"
done
