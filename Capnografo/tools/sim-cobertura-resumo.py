#!/usr/bin/env python3
# Resume a cobertura (gcov) dos arquivos de uma pasta, a partir dos .gcno/.gcda
# da pasta corrente. Chamado pelo sim-cobertura.sh; pode rodar sozinho:
#
#     cd Simulador/build/cobertura/debug
#     python ../../../../tools/sim-cobertura-resumo.py <pasta App>
#
# Usa o gcov da MESMA toolchain que compilou (o do Qt, mingw1310): gcov de outra
# versao recusa o .gcno com "version mismatch" ou, pior, le errado.
import os, re, subprocess, sys
from collections import OrderedDict

alvo = os.path.normcase(os.path.abspath(sys.argv[1]))
gcov = r'C:\Qt\Tools\mingw1310_64\bin\gcov.exe'
gcnos = sorted(f for f in os.listdir('.') if f.endswith('.gcno'))
if not gcnos:
    sys.exit('nenhum .gcno aqui: rodou de dentro de Simulador/build/cobertura/debug?')
sem_gcda = [f for f in gcnos if not os.path.exists(f[:-5] + '.gcda')]

res = OrderedDict()
for g in gcnos:
    out = subprocess.run([gcov, '-b', '-n', '-o', '.', g], capture_output=True, text=True, errors='replace').stdout
    for bloco in out.split('\n\n'):
        m = re.search(r"File '([^']+)'", bloco)
        if not m:
            continue
        # O gcov da o caminho relativo a pasta onde o compilador rodou, que e a
        # do Makefile (o pai de debug/), e nao a pasta corrente.
        caminho = os.path.normcase(os.path.abspath(os.path.join(os.path.dirname(os.getcwd()), m.group(1))))
        if not caminho.startswith(alvo) or not caminho.endswith(('.c', '.cpp')):
            continue
        def pega(rot):
            r = re.search(rot + r':([\d.]+)% of (\d+)', bloco)
            return (float(r.group(1)), int(r.group(2))) if r else (0.0, 0)
        l, b, t = pega('Lines executed'), pega('Branches executed'), pega('Taken at least once')
        res[os.path.normcase(os.path.relpath(caminho, alvo))] = (l, t)

fontes = []
for d, _, fs in os.walk(alvo):
    for f in fs:
        if f.endswith(('.c', '.cpp')):
            fontes.append(os.path.relpath(os.path.join(d, f), alvo))
fora = sorted(set(os.path.normcase(f) for f in fontes) - set(res))

tl = te = tb = tbt = 0
print('%-34s %16s %22s' % ('arquivo', 'linhas', 'desvios tomados'))
for arq, ((lp, ln), (bp, bn)) in sorted(res.items(), key=lambda kv: kv[1][0][0]):
    le, be = round(lp * ln / 100), round(bp * bn / 100)
    tl += ln; te += le; tb += bn; tbt += be
    print('%-34s %5.1f%% %4d/%-5d %5.1f%% %5d/%-5d' % (arq, lp, le, ln, bp, be, bn))
print('%-34s %5.1f%% %4d/%-5d %5.1f%% %5d/%-5d' % ('TOTAL', 100.0 * te / max(tl, 1), te, tl, 100.0 * tbt / max(tb, 1), tbt, tb))
print()
print('fora do simulador (sem medida): ' + (', '.join(fora) if fora else 'nenhum'))
if sem_gcda:
    print('AVISO: %d objetos sem .gcda (o exe nao saiu normalmente, ou o codigo nao rodou): %s'
          % (len(sem_gcda), ', '.join(sem_gcda[:10])))
