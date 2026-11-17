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
     # com o comentario do D5 na ancora: o par toneAccMs/tonePulse aparece duas vezes em alarms.c
     'de': '         * como o primeiro da nova. */\n        if(toneOn) { audioPulseOff(); toneOn = false; }\n        toneAccMs = 0;\n        tonePulse = 0;\n',
     'para': '         * como o primeiro da nova. */\n        if(toneOn) { audioPulseOff(); toneOn = false; }\n'},
    {'id': 'K3', 'o_que': 'o exame novo volta a receber o id do descartado',
     'arquivo': SIMSTORE, 'espera': 'D6: o exame seguinte nao recebe',
     'de': '    uint32_t maxId = s_maiorIdCriado;\n',
     'para': '    uint32_t maxId = 0;\n'},
]
