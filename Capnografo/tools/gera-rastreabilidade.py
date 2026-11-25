#!/usr/bin/env python3
"""
Gera as tabelas de rastreabilidade da documentacao de software.

    python tools/gera-rastreabilidade.py          # regrava os documentos
    python tools/gera-rastreabilidade.py --confere # so diz se estao em dia

Fontes (escritas a mao):
  Documentacao-SW-FW/03-REQUISITOS.md        tabelas de requisitos (| RS-... |)
  Documentacao-SW-FW/07-RISCO-DE-SOFTWARE.md secao 1, coluna "Requisito"

Geradas (nao editar a mao):
  03-REQUISITOS.md               secao 9, requisitos que sao controle de risco
  08-VERIFICACAO-E-RASTREABILIDADE.md  secoes 5 (matriz), 6 (sem caso) e 7
                                 (cadeia perigo -> requisito -> verificacao)

POR QUE EXISTE. A matriz dizia ser "gerada do DOC-SW-03", mas o gerador vivia
numa pasta temporaria de sessao: ninguem mais conseguiria gera-la de novo, e a
primeira regeneracao a mao deixaria as duas divergirem. Em 25/09/2026 o corte
dos resumos tambem deixou negrito e crase abertos em duas linhas; o corte aqui
respeita a marcacao.

Toda linha de requisito precisa de 6 colunas (ID, requisito, origem, onde,
verifica, situacao); toda linha de perigo, de 10. Linha fora disso aborta, em
vez de sair calada da tabela.
"""
import os
import re
import sys

RAIZ = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'Documentacao-SW-FW')
SRS = os.path.join(RAIZ, '03-REQUISITOS.md')
RISCO = os.path.join(RAIZ, '07-RISCO-DE-SOFTWARE.md')
VER = os.path.join(RAIZ, '08-VERIFICACAO-E-RASTREABILIDADE.md')

SEC9 = '\n---\n\n## 9. Requisitos que são controle de risco'
SEC5 = '## 5. Matriz de rastreabilidade'
SEC6 = '## 6. Requisitos sem verificação automática'
SEC7 = '## 7. Cadeia de risco: perigo → requisito → verificação'


def celulas(linha):
    return [c.strip() for c in linha.strip().split('|')[1:-1]]


def resumo(texto, n=90):
    """Encurta sem deixar **, ` ou aspas abertos."""
    texto = texto.replace('**', '')
    if len(texto) <= n:
        return texto
    corte = texto[:n - 3].rsplit(' ', 1)[0]
    for marca in ('`', '"'):
        if corte.count(marca) % 2:
            corte = corte[:corte.rfind(marca)].rstrip()
    return corte.rstrip(' ,;:(') + '…'


def le_requisitos(texto):
    reqs = []
    parte = texto.split(SEC9)[0]
    for l in parte.split('\n'):
        if l.startswith('| RS-'):
            c = celulas(l)
            if len(c) != 6:
                sys.exit('requisito com %d colunas: %s' % (len(c), l[:60]))
            reqs.append(c)
    return reqs


def le_perigos(texto):
    per = []
    for l in texto.split('\n'):
        if re.match(r'^\| P-\d\d \|', l):
            c = celulas(l)
            if len(c) != 10:
                sys.exit('perigo com %d colunas: %s' % (len(c), l[:60]))
            per.append(c)
    return per


def gera():
    srs = open(SRS, encoding='utf-8').read()
    risco = open(RISCO, encoding='utf-8').read()
    ver = open(VER, encoding='utf-8').read()
    reqs = le_requisitos(srs)
    per = le_perigos(risco)
    por_id = {r[0]: r for r in reqs}

    # 03, secao 9
    liga = {}
    for p in per:
        for rid in re.findall(r'RS-[A-Z]+-\d+', p[6]):
            if rid not in por_id:
                sys.exit('%s cita %s, que nao existe no DOC-SW-03' % (p[0], rid))
            liga.setdefault(rid, []).append(p[0])
    s9 = ['', '---', '', SEC9.split('## ')[1].join(['## ', '']), '',
          'Gerada por `tools/gera-rastreabilidade.py` a partir do DOC-SW-07 §1 (coluna',
          '"Requisito"). Um requisito aqui implementa, ou vai implementar, o controle de',
          'risco dos perigos citados (§5.2.3). A cadeia completa, perigo → requisito →',
          'verificação, está no DOC-SW-08 §7.', '',
          '| Requisito | Perigos | Situação do requisito |', '|---|---|---|']
    s9 += ['| %s | %s | %s |' % (rid, ', '.join(liga[rid]), por_id[rid][5]) for rid in sorted(liga)]
    novo_srs = srs.split(SEC9)[0].rstrip() + '\n' + '\n'.join(s9) + '\n'

    # 08, secoes 5, 6 e 7
    a = ver.find(SEC5)
    if a < 0:
        sys.exit('DOC-SW-08 sem a secao 5')
    cab = ver[a:ver.find('| Requisito | Resumo | Verificação | Situação |', a)]
    mat = ['| Requisito | Resumo | Verificação | Situação |', '|---|---|---|---|']
    mat += ['| %s | %s | %s | %s |' % (r[0], resumo(r[1]), r[4], r[5]) for r in reqs]
    # "idem" nao e verificacao: a matriz mostrava o requisito sem referencia
    # nenhuma e ele contava como verificado (revisao de 24/11/2026, D-16).
    idem = [r[0] for r in reqs if r[4].strip().lower().startswith('idem')]
    if idem:
        sys.exit('celula de verificacao com "idem" no DOC-SW-03: %s. Escreva os casos.' % ', '.join(idem))
    sem = [r for r in reqs if r[4].startswith('—') or r[4].startswith('**sem caso')]
    parc = [r for r in reqs if r[5].startswith('🟡') and r not in sem]
    s6 = ['| Requisito | Resumo | Situação |', '|---|---|---|']
    s6 += ['| %s | %s | %s |' % (r[0], resumo(r[1]), r[5]) for r in sem]
    s7 = ['| Perigo | Falha | Requisito | Situação do requisito | Situação do perigo |', '|---|---|---|---|---|']
    for p in per:
        rs = re.findall(r'RS-[A-Z]+-\d+', p[6])
        sit = '; '.join('%s: %s' % (x, por_id[x][5]) for x in rs) if rs else '—'
        s7.append('| %s | %s | %s | %s | %s |' % (p[0], resumo(p[1], 70), p[6], sit, p[7]))
    novo_ver = (ver[:a] + cab + '\n'.join(mat) + '\n\n' + SEC6 + '\n\n' +
                '%d dos %d requisitos não têm caso na bateria: os que só se verificam no '
                'alvo, os pendentes e os de persistência que a bateria não instala. Outros '
                '%d têm caso, mas o caso não verifica tudo o que o requisito diz (situação '
                '🟡 na matriz).\n\n' % (len(sem), len(reqs), len(parc)) +
                '\n'.join(s6) + '\n\n' + SEC7 + '\n\n' +
                'Gerada por `tools/gera-rastreabilidade.py` a partir do DOC-SW-07 §1 e do\n'
                'DOC-SW-03 (§5.2.3 e §7.3.3). A situação de cada requisito é a da matriz acima.\n\n' +
                '\n'.join(s7) + '\n')
    return srs, novo_srs, ver, novo_ver, len(reqs), len(sem), len(parc), len(per)


def main():
    srs, novo_srs, ver, novo_ver, nr, ns, np_, nper = gera()
    if '--confere' in sys.argv:
        ok = (srs == novo_srs and ver == novo_ver)
        print('em dia' if ok else 'DESATUALIZADO: rode sem --confere')
        sys.exit(0 if ok else 1)
    open(SRS, 'w', encoding='utf-8', newline='\n').write(novo_srs)
    open(VER, 'w', encoding='utf-8', newline='\n').write(novo_ver)
    print('%d requisitos, %d sem caso, %d parciais com caso, %d perigos' % (nr, ns, np_, nper))


if __name__ == '__main__':
    main()
