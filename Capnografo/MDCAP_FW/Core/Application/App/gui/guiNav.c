/**
 * @file guiNav.c
 * @brief Navegacao entre paginas, com transicao.
 */

#include "app.h"
#include "guiNav.h"

static void fadeExec(void * obj, int32_t v)
{
    lv_obj_set_style_opa((lv_obj_t *)obj, (lv_opa_t)v, 0);
}

void guiShowPage(lv_obj_t * page)
{
    lv_obj_t * scr = lv_screen_active();
    uint32_t n = lv_obj_get_child_count(scr);

    for(uint32_t i = 0; i < n; i++) {
        lv_obj_t * ch = lv_obj_get_child(scr, i);

        /* A StatusBar fica: e chrome permanente, e pisca-la a cada navegacao
         * faria a tela inteira parecer instavel. */
        if(ch == StatusBar) continue;

        if(ch == page) continue;

        lv_obj_add_flag(ch, LV_OBJ_FLAG_HIDDEN);
        /* Devolve a opacidade cheia ao esconder: se a pagina saiu no meio de um
         * fade, ela ficaria meio transparente na proxima vez que aparecesse. */
        lv_obj_set_style_opa(ch, LV_OPA_COVER, 0);
    }

    if(page == NULL) return;

    lv_anim_delete(page, fadeExec);

    lv_obj_set_style_opa(page, LV_OPA_TRANSP, 0);
    lv_obj_remove_flag(page, LV_OBJ_FLAG_HIDDEN);

    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, page);
    lv_anim_set_exec_cb(&a, fadeExec);
    lv_anim_set_values(&a, LV_OPA_TRANSP, LV_OPA_COVER);
    lv_anim_set_duration(&a, GUI_NAV_MS);
    /* ease-out: entra rapido e assenta. O design system proibe bounce e spring
     * explicitamente — em tela clinica, elastico e ruido. */
    lv_anim_set_path_cb(&a, lv_anim_path_ease_out);
    lv_anim_start(&a);
}
