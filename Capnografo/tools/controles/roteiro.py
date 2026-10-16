# Controles negativos do roteiro de captura (runRoteiroTests, 06/10/2026).
# Uso: python tools/controle-negativo.py tools/controles/roteiro.py
SIM = 'Simulador/lvglsimulator.cpp'

SABOTAGENS = [
    {'id': 'S1', 'o_que': 'o roteiro grava sem pedir a leitura do paciente (o defeito de 25/09 a 06/10)',
     'arquivo': SIM, 'espera': 'roteiro de captura:',
     'de': '    simSensorsSetMute(false);\n    sensorsTick(500);\n    calorimeterTaskForTest();\n}\n',
     'para': '}\n'},
    # A ancora leva a ultima linha do comentario da tela 34 desde 16/10/2026: o
    # par "avancaExameReal(10); loadCalorimeterScreen();" passou a existir
    # tambem numa tela posterior, e com duas ocorrencias este controle nem rodava.
    {'id': 'S2', 'o_que': 'a tela 34 avanca so o exame, e nao o modelo (graficos vazios)',
     'arquivo': SIM, 'espera': 'roteiro de captura:',
     'de': '     * aparelho nao tem. */\n    avancaExameReal(10);\n    loadCalorimeterScreen();',
     'para': '     * aparelho nao tem. */\n    leituraDoPaciente();\n    for(int i = 0; i < 60; i++) examFlowTick(10000);\n    loadCalorimeterScreen();'},
    {'id': 'S3', 'o_que': 'a tela 15 troca o estado com a gravacao da 14 aberta (telas 19 e 22 com "Falha ao gravar")',
     'arquivo': SIM, 'espera': 'roteiro de captura:',
     'de': '    examFlowAbort();\n    examFlowEnterSetup();\n    patientSetFieldsForTest("teste"',
     'para': '    examFlowEnterSetup();\n    patientSetFieldsForTest("teste"'},
    {'id': 'S4', 'o_que': 'a tela 09 abre o grafico com o que houver na tendencia',
     'arquivo': SIM, 'espera': 'roteiro de captura:',
     'de': 'static void loadChartsGasesDemo(void) { monitoracaoParaOGrafico(); loadCalChartsGases(); }',
     'para': 'static void loadChartsGasesDemo(void) { loadCalChartsGases(); }'},
    {'id': 'S5', 'o_que': 'a leitura do paciente chega, mas o modelo nao a julga (amostras carimbadas "implausivel")',
     'arquivo': SIM, 'espera': 'roteiro de captura:',
     'de': '    simSensorsSetMute(false);\n    sensorsTick(500);\n    calorimeterTaskForTest();\n}\n',
     'para': '    simSensorsSetMute(false);\n    sensorsTick(500);\n}\n'},
    {'id': 'S6', 'o_que': 'a tela 35 mede 30 s e conta com as curvas da tela anterior',
     'arquivo': SIM, 'espera': 'roteiro de captura:',
     'de': '    avancaExameReal(10);\n\n    calChartsSetSource(0);\n    loadCalChartsScreen(CAL_CHART_GASES);\n    lv_obj_send_event(calChartsSpanButton()',
     'para': '    leituraDoPaciente();\n    for(int p = 0; p < 60; p++) calorimeterTaskForTest();\n\n    calChartsSetSource(0);\n    loadCalChartsScreen(CAL_CHART_GASES);\n    lv_obj_send_event(calChartsSpanButton()'},
]
