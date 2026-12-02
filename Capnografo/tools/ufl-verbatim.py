# -*- coding: utf-8 -*-
"""Confere que o texto da UFL na tela e IGUAL ao arquivo oficial, caractere a caractere.

    python tools/ufl-verbatim.py [caminho/do/calLicenses.c]

Sem argumento le HM_BL/Application/App/gui/calLicenses.c; o argumento existe
para testar a ferramenta numa COPIA sabotada sem tocar o fonte.

Nao pode ser escrito por heredoc: tem barra invertida, e o heredoc a come
(armadilha 5 do ESTADO_DO_PROJETO.md). Por isso vive como arquivo.

Como compara: desmonta os literais em C da constante `licencas`, remonta o
texto, acha o inicio da UFL ("----...\\nUBUNTU FONT LICENCE Version 1.0") e
exige que o trecho do mesmo tamanho do arquivo oficial seja IGUAL a ele, e que
logo depois venha so a separacao para a proxima licenca (linha em branco e a
regua de "=") ou o fim do texto. A tela mostra outras licencas depois da UFL
(NemaGFX, ...): elas ficam fora da comparacao, mas uma linha cortada ou
acrescentada no fim da UFL nao passa.

Historico: resgatado de MDCAP_FW/tools em 04/09/2026. Ate 02/12/2026 ele
comparava o texto INTEIRO a partir da UFL e acusava "DIFERE" por causa das
licencas que vieram depois; e desde af8189f (a constante virou
`static const char licencas[] =`) a regex nem achava o literal. As duas coisas
foram corrigidas em 02/12/2026.

Saida: 0 se igual; 1 se difere.
"""
import io, re, os, sys, hashlib, difflib

B = chr(92)   # barra invertida
RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
C = os.path.join(RAIZ, "HM_BL", "Application", "App", "gui", "calLicenses.c")
if len(sys.argv) > 1:
    C = sys.argv[1]

oficial = io.open(os.path.join(RAIZ, "HM_BL", "Docs", "Font", "UFL-1.0.txt"), encoding="ascii").read()
oficial = oficial.replace("\r\n", "\n").rstrip("\n")

s = io.open(C, encoding="utf-8").read()
# Aceita a forma antiga (ponteiro) e a atual (vetor, desde af8189f).
m = re.search(r"static const char (?:\* const licencas|licencas\[\]) =(.*?);\n", s, re.S)
assert m, "nao achei o literal das licencas em " + C
corpo = m.group(1)

partes = re.findall(r'"((?:[^"' + B + B + r']|' + B + B + r'.)*)"', corpo)
assert partes, "nao consegui separar os literais"

def desfaz(p):
    p = p.replace(B + "n", "\n")
    p = p.replace(B + '"', '"')
    p = p.replace(B + B, B)
    return p

texto = "".join(desfaz(p) for p in partes)

marca = "-------------------------------\nUBUNTU FONT LICENCE Version 1.0"
i = texto.find(marca)
assert i >= 0, "nao achei o inicio do texto da UFL na tela"
naTela = texto[i:i + len(oficial)]
resto = texto[i + len(oficial):]

# Depois da ultima linha da UFL: a quebra dela e, ou o fim do texto, ou linhas
# em branco e a regua de "=" que abre a proxima licenca.
separado = re.match(r"\n(?:\n*\Z|\n+={20,}\n)", resto) is not None

def resumo(nome, t):
    return "%s: %5d bytes  md5 %s" % (nome, len(t), hashlib.md5(t.encode("utf-8")).hexdigest())

print(resumo("oficial", oficial))
print(resumo("na tela", naTela))

if naTela == oficial and separado:
    print("IGUAL, caractere a caractere, e separada da licenca seguinte")
elif naTela == oficial:
    print("DIFERE: a UFL bate, mas o que vem depois dela nao e a separacao para")
    print("a proxima licenca nem o fim do texto (linha acrescentada ou colada?):")
    print("   ", repr(resto[:120]))
    raise SystemExit(1)
else:
    # o diff usa o resto do texto ate a proxima regua, para mostrar linha cortada
    j = texto.find("\n" + "=" * 20, i)
    trecho = (texto[i:j] if j >= 0 else texto[i:]).rstrip("\n")
    print("DIFERE:")
    d = difflib.unified_diff(oficial.split("\n"), trecho.split("\n"),
                             "oficial", "na tela", lineterm="")
    for linha in list(d)[:24]:
        print("   ", linha)
    raise SystemExit(1)
