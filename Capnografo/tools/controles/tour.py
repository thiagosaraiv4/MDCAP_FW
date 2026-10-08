# Controle negativo da guarda do R8-02 (as teclas do tour nao mexem em exame
# gravando), para a BATERIA. Uso:
#     python tools/controle-negativo.py tools/controles/tour.py
#
# Em 08/10/2026 a guarda saiu de LvglSimulator::tourKey e foi para tourOpen, por
# onde passam as teclas e a tela de arranque do HM_BL_TOUR. Os casos "R8-02: ..."
# chamam tourKey; este controle mostra que eles continuam vendo a guarda no
# lugar novo.
SIM = 'Simulador/lvglsimulator.cpp'

SABOTAGENS = [
    {'id': 'S1', 'o_que': 'tourOpen abre tela do tour com exame gravando',
     'arquivo': SIM, 'espera': 'R8-02:',
     'de': '    if(examFlowState() == EXAM_RECORDING) {\n'
           '        qDebug() << "tour recusado: exame gravando";\n'
           '        return false;\n'
           '    }\n',
     'para': ''},
]
