"""Confere que a build gerenciada e o Makefile compilam AS MESMAS fontes.

Por que existe. As duas listas sao construidas por caminhos diferentes: o
Makefile varre com rwildcard e filtra na mao; o CDT varre o diretorio e exclui
pelo atributo `excluding` das <sourceEntries>, que e uma FOTOGRAFIA tirada em
02/09/2026. Hoje batem: 584 objetos de cada lado, zero diferenca. Amanha um
upgrade do LVGL pode acrescentar um .cpp que so um dos dois lados pegue -- e
esse defeito nao aparece em build nenhuma, porque os dois compilam limpos: um
so tem codigo a mais.

O LVGL ja traz 68 arquivos .cpp que o Makefile nao compila e o CDT exclui um a
um. E o filtro de FT5xx6 no Makefile so se aplica a lista .c; a lista .cpp de
Devices nao tem filtro. Hoje nao ha FT5xx6*.cpp. Amanha pode haver.

Uso:
    python Docs/confere-fontes.py            compara build/ com Debug/
    python Docs/confere-fontes.py Sem-GPU    compara build/ com Sem-GPU/

Sai com codigo 1 se divergirem, para poder entrar num gancho de CI.
Precisa dos DOIS builds ja feitos.
"""
import os
import sys

H = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CFG = sys.argv[1] if len(sys.argv) > 1 else 'Debug'


def objetos(raiz, normaliza):
    """Conjunto de objetos compilados, em nome comparavel entre os dois builds."""
    achados = set()
    if not os.path.isdir(raiz):
        return None
    for r, _, fs in os.walk(raiz):
        for f in fs:
            if f.endswith('.o'):
                rel = os.path.relpath(os.path.join(r, f), raiz).replace(os.sep, '/')
                achados.add(normaliza(rel[:-2]))
    return achados


# O Makefile poe a aplicacao em up/Aplicacao/...; o CDT, em Application/...
mk = objetos(os.path.join(H, 'build'),
             lambda k: 'App/' + k[len('up/Aplicacao/'):] if k.startswith('up/Aplicacao/')
             else k)
cdt = objetos(os.path.join(H, CFG),
              lambda k: 'App/' + k[len('Application/'):] if k.startswith('Application/')
              else k)

if mk is None:
    sys.exit('build/ nao existe. Rode o Makefile antes.')
if cdt is None:
    sys.exit('%s/ nao existe. Compile essa configuracao antes.' % CFG)

so_mk = sorted(mk - cdt)
so_cdt = sorted(cdt - mk)

print('Makefile   build/   %d objetos' % len(mk))
print('gerenciada %-8s %d objetos' % (CFG + '/', len(cdt)))
print()

if not so_mk and not so_cdt:
    print('OK: os dois builds compilam exatamente as mesmas fontes.')
    sys.exit(0)

if so_mk:
    print('So o Makefile compila (%d):' % len(so_mk))
    for k in so_mk:
        print('   ' + k)
if so_cdt:
    print('So a build gerenciada compila (%d):' % len(so_cdt))
    for k in so_cdt:
        print('   ' + k)
print()
print('DIVERGIRAM. Se a fonte e nova, acrescente-a aos dois lados, ou exclua')
print('nos dois: no Makefile e no atributo excluding das <sourceEntries> do')
print('.cproject. Docs/deriva-exclusoes.py recalcula a lista de exclusoes a')
print('partir do build do Makefile.')
sys.exit(1)
