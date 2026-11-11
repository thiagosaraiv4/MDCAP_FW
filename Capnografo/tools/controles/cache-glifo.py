# Controles negativos do cache de glifo e de metrica da fonte TrueType
# (bancada de 10/11/2026).
# Uso: python tools/controle-negativo.py tools/controles/cache-glifo.py
FON = 'HM_BL/Application/Fonts/tt_font.c'

SABOTAGENS = [
    {'id': 'G1', 'o_que': 'a chave do bitmap esquece o corpo da fonte',
     'arquivo': FON, 'espera': 'cache de glifo: a letra repetida vem do cache',
     'de': '    const uint32_t key = ((uint32_t)tt_dsc->size << 24) | (unicode_letter & 0x00FFFFFFu);',
     'para': '    const uint32_t key = (1u << 24) | (unicode_letter & 0x00FFFFFFu);'},
    {'id': 'G2', 'o_que': 'o acerto copia do comeco da arena, e nao do lugar da letra',
     'arquivo': FON, 'espera': 'cache de glifo: a letra repetida sai igual',
     'de': '            lv_memcpy(draw_buf->data, &ttArena[hit->off], st * (uint32_t)hit->h);',
     'para': '            lv_memcpy(draw_buf->data, &ttArena[0], st * (uint32_t)hit->h);'},
    {'id': 'G3', 'o_que': 'a chave da metrica esquece o corpo da fonte',
     'arquivo': FON, 'espera': 'cache de glifo: a mesma letra em outro corpo',
     'de': '    const uint32_t key = ((uint32_t)d->size << 24) | (letter & 0x00FFFFFFu);',
     'para': '    const uint32_t key = (1u << 24) | (letter & 0x00FFFFFFu);'},
    {'id': 'G4', 'o_que': 'esvaziar zera a arena e deixa a tabela apontando para ela',
     'arquivo': FON, 'espera': 'cache de glifo: depois de esvaziar',
     'de': '        lv_memzero(ttSlots, sizeof(ttSlots));\n        ttArenaUsed = 0;\n        ttSlotsUsed = 0;\n        g_ttCacheFlushes++;',
     'para': '        ttArenaUsed = 0;\n        ttSlotsUsed = 0;\n        g_ttCacheFlushes++;'},
    {'id': 'G5', 'o_que': 'nada entra no cache: toda letra volta a ser rasterizada',
     'arquivo': FON, 'espera': 'cache de glifo: a letra repetida vem do cache',
     'de': '    ttCachePut(key, draw_buf->data, stride * (uint32_t)h, w, h);\n',
     'para': ''},
    {'id': 'G6', 'o_que': 'caixa diferente da pedida volta a ser desenhada',
     'arquivo': FON, 'espera': 'cache de glifo: caixa diferente',
     'de': '    if(w != (int)g_dsc->box_w || h != (int)g_dsc->box_h) return NULL;\n',
     'para': ''},
]
