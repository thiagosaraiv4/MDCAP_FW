# Controles negativos das correcoes da auditoria de alarmes e armazenamento (agente D, 17/11/2026).
# Uso: python tools/controle-negativo.py tools/controles/alarmes-armazenamento.py
#
# O QUE NAO TEM CONTROLE AQUI: o id que se repete ENTRE reinicios do simulador
# (a correcao so vale dentro de uma execucao; o contrato em examStore.h pede o
# contador gravado ao backend do produto).
FLUXO = 'HM_BL/Application/App/examFlow.c'
ALARMES = 'HM_BL/Application/App/alarms.c'
SIMSTORE = 'Simulador/examStore_sim.cpp'

SABOTAGENS = [
    {'id': 'K1', 'o_que': 'a falha de gravacao volta a ficar acesa depois do exame descartado',
     'arquivo': FLUXO, 'espera': 'D1: exame descartado leva junto',
     'de': '    alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);\n    /* E A HISTORIA DA MONITORACAO',
     'para': '    /* E A HISTORIA DA MONITORACAO'},
    {'id': 'K2', 'o_que': 'a rajada da alta continua de onde a prioridade de antes parou',
     'arquivo': ALARMES, 'espera': 'D5: alta que sobe de uma baixa',
     # com o fim do comentario na ancora: o par toneAccMs/tonePulse aparece duas vezes em alarms.c
     'de': '     * SUBIDA rearma o audio pausado (acima). */\n    if(best != topPrio) {\n        if(toneOn) { audioPulseOff(); toneOn = false; }\n        toneAccMs = 0;\n        tonePulse = 0;\n',
     'para': '     * SUBIDA rearma o audio pausado (acima). */\n    if(best != topPrio) {\n        if(toneOn) { audioPulseOff(); toneOn = false; }\n'},
    {'id': 'K4', 'o_que': 'a queda de prioridade volta a nao reiniciar a rajada (achado A-M1 da revisao de 18/11)',
     'arquivo': ALARMES, 'espera': 'A-M1: alta apagada no meio da rajada',
     'de': '    if(best != topPrio) {\n',
     'para': '    if(best > topPrio) {\n'},
    # Revisao de 24/11/2026, D-04: o "fica ate a proxima gravacao" do RS-ALM-10.
    {'id': 'K5', 'o_que': 'a primeira amostra gravada apaga a falha de gravacao (o buraco fica sem aviso)',
     'arquivo': FLUXO, 'espera': 'RS-ALM-10: a falha de gravacao fica acesa',
     'de': '    examDailyAdd(&s);\n',
     'para': '    alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);\n    examDailyAdd(&s);\n'},
    {'id': 'K6', 'o_que': 'a gravacao seguinte nao apaga mais a falha de gravacao',
     'arquivo': FLUXO, 'espera': 'RS-ALM-10: a gravacao seguinte apaga',
     'de': '     * forgetPreviousExam(), quando o exame sai de cena (achado D1, 17/11). */\n    alarmsSetCondition(ALARM_TECH_STORAGE_FAIL, false);\n',
     'para': '     * forgetPreviousExam(), quando o exame sai de cena (achado D1, 17/11). */\n'},
    {'id': 'K3', 'o_que': 'o exame novo volta a receber o id do descartado',
     'arquivo': SIMSTORE, 'espera': 'D6: o exame seguinte nao recebe',
     'de': '    uint32_t maxId = s_maiorIdCriado;\n',
     'para': '    uint32_t maxId = 0;\n'},
]
