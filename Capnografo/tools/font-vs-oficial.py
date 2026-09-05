# -*- coding: utf-8 -*-
"""Compara a fonte embutida no firmware com a Ubuntu Regular oficial 0.83."""
import os, sys
from fontTools.ttLib import TTFont

RAIZ = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
NOSSA = os.path.join(RAIZ, "HM_BL", "Docs", "Font", "Ubuntu-Regular.ttf")

if len(sys.argv) < 2:
    print("uso: python tools/font-vs-oficial.py <caminho do Ubuntu-R.ttf oficial>")
    print("     baixe a ubuntu-font-family-0.83 em https://design.ubuntu.com/font")
    raise SystemExit(2)
OFICIAL = sys.argv[1]

a = TTFont(NOSSA, fontNumber=0)
b = TTFont(OFICIAL, fontNumber=0)

def nomes(f):
    d = {}
    for rec in f["name"].names:
        try:
            d.setdefault(rec.nameID, str(rec))
        except Exception:
            pass
    return d

na, nb = nomes(a), nomes(b)
rot = {1: "familia", 2: "estilo", 3: "id unico", 4: "nome completo",
       5: "versao", 6: "PostScript", 0: "copyright", 13: "licenca", 14: "url"}
print("== tabela name ==")
for k in sorted(rot):
    va, vb = na.get(k, "(ausente)"), nb.get(k, "(ausente)")
    marca = "  " if va == vb else "<>"
    print("%s %-12s nossa=%-46s oficial=%s" % (marca, rot[k], va[:46], vb[:46]))

ca = set(a.getBestCmap().keys())
cb = set(b.getBestCmap().keys())
print("\n== cobertura ==")
print("   glifos com codepoint: nossa=%d  oficial=%d" % (len(ca), len(cb)))
print("   codepoints que a nossa tem e a oficial NAO tem: %d" % len(ca - cb))
print("   tamanho do arquivo: nossa=%d B  oficial=%d B"
      % (os.path.getsize(NOSSA), os.path.getsize(OFICIAL)))

# os icones foram fundidos em Latin Extended-A, segundo tools/LEIA-ME.md
lat_a = [c for c in sorted(ca) if 0x0100 <= c <= 0x017F]
print("\n== Latin Extended-A (onde LEIA-ME.md diz que moram os icones) ==")
print("   codepoints presentes na nossa: %d" % len(lat_a))

ga, gb = a.getGlyphSet(), b.getGlyphSet()
cma, cmb = a.getBestCmap(), b.getBestCmap()
from fontTools.pens.recordingPen import RecordingPen

def contorno(gs, nome):
    p = RecordingPen()
    gs[nome].draw(p)
    return p.value

iguais = difs = so_nossa = 0
exemplos = []
for c in lat_a:
    if c not in cmb:
        so_nossa += 1
        continue
    try:
        va, vb2 = contorno(ga, cma[c]), contorno(gb, cmb[c])
    except Exception:
        continue
    if va == vb2:
        iguais += 1
    else:
        difs += 1
        if len(exemplos) < 8:
            exemplos.append("U+%04X (%s)" % (c, cma[c]))
print("   desenho IGUAL ao da Ubuntu oficial: %d" % iguais)
print("   desenho DIFERENTE (glifo trocado):  %d" % difs)
print("   so na nossa (nao existe na oficial): %d" % so_nossa)
if exemplos:
    print("   exemplos trocados: " + ", ".join(exemplos))

# e o texto normal? confere um punhado de letras comuns
comuns = [ord(ch) for ch in "AaBbCcMmZz0123 .,"]
ig = df = 0
for c in comuns:
    if c in cma and c in cmb:
        if contorno(ga, cma[c]) == contorno(gb, cmb[c]):
            ig += 1
        else:
            df += 1
print("\n== letras e digitos comuns ==")
print("   iguais=%d diferentes=%d" % (ig, df))
