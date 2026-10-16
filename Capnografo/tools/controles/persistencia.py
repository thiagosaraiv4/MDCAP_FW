# Controles negativos da persistencia de ajustes (RS-ARM-05) e de limites de
# alarme (RS-ALM-11). Uso: python tools/controle-negativo.py tools/controles/persistencia.py
#
# SEM SABOTAGEM: o caso do bloco de ajustes CORTADO. Um bloco pela metade tem o
# CRC zerado, e a conferencia do CRC o recusa antes de a do tamanho ser
# necessaria; tirar so a do tamanho nao muda nada. O caso fica como propriedade.
AJ = 'HM_BL/Application/App/settingsStore.c'
LIM = 'HM_BL/Application/App/alarmStore.c'
ARR = 'HM_BL/Application/App/gui/splash.c'

SABOTAGENS = [
    {'id': 'S1', 'o_que': 'os ajustes sao lidos sem conferir o CRC',
     'arquivo': AJ, 'espera': 'RS-ARM-05:',
     'de': '    if(r->crc     != recordCrc(r))        return false;\n',
     'para': ''},
    # As ancoras de S2 e S3 mudaram em 16/10/2026: os dois ramos passaram a
    # avisar o alarme de gravacao (R16-13). A sabotagem e a mesma.
    {'id': 'S2', 'o_que': 'os ajustes sao gravados de novo mesmo sem mudanca',
     'arquivo': AJ, 'espera': 'RS-ARM-05:',
     'de': '    if(haveLast && lastSaved.crc == r.crc) {\n'
           '        alarmsReportConfigSave(ALARM_CFG_SETTINGS, false);\n'
           '        return false;\n'
           '    }\n',
     'para': ''},
    {'id': 'S3', 'o_que': 'gravacao de ajustes que falha e dada como feita',
     'arquivo': AJ, 'espera': 'RS-ARM-05:',
     'de': '    if(!be->save(&r, sizeof(r))) {\n'
           '        alarmsReportConfigSave(ALARM_CFG_SETTINGS, true);\n'
           '        return false;\n'
           '    }\n',
     'para': '    (void)be->save(&r, sizeof(r));\n'},
    {'id': 'S4', 'o_que': 'o arranque nao restaura os ajustes gravados',
     'arquivo': ARR, 'espera': 'RS-ARM-05:',
     'de': '    settingsStoreLoad();\n\n    /* Limites de alarme.',
     'para': '\n    /* Limites de alarme.'},
    {'id': 'S5', 'o_que': 'os limites sao lidos sem conferir o CRC',
     'arquivo': LIM, 'espera': 'RS-ALM-11:',
     'de': '    if(r.crc     != recordCrc(&r))      { lastResult = ALARM_STORE_REJECTED; return lastResult; }\n',
     'para': ''},
    {'id': 'S6', 'o_que': 'limites recusados nao levantam o alarme tecnico',
     'arquivo': ARR, 'espera': 'RS-ALM-11:',
     'de': '        alarmsSetCondition(ALARM_TECH_LIMITS_LOST, true);\n',
     'para': ''},
    {'id': 'S7', 'o_que': 'aparelho novo, sem limites gravados, ja nasce com o alarme',
     'arquivo': ARR, 'espera': 'RS-ALM-11:',
     'de': '    if(alarmStoreLoad() == ALARM_STORE_REJECTED) {',
     'para': '    if(alarmStoreLoad() != ALARM_STORE_OK) {'},
]
