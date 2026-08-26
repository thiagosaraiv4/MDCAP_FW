#!/usr/bin/env bash
#
# Checagem de sintaxe da camada de aplicacao para o STM32U5G9 (Cortex-M33).
#
# ATENCAO -- ESTE SCRIPT FICOU SECUNDARIO EM 21/08/2026.
#
# Ele nasceu quando nao havia projeto do U5 no repositorio, e era a unica
# resposta para "o codigo da aplicacao e valido para o alvo novo?". Agora existe
# o MDCAP_U5, que COMPILA E LINKA a mesma arvore de aplicacao para cortex-m33:
#
#     cd ../MDCAP_U5 && make -j8
#
# Prefira aquilo. Linkar pega simbolo que falta; -fsyntax-only nao pega, porque
# nao linka. Este script continua util para uma coisa so: checar rapido um
# arquivo da aplicacao sem esperar o build inteiro.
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
# (QtLvgl/main.h) e o alvo tem o seu. Apontar para o Core/Inc do H743 faz 36
# arquivos falharem por stm32h7xx_hal.h -- o que se mede assim nao e o codigo, e
# o projeto errado no caminho de include.
#
# Desde 21/08/2026 existe o main.h de verdade do U5, em U5/Core/Inc. Usamos
# AQUELE: conferir contra um main.h inventado aqui responderia sobre um projeto
# que nao e o que vai ser gravado.
PROJINC="../MDCAP_U5/Core/Inc"
if [ ! -f "$PROJINC/main.h" ]; then
    echo "nao encontrei $PROJINC/main.h -- o projeto do U5 sumiu do repositorio?"
    exit 2
fi

INC="-I$PROJINC -ICore/Application/App -ICore/Application/Commons"
INC="$INC -ICore/Application/Fonts -ICore/Application/Library"
INC="$INC -ICore/Application/Library/lvgl -ICore/Application/Devices"
INC="$INC -ICore/Application/Drivers"
INC="$INC -I../MDCAP_U5/Drivers/BSP/STM32U5G9J-DK2 -I../MDCAP_U5/Drivers/BSP/Components"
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
