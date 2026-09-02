"""Monta o PNG a partir do framebuffer baixado da placa por SWD.

RGB565, 800x480, little-endian (Cortex-M). 768.000 bytes exatos.

Gera as duas interpretacoes de ordem de byte e diz qual e a plausivel, em vez
de eu assumir: se a ordem estiver trocada, a imagem sai com as cores erradas de
um jeito que engana -- parece defeito do firmware e e defeito do meu conversor.
"""
import io
import os
import struct

from PIL import Image

ENT = 'C:/Users/thiag/OneDrive/Documentos/tela.bin'
SAI = ('C:/Users/thiag/AppData/Local/Temp/claude/'
       'C--Users-thiag-OneDrive--rea-de-Trabalho-Capnografo/'
       'ad11c1b1-a3ae-4506-85d6-1a7bdc7a8fe4/scratchpad')
L, A = 800, 480

dados = open(ENT, 'rb').read()
assert len(dados) == L * A * 2, 'tamanho inesperado: %d' % len(dados)


def monta(troca):
    fmt = '>%dH' % (L * A) if troca else '<%dH' % (L * A)
    px = struct.unpack(fmt, dados)
    img = Image.new('RGB', (L, A))
    saida = []
    for v in px:
        r = (v >> 11) & 0x1F
        g = (v >> 5) & 0x3F
        b = v & 0x1F
        # expande 5/6 bits para 8 replicando os bits altos, que e o certo:
        # (r*255)//31 tambem serve, mas o shift e o que o hardware faz
        saida.append((r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2))
    img.putdata(saida)
    return img


for nome, troca in (('tela-LE', False), ('tela-BE', True)):
    im = monta(troca)
    p = os.path.join(SAI, nome + '.png')
    im.save(p)
    cores = len(im.getcolors(maxcolors=1 << 24) or [])
    ex = im.getcolors(maxcolors=1 << 24)
    ex.sort(reverse=True)
    print('%s  cores distintas: %6d   3 mais comuns: %s'
          % (nome, cores, [c for _, c in ex[:3]]))

print()
print('=== a imagem tem conteudo, ou e uma cor so? ===')
im = monta(False)
ex = sorted(im.getcolors(maxcolors=1 << 24), reverse=True)
dom = ex[0][0] / (L * A)
print('   cor dominante ocupa %.1f%% da tela' % (dom * 100))
print('   -> %s' % ('tela praticamente uniforme (apagada ou de uma cor so)'
                    if dom > 0.97 else 'HA DESENHO na tela'))
