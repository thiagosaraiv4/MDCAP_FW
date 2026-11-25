#!/bin/sh
# Cobertura de linhas e de desvios que a BATERIA do simulador alcanca no codigo
# do aparelho (Application/App). Uso, no Git Bash, a partir da raiz do projeto:
#
#     sh tools/sim-cobertura.sh            # compila, roda a bateria, mede
#     sh tools/sim-cobertura.sh medir      # so mede de novo (bateria ja rodada)
#
# Build PROPRIO em Simulador/build/cobertura (fora do git, ao lado do de
# depuracao): os objetos com --coverage sao mais lentos e escrevem .gcda ao
# sair; misturar com o build normal estragaria os dois.
#
# O QUE O NUMERO QUER DIZER. Linha executada pela bateria nao e linha
# verificada: um caso pode passar por ela sem conferir o efeito (ver memoria
# "teste que olha o modelo, nao a tela"). O numero mostra o que a bateria NAO
# alcanca; o que ela alcanca ainda depende de o caso afirmar a coisa certa,
# que e o papel dos controles negativos.
#
# Mesma ligacao em tres etapas do sim-construir.sh (o ld desta maquina sai calado
# com um exe de zeros quando liga direto); aqui com -lgcov.
set -e
AQUI=$(cd "$(dirname "$0")" && pwd)
RAIZ="$AQUI/.."
B="$RAIZ/Simulador/build/cobertura"
Q=C:/Qt/6.11.1/mingw_64/lib
export PATH="/c/Qt/Tools/mingw1310_64/bin:/c/Qt/6.11.1/mingw_64/bin:$PATH"
LOG="${TMPDIR:-/tmp}/hmbl_cobertura_build.txt"

if [ "$1" != "medir" ]; then
    mkdir -p "$B"
    cd "$B"
    qmake.exe -o Makefile ../../QtLvgl.pro -spec win32-g++ CONFIG+=debug \
        "QMAKE_CFLAGS+=--coverage" "QMAKE_CXXFLAGS+=--coverage" "QMAKE_LFLAGS+=--coverage" >"$LOG" 2>&1
    mingw32-make -f Makefile.Debug -j8 >>"$LOG" 2>&1 || true
    ERR=$(grep -E "error:" "$LOG" | grep -v "collect2\|ld returned" | head -20 || true)
    if [ -n "$ERR" ]; then echo "$ERR"; echo "registro: $LOG"; exit 1; fi
    rm -f debug/QtLvglW.exe
    g++ --coverage -Wl,-subsystem,windows -mthreads -o debug/QtLvglW.exe @debug/object_script.QtLvgl.Debug \
        $Q/libQt6Widgets.a $Q/libQt6Gui.a $Q/libQt6SerialPort.a $Q/libQt6Core.a \
        -lmingw32 $Q/libQt6EntryPoint.a -lshell32 -lgcov
    head -c 2 debug/QtLvglW.exe | grep -q MZ || { echo "exe nao ligou"; exit 1; }
    # recursos e DLLs: o exe roda na pasta do build de depuracao? Nao: roda
    # nesta, que o qmake montou igual. Rodada limpa: apaga .gcda velhos.
    find debug -name "*.gcda" -delete
    rm -f debug/navtest.log
    DADOS=$(mktemp -d)
    ( cd debug && HM_BL_EXAMS="$DADOS" HM_BL_NAVTEST=1 QT_QPA_PLATFORM=offscreen ./QtLvglW.exe ) || true
    rm -rf "$DADOS"
    echo "bateria: $(grep -c '^  ok' debug/navtest.log) ok / $(grep -c '^FALHA' debug/navtest.log) falhas"
fi

cd "$B/debug"
python "$AQUI/sim-cobertura-resumo.py" "$RAIZ/HM_BL/Application/App"
