#!/bin/sh
# Compila e liga o simulador (build de depuracao). Uso, no Git Bash:
#
#     sh tools/sim-construir.sh
#
# POR QUE NAO E SO "make". O make LIGA direto em debug/QtLvgl.exe, e isso falha
# CALADO nesta maquina: o ld sai com erro sem mensagem e deixa um arquivo do
# tamanho certo cheio de zeros, que o Windows depois recusa com "arquivo
# corrompido e ilegivel". Ligar com outro nome e copiar por cima funciona
# sempre. Por isso as tres etapas separadas, e a conferencia do "MZ" no fim.
#
# POR QUE ESTA NO REPOSITORIO. Vivia na pasta temporaria da sessao, e a limpeza
# de temporarios do Windows o apagou em dez dias (visto em 06/10/2026), junto com
# o script da bateria e os registros de referencia. Ferramenta que toda rodada
# usa nao pode morar onde o sistema apaga.
#
# Arquivo novo em App/ ou App/gui/ pede entrada no QtLvgl.pro e um qmake antes:
# o glob do qmake so vale no qmake.
set -e
AQUI=$(cd "$(dirname "$0")" && pwd)
B="$AQUI/../Simulador/build/Desktop_Qt_6_11_1_MinGW_64_bit_Debug"
Q=C:/Qt/6.11.1/mingw_64/lib
LOG="${TMPDIR:-/tmp}/hmbl_build.txt"
export PATH="/c/Qt/Tools/mingw1310_64/bin:$PATH"
cd "$B"

# LIMITE DE 260 CARACTERES DO WINDOWS (LVGL 9.6, 11/11/2026). Os cabecalhos da
# 9.6 se incluem por caminho relativo atraves de src/ e include/, e o GCC nao
# encurta os "..": o caminho mais fundo visto soma 153 caracteres ALEM desta
# pasta de build. Passando de 259, o compilador diz "lv_conf_internal.h: No
# such file or directory" de um arquivo que esta la. Foi assim numa copia
# limpa em D:\arquivo-capnografo\trabalho\limpo\6fd8366 (261); em C:\dev da 234.
BASE=$(pwd -W 2>/dev/null || pwd)
if [ $(( ${#BASE} + 153 )) -gt 259 ]; then
    echo "pasta funda demais para o LVGL 9.6: $BASE"
    echo "(${#BASE} + 153 > 259 caracteres). Use uma copia num caminho mais curto."
    exit 1
fi

# O make erra no fim (na ligacao); os objetos, que e o que interessa, saem.
mingw32-make -f Makefile.Debug -j8 >"$LOG" 2>&1 || true
# head devolve 0 sempre, entao quem decide e o grep: guardar a saida primeiro.
ERR=$(grep -E "error:" "$LOG" | grep -v "collect2\|ld returned" | head -20 || true)
if [ -n "$ERR" ]; then echo "$ERR"; echo "registro: $LOG"; exit 1; fi

rm -f debug/QtLvglW.exe
g++ -Wl,-subsystem,windows -mthreads -o debug/QtLvglW.exe @debug/object_script.QtLvgl.Debug \
    $Q/libQt6Widgets.a $Q/libQt6Gui.a $Q/libQt6SerialPort.a $Q/libQt6Core.a \
    -lmingw32 $Q/libQt6EntryPoint.a -lshell32
# O exe pode estar preso por uns segundos: a rodada anterior saindo, ou o
# antivirus lendo o arquivo novo. Em 28/10/2026 seis sabotagens seguidas sairam
# "nao compilou" por um "Device or resource busy" aqui. Tenta por ate 60 s.
n=0
until cp debug/QtLvglW.exe debug/QtLvgl.exe 2>/dev/null; do
    n=$((n + 1))
    if [ $n -ge 20 ]; then echo "exe preso: debug/QtLvgl.exe"; exit 1; fi
    sleep 3
done
head -c 2 debug/QtLvgl.exe | grep -q MZ && echo "ligado: $(ls -la debug/QtLvgl.exe | awk '{print $5}') bytes (registro: $LOG)"
