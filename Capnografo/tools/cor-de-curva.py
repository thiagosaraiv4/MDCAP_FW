# -*- coding: utf-8 -*-
"""Escolhe e confere a cor de uma CURVA de grafico nos tres temas.

POR QUE EXISTE
--------------
Em 21/09/2026 o Thiago pediu para trocar a cor da curva de RQ: ela usava o
mesmo verde-azulado (ACCENT) da curva de VO2 no grafico de cima, e verde e a
cor de "normal" (OK). Os criterios dele, que este script cobra em numero:

  1. SEMANTICA: nada de vermelho/magenta (alarme) nem ambar/amarelo (aviso),
     que a IEC 60601-1-8 reserva. Aqui: matiz HSV entre 250 e 285 graus, que e
     violeta — abaixo e azul (a curva vizinha), acima e magenta.
  2. SEPARACAO: distinguir da outra curva do mesmo grafico (EE, ACCENT_2),
     inclusive em protanopia e deuteranopia. Medido como Delta-E 2000 entre as
     duas cores DEPOIS de simuladas (Machado, Oliveira e Fernandes, 2009,
     severidade 1,0), e nao por olho.
  3. CONTRASTE: >= 3:1 (WCAG 1.4.11, grafico) sobre fundo, superficie e painel
     em Ardosia, Claro e Alto Contraste. Este script pede 4,5:1, o piso de
     TEXTO: a legenda "RQ" e escrita na propria cor da curva.

Tudo com a cor COMO O PAINEL MOSTRA (RGB565 expandido), e nao como esta na
tabela — o A-04 errou ate 0,31 de contraste medindo o hex cru.

A paleta vem de mdiTheme.c, lida aqui. Numero copiado para dentro do script
envelhece no dia em que alguem mexer num tema.

USO
---
    python tools/cor-de-curva.py --busca       # os melhores violetas por tema
    python tools/cor-de-curva.py --confere     # a CURVE_RQ de mdiTheme.c
    python tools/cor-de-curva.py --prova       # controle negativo da simulacao

CONTROLE NEGATIVO
-----------------
--prova simula o par vermelho de alarme x verde de OK, o exemplo de livro de
confusao em deuteranopia. O Delta-E tem de DESABAR na simulacao; se nao
desabar, a simulacao esta desligada e qualquer "separa bem" daqui e ruido.
"""
import io
import math
import os
import re
import sys

AQUI = os.path.dirname(os.path.abspath(__file__))
TEMA_C = os.path.join(AQUI, '..', 'HM_BL', 'Application', 'App', 'gui', 'mdiTheme.c')
TEMAS = ('ARDOSIA', 'CLARO', 'CONTRASTE')

CONTRASTE_CURVA = 3.0     # WCAG 1.4.11, componente grafico
CONTRASTE_TEXTO = 4.5     # WCAG 1.4.3, a legenda da curva
MATIZ_MIN, MATIZ_MAX = 250.0, 285.0   # violeta
# Separacao minima da curva vizinha (EE): 20 em visao normal, 15 simulada.
# O 15 e o que o ALTO CONTRASTE alcanca com a legenda legivel (ver mdiTheme.c);
# a bateria trava os mesmos pisos.
DE_MIN_NORMAL = 20.0
DE_MIN_DALT = 15.0
DE_MIN = DE_MIN_NORMAL    # usado pela busca como meta

# Machado et al. 2009, severidade 1,0, aplicadas em RGB LINEAR.
MACHADO = {
    'protan': ((0.152286, 1.052583, -0.204868),
               (0.114503, 0.786281, 0.099216),
               (-0.003882, -0.048116, 1.051998)),
    'deutan': ((0.367322, 0.860646, -0.227968),
               (0.280085, 0.672501, 0.047413),
               (-0.011820, 0.042940, 0.968881)),
    'tritan': ((1.255528, -0.076749, -0.178779),
               (-0.078411, 0.930809, 0.147602),
               (0.004733, 0.691367, 0.303900)),
}
VISOES = ('normal', 'protan', 'deutan', 'tritan')


def paleta():
    txt = io.open(TEMA_C, encoding='utf-8').read()
    p = {t: {} for t in TEMAS}
    for tema, papel, hx in re.findall(r'#define\s+(ARDOSIA|CLARO|CONTRASTE)_(\w+)\s+0x([0-9a-fA-F]{6})', txt):
        p[tema][papel] = int(hx, 16)
    return p


def painel(v):
    """0xRRGGBB -> o que o RGB565 mostra, (r,g,b) 0..255."""
    r, g, b = (v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF
    r, g, b = r & 0xF8, g & 0xFC, b & 0xF8
    return (r | (r >> 5), g | (g >> 6), b | (b >> 5))


def lin(c):
    c = c / 255.0
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4


def lum_lin(rl):
    return 0.2126 * rl[0] + 0.7152 * rl[1] + 0.0722 * rl[2]


def contraste(a, b):
    la = lum_lin([lin(x) for x in painel(a)])
    lb = lum_lin([lin(x) for x in painel(b)])
    hi, lo = max(la, lb), min(la, lb)
    return (hi + 0.05) / (lo + 0.05)


def simula(v, visao):
    rl = [lin(x) for x in painel(v)]
    if visao == 'normal':
        return rl
    m = MACHADO[visao]
    return [min(1.0, max(0.0, sum(m[i][j] * rl[j] for j in range(3)))) for i in range(3)]


def lab(rl):
    x = (0.4124 * rl[0] + 0.3576 * rl[1] + 0.1805 * rl[2]) / 0.95047
    y = (0.2126 * rl[0] + 0.7152 * rl[1] + 0.0722 * rl[2]) / 1.00000
    z = (0.0193 * rl[0] + 0.1192 * rl[1] + 0.9505 * rl[2]) / 1.08883

    def f(t):
        return t ** (1.0 / 3.0) if t > 216.0 / 24389.0 else (24389.0 / 27.0 * t + 16.0) / 116.0
    fx, fy, fz = f(x), f(y), f(z)
    return (116.0 * fy - 16.0, 500.0 * (fx - fy), 200.0 * (fy - fz))


def de2000(l1, l2):
    """Delta-E 2000 (Sharma, Wu e Dalal, 2005)."""
    L1, a1, b1 = l1
    L2, a2, b2 = l2
    C1, C2 = math.hypot(a1, b1), math.hypot(a2, b2)
    Cm = (C1 + C2) / 2.0
    G = 0.5 * (1 - math.sqrt(Cm ** 7 / (Cm ** 7 + 25.0 ** 7)))
    a1p, a2p = (1 + G) * a1, (1 + G) * a2
    C1p, C2p = math.hypot(a1p, b1), math.hypot(a2p, b2)
    h1p = math.degrees(math.atan2(b1, a1p)) % 360.0
    h2p = math.degrees(math.atan2(b2, a2p)) % 360.0
    dLp = L2 - L1
    dCp = C2p - C1p
    if C1p * C2p == 0:
        dhp = 0.0
    elif abs(h2p - h1p) <= 180:
        dhp = h2p - h1p
    elif h2p - h1p > 180:
        dhp = h2p - h1p - 360
    else:
        dhp = h2p - h1p + 360
    dHp = 2 * math.sqrt(C1p * C2p) * math.sin(math.radians(dhp / 2.0))
    Lm = (L1 + L2) / 2.0
    Cmp = (C1p + C2p) / 2.0
    if C1p * C2p == 0:
        hm = h1p + h2p
    elif abs(h1p - h2p) <= 180:
        hm = (h1p + h2p) / 2.0
    elif h1p + h2p < 360:
        hm = (h1p + h2p + 360) / 2.0
    else:
        hm = (h1p + h2p - 360) / 2.0
    T = (1 - 0.17 * math.cos(math.radians(hm - 30)) + 0.24 * math.cos(math.radians(2 * hm))
         + 0.32 * math.cos(math.radians(3 * hm + 6)) - 0.20 * math.cos(math.radians(4 * hm - 63)))
    dtheta = 30 * math.exp(-(((hm - 275) / 25.0) ** 2))
    Rc = 2 * math.sqrt(Cmp ** 7 / (Cmp ** 7 + 25.0 ** 7))
    Sl = 1 + (0.015 * (Lm - 50) ** 2) / math.sqrt(20 + (Lm - 50) ** 2)
    Sc = 1 + 0.045 * Cmp
    Sh = 1 + 0.015 * Cmp * T
    Rt = -math.sin(math.radians(2 * dtheta)) * Rc
    return math.sqrt((dLp / Sl) ** 2 + (dCp / Sc) ** 2 + (dHp / Sh) ** 2
                     + Rt * (dCp / Sc) * (dHp / Sh))


def de(a, b, visao):
    return de2000(lab(simula(a, visao)), lab(simula(b, visao)))


def matiz(v):
    r, g, b = [x / 255.0 for x in painel(v)]
    mx, mn = max(r, g, b), min(r, g, b)
    if mx == mn:
        return None, 0.0
    d = mx - mn
    if mx == r:
        h = ((g - b) / d) % 6
    elif mx == g:
        h = (b - r) / d + 2
    else:
        h = (r - g) / d + 4
    return h * 60.0, d / mx


def fundos(p):
    return [p['BG_APP'], p['BG_SURFACE'], p['BG_PANEL']]


def avalia(v, p):
    """Numeros de uma cor candidata num tema."""
    cmin = min(contraste(v, f) for f in fundos(p))
    # a curva de EE tem cor propria desde 22/09/2026 (CURVE_EE); antes era ACCENT_2
    sep = {vis: de(v, p.get('CURVE_EE', p['ACCENT_2']), vis) for vis in VISOES}
    vo2 = min(de(v, p['ACCENT'], vis) for vis in VISOES)
    ok = min(de(v, p['OK'], vis) for vis in VISOES)
    return cmin, sep, vo2, ok


def linha(nome, v, p):
    h, s = matiz(v)
    cmin, sep, vo2, ok = avalia(v, p)
    return ('  %-10s #%06x  matiz %5.1f  contraste min %4.2f  | vs EE: %s | vs VO2 %4.1f  vs OK %4.1f'
            % (nome, v, h if h is not None else -1, cmin,
               ' '.join('%s %4.1f' % (vis[:3], sep[vis]) for vis in VISOES), vo2, ok))


def busca():
    pal = paleta()
    for tema in TEMAS:
        p = pal[tema]
        print('== %s  (EE = #%06x, VO2 = #%06x)' % (tema, p['ACCENT_2'], p['ACCENT']))
        cands = []
        for r in range(0, 256, 8):
            for g in range(0, 256, 4):
                for b in range(0, 256, 8):
                    v = (r << 16) | (g << 8) | b
                    h, s = matiz(v)
                    if h is None or not (MATIZ_MIN <= h <= MATIZ_MAX) or s < 0.30:
                        continue
                    if min(contraste(v, f) for f in fundos(p)) < CONTRASTE_TEXTO:
                        continue
                    cmin, sep, vo2, ok = avalia(v, p)
                    nota = min(min(sep.values()), vo2, ok)
                    cands.append((nota, v))
        cands.sort(reverse=True)
        for nota, v in cands[:6]:
            print(linha('pior %4.1f' % nota, v, p))


def confere():
    pal = paleta()
    ruins = 0
    for tema in TEMAS:
        p = pal[tema]
        rq = p.get('CURVE_RQ')
        print('== %s' % tema)
        print(linha('antes', p['ACCENT'], p) + '   <- o RQ usava o ACCENT')
        if rq is None:
            print('  CURVE_RQ nao existe em mdiTheme.c: FALHOU')
            ruins += 1
            continue
        print(linha('CURVE_RQ', rq, p))
        h, s = matiz(rq)
        cmin, sep, vo2, ok = avalia(rq, p)
        regras = [
            ('matiz violeta (%.0f-%.0f)' % (MATIZ_MIN, MATIZ_MAX), h is not None and MATIZ_MIN <= h <= MATIZ_MAX),
            ('contraste >= %.1f (curva) em fundo, superficie e painel' % CONTRASTE_CURVA, cmin >= CONTRASTE_CURVA),
            ('contraste >= %.1f (legenda, texto)' % CONTRASTE_TEXTO, cmin >= CONTRASTE_TEXTO),
            ('Delta-E >= %.0f da curva de EE em visao normal' % DE_MIN_NORMAL, sep['normal'] >= DE_MIN_NORMAL),
            ('Delta-E >= %.0f da curva de EE com daltonismo' % DE_MIN_DALT,
             min(sep['protan'], sep['deutan'], sep['tritan']) >= DE_MIN_DALT),
            ('Delta-E >= %.0f do VO2 e do OK em toda visao' % DE_MIN_DALT, min(vo2, ok) >= DE_MIN_DALT),
        ]
        for nome, ok_ in regras:
            ruins += not ok_
            print('    %-58s %s' % (nome, 'ok' if ok_ else 'FALHOU'))
    print('TODAS AS REGRAS PASSAM' if not ruins else '%d REGRA(S) FALHARAM' % ruins)
    return ruins


def prova():
    pal = paleta()['ARDOSIA']
    a, b = pal['ALARM'], pal['OK']
    print('CONTROLE NEGATIVO: vermelho de alarme #%06x x verde de OK #%06x' % (a, b))
    for vis in VISOES:
        print('  %-7s Delta-E %5.1f' % (vis, de(a, b, vis)))
    print('Em deutan e protan o numero TEM de cair muito: e o par classico de confusao.')


if __name__ == '__main__':
    if '--busca' in sys.argv:
        busca()
    elif '--prova' in sys.argv:
        prova()
    else:
        sys.exit(1 if confere() else 0)
