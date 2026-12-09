/**
 * @file examList.c
 * @brief Tela de exames salvos e exportacao CSV (FW05, SW06).
 */

#include "app.h"
#include "examList.h"
#include "mdiTheme.h"
#include "guiNav.h"
#include "examStore.h"
#include "examFlow.h"
#include "calorimeter.h"
#include "calHome.h"
#include "i18n.h"
#include "calResults.h"
#include "examResults.h"

#include <time.h>

/* Era 6, o que cabia na tela sem rolagem — e exame alem do sexto simplesmente
 * sumia da listagem, sem aviso. Depois virou 32 com a lista rolavel, e o
 * problema mudou de forma em vez de acabar: com mais de 32 exames guardados os
 * mais antigos continuavam invisiveis, e desde que existe o botao de apagar
 * isso passou a significar memoria que nao ha como liberar. Medido no
 * simulador: 76 exames guardados, 32 visiveis, 44 inalcancaveis.
 *
 * Agora 32 e o tamanho da PAGINA, nao o teto do que existe. O custo em RAM
 * continua o mesmo (~2,6 KB de examInfo_t mais os widgets das linhas), porque
 * so uma pagina fica em memoria de cada vez. */
#define MAX_ROWS  EXAM_PAGE_MAX
#define ROW_H     52
#define ROW_W     740
#define ROW_PAD   12

/* A linha tem DUAS etiquetas, e a razao e o nome do paciente: ele vai a 49
 * caracteres e antes empurrava tudo que vinha depois dele para fora dos 740 px
 * -- inclusive a duracao, sem reticencia nenhuma, porque o botao corta o que
 * passa da borda. Quem tem nome curto via a linha inteira; quem tem nome longo
 * via uma linha que parecia terminar ali.
 *
 * Agora o que varia (data, hora, nome) fica a esquerda e ganha reticencia; o
 * que e sempre curto e sempre importante (tipo, modo, duracao) fica a direita,
 * ancorado na borda. Nome comprido passa a encurtar a si mesmo, e nao ao
 * resto. */
#define META_W    (ROW_W / 2)

/* A borda do botao consome largura util, e NAO e constante: a linha
 * selecionada engrossa de 1 para 2 px de cada lado. Medido, nao suposto -- o
 * teste de geometria falhou por exatamente 2 px na primeira tentativa, com
 * btn 24..763, main 37..382 e meta 381..750.
 *
 * Descontar sempre o valor MAIOR faz a conta valer nos dois estados. Quem
 * mexer na borda selecionada tem de mexer aqui junto. */
#define ROW_BORDER 2
#define MAIN_W    (ROW_W - ROW_PAD * 2 - META_W - ROW_BORDER * 2)
#define LIST_Y    56
/* Termina acima do rotulo de status, que fica em BOTTOM_LEFT -84 e ocupa a
 * faixa 336..356 da pagina. Com 300 a lista invadia essa faixa e a mensagem
 * "Exportado: ..." saia por baixo das linhas — a confirmacao da acao ficava
 * invisivel justamente depois de exportar. */
#define LIST_H    268

lv_obj_t * wd_examListPage;

static lv_obj_t * rowBtn[MAX_ROWS];
static lv_obj_t * rowLabel[MAX_ROWS];   /**< data, hora e nome */
static lv_obj_t * rowMeta[MAX_ROWS];    /**< tipo, modo e duracao */
static examInfo_t rows[MAX_ROWS];
static uint32_t   rowCount;
static uint32_t   total;
static uint32_t   pageFirst;      /**< indice do primeiro exame da pagina */
static int        selected = -1;

static lv_obj_t * wd_list;
static lv_obj_t * lb_title;
static lv_obj_t * bt_prev;
static lv_obj_t * bt_next;
static lv_obj_t * lb_prev;
static lv_obj_t * lb_next;
static lv_obj_t * lb_page;
static lv_obj_t * lb_back;
static lv_obj_t * lb_status;
static lv_obj_t * bt_export;
static lv_obj_t * lb_export;
static lv_obj_t * bt_delete;
static lv_obj_t * bt_open;
static lv_obj_t * lb_open;
static lv_obj_t * lb_delete;

/* Confirmacao de apagar. Painel, e nao dois toques no mesmo botao: apagar exame
 * de paciente nao pode acontecer por toque repetido sem querer, e acao
 * destrutiva tem de dizer O QUE vai sumir antes de sumir. */
static lv_obj_t * wd_scrim;
static lv_obj_t * wd_confirm;

/* O exame que a confirmacao NOMEIA, capturado no momento de perguntar.
 *
 * Nao se pode apagar rows[selected] na hora do confirmar: o painel nao cobre a
 * pagina toda, entao sobrava faixa de linha clicavel dos dois lados dele. Dava
 * para abrir a confirmacao num exame, tocar noutro por tras, confirmar, e
 * apagar um exame diferente do que o painel dizia. A captura mostrou as linhas
 * aparecendo ao lado do painel. */
static uint32_t   confirmId;
static lv_obj_t * lb_confirmAsk;
static lv_obj_t * lb_confirmWarn;
static lv_obj_t * lb_confirmWarnSub;
static lv_obj_t * lb_confirmNo;
static lv_obj_t * lb_confirmYes;

/* O cartao do exame: nome em destaque e tres pares rotulo/valor embaixo.
 *
 * Era UM rotulo de duas linhas montado com formatMain/formatMeta, a mesma
 * frase da linha da lista. O desenho do William separa em campos — e a
 * separacao ajuda quem confirma: "Duracao 2 h" se le sem procurar numa frase
 * qual dos numeros e a duracao. */
enum { CF_WHEN, CF_TYPE, CF_DUR, CF_FIELDS };
static lv_obj_t * lb_confirmName;
static lv_obj_t * lb_cfTag[CF_FIELDS];
static lv_obj_t * lb_cfVal[CF_FIELDS];

static void refreshSelection(void)
{
    for(uint32_t i = 0; i < MAX_ROWS; i++) {
        bool sel = ((int)i == selected);
        lv_obj_set_style_bg_color(rowBtn[i], sel ? COL_BG_SURFACE : COL_BG_PANEL, 0);
        lv_obj_set_style_border_color(rowBtn[i], sel ? COL_ACCENT : COL_BORDER, 0);
        lv_obj_set_style_border_width(rowBtn[i], sel ? 2 : 1, 0);
    }

    /* Exportar so faz sentido com exame escolhido. Desabilitado de verdade e
     * nao apenas apagado, pela mesma razao do "Iniciar teste" da calibracao. */
    bool on = (selected >= 0);
    /* Exame ilegivel (revisao de 24/11/2026, B-2): nao ha o que abrir nem
     * exportar, so apagar. */
    bool abre = on && rows[selected].unreadable == 0u;
    if(abre) lv_obj_remove_state(bt_export, LV_STATE_DISABLED);
    else     lv_obj_add_state(bt_export, LV_STATE_DISABLED);
    lv_obj_set_style_bg_color(bt_export, abre ? COL_ACCENT : COL_BG_PANEL, 0);
    lv_obj_set_style_text_color(lb_export, abre ? COL_ON_ACCENT : COL_TEXT_TER, 0);

    if(abre) lv_obj_remove_state(bt_open, LV_STATE_DISABLED);
    else     lv_obj_add_state(bt_open, LV_STATE_DISABLED);
    lv_obj_set_style_text_color(lb_open, abre ? COL_TEXT : COL_TEXT_TER, 0);
    lv_obj_set_style_border_color(bt_open, abre ? COL_BORDER : COL_BG_PANEL, 0);

    /* Apagar segue a mesma regra, mas nunca ganha a cor de acao principal: o
     * botao mais chamativo da tela nao pode ser o destrutivo. */
    if(on) lv_obj_remove_state(bt_delete, LV_STATE_DISABLED);
    else   lv_obj_add_state(bt_delete, LV_STATE_DISABLED);
    lv_obj_set_style_border_color(bt_delete, on ? COL_ALARM : COL_BORDER, 0);
    lv_obj_set_style_text_color(lb_delete, on ? COL_ALARM : COL_TEXT_TER, 0);
}

static void statusMsg(strId_t id, lv_color_t col)
{
    lv_label_set_text(lb_status, TXT(id));
    lv_obj_set_style_text_color(lb_status, col, 0);
}

/* Habilita/desabilita as setas e escreve "1-32 de 76".
 *
 * O rotulo mostra a FAIXA e o total, nao "pagina 1 de 3": quem procura um exame
 * pensa em "o quinquagesimo mais recente", nao em numero de pagina. E o total
 * na tela e a unica pista de que existe mais coisa guardada do que se ve. */
static void refreshPager(void)
{
    bool prevOn = (pageFirst > 0);
    bool nextOn = (pageFirst + rowCount < total);

    if(prevOn) lv_obj_remove_state(bt_prev, LV_STATE_DISABLED);
    else       lv_obj_add_state(bt_prev, LV_STATE_DISABLED);
    if(nextOn) lv_obj_remove_state(bt_next, LV_STATE_DISABLED);
    else       lv_obj_add_state(bt_next, LV_STATE_DISABLED);

    lv_obj_set_style_text_color(lb_prev, prevOn ? COL_TEXT : COL_TEXT_TER, 0);
    lv_obj_set_style_text_color(lb_next, nextOn ? COL_TEXT : COL_TEXT_TER, 0);
    lv_obj_set_style_border_color(bt_prev, prevOn ? COL_BORDER : COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_next, nextOn ? COL_BORDER : COL_BG_PANEL, 0);

    if(total == 0) {
        lv_label_set_text(lb_page, "");
        return;
    }
    lv_label_set_text_fmt(lb_page, "%u-%u %s %u",
                          (unsigned)(pageFirst + 1),
                          (unsigned)(pageFirst + rowCount),
                          TXT(STR_OF), (unsigned)total);
}

static void fillPage(void);

static void pageEvent(lv_event_t * e)
{
    /* Passo de uma pagina inteira. Guardado no user_data como inteiro com
     * sinal: -1 volta, +1 avanca. */
    int dir = (int)(intptr_t)lv_event_get_user_data(e);

    if(dir < 0) {
        if(pageFirst == 0) return;
        pageFirst = (pageFirst >= MAX_ROWS) ? pageFirst - MAX_ROWS : 0;
    }
    else {
        if(pageFirst + rowCount >= total) return;
        pageFirst += MAX_ROWS;
    }

    /* Selecao nao sobrevive a troca de pagina: o indice apontaria para outro
     * exame, e apagar o errado e exatamente o que a confirmacao existe para
     * evitar. */
    selected = -1;
    fillPage();
}

static void rowEvent(lv_event_t * e)
{
    lv_obj_t * t = lv_event_get_target(e);
    for(uint32_t i = 0; i < rowCount; i++) {
        if(rowBtn[i] == t) { selected = (int)i; break; }
    }
    refreshSelection();
}

/* Volta para quem abriu: tela inicial ou monitoracao, conforme o caminho.
 * Era fixo em loadCalorimeterScreen(), o que jogava na monitoracao mesmo quem
 * tinha entrado pelo cartao "Exames" da tela inicial. */
static void backEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    if(guiCanGoBack()) guiBack();
    else               loadCalHomeScreen();
}

static void openEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    if(selected < 0 || rows[selected].unreadable) return;
    loadCalResultsScreenFor(rows[selected].id);
}

static void exportEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    if(selected < 0 || rows[selected].unreadable) return;

    /* Nome com o id do exame: dois exames do mesmo paciente no mesmo dia nao
     * podem se sobrescrever no pendrive. */
    char path[64];
    lv_snprintf(path, sizeof(path), "/exame-%06u.csv", (unsigned)rows[selected].id);

    /* Pelo examResults e nao pelo examStore: e ele que sabe qual janela de
     * media entra no arquivo, e que a janela tem de ser a DESTE exame. */
    if(examResultsExportCsv(rows[selected].id, path)) {
        /* Mostra so o nome do arquivo: o caminho completo do simulador nao
         * cabe na linha e nao diz nada ao operador. */
        lv_label_set_text_fmt(lb_status, "%s: %s", TXT(STR_EXPORTED), path + 1);
        lv_obj_set_style_text_color(lb_status, COL_OK, 0);
    }
    else {
        /* Mensagem diz o que fazer, nao so que falhou (regra de conteudo do
         * design system: alarmes e erros sao literais e acionaveis). */
        lv_label_set_text(lb_status, TXT(STR_EXPORT_FAIL));
        lv_obj_set_style_text_color(lb_status, COL_ALARM, 0);
    }
}

/* ----- apagar ----- */

static void confirmCloseEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    lv_obj_add_flag(wd_confirm, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(wd_scrim,   LV_OBJ_FLAG_HIDDEN);
}

/* Duracao legivel em qualquer escala.
 *
 * O modo continuo vai a dias, e a conta antiga -- minutos sempre -- mostrava
 * "5760 min" para um exame de quatro dias. E um numero certo que ninguem le, e
 * era metade do item 10: o operador tinha de dividir de cabeca para saber se
 * estava olhando um exame pontual ou um continuo.
 *
 * O minuto so aparece junto da hora quando existe, e a hora junto do dia pela
 * mesma razao: "3 h 0 min" e ruido. */
void examListFormatDuration(uint32_t seconds, char * buf, uint32_t len)
{
    if(seconds < 60u) {
        lv_snprintf(buf, len, "%u %s", (unsigned)seconds, TXT(STR_SEC_SHORT));
    }
    else if(seconds < 3600u) {
        lv_snprintf(buf, len, "%u %s", (unsigned)(seconds / 60u), TXT(STR_MIN_SHORT));
    }
    else if(seconds < 86400u) {
        unsigned h = (unsigned)(seconds / 3600u);
        unsigned m = (unsigned)((seconds % 3600u) / 60u);
        if(m) lv_snprintf(buf, len, "%u %s %u %s", h, TXT(STR_HOUR_SHORT),
                                                   m, TXT(STR_MIN_SHORT));
        else  lv_snprintf(buf, len, "%u %s", h, TXT(STR_HOUR_SHORT));
    }
    else {
        unsigned d = (unsigned)(seconds / 86400u);
        unsigned h = (unsigned)((seconds % 86400u) / 3600u);
        if(h) lv_snprintf(buf, len, "%u %s %u %s", d, TXT(STR_DAY_SHORT),
                                                   h, TXT(STR_HOUR_SHORT));
        else  lv_snprintf(buf, len, "%u %s", d, TXT(STR_DAY_SHORT));
    }
}

/* Quantos segundos ESTE exame durou.
 *
 * O intervalo vem do exame e nao do ajuste corrente -- o examInfo_t o carrega
 * desde 14/08/2026, porque mudar o intervalo nos Ajustes fazia a lista mentir
 * sobre tudo que ja estava gravado.
 *
 * A conta passa por 64 bits no meio: multiplicar antes de dividir preserva
 * intervalo abaixo de um segundo, se algum dia existir, e o produto de um exame
 * de dias por um intervalo grande passa de 32 bits. */
static uint32_t examSeconds(const examInfo_t * r)
{
    return (uint32_t)(((uint64_t)r->sampleCount * r->sampleIntervalMs) / 1000u);
}

static void formatMain(const examInfo_t * r, char * buf, uint32_t len)
{
    struct tm tmv;
    char hora[16];
    const char * nome = r->patientName[0] ? r->patientName : TXT(STR_UNIDENTIFIED);
    /* Cabecalho ilegivel (B-2, 24/11/2026): nao se sabe data nem nome. */
    if(r->unreadable) {
        lv_snprintf(buf, len, "%s", TXT(r->unreadable == EXAM_UNREADABLE_NEWER ? STR_EXAM_NEWER
                                                                               : STR_EXAM_DAMAGED));
        return;
    }
    /* Exame comecado com o relogio sem hora (R16-11, decisao D-15) tem inicio 0,
     * e a conversao recusa e zera a struct: a linha saia "00/01/1900 00:00". */
    if(!appLocalTimeFromEpoch(r->startEpoch, &tmv)) {
        lv_snprintf(buf, len, "%s   %s", TXT(STR_NO_DATE), nome);
        return;
    }
    appFormatClock(&tmv, hora, sizeof(hora), false);
    lv_snprintf(buf, len, "%02d/%02d/%04d %s   %s",
                tmv.tm_mday, tmv.tm_mon + 1, tmv.tm_year + 1900, hora, nome);
}

static void formatMeta(const examInfo_t * r, char * buf, uint32_t len)
{
    char dur[24];
    if(r->unreadable) {
        lv_snprintf(buf, len, "%s", TXT(STR_ONLY_DELETE));
        return;
    }
    examListFormatDuration(examSeconds(r), dur, sizeof(dur));
    /* O interrompido diz que e (R16-07, decisao D-14): o arquivo de um exame que
     * o reinicio cortou era igual ao de um completo. Mesma cor da linha: a
     * palavra basta, e cor nova ali seria um par de contraste sem medida. */
    lv_snprintf(buf, len, "%s   %s   %s%s%s",
                TXT(r->examType == (uint16_t)EXAM_CONTINUOUS ? STR_TYPE_CONT
                                                            : STR_TYPE_SPOT),
                TXT(r->testMode == 0 ? STR_MODE_VENT : STR_MODE_SPONT),
                dur, r->interrupted ? "   " : "", r->interrupted ? TXT(STR_INTERRUPTED) : "");
}

static void deleteAskEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    if(selected < 0) return;

    /* Repete na confirmacao QUAL exame sai. A lista rola: quem confirma pode
     * ja nao estar vendo a linha que escolheu. */
    confirmId = rows[selected].id;
    /* Monta do DADO e nao do texto da etiqueta: a da esquerda tem reticencia,
     * e confirmar "apagar Maria Apareci..." e pior do que nao repetir nada.
     * O nome aqui quebra linha em vez de cortar, entao cabe inteiro. */
    const examInfo_t * r = &rows[selected];
    if(r->unreadable) {
        /* B-2 (24/11/2026): do ilegivel nao ha nome, data nem duracao para
         * repetir; a confirmacao diz o que ele e. */
        lv_label_set_text(lb_confirmName, TXT(r->unreadable == EXAM_UNREADABLE_NEWER ? STR_EXAM_NEWER
                                                                                     : STR_EXAM_DAMAGED));
        for(int i = 0; i < CF_FIELDS; i++) lv_label_set_text(lb_cfVal[i], "-");
        lv_obj_remove_flag(wd_scrim,   LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(wd_confirm, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    lv_label_set_text(lb_confirmName,
                      r->patientName[0] ? r->patientName : TXT(STR_UNIDENTIFIED));

    struct tm tmv;
    char hora[16];
    if(appLocalTimeFromEpoch(r->startEpoch, &tmv)) {
        appFormatClock(&tmv, hora, sizeof(hora), false);
        lv_label_set_text_fmt(lb_cfVal[CF_WHEN], "%02d/%02d/%04d  %s",
                              tmv.tm_mday, tmv.tm_mon + 1, tmv.tm_year + 1900, hora);
    }
    else {
        lv_label_set_text(lb_cfVal[CF_WHEN], TXT(STR_NO_DATE));   /* D-15, como a linha */
    }

    /* Tipo e modo juntos, como no desenho ("Continuo espontaneo"), mas com o
     * ponto no meio: juntar as duas palavras em minuscula exigiria rebaixar a
     * inicial de uma string traduzida, e isso quebra no primeiro idioma cuja
     * palavra comece com letra acentuada. */
    lv_label_set_text_fmt(lb_cfVal[CF_TYPE], "%s \xC2\xB7 %s",
                          TXT(r->examType == (uint16_t)EXAM_CONTINUOUS ? STR_TYPE_CONT
                                                                      : STR_TYPE_SPOT),
                          TXT(r->testMode == 0 ? STR_MODE_VENT : STR_MODE_SPONT));

    char dur[24];
    examListFormatDuration(examSeconds(r), dur, sizeof(dur));
    lv_label_set_text(lb_cfVal[CF_DUR], dur);
    lv_obj_remove_flag(wd_scrim,   LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(wd_confirm, LV_OBJ_FLAG_HIDDEN);
}

static void deleteDoEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    lv_obj_add_flag(wd_confirm, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(wd_scrim,   LV_OBJ_FLAG_HIDDEN);
    if(confirmId == 0) return;

    uint32_t id = confirmId;

    /* O retorno E lido, nos dois ramos. Foi retorno descartado que deixou tres
     * defeitos calados no caminho de gravar exame. */
    if(!examStoreDelete(id)) {
        /* Duas recusas possiveis, e elas pedem acoes diferentes: exame em
         * gravacao se resolve finalizando, falha de memoria nao. Dizer so
         * "falhou" mandaria metade das pessoas tentar a coisa errada. */
        statusMsg(examStoreRecordingId() == id ? STR_DELETE_BUSY
                                               : STR_DELETE_FAIL, COL_ALARM);
        return;
    }
    examFlowNotifyDeleted(id);

    /* Recarrega do armazenamento em vez de so esconder a linha: a tela passa a
     * mostrar o que existe, nao o que se supoe que exista. fillPage e nao
     * loadExamListScreen — apagar nao pode jogar de volta na primeira pagina
     * quem estava limpando as antigas na terceira. */
    selected = -1;
    fillPage();
    statusMsg(STR_DELETED, COL_OK);
}

static void buildConfirmPanel(void)
{
    /* Veu por cima da pagina inteira: escurece o que esta atras e, por ser
     * clicavel, engole o toque que chegaria nas linhas. Sem ele o painel
     * parece modal e nao e. */
    wd_scrim = lv_obj_create(wd_examListPage);
    lv_obj_set_size(wd_scrim, 800, SCR_H);
    lv_obj_set_pos(wd_scrim, 0, 0);
    lv_obj_remove_flag(wd_scrim, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(wd_scrim, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(wd_scrim, COL_BG_APP, 0);
    lv_obj_set_style_bg_opa(wd_scrim, LV_OPA_70, 0);
    lv_obj_set_style_border_width(wd_scrim, 0, 0);
    lv_obj_set_style_radius(wd_scrim, 0, 0);
    lv_obj_add_flag(wd_scrim, LV_OBJ_FLAG_HIDDEN);

    /* Geometria do desenho do William (HM_BL/Docs/desenho-william/
     * 03-apagar-exame.jpg): 600x356, com o topo em y=62 da TELA — que e y=22
     * da pagina, abaixo da barra de status. O desenho escurece a barra junto;
     * aqui ela fica acesa, porque a faixa de alarme mora nela e a IEC
     * 60601-1-8 quer o sinalizador visivel com qualquer coisa aberta. */
    wd_confirm = lv_obj_create(wd_examListPage);
    lv_obj_set_size(wd_confirm, 600, 356);
    lv_obj_align(wd_confirm, LV_ALIGN_TOP_MID, 0, 22);
    lv_obj_remove_flag(wd_confirm, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(wd_confirm, COL_BG_SURFACE, 0);
    /* Borda discreta, e nao vermelha como era: quem carrega o perigo e o
     * botao de apagar e a faixa ambar. Vermelho em volta de tudo dilui os dois. */
    lv_obj_set_style_border_color(wd_confirm, COL_BORDER, 0);
    lv_obj_set_style_border_width(wd_confirm, 1, 0);
    lv_obj_set_style_radius(wd_confirm, 12, 0);
    lv_obj_set_style_pad_all(wd_confirm, 0, 0);
    lv_obj_add_flag(wd_confirm, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t * ic = lv_label_create(wd_confirm);
    lv_label_set_text(ic, ICON_TRASH);
    lv_obj_set_style_text_font(ic, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(ic, COL_TEXT, 0);
    lv_obj_set_pos(ic, 36, 30);

    lb_confirmAsk = lv_label_create(wd_confirm);
    lv_obj_set_style_text_font(lb_confirmAsk, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_confirmAsk, COL_TEXT, 0);
    lv_obj_set_pos(lb_confirmAsk, 72, 30);

    /* ----- o cartao do exame ----- */
    lv_obj_t * card = lv_obj_create(wd_confirm);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(card, 550, 118);
    lv_obj_set_pos(card, 25, 76);
    lv_obj_set_style_bg_color(card, COL_BG_PANEL, 0);
    lv_obj_set_style_border_width(card, 0, 0);
    lv_obj_set_style_radius(card, 10, 0);
    lv_obj_set_style_pad_all(card, 0, 0);

    lb_confirmName = lv_label_create(card);
    lv_obj_set_width(lb_confirmName, 510);
    /* Uma linha: com altura automatica o LONG_DOT quebra, e a segunda linha
     * cobriria as etiquetas de baixo (revisao de 08/12/2026). */
    lv_obj_set_height(lb_confirmName, lv_font_get_line_height(&lv_font_tt_20));
    lv_label_set_long_mode(lb_confirmName, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(lb_confirmName, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_confirmName, COL_TEXT, 0);
    lv_obj_set_pos(lb_confirmName, 20, 16);

    /* As tres colunas nas posicoes do desenho. Largura fixa com reticencia:
     * "Continuo · Espontaneo" em espanhol e a mais longa, e nao pode empurrar
     * a duracao para fora do cartao. */
    static const lv_coord_t cfX[CF_FIELDS] = {  20, 226, 430 };
    static const lv_coord_t cfW[CF_FIELDS] = { 196, 196, 100 };
    for(int i = 0; i < CF_FIELDS; i++) {
        lb_cfTag[i] = lv_label_create(card);
        lv_obj_set_style_text_font(lb_cfTag[i], &lv_font_tt_14, 0);
        lv_obj_set_style_text_color(lb_cfTag[i], COL_TEXT_SEC, 0);
        lv_obj_set_pos(lb_cfTag[i], cfX[i], 56);

        lb_cfVal[i] = lv_label_create(card);
        lv_obj_set_size(lb_cfVal[i], cfW[i], 22);
        lv_label_set_long_mode(lb_cfVal[i], LV_LABEL_LONG_DOT);
        lv_obj_set_style_text_font(lb_cfVal[i], &lv_font_tt_16, 0);
        lv_obj_set_style_text_color(lb_cfVal[i], COL_TEXT, 0);
        lv_obj_set_pos(lb_cfVal[i], cfX[i], 80);
    }

    /* ----- a faixa de irreversibilidade -----
     *
     * Ambar SOLIDO com tinta de papel ON_*, e nao ambar translucido com texto
     * normal por cima: translucido e cor que nenhuma checagem de contraste
     * enxerga (depende do que esta atras), e foi por tinta sobre preenchimento
     * que o A-04 achou dez sitios reprovados.
     *
     * Ambar ESCURO com tinta BRANCA, como no desenho, desde 22/09/2026 (pedido
     * do William). Ate ali era o ambar claro da paleta com tinta preta: branco
     * sobre ele dava 2,47. O preco, em deuteranopia, esta em mdiTheme.c. */
    lv_obj_t * band = lv_obj_create(wd_confirm);
    lv_obj_remove_flag(band, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_size(band, 550, 48);
    lv_obj_set_pos(band, 25, 216);
    lv_obj_set_style_bg_color(band, COL_WARN_DEEP, 0);
    lv_obj_set_style_border_width(band, 0, 0);
    lv_obj_set_style_radius(band, 6, 0);
    lv_obj_set_style_pad_all(band, 0, 0);

    lv_obj_t * icW = lv_label_create(band);
    lv_label_set_text(icW, ICON_ATTENTION);
    lv_obj_set_style_text_font(icW, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(icW, COL_ON_DEEP, 0);
    lv_obj_align(icW, LV_ALIGN_LEFT_MID, 12, 0);

    lb_confirmWarn = lv_label_create(band);
    lv_obj_set_style_text_font(lb_confirmWarn, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_confirmWarn, COL_ON_DEEP, 0);
    lv_obj_set_pos(lb_confirmWarn, 46, 4);

    lb_confirmWarnSub = lv_label_create(band);
    lv_obj_set_width(lb_confirmWarnSub, 494);
    lv_label_set_long_mode(lb_confirmWarnSub, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(lb_confirmWarnSub, &lv_font_tt_14, 0);
    lv_obj_set_style_text_color(lb_confirmWarnSub, COL_ON_DEEP, 0);
    lv_obj_set_pos(lb_confirmWarnSub, 46, 25);

    /* Cancelar a esquerda, neutro; apagar a direita, vermelho. Quem so quer
     * fechar o painel acerta sem ler; quem vai apagar precisa mirar. Os dois
     * com a mesma largura, como no desenho: o tamanho nao pode ser a pista de
     * qual e qual — a cor e o lado ja sao. */
    lv_obj_t * btNo = lv_button_create(wd_confirm);
    lv_obj_set_size(btNo, 266, 48);
    lv_obj_set_pos(btNo, 25, 288);
    lv_obj_set_style_radius(btNo, 8, 0);
    lv_obj_set_style_bg_color(btNo, COL_BG_SURFACE, 0);
    lv_obj_set_style_border_color(btNo, COL_BORDER, 0);
    lv_obj_set_style_border_width(btNo, 1, 0);
    lb_confirmNo = lv_label_create(btNo);
    lv_obj_set_style_text_font(lb_confirmNo, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_confirmNo, COL_TEXT, 0);
    lv_obj_center(lb_confirmNo);
    lv_obj_add_event_cb(btNo, confirmCloseEvent, LV_EVENT_CLICKED, NULL);

    lv_obj_t * btYes = lv_button_create(wd_confirm);
    lv_obj_set_size(btYes, 266, 48);
    lv_obj_set_pos(btYes, 309, 288);
    lv_obj_set_style_radius(btYes, 6, 0);
    lv_obj_set_style_bg_color(btYes, COL_ALARM, 0);
    lb_confirmYes = lv_label_create(btYes);
    lv_obj_set_style_text_font(lb_confirmYes, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_confirmYes, COL_ON_ALARM, 0);
    lv_obj_center(lb_confirmYes);
    lv_obj_add_event_cb(btYes, deleteDoEvent, LV_EVENT_CLICKED, NULL);
}

lv_obj_t * examListRow(uint32_t i)      { return i < MAX_ROWS ? rowBtn[i] : NULL; }
lv_obj_t * examListDeleteButton(void)   { return bt_delete; }
lv_obj_t * examListOpenButton(void)     { return bt_open; }
lv_obj_t * examListExportButton(void)   { return bt_export; }
lv_obj_t * examListConfirmPanel(void)   { return wd_confirm; }
lv_obj_t * examListConfirmYes(void)     { return lb_confirmYes; }
lv_obj_t * examListConfirmNo(void)      { return lb_confirmNo; }
lv_obj_t * examListConfirmWarn(void)    { return lb_confirmWarn; }
lv_obj_t * examListStatus(void)         { return lb_status; }
uint32_t   examListRowCount(void)       { return rowCount; }
uint32_t   examListRowId(uint32_t i)     { return i < rowCount ? rows[i].id : 0; }
lv_obj_t * examListRowMeta(uint32_t i)   { return i < MAX_ROWS ? rowMeta[i] : NULL; }
lv_obj_t * examListRowLabel(uint32_t i)  { return i < MAX_ROWS ? rowLabel[i] : NULL; }
lv_obj_t * examListConfirmWhen(void)     { return lb_cfVal[CF_WHEN]; }
lv_obj_t * examListPrevButton(void)      { return bt_prev; }
lv_obj_t * examListNextButton(void)      { return bt_next; }
lv_obj_t * examListPageLabel(void)       { return lb_page; }
uint32_t   examListPageFirst(void)       { return pageFirst; }

void examListInit(void)
{
    wd_examListPage = lv_obj_create(lv_screen_active());
    lv_obj_set_size(wd_examListPage, 800, SCR_H);
    lv_obj_set_pos(wd_examListPage, 0, SCR_Y0);
    lv_obj_remove_flag(wd_examListPage, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(wd_examListPage, COL_BG_APP, 0);
    lv_obj_set_style_border_width(wd_examListPage, 0, 0);
    lv_obj_set_style_radius(wd_examListPage, 0, 0);
    lv_obj_set_style_pad_all(wd_examListPage, 0, 0);
    lv_obj_add_flag(wd_examListPage, LV_OBJ_FLAG_HIDDEN);

    lb_title = lv_label_create(wd_examListPage);
    lv_obj_set_style_text_font(lb_title, &lv_font_tt_28, 0);
    lv_obj_set_style_text_color(lb_title, COL_TEXT, 0);
    lv_obj_align(lb_title, LV_ALIGN_TOP_LEFT, 24, 14);

    /* Paginador no cabecalho: o rodape ja esta cheio com Voltar, Apagar e
     * Exportar, e apertar mais um par de botoes la deixaria alvos menores que
     * TOUCH_MIN. */
    bt_next = lv_button_create(wd_examListPage);
    lv_obj_set_size(bt_next, 56, TOUCH_MIN);
    lv_obj_align(bt_next, LV_ALIGN_TOP_RIGHT, -24, 6);
    lv_obj_set_style_radius(bt_next, 6, 0);
    lv_obj_set_style_bg_color(bt_next, COL_BG_PANEL, 0);
    lv_obj_set_style_border_width(bt_next, 1, 0);
    lb_next = lv_label_create(bt_next);
    lv_obj_set_style_text_font(lb_next, &lv_font_tt_20, 0);
    lv_obj_center(lb_next);
    lv_obj_add_event_cb(bt_next, pageEvent, LV_EVENT_CLICKED, (void *)(intptr_t)1);

    bt_prev = lv_button_create(wd_examListPage);
    lv_obj_set_size(bt_prev, 56, TOUCH_MIN);
    lv_obj_align(bt_prev, LV_ALIGN_TOP_RIGHT, -88, 6);
    lv_obj_set_style_radius(bt_prev, 6, 0);
    lv_obj_set_style_bg_color(bt_prev, COL_BG_PANEL, 0);
    lv_obj_set_style_border_width(bt_prev, 1, 0);
    lb_prev = lv_label_create(bt_prev);
    lv_obj_set_style_text_font(lb_prev, &lv_font_tt_20, 0);
    lv_obj_center(lb_prev);
    lv_obj_add_event_cb(bt_prev, pageEvent, LV_EVENT_CLICKED, (void *)(intptr_t)-1);

    lb_page = lv_label_create(wd_examListPage);
    lv_obj_set_style_text_font(lb_page, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_page, COL_TEXT_SEC, 0);
    lv_obj_align(lb_page, LV_ALIGN_TOP_RIGHT, -152, 18);

    /* Container rolavel: as linhas eram posicionadas direto na pagina, entao a
     * setima em diante caia por baixo dos botoes ou fora da tela. */
    wd_list = lv_obj_create(wd_examListPage);
    lv_obj_set_size(wd_list, 752, LIST_H);
    lv_obj_set_pos(wd_list, 24, LIST_Y);
    lv_obj_set_style_bg_opa(wd_list, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(wd_list, 0, 0);
    lv_obj_set_style_pad_all(wd_list, 0, 0);
    lv_obj_set_style_pad_row(wd_list, 4, 0);
    lv_obj_set_flex_flow(wd_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_scroll_dir(wd_list, LV_DIR_VER);
    /* Rolagem por linha inteira: parar no meio de um exame deixa duas metades
     * na tela e nenhuma legivel. */
    lv_obj_set_scroll_snap_y(wd_list, LV_SCROLL_SNAP_START);
    lv_obj_set_style_bg_color(wd_list, COL_ACCENT, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(wd_list, LV_OPA_60, LV_PART_SCROLLBAR);
    lv_obj_set_style_width(wd_list, 6, LV_PART_SCROLLBAR);

    for(uint32_t i = 0; i < MAX_ROWS; i++) {
        rowBtn[i] = lv_button_create(wd_list);
        lv_obj_set_size(rowBtn[i], ROW_W, ROW_H);
        /* Sem preenchimento proprio: o botao do tema traz o dele, e ai
         * MAIN_W + META_W + as duas folgas nao cabiam mais na area interna --
         * as duas etiquetas se sobrepunham por alguns pixels. Com 0 aqui, a
         * conta das larguras acima e exatamente a largura util, e o teste de
         * geometria pode afirmar isso em vez de torcer. */
        lv_obj_set_style_pad_all(rowBtn[i], 0, 0);
        lv_obj_set_style_radius(rowBtn[i], 6, 0);
        lv_obj_set_style_bg_color(rowBtn[i], COL_BG_PANEL, 0);
        lv_obj_set_style_border_color(rowBtn[i], COL_BORDER, 0);
        lv_obj_set_style_border_width(rowBtn[i], 1, 0);
        lv_obj_add_event_cb(rowBtn[i], rowEvent, LV_EVENT_CLICKED, NULL);

        rowLabel[i] = lv_label_create(rowBtn[i]);
        lv_obj_set_width(rowLabel[i], MAIN_W);
        /* Reticencia em vez de corte: nome longo passa a DIZER que foi
         * encurtado. Cortado na borda do botao, ele so parecia acabar. E so
         * funciona com altura de UMA linha: com altura automatica o LONG_DOT
         * quebra a linha em vez de cortar (nome de 49 letras, 08/12/2026). O
         * nome e o fim do texto, entao a data e a hora ficam inteiras. */
        lv_obj_set_height(rowLabel[i], lv_font_get_line_height(&lv_font_tt_20));
        lv_label_set_long_mode(rowLabel[i], LV_LABEL_LONG_DOT);
        lv_obj_set_style_text_font(rowLabel[i], &lv_font_tt_20, 0);
        lv_obj_set_style_text_color(rowLabel[i], COL_TEXT, 0);
        lv_obj_align(rowLabel[i], LV_ALIGN_LEFT_MID, ROW_PAD, 0);

        /* Ancorado na borda direita: e o que nao pode sumir. */
        rowMeta[i] = lv_label_create(rowBtn[i]);
        lv_obj_set_width(rowMeta[i], META_W);
        lv_obj_set_height(rowMeta[i], lv_font_get_line_height(&lv_font_tt_20));   /* uma linha */
        lv_label_set_long_mode(rowMeta[i], LV_LABEL_LONG_DOT);
        lv_obj_set_style_text_align(rowMeta[i], LV_TEXT_ALIGN_RIGHT, 0);
        lv_obj_set_style_text_font(rowMeta[i], &lv_font_tt_20, 0);
        lv_obj_set_style_text_color(rowMeta[i], COL_TEXT_SEC, 0);
        lv_obj_align(rowMeta[i], LV_ALIGN_RIGHT_MID, -ROW_PAD, 0);

        lv_obj_add_flag(rowBtn[i], LV_OBJ_FLAG_HIDDEN);
    }

    lb_status = lv_label_create(wd_examListPage);
    lv_label_set_text(lb_status, "");
    lv_obj_set_style_text_font(lb_status, &lv_font_tt_20, 0);
    lv_obj_align(lb_status, LV_ALIGN_BOTTOM_LEFT, 24, -84);

    lv_obj_t * bt_back = lv_button_create(wd_examListPage);
    lv_obj_set_size(bt_back, 160, TOUCH_MIN);
    lv_obj_align(bt_back, LV_ALIGN_BOTTOM_LEFT, 24, -24);
    lv_obj_set_style_radius(bt_back, 6, 0);
    lv_obj_set_style_bg_color(bt_back, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(bt_back, COL_BORDER, 0);
    lv_obj_set_style_border_width(bt_back, 1, 0);
    lb_back = lv_label_create(bt_back);
    lv_obj_set_style_text_font(lb_back, &lv_font_tt_20, 0);
    lv_obj_center(lb_back);
    lv_obj_add_event_cb(bt_back, backEvent, LV_EVENT_CLICKED, NULL);

    /* Quatro botoes no rodape: Voltar (24..184), Abrir, Apagar e Exportar.
     * Cabem porque o passo e 190 e a largura util e 752. */
    bt_open = lv_button_create(wd_examListPage);
    lv_obj_set_size(bt_open, 170, TOUCH_MIN);
    lv_obj_align(bt_open, LV_ALIGN_BOTTOM_LEFT, 200, -24);
    lv_obj_set_style_radius(bt_open, 6, 0);
    lv_obj_set_style_bg_color(bt_open, COL_BG_PANEL, 0);
    lv_obj_set_style_border_width(bt_open, 1, 0);
    lb_open = lv_label_create(bt_open);
    lv_obj_set_style_text_font(lb_open, &lv_font_tt_20, 0);
    lv_obj_center(lb_open);
    lv_obj_add_event_cb(bt_open, openEvent, LV_EVENT_CLICKED, NULL);

    bt_export = lv_button_create(wd_examListPage);
    lv_obj_set_size(bt_export, 190, TOUCH_MIN);
    lv_obj_align(bt_export, LV_ALIGN_BOTTOM_RIGHT, -24, -24);
    lv_obj_set_style_radius(bt_export, 6, 0);
    lb_export = lv_label_create(bt_export);
    lv_obj_set_style_text_font(lb_export, &lv_font_tt_20, 0);
    lv_obj_center(lb_export);
    lv_obj_add_event_cb(bt_export, exportEvent, LV_EVENT_CLICKED, NULL);

    /* Entre "Voltar" (24..184) e "Exportar" (536..776), encostado no exportar
     * com 16 px de folga. So contorno, sem preenchimento. */
    bt_delete = lv_button_create(wd_examListPage);
    lv_obj_set_size(bt_delete, 170, TOUCH_MIN);
    lv_obj_align(bt_delete, LV_ALIGN_BOTTOM_RIGHT, -230, -24);
    lv_obj_set_style_radius(bt_delete, 6, 0);
    lv_obj_set_style_bg_color(bt_delete, COL_BG_PANEL, 0);
    lv_obj_set_style_border_width(bt_delete, 1, 0);
    lb_delete = lv_label_create(bt_delete);
    lv_obj_set_style_text_font(lb_delete, &lv_font_tt_20, 0);
    lv_obj_center(lb_delete);
    lv_obj_add_event_cb(bt_delete, deleteAskEvent, LV_EVENT_CLICKED, NULL);

    buildConfirmPanel();

    examListTranslateWidgets();
    refreshSelection();
}

void examListTranslateWidgets(void)
{
    lv_label_set_text(lb_title,  TXT(STR_EXAMS_TITLE));
    lv_label_set_text(lb_back,   TXT(STR_BACK));
    lv_label_set_text(lb_export, TXT(STR_EXPORT_CSV));
    lv_label_set_text(lb_delete, TXT(STR_DELETE));
    lv_label_set_text(lb_open,   TXT(STR_OPEN));

    lv_label_set_text(lb_confirmAsk,     TXT(STR_DELETE_ASK));
    lv_label_set_text(lb_confirmWarn,    TXT(STR_DELETE_WARN));
    lv_label_set_text(lb_confirmWarnSub, TXT(STR_DELETE_WARN_SUB));
    lv_label_set_text(lb_confirmNo,      TXT(STR_CANCEL));
    lv_label_set_text(lb_confirmYes,     TXT(STR_DELETE_EXAM));
    lv_label_set_text(lb_cfTag[CF_WHEN], TXT(STR_DEL_WHEN));
    lv_label_set_text(lb_cfTag[CF_TYPE], TXT(STR_EXAM_TYPE));
    lv_label_set_text(lb_cfTag[CF_DUR],  TXT(STR_DEL_DURATION));

    /* Setas sao simbolos, iguais em qualquer idioma; so o rotulo da faixa muda,
     * e ele se refaz em refreshPager. */
    lv_label_set_text(lb_prev, LV_SYMBOL_LEFT);
    lv_label_set_text(lb_next, LV_SYMBOL_RIGHT);
    refreshPager();
}

/* Preenche as linhas com a pagina corrente. Separado de loadExamListScreen
 * porque trocar de pagina nao pode reempilhar a navegacao nem reabrir a tela —
 * so redesenhar a lista. */
static void fillPage(void)
{
    total = examStoreCount();

    /* Pagina que deixou de existir volta para uma que existe. Acontece de
     * verdade: apagar o ultimo exame de uma pagina cheia. Sem isto a tela
     * ficava vazia com as duas setas desabilitadas, sem saida. */
    while(pageFirst > 0 && pageFirst >= total)
        pageFirst = (pageFirst >= MAX_ROWS) ? pageFirst - MAX_ROWS : 0;

    rowCount = examStoreList(rows, MAX_ROWS, pageFirst);

    for(uint32_t i = 0; i < MAX_ROWS; i++) {
        if(i >= rowCount) { lv_obj_add_flag(rowBtn[i], LV_OBJ_FLAG_HIDDEN); continue; }

        char main[96], meta[64];
        formatMain(&rows[i], main, sizeof(main));
        formatMeta(&rows[i], meta, sizeof(meta));
        lv_label_set_text(rowLabel[i], main);
        lv_label_set_text(rowMeta[i],  meta);
        lv_obj_remove_flag(rowBtn[i], LV_OBJ_FLAG_HIDDEN);
    }

    if(rowCount == 0) {
        lv_label_set_text(lb_status, TXT(STR_NO_EXAMS));
        lv_obj_set_style_text_color(lb_status, COL_TEXT_TER, 0);
    }
    else {
        lv_label_set_text(lb_status, "");
    }

    /* Volta ao topo: reabrir mostrando o meio da lista esconderia justamente o
     * exame recem-salvo, que e o primeiro. */
    lv_obj_scroll_to_y(wd_list, 0, LV_ANIM_OFF);

    refreshSelection();
    refreshPager();
}

void loadExamListScreen(void)
{
    /* Painel some ao reabrir: confirmacao pendente de uma visita anterior
     * apareceria sobre outro exame selecionado. */
    if(wd_confirm) lv_obj_add_flag(wd_confirm, LV_OBJ_FLAG_HIDDEN);
    if(wd_scrim)   lv_obj_add_flag(wd_scrim,   LV_OBJ_FLAG_HIDDEN);
    confirmId = 0;

    /* Reabrir a tela sempre volta a primeira pagina: o motivo de entrar aqui e
     * quase sempre o exame que acabou de ser salvo, que e o primeiro. */
    pageFirst = 0;
    selected  = -1;
    fillPage();

    guiEnter(loadExamListScreen);
    guiShowPage(wd_examListPage);
}
