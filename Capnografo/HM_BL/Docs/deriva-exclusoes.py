"""Correcao: o colapso tem de contar a SUBARVORE, nao o diretorio imediato.

Na versao anterior, "Application/Library" tinha zero fontes proprias (so o
lv_conf.h) e caiu na regra "todos os arquivos estao fora" por 0 == 0 --
engolindo os 397 objetos do lvgl/src que estao abaixo dela. Teria falhado
alto no link, mas e o tipo de conta que sai plausivel.
"""
import io
import os
from collections import defaultdict

H = 'C:/dev/Capnografo/Capnografo/HM_BL'
A = H + '/Application'
EXT = ('.c', '.cpp', '.s', '.S')

# Ate 04/09/2026 a aplicacao ficava em ../Aplicacao, e o `$(subst ../,up/)` do
# Makefile punha os objetos dela em build/up/Aplicacao/... -- era preciso
# renomear para bater com o Application/ do CDT. Agora ela e Application/ aqui
# dentro, sem `../` no caminho, e os dois lados ja nascem iguais.
compilados = set()
for r, _, fs in os.walk(H + '/build'):
    for f in fs:
        if f.endswith('.o'):
            rel = os.path.relpath(os.path.join(r, f), H + '/build').replace(os.sep, '/')[:-2]
            compilados.add(rel)


def anda(base, prefixo):
    out = []
    for r, _, fs in os.walk(base):
        if '/build' in r.replace(os.sep, '/'):
            continue
        for f in fs:
            if f.endswith(EXT):
                out.append(prefixo + '/' +
                           os.path.relpath(os.path.join(r, f), base).replace(os.sep, '/'))
    return out


todos = []
for sub in ('Core', 'Drivers', 'Middlewares'):
    todos += anda(H + '/' + sub, sub)
todos += anda(A, 'Application')

fora = set(k for k in todos if k.rsplit('.', 1)[0] not in compilados)
print('existentes %d | compilados %d | fora %d' % (len(todos), len(compilados), len(fora)))

# conta por SUBARVORE
tot = defaultdict(int)
exc = defaultdict(int)
for k in todos:
    partes = k.split('/')
    for i in range(1, len(partes)):
        d = '/'.join(partes[:i])
        tot[d] += 1
        if k in fora:
            exc[d] += 1

# pasta "toda fora" = tem fonte na subarvore E todas estao fora
cand = sorted(d for d in tot if tot[d] > 0 and tot[d] == exc[d])
enxuto = [d for d in cand if not any(d != o and d.startswith(o + '/') for o in cand)]
soltos = sorted(k for k in fora if not any(k.startswith(d + '/') for d in enxuto))

print()
print('=== PASTAS (%d) ===' % len(enxuto))
for d in enxuto:
    print('   %-46s %d fontes' % (d, tot[d]))
print()
print('=== ARQUIVOS soltos (%d) ===' % len(soltos))
for k in soltos:
    print('   ' + k)

# conferencia: excluidos por pasta + soltos tem de dar exatamente 'fora'
cob = sum(tot[d] for d in enxuto) + len(soltos)
print()
print('cobertura: %d de %d %s' % (cob, len(fora), 'OK' if cob == len(fora) else '*** FALTA ***'))

io.open(os.path.dirname(os.path.abspath(__file__)) + '/exclusoes.txt',
        'w', encoding='utf-8').write('\n'.join(enxuto + soltos))
