# Controles negativos do R-9 (Fase 2): os limites dos vetores do rasterizador
# de fontes (HM_BL/Application/Fonts/gl_true_type.c).
# Uso: python tools/controle-negativo.py tools/controles/r9.py
#
# ATENCAO: cada sabotagem aqui tira um limite de vetor, e a bateria sabotada
# escreve alguns bytes alem dele. As formas dos casos passam do limite POR POUCO
# justamente para isso nao derrubar o processo. Se alguma sair "A BATERIA NAO
# GEROU REGISTRO", o processo caiu: conta como pega, mas leia antes de concluir.
#
# SEM SABOTAGEM: a conta em bytes do alocador. O vetor so comporta um bloco, e
# com o limite no lugar o segundo nunca e pedido; nao ha caso que distinga a
# conta certa da errada enquanto o vetor tiver este tamanho.
TT = 'HM_BL/Application/Fonts/gl_true_type.c'

SABOTAGENS = [
    {'id': 'S1', 'o_que': 'o alocador das arestas ativas nao confere o fim do vetor',
     'arquivo': TT, 'espera': 'R-9:',
     'de': '            if ((size_t)Memhheap_chunkHead + need > sizeof(Memhheap_chunk)) {',
     'para': '            if (0) {'},
    {'id': 'S2', 'o_que': 'os pontos nao tem limite (Mempoint)',
     'arquivo': TT, 'espera': 'R-9:',
     'de': '            if (num_points > GL_TT_POOL_N) {',
     'para': '            if (0) {'},
    {'id': 'S3', 'o_que': 'as arestas nao deixam lugar para a sentinela (MemEdge)',
     'arquivo': TT, 'espera': 'R-9:',
     'de': '    if (n < 0 || n + 1 > GL_TT_POOL_N) {',
     'para': '    if (n < 0 || n > GL_TT_POOL_N) {'},
    {'id': 'S4', 'o_que': 'as linhas de varredura nao tem limite (scanline_data)',
     'arquivo': TT, 'espera': 'R-9:',
     'de': '    if (result->w < 0 || (result->w * 2 + 1) > GL_TT_POOL_N) {',
     'para': '    if (result->w < 0) {'},
    {'id': 'S5', 'o_que': 'os contornos nao tem limite (Memwinding_lengths)',
     'arquivo': TT, 'espera': 'R-9:',
     'de': '    if (n > GL_TT_POOL_N) {\n        glTtRecusa(GL_TT_RECUSA_CONTORNOS);',
     'para': '    if (0) {\n        glTtRecusa(GL_TT_RECUSA_CONTORNOS);'},
]
