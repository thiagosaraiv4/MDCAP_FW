#!/usr/bin/env bash
#
# Tamanho do codigo compilado para ARM, arquivo a arquivo.
#
# Existe porque a pergunta "cada tela nova aumenta quanto?" estava sendo
# respondida por palpite. O check-arm.sh usa -fsyntax-only e nao produz objeto
# nenhum, entao nao serve para medir; este compila de verdade e passa o
# arm-none-eabi-size em cada .o.
#
# Nao e o tamanho final do binario: sem ligar, o que sobra de codigo morto
# ainda esta aqui, e o -ffunction-sections do CubeIDE mais o --gc-sections
# tiram parte. Serve para COMPARAR arquivos entre si e para acompanhar o que
# cresce de uma sessao para outra.
#
#   ./size-arm.sh            # tabela por arquivo, ordenada por flash
#   ./size-arm.sh -O0        # outro nivel de otimizacao
#
set -u

GCC_DIR="/c/ST/STM32CubeIDE_2.2.0/STM32CubeIDE/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.14.3.rel1.win32_1.0.100.202602081740/tools/bin"
GCC="$GCC_DIR/arm-none-eabi-gcc.exe"
GPP="$GCC_DIR/arm-none-eabi-g++.exe"
SIZE="$GCC_DIR/arm-none-eabi-size.exe"

[ -x "$GCC" ] || { echo "toolchain nao encontrado em $GCC_DIR"; exit 2; }

cd "$(dirname "$0")" || exit 2

OPT="${1:--Os}"

INC="-ICore/Inc -ICore/Application/App -ICore/Application/Commons"
INC="$INC -ICore/Application/Fonts -ICore/Application/Library"
INC="$INC -ICore/Application/Library/lvgl -ICore/Application/Devices"
INC="$INC -ICore/Application/Drivers -IDrivers/STM32H7xx_HAL_Driver/Inc"
INC="$INC -IDrivers/STM32H7xx_HAL_Driver/Inc/Legacy"
INC="$INC -IDrivers/CMSIS/Device/ST/STM32H7xx/Include -IDrivers/CMSIS/Include"

DEFS="-DSTM32H743xx -DUSE_HAL_DRIVER -DLV_LVGL_H_INCLUDE_SIMPLE -DMCU=stm32h7xx"
# As mesmas do CubeIDE: sem elas o linker nao consegue descartar por funcao e a
# medida fica mais longe do binario real.
COMMON="-mcpu=cortex-m7 -mthumb $DEFS $OPT -ffunction-sections -fdata-sections"

OUT=$(mktemp -d)
trap 'rm -rf "$OUT"' EXIT

linha() { printf "%-46s %8s %8s %8s\n" "$1" "$2" "$3" "$4"; }

medir() {
    local compiler="$1" std="$2" extra="$3" f="$4" grupo="$5"
    local o="$OUT/$(echo "$f" | tr '/' '_').o"
    "$compiler" $COMMON $std $extra $INC -c "$f" -o "$o" 2>/dev/null || return
    local vals
    vals=$("$SIZE" "$o" | awk 'NR==2 {print $1, $2, $3}')
    echo "$grupo|$f|$vals"
}

{
    for f in $(find Core/Application/App -name "*.c" 2>/dev/null); do
        medir "$GCC" "-std=gnu11" "" "$f" "app"
    done
    for f in $(find Core/Application/App -name "*.cpp" 2>/dev/null); do
        medir "$GPP" "-std=gnu++17" "-fno-exceptions" "$f" "app"
    done
    for f in $(find Core/Application/Fonts -name "*.c" 2>/dev/null); do
        medir "$GCC" "-std=gnu11" "" "$f" "fonte"
    done
} > "$OUT/dados"

echo "Tamanho para ARM ($OPT, cortex-m7). Bytes."
echo
linha "arquivo" "flash" "dados" "bss"
printf '%.0s-' {1..74}; echo

awk -F'|' '{split($3,v," "); print $1"|"$2"|"v[1]"|"v[2]"|"v[3]}' "$OUT/dados" |
  sort -t'|' -k3 -rn |
  awk -F'|' '{printf "%-46s %8d %8d %8d\n", $2, $3, $4, $5}'

echo
printf '%.0s-' {1..74}; echo
awk -F'|' '{split($3,v," "); t+=v[1]; d+=v[2]; b+=v[3]}
     END {printf "%-46s %8d %8d %8d\n", "TOTAL (aplicacao + fontes)", t, d, b}' "$OUT/dados"

echo
awk -F'|' '{split($3,v," "); t[$1]+=v[1]; b[$1]+=v[3]}
     END {for(g in t) printf "  %-12s flash %7d   bss %7d\n", g, t[g], b[g]}' "$OUT/dados"
