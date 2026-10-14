# Controles negativos da contagem de exames no singular (14/10/2026).
# Uso: python tools/controle-negativo.py tools/controles/plural.py
#
# SEM SABOTAGEM: o cartao "Exames" da tela inicial voltar ao plural fixo. A
# bateria nunca confere esse cartao com exatamente um exame no arquivo, entao
# a sabotagem passaria verde; o caso dele so cobra que use txtExams().
APP = 'HM_BL/Application/App/'

SABOTAGENS = [
    {'id': 'S1', 'o_que': 'a regra volta a ser sempre plural',
     'arquivo': APP + 'i18n.c', 'espera': 'plural:',
     'de': '    return TXT(n == 1u ? STR_EXAM_SHORT_ONE : STR_EXAMS_SHORT);',
     'para': '    return TXT(STR_EXAMS_SHORT);'},
    {'id': 'S2', 'o_que': 'a busca de paciente volta ao plural fixo',
     'arquivo': APP + 'gui/calPatients.c', 'espera': 'plural:',
     'de': '                    (unsigned)e->exams, txtExams(e->exams),',
     'para': '                    (unsigned)e->exams, TXT(STR_EXAMS_SHORT),'},
    {'id': 'S3', 'o_que': 'o singular em espanhol sai no plural',
     'arquivo': APP + 'i18n.c', 'espera': 'plural:',
     'de': '    [STR_EXAM_SHORT_ONE] = {"exame", "exam", "examen"},',
     'para': '    [STR_EXAM_SHORT_ONE] = {"exame", "exam", "exámenes"},'},
    {'id': 'S4', 'o_que': 'zero exames tambem sai no singular',
     'arquivo': APP + 'i18n.c', 'espera': 'plural:',
     'de': '    return TXT(n == 1u ? STR_EXAM_SHORT_ONE : STR_EXAMS_SHORT);',
     'para': '    return TXT(n <= 1u ? STR_EXAM_SHORT_ONE : STR_EXAMS_SHORT);'},
]
