# Controles negativos da tela de Licencas: as tres bibliotecas que entraram em
# 14/10/2026 (String e BQ24295, LGPL; BQ27441, MIT) e a ultima linha visivel.
# Uso: python tools/controle-negativo.py tools/controles/licencas.py
LIC = 'HM_BL/Application/App/gui/calLicenses.c'

SABOTAGENS = [
    {'id': 'S1', 'o_que': 'o aviso da String perde a linha de copyright',
     'arquivo': LIC, 'espera': 'RS-IHM-10:',
     'de': '    "Copyright 2011, Paul Stoffregen, paul@pjrc.com\\n"',
     'para': ''},
    {'id': 'S2', 'o_que': 'a String passa a dizer outra versao da LGPL',
     'arquivo': LIC, 'espera': 'RS-IHM-10:',
     'de': '    "version 2.1 of the License, or (at your option) any later version.\\n"',
     'para': '    "version 3 of the License, or (at your option) any later version.\\n"'},
    {'id': 'S3', 'o_que': 'o aviso do BQ24295 perde a frase da licenca',
     'arquivo': LIC, 'espera': 'RS-IHM-10:',
     'de': '    "This project continues to be licensed under the GNU Lesser General Public\\n"',
     'para': ''},
    {'id': 'S4', 'o_que': 'o aviso da BQ27441 perde o copyright da SparkFun',
     'arquivo': LIC, 'espera': 'RS-IHM-10:',
     'de': '    "MIT License. Copyright (c) 2016 SparkFun Electronics, Inc.\\n"',
     'para': ''},
    # Desde 13/11/2026 o texto e dividido em blocos (montaBlocos); a sabotagem
    # passou para o ULTIMO bloco, que e onde fica a ultima linha.
    {'id': 'S5', 'o_que': 'o ultimo bloco do texto ganha altura fixa e o fim fica cortado',
     'arquivo': LIC, 'espera': 'RS-IHM-10:',
     'de': '    lv_label_set_text_static(lb, ini);\n}',
     'para': '    lv_label_set_text_static(lb, ini);\n    lv_obj_set_height(lb, 40);\n}'},
]
