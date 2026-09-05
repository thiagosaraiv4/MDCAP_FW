# -*- coding: utf-8 -*-
"""Lista o que uma fonte TTF cobre, e confere os codepoints que a interface usa.

POR QUE EXISTE
--------------
Glifo ausente NAO vira erro de compilacao. Vira caixa vazia na tela, e so
aparece olhando -- no idioma certo, na tela certa. A fonte e rasterizada em
tempo de execucao pelo stb_truetype a partir de System_Font[], entao o que
existe e o que estiver no cmap daquele TTF, nada mais.

Duas perguntas que este script responde antes de custar caro:

  1. A acentuacao cabe? (portugues, espanhol, e o "¿"/"¡" que o espanhol pede)
  2. A fonte candidata cobre o mesmo que a atual? -- ver --compara.

A segunda importa porque os ICONES da interface foram fundidos na fonte em
codepoints de Latin Extended-A. Trocar de tipografia sem levar os icones junto
apaga todos eles de uma vez, e o navtest passa verde.

USO
---
    python tools/font-cmap.py                          # confere a fonte atual
    python tools/font-cmap.py Docs/Font/Roboto.ttf     # confere uma candidata
    python tools/font-cmap.py nova.ttf --compara       # o que a nova perde
"""
import io
import os
import struct
import sys

AQUI = os.path.dirname(os.path.abspath(__file__))
ATUAL = os.path.join(AQUI, "..", "HM_BL", "Docs", "Font", "SystemFont_extraido.ttf")

# o que a interface escreve hoje, em portugues e espanhol
ACENTOS = u"áàâãéêíóôõúüçÁÀÂÃÉÊÍÓÔÕÚÜÇñÑ¿¡"
# os icones foram fundidos aqui; ver ESTADO, secao de tipografia
ICONES = range(0x0100, 0x0180)


def u16(b, o):
    return struct.unpack(">H", b[o:o + 2])[0]


def u32(b, o):
    return struct.unpack(">I", b[o:o + 4])[0]


def codepoints(b):
    """Le a subtabela cmap formato 4 (Windows Unicode BMP)."""
    cmap_off = None
    for i in range(u16(b, 4)):
        rec = 12 + 16 * i
        if b[rec:rec + 4] == b"cmap":
            cmap_off = u32(b, rec + 8)
    if cmap_off is None:
        raise SystemExit("sem tabela cmap")

    sub = None
    for i in range(u16(b, cmap_off + 2)):
        rec = cmap_off + 4 + 8 * i
        plat, enc, off = u16(b, rec), u16(b, rec + 2), u32(b, rec + 4)
        if u16(b, cmap_off + off) == 4 and plat == 3 and enc == 1:
            sub = cmap_off + off
    if sub is None:
        raise SystemExit("sem subtabela formato 4 (3,1)")

    seg2 = u16(b, sub + 6)
    endo = sub + 14
    starto = endo + seg2 + 2
    deltao = starto + seg2
    rangeo = deltao + seg2

    saida = set()
    for i in range(seg2 // 2):
        fim = u16(b, endo + 2 * i)
        ini = u16(b, starto + 2 * i)
        delta = u16(b, deltao + 2 * i)
        ro = u16(b, rangeo + 2 * i)
        if ini == 0xFFFF:
            continue
        for c in range(ini, fim + 1):
            if ro == 0:
                g = (c + delta) & 0xFFFF
            else:
                addr = rangeo + 2 * i + ro + 2 * (c - ini)
                if addr + 2 > len(b):
                    continue
                g = u16(b, addr)
                if g:
                    g = (g + delta) & 0xFFFF
            if g:
                saida.add(c)
    return saida


def le(p):
    return codepoints(io.open(p, "rb").read())


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    compara = "--compara" in sys.argv
    alvo = args[0] if args else ATUAL

    cps = le(alvo)
    print(u"%s: %d codepoints" % (os.path.basename(alvo), len(cps)))

    faltam = [c for c in ACENTOS if ord(c) not in cps]
    if faltam:
        print(u"FALTAM acentos: %s" % u" ".join(faltam))
    else:
        print(u"acentos de pt e es: todos presentes (inclusive ¿ e ¡)")

    tem_icone = len([c for c in ICONES if c in cps])
    print(u"faixa dos icones (U+0100-U+017F): %d de 128 ocupados" % tem_icone)

    if compara:
        base = le(ATUAL)
        perdidos = sorted(base - cps)
        print(u"\ncontra a fonte atual: perde %d codepoints" % len(perdidos))
        for c in perdidos[:60]:
            nota = "  <- ICONE" if c in ICONES else ""
            print(u"   U+%04X %s%s" % (c, unichr(c) if sys.version_info[0] < 3
                                       else chr(c), nota))
        if len(perdidos) > 60:
            print(u"   ... e mais %d" % (len(perdidos) - 60))


if __name__ == "__main__":
    main()
