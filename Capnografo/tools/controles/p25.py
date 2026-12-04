# Controles negativos do P-25 (as curvas do exame anterior nao aparecem em
# "Pronto"). Uso: python tools/controle-negativo.py tools/controles/p25.py
FLOW = 'HM_BL/Application/App/examFlow.c'
CAL = 'HM_BL/Application/App/gui/calorimeter.c'

SABOTAGENS = [
    {'id': 'S1', 'o_que': 'exame novo e abortar nao limpam a historia da monitoracao, como era',
     'arquivo': FLOW, 'espera': 'P-25:',
     'de': '    calorimeterRestartHistory();\n}\n\nvoid examFlowStartSetup(void)',
     'para': '}\n\nvoid examFlowStartSetup(void)'},
    {'id': 'S2', 'o_que': 'o cadastro e a calibracao voltam a por o ar no historico',
     'arquivo': CAL, 'espera': 'P-25:',
     'de': '    const bool semExame = (ctxHist == EXAM_CTX_NONE || ctxHist == EXAM_CTX_PREP);',
     'para': '    const bool semExame = (ctxHist == EXAM_CTX_NONE);'},
    {'id': 'S3', 'o_que': 'a historia zera ao ENTRAR na monitoracao (a alternativa recusada)',
     'arquivo': FLOW, 'espera': 'P-25:',
     # A guarda ganhou o FINISHED em 16/10/2026 (D-12); a sabotagem e a mesma.
     # PEN-169 (03/12/2026): a guarda virou a tabela trocaEstadoDe[]; ancora refeita.
     'de': '    if(entradaTrocaEstado(ENTRA_MONITORACAO)) state = EXAM_READY;\n    loadCalorimeterScreen();',
     'para': '    if(entradaTrocaEstado(ENTRA_MONITORACAO)) { state = EXAM_READY; calorimeterRestartHistory(); }\n    loadCalorimeterScreen();'},
    {'id': 'S4', 'o_que': 'o exame encerrado tambem para de entrar no historico',
     'arquivo': CAL, 'espera': 'P-25:',
     'de': '    const bool semExame = (ctxHist == EXAM_CTX_NONE || ctxHist == EXAM_CTX_PREP);',
     'para': '    const bool semExame = (ctxHist != EXAM_CTX_LIVE);'},
]
