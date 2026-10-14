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
    # 14/10/2026: a guarda de MemVertex, no glifo simples. O caso comeca com o
    # vetor quase cheio; sem a guarda, o "O" escreve umas dezenas de vertices
    # alem do fim. A do glifo composto continua sem caso nem sabotagem.
    {'id': 'S6', 'o_que': 'o glifo simples nao confere se cabe em MemVertex',
     'arquivo': TT, 'espera': 'R-9:',
     'de': '        if (m < 0 || MemHead + (uint32_t)m + 1u > GL_TT_POOL_N) {',
     'para': '        if (m < 0) {'},
    {'id': 'S7', 'o_que': 'a recusa de MemVertex e contada como de outro vetor',
     'arquivo': TT, 'espera': 'R-9:',
     'de': '        if (m < 0 || MemHead + (uint32_t)m + 1u > GL_TT_POOL_N) {\n            glTtRecusa(GL_TT_RECUSA_VERTICES);',
     'para': '        if (m < 0 || MemHead + (uint32_t)m + 1u > GL_TT_POOL_N) {\n            glTtRecusa(GL_TT_RECUSA_PONTOS);'},
    {'id': 'S8', 'o_que': 'o vetor de vertices nao volta a zero depois do glifo',
     'arquivo': TT, 'espera': 'R-9:',
     'de': '    MemHead = 0;',
     'para': ''},
]
