# Controles negativos do P-23 (o exame encerrado pelo teto de 24 h diz por que).
# Uso: python tools/controle-negativo.py tools/controles/p23.py
CAL = 'HM_BL/Application/App/gui/calorimeter.c'
HOME = 'HM_BL/Application/App/gui/calHome.c'

SABOTAGENS = [
    {'id': 'S1', 'o_que': 'a monitoracao diz "Teste finalizado" tambem no teto, como era',
     'arquivo': CAL, 'espera': 'P-23:',
     'de': '            if(examFlowAutoFinished()) { txt = TXT(STR_AUTO_FINISHED); col = COL_WARN; }',
     'para': '            if(0) { txt = TXT(STR_AUTO_FINISHED); col = COL_WARN; }'},
    {'id': 'S2', 'o_que': 'a tela inicial nao distingue o exame encerrado pelo teto',
     'arquivo': HOME, 'espera': 'P-23:',
     'de': '        if(st == EXAM_FINISHED && examFlowAutoFinished()) {',
     'para': '        if(0) {'},
    {'id': 'S3', 'o_que': 'o aviso aparece em todo exame finalizado, e nao so no do teto',
     'arquivo': CAL, 'espera': 'P-23:',
     'de': '            if(examFlowAutoFinished()) { txt = TXT(STR_AUTO_FINISHED); col = COL_WARN; }',
     'para': '            if(1) { txt = TXT(STR_AUTO_FINISHED); col = COL_WARN; }'},
    {'id': 'S4', 'o_que': 'o aviso sai no verde de "Teste finalizado"',
     'arquivo': CAL, 'espera': 'P-23:',
     'de': '            if(examFlowAutoFinished()) { txt = TXT(STR_AUTO_FINISHED); col = COL_WARN; }',
     'para': '            if(examFlowAutoFinished()) { txt = TXT(STR_AUTO_FINISHED); col = COL_OK; }'},
    {'id': 'S5', 'o_que': 'o texto em espanhol cresce e deixa de caber na faixa',
     'arquivo': 'HM_BL/Application/App/i18n.c', 'espera': 'P-23:',
     'de': '                                "Finalizado: límite de 24 h"},',
     'para': '                                "Finalizado por haber llegado al límite de 24 horas"},'},
]
