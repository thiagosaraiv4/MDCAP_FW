#!/bin/sh
# Testes de unidade dos modulos de perigo, em C puro e sem LVGL (PEN-065).
#
# Uso, do Git Bash:  sh tools/unit.sh
#
# Cada suite e um executavel proprio, com so os modulos que ela precisa e os
# stubs de test/unit/stubs.c ligados por chave -D. Os binarios vao para o
# TMPDIR, nunca para o repositorio. No fim, a lista de casos que RODARAM e
# comparada com test/unit/referencia.txt: total verde nao prova que os casos
# rodaram (memoria "total verde nao prova"). Caso novo entra na referencia com
#     sh tools/unit.sh --referencia
#
# -Wmissing-prototypes aproxima o GCC 14 do ARM, onde funcao sem prototipo e
# erro (memoria "firmware pega o que o simulador deixa"). Nada de -ffast-math:
# calibration.c tem #error contra ele.
AQUI=$(cd "$(dirname "$0")" && pwd)
R="$AQUI/.."
APP="$R/HM_BL/Application/App"
T="$R/test/unit"
OUT="${TMPDIR:-/tmp}/hmbl_unit"; mkdir -p "$OUT"
GCC=/c/Qt/Tools/mingw1310_64/bin/gcc.exe
export PATH="/c/Qt/Tools/mingw1310_64/bin:$PATH"
CF="-std=gnu11 -O0 -g -Wall -Wextra -Werror -Wno-unused-parameter -Wmissing-prototypes \
    -DQT_SIM -I$T/stubs -I$T -I$APP -I$APP/gui -I$R/HM_BL/Application/Commons"
falhou=0
: > "$OUT/casos.txt"

roda() {   # roda nome [-Dchaves] fontes...
    n=$1; shift
    rm -f "$OUT/$n.exe" "$OUT/$n.log"
    if ! "$GCC" $CF -o "$OUT/$n.exe" "$@" -lm; then echo "NAO COMPILOU: $n"; falhou=1; return; fi
    # Ligacao que falha calada deixa .exe cheio de zeros (memoria).
    head -c 2 "$OUT/$n.exe" | grep -q MZ || { echo "EXE INVALIDO: $n"; falhou=1; return; }
    if "$OUT/$n.exe" >"$OUT/$n.log" 2>&1; then r=PASSOU; else r=FALHOU; falhou=1; fi
    echo "$r $n: $(grep -c '^CASO' "$OUT/$n.log") casos, $(tail -1 "$OUT/$n.log")"
    grep "FALHOU" "$OUT/$n.log"
    grep '^CASO' "$OUT/$n.log" | sed "s/^CASO /$n: /" >> "$OUT/casos.txt"
}

roda magproto   "$T/t_magproto.c"   "$APP/magProto.c" "$APP/magRx.c"
roda substrates "$T/t_substrates.c" "$T/stubs.c" "$APP/substrates.c" "$APP/calibration.c"
roda sensors    -DSTUB_ALARMS -DSTUB_CALORIMETRO \
                "$T/t_sensors.c"    "$T/stubs.c" "$APP/sensors.c" "$APP/calibration.c"

if [ "$1" = "--referencia" ]; then
    cp "$OUT/casos.txt" "$T/referencia.txt"
    echo "referencia gravada: $(wc -l < "$T/referencia.txt") casos"
elif [ -f "$T/referencia.txt" ]; then
    sumiram=$(grep -vxF -f "$OUT/casos.txt" "$T/referencia.txt" | wc -l)
    novos=$(grep -vxF -f "$T/referencia.txt" "$OUT/casos.txt" | wc -l)
    echo "casos: $(wc -l < "$OUT/casos.txt"), $sumiram sumiram, $novos novos"
    [ "$sumiram" -eq 0 ] || { grep -vxF -f "$OUT/casos.txt" "$T/referencia.txt"; falhou=1; }
else
    echo "sem test/unit/referencia.txt: rode com --referencia depois de conferir"; falhou=1
fi
exit $falhou
