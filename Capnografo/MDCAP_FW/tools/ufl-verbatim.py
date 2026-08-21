# -*- coding: utf-8 -*-
"""Confere que o texto da UFL na tela e IGUAL ao arquivo oficial, caractere a caractere.

Nao pode ser escrito por heredoc: tem barra invertida, e o heredoc a come
(armadilha 5 do ESTADO_DO_PROJETO.md). Por isso vive como arquivo.
"""
import io, re, os, hashlib, difflib

B = chr(92)   # barra invertida
RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
C = os.path.join(RAIZ, "Core", "Application", "App", "gui", "calLicenses.c")

oficial = io.open(os.path.join(RAIZ, "Docs", "Font", "UFL-1.0.txt"), encoding="ascii").read()
oficial = oficial.replace("\r\n", "\n").rstrip("\n")

s = io.open(C, encoding="utf-8").read()
m = re.search(r"static const char \* const licencas =(.*?);\n", s, re.S)
assert m, "nao achei o literal das licencas"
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
naTela = texto[i:].rstrip("\n")

def resumo(nome, t):
    return "%s: %5d bytes  md5 %s" % (nome, len(t), hashlib.md5(t.encode("ascii")).hexdigest())

print(resumo("oficial", oficial))
print(resumo("na tela", naTela))

if naTela == oficial:
    print("IGUAL, caractere a caractere")
else:
    print("DIFERE:")
    d = difflib.unified_diff(oficial.split("\n"), naTela.split("\n"),
                             "oficial", "na tela", lineterm="")
    for linha in list(d)[:24]:
        print("   ", linha)
    raise SystemExit(1)
