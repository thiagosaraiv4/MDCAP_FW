# Controles negativos do modo --arrasto do toque real (o arrasto no tempo do
# grafico ampliado, pelo dedo). Uso:
#     python tools/controle-negativo-toque.py tools/controles/arrasto-toque.py
#
# Uma sabotagem para cada checagem do modo:
# A1 e A2 desfazem a REGRA, e tem de falhar com o mouse e com o dedo;
# A3 e A4 desfazem o CAMINHO DO TOQUE no simulador, e tem de falhar SO com o
# dedo. A A4 e a T7 do abortar-toque.py, reaproveitada pela ancora de la.
#
# A A1 desfaz o arrasto no EVENTO (panEvent), e nao na conta (panBy): a tela 30
# do tour, por onde o modo chega, usa a conta para se por no passado.
import importlib.util
import os

_spec = importlib.util.spec_from_file_location(
    'abortar_toque', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'abortar-toque.py'))
_ab = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(_ab)
_AB = {s['id']: s for s in _ab.SABOTAGENS}

MODO = ['--arrasto']
GRAF = 'HM_BL/Application/App/gui/calCharts.c'
JANELA = 'Simulador/mainwindow.cpp'

_T7 = dict(_AB['T7'])
_T7.update(id='A4', espera='')

SABOTAGENS = [
    {'id': 'A1', 'o_que': 'arrastar o grafico nao anda no tempo',
     'arquivo': GRAF, 'onde': 'mouse e dedo',
     'espera': 'arrastar o grafico para a direita mostra o passado',
     # 14/11/2026: com a trava de direcao, o deslocamento ja vem calculado (dx)
     'de': '    panBy(dx, w);',
     'para': '    panBy(0, w);'},
    {'id': 'A2', 'o_que': 'a faixa da escala fica muda ao arrasto, como era ate 17/09',
     'arquivo': GRAF, 'onde': 'mouse e dedo',
     'espera': 'arrastar na faixa da escala tambem anda no tempo',
     # sem quebra de linha na ancora: o calCharts.c esta em CRLF
     'de': '    attachPan(t0);',
     'para': '    /* sabotagem: o tile do grafico de gases sem arrasto */'},
    {'id': 'A3', 'o_que': 'o MOVIMENTO do dedo nao chega ao LVGL (o do mouse chega)',
     'arquivo': JANELA, 'onde': 'so dedo',
     'espera': 'arrastar o grafico para a direita mostra o passado',
     'de': '            if(dedoParaLvgl(dedo, p)) lvgl->setLeft_button_down(dedo, p.x(), p.y());',
     'para': '            if(e->type() != QEvent::TouchUpdate && dedoParaLvgl(dedo, p)) '
             'lvgl->setLeft_button_down(dedo, p.x(), p.y());'},
    # Qual checagem cai depende de quando o movimento fabricado chega: junto do
    # dedo, so a contagem do fim o ve. Por isso a espera fica em branco.
    _T7,
]
