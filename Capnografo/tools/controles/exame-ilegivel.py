# Controles negativos de B-1 e B-2 (revisao de 24/11/2026): o exame com
# cabecalho ilegivel aparece na lista com o motivo, so se apaga, e o mais novo
# danificado conta como interrupcao.
# Uso: python tools/controle-negativo.py tools/controles/exame-ilegivel.py
STO = 'HM_BL/Application/App/examStore.c'
FLO = 'HM_BL/Application/App/examFlow.c'
LIS = 'HM_BL/Application/App/gui/examList.c'

SABOTAGENS = [
    {'id': 'I1', 'o_que': 'o exame ilegivel volta a ser pulado pela lista',
     'arquivo': STO, 'espera': 'B-2: o exame de cabecalho ilegivel aparece na lista',
     'de': '        if(!readHeader(ids[i], &h)) {\n',
     'para': '        if(!readHeader(ids[i], &h)) { continue;\n'},
    {'id': 'I2', 'o_que': 'o mais novo danificado volta a nao avisar interrupcao',
     'arquivo': FLO, 'espera': 'B-1: e a tela inicial avisa a interrupcao',
     'de': '    if(info[0].unreadable == EXAM_UNREADABLE_DAMAGED) {\n',
     'para': '    if(false) {\n'},
    {'id': 'I3', 'o_que': 'o exame de versao mais nova passa a contar como interrupcao',
     'arquivo': FLO, 'espera': 'B-2: o exame de versao mais nova aparece na lista como tal',
     'de': '    if(info[0].unreadable == EXAM_UNREADABLE_DAMAGED) {\n',
     'para': '    if(info[0].unreadable != 0u) {\n'},
    {'id': 'I4', 'o_que': 'todo ilegivel sai como danificado, sem distinguir a versao mais nova',
     'arquivo': STO, 'espera': 'B-2: o exame de versao mais nova aparece na lista como tal',
     'de': '            return (uint8_t)EXAM_UNREADABLE_NEWER;\n',
     'para': '            return (uint8_t)EXAM_UNREADABLE_DAMAGED;\n'},
    {'id': 'I5', 'o_que': 'abrir e exportar ficam disponiveis no exame ilegivel',
     'arquivo': LIS, 'espera': 'B-2: na tela de exames, a linha diz',
     'de': '    bool abre = on && rows[selected].unreadable == 0u;\n',
     'para': '    bool abre = on;\n'},
    {'id': 'I6', 'o_que': 'o legivel deixa de zerar a marca e herda a da listagem anterior',
     'arquivo': STO, 'espera': 'B-2: o exame legivel listado no lugar de um ilegivel',
     'de': '        out[k].unreadable       = 0u;\n',
     'para': ''},
]
