# Controles negativos da trava de direcao do gesto nos graficos ampliados (14/11/2026).
# Uso: python tools/controle-negativo.py tools/controles/gesto-direcao.py
#
# O QUE NAO TEM CONTROLE AQUI: o toque real. O dedo da bateria e o mouse do
# simulador, pelo mesmo indev do LVGL; no painel do kit o Thiago ainda precisa
# conferir (ver toque-sintetico-nao-e-toque-do-windows na memoria do projeto).
CC = 'HM_BL/Application/App/gui/calCharts.c'

SABOTAGENS = [
    {'id': 'T1', 'o_que': 'sem trava: o tempo anda em qualquer gesto (o comportamento antigo)',
     'arquivo': CC, 'espera': 'gesto: o deslize vertical troca de grafico e nao anda no tempo',
     'de': '    if(gesto != GESTO_TEMPO) return;\n',
     'para': '    if(gesto == GESTO_GRAFICO && 0) return;\n'},
    {'id': 'T2', 'o_que': 'arrastando no tempo, subir o dedo faz o tileview rolar',
     'arquivo': CC, 'espera': 'gesto: o arraste horizontal anda no tempo, e subir o dedo',
     'de': '            gesto = GESTO_TEMPO;\n            lv_obj_remove_flag(tileview, LV_OBJ_FLAG_SCROLLABLE);\n',
     'para': '            gesto = GESTO_TEMPO;\n'},
    {'id': 'T3', 'o_que': 'ao soltar, o tileview nao recebe a rolagem de volta',
     'arquivo': CC, 'espera': 'gesto: depois de um arraste no tempo',
     'de': '    if(gesto == GESTO_TEMPO) lv_obj_add_flag(tileview, LV_OBJ_FLAG_SCROLLABLE);\n',
     'para': '\n'},
]
