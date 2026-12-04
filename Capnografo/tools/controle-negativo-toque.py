#!/usr/bin/env python3
"""
Controle negativo de um modo do TOQUE REAL: UMA sabotagem por build.

    python tools/controle-negativo-toque.py tools/controles/<arquivo>.py [T1 T4 ...] [--registro PASTA]

Irmao do controle-negativo.py, que roda a BATERIA. Este roda um modo do
tools/toque-real-windows.py: abre o simulador em tela cheia e mexe no cursor,
uma vez por sabotagem (uns dois minutos cada, com a compilacao).

O arquivo de controles define MODO, a lista de argumentos do modo (por exemplo
['--abortar']), e SABOTAGENS, uma lista de dicionarios:
    id       'T1'
    o_que    frase curta: a regra que a sabotagem desfaz
    arquivo  caminho relativo a pasta do projeto (Capnografo/)
    de       trecho que existe UMA vez no arquivo
    para     o que entra no lugar
    espera   comeco do texto da checagem que tem de FALHAR ('' = qualquer uma)
    onde     'mouse e dedo' (a REGRA desfeita: o controle tambem falha) ou
             'so dedo' (o CAMINHO DO TOQUE desfeito: o mouse tem de sair limpo)

Antes de sabotar: confere as ancoras e roda a LINHA DE BASE, o build limpo com
o modo; se ele nao sair com 0, ou nao fizer nenhuma checagem, sai com 1 sem
sabotar nada (PEN-139, como o irmao desde 02/12/2026; nao ha como pular).

Para cada sabotagem: aplica, compila (tools/sim-construir.sh), roda o modo,
RESTAURA o arquivo e confere o SHA-1 contra o de antes. No fim recompila limpo
e roda o modo de novo, que tem de voltar a sair com 0.

PEGA so se o modo saiu com 1 (FALHOU) pela checagem esperada, no percurso
esperado. Nao conta como pega:
    0  passou verde: o modo nao ve a regra;
    3  INVALIDO: a sabotagem tirou a precondicao, e o modo nao mediu nada;
    4  ABORTADO: outra janela tomou a frente. Repita essa sabotagem.

Sai com 0 se todas foram pegas e o build limpo voltou a passar.
"""
import importlib.util
import os
import re
import subprocess
import sys

AQUI = os.path.dirname(os.path.abspath(__file__))
RAIZ = os.path.dirname(AQUI)
EXE = os.path.join(RAIZ, 'Simulador', 'build', 'Desktop_Qt_6_11_1_MinGW_64_bit_Debug', 'debug', 'QtLvgl.exe')


def carrega(nome, caminho):
    spec = importlib.util.spec_from_file_location(nome, caminho)
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    return mod


# sha(), constroi(), grava(), conta() e aplica() sao os do controle da bateria:
# uma so receita de build e uma so maneira de achar e trocar a ancora (com o
# CRLF normalizado, para ancora de varias linhas casar em arquivo CRLF como o
# calCharts.c; ate 02/12/2026 esta ferramenta trocava nos bytes crus e dizia
# "NAO APLICADA").
cn = carrega('controle_negativo', os.path.join(AQUI, 'controle-negativo.py'))


def roda(modo):
    r = subprocess.run([sys.executable, '-u', os.path.join(AQUI, 'toque-real-windows.py'), EXE] + modo,
                       capture_output=True, text=True, errors='replace')
    saida = r.stdout + r.stderr
    falhas = {'mouse': [], 'dedo': []}
    feitas = {'mouse': 0, 'dedo': 0}
    for m in re.finditer(r'^  \[(mouse|dedo)\] (.+?)\s{2,}(ok|FALHOU)\b', saida, re.M):
        feitas[m.group(1)] += 1
        if m.group(3) == 'FALHOU':
            falhas[m.group(1)].append(m.group(2))
    return r.returncode, saida, falhas, feitas


def julga(s, cod, falhas):
    if cod == 0:
        return False, 'PASSOU VERDE: o modo nao ve esta regra'
    if cod == 3:
        return False, 'INVALIDO: o modo nao mediu nada, e isso nao prova que ele veria'
    if cod == 4:
        return False, 'ABORTADO: outra janela tomou a frente. Repita esta sabotagem'
    if cod != 1:
        return False, 'CODIGO %d: o modo quebrou em vez de falhar' % cod
    if s['onde'] == 'so dedo':
        if falhas['mouse']:
            return False, 'PEGA, MAS O MOUSE TAMBEM FALHOU: nao isola o caminho do toque'
        quem = ['dedo']
    else:
        quem = ['mouse', 'dedo']
    for q in quem:
        if not any(f.startswith(s['espera']) for f in falhas[q]):
            return False, 'PEGA SO POR OUTRA CHECAGEM no percurso do %s' % q
    return True, 'PEGA'


def linha_de_base(modo, guarda):
    """Constroi e roda o modo LIMPO uma vez, antes de sabotar (PEN-139).

    Era a correcao do controle-negativo.py que faltava aqui: sem ela, um modo
    que ja falhava no build limpo pela checagem esperada contava como "PEGA"
    para toda sabotagem, e um 3 (INVALIDO) ou 4 (ABORTADO) da maquina so
    aparecia no fim, depois de todas as sabotagens. Nao ha opcao para pular."""
    feito, saida = cn.constroi()
    if not feito:
        print('== linha de base: o build limpo NAO COMPILOU: %s' % saida)
        sys.exit(1)
    cod, saida, falhas, feitas = roda(modo)
    guarda('linha-de-base', saida)
    if cod != 0 or not (feitas['mouse'] + feitas['dedo']):
        print('== linha de base: no build limpo o modo sai com %d (checagens feitas: mouse %d, dedo %d);'
              ' nada foi sabotado' % (cod, feitas['mouse'], feitas['dedo']))
        for q in ('mouse', 'dedo'):
            for f in falhas[q]:
                print('     [%s] FALHOU: %s' % (q, f))
        print('     ' + (saida.strip().splitlines() or ['(sem saida)'])[-1])
        sys.exit(1)
    print('== linha de base: o modo sai com 0 (checagens feitas: mouse %d, dedo %d)'
          % (feitas['mouse'], feitas['dedo']))
    sys.stdout.flush()


def main():
    argv = sys.argv[1:]
    registro = None
    if '--registro' in argv:
        i = argv.index('--registro')
        registro = argv[i + 1]
        del argv[i:i + 2]
        os.makedirs(registro, exist_ok=True)
    if not argv:
        sys.exit(__doc__)
    mod = carrega('controles', argv[0])
    quais = set(argv[1:])
    sabs = [s for s in mod.SABOTAGENS if not quais or s['id'] in quais]

    # Id pedido que nao existe aborta, como no irmao desde 17/10/2026: com um
    # nome errado nenhuma sabotagem rodava e a saida terminava em "recompilado
    # limpo: sim".
    desconhecidos = quais - set(s['id'] for s in mod.SABOTAGENS)
    if desconhecidos:
        sys.exit('id(s) que nao existem em %s: %s' % (argv[0], ', '.join(sorted(desconhecidos))))

    def guarda(nome, saida):
        if registro:
            open(os.path.join(registro, nome + '.txt'), 'w', encoding='utf-8').write(saida)

    # tudo conferido ANTES de sabotar qualquer coisa, com a mesma normalizacao
    # de quebra de linha que a troca usa
    for s in sabs:
        p = os.path.join(RAIZ, s['arquivo'])
        n = cn.conta(p, s['de'])
        if n != 1:
            sys.exit('%s: a ancora aparece %d vez(es) em %s' % (s['id'], n, s['arquivo']))
        if cn.aplica(open(p, 'rb').read(), s['de'], s['para']) is None:
            sys.exit('%s: a troca nao mudou nada em %s' % (s['id'], s['arquivo']))

    # e o modo limpo tem de sair verde antes da primeira sabotagem
    linha_de_base(mod.MODO, guarda)

    ruim = 0
    for s in sabs:
        p = os.path.join(RAIZ, s['arquivo'])
        antes = cn.sha(p)
        original = open(p, 'rb').read()
        sabotado = cn.aplica(original, s['de'], s['para'])
        if sabotado is None:
            # sem isto a rodada mediria o build LIMPO e diria "passou verde"
            sys.exit('%s: a troca nao mudou nada em %s' % (s['id'], s['arquivo']))
        try:
            cn.grava(p, sabotado)
            feito, saida = cn.constroi()
            if not feito:
                print('== %s  %s\n   NAO COMPILOU: %s' % (s['id'], s['o_que'], saida))
                ruim += 1
                continue
            cod, saida, falhas, feitas = roda(mod.MODO)
        finally:
            cn.grava(p, original)
        assert cn.sha(p) == antes, 'restauracao falhou em ' + p
        guarda(s['id'], saida)
        pega, veredito = julga(s, cod, falhas)
        ruim += not pega
        print('== %s  %s\n   %s  (codigo %d; checagens feitas: mouse %d, dedo %d)'
              % (s['id'], s['o_que'], veredito, cod, feitas['mouse'], feitas['dedo']))
        for q in ('mouse', 'dedo'):
            for f in falhas[q]:
                print('     [%s] FALHOU: %s' % (q, f))
        print('     ' + (saida.strip().splitlines() or ['(sem saida)'])[-1])
        sys.stdout.flush()

    feito, saida = cn.constroi()
    print('== recompilado limpo: %s' % ('sim' if feito else 'NAO: ' + saida))
    cod = None
    if feito:
        cod, saida, falhas, feitas = roda(mod.MODO)
        guarda('limpo', saida)
        print('== no build limpo o modo sai com %d  (checagens feitas: mouse %d, dedo %d)'
              % (cod, feitas['mouse'], feitas['dedo']))
        if cod != 0:
            print(saida)
    sys.exit(1 if ruim or not feito or cod != 0 else 0)


if __name__ == '__main__':
    main()
