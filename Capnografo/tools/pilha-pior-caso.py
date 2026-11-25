#!/usr/bin/env python3
# Pior caso estatico da pilha do firmware, a partir do grafo de chamadas do GCC.
#
# COMO GERAR A ENTRADA (no Git Bash, com o arm-none-eabi no PATH; ver a memoria
# "toolchain fora do PATH"):
#
#     cd HM_BL
#     make -j8 DEMO=1 BUILD=build/pilha OPT="-Os -g3 -fcallgraph-info=su"
#     python ../tools/pilha-pior-caso.py build/pilha
#
# O -fcallgraph-info=su nao muda o codigo gerado: o .elf sai do mesmo tamanho.
# Conferir isso a cada uso (o script compara com build/HM_BL.elf se existir).
#
# O QUE O NUMERO QUER DIZER, E O QUE NAO QUER.
# - Cada funcao compilada traz o tamanho do proprio quadro (".su"). O pior caso
#   e o caminho de chamadas DIRETAS de maior soma, a partir de cada raiz.
# - Chamada por ponteiro (callback do LVGL, tabela de backend) aparece no grafo
#   como "__indirect_call" e NAO tem destino conhecido. Por isso o script da:
#     (a) o pior caminho direto a partir do main e de cada tratador de
#         interrupcao;
#     (b) o pior caminho direto a partir de cada funcao que nunca e chamada
#         diretamente (candidata a callback), porque e assim que ela entra;
#     (c) um LIMITE COMPOSTO: (a) do main + (b) maximo, vezes o numero de niveis
#         de chamada indireta empilhada que se queira admitir (parametro -n).
#   Nenhum dos tres e prova. A prova e medir no alvo (pilha pintada; K7 da
#   bancada 9) e conferir que a medida fica abaixo do limite composto.
# - Funcao sem .ci (newlib, libgcc, a NemaGFX pre-compilada) entra com custo 0 e
#   aparece na lista "sem medida": o numero real e MAIOR.
# - Recursao (ciclo no grafo direto) torna o pior caso ilimitado pela analise
#   estatica; o script lista os ciclos e corta cada um na primeira volta.
#
# Saida: texto, com codigo 0. Nao julga aprovado/reprovado: isso e do roteiro.
import os, re, sys, subprocess
from collections import defaultdict

def ler(raiz):
    tam, nome, arq = {}, {}, {}
    arestas = defaultdict(list)   # origem -> [(destino, local)]
    indiretas = defaultdict(int)
    rn = re.compile(r'node: \{ title: "([^"]+)" label: "([^"]*)"')
    re_ = re.compile(r'edge: \{ sourcename: "([^"]+)" targetname: "([^"]+)" label: "([^"]*)"')
    for d, _, fs in os.walk(raiz):
        for f in fs:
            if not f.endswith('.ci'):
                continue
            txt = open(os.path.join(d, f), encoding='utf-8', errors='replace').read()
            for t, lab in rn.findall(txt):
                m = re.search(r'\\n(\d+) bytes \(([^)]*)\)', lab)
                if m:
                    tam[t] = int(m.group(1))
                    nome[t] = lab.split('\\n')[0]
                    arq[t] = lab.split('\\n')[1] if '\\n' in lab else ''
                    q = set(m.group(2).split(','))
                    q.discard('ignoring_inline_asm')   # asm inline nao conta pilha propria
                    if q != {'static'}:
                        print('AVISO: quadro nao estatico em', t, m.group(2))
            for a, b, loc in re_.findall(txt):
                if b == '__indirect_call':
                    indiretas[a] += 1
                else:
                    arestas[a].append((b, loc))
    return tam, nome, arq, arestas, indiretas

def resolver(tam, arestas):
    # Destino sem prefixo de arquivo e o simbolo global; o titulo do no global
    # tambem e sem prefixo. Static tem "arquivo:nome" e so e chamada do proprio
    # arquivo, com o mesmo titulo. Nada a fazer alem de manter os titulos.
    return arestas

def pior(tam, arestas):
    memo, caminho, ciclos, sem = {}, {}, set(), set()
    pilha_ativa = set()
    sys.setrecursionlimit(100000)
    def visita(f):
        if f in memo:
            return memo[f]
        if f in pilha_ativa:
            ciclos.add(f)
            return 0
        pilha_ativa.add(f)
        melhor, prox = 0, None
        for g, _ in arestas.get(f, ()):
            if g not in tam and g not in arestas:
                sem.add(g)
            v = visita(g)
            if v > melhor:
                melhor, prox = v, g
        pilha_ativa.discard(f)
        memo[f] = tam.get(f, 0) + melhor
        caminho[f] = prox
        return memo[f]
    return visita, memo, caminho, ciclos, sem

def mostra(f, caminho, tam, nome, maxn=40):
    out, n = [], 0
    while f is not None and n < maxn:
        out.append('    %6d  %s' % (tam.get(f, 0), nome.get(f, f)))
        f, n = caminho.get(f), n + 1
    return '\n'.join(out)

def simbolo(elf, s):
    try:
        o = subprocess.run(['arm-none-eabi-nm', elf], capture_output=True, text=True).stdout
    except FileNotFoundError:
        return None
    m = re.search(r'^([0-9a-fA-F]+) \w ' + re.escape(s) + r'$', o, re.M)
    return int(m.group(1), 16) if m else None

def main():
    args = [a for a in sys.argv[1:] if not a.startswith('-n')]
    niveis = 2
    for a in sys.argv[1:]:
        if a.startswith('-n'):
            niveis = int(a[2:])
    raiz = args[0] if args else 'build/pilha'
    tam, nome, arq, arestas, indiretas = ler(raiz)
    if not tam:
        sys.exit('nenhum .ci em %s: compilou com -fcallgraph-info=su?' % raiz)
    visita, memo, caminho, ciclos, sem = pior(tam, arestas)

    # So o que foi ligado no binario conta: a HAL inteira e compilada, mas o
    # ligador descarta o que ninguem usa (-ffunction-sections, --gc-sections).
    elf = os.path.join(raiz, 'HM_BL.elf')
    ligados = None
    if os.path.exists(elf):
        try:
            o = subprocess.run(['arm-none-eabi-nm', elf], capture_output=True, text=True).stdout
            ligados = set(l.split()[-1] for l in o.splitlines() if re.match(r'^[0-9a-fA-F]+ [tT] ', l))
        except FileNotFoundError:
            pass
    if ligados is None:
        print('AVISO: sem arm-none-eabi-nm ou sem .elf: raizes incluem codigo nao ligado')
        no_bin = lambda t: True
    else:
        no_bin = lambda t: nome[t] in ligados or nome[t].split('(')[0].split()[-1] in ligados
    chamados = set(g for f in arestas for g, _ in arestas[f])
    isr = sorted(t for t in tam if re.search(r'(_IRQHandler|_Handler)$', nome[t])
                 and t not in chamados and no_bin(t))
    callbacks = [t for t in tam if t not in chamados and t != 'main' and t not in isr and no_bin(t)]
    print('raizes ligadas no binario: %d tratadores de interrupcao, %d candidatas a callback'
          % (len(isr), len(callbacks)))

    print('funcoes com quadro conhecido: %d; arestas diretas: %d; sitios de chamada indireta: %d em %d funcoes'
          % (len(tam), sum(len(v) for v in arestas.values()), sum(indiretas.values()), len(indiretas)))
    print('maior quadro isolado: %d B (%s)' % max((v, nome[k]) for k, v in tam.items()))
    print()

    m = visita('main')
    print('(a) main, so chamadas diretas: %d B' % m)
    print(mostra('main', caminho, tam, nome))
    print()
    pis = sorted(((visita(t), t) for t in isr), reverse=True)
    print('(a) tratadores de interrupcao, os 8 piores:')
    for v, t in pis[:8]:
        print('    %6d  %s' % (v, nome[t]))
    if pis:
        print('  caminho do pior:')
        print(mostra(pis[0][1], caminho, tam, nome))
    print()
    pcb = sorted(((visita(t), t) for t in callbacks), reverse=True)
    print('(b) nunca chamadas diretamente (entram por ponteiro), as 12 piores:')
    for v, t in pcb[:12]:
        print('    %6d  %s  [%s]' % (v, nome[t], arq[t]))
    if pcb:
        print('  caminho do pior:')
        print(mostra(pcb[0][1], caminho, tam, nome))
    print()
    cbmax = pcb[0][0] if pcb else 0
    isrmax = pis[0][0] if pis else 0
    QUADRO_EXC = 104   # quadro de excecao do M33 com contexto de ponto flutuante
    comp = m + niveis * cbmax + isrmax + QUADRO_EXC
    print('(c) limite composto, %d niveis de chamada indireta: %d + %d x %d + %d (pior ISR) + %d (quadro de excecao) = %d B'
          % (niveis, m, niveis, cbmax, isrmax, QUADRO_EXC, comp))
    print()
    print('ciclos (recursao) no grafo direto, cortados na primeira volta: %d' % len(ciclos))
    for t in sorted(ciclos, key=lambda x: nome.get(x, x))[:30]:
        print('    %s  [%s]' % (nome.get(t, t), arq.get(t, '')))
    print()
    print('chamados sem quadro conhecido (contam 0; o real e maior): %d' % len(sem))
    print('    ' + ', '.join(sorted(sem)[:60]))

    if os.path.exists(elf):
        est, fim = simbolo(elf, '_estack'), simbolo(elf, '_end')
        hp = simbolo(elf, '_Min_Heap_Size')
        if est and fim is not None:
            livre = est - fim - (hp or 0)
            print()
            print('pilha disponivel pelo .elf: _estack 0x%08x - _end 0x%08x - heap %s = %d B'
                  % (est, fim, hp, livre))
            print('folga sobre o limite composto: %d B' % (livre - comp))

if __name__ == '__main__':
    main()
