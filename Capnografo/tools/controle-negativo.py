#!/usr/bin/env python3
"""
Controle negativo da bateria: UMA sabotagem por build.

    python tools/controle-negativo.py tools/controles/<arquivo>.py [S1 S3 ...]
    python tools/controle-negativo.py --ancoras    (so confere as ancoras de todos)

O arquivo de controles define SABOTAGENS, uma lista de dicionarios:
    id       'S1'
    o_que    frase curta: a regra que a sabotagem desfaz
    arquivo  caminho relativo a pasta do projeto (Capnografo/)
    de       trecho que existe UMA vez no arquivo
    para     o que entra no lugar
    espera   prefixo do nome dos casos que tem de falhar (ex.: 'R-4:')

Para cada sabotagem: aplica, compila (tools/sim-construir.sh), roda a bateria
(tools/sim-rodar.ps1), lista os casos que falharam e RESTAURA o arquivo,
conferindo o SHA-1 contra o de antes. No fim recompila limpo.

Sai com 0 se toda sabotagem foi pega por pelo menos um caso com o prefixo
esperado; com 1 se alguma passou verde ou foi pega so por casos de outro
assunto. Sabotagem que passa verde quer dizer caso que nao testa o que diz:
foi assim que o caso do marcador fantasma foi achado fraco em 25/09/2026.

POR QUE UMA POR BUILD: duas sabotagens juntas escondem uma a outra.
POR QUE ESTA NO REPOSITORIO: os scripts de sabotagem viviam na pasta temporaria
da sessao e foram apagados pelo Windows junto com ela.
"""
import hashlib
import importlib.util
import os
import shutil
import subprocess
import sys
import time

AQUI = os.path.dirname(os.path.abspath(__file__))
RAIZ = os.path.dirname(AQUI)
LOG = os.path.join(RAIZ, 'Simulador', 'build', 'Desktop_Qt_6_11_1_MinGW_64_bit_Debug', 'debug', 'navtest.log')


def sha(p):
    return hashlib.sha1(open(p, 'rb').read()).hexdigest()


def grava(p, dados):
    """Grava bytes, com novas tentativas.

    No Windows, o arquivo que acabou de ser restaurado pode estar aberto por
    outro processo por instantes (antivirus, indexador), e o open() sai com
    OSError 22. Foi assim em 16/10/2026: o p25.py caiu logo depois do
    retomar.py, que tinha restaurado o mesmo examFlow.c. Ali falharam a
    sabotagem e a restauracao, e a arvore ficou intacta por sorte. Falhar so
    na RESTAURACAO deixaria a arvore sabotada para o build seguinte."""
    for k in range(20):
        try:
            with open(p, 'wb') as f:
                f.write(dados)
            return
        except OSError:
            if k == 19:
                raise
            time.sleep(0.5)


def acha(nome, reserva):
    return shutil.which(nome) or reserva


SH = acha('sh', r'C:\Program Files\Git\bin\sh.exe')
PS = acha('powershell', r'C:\Windows\System32\WindowsPowerShell\v1.0\powershell.exe')


def constroi():
    r = subprocess.run([SH, os.path.join(AQUI, 'sim-construir.sh')], capture_output=True, text=True, errors='replace')
    return r.returncode == 0 and 'ligado:' in r.stdout, (r.stdout + r.stderr).strip()[-400:]


def bateria():
    if os.path.exists(LOG):
        os.remove(LOG)          # nunca ler o registro de uma rodada anterior
    subprocess.run([PS, '-NoProfile', '-ExecutionPolicy', 'Bypass', '-File',
                    os.path.join(AQUI, 'sim-rodar.ps1'), '-bateria'], capture_output=True, text=True, errors='replace')
    if not os.path.exists(LOG):
        return None, []
    linhas = open(LOG, encoding='utf-8', errors='replace').read().splitlines()
    ok = sum(1 for l in linhas if l.startswith('  ok'))
    falhas = [l[5:].strip() for l in linhas if l.startswith('FALHA')]
    return ok, falhas


def ancoras():
    """--ancoras: confere, SEM compilar, a ancora de toda sabotagem de todo
    arquivo em tools/controles/.

    Mudanca no produto ou na bateria pode apagar a ancora de um controle
    antigo, ou faze-la aparecer duas vezes, e ai o controle nem roda: sai na
    conferencia de antes de sabotar. Em 16/10/2026 o S2 do roteiro.py estava
    assim desde que o mesmo par de linhas entrou numa tela nova. Roda em
    segundos; vale passar depois de qualquer mudanca em codigo que algum
    controle sabota."""
    import glob
    ruins = 0
    arquivos = sorted(glob.glob(os.path.join(AQUI, 'controles', '*.py')))
    for f in arquivos:
        spec = importlib.util.spec_from_file_location('controles', f)
        mod = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(mod)
        for s in getattr(mod, 'SABOTAGENS', []):
            p = os.path.join(RAIZ, s['arquivo'])
            n = open(p, encoding='utf-8').read().count(s['de'])
            if n != 1:
                ruins += 1
                print('%s %s: a ancora aparece %d vez(es) em %s'
                      % (os.path.basename(f), s['id'], n, s['arquivo']))
    print('%d arquivo(s) de controle, %d ancora(s) com problema' % (len(arquivos), ruins))
    sys.exit(1 if ruins else 0)


def main():
    if sys.argv[1] == '--ancoras':
        ancoras()
    spec = importlib.util.spec_from_file_location('controles', sys.argv[1])
    mod = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(mod)
    quais = set(sys.argv[2:])
    sabs = [s for s in mod.SABOTAGENS if not quais or s['id'] in quais]

    # Id pedido que nao existe aborta. Com um nome errado, ou uma opcao fora
    # do lugar (`--ancoras` depois do arquivo, 17/10/2026), nenhuma sabotagem
    # rodava e a saida terminava em "recompilado limpo: sim".
    desconhecidos = quais - set(s['id'] for s in mod.SABOTAGENS)
    if desconhecidos:
        sys.exit('id(s) que nao existem em %s: %s' % (sys.argv[1], ', '.join(sorted(desconhecidos))))

    # tudo conferido ANTES de sabotar qualquer coisa
    for s in sabs:
        p = os.path.join(RAIZ, s['arquivo'])
        n = open(p, encoding='utf-8').read().count(s['de'])
        if n != 1:
            sys.exit('%s: a ancora aparece %d vez(es) em %s' % (s['id'], n, s['arquivo']))

    ruim = 0
    for s in sabs:
        p = os.path.join(RAIZ, s['arquivo'])
        antes = sha(p)
        original = open(p, 'rb').read()
        t = original.decode('utf-8')
        # A conferencia la em cima le em modo texto, que troca CRLF por LF; aqui o
        # arquivo vem em bytes. Com ancora de duas linhas num arquivo CRLF a
        # troca nao achava nada, o arquivo ia para o build SEM sabotagem e o
        # veredito saia "PASSOU VERDE" (08/10/2026, gl_true_type.c). A troca e
        # feita em LF e o CRLF volta depois; e se nada mudou, para aqui.
        crlf = '\r\n' in t
        if crlf:
            t = t.replace('\r\n', '\n')
        sabotado = t.replace(s['de'], s['para'])
        if sabotado == t:
            sys.exit('%s: a troca nao mudou nada em %s' % (s['id'], s['arquivo']))
        if crlf:
            sabotado = sabotado.replace('\n', '\r\n')
        try:
            grava(p, sabotado.encode('utf-8'))
            feito, saida = constroi()
            if not feito:
                print('== %s  %s\n   NAO COMPILOU: %s' % (s['id'], s['o_que'], saida))
                ruim += 1
                continue
            ok, falhas = bateria()
        finally:
            grava(p, original)
        assert sha(p) == antes, 'restauracao falhou em ' + p
        if ok is None:
            print('== %s  %s\n   A BATERIA NAO GEROU REGISTRO' % (s['id'], s['o_que']))
            ruim += 1
            continue
        do_assunto = [f for f in falhas if f.startswith(s['espera'])]
        outros = [f for f in falhas if not f.startswith(s['espera'])]
        if do_assunto:
            veredito = 'PEGA'
        elif falhas:
            veredito = 'PEGA SO POR OUTROS CASOS'
            ruim += 1
        else:
            veredito = 'PASSOU VERDE: nenhum caso testa esta regra'
            ruim += 1
        print('== %s  %s\n   %s  (%d ok, %d falhas)' % (s['id'], s['o_que'], veredito, ok, len(falhas)))
        for f in do_assunto:
            print('     ' + f)
        for f in outros:
            print('     [outro assunto] ' + f)
        sys.stdout.flush()

    feito, saida = constroi()
    print('== recompilado limpo: %s' % ('sim' if feito else 'NAO: ' + saida))
    sys.exit(1 if ruim or not feito else 0)


if __name__ == '__main__':
    main()
