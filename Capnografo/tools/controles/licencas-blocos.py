# Controles negativos do texto das licencas em blocos (13/11/2026).
# Uso: python tools/controle-negativo.py tools/controles/licencas-blocos.py
#
# O QUE NAO TEM CONTROLE: o vao de uma linha entre os blocos (e aparencia; quem
# confere e a comparacao das capturas 21-licencas e 33-licencas-fim).
LIC = 'HM_BL/Application/App/gui/calLicenses.c'

SABOTAGENS = [
    {'id': 'B1', 'o_que': 'o texto volta a ser um rotulo so (o bloco nunca fecha)',
     'arquivo': LIC, 'espera': 'licencas: o texto e dividido em blocos',
     'de': '#define LIC_LINHAS 30',
     'para': '#define LIC_LINHAS 100000'},
    {'id': 'B2', 'o_que': 'o corte do bloco perde o primeiro caractere do bloco seguinte',
     'arquivo': LIC, 'espera': 'RS-IHM-10: os blocos das licencas, juntados',
     'de': '            p += 2;\n            ini = p;',
     'para': '            p += 3;\n            ini = p;'},
]
