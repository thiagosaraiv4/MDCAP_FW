# Controles negativos do nome longo e do "nome uma vez so por tela" (kit,
# 08/12/2026): nome de 49 letras quebrava a barra de status, o cabecalho do
# resultado e o Resumo diario em duas linhas; e o nome aparecia 3 vezes.
# Uso: python tools/controle-negativo.py tools/controles/nome-longo.py
APP = 'HM_BL/Application/App/app.cpp'
NAV = 'HM_BL/Application/App/gui/guiNav.c'
CAL = 'HM_BL/Application/App/gui/calorimeter.c'

SABOTAGENS = [
    {'id': 'L1', 'o_que': 'a regra do nome troca o grafico ao vivo pela tela do exame',
     'arquivo': APP, 'espera': 'NOME-LONGO: gravando, com outro exame na frente',
     'de': '(gravando ? graficoAoVivo : naTelaDoExame)',
     'para': '(gravando ? naTelaDoExame : graficoAoVivo)'},
    {'id': 'L2', 'o_que': 'o encurtamento perde a cauda (o "gravando" ou a data)',
     'arquivo': NAV, 'espera': 'NOME-LONGO: guiFitTail encurta o nome',
     'de': '        lv_snprintf(dst + m, cap - m, "...%s", tail);\n',
     'para': '        lv_snprintf(dst + m, cap - m, "...");\n'},
    {'id': 'L3', 'o_que': 'o corte cai no meio de uma letra acentuada',
     'arquivo': NAV, 'espera': 'NOME-LONGO: o corte cai entre letras acentuadas',
     'de': "        do { n--; } while(n > 0u && ((uint8_t)head[n] & 0xC0u) == 0x80u);\n",
     'para': "        n--;\n"},
    {'id': 'L4', 'o_que': 'a barra volta a ter altura automatica',
     'arquivo': APP, 'espera': 'NOME-LONGO: a barra tem altura de uma linha',
     'de': '    lv_obj_set_height(lb_patient_data, lv_font_get_line_height(&lv_font_tt_20));\n',
     'para': ''},
    {'id': 'L5', 'o_que': 'o Resumo diario volta a escrever o nome inteiro',
     'arquivo': CAL, 'espera': 'NOME-LONGO: o resumo diario encurta',
     'de': '    guiFitTail(linha, sizeof(linha), hmbl.patient.name[0] ? hmbl.patient.name : TXT(STR_INFO_NOT_ID),\n'
           '               resto, &lv_font_tt_16, lv_obj_get_width(lb_dPatient));\n',
     'para': '    lv_snprintf(linha, sizeof(linha), "%s%s", hmbl.patient.name[0] ? hmbl.patient.name : TXT(STR_INFO_NOT_ID), resto);\n'},
    {'id': 'L6', 'o_que': 'o cache da barra ignora a troca de tela',
     'arquivo': APP, 'espera': "NOME-LONGO: gravando, com o grafico deste exame, a barra diz so",
     'de': '&& cacheSemNome == semNome\n',
     'para': '\n'},
    {'id': 'L7', 'o_que': 'fica espaco antes das reticencias',
     'arquivo': NAV, 'espera': 'NOME-LONGO: em toda largura, a data inteira, sem espaco',
     'de': "        while(m > 0u && head[m - 1u] == ' ') m--;     /* sem espaco antes do \"...\" */\n",
     'para': ''},
]
