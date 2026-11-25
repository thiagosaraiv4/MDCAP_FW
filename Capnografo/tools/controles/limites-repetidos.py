# Controle negativo de B-7 (revisao de 24/11/2026): o bloco de limites com
# variavel repetida e recusado.
# Uso: python tools/controle-negativo.py tools/controles/limites-repetidos.py
AS = 'HM_BL/Application/App/alarmStore.c'

SABOTAGENS = [
    {'id': 'W1', 'o_que': 'o bloco com variavel repetida volta a ser aceito',
     'arquivo': AS, 'espera': 'B-7: bloco de limites com variavel repetida',
     'de': '            if(r->e[j].var == r->e[i].var) return false;\n',
     'para': '            if(false) return false;\n'},
]
