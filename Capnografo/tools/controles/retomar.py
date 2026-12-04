# Controles negativos de R16-18 (decisao D-12), 16/10/2026: "Retomar" um exame
# encerrado abre a monitoracao no exame encerrado, sem religar alarmes nem
# plausibilidade e sem apagar o aviso do teto.
# Uso: python tools/controle-negativo.py tools/controles/retomar.py
FLO = 'HM_BL/Application/App/examFlow.c'

SABOTAGENS = [
    {'id': 'T1', 'o_que': 'retomar volta a levar o exame encerrado a READY',
     'arquivo': FLO, 'espera': 'R16-18:',
     # PEN-169 (03/12/2026): a guarda virou a tabela trocaEstadoDe[]; ancora refeita.
     'de': '    [ENTRA_MONITORACAO] = ORIGEM(EXAM_IDLE) | ORIGEM(EXAM_SETUP) | ORIGEM(EXAM_CALIBRATING) | ORIGEM(EXAM_READY),',
     'para': '    [ENTRA_MONITORACAO] = ORIGEM(EXAM_IDLE) | ORIGEM(EXAM_SETUP) | ORIGEM(EXAM_CALIBRATING) | ORIGEM(EXAM_READY) | ORIGEM(EXAM_FINISHED),'},
    {'id': 'T2', 'o_que': 'retomar apaga o aviso do teto de 24 h',
     'arquivo': FLO, 'espera': 'D-12:',
     'de': '    if(entradaTrocaEstado(ENTRA_MONITORACAO)) state = EXAM_READY;\n'
           '    loadCalorimeterScreen();',
     'para': '    if(entradaTrocaEstado(ENTRA_MONITORACAO)) state = EXAM_READY;\n'
             '    autoFinished = false;\n'
             '    loadCalorimeterScreen();'},
]
