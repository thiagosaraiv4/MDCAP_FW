# Controles negativos do R-4 (relogio do exame, decisao D-4).
# Uso: python tools/controle-negativo.py tools/controles/r4.py
FLOW = 'HM_BL/Application/App/examFlow.c'
CAL = 'HM_BL/Application/App/gui/calorimeter.c'

SABOTAGENS = [
    {'id': 'S1', 'o_que': 'o exame ignora o delta e anda 500 ms por chamada',
     'arquivo': FLOW, 'espera': 'R-4:',
     'de': '    calorimeterModelTick(deltaMs);\n    examFlowTick(deltaMs);',
     'para': '    calorimeterModelTick(deltaMs);\n    examFlowTick(500u);'},
    {'id': 'S2', 'o_que': 'depois de um atraso, sobra intervalo no acumulador (rajada)',
     'arquivo': FLOW, 'espera': 'R-4:',
     'de': '    sinceSampleMs %= intervalMs;',
     'para': '    sinceSampleMs -= intervalMs;'},
    {'id': 'S3', 'o_que': 'sem o teto de 24 h',
     'arquivo': FLOW, 'espera': 'R-4:',
     'de': '    if(dtMs >= EXAM_MAX_DURATION_MS - elapsedMs) {',
     'para': '    if(0) {'},
    {'id': 'S4', 'o_que': 'a energia soma 500 ms por chamada, e nao o tempo real',
     'arquivo': CAL, 'espera': 'R-4:',
     'de': '((double)dtMs / 1000.0) / 86400.0;',
     'para': '(CAL_TASK_MS / 1000.0) / 86400.0;'},
    {'id': 'S5', 'o_que': 'a janela de 5 min recebe uma leitura a cada chamada',
     'arquivo': CAL, 'espera': 'R-4:',
     'de': '        if(varAccMs >= CAL_TASK_MS) {',
     'para': '        if(1) {'},
]
