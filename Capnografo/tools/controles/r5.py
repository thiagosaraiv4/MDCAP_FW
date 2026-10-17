# Controles negativos do R-5 (Fase 2): protecoes numericas e o CV "sem dado".
# Uso: python tools/controle-negativo.py tools/controles/r5.py
SEN = 'HM_BL/Application/App/sensors.c'
CAL = 'HM_BL/Application/App/gui/calorimeter.c'
RES = 'HM_BL/Application/App/examResults.c'
TELA = 'HM_BL/Application/App/gui/calResults.c'
ARQ = 'HM_BL/Application/App/examStore.c'

SABOTAGENS = [
    {'id': 'S1', 'o_que': 'derive() calcula com qualquer VO2 positivo, como era (RQ infinito)',
     'arquivo': SEN, 'espera': 'R-5:',
     'de': '    if(vo2 >= DERIVE_VO2_MIN && vco2 >= 0.0f) {',
     'para': '    if(vo2 > 0.0f && vco2 >= 0.0f) {'},
    {'id': 'S2', 'o_que': 'sem consumo de oxigenio o REE continua diferente de zero',
     'arquivo': SEN, 'espera': 'R-5:',
     'de': '        hmbl.sensorData.RQ  = 0.0f;\n        hmbl.sensorData.REE = 0.0f;\n',
     'para': '        hmbl.sensorData.RQ  = 0.0f;\n        hmbl.sensorData.REE = (3.941f * vo2 + 1.106f * vco2) * 1.44f;\n'},
    {'id': 'S3', 'o_que': 'VCO2 negativo entra na conta',
     'arquivo': SEN, 'espera': 'R-5:',
     'de': '    if(vo2 >= DERIVE_VO2_MIN && vco2 >= 0.0f) {',
     'para': '    if(vo2 >= DERIVE_VO2_MIN) {'},
    # O teto de modulo mora no predicado compartilhado, em calibration.c. Em
    # 08/10/2026 eu tinha posto um segundo teto, igual, em sensors.c; a sabotagem
    # dele passou verde, e foi assim que a duplicata apareceu.
    {'id': 'S4', 'o_que': 'a entrada so recusa o nao-finito: 3e38 passa',
     'arquivo': 'HM_BL/Application/App/calibration.c', 'espera': 'R-5:',
     'de': '    return v <= CAL_MEASURABLE_ABS_MAX && v >= -CAL_MEASURABLE_ABS_MAX;',
     'para': '    return true;'},
    {'id': 'S5', 'o_que': 'a entrada passa a recusar tambem o sinal negativo, em qualquer estado',
     'arquivo': SEN, 'espera': 'R-5:',
     'de': '    return calFactorsIsMeasurable(r->VO2)   && calFactorsIsMeasurable(r->VCO2)  &&',
     'para': '    return r->VO2 >= 0.0f && r->VCO2 >= 0.0f &&\n           calFactorsIsMeasurable(r->VO2)   && calFactorsIsMeasurable(r->VCO2)  &&'},
    {'id': 'S6', 'o_que': 'janela vazia da CV zero, como era',
     'arquivo': CAL, 'espera': 'R-5:',
     'de': '    if(n < 2) return CV_NO_DATA;',
     'para': '    if(n < 2) return 0.0f;'},
    {'id': 'S7', 'o_que': 'media zero da CV zero, como era',
     'arquivo': CAL, 'espera': 'R-5:',
     'de': '    if(mean < VAR_MEAN_MIN) return CV_NO_DATA;',
     'para': '    if(mean <= 0.0f) return 0.0f;'},
    {'id': 'S8', 'o_que': 'o estado estacionario aceita o sentinela como CV baixo',
     'arquivo': CAL, 'espera': 'R-5:',
     'de': '           lastCvVO2 >= 0.0f && lastCvVCO2 >= 0.0f &&\n',
     'para': ''},
    {'id': 'S9', 'o_que': 'o arco desenha o sentinela como numero',
     'arquivo': CAL, 'espera': 'R-5:',
     'de': '    if(cv < 0.0f) {\n        /* SEM DADO: arco vazio',
     'para': '    if(0) {\n        /* SEM DADO: arco vazio'},
    {'id': 'S10', 'o_que': 'o painel de Info escreve o sentinela como numero',
     'arquivo': CAL, 'espera': 'R-5:',
     'de': '        if(lastCvVO2 < 0.0f)  lv_snprintf(cvA, sizeof(cvA), "--");\n        else                  lv_snprintf',
     'para': '        if(0)                 lv_snprintf(cvA, sizeof(cvA), "--");\n        else                  lv_snprintf'},
    {'id': 'S11', 'o_que': 'resultado: trecho sem amostra valida da CV zero',
     'arquivo': RES, 'espera': 'R-5:',
     'de': '        out->VO2 = out->VCO2 = out->RQ = out->REE = 0.0f;\n        out->cvVO2 = out->cvVCO2 = EXAM_CV_NO_DATA;',
     'para': '        out->VO2 = out->VCO2 = out->RQ = out->REE = 0.0f;\n        out->cvVO2 = out->cvVCO2 = 0.0f;'},
    {'id': 'S12', 'o_que': 'resultado: uma amostra so da CV zero ("estavel" verde)',
     'arquivo': RES, 'espera': 'R-5:',
     'de': '    if(n < 2) {\n        out->cvVO2 = out->cvVCO2 = EXAM_CV_NO_DATA;',
     'para': '    if(n < 2) {\n        out->cvVO2 = out->cvVCO2 = 0.0f;'},
    {'id': 'S13', 'o_que': 'a tela de resultado escreve o sentinela como numero',
     'arquivo': TELA, 'espera': 'R-5:',
     'de': '    if(m->cvVO2 < 0.0f)  lv_snprintf(cv1, sizeof(cv1), "--");\n    else {',
     'para': '    if(0)                lv_snprintf(cv1, sizeof(cv1), "--");\n    else {'},
    # S14 saiu em 16/10/2026. Tirava a guarda !semCv do "estavel" da tela de
    # resultado. Com a decisao D-11 (R16-09), trecho sem CV ou tem menos de 2
    # amostras validas, e entao e curto, ou so tem suspeitas, e sai pelo ramo
    # delas: a guarda segue no codigo como defesa, mas nenhum caso a ve falhar.
    # A regra que a cobre agora e a do trecho curto (estavel.py, E1).
    {'id': 'S15', 'o_que': 'o CSV grava o sentinela como numero',
     'arquivo': ARQ, 'espera': 'R-5:',
     'de': "        if(sum->cvVO2 < 0.0f)  v[4][0] = '\\0';\n        else                   fmtBR",
     'para': "        if(0)                  v[4][0] = '\\0';\n        else                   fmtBR"},
]
