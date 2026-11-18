# Controles negativos de R16-01 e R16-02 (16/10/2026): sem medida de agora --
# enlace caido ou quadro recusado -- o ultimo valor aceito nao passa por
# leitura: nem na tela, nem na janela de 5 min, na energia, nas curvas, no
# painel Info ou na amostra gravada.
# Uso: python tools/controle-negativo.py tools/controles/sem-medida.py
SEN = 'HM_BL/Application/App/sensors.c'
FLO = 'HM_BL/Application/App/examFlow.c'
CAL = 'HM_BL/Application/App/gui/calorimeter.c'
GRA = 'HM_BL/Application/App/gui/calCharts.c'

COMENTARIO_M1 = (
    '/* So o nao-finito (R16-01). O quadro com fault tambem nao e medida, mas\n'
    ' * nao e "sinal ruim": tem alarme proprio (ALARM_TECH_SENSOR_FAIL) e motivo\n'
    ' * proprio na amostra (EXAM_WHY_SENSOR). Com o Aceita aqui, a monitoracao o\n'
    ' * julgava sinal comprometido, a amostra saia "implausivel" e o SIGNAL_BAD\n'
    ' * acendia junto (revisao de 18/11/2026, achado M1 do E-decisoes-rt). */\n')

SABOTAGENS = [
    {'id': 'S1', 'o_que': 'o sensors.c esquece o quadro recusado: so o enlace conta',
     'arquivo': SEN, 'espera': 'R16-01:',
     # ultimaLeituraAceita desde a decisao 6 do RT (18/11/2026): finita e sem fault
     # o comentario do achado E-M1 (18/11/2026) fica entre as duas linhas
     'de': 'bool     sensorsReadingCurrent(void) { return linkUp && ultimaLeituraAceita; }\n'
           + COMENTARIO_M1 +
           'bool     sensorsFrameRejected(void)  { return linkUp && !ultimaLeituraFinita; }',
     'para': 'bool     sensorsReadingCurrent(void) { return linkUp; }\n'
             + COMENTARIO_M1 +
             'bool     sensorsFrameRejected(void)  { return false; }'},
    {'id': 'S2', 'o_que': 'a amostra volta a nao perguntar ao sensor (so ao alarme de enlace)',
     'arquivo': FLO, 'espera': 'R16-01:',
     'de': '    if(!sensorsReadingCurrent() ||\n       alarmsTechActive(ALARM_TECH_SENSOR_LINK) ||',
     'para': '    if(alarmsTechActive(ALARM_TECH_SENSOR_LINK) ||'},
    {'id': 'S3', 'o_que': 'a plausibilidade volta a julgar os valores congelados do quadro recusado',
     'arquivo': CAL, 'espera': 'R16-01:',
     'de': '        signalOk = !aoVivo || (!sensorsFrameRejected() && valuesPlausible());',
     'para': '        signalOk = !aoVivo || valuesPlausible();'},
    {'id': 'S4', 'o_que': 'o enlace caido vira "valor implausivel" no arquivo',
     'arquivo': CAL, 'espera': 'R16-01:',
     'de': '        signalOk = !aoVivo || (!sensorsFrameRejected() && valuesPlausible());',
     'para': '        signalOk = !aoVivo || (sensorsReadingCurrent() && valuesPlausible());'},
    {'id': 'S5', 'o_que': 'o cabecalho volta a dizer "Coletando dados" sem enlace',
     'arquivo': CAL, 'espera': 'R16-02:',
     # desde a D-10 (16/10/2026) a condicao e a do paciente ligado
     'de': '    if(examFlowPatientConnected() && !sensorsLinkUp()) {',
     'para': '    if(0) {'},
    {'id': 'S6', 'o_que': 'o cabecalho so se refaz quando o sinal muda, e nao quando o enlace cai',
     'arquivo': CAL, 'espera': 'R16-02:',
     'de': '        if(signalOk != prevOk || enlace != enlaceNaTela) {',
     'para': '        if(signalOk != prevOk) {'},
    {'id': 'S7', 'o_que': 'a monitoracao volta a mostrar o ultimo valor aceito como de agora',
     'arquivo': CAL, 'espera': 'R16-02:',
     'de': '    if(tela && !medidaAtual) semMedidaNaTela();',
     'para': '    if(0) semMedidaNaTela();'},
    {'id': 'S8', 'o_que': 'a janela de 5 min volta a receber o valor repetido (CV 0 % verde)',
     'arquivo': CAL, 'espera': 'R16-02:',
     'de': '    if(!semExame && avanca && !medidaAtual) {',
     'para': '    if(0) {'},
    {'id': 'S9', 'o_que': 'a energia volta a somar o REE velho',
     'arquivo': CAL, 'espera': 'R16-02:',
     'de': '            if(medidaAtual)\n                energyKcal +=',
     'para': '            if(1)\n                energyKcal +='},
    {'id': 'S10', 'o_que': 'a curva de VO2 volta a receber o ultimo valor no buraco',
     'arquivo': CAL, 'espera': 'R16-02:',
     'de': '        lv_chart_set_next_value(chartGas, srVO2,\n'
           '                                medidaAtual ? (int32_t)hmbl.sensorData.VO2 : sem);',
     'para': '        lv_chart_set_next_value(chartGas, srVO2,\n'
             '                                (int32_t)hmbl.sensorData.VO2);'},
    {'id': 'S11', 'o_que': '"estavel" volta a sair da janela cheia, com o enlace ja caido',
     'arquivo': CAL, 'espera': 'R16-01:',
     'de': '    if(!sensorsReadingCurrent()) return false;\n',
     'para': ''},
    {'id': 'S12', 'o_que': 'o painel Info volta a mostrar o REE velho como "agora"',
     'arquivo': CAL, 'espera': 'R16-02:',
     'de': '    else if(signalOk && sensorsReadingCurrent()) {',
     'para': '    else if(signalOk) {'},
    {'id': 'S13', 'o_que': 'o painel Info volta a dizer "Sinal dentro da faixa" sem enlace',
     'arquivo': CAL, 'espera': 'R16-02:',
     'de': '                              TXT(!enlace  ? STR_LINK_DOWN :\n'
           '                                  signalOk ? STR_INFO_SIGNAL_OK : STR_INFO_SIGNAL_BAD));',
     'para': '                              TXT(signalOk ? STR_INFO_SIGNAL_OK : STR_INFO_SIGNAL_BAD));'},
    {'id': 'S14', 'o_que': 'o grafico afastado sem arquivo volta a contar os pontos um a um',
     'arquivo': GRA, 'espera': 'R16-02:',
     'de': '        if(liveAt(CAL_TREND_VO2, i, anel) != LV_CHART_POINT_NONE) { vivos = anel - i; break; }',
     'para': '        if(liveAt(CAL_TREND_VO2, i, anel) != LV_CHART_POINT_NONE) vivos++;'},
]
