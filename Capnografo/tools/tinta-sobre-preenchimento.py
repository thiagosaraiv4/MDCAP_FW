# -*- coding: utf-8 -*-
"""
Procura tinta de texto ou icone posta sobre PREENCHIMENTO de cor solida.

POR QUE EXISTE. A auditoria A-04, de 10/09/2026, achou COL_BG_APP servindo de
tinta sobre cor solida: "Iniciar gravacao" em #d8dce0 sobre o teal escuro do
tema claro da 3,98, e "Apagar exame" da 3,72 no claro e 3,97 no ardosia, que e
o tema que vai para a placa. O raciocinio por tras do defeito e sedutor -- o
fundo do app e o oposto de luminancia do acento, logo serve de tinta sobre ele
-- e e falso, porque no tema claro o acento e um teal ESCURO e o fundo e claro.

A bateria do simulador nao pegava: a assercao de contraste dela varre tinta
sobre FUNDO (T_TEXT* x T_BG_*), e preenchimento nao e fundo. Depois de 15/09 ela
tambem confere os tres pares tinta/preenchimento, mas confere os VALORES da
paleta -- nao impede alguem de escrever COL_BG_APP num botao novo.

Captura de tela tambem nao pega: texto com contraste ruim continua legivel para
quem ja sabe o que esta escrito.

O QUE MEDE. Varre os fontes de tela atras de COL_BG_APP (e dos outros papeis de
FUNDO) dentro de uma chamada que pinta TEXTO ou ICONE. A busca atravessa quebra
de linha de proposito: na correcao do A-04, quatro dos quinze sitios escaparam
do primeiro grep so por estarem escritos em duas linhas --

    lv_obj_set_style_text_color(lv_obj_get_child(bt_modeVent, 0),
                                vent ? COL_BG_APP : COL_TEXT, 0);

Uso:
    python tools/tinta-sobre-preenchimento.py            # a arvore inteira
    python tools/tinta-sobre-preenchimento.py --prova    # controle negativo

Saida: 0 = limpo; 1 = achou; 2 = erro de uso.

O --prova planta um sitio ruim num arquivo temporario e exige que o detector o
ache, antes de qualquer relatorio de arvore limpa. Detector que nao acha o
defeito plantado nao esta procurando -- e foi assim que a guarda de NUL do
verifica-nul.sh nasceu.
"""
import io
import os
import re
import sys

# Os papeis que sao FUNDO. Nenhum deles e tinta: sobre cor solida eles somem
# num tema ou no outro. A tinta sobre preenchimento e COL_ON_ACCENT,
# COL_ON_OK, COL_ON_ALARM ou COL_ON_DEEP (sobre ACCENT_DEEP e WARN_DEEP).
FUNDOS = ('COL_BG_APP', 'COL_BG_SURFACE', 'COL_BG_PANEL')

# Chamadas que pintam algo que se LE. Um bg_color com COL_BG_APP e correto e
# nao entra aqui.
PINTA = r'(?:lv_obj_set_style_text_color|lv_style_set_text_color|lucideIcon|footerIcon)'

ALVO = re.compile(PINTA + r'\s*\([^;]*?(' + '|'.join(FUNDOS) + r')[^;]*?;',
                  re.DOTALL)

RAIZ = os.path.join(os.path.dirname(os.path.abspath(__file__)),
                    '..', 'HM_BL', 'Application', 'App', 'gui')


def varre(diretorio):
    """[(arquivo, linha, trecho)] de cada sitio suspeito."""
    achados = []
    for nome in sorted(os.listdir(diretorio)):
        if not nome.endswith(('.c', '.cpp')):
            continue
        caminho = os.path.join(diretorio, nome)
        texto = io.open(caminho, encoding='utf-8', errors='replace').read()
        for m in ALVO.finditer(texto):
            linha = texto[:m.start()].count('\n') + 1
            trecho = ' '.join(m.group(0).split())
            achados.append((nome, linha, trecho[:100]))
    return achados


def prova():
    """Planta um sitio ruim e exige que o detector o ache."""
    import tempfile
    d = tempfile.mkdtemp(prefix='tinta-prova-')
    ruim = os.path.join(d, 'plantado.c')
    # Escrito em DUAS linhas de proposito: e a forma que escapou do grep.
    io.open(ruim, 'w', encoding='utf-8').write(
        'void f(void) {\n'
        '    lv_obj_set_style_bg_color(b, COL_ACCENT, 0);\n'
        '    lv_obj_set_style_text_color(lv_obj_get_child(b, 0),\n'
        '                                x ? COL_BG_APP : COL_TEXT, 0);\n'
        '}\n')
    achados = varre(d)
    os.remove(ruim)
    os.rmdir(d)
    if not achados:
        print('CONTROLE FALHOU: o detector nao achou o sitio plantado.')
        print('Nao confie no resultado da arvore.')
        return False
    print('controle ok: achou o sitio plantado em %s:%d' % (achados[0][0], achados[0][1]))
    return True


def main():
    args = sys.argv[1:]
    for a in args:
        if a != '--prova':
            sys.exit(__doc__)

    if '--prova' in args and not prova():
        return 1

    diretorio = os.path.normpath(RAIZ)
    if not os.path.isdir(diretorio):
        print('nao achei os fontes de tela em %s' % diretorio)
        return 2

    achados = varre(diretorio)
    if not achados:
        print('limpo: nenhum papel de FUNDO usado como tinta em %s' % diretorio)
        return 0

    print('%d sitio(s) com papel de fundo servindo de tinta:\n' % len(achados))
    for nome, linha, trecho in achados:
        print('  %s:%d' % (nome, linha))
        print('      %s' % trecho)
    print('\nUse COL_ON_ACCENT, COL_ON_OK, COL_ON_ALARM ou COL_ON_DEEP conforme o'
          ' preenchimento.\nVer o A-04 em AUDITORIA_TEMAS.md.')
    return 1


if __name__ == '__main__':
    sys.exit(main())
