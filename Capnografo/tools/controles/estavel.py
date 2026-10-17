# Controles negativos de R16-09 (decisao D-11), 16/10/2026: na tela de
# resultado, "estavel" so com pelo menos 5 min de amostras validas e CV ate
# 10 % em VO2 e VCO2; trecho mais curto nao se diz estavel nem instavel.
# Uso: python tools/controle-negativo.py tools/controles/estavel.py
RES = 'HM_BL/Application/App/gui/calResults.c'

SABOTAGENS = [
    {'id': 'E1', 'o_que': 'trecho de qualquer tamanho volta a poder ser estavel',
     'arquivo': RES, 'espera': 'R16-09:',
     'de': '        const bool curto = (uint64_t)m->samples * examResultsIntervalSec() < APP_STEADY_MIN_S;',
     'para': '        const bool curto = false;'},
    {'id': 'E2', 'o_que': 'CV de exatamente 10 % volta a ser instavel (abaixo de 10, e nao ate 10)',
     'arquivo': RES, 'espera': 'D-11:',
     'de': 'm->cvVO2 <= APP_STEADY_CV_PCT && m->cvVCO2 <= APP_STEADY_CV_PCT;',
     'para': 'm->cvVO2 < APP_STEADY_CV_PCT && m->cvVCO2 < APP_STEADY_CV_PCT;'},
    {'id': 'E3', 'o_que': 'os 5 min exatos contam como trecho curto',
     'arquivo': RES, 'espera': 'D-11:',
     'de': 'examResultsIntervalSec() < APP_STEADY_MIN_S;',
     'para': 'examResultsIntervalSec() <= APP_STEADY_MIN_S;'},
    {'id': 'E4', 'o_que': 'trecho curto volta a se dizer instavel',
     'arquivo': RES, 'espera': 'D-11:',
     'de': 'TXT(curto ? STR_STEADY_SHORT : estavel ? STR_STEADY_YES : STR_STEADY_NO));',
     'para': 'TXT(estavel ? STR_STEADY_YES : STR_STEADY_NO));'},
    {'id': 'E5', 'o_que': 'trecho curto sai na cor de aviso, e nao na neutra',
     'arquivo': RES, 'espera': 'R16-09:',
     'de': 'curto ? COL_TEXT_SEC : estavel ? COL_OK : COL_WARN, 0);',
     'para': 'estavel ? COL_OK : COL_WARN, 0);'},
]
