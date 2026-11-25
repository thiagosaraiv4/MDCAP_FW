# Controle negativo de B-3 (revisao de 24/11/2026): a recuperacao pelo
# tamanho do arquivo so vale para o exame ABERTO.
# Uso: python tools/controle-negativo.py tools/controles/recupera-tamanho.py
ST = 'HM_BL/Application/App/examStore.c'

SABOTAGENS = [
    {'id': 'T1', 'o_que': 'o exame encerrado tambem se recupera pelo tamanho',
     'arquivo': ST, 'espera': 'B-3: o exame encerrado mantem a contagem',
     'de': '       (h->formatVersion & EXAM_VERSION_OPEN) != 0u) {\n',
     'para': '       true) {\n'},
    {'id': 'T2', 'o_que': 'nenhum exame se recupera pelo tamanho (o vizinho: o aberto precisa)',
     'arquivo': ST, 'espera': 'antes do primeiro flush, a contagem vem do tamanho',
     'de': '       (h->formatVersion & EXAM_VERSION_OPEN) != 0u) {\n',
     'para': '       false) {\n'},
]
