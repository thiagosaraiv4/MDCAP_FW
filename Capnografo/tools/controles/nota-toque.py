# Controles negativos do modo --nota do toque real (a nota do evento, pelo
# dedo). Uso:
#     python tools/controle-negativo-toque.py tools/controles/nota-toque.py
#
# Uma sabotagem para cada checagem do modo:
# N1 a N3 desfazem a REGRA, e tem de falhar com o mouse e com o dedo;
# N4 e N5 desfazem o CAMINHO DO TOQUE no simulador, e tem de falhar SO com o
# dedo. Sao as T6 e T7 do abortar-toque.py, reaproveitadas pela ancora de la.
#
# A N1 e a que diz se a PREPARACAO do modo esta no lugar certo: ela mexe no que
# o botao "Marcar evento" abre, e o modo chega ao painel por esse botao. Tem de
# sair FALHOU na primeira checagem, e nao INVALIDO.
import importlib.util
import os

_spec = importlib.util.spec_from_file_location(
    'abortar_toque', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'abortar-toque.py'))
_ab = importlib.util.module_from_spec(_spec)
_spec.loader.exec_module(_ab)
_AB = {s['id']: s for s in _ab.SABOTAGENS}

MODO = ['--nota']
CAL = 'HM_BL/Application/App/gui/calorimeter.c'


def _do_abortar(sid, nid, espera):
    s = dict(_AB[sid])
    s.update(id=nid, espera=espera)
    return s


SABOTAGENS = [
    {'id': 'N1', 'o_que': 'o painel da nota abre COM teclado, como era ate 21/09',
     'arquivo': CAL, 'onde': 'mouse e dedo',
     'espera': 'o painel da nota abre SEM teclado',
     'de': '    noteLayout(false);\n    lv_obj_remove_flag(wd_noteScrim, LV_OBJ_FLAG_HIDDEN);',
     'para': '    noteFocusEvent(NULL);\n    lv_obj_remove_flag(wd_noteScrim, LV_OBJ_FLAG_HIDDEN);'},
    {'id': 'N2', 'o_que': 'tocar no campo nao sobe o teclado',
     'arquivo': CAL, 'onde': 'mouse e dedo',
     'espera': 'tocar no campo sobe o teclado',
     'de': '    lv_obj_add_event_cb(ta_note, noteFocusEvent, LV_EVENT_FOCUSED, NULL);',
     'para': '    (void)noteFocusEvent;'},
    {'id': 'N3', 'o_que': '"Anotar" nao fecha o painel',
     'arquivo': CAL, 'onde': 'mouse e dedo',
     'espera': '"Anotar" fecha o painel e o teclado',
     'de': '    lv_obj_add_event_cb(bt, noteSaveEvent, LV_EVENT_CLICKED, NULL);',
     'para': '    /* sabotagem: o "Anotar" fica sem dono */'},
    _do_abortar('T6', 'N4', 'tocar no campo sobe o teclado'),
    # Qual checagem cai depende de quando o clique fabricado chega (ver a T7 do
    # abortar-toque.py). Por isso a espera fica em branco: qualquer uma, e so
    # no percurso do dedo.
    _do_abortar('T7', 'N5', ''),
]
