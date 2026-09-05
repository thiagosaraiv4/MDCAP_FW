# -*- coding: utf-8 -*-
"""Confere que uma coluna de idioma nao mudou desde um commit.

POR QUE EXISTE
--------------
Quando se mexe em UMA coluna da tabela, o risco nao e o erro que aparece: e o
replace que vaza para a coluna vizinha. Um vazamento para o ingles nao quebra
compilacao, nao derruba o navtest e nao aparece na captura -- a tela em ingles
continua bonita e errada. So comparacao literal a literal pega.

Foi assim que a acentuacao de 17/08/2026 provou que o ingles saiu intacto.

USO
---
    python tools/i18n-coluna.py en HEAD~1     # ingles mudou desde o commit anterior?
    python tools/i18n-coluna.py pt HEAD       # o que difere da arvore commitada
    python tools/i18n-coluna.py todas HEAD~1  # as tres colunas

Codigo de saida 1 se a coluna pedida mudou -- da para usar em gancho de commit.
"""
import io
import os
import subprocess
import sys

AQUI = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, AQUI)
# o modulo vizinho tem hifen no nome, entao e carregado pelo caminho
import types
_src = io.open(os.path.join(AQUI, "i18n-vocab.py"), encoding="utf-8").read()
_mod = types.ModuleType("i18nvocab")
_mod.__file__ = os.path.join(AQUI, "i18n-vocab.py")
exec(compile(_src, _mod.__file__, "exec"), _mod.__dict__)

literais = _mod.literais
CAMINHO = _mod.CAMINHO
COLUNAS = _mod.COLUNAS

# caminho do arquivo DENTRO do repositorio, para o git show
# ⚠ O caminho no repositorio MUDOU DUAS VEZES. Comparar contra um commit
# anterior a 3c6bdf2 (04/09/2026) exige o caminho da epoca -- passe-o na mao:
#   ate 01/09/2026 ... Capnografo/MDCAP_FW/Core/Application/App/i18n.c
#   de 02 a 03/09  ... Capnografo/Aplicacao/App/i18n.c
NO_REPO = "Capnografo/HM_BL/Application/App/i18n.c"


def raiz():
    return subprocess.check_output(
        ["git", "rev-parse", "--show-toplevel"],
        cwd=AQUI).decode("utf-8").strip()


def coluna(texto, col):
    """Junta os literais de uma coluna por chave.

    Agrupar por chave importa: uma frase longa vive em varios literais
    concatenados, e comparar literal solto acusaria diferenca onde houve so
    uma quebra de linha diferente no fonte.
    """
    d = {}
    for _, _, s, c, chave in literais(texto):
        if c == col:
            d.setdefault(chave, []).append(s)
    return dict((k, u"".join(v)) for k, v in d.items())


def main():
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    alvo = sys.argv[1]
    rev = sys.argv[2] if len(sys.argv) > 2 else "HEAD"
    quais = list(COLUNAS) if alvo == "todas" else [alvo]
    for q in quais:
        if q not in COLUNAS:
            raise SystemExit("idioma deve ser pt, en, es ou todas")

    top = raiz()
    antes = subprocess.check_output(
        ["git", "show", "%s:%s" % (rev, NO_REPO)], cwd=top).decode("utf-8")
    agora = io.open(CAMINHO, encoding="utf-8").read()

    houve = 0
    for q in quais:
        a = coluna(antes, COLUNAS[q])
        b = coluna(agora, COLUNAS[q])
        dif = sorted(set(a) | set(b))
        dif = [k for k in dif if a.get(k) != b.get(k)]
        print(u"%-3s  literais: %-4d  diferentes de %s: %d" % (q, len(b), rev, len(dif)))
        for k in dif:
            houve += 1
            print(u"   %s\n     antes: %s\n     agora: %s"
                  % (k, a.get(k), b.get(k)))
    sys.exit(1 if houve else 0)


if __name__ == "__main__":
    main()
