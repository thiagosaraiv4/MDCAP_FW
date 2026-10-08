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

# O make erra no fim (na ligacao); os objetos, que e o que interessa, saem.
mingw32-make -f Makefile.Debug -j8 >"$LOG" 2>&1 || true
# head devolve 0 sempre, entao quem decide e o grep: guardar a saida primeiro.
ERR=$(grep -E "error:" "$LOG" | grep -v "collect2\|ld returned" | head -20 || true)
if [ -n "$ERR" ]; then echo "$ERR"; echo "registro: $LOG"; exit 1; fi

rm -f debug/QtLvglW.exe
g++ -Wl,-subsystem,windows -mthreads -o debug/QtLvglW.exe @debug/object_script.QtLvgl.Debug \
    $Q/libQt6Widgets.a $Q/libQt6Gui.a $Q/libQt6SerialPort.a $Q/libQt6Core.a \
    -lmingw32 $Q/libQt6EntryPoint.a -lshell32
cp debug/QtLvglW.exe debug/QtLvgl.exe
head -c 2 debug/QtLvgl.exe | grep -q MZ && echo "ligado: $(ls -la debug/QtLvgl.exe | awk '{print $5}') bytes (registro: $LOG)"
