# -*- coding: utf-8 -*-
"""Confere que o texto da UFL na tela e IGUAL ao arquivo oficial, caractere a caractere.

Nao pode ser escrito por heredoc: tem barra invertida, e o heredoc a come
(armadilha 5 do ESTADO_DO_PROJETO.md). Por isso vive como arquivo.

⚠ ESTE SCRIPT ACUSA "DIFERE" HOJE, E O MOTIVO NAO E A LICENCA -- E ELE.

Resgatado de MDCAP_FW/tools em 04/09/2026, junto com o UFL-1.0.txt, antes de a
pasta do H743 ser apagada. Rodando contra a arvore viva ele reporta 6142 bytes
"na tela" contra 4672 no oficial. Conferido: a UFL bate INTEIRA, ate a ultima
linha ("DEALINGS IN THE FONT SOFTWARE."). O que vem depois sao OUTRAS licencas
que a tela passou a exibir -- NemaGFX / Think Silicon, e o que mais vier.

A premissa do script era "a tela mostra exatamente a UFL, e nada mais", e ela
deixou de valer quando o NeoChrom entrou. O script continua util e a comparacao
continua sendo a certa a fazer; falta ele recortar a SECAO da UFL antes de
comparar, em vez de pegar o texto inteiro.

Ate isso ser feito: vermelho aqui NAO e nao-conformidade. Leia o diff -- se as
unicas linhas com "+" forem licenca acrescentada, a UFL esta verbatim.
"""
import io, re, os, hashlib, difflib

B = chr(92)   # barra invertida
RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
C = os.path.join(RAIZ, "HM_BL", "Application", "App", "gui", "calLicenses.c")

oficial = io.open(os.path.join(RAIZ, "HM_BL", "Docs", "Font", "UFL-1.0.txt"), encoding="ascii").read()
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
