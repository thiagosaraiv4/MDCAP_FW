# -*- coding: utf-8 -*-
"""Compara uma captura do simulador com o desenho do William, em numero.

POR QUE EXISTE
--------------
"Ficou parecido" e opiniao. O desenho e 800x480 e a captura tambem, entao da
para medir -- desde que se meca a coisa certa.

Diferenca pixel a pixel NAO e a coisa certa: as duas imagens mostram pacientes
diferentes, curvas diferentes e horarios diferentes, entao a maior parte da
divergencia e CONTEUDO e nao layout. Numero grande ali nao diz nada sobre
fidelidade.

O que se mede aqui e a GEOMETRIA DOS BLOCOS, que e o que o desenho decide e a
implementacao pode errar sem ninguem notar:

  - em que x comeca a coluna de numeros da direita;
  - em que y comeca o primeiro cartao dessa coluna;
  - a diferenca media por bloco de 50x30, que acende regiao inteira fora do
    lugar (uma coluna deslocada acende a coluna toda).

As duas bordas saem de um PERFIL DE BRILHO e nao de cor: os cartoes sao mais
claros que o fundo nas duas imagens, e brilho sobrevive ao RGB565 do painel e
ao artefato de JPEG do desenho. Cor exata nao sobrevive -- ver o A-04 no
ESTADO_DO_PROJETO.md.

USO
---
    python tools/fidelidade-desenho.py captura.png desenho.jpg
    python tools/fidelidade-desenho.py captura.png desenho.jpg --mapa saida.png

CONTROLE NEGATIVO
-----------------
    python tools/fidelidade-desenho.py --prova

Compara o desenho com ele mesmo deslocado 20 px. As duas bordas tem de sair
deslocadas na mesma medida; se sairem iguais, o detector esta cego e qualquer
"bate com o desenho" deste script e ruido.
"""
import sys

try:
    import numpy as np
    from PIL import Image
except ImportError:
    sys.exit('faltam pillow e numpy: python -m pip install pillow numpy')

PISO = 38      # brilho medio que separa fundo de cartao (fundo ~20, cartao ~55)
SUSTENTO = 16  # px seguidos acima do piso, para nao morder rotulo nem curva


def carrega(p):
    im = Image.open(p).convert('RGB')
    if im.size != (800, 480):
        sys.exit('%s e %dx%d; as duas imagens tem de ser 800x480'
                 % (p, im.size[0], im.size[1]))
    return np.asarray(im).astype(np.int16)


def primeira_subida(perfil, inicio, piso=PISO, sustento=SUSTENTO):
    """Primeiro indice a partir de `inicio` que sobe do piso e NAO volta."""
    for i in range(inicio, len(perfil) - sustento):
        janela = perfil[i:i + sustento]
        if janela.min() > piso:
            return i
    return None


def borda_vertical(a):
    """x em que a coluna de numeros da direita comeca."""
    perfil = a[60:460].mean(axis=(0, 2))
    return primeira_subida(perfil, 380)


def borda_horizontal(a, x0):
    """y em que o primeiro cartao da coluna da direita comeca."""
    if x0 is None:
        return None
    perfil = a[:, x0 + 8:790].mean(axis=(1, 2))
    return primeira_subida(perfil, 44)


def blocos(a, b, n=16):
    """Diferenca media por bloco de 50x30."""
    h, w = 480 // n, 800 // n
    m = np.zeros((n, n))
    for i in range(n):
        for j in range(n):
            ra = a[i * h:(i + 1) * h, j * w:(j + 1) * w]
            rb = b[i * h:(i + 1) * h, j * w:(j + 1) * w]
            m[i, j] = np.abs(ra - rb).mean()
    return m


def relata(pa, pb, mapa=None):
    a, b = carrega(pa), carrega(pb)

    xa, xb = borda_vertical(a), borda_vertical(b)
    ya, yb = borda_horizontal(a, xa), borda_horizontal(b, xb)

    print('%-34s %-10s %-10s %s' % ('', 'captura', 'desenho', 'diferenca'))
    for nome, va, vb in (('inicio da coluna direita (x)', xa, xb),
                         ('inicio do primeiro cartao (y)', ya, yb)):
        d = ('%d px' % abs(va - vb)) if (va is not None and vb is not None) else '?'
        print('%-34s %-10s %-10s %s' % (nome, va, vb, d))

    m = blocos(a, b)
    i, j = np.unravel_index(int(m.argmax()), m.shape)
    print('%-34s %.1f de 255 (pior bloco %.1f, em x=%d..%d y=%d..%d)'
          % ('diferenca media por bloco', m.mean(), m.max(),
             j * 50, j * 50 + 49, i * 30, i * 30 + 29))

    if mapa:
        esc = (m / max(m.max(), 1.0) * 255).astype(np.uint8)
        Image.fromarray(esc).resize((800, 480), Image.NEAREST).save(mapa)
        print('mapa de blocos: %s' % mapa)


if __name__ == '__main__':
    if '--prova' in sys.argv:
        base = 'HM_BL/Docs/desenho-william/02-monitoracao-painel.jpg'
        im = Image.open(base).convert('RGB')
        des = Image.new('RGB', (800, 480))
        des.paste(im, (20, 0))
        des.save('_prova_deslocado.png')
        print('CONTROLE NEGATIVO: o mesmo desenho, deslocado 20 px para a direita.')
        print('A borda vertical TEM de acusar 20; a horizontal, 0.')
        relata('_prova_deslocado.png', base)
        sys.exit(0)

    if len(sys.argv) < 3:
        sys.exit(__doc__)
    mapa = None
    if '--mapa' in sys.argv:
        mapa = sys.argv[sys.argv.index('--mapa') + 1]
    relata(sys.argv[1], sys.argv[2], mapa)
