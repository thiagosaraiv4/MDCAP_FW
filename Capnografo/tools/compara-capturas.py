# -*- coding: utf-8 -*-
"""Compara as capturas do roteiro com uma rodada de referencia, pixel a pixel.

POR QUE EXISTE
--------------
"41 png, codigo 0" diz que os arquivos sairam, e nao o que mostram. Olhar as 41
a cada rodada e caro, e foi olhando que se achou, por exemplo, o "1 exames" da
tela 23 e o risco na borda da tela 35. Desde 14/10/2026 a captura e
REPRODUZIVEL: o simulador conta o tempo em tiques fixos (s_tickVirtual, em
Simulador/lvglsimulator.cpp), e a mesma arvore da as mesmas fotos. Entao basta
olhar UMA rodada e, nas seguintes, olhar so as telas que este script acusa.

O QUE FICA DE FORA
------------------
So o que vem do relogio de parede do PC, que nao e reproduzivel por natureza:

  - a barra de status inteira (y < 40): data e hora;
  - as regioes da tabela MASCARAS abaixo, uma por tela, cada uma com o motivo.

Uma mascara nova tem de dizer por que o pixel muda sem mudanca de codigo.
Mascara larga demais esconde defeito: medidas sobre tres rodadas da mesma
arvore em 14/10/2026, e sao estas e so estas. A da tela 12 nasceu estreita
demais (cobria so os minutos) e a terceira rodada a pegou, com a hora mudando.

E O CONTROLE DO DETERMINISMO: com o relogio virtual desligado, duas rodadas
seguidas deram 2 telas diferentes (14 e 36); antes, 6 (09, 29, 40...). A
variacao sem ele e intermitente, entao um par igual nao prova nada sozinho.

USO
---
    python tools/compara-capturas.py <pasta de referencia> <pasta nova>
        codigo 0: nada mudou fora das mascaras; 1: alguma tela mudou (a lista
        diz qual e onde); 2: falta tela ou o tamanho mudou.
    python tools/compara-capturas.py --prova <pasta>
        controle negativo: copia a pasta, pinta um quadrado de 6x6 numa tela e
        confere que o script acusa -- e que nao acusa a copia sem a mancha.
"""
import os
import shutil
import sys
import tempfile

from PIL import Image, ImageChops, ImageDraw

BARRA_Y = 40

# tela -> lista de (x1, y1, x2, y2, motivo). Coordenadas da captura de 800x480.
MASCARAS = {
    # Desde x = 132, e nao 140 (16/10/2026): a hora "10:23" comeca no "1" em
    # x = 135, fora da mascara antiga; com hora "0x" o digito cabia dentro e
    # a folga estreita nao aparecia. A data acaba antes de x = 130.
    '06-exames': [(132, 110, 185, 135, 'hora em que o exame foi gravado')],
    '08-gerais': [(400, 118, 670, 226, 'seletor de hora: hora, minuto e segundo do PC')],
    '12-servico': [(636, 234, 736, 258, 'data e hora da ultima calibracao ("14/10 15:55"; o "OK" fica de fora)')],
    '17-apagar-confirmacao': [(222, 214, 266, 238, 'hora do exame no dialogo')],
    '22-resultado': [(722, 56, 778, 84, 'hora em que o exame comecou, na linha do titulo (R16-06, 16/10/2026)')],
}


def diferenca(a, b, nome):
    """Caixa e contagem do que difere fora das mascaras, ou None."""
    ia = Image.open(a).convert('RGB')
    ib = Image.open(b).convert('RGB')
    if ia.size != ib.size:
        return 'tamanho %s x %s' % (ia.size, ib.size)
    d = ImageChops.difference(ia, ib)
    pinta = ImageDraw.Draw(d)
    pinta.rectangle((0, 0, ia.size[0], BARRA_Y - 1), fill=(0, 0, 0))
    for x1, y1, x2, y2, _ in MASCARAS.get(nome, []):
        pinta.rectangle((x1, y1, x2, y2), fill=(0, 0, 0))
    caixa = d.getbbox()
    if caixa is None:
        return None
    # Pixel que difere em qualquer canal: o maximo dos tres, binarizado.
    canais = d.crop(caixa).split()
    m = ImageChops.lighter(ImageChops.lighter(canais[0], canais[1]), canais[2])
    n = m.point(lambda v: 255 if v else 0).histogram()[255]
    return n, caixa


def compara(ref, nova):
    nomes = sorted(f[:-4] for f in os.listdir(ref) if f.endswith('.png'))
    faltam = [n for n in nomes if not os.path.exists(os.path.join(nova, n + '.png'))]
    mudaram = []
    for n in nomes:
        if n in faltam:
            continue
        r = diferenca(os.path.join(ref, n + '.png'), os.path.join(nova, n + '.png'), n)
        if r is None:
            continue
        if isinstance(r, str):
            faltam.append('%s (%s)' % (n, r))
            continue
        cont, (x1, y1, x2, y2) = r
        mudaram.append('%-30s %6d px em (%d,%d)-(%d,%d)' % (n, cont, x1, y1, x2, y2))
    return nomes, faltam, mudaram


def prova(pasta):
    tmp = tempfile.mkdtemp(prefix='compara-prova-')
    try:
        limpa = os.path.join(tmp, 'limpa')
        suja = os.path.join(tmp, 'suja')
        shutil.copytree(pasta, limpa)
        shutil.copytree(pasta, suja)
        alvo = sorted(f for f in os.listdir(suja) if f.endswith('.png'))[0]
        im = Image.open(os.path.join(suja, alvo)).convert('RGB')
        ImageDraw.Draw(im).rectangle((400, 300, 405, 305), fill=(255, 0, 255))
        im.save(os.path.join(suja, alvo))
        _, f1, m1 = compara(pasta, limpa)
        _, f2, m2 = compara(pasta, suja)
        ok = not f1 and not m1 and len(m2) == 1 and m2[0].startswith(alvo[:-4])
        print('copia sem mancha: %d mudaram; com mancha em %s: %s'
              % (len(m1), alvo, m2[0].strip() if m2 else 'NADA ACUSADO'))
        print('controle ok' if ok else 'CONTROLE FALHOU')
        return 0 if ok else 1
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


def main(args):
    if len(args) == 2 and args[0] == '--prova':
        return prova(args[1])
    if len(args) != 2:
        print(__doc__)
        return 2
    nomes, faltam, mudaram = compara(args[0], args[1])
    for f in faltam:
        print('FALTA OU MUDOU DE TAMANHO: %s' % f)
    for m in mudaram:
        print('MUDOU: %s' % m)
    print('%d telas comparadas; %d mudaram fora das mascaras; %d faltam'
          % (len(nomes), len(mudaram), len(faltam)))
    if faltam:
        return 2
    return 1 if mudaram else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
