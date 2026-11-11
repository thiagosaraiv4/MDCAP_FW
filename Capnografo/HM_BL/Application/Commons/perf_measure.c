/**
 * @file perf_measure.c
 * @brief Performance metrics storage.
 */

#include "perf_measure.h"
#include "lvgl.h"
#include "src/display/lv_display_private.h"   /* inv_p, inv_areas, sync_areas */
#include "src/misc/lv_area_private.h"         /* lv_area_is_in */

perf_metrics_t g_perf = {0};

/* tools/bancada-desempenho.py le esta struct pela placa de 4 em 4 bytes, com
 * os deslocamentos tirados do .elf. Campo de outro tamanho abriria buraco de
 * alinhamento, e a leitura sairia plausivel e errada: o build para aqui. */
_Static_assert(sizeof(perf_metrics_t) == PERF_METRICS_WORDS * sizeof(uint32_t),
               "perf_metrics_t tem de ser so de uint32_t, sem buraco");

/* ---------------------------------------------------------------------------
 * Contadores de quadro da bancada 2 (11/11/2026)
 *
 * O que se quer saber e o que a TELA PEDE ao LVGL, e quanto custa o caminho
 * ate o desenho comecar. Sai tudo de eventos do display, sem tocar no LVGL:
 *
 *   INVALIDATE_AREA   chega a cada invalidacao aceita. Aqui se ve o estouro:
 *                     com LV_INV_BUF_SIZE areas guardadas, a proxima que nao
 *                     couber em nenhuma faz o LVGL jogar todas fora e guardar
 *                     a tela inteira (lv_refr.c, lv_inv_area).
 *   REFR_START        comeco da atualizacao; a lista das areas a copiar do
 *                     outro buffer ainda esta inteira.
 *   UPDATE_LAYOUT_COMPLETED   o primeiro depois do REFR_START e o da tela
 *                     ativa, que tem todas as paginas dentro.
 *   RENDER_START      so acontece se ha o que desenhar: e aqui que os numeros
 *                     do quadro sao gravados, para quadro vazio nao contar.
 * ------------------------------------------------------------------------- */
static uint32_t pdInicio;      /* perf_start() do REFR_START */
static uint32_t pdLayoutUs;    /* ate o fim do leiaute da tela ativa */
static uint32_t pdSyncPx;      /* pixels na lista de copia, vistos no REFR_START */
static bool     pdEmRefr;
static bool     pdLayoutVisto;

static void perfDisplayEvent(lv_event_t * e)
{
    lv_display_t * d = (lv_display_t *)lv_event_get_target(e);
    if(d == NULL) return;

    switch(lv_event_get_code(e)) {
        case LV_EVENT_INVALIDATE_AREA: {
            g_perf.inv_calls++;
            if(d->inv_p >= LV_INV_BUF_SIZE) {
                /* A mesma pergunta que o lv_inv_area faz logo depois: a area
                 * ja esta dentro de alguma guardada? Se nao, e o estouro. */
                const lv_area_t * a = (const lv_area_t *)lv_event_get_param(e);
                bool dentro = false;
                for(uint32_t i = 0; a != NULL && i < d->inv_p; i++) {
                    if(lv_area_is_in(a, &d->inv_areas[i], 0)) { dentro = true; break; }
                }
                if(!dentro) g_perf.inv_overflow++;
            }
            break;
        }
        case LV_EVENT_REFR_START: {
            pdInicio      = perf_start();
            pdEmRefr      = true;
            pdLayoutVisto = false;
            pdLayoutUs    = 0u;
            pdSyncPx      = 0u;
            lv_area_t * a;
            LV_LL_READ(&d->sync_areas, a) pdSyncPx += lv_area_get_size(a);
            break;
        }
        case LV_EVENT_UPDATE_LAYOUT_COMPLETED:
            if(pdEmRefr && !pdLayoutVisto) {
                pdLayoutVisto = true;
                pdLayoutUs    = perf_stop_us(pdInicio);
            }
            break;
        case LV_EVENT_RENDER_START: {
            if(!pdEmRefr) break;
            pdEmRefr = false;
            perf_note(&g_perf.pre_us, &g_perf.pre_max_us, perf_stop_us(pdInicio));
            perf_note(&g_perf.layout_us, &g_perf.layout_max_us, pdLayoutUs);
            perf_note(&g_perf.sync_px, &g_perf.sync_px_max, pdSyncPx);
            perf_note(&g_perf.inv_areas, &g_perf.inv_areas_max, d->inv_p);

            const int32_t w = lv_display_get_horizontal_resolution(d);
            const int32_t h = lv_display_get_vertical_resolution(d);
            bool inteira = false;
            for(uint32_t i = 0; i < d->inv_p; i++) {
                if(d->inv_area_joined[i]) continue;
                const lv_area_t * a = &d->inv_areas[i];
                g_perf.draw_px_sum += lv_area_get_size(a);
                if(lv_area_get_width(a) >= w && lv_area_get_height(a) >= h) inteira = true;
            }
            if(inteira) g_perf.full_frames++;
            break;
        }
        case LV_EVENT_REFR_READY:
            pdEmRefr = false;
            break;
        default:
            break;
    }
}

void perfDisplayAttach(struct _lv_display_t * disp)
{
    if(disp == NULL) return;
    /* Um registro por evento, e nao LV_EVENT_ALL, como no main.c. */
    lv_display_add_event_cb(disp, perfDisplayEvent, LV_EVENT_INVALIDATE_AREA, NULL);
    lv_display_add_event_cb(disp, perfDisplayEvent, LV_EVENT_REFR_START, NULL);
    lv_display_add_event_cb(disp, perfDisplayEvent, LV_EVENT_UPDATE_LAYOUT_COMPLETED, NULL);
    lv_display_add_event_cb(disp, perfDisplayEvent, LV_EVENT_RENDER_START, NULL);
    lv_display_add_event_cb(disp, perfDisplayEvent, LV_EVENT_REFR_READY, NULL);
}

#ifndef QT_SIM
void perfGpuWait(uint32_t ciclos)
{
    /* Em ciclos, com o resto guardado: uma espera dura dezenas de
     * microssegundos, e arredondar cada uma para baixo perderia boa parte da
     * soma em milhares de esperas por segundo. */
    static uint32_t resto;
    const uint32_t porUs = SystemCoreClock / 1000000U;
    if(porUs == 0u) return;
    g_perf.gpu_waits++;
    resto += ciclos;
    g_perf.gpu_wait_us_sum += resto / porUs;
    resto %= porUs;
    const uint32_t us = ciclos / porUs;
    if(us > g_perf.gpu_wait_max_us) g_perf.gpu_wait_max_us = us;
}
#else
void perfGpuWait(uint32_t ciclos) { (void)ciclos; }
#endif
