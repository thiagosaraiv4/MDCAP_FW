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

DIALOGOS
--------
    python tools/fidelidade-desenho.py captura.png desenho.jpg --dialogo

Dialogo nao tem coluna nem cartao de REE; tem botao vermelho, faixa ambar ou
botao verde (so as classes que aparecem em alguma das duas imagens saem). O
modo --dialogo acha a caixa de cada CLASSE de cor (regra, nao valor: o desenho
usa vermelho e ambar escuros, a paleta do aparelho os dela) e compara as
caixas. Controle negativo proprio: --prova-dialogo.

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


def classe(a, nome):
    """Pixels de uma CLASSE de cor, por regra e nao por valor exato.

    O desenho usa vermelho escuro e ambar escuro; a paleta do aparelho usa os
    dela. Valor exato nao casaria nunca; classe casa nos dois."""
    r, g, b = a[:, :, 0], a[:, :, 1], a[:, :, 2]
    if nome == 'vermelho':
        return (r > 100) & (g < 70) & (b < 70) & (r > 2 * g)
    if nome == 'ambar':
        return (r > 130) & (g > 90) & (b < 70) & (r > g) & (g > b + 40)
    if nome == 'verde':
        return (g > 110) & (r < 100) & (g > r + 50) & (g > b + 25)
    if nome == 'acento':
        # O verde-azulado: verde e azul juntos, vermelho baixo. So a pilula de
        # REE e o cartao de REE sao blocos dele; as curvas sao traco fino.
        return (g > 110) & (b > 100) & (r < 80) & (abs(g - b) < 60)
    raise ValueError(nome)


def caixa(m, minimo=400, porLinha=180):
    """Retangulo que contem a classe, ignorando pixel solto (texto, icone).

    Conta por linha e por coluna e so aceita as que tem pelo menos 20 pixels
    da classe: um icone vermelho de 16 px nao estica a caixa do botao."""
    if m.sum() < minimo:
        return None
    # 180 e nao 20: a linha de aviso em texto ambar do resumo diario tem
    # ~120 px de tinta por linha e virava "faixa". Botao e faixa passam de 260.
    ys = np.nonzero(m.sum(axis=1) >= porLinha)[0]
    if len(ys) == 0:
        return None
    # As colunas so DENTRO das linhas achadas, e exigindo metade delas: texto
    # e curva da mesma cor em outra altura (legenda "VO2", "Coletando dados")
    # esticavam a caixa para a tela inteira.
    faixa = m[ys.min():ys.max() + 1, :]
    xs = np.nonzero(faixa.sum(axis=0) >= max(8, faixa.shape[0] // 2))[0]
    if len(xs) == 0:
        return None
    return (int(xs.min()), int(ys.min()), int(xs.max()), int(ys.max()))


def maior_sequencia(v):
    """Comprimento da maior sequencia de True num vetor."""
    melhor = atual = 0
    for x in v:
        atual = atual + 1 if x else 0
        melhor = max(melhor, atual)
    return melhor


def caixa_pela_borda(a):
    """A caixa do dialogo pela BORDA de 1 px, e nao pelo veu.

    No aparelho a barra de status fica acesa e o conteudo atras do veu aparece
    a 30%: o degrau de brilho do veu para o dialogo nao e limpo. Mas a borda do
    dialogo (COL_BORDER, cinza ~49) e a unica linha LONGA nesse cinza — a borda
    dos cartoes atras do veu cai para ~20, e a dos botoes e curta. Coluna com
    150+ px seguidos no cinza da borda e lado; linha com 450+ e topo ou base."""
    g = a.mean(axis=2)
    faixa = (g >= 38) & (g <= 72)
    cols = [x for x in range(800) if maior_sequencia(faixa[:, x]) >= 150]
    rows = [y for y in range(480) if maior_sequencia(faixa[y, :]) >= 450]
    if not cols or not rows:
        return None
    return (min(cols), min(rows), max(cols), max(rows))


def caixa_dialogo(a):
    """A caixa do dialogo: onde o brilho sobe acima do veu.

    O veu do desenho e quase preto (~3) e o do aparelho e o fundo a 70% (~12);
    o dialogo e ~23 num e ~19 no outro. Limiar fixo nao serve aos dois, entao
    o piso e o proprio veu, medido no canto de baixo a esquerda, mais 4."""
    g = a.mean(axis=2)
    veu = float(np.median(g[462:478, 4:40]))
    lin = g[:, 300:500].mean(axis=1)
    col = g[250:300, :].mean(axis=0)

    def primeiro(perfil, faixa):
        for i in faixa:
            if min(perfil[i:i + 6]) > veu + 4:
                return i
        return None

    def ultimo(perfil, faixa):
        for i in faixa:
            if min(perfil[i - 5:i + 1]) > veu + 4:
                return i
        return None

    return (primeiro(col, range(0, 400)), primeiro(lin, range(0, 240)),
            ultimo(col, range(799, 400, -1)), ultimo(lin, range(479, 240, -1)))


def relata_dialogo(pa, pb):
    a, b = carrega(pa), carrega(pb)
    print('%-26s %-22s %-22s %s' % ('', 'captura', 'desenho', 'maior desvio'))
    # Borda primeiro; sem borda achavel (o desenho quase nao tem), o degrau do
    # veu — que no desenho e limpo, porque la o veu e quase preto.
    ca = caixa_pela_borda(a) or caixa_dialogo(a)
    cb = caixa_pela_borda(b) or caixa_dialogo(b)
    if None not in ca and None not in cb:
        lados = ['esq', 'topo', 'dir', 'base']
        d = [abs(u - v) for u, v in zip(ca, cb)]
        print('%-26s %-22s %-22s %s' % ('caixa do dialogo', ca, cb,
              ' '.join('%s %d' % (n, v) for n, v in zip(lados, d))))
    for nome, rotulo in (('vermelho', 'botao vermelho'), ('ambar', 'faixa ambar'),
                         ('verde', 'botao verde'), ('acento', 'bloco de acento')):
        # A pilula de REE tem 174 px: o piso de 180 por linha a perderia.
        piso = 120 if nome == 'acento' else 180
        ca, cb = caixa(classe(a, nome), porLinha=piso), caixa(classe(b, nome), porLinha=piso)
        if ca is None and cb is None:
            continue
        d = (max(abs(u - v) for u, v in zip(ca, cb)) if ca and cb else None)
        print('%-26s %-22s %-22s %s' % (rotulo, ca, cb, ('%d px' % d) if d is not None else '?'))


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

    if '--prova-dialogo' in sys.argv:
        base = 'HM_BL/Docs/desenho-william/03-apagar-exame.jpg'
        im = Image.open(base).convert('RGB')
        des = Image.new('RGB', (800, 480))
        des.paste(im, (0, 12))
        des.save('_prova_deslocado.png')
        print('CONTROLE NEGATIVO: o desenho 03, deslocado 12 px para baixo.')
        print('As duas caixas TEM de acusar 12.')
        relata_dialogo('_prova_deslocado.png', base)
        sys.exit(0)

    if '--prova-borda' in sys.argv:
        # O outro detector tambem precisa de controle: a captura contra ela
        # mesma deslocada 12 px para baixo.
        base = sys.argv[sys.argv.index('--prova-borda') + 1]
        im = Image.open(base).convert('RGB')
        des = Image.new('RGB', (800, 480))
        des.paste(im, (0, 12))
        des.save('_prova_deslocado.png')
        print('CONTROLE NEGATIVO da borda: a captura, deslocada 12 px para baixo.')
        print('A caixa TEM de acusar 12 no topo e na base.')
        relata_dialogo('_prova_deslocado.png', base)
        sys.exit(0)

    if len(sys.argv) < 3:
        sys.exit(__doc__)
    if '--dialogo' in sys.argv:
        relata_dialogo(sys.argv[1], sys.argv[2])
        sys.exit(0)
    mapa = None
    if '--mapa' in sys.argv:
        mapa = sys.argv[sys.argv.index('--mapa') + 1]
    relata(sys.argv[1], sys.argv[2], mapa)
