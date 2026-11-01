# Controles negativos de R16-04, R16-06, R16-08, R16-10 e R16-12 (16/10/2026):
# o que vai para o laudo e para o CSV.
# Uso: python tools/controle-negativo.py tools/controles/laudo.py
RES = 'HM_BL/Application/App/examResults.c'
TEL = 'HM_BL/Application/App/gui/calResults.c'
STO = 'HM_BL/Application/App/examStore.c'
PRE = 'HM_BL/Application/App/predicted.c'

SABOTAGENS = [
    {'id': 'L1', 'o_que': 'exportado da lista, o exame volta a sair com os melhores minutos, qualquer que seja o tipo',
     'arquivo': RES, 'espera': 'R16-04:',
     'de': '        examResultsDefaultWindow();\n    }\n\n    const examAverage_t * m = examResultsAverage();',
     'para': '        if(!examResultsBestWindow(examResultsWindowMinutes()))\n'
             '            examResultsSetWindow(0, nSamples - 1);\n    }\n\n'
             '    const examAverage_t * m = examResultsAverage();'},
    {'id': 'L2', 'o_que': 'a janela padrao esquece o tipo do exame (o continuo abre nos melhores minutos)',
     'arquivo': RES, 'espera': 'R16-04:',
     'de': '    if(continuo || !examResultsBestWindow(examResultsWindowMinutes()))',
     'para': '    (void)continuo;\n    if(!examResultsBestWindow(examResultsWindowMinutes()))'},
    {'id': 'L3', 'o_que': 'o predito do resultado volta a ser o do paciente cadastrado agora',
     'arquivo': TEL, 'espera': 'R16-06:',
     'de': '    float pred = preditoDoExame();',
     'para': '    float pred = predictedREE(); (void)preditoDoExame;'},
    {'id': 'L4', 'o_que': 'a idade volta a ser contada ate hoje, e nao ate a data pedida',
     'arquivo': PRE, 'espera': 'R16-06:',
     'de': '    if(ref->tm_year + 1900 < 1970) return false;',
     'para': '    struct tm hoje;\n    appGetDateTime(&hoje);\n    ref = &hoje;\n'
             '    if(ref->tm_year + 1900 < 1970) return false;'},
    {'id': 'L5', 'o_que': 'a tela de resultado deixa de dizer de quem e o exame',
     'arquivo': TEL, 'espera': 'R16-06:',
     'de': '    refreshBestLabel();\n    refreshWho();',
     'para': '    refreshBestLabel();'},
    {'id': 'L6', 'o_que': 'a escrita que falha na exportacao volta a ser ignorada',
     'arquivo': STO, 'espera': 'R16-08:',
     'de': '    if(exportOk && !be->exportWrite(s, (uint32_t)strlen(s))) exportOk = false;',
     'para': '    (void)be->exportWrite(s, (uint32_t)strlen(s));'},
    {'id': 'L7', 'o_que': 'a leitura que falha na exportacao volta a ser ignorada',
     'arquivo': STO, 'espera': 'R16-08:',
     'de': '    if(exportOk && !be->read(id, off, s, sizeof(*s))) exportOk = false;',
     'para': '    (void)be->read(id, off, s, sizeof(*s));'},
    {'id': 'L8', 'o_que': 'a exportacao volta a devolver so o resultado do fechamento',
     'arquivo': STO, 'espera': 'R16-08:',
     'de': '    return exportOk && fechou;',
     'para': '    return fechou;'},
    {'id': 'L9', 'o_que': 'o CSV volta a sair sem a data do exame',
     'arquivo': STO, 'espera': 'R16-10:',
     'de': '        if(appLocalTimeFromEpoch(h.startEpoch, &tmv))',
     'para': '        if(0 && appLocalTimeFromEpoch(h.startEpoch, &tmv))'},
    {'id': 'L10', 'o_que': 'o CSV volta a sair sem a versao',
     'arquivo': STO, 'espera': 'R16-10:',
     'de': '    snprintf(line, sizeof(line), "Exportado pela versao;%s\\r\\n", HM_BL_VERSION); emit(line);\n',
     'para': ''},
    {'id': 'L11', 'o_que': 'o CSV volta a gravar media zero sem amostra valida',
     'arquivo': STO, 'espera': 'R16-12:',
     'de': '        if(sum->samples == 0u) {',
     'para': '        if(0) {'},
    {'id': 'L12', 'o_que': 'a tela volta a mostrar REE 0 e "0% do predito" sem amostra valida',
     'arquivo': TEL, 'espera': 'R16-12:',
     'de': '    const bool semMedia = (m->samples == 0u);',
     'para': '    const bool semMedia = false;'},
    {'id': 'L13', 'o_que': 'a busca volta a chamar de curto o exame sem trecho valido',
     'arquivo': RES, 'espera': 'R16-12:',
     'de': '    if(bestScore < 0.0) return EXAM_BEST_NO_VALID;',
     'para': '    if(bestScore < 0.0) return EXAM_BEST_TOO_SHORT;'},
    {'id': 'L14', 'o_que': 'a tela volta a dizer "Exame curto demais" qualquer que seja o motivo',
     'arquivo': TEL, 'espera': 'R16-12:',
     'de': '                              TXT(r == EXAM_BEST_TOO_SHORT ? STR_EXAM_TOO_SHORT\n'
           '                                                           : STR_NO_VALID_WINDOW),',
     'para': '                              TXT(STR_EXAM_TOO_SHORT),'},
]
