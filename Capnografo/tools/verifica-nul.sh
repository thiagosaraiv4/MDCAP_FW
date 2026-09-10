#!/bin/sh
# Procura byte NUL em arquivo de texto do HM_BL (a aplicacao vive em
# HM_BL/Application desde 04/09/2026) e de tools.
#
# Resgatado de MDCAP_FW/check-arm.sh em 04/09/2026, antes de aquela pasta ser
# apagada. O RESTO daquele script nao veio, e de proposito: ele compilava com
# -mcpu=cortex-m7 (o H7, core errado) e o proprio cabecalho dele mandava
# preferir um build de verdade -- "linkar pega simbolo que falta; -fsyntax-only
# nao pega". Esse build agora existe, roda em 1m24s e linka. A verificacao de
# sintaxe ficou superada; ESTA aqui nao, porque nenhum compilador a faz.
#
# ─── por que isto existe ───────────────────────────────────────────────────
#
# Um NUL cru faz o grep e o ripgrep classificarem o arquivo como binario e
# PULAREM em silencio numa varredura de diretorio. Buscar deixa de responder e
# passa a mentir: "nenhum resultado" vira "nao procurei".
#
# Aconteceu tres vezes ate 15/08/2026, sempre pelo mesmo caminho: escrever a
# sequencia de escape \0 por heredoc, o shell comer a barra e sobrar o byte.
# Duas em .c, que o compilador ao menos acusa como aviso ("null character(s)
# preserved in literal"), e UMA no ESTADO_DO_PROJETO.md, que nada verificava --
# o documento que toda sessao le primeiro ficou invisivel para busca, calado.
#
# Por isso a guarda cobre .md tambem: nao ha compilador para markdown.
#
# ─── e por que ela se testa antes de varrer ────────────────────────────────
#
# A PRIMEIRA VERSAO DESTA GUARDA NASCEU INERTE, pelo mesmo motivo que ela
# procura: escrita por heredoc, ficou com NUL cru no lugar do escape, virou
# "tr -d ''" e nunca acusou nada. Passava verde por nao funcionar.
#
# Entao, antes de dizer qualquer coisa sobre o repositorio, ela fabrica um
# arquivo com NUL e exige que o detector o encontre. Se o controle negativo
# falhar, o script sai com erro em vez de sair limpo. "Zero encontrados" so
# vale depois de "o detector responde".
#
# Detectar NUL e cheio de armadilha, e as duas formas obvias mentem: em bash
# $'\x00' vira string VAZIA e casa com qualquer arquivo, e o -P do GNU grep 3.0
# nao acha nem quando o byte existe. Quem responde aqui e o perl, lendo os
# bytes crus, sem interpretar nada e sem depender de locale.

set -u

cd "$(dirname "$0")/.." || exit 2
RAIZ=$(pwd)

# O detector, num lugar so: quem varre e quem se testa usam o MESMO codigo.
# Se ele quebrar, quebra nos dois -- e o controle negativo acusa.
detecta() {
    # -print0/-0: nome com espaco nao parte. xargs agrupa, entao o perl e
    # chamado poucas vezes e nao uma por arquivo.
    xargs -0 perl -0777 -ne 'print "$ARGV\n" if /\0/' 2>/dev/null
}

lista_fontes() {
    # Simulador/ entrou em 09/09/2026, depois de um NUL cru passar batido
    # justamente ali: lvglsimulator.cpp tem 5.729 linhas e carrega a bateria
    # inteira de assercoes, e a guarda varria HM_BL e tools mas NAO ele. O
    # detector dizia "ok, nenhum byte NUL" com o byte no disco -- provado por
    # injecao antes de consertar.
    find HM_BL Simulador tools -type f \
         \( -name "*.c" -o -name "*.cpp" -o -name "*.h" -o -name "*.hpp" \
            -o -name "*.md" -o -name "*.txt" -o -name "*.sh" -o -name "*.py" \) \
         -not -path "*/Debug/*" -not -path "*/build/*" -print0 2>/dev/null
    # Os .md da raiz entram nominalmente: foi num deles que o incidente de
    # 15/08 aconteceu, e eles nao estao sob nenhuma das pastas acima.
    find . -maxdepth 1 -name "*.md" -type f -print0 2>/dev/null
}

# ─── controle negativo: o detector responde? ───────────────────────────────

TMP="${TMPDIR:-/tmp}/verifica-nul-controle.$$"
printf 'antes\000depois\n' > "$TMP" || exit 2

if ! printf '%s\000' "$TMP" | detecta | grep -q . ; then
    echo "ERRO  o CONTROLE NEGATIVO falhou: o detector nao achou um NUL que"
    echo "      esta la. A guarda esta inerte -- foi assim que a primeira"
    echo "      versao dela passou verde sem funcionar. Nao confie no"
    echo "      resultado da varredura."
    rm -f "$TMP"
    exit 2
fi
rm -f "$TMP"

# ─── a varredura ───────────────────────────────────────────────────────────

achados=$(lista_fontes | detecta | sed "s|^\./||" | sort -u)
total=$(lista_fontes | tr -dc '\000' | wc -c | tr -d ' ')

if [ -n "$achados" ]; then
    echo "ERRO  byte NUL em arquivo de texto (grep/ripgrep pulam em silencio):"
    echo "$achados" | sed 's/^/      /'
    echo
    echo "      Some com: perl -i -pe 's/\\0//g' <arquivo>"
    exit 1
fi

echo "ok    nenhum byte NUL em $total arquivos de texto ($RAIZ)"
echo "      controle negativo passou: o detector acha quando ha."
exit 0
