# Controles negativos de R16-18 (decisao D-12), 16/10/2026: "Retomar" um exame
# encerrado abre a monitoracao no exame encerrado, sem religar alarmes nem
# plausibilidade e sem apagar o aviso do teto.
# Uso: python tools/controle-negativo.py tools/controles/retomar.py
FLO = 'HM_BL/Application/App/examFlow.c'

SABOTAGENS = [
    {'id': 'T1', 'o_que': 'retomar volta a levar o exame encerrado a READY',
     'arquivo': FLO, 'espera': 'R16-18:',
     'de': '    if(state != EXAM_RECORDING && state != EXAM_FINISHED) state = EXAM_READY;',
     'para': '    if(state != EXAM_RECORDING) state = EXAM_READY;'},
    {'id': 'T2', 'o_que': 'retomar apaga o aviso do teto de 24 h',
     'arquivo': FLO, 'espera': 'D-12:',
     'de': '    if(state != EXAM_RECORDING && state != EXAM_FINISHED) state = EXAM_READY;\n'
           '    loadCalorimeterScreen();',
     'para': '    if(state != EXAM_RECORDING && state != EXAM_FINISHED) state = EXAM_READY;\n'
             '    autoFinished = false;\n'
             '    loadCalorimeterScreen();'},
]
