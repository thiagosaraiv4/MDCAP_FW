# Controles negativos de R16-28, R16-29, R16-30 e R16-36 (17/10/2026): o que
# vem do disco sem conferencia (cabecalho sem terminador nem sexo conhecido,
# amostra que nao e medida); o arquivo vazio quando o cabecalho nao grava; o
# teto de 255 no rasterizador; o 31/02 no cadastro; e a exportacao que falha
# levando junto o exame da tela.
# Uso: python tools/controle-negativo.py tools/controles/grupo3b2.py
STO = 'HM_BL/Application/App/examStore.c'
RES = 'HM_BL/Application/App/examResults.c'
TTF = 'HM_BL/Application/Fonts/gl_true_type.c'
TFL = 'HM_BL/Application/App/gui/testFlow.c'

SABOTAGENS = [
    # ----- R16-28 -----
    {'id': 'H1', 'o_que': 'o nome relido volta a ficar sem terminador',
     'arquivo': STO, 'espera': 'R16-28:',
     'de': "    h->patientName[EXAM_NAME_LEN - 1] = '\\0';\n",
     'para': ''},
    {'id': 'H2', 'o_que': 'sexo fora dos valores conhecidos volta a passar',
     'arquivo': STO, 'espera': 'R16-28:',
     'de': '    if(h->gender != (uint8_t)MALE && h->gender != (uint8_t)FEMALE) h->gender = (uint8_t)UNKNOW;\n',
     'para': ''},
    {'id': 'H3', 'o_que': 'amostra relida que nao e medida volta a entrar na media',
     'arquivo': RES, 'espera': 'R16-28:',
     'de': '        if(!calFactorsIsMeasurable(s.VO2) || !calFactorsIsMeasurable(s.VCO2) ||\n'
           '           !calFactorsIsMeasurable(s.REE)) { susp++; continue; }\n',
     'para': ''},
    {'id': 'H4', 'o_que': 'a curva do resultado volta a receber o REE que nao e numero',
     'arquivo': RES, 'espera': 'R16-28:',
     'de': '    if(!calFactorsIsMeasurable(s.REE)) return false;\n',
     'para': ''},
    # ----- R16-29 -----
    {'id': 'H5', 'o_que': 'o arquivo criado sem cabecalho volta a ficar no disco',
     'arquivo': STO, 'espera': 'R16-29:',
     'de': '        if(be->remove) (void)be->remove(curId);\n',
     'para': ''},
    # ----- R16-30 -----
    {'id': 'H6', 'o_que': 'a cobertura do pixel volta a passar de 255 e dar a volta no byte',
     'arquivo': TTF, 'espera': 'R16-30:',
     'de': '                if (m > 255) m = 255;\n',
     'para': ''},
    # ----- R16-36 -----
    {'id': 'H7', 'o_que': 'o dia volta a ser conferido so contra 31',
     'arquivo': TFL, 'espera': 'R16-36:',
     'de': '           d >= 1 && d <= civilDaysInMonth(y, m);',
     'para': '           d >= 1 && d <= 31;'},
    {'id': 'H8', 'o_que': 'a exportacao que falha volta a levar junto o exame da tela',
     'arquivo': RES, 'espera': 'R16-36:',
     'de': '            if(antesId != 0 && examResultsLoad(antesId))\n'
           '                examResultsSetWindow(antesStart, antesEnd);\n'
           '            return false;\n',
     'para': '            return false;\n'},
]
