# Controles negativos da segunda revisao de 03/12/2026 (dois revisores
# independentes, so leitura): o exame que grava nao e cortado pelo tamanho
# (PEN-111), a segunda tentativa de remover e o id do descarte que ficou
# (PEN-115).
# Uso: python tools/controle-negativo.py tools/controles/pendencias-0312c.py
# A checagem de compilacao da tabela do examFlow (PEN-169) nao cabe aqui: a
# sabotagem dela e um build que falha, conferido a mao (ESTADO, 03/12 noite).
APP = 'HM_BL/Application/App/'
EXS = APP + 'examStore.c'
EXF = APP + 'examFlow.c'

SABOTAGENS = [
    {'id': 'C1', 'o_que': 'o recorte pelo tamanho volta a valer para o exame que grava',
     'arquivo': EXS, 'espera': 'PEN-111: o exame que grava nao e cortado',
     'de': '    if(EXAM_VERSION_OF(h->formatVersion) >= 2u && be->size &&\n       !(recording && id == curId)) {',
     'para': '    if(EXAM_VERSION_OF(h->formatVersion) >= 2u && be->size) {'},
    {'id': 'C2', 'o_que': 'sem a segunda tentativa de remover',
     'arquivo': EXS, 'espera': 'PEN-115: a remocao que falha uma vez e tentada de novo',
     'de': '    if(!removeu && be && be->remove) removeu = be->remove(curId);',
     'para': '    /* sabotado: sem segunda tentativa */'},
    {'id': 'C3', 'o_que': 'o descarte volta a ignorar o retorno do examStoreAbort',
     'arquivo': EXF, 'espera': 'PEN-115: o Abortar cujo arquivo nao sai guarda o id',
     'de': '    descarteQueFicou = examStoreAbort() ? 0u : id;',
     'para': '    (void)examStoreAbort(); descarteQueFicou = 0u; (void)id;'},
    {'id': 'C4', 'o_que': 'o id guardado nunca e apagado (vizinho)',
     'arquivo': EXF, 'espera': 'PEN-115: o descarte seguinte que da certo zera o id',
     'de': '    descarteQueFicou = examStoreAbort() ? 0u : id;',
     'para': '    if(!examStoreAbort()) descarteQueFicou = id;'},
    {'id': 'C5', 'o_que': 'cadastro novo volta a chamar examStoreAbort direto',
     'arquivo': EXF, 'espera': 'PEN-115: cadastro novo durante a gravacao',
     'de': '        (void)magEncerraExame();\n        descartaGravacao();\n    }\n\n    forgetPreviousExam();\n    examFlowInit();',
     'para': '        (void)magEncerraExame();\n        (void)examStoreAbort();\n    }\n\n    forgetPreviousExam();\n    examFlowInit();'},
    {'id': 'C6', 'o_que': 'inicio recusado volta a chamar examStoreAbort direto',
     'arquivo': EXF, 'espera': 'PEN-115: inicio recusado pelo MAG',
     'de': '    descartaGravacao();\n    forgetPreviousExam();\n    hmbl.monitor.urineN_dg = nitrogenio;',
     'para': '    (void)examStoreAbort();\n    forgetPreviousExam();\n    hmbl.monitor.urineN_dg = nitrogenio;'},
]
