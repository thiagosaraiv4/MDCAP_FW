# Controles negativos das escalas como imagem (13/11/2026).
# Uso: python tools/controle-negativo.py tools/controles/escalas-imagem.py
#
# O QUE NAO TEM CONTROLE AQUI: o ganho de quadros/s (so o kit mede: bancada 4,
# le_ritmo.py) e o periodo de 8 ms do display (main.c, que o simulador nao
# compila). A igualdade de pixels no KIT foi conferida pela tela baixada por SWD
# (D:\arquivo-capnografo\bancada-2\ferramentas-perfil\compara-r4.sh).
CC = 'HM_BL/Application/App/gui/calCharts.c'

SABOTAGENS = [
    {'id': 'E1', 'o_que': 'a tela abre e as escalas nunca viram imagem',
     'arquivo': CC, 'espera': 'escalas como imagem: ao abrir os graficos',
     'de': '    escFazImagens();           /* na primeira abertura; ver "Escalas como imagem" */',
     'para': '    /* sabotado */'},
    {'id': 'E2', 'o_que': 'a imagem deixa de ser flutuante e o tile vira rolavel (o tropeco do kit)',
     'arquivo': CC, 'espera': 'escalas como imagem: nenhum tile fica com conteudo para rolar',
     'de': '        lv_obj_add_flag(escImg[i], LV_OBJ_FLAG_FLOATING);',
     'para': '        /* sabotado */'},
    {'id': 'E3', 'o_que': 'a folga de cima e de baixo encolhe e corta o rotulo da ponta',
     'arquivo': CC, 'espera': 'escalas como imagem: com a imagem ou com a escala desenhada',
     'de': '    ar.y1 -= 16;\n    ar.y2 += 16;',
     'para': '    ar.y1 -= 0;\n    ar.y2 += 0;'},
    {'id': 'E4', 'o_que': 'sem o 1 px para dentro, metade da linha vertical da escala da direita some',
     'arquivo': CC, 'espera': 'escalas como imagem: com a imagem ou com a escala desenhada',
     'de': '{ ar.x2 += 24; ar.x1 -= 1; }',
     'para': '{ ar.x2 += 24; }'},
    {'id': 'E5', 'o_que': 'o fundo da imagem e outra cor que nao a da pagina',
     'arquivo': CC, 'espera': 'escalas como imagem: com a imagem ou com a escala desenhada',
     'de': '    fundo.bg_color = COL_BG_APP;   /* o que esta atras da escala: a pagina */',
     'para': '    fundo.bg_color = COL_BG_SURFACE;'},
    {'id': 'E6', 'o_que': 'a escala da energia (que muda de faixa) vira imagem no lugar da FiO2',
     'arquivo': CC, 'espera': 'escalas como imagem: a escala da energia',
     'de': '    sc_energy = makeScale(t3, 0, 25, false, NULL);',
     'para': '    sc_energy = makeScale(t3, 0, 25, false, NULL); escObj[3] = sc_energy;'},
    {'id': 'E7', 'o_que': 'cada abertura refaz as imagens (objetos novos e os velhos ficam)',
     'arquivo': CC, 'espera': 'escalas como imagem: sair e voltar',
     'de': '    if(escFeitas) return;\n    escFeitas = true;',
     'para': '    static int vezes = 0;\n    if(escFeitas && ++vezes > 1) return;\n    escMemUsado = 0;\n    escFeitas = true;'},
    {'id': 'E8', 'o_que': 'a imagem pega o toque e o arrasto no tempo para nela',
     'arquivo': CC, 'espera': 'escalas como imagem: a imagem e flutuante e nao pega o toque',
     'de': '        lv_obj_remove_flag(escImg[i], LV_OBJ_FLAG_CLICKABLE);',
     'para': '        lv_obj_add_flag(escImg[i], LV_OBJ_FLAG_CLICKABLE);'},
]
