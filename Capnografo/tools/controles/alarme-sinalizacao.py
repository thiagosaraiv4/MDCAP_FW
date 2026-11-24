# Controles negativos de C-M4 (revisao de 24/11/2026): cor da faixa por
# prioridade, sino da pausa e prioridade dos fisiologicos.
# Uso: python tools/controle-negativo.py tools/controles/alarme-sinalizacao.py

SABOTAGENS = [
    {'id': 'S1', 'o_que': 'a alta pinta de ambar',
     'arquivo': 'HM_BL/Application/App/app.cpp', 'espera': 'C-M4: alarme de prioridade alta',
     'de': '    lv_color_t c = (p == ALARM_PRIO_HIGH)   ? COL_ALARM\n',
     'para': '    lv_color_t c = (p == ALARM_PRIO_HIGH)   ? COL_WARN\n'},
    {'id': 'S2', 'o_que': 'a media pinta da cor da baixa',
     'arquivo': 'HM_BL/Application/App/app.cpp', 'espera': 'C-M4: alarme de prioridade media',
     'de': '                 : (p == ALARM_PRIO_MEDIUM) ? COL_WARN\n',
     'para': '                 : (p == ALARM_PRIO_MEDIUM) ? COL_ACCENT_2\n'},
    {'id': 'S3', 'o_que': 'a baixa pinta de ambar',
     'arquivo': 'HM_BL/Application/App/app.cpp', 'espera': 'C-M4: alarme de prioridade baixa',
     'de': '                                            : COL_ACCENT_2;\n',
     'para': '                                            : COL_WARN;\n'},
    {'id': 'S4', 'o_que': 'o sino nao muda com a pausa',
     'arquivo': 'HM_BL/Application/App/app.cpp', 'espera': 'C-M4: com a pausa armada',
     'de': 'alarmsAudioPaused() ? ICON_BLOCK : ICON_BELL',
     'para': 'false ? ICON_BLOCK : ICON_BELL'},
    {'id': 'S5', 'o_que': 'a FiO2 rebaixada para media',
     'arquivo': 'HM_BL/Application/App/alarms.c', 'espera': 'C-M4: FiO2 abaixo do minimo',
     'de': '    { FiO2,  ALARM_PRIO_HIGH,   STR_AL_FIO2_LOW',
     'para': '    { FiO2,  ALARM_PRIO_MEDIUM, STR_AL_FIO2_LOW'},
    {'id': 'S6', 'o_que': 'o VO2 rebaixado para baixa',
     'arquivo': 'HM_BL/Application/App/alarms.c', 'espera': 'C-M4: VO2 abaixo do minimo',
     'de': '    { VO2,   ALARM_PRIO_MEDIUM, STR_AL_VO2_LOW',
     'para': '    { VO2,   ALARM_PRIO_LOW,    STR_AL_VO2_LOW'},
]
