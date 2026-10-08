# Controles negativos do modo --abortar do toque real (a pergunta de abortar do
# R-8, pelo dedo). Uso:
#     python tools/controle-negativo-toque.py tools/controles/abortar-toque.py
#
# T1 a T4 sao as MESMAS sabotagens que a bateria ja pega (r8.py), reaproveitadas
# pela ancora de la: se a regra mudar de lugar, os dois controles acompanham.
# T5 e a que a bateria nao tinha com este nome: "Descartar" que SALVA.
# T6 e T7 nao desfazem a regra, e sim o CAMINHO DO TOQUE no simulador, que e o
# motivo de este modo existir: tem de falhar SO com o dedo, com o mouse limpo.
import importlib.util
import os

_spec = importlib.util.spec_from_file_location(
    'r8', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'r8.py'))
_r8 = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(_r8)
_R8 = {s['id']: s for s in _r8.SABOTAGENS}

MODO = ['--abortar']
CAL = 'HM_BL/Application/App/gui/calorimeter.c'
JANELA = 'Simulador/mainwindow.cpp'


def _do_r8(sid, tid, espera):
    s = dict(_R8[sid])
    s.update(id=tid, espera=espera, onde='mouse e dedo')
    return s


SABOTAGENS = [
    _do_r8('S1', 'T1', 'um toque no botao vermelho abre a pergunta'),
    _do_r8('S5', 'T2', 'com a pergunta aberta, tocar em "Finalizar teste" nao finaliza'),
    _do_r8('S2', 'T3', 'e o exame segue gravando, com a monitoracao de volta'),
    _do_r8('S3', 'T4', '"Descartar Exame" fecha a pergunta e leva a tela inicial'),
    {'id': 'T5', 'o_que': '"Descartar Exame" sai para a tela inicial mas SALVA o exame',
     'arquivo': CAL, 'onde': 'mouse e dedo',
     'espera': 'sem exame salvo: a gravacao foi apagada e nada ficou no lugar',
     'de': '    if(examFlowState() != EXAM_RECORDING) return;\n    examFlowAbort();',
     'para': '    if(examFlowState() != EXAM_RECORDING) return;\n    (void)examFlowFinish();'},
    {'id': 'T6', 'o_que': 'o aperto do DEDO nao chega ao LVGL (o do mouse chega)',
     'arquivo': JANELA, 'onde': 'so dedo',
     'espera': 'um toque no botao vermelho abre a pergunta',
     'de': '            if(dedoParaLvgl(dedo, p)) lvgl->setLeft_button_down(dedo, p.x(), p.y());',
     'para': '            if(dedoParaLvgl(dedo, p)) lvgl->setLeft_button_down(false, p.x(), p.y());'},
    # Qual checagem cai depende de quando o clique fabricado chega: fundido com
    # o toque, so a contagem do fim o ve; depois de a pergunta fechar, ele toca
    # no que esta atras. Por isso a espera fica em branco: qualquer uma, e so
    # no percurso do dedo.
    {'id': 'T7', 'o_que': 'o clique de mouse que o Windows fabrica do toque e ACEITO: um toque, duas entradas',
     'arquivo': JANELA, 'onde': 'so dedo', 'espera': '',
     'de': '    return sintetizado || dispositivoDeToque;',
     'para': '    (void)sintetizado; (void)dispositivoDeToque;\n    return false;'},
]
