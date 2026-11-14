# Controle negativo: abrir os graficos ampliados num grafico diferente nao
# esconde os marcadores (14/11/2026, achado da revisao independente de 13/11).
# Uso: python tools/controle-negativo.py tools/controles/marcadores-abertura.py
#
# O caso tem o vizinho junto: uma rolagem de verdade continua escondendo. Uma
# sabotagem que desligasse o esconder de vez cairia nele, e nao passaria verde.
CC = 'HM_BL/Application/App/gui/calCharts.c'

SABOTAGENS = [
    {'id': 'M1', 'o_que': 'a rolagem da abertura volta a esconder os marcadores',
     'arquivo': CC, 'espera': 'marcadores: abrir os graficos em outro grafico',
     'de': '    rolagemDaAbertura = true;\n',
     'para': '\n'},
    {'id': 'M2', 'o_que': 'o deslize de verdade deixa de esconder os marcadores',
     'arquivo': CC, 'espera': 'marcadores: abrir os graficos em outro grafico',
     'de': '    if(rolagemDaAbertura) return;\n',
     'para': '    return;\n'},
]
