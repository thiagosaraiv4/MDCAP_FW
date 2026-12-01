#!/usr/bin/env python3
"""
Cronometra no kit, por SWD, quanto tempo o enlace dos sensores fica caido com o
MAG emulado mandando um quadro por respiracao, e em quanto tempo cai depois que
ele para. Nao usa a tela: o leitor aceita quadro fora do exame.

    python tools/mag-mede-enlace.py --elf HM_BL.elf --fr 12 [--respiracoes 10]

Mesmas exigencias do mag-por-swd.py (build MAG_USB=1, CN2 desligada).
"""
import argparse
import importlib.util
import os
import time

AQUI = os.path.dirname(os.path.abspath(__file__))


def modulo(nome, arq):
    s = importlib.util.spec_from_file_location(nome, os.path.join(AQUI, arq))
    m = importlib.util.module_from_spec(s)
    s.loader.exec_module(m)
    return m


ap = argparse.ArgumentParser()
ap.add_argument('--elf', required=True)
ap.add_argument('--fr', type=float, default=12.0)
ap.add_argument('--respiracoes', type=int, default=10)
a = ap.parse_args()

swd = modulo('swd', 'mag-por-swd.py')
emu = modulo('emu', 'emulador-mag.py')
sim = swd.simbolos(a.elf)
if not any(n == 's_magLigado' for n, _ in sim):
    raise SystemExit('este ELF nao e do build MAG_USB=1')
o = swd.OpenOcd()
try:
    swd.confere_flash(o, a.elf, sim)
    k = swd.Kit(o, sim)
    link, since = sim[('linkUp', 'sensors.c')], sim[('sinceFrameMs', 'sensors.c')]
    mag = emu.MagEmulado(fr=a.fr)
    antes = k.contagem()

    def observa(dur):
        """[(instante, linkUp)] ate dur segundos."""
        t0, r = time.monotonic(), []
        while time.monotonic() - t0 < dur:
            r.append((time.monotonic(), o.le(link, 8)[0]))
            time.sleep(0.05)
        return r

    am = []
    for i in range(a.respiracoes):
        if not k.poe(mag._quadro(i * 60.0 / a.fr)):
            raise SystemExit('fila cheia')
        am += observa(60.0 / a.fr)
    # a 1a respiracao fica de fora: antes dela o enlace ja vinha caido
    am = am[len(am) // a.respiracoes:]
    baixo = sum(1 for _, v in am if not v)
    quedas = sum(1 for (_, x), (_, y) in zip(am, am[1:]) if x and not y)
    print('FR %g, %d respiracoes: caido %.0f %% das %d leituras, %d quedas' %
          (a.fr, a.respiracoes, 100.0 * baixo / len(am), len(am), quedas))
    if not k.poe(mag._quadro(99)):
        raise SystemExit('fila cheia')
    t0 = time.monotonic()
    subiu = False
    while time.monotonic() - t0 < 25:
        v = o.le(link, 8)[0]
        subiu = subiu or v
        if subiu and not v:
            print('MAG parou: o enlace caiu %.1f s depois do ultimo quadro (sinceFrameMs %d)' %
                  (time.monotonic() - t0, o.le(since, 32)[0]))
            break
        time.sleep(0.05)
    else:
        print('MAG parou: o enlace NAO caiu em 25 s' if subiu else 'o ultimo quadro nao levantou o enlace')
    d = k.contagem()
    print('quadros aceitos %d, recusados %d, cortados %d' % (d[0] - antes[0], d[2] - antes[2], d[3] - antes[3]))
finally:
    o.fecha()
