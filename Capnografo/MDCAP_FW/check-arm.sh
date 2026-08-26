#!/usr/bin/env bash
#
# Checagem de sintaxe para o alvo ARM, sem abrir o STM32CubeIDE.
#
# O simulador Qt compila com MinGW e nao prova nada sobre o firmware: ele nao
# ve os headers da HAL, usa outra libc e ja aceitou como aviso o que o
# arm-none-eabi trata como erro. Isto roda em segundos e responde "vai
# compilar no CubeIDE?" antes de commitar.
#
# Nao substitui o build do CubeIDE: -fsyntax-only nao linka, entao simbolo que
# falta so aparece la.
#
#   ./check-arm.sh          # so erros
#   ./check-arm.sh -v       # avisos tambem
#
set -u

GCC_DIR="/c/ST/STM32CubeIDE_2.2.0/STM32CubeIDE/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.14.3.rel1.win32_1.0.100.202602081740/tools/bin"
GCC="$GCC_DIR/arm-none-eabi-gcc.exe"
GPP="$GCC_DIR/arm-none-eabi-g++.exe"

if [ ! -x "$GCC" ]; then
    echo "toolchain nao encontrado em $GCC_DIR"
    echo "ajuste GCC_DIR: o caminho muda a cada versao do CubeIDE."
    exit 2
fi

cd "$(dirname "$0")" || exit 2

INC="-ICore/Inc -ICore/Application/App -ICore/Application/Commons"
INC="$INC -ICore/Application/Fonts -ICore/Application/Library"
INC="$INC -ICore/Application/Library/lvgl -ICore/Application/Devices"
INC="$INC -ICore/Application/Drivers -IDrivers/STM32H7xx_HAL_Driver/Inc"
INC="$INC -IDrivers/STM32H7xx_HAL_Driver/Inc/Legacy"
INC="$INC -IDrivers/CMSIS/Device/ST/STM32H7xx/Include -IDrivers/CMSIS/Include"

# OS MESMOS DEFINES DO PROJETO DO CubeIDE, e nao os que dariam certo.
#
# Esta guarda existe para responder "vai compilar no CubeIDE?". Ela passou a
# usar -DMCU=stm32h7xx enquanto o CubeIDE passa -DMCU=stm32h7 -- e como a HAL
# era incluida colando MCU + "_hal.h", o check dizia VERDE e o CubeIDE parava em
# "stm32h7_hal.h: No such file or directory". Guarda com flag diferente da do
# build de verdade nao guarda nada; e pior que nao ter, porque da confianca.
#
# Corrigido em 21/08/2026 nos dois lados: aqui os defines batem, e a HAL deixou
# de depender da grafia de MCU (ver commons.hpp).
DEFS="-DSTM32H743xx -DUSE_HAL_DRIVER -DLV_CONF_INCLUDE_SIMPLE -DLV_LVGL_H_INCLUDE_SIMPLE -DMCU=stm32h7"
COMMON="-mcpu=cortex-m7 $DEFS -fsyntax-only -Wall"

VERBOSE=0
[ "${1:-}" = "-v" ] && VERBOSE=1

fails=0
warns=0

# --- nomes de arquivo duplicados -------------------------------------------
#
# O .pro do simulador globa a arvore com $$files(..., true) e o qmake nomeia o
# objeto pelo basename. Dois fontes com o mesmo nome em pastas diferentes
# colidem em um so .o, e o make avisa "overriding recipe" e COMPILA SO UM —
# o outro some sem erro.
#
# Hoje o unico par e vg_lite_matrix.c na arvore do LVGL, e e inofensivo porque
# LV_USE_DRAW_VG_LITE e LV_USE_VG_LITE_THORVG estao em 0 e os dois compilam
# vazios. A guarda existe para o nosso codigo: dois arquivos nossos com o mesmo
# nome fariam um deles desaparecer do binario em silencio.
dups=$(find Core/Application/App Core/Src -name "*.c" -o -name "*.cpp" 2>/dev/null        | xargs -n1 basename | sort | uniq -d)
if [ -n "$dups" ]; then
    echo "ERRO  nomes de arquivo duplicados (colidem no mesmo .o):"
    echo "$dups" | sed 's/^/      /'
    fails=$((fails + 1))
fi

# --- byte NUL em arquivo de texto ------------------------------------------
#
# Um NUL cru faz o grep e o ripgrep classificarem o arquivo como binario e
# PULAREM em silencio numa varredura de diretorio. Buscar deixa de responder e
# passa a mentir: "nenhum resultado" vira "nao procurei".
#
# Aconteceu tres vezes ate 15/08/2026, sempre pelo mesmo caminho: escrever a
# sequencia de escape \0 por heredoc, o shell comer a barra e sobrar o byte.
# Duas em .c, que o compilador ao menos acusa como aviso ("null character(s)
# preserved in literal"), e UMA no ESTADO_DO_PROJETO.md, que nada verificava —
# o documento que toda sessao le primeiro ficou invisivel para busca, calado.
#
# Por isso a guarda cobre .md tambem: nao ha compilador para markdown.
#
# A PRIMEIRA VERSAO DESTA GUARDA NASCEU INERTE, pelo mesmo motivo: escrita por
# heredoc, ela mesma ficou com NUL cru no lugar do escape, virou "tr -d ''" e
# nunca acusou nada. Por isso este bloco e mantido por arquivo, e por isso ele
# se confere a si mesmo — o check-arm.sh esta na lista varrida.
#
# Detectar NUL e cheio de armadilha, e as duas formas obvias mentem: em bash
# $'\x00' vira string VAZIA e casa com qualquer arquivo, e o -P do GNU grep
# 3.0 nao acha nem quando o byte existe. Quem responde aqui e o perl, lendo os
# bytes crus, sem interpretar nada e sem depender de locale.
nulls=$(find . .. -maxdepth 4 \
             \( -name "*.c" -o -name "*.cpp" -o -name "*.h" -o -name "*.hpp" \
                -o -name "*.md" -o -name "*.sh" \) 2>/dev/null \
        | grep -v "/Library/|/build/" \
        | sort -u \
        | while IFS= read -r f; do
              perl -0777 -ne 'print "$ARGV\n" if /\0/' "$f" 2>/dev/null
          done)

if [ -n "$nulls" ]; then
    echo "ERRO  byte NUL em arquivo de texto (grep/ripgrep pulam em silencio):"
    echo "$nulls" | sed 's/^/      /'
    fails=$((fails + 1))
fi

check() {
    local compiler="$1" std="$2" extra="$3" file="$4"
    local out
    out=$("$compiler" $COMMON $std $extra $INC "$file" 2>&1)
    [ -z "$out" ] && return

    if echo "$out" | grep -q "error:"; then
        echo "ERRO  $file"
        echo "$out" | grep "error:" | head -3
        fails=$((fails + 1))
    else
        warns=$((warns + 1))
        if [ $VERBOSE -eq 1 ]; then
            echo "aviso $file"
            echo "$out" | grep "warning:" | head -3
        fi
    fi
}

# A arvore do LVGL fica de fora: e SOUP, compila no CubeIDE e checa-la aqui
# levaria minutos para dizer o que ja se sabe.
for f in $(find Core/Application/App Core/Src -name "*.c" 2>/dev/null); do
    check "$GCC" "-std=gnu11" "" "$f"
done

for f in $(find Core/Application -name "*.cpp" -not -path "*lvgl*" 2>/dev/null); do
    check "$GPP" "-std=gnu++17" "-fno-exceptions" "$f"
done

echo
if [ $fails -eq 0 ]; then
    echo "sem erros ($warns arquivo(s) com aviso; -v para ver)"
else
    echo "$fails arquivo(s) com erro"
fi
exit $fails
