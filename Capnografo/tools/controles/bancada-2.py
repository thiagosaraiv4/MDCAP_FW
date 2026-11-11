# Controles negativos da preparacao da bancada 2 (11/11/2026): os contadores de
# quadro, "regravar o mesmo nao pede desenho", o espelho dos graficos ampliados
# e a busca rapida dos melhores minutos.
# Uso: python tools/controle-negativo.py tools/controles/bancada-2.py
#
# O QUE NAO TEM CONTROLE, e por que:
#   - o "forca" do mirrorTick(NULL) (abrir a tela, trocar a escala, voltar ao
#     agora desenham sempre): e garantia a mais. Com todo pedido de desenho
#     passando por showIfChanged(), o guardado acompanha a tela e a comparacao
#     ja basta; nenhum caso distingue as duas coisas.
#   - a amostra ilegivel na busca rapida (BEST_ILEGIVEL): o armazenamento do
#     simulador nao falha leitura de amostra isolada.
#   - a espera da GPU e os tempos (pre_us, layout_us): no simulador nao ha GPU
#     e o relogio tem resolucao de milissegundo; a bateria so confere que sao
#     escritos.
PRF = 'HM_BL/Application/Commons/perf_measure.c'
SAM = 'HM_BL/Application/App/gui/guiSame.h'
GRA = 'HM_BL/Application/App/gui/calCharts.c'
RES = 'HM_BL/Application/App/examResults.c'

SABOTAGENS = [
    # ----- contadores -----
    {'id': 'K1', 'o_que': 'o estouro das areas deixa de ser contado',
     'arquivo': PRF, 'espera': 'contadores: uma area alem das que cabem',
     'de': '                if(!dentro) g_perf.inv_overflow++;',
     'para': '                (void)dentro;'},
    {'id': 'K2', 'o_que': 'o quadro de tela inteira deixa de ser contado',
     'arquivo': PRF, 'espera': 'contadores: e o quadro do estouro e de tela inteira',
     'de': '            if(inteira) g_perf.full_frames++;',
     'para': '            (void)inteira;'},
    {'id': 'K3', 'o_que': 'os pixels desenhados deixam de ser somados',
     'arquivo': PRF, 'espera': 'contadores: o quadro soma os pixels',
     'de': '                g_perf.draw_px_sum += lv_area_get_size(a);',
     'para': '                (void)a;'},
    {'id': 'K4', 'o_que': 'as areas do quadro deixam de ser anotadas',
     'arquivo': PRF, 'espera': 'contadores: as areas separadas de um quadro',
     'de': '            perf_note(&g_perf.inv_areas, &g_perf.inv_areas_max, d->inv_p);\n',
     'para': ''},
    {'id': 'K5', 'o_que': 'area que ja estava guardada passa a contar como estouro',
     'arquivo': PRF, 'espera': 'contadores: com tudo ocupado',
     'de': '                    if(lv_area_is_in(a, &d->inv_areas[i], 0)) { dentro = true; break; }',
     'para': '                    if(false) { dentro = true; break; }'},
    # ----- regravar o mesmo -----
    {'id': 'T1', 'o_que': 'o mesmo texto volta a ser regravado',
     'arquivo': SAM, 'espera': 'bancada 2: a tela inicial parada',
     'de': '        if(atual != NULL && atual != txt && strcmp(atual, txt) == 0) return;',
     'para': '        (void)atual;'},
    {'id': 'T2', 'o_que': 'a mesma cor de texto volta a ser regravada',
     'arquivo': SAM, 'espera': 'bancada 2: a tela inicial parada',
     'de': '    if(!guiLocalColorIs(obj, LV_STYLE_TEXT_COLOR, c, sel)) lv_obj_set_style_text_color(obj, c, sel);',
     'para': '    lv_obj_set_style_text_color(obj, c, sel);'},
    {'id': 'T3', 'o_que': 'texto diferente tambem deixa de ser gravado',
     'arquivo': SAM, 'espera': 'bancada 2: e a leitura que muda pede desenho',
     'de': '        if(atual != NULL && atual != txt && strcmp(atual, txt) == 0) return;',
     'para': '        if(atual != NULL && atual != txt) return;'},
    {'id': 'T4', 'o_que': 'cor diferente tambem deixa de ser gravada',
     'arquivo': SAM, 'espera': 'bancada 2: e a cor que muda e gravada',
     'de': '           lv_color_eq(v.color, c);',
     'para': '           true;'},
    # ----- espelho dos graficos -----
    {'id': 'G1', 'o_que': 'o espelho volta a mandar redesenhar em todo disparo',
     'arquivo': GRA, 'espera': 'bancada 2: com o grafico ampliado parado',
     'de': '    if(igual) return;\n',
     'para': ''},
    {'id': 'G2', 'o_que': 'a comparacao esquece as series: ponto novo nao redesenha',
     'arquivo': GRA, 'espera': 'bancada 2: com ponto novo na tendencia',
     'de': '                       memcmp(s->y1, y1, n * sizeof(int32_t)) == 0 &&\n                       memcmp(s->y2, y2, n * sizeof(int32_t)) == 0 &&\n',
     'para': ''},
    {'id': 'G3', 'o_que': 'a comparacao esquece as marcas de evento',
     'arquivo': GRA, 'espera': 'bancada 2: entra a marca de evento',
     'de': '                       memcmp(s->mark, mk, n) == 0 &&\n',
     'para': ''},
    {'id': 'G4', 'o_que': 'a comparacao esquece as faixas de trecho invalido',
     'arquivo': GRA, 'espera': 'bancada 2: entra a faixa do trecho invalido',
     'de': '                       memcmp(s->bad, bd, n) == 0;',
     'para': '                       true;'},
    {'id': 'G5', 'o_que': 'o arrasto deixa de mandar redesenhar',
     'arquivo': GRA, 'espera': 'bancada 2: arrastar no tempo',
     'de': '    showWindowCharts(false);   /* a janela andou: a curva e outra, e o guardado acompanha */\n',
     'para': ''},
    # ----- melhores minutos -----
    {'id': 'M1', 'o_que': 'a amostra que entra vai para a casa errada do anel',
     'arquivo': RES, 'espera': 'melhores minutos: no exame comum',
     'de': '            if(a > 0u) bestTermOf(a + need - 1u, &bestRing[(a - 1u) % need]);',
     'para': '            if(a > 0u) bestTermOf(a + need - 1u, &bestRing[a % need]);'},
    {'id': 'M2', 'o_que': 'a amostra suspeita volta a entrar na soma da busca rapida',
     'arquivo': RES, 'espera': 'melhores minutos: com trecho suspeito',
     'de': '    if((s.flags & EXAM_FLAG_SUSPECT) || !examSampleMeasurable(&s)) { t->st = BEST_SUSPEITA; return; }',
     'para': '    if(!examSampleMeasurable(&s)) { t->st = BEST_SUSPEITA; return; }'},
    {'id': 'M3', 'o_que': 'o quadrado e feito em precisao simples: a nota muda no ultimo bit',
     'arquivo': RES, 'espera': 'melhores minutos: no exame comum',
     'de': '    t->qv = (double)s.VO2 * s.VO2;',
     'para': '    t->qv = (double)(s.VO2 * s.VO2);'},
    {'id': 'M4', 'o_que': 'a suspeita deixa de pesar na nota da busca rapida',
     'arquivo': RES, 'espera': 'melhores minutos: com trecho suspeito',
     'de': '           + 10.0 * (double)susp;',
     'para': '           + 0.0 * (double)susp;'},
    {'id': 'M5', 'o_que': 'a amostra que nao e medida (NaN) entra na soma da busca rapida',
     'arquivo': RES, 'espera': 'melhores minutos: com trecho suspeito',
     'de': '    if((s.flags & EXAM_FLAG_SUSPECT) || !examSampleMeasurable(&s)) { t->st = BEST_SUSPEITA; return; }',
     'para': '    if(s.flags & EXAM_FLAG_SUSPECT) { t->st = BEST_SUSPEITA; return; }'},
    {'id': 'M6', 'o_que': 'a busca da tela escolhe a ultima posicao no empate, e nao a primeira',
     'arquivo': RES, 'espera': 'melhores minutos: com empate em toda posicao',
     'de': '        if(bestScore < 0.0 || score < bestScore) {',
     'para': '        if(bestScore < 0.0 || score <= bestScore) {'},
]
