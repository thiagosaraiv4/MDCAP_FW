#!/usr/bin/env bash
#
# Checagem de sintaxe da camada de aplicacao para o STM32U5G9 (Cortex-M33).
#
# Existe porque nao ha projeto do U5 neste repositorio: o .ioc, os linker
# scripts e todo o Core/Src sao do STM32H743. Ate que alguem crie o projeto no
# CubeIDE, ESTA e a unica verificacao de firmware que responde "o codigo da
# aplicacao e valido para o alvo novo?".
#
# NAO substitui o build do CubeIDE: -fsyntax-only nao linka, entao simbolo que
# falta so aparece la. E nao compila Core/Src, que e H7 e vai ser gerado de novo
# pelo CubeMX -- ver PORTE_U5.md, secao 2.
#
# Uso:
#
#   CUBEU5=/c/Users/voce/STM32Cube/Repository/STM32Cube_FW_U5_V1.x.y ./check-arm-u5.sh
#   ./check-arm-u5.sh -v      # mostra tambem os avisos
#
# CUBEU5 aponta para a raiz do pacote (a pasta que contem Drivers/). Instale-o
# pelo STM32CubeMX, ou monte uma arvore minima com os tres repositorios da ST:
# stm32u5xx-hal-driver, cmsis-device-u5 e cmsis-core.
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

CUBEU5="${CUBEU5:-}"
if [ -z "$CUBEU5" ]; then
    echo "defina CUBEU5 com a raiz do pacote STM32CubeU5 (a pasta que contem Drivers/)."
    echo "exemplo:"
    echo "  CUBEU5=/c/Users/voce/STM32Cube/Repository/STM32Cube_FW_U5_V1.7.0 ./check-arm-u5.sh"
    exit 2
fi

HALINC="$CUBEU5/Drivers/STM32U5xx_HAL_Driver/Inc"
DEVINC="$CUBEU5/Drivers/CMSIS/Device/ST/STM32U5xx/Include"
CORINC="$CUBEU5/Drivers/CMSIS/Include"

for d in "$HALINC" "$DEVINC" "$CORINC"; do
    if [ ! -d "$d" ]; then
        echo "nao encontrei $d"
        echo "CUBEU5 aponta para a raiz do pacote, nao para dentro de Drivers/."
        exit 2
    fi
done

# --- stm32u5xx_hal_conf.h ---------------------------------------------------
#
# A HAL exige este header e ele NAO vem pronto: o CubeMX o gera por projeto, a
# partir do _template. Enquanto nao existe projeto do U5, geramos um descartavel
# a partir do proprio template do pacote.
#
# Quando o projeto do CubeIDE existir, ele tera o seu -- e este script deve
# passar a usar aquele, para conferir a configuracao DE VERDADE em vez da
# padrao. Ate la, o template responde a pergunta que interessa aqui, que e de
# sintaxe.
CONFDIR="$(mktemp -d)"
trap 'rm -rf "$CONFDIR"' EXIT

TEMPLATE="$HALINC/stm32u5xx_hal_conf_template.h"
if [ ! -f "$TEMPLATE" ]; then
    echo "nao encontrei $TEMPLATE"
    exit 2
fi
sed 's/stm32u5xx_hal_conf_template.h/stm32u5xx_hal_conf.h/' "$TEMPLATE" \
    > "$CONFDIR/stm32u5xx_hal_conf.h"

# --- main.h ----------------------------------------------------------------
#
# main.h E A COSTURA DE PLATAFORMA, e nao um detalhe: o simulador tem o dele
# (QtLvgl/main.h) e o firmware tem o que o CubeMX gera. Apontar para o
# Core/Inc do H743 faz 36 arquivos falharem por stm32h7xx_hal.h -- o que se
# mede assim nao e o codigo, e o projeto errado no caminho de include.
#
# Enquanto nao existe projeto do U5, geramos aqui o main.h minimo que ele
# tera de ter. ESTA LISTA E O CONTRATO: e exatamente o que a camada de
# aplicacao espera encontrar em main.h no alvo.
cat > "$CONFDIR/main.h" <<'MAINH'
#ifndef MAIN_H
#define MAIN_H
#include "stm32u5xx_hal.h"
#include <lvgl.h>
#ifdef __cplusplus
extern "C" {
#endif
void Error_Handler(void);
extern lv_indev_t * indev_keypad;
extern UART_HandleTypeDef huart4;
extern UART_HandleTypeDef huart7;
extern RTC_HandleTypeDef hrtc;
extern I2C_HandleTypeDef hi2c1;
extern I2C_HandleTypeDef hi2c4;
#ifdef __cplusplus
}
#endif
#endif /* MAIN_H */
MAINH

# Core/Inc fica FORA de proposito: e do H743.
INC="-ICore/Application/App -ICore/Application/Commons"
INC="$INC -ICore/Application/Fonts -ICore/Application/Library"
INC="$INC -ICore/Application/Library/lvgl -ICore/Application/Devices"
INC="$INC -ICore/Application/Drivers"
INC="$INC -I$CONFDIR -I$HALINC -I$DEVINC -I$CORINC"

# MCU=stm32u5xx nao e enfeite: commons.hpp monta o include da HAL com
# HAL_PATH(TARGET(MCU)). Sem valor, -DMCU vira 1 e ele procura "1_hal.h".
DEFS="-DSTM32U5G9xx -DUSE_HAL_DRIVER -DLV_LVGL_H_INCLUDE_SIMPLE -DMCU=stm32u5xx"

# Cortex-M33: nao e M7. Sem isto a checagem passa a valer para outro nucleo, que
# e justamente o que se quer evitar aqui.
COMMON="-mcpu=cortex-m33 -mthumb $DEFS -fsyntax-only -Wall"

VERBOSE=0
[ "${1:-}" = "-v" ] && VERBOSE=1

fails=0
warns=0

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

# So a camada de aplicacao. Core/Src e do H743 e sera gerado de novo pelo
# CubeMX; conferi-lo aqui produziria uma lista de erros que nao significam nada.
# A arvore do LVGL fica de fora pelo mesmo motivo do check-arm.sh: e SOUP.
for f in $(find Core/Application/App -name "*.c" 2>/dev/null); do
    check "$GCC" "-std=gnu11" "" "$f"
done

for f in $(find Core/Application -name "*.cpp" -not -path "*lvgl*" 2>/dev/null); do
    check "$GPP" "-std=gnu++17" "-fno-exceptions" "$f"
done

echo
if [ $fails -eq 0 ]; then
    echo "sem erros para cortex-m33 ($warns arquivo(s) com aviso; -v para ver)"
else
    echo "$fails arquivo(s) com erro para cortex-m33"
fi
exit $fails
