# Controles negativos de R16-03 com a decisao D-10 (16/10/2026): depois do
# teto de 24 h o paciente segue ligado, e com ele os alarmes fisiologicos, a
# plausibilidade, o cabecalho e o paciente do simulador. O encerramento pelo
# operador continua inibindo (D-1).
# Uso: python tools/controle-negativo.py tools/controles/d10.py
ALA = 'HM_BL/Application/App/alarms.c'
FLO = 'HM_BL/Application/App/examFlow.c'
CAL = 'HM_BL/Application/App/gui/calorimeter.c'
SIM = 'Simulador/sim_stubs.cpp'

SABOTAGENS = [
    {'id': 'D1', 'o_que': 'os alarmes fisiologicos voltam a valer so com o exame ao vivo',
     'arquivo': ALA, 'espera': 'D-10:',
     'de': '    return examFlowPatientConnected();\n}',
     'para': '    return examFlowContext() == EXAM_CTX_LIVE;\n}'},
    {'id': 'D2', 'o_que': 'o paciente ligado esquece o encerrado pelo teto',
     'arquivo': FLO, 'espera': 'D-10:',
     'de': '    return examFlowContext() == EXAM_CTX_LIVE || examFlowAutoFinished();',
     'para': '    return examFlowContext() == EXAM_CTX_LIVE;'},
    {'id': 'D3', 'o_que': 'qualquer exame finalizado conta como paciente ligado (contra a D-1)',
     'arquivo': FLO, 'espera': 'D-10:',
     'de': '    return examFlowContext() == EXAM_CTX_LIVE || examFlowAutoFinished();',
     'para': '    return examFlowContext() == EXAM_CTX_LIVE || examFlowState() == EXAM_FINISHED;'},
    {'id': 'D4', 'o_que': 'a plausibilidade volta a valer so com o exame ao vivo',
     'arquivo': CAL, 'espera': 'D-10:',
     'de': '        const bool aoVivo = examFlowPatientConnected();   /* R-2, D-10 */',
     'para': '        const bool aoVivo = (examFlowContext() == EXAM_CTX_LIVE);'},
    {'id': 'D5', 'o_que': 'o cabecalho volta a dizer "Sem comunicacao" so com o exame ao vivo',
     'arquivo': CAL, 'espera': 'D-10:',
     'de': '    if(examFlowPatientConnected() && !sensorsLinkUp()) {',
     'para': '    if(examFlowContext() == EXAM_CTX_LIVE && !sensorsLinkUp()) {'},
    {'id': 'D6', 'o_que': 'o simulador volta a entregar o ar depois do teto',
     'arquivo': SIM, 'espera': 'D-10:',
     'de': '    return examFlowPatientConnected();\n}',
     'para': '    return examFlowContext() == EXAM_CTX_LIVE;\n}'},
]
