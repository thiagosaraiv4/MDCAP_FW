# Controles negativos das correcoes de conta da auditoria de 16/11/2026 (agente C).
# Uso: python tools/controle-negativo.py tools/controles/resultado-janela.py
#
# O QUE NAO TEM CONTROLE AQUI: o RQ do grafico afastado como razao das somas
# (calCharts.c). Nao ha leitor publico do vetor do grafico para um caso; a conta
# e a mesma do computeRange, que tem casos.
ER = 'HM_BL/Application/App/examResults.c'

SABOTAGENS = [
    {'id': 'J1', 'o_que': '"melhores 1 min" a 60 s por amostra volta a ser uma amostra so',
     'arquivo': ER, 'espera': 'melhores minutos: a 60 s por amostra',
     'de': '    if(need < 2u) need = 2u;\n',
     'para': '    if(need == 0) need = 1;\n'},
    {'id': 'J2', 'o_que': 'amostra ilegivel volta a sumir da contagem',
     'arquivo': ER, 'espera': 'resultado: amostra que nao foi lida',
     'de': '        if(!sampleAt(i, &s)) { susp++; continue; }\n',
     'para': '        if(!sampleAt(i, &s)) continue;\n'},
    {'id': 'J3', 'o_que': 'no caminho rapido, a amostra ilegivel volta a ficar de fora sem contar (achado A-M2 da revisao de 18/11)',
     'arquivo': ER, 'espera': 'melhores minutos: amostra ilegivel pesa como suspeita tambem no caminho rapido',
     'de': '        if(t->st == BEST_ILEGIVEL) { susp++; continue; }\n',
     'para': '        if(t->st == BEST_ILEGIVEL) continue;\n'},
]
