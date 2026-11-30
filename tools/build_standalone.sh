#!/usr/bin/env bash
set -eu
cd "$(dirname "$0")/.."
CC=${CC:-clang}; OBJCOPY=${OBJCOPY:-llvm-objcopy}
for i in 1 2 3; do
 case $i in 1) name=A_UART;; 2) name=B_SPI;; 3) name=C_I2C;; esac
 mkdir -p "projects/$name/Prebuilt"
 out="projects/$name/Prebuilt/$name"
 "$CC" --target=arm-none-eabi -mcpu=cortex-m4 -mthumb -mfloat-abi=soft -O2 -ffreestanding -fno-builtin -fdata-sections -ffunction-sections -nostdlib -DLAB_ACTIVITY=$i -Ifirmware firmware/startup.c firmware/main.c firmware/lab.c firmware/register_backend.c -fuse-ld=lld -Wl,-T,firmware/f446re.ld,--gc-sections,-Map,"$out.map" -o "$out.elf"
 "$OBJCOPY" -O ihex "$out.elf" "$out.hex"
 "$OBJCOPY" -O binary "$out.elf" "$out.bin"
 echo "$name: built $(wc -c < "$out.bin") byte ARM image"
done
