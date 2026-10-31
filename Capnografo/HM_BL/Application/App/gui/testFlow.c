/**
 * @file testFlow.c
 * @brief Telas 1 e 2 do fluxo de teste: paciente/modo e calibracao.
 */

#include "app.h"
#include "mag.h"
#include "civilTime.h"   /* civilDaysInMonth: o dia da data de nascimento (R16-36) */
#include <time.h>
#include "i18n.h"
#include "mdiTheme.h"
#include "guiNav.h"
#include "testFlow.h"
#include "calorimeter.h"
#include "examFlow.h"
#include "calHome.h"
#include "calPatients.h"
#include "calStore.h"
#include "patientArchive.h"
#include <string.h>
#include <stdlib.h>

lv_obj_t * wd_patientSetupPage;
lv_obj_t * wd_calibrationPage;

/* ---------------------------------------------------------------------------
 * Comuns as duas telas
 * ------------------------------------------------------------------------- */

static lv_obj_t * makePage(void)
{
    lv_obj_t * p = lv_obj_create(lv_screen_active());
    lv_obj_set_size(p, 800, SCR_H);
    lv_obj_set_pos(p, 0, SCR_Y0);
    lv_obj_remove_flag(p, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(p, COL_BG_APP, 0);
    lv_obj_set_style_border_width(p, 0, 0);
    lv_obj_set_style_radius(p, 0, 0);
    lv_obj_set_style_pad_all(p, 0, 0);
    lv_obj_add_flag(p, LV_OBJ_FLAG_HIDDEN);
    return p;
}

/**
 * Titulo de tela.
 *
 * Recebe o IDENTIFICADOR do texto, nao a string. Passar literal aqui foi
 * exatamente o que deixou "Calibracao e conexao" e "Paciente e modo de teste"
 * em portugues com o aparelho em ingles: o texto era gravado na criacao da
 * tela e nunca mais reavaliado. Com strId_t no lugar de const char *, o
 * compilador recusa o literal e o defeito nao volta.
 *
 * Quem chama guarda o ponteiro devolvido e reaplica em
 * testFlowTranslateWidgets(), como o resto dos rotulos desta tela.
 */
static lv_obj_t * makeTitle(lv_obj_t * parent, strId_t id)
{
    lv_obj_t * l = lv_label_create(parent);
    lv_label_set_text(l, TXT(id));
    lv_obj_set_style_text_font(l, &lv_font_tt_28, 0);
    lv_obj_set_style_text_color(l, COL_TEXT, 0);
    lv_obj_align(l, LV_ALIGN_TOP_LEFT, 24, 16);
    return l;
}

static lv_obj_t * makeButton(lv_obj_t * parent, const char * txt, bool primary,
                             lv_coord_t w, lv_align_t align, lv_coord_t x, lv_coord_t y)
{
    lv_obj_t * b = lv_button_create(parent);
    lv_obj_set_size(b, w, TOUCH_MIN);
    lv_obj_align(b, align, x, y);
    lv_obj_set_style_radius(b, 6, 0);
    lv_obj_set_style_bg_color(b, primary ? COL_ACCENT : COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(b, COL_BORDER, 0);
    lv_obj_set_style_border_width(b, primary ? 0 : 1, 0);

    lv_obj_t * l = lv_label_create(b);
    lv_label_set_text(l, txt);
    lv_obj_set_style_text_font(l, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(l, primary ? COL_ON_ACCENT : COL_TEXT, 0);
    lv_obj_center(l);
    return b;
}

/* ---------------------------------------------------------------------------
 * Tela 1 — Paciente e modo de teste
 *
 * Cadastro simples por sessao, sem banco relacional (ERU-R03). O modo escolhido
 * aqui decide o que a tela de monitoramento vai mostrar, entao ele fica visivel
 * como escolha explicita e nao escondido em configuracoes.
 * ------------------------------------------------------------------------- */

static lv_obj_t * ta_name;
static lv_obj_t * ta_dob;
static lv_obj_t * bt_typeSpot, * bt_typeCont;
static lv_obj_t * lb_fType;
static void typeEvent(lv_event_t * e);
static void refreshTypeButtons(void);
static lv_obj_t * ta_weight;
static lv_obj_t * ta_height;
static lv_obj_t * dd_gender;

/* Aviso de cadastro incompleto, e se ele ja foi mostrado uma vez. */
static lv_obj_t * lb_fName;
static lv_obj_t * lb_fDob;
static lv_obj_t * lb_fWeight;
static lv_obj_t * lb_fHeight;
static lv_obj_t * lb_fSex;
static lv_obj_t * lb_continue;
static lv_obj_t * bt_calBack;
/* "Calibrar de novo" — declarado aqui, e nao junto do bt_start la embaixo,
 * porque testFlowTranslateWidgets() escreve o rotulo dele e roda antes. */
static lv_obj_t * bt_calRedo;
static lv_obj_t * lb_calRedo;
/* Sobe para junto dos demais: testFlowTranslateWidgets() fica antes da secao
 * da calibracao e precisa alcanca-lo. */
static lv_obj_t * bt_start;
static lv_obj_t * bt_continue;
static lv_obj_t * bt_patientBack;
static lv_obj_t * lb_patientBack;
static lv_obj_t * lb_modeTitle;
static lv_obj_t * lb_modeHint;
static lv_obj_t * lb_calNote;
static lv_obj_t * lb_patientTitle;
static lv_obj_t * lb_calTitle;
static lv_obj_t * bt_search;
static lv_obj_t * lb_missing;
static bool       missingShown;

static lv_obj_t * bt_modeVent;
static lv_obj_t * bt_modeSpont;

static lv_obj_t * kb;

/* Teclado da data de nascimento: digitos e a barra, e nada mais.
 *
 * Antes a data caia no teclado alfabetico e digitar "01/01/1980" exigia
 * comecar por um toque no "1#" para achar os numeros — atrito puro num campo
 * que so aceita digito e barra, ainda mais com luva.
 *
 * O desenho copia o do teclado numerico de propositio: mesmas tres colunas de
 * digitos na mesma ordem, para o operador nao reaprender a posicao ao pular de
 * Peso para Data. O que muda e a quarta coluna, que aqui nao tem "+/-" nem "."
 * (nao existem em data) e ganha a barra; e nao tem a tecla de voltar para as
 * letras, que so serviria para errar. */
static const char * const dateKbMap[] = {
    "1", "2", "3", LV_SYMBOL_BACKSPACE, "\n",
    "4", "5", "6", LV_SYMBOL_OK, "\n",
    "7", "8", "9", "/", "\n",
    LV_SYMBOL_LEFT, "0", LV_SYMBOL_RIGHT, ""
};

static const lv_buttonmatrix_ctrl_t dateKbCtrl[] = {
    1, 1, 1, 2,
    1, 1, 1, LV_KEYBOARD_CTRL_BUTTON_FLAGS | 2,
    1, 1, 1, 2,
    1, 1, 1
};

/* Altura do teclado. Sai daqui a conta de quanto a tela precisa subir,
 * entao os dois nao podem divergir. */
#define KB_H 232

/* Quantos digitos uma data tem: dd + mm + aaaa. */
#define DOB_DIGITS 8

/**
 * Poe a barra sozinha enquanto se digita a data.
 *
 * O campo aceita dd/mm/aaaa e o operador tinha de achar a barra no teclado
 * duas vezes por data — com luva, num campo que so admite uma forma. A barra
 * agora aparece junto com o digito que a sucede: "07" continua "07", e vira
 * "07/0" quando o terceiro digito entra.
 *
 * SEM barra solta no fim, de proposito. Se "07" virasse "07/", apagar entraria
 * em circulo: o retrocesso tira a barra, a mascara devolve, e o campo nao anda
 * para tras nunca mais.
 *
 * O cursor e reposto contando DIGITOS e nao caracteres, para quem corrigir o
 * meio da data nao ser jogado para o fim a cada tecla. `reentrada` existe
 * porque lv_textarea_set_text dispara VALUE_CHANGED de novo.
 */
static void dobMaskEvent(lv_event_t * e)
{
    static bool reentrada;
    if(reentrada) return;

    lv_obj_t * ta = lv_event_get_target(e);
    const char * cur = lv_textarea_get_text(ta);
    if(!cur) return;

    uint32_t cp = lv_textarea_get_cursor_pos(ta);

    char dig[DOB_DIGITS + 1];
    uint32_t nd = 0;      /* digitos aproveitados */
    uint32_t antes = 0;   /* quantos deles ficam antes do cursor */
    for(uint32_t i = 0; cur[i] != '\0' && nd < DOB_DIGITS; i++) {
        if(cur[i] < '0' || cur[i] > '9') continue;
        if(i < cp) antes++;
        dig[nd++] = cur[i];
    }
    dig[nd] = '\0';

    char out[DOB_DIGITS + 3];
    uint32_t o = 0;
    uint32_t novoCursor = 0;
    for(uint32_t i = 0; i < nd; i++) {
        if(i == 2u || i == 4u) out[o++] = '/';
        out[o++] = dig[i];
        if(i + 1u == antes) novoCursor = o;
    }
    out[o] = '\0';

    /* Comparar antes de escrever: sem isto, toda tecla reescreve o campo e o
     * cursor pisca mesmo quando nada mudou — e o "/" do teclado, que a mascara
     * descarta, faria o campo repintar sem motivo. */
    if(strcmp(out, cur) == 0) return;

    reentrada = true;
    lv_textarea_set_text(ta, out);
    lv_textarea_set_cursor_pos(ta, (int32_t)novoCursor);
    reentrada = false;
}

/**
 * Teclado virtual. Sem ele os campos nao sao preenchiveis num aparelho de
 * toque — o operador ve as caixas e nao consegue escrever nada.
 *
 * Fica escondido e sobe ao focar um campo, cobrindo a metade de baixo. Cada
 * campo abre o teclado que lhe cabe: oferecer letras onde so cabem digitos
 * convida ao erro e gasta toque.
 */
static void kbEvent(lv_event_t * e)
{
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * ta = lv_event_get_target(e);

    if(code == LV_EVENT_FOCUSED) {
        lv_keyboard_mode_t mode;
        if(ta == ta_weight || ta == ta_height) mode = LV_KEYBOARD_MODE_NUMBER;
        else if(ta == ta_dob)                  mode = LV_KEYBOARD_MODE_USER_1;
        else                                   mode = LV_KEYBOARD_MODE_TEXT_LOWER;

        lv_keyboard_set_textarea(kb, ta);
        lv_keyboard_set_mode(kb, mode);
        /* Desliza SO quando estava escondido. Pular de Peso para Altura com o
         * teclado ja em cima o faria descer e subir de novo a cada campo — o
         * movimento deixaria de dizer "chegou algo" e viraria tique.
         *
         * ⚠ E HA UM TERCEIRO CASO, que faltava e sumia com o teclado.
         *
         * Trocar de campo dispara DEFOCUSED no antigo antes de FOCUSED no
         * novo, e o DEFOCUSED ja comecou um guiSlideOut. Nesse instante o
         * teclado NAO esta escondido — o HIDDEN so e posto quando a animacao
         * termina —, entao o `if` acima dava falso, ninguem chamava o
         * guiSlideIn, e o deslize seguia ate esconder o teclado COM O CAMPO
         * NOVO EM FOCO. Era isso que fazia o teclado sumir no meio da
         * digitacao, e por isso apertar "check" antes contornava.
         *
         * Achado em uso real na placa, em 29/08/2026. */
        if(lv_obj_has_flag(kb, LV_OBJ_FLAG_HIDDEN)) guiSlideIn(kb, KB_H);
        else                                        guiSlideAbortOut(kb);
        lv_obj_move_foreground(kb);

        /* SOBE a tela o tanto que falta para o campo escapar do teclado.
         *
         * O teclado ocupa os 800 px de largura, entao mudar um campo de coluna
         * nao o tira de baixo dele — so mudar de ALTURA tira. E nao ha altura
         * que sirva para todos: com os quatro campos da coluna esquerda mais o
         * teclado, a soma nao cabe em 440 px. Por isso a tela rola em vez de
         * ser reorganizada.
         *
         * A conta e a que falta e nada mais: campo que ja aparece inteiro nao
         * mexe a tela. Rolar sempre faria o nome, que esta no alto e nunca foi
         * coberto, saltar por nada. */
        int32_t fundo  = lv_obj_get_y(ta) + lv_obj_get_height(ta);
        int32_t visivel = SCR_H - KB_H;
        int32_t falta   = fundo + 8 - visivel;
        /* Sem animacao, e de proposito: o teclado aparece de uma vez, sem
         * deslizar. Se a tela subisse em 200 ms, nesses 200 ms o campo
         * continuaria atras de um teclado que ja esta la, e o operador
         * veria o proprio campo fugindo do dedo. Instantaneo mantem os
         * dois no mesmo compasso. */
        lv_obj_scroll_to_y(wd_patientSetupPage, falta > 0 ? falta : 0, LV_ANIM_ON);
    }
    else if(code == LV_EVENT_DEFOCUSED || code == LV_EVENT_READY ||
            code == LV_EVENT_CANCEL) {
        lv_keyboard_set_textarea(kb, NULL);
        guiSlideOut(kb, KB_H);
        lv_obj_scroll_to_y(wd_patientSetupPage, 0, LV_ANIM_ON);
    }
}

/**
 * Monta as opcoes do seletor de sexo no idioma corrente.
 *
 * Existe para o texto ficar num lugar so: a criacao da tela e a troca de
 * idioma precisam da mesma lista, e antes a criacao usava um literal em
 * portugues enquanto a troca de idioma montava pela tabela. As duas
 * concordavam por acaso, ate alguem editar uma so.
 */
static void sexOptions(char * buf, uint32_t n)
{
    lv_snprintf(buf, n, "%s\n%s\n%s",
                TXT(STR_SEX_UNKNOWN), TXT(STR_SEX_MALE), TXT(STR_SEX_FEMALE));
}

/* Devolve o campo e, por outLabel, o rotulo acima dele. O rotulo precisa ser
 * guardado para mudar de idioma; sem isso os campos ficavam em portugues fixo
 * enquanto o resto da tela traduzia. */
static lv_obj_t * makeField(lv_obj_t * parent, lv_coord_t x, lv_coord_t y,
                            lv_coord_t w, lv_obj_t ** outLabel)
{
    lv_obj_t * lb = lv_label_create(parent);
    lv_obj_set_style_text_font(lb, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb, COL_TEXT_SEC, 0);
    lv_obj_set_pos(lb, x, y);

    lv_obj_t * f = lv_textarea_create(parent);
    lv_obj_set_pos(f, x, y + 24);
    lv_obj_set_size(f, w, TOUCH_MIN);
    lv_textarea_set_one_line(f, true);
    lv_obj_set_style_bg_color(f, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(f, COL_BORDER, 0);
    lv_obj_set_style_border_width(f, 1, 0);
    lv_obj_set_style_radius(f, 6, 0);
    lv_obj_set_style_text_font(f, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(f, COL_TEXT, 0);
    lv_obj_set_style_pad_all(f, 10, 0);

    lv_obj_add_event_cb(f, kbEvent, LV_EVENT_FOCUSED, NULL);
    lv_obj_add_event_cb(f, kbEvent, LV_EVENT_DEFOCUSED, NULL);
    lv_obj_add_event_cb(f, kbEvent, LV_EVENT_READY, NULL);
    lv_obj_add_event_cb(f, kbEvent, LV_EVENT_CANCEL, NULL);
    if(outLabel) *outLabel = lb;
    return f;
}

/** O modo selecionado ganha preenchimento de acento; o outro fica como painel.
 *  Marcar so com borda nao sobrevive a leitura a um metro de distancia. */
static void refreshModeButtons(void)
{
    bool vent = (hmbl.monitor.testMode == MODE_VENTILATOR);

    lv_obj_set_style_bg_color(bt_modeVent,  vent ? COL_ACCENT : COL_BG_PANEL, 0);
    lv_obj_set_style_border_width(bt_modeVent, vent ? 0 : 1, 0);
    lv_obj_set_style_text_color(lv_obj_get_child(bt_modeVent, 0),
                                vent ? COL_ON_ACCENT : COL_TEXT, 0);

    lv_obj_set_style_bg_color(bt_modeSpont, vent ? COL_BG_PANEL : COL_ACCENT, 0);
    lv_obj_set_style_border_width(bt_modeSpont, vent ? 1 : 0, 0);
    lv_obj_set_style_text_color(lv_obj_get_child(bt_modeSpont, 0),
                                vent ? COL_TEXT : COL_ON_ACCENT, 0);
}

static void modeEvent(lv_event_t * e)
{
    calorimeterSetMode(lv_event_get_target(e) == bt_modeVent
                           ? MODE_VENTILATOR : MODE_SPONTANEOUS);
    refreshModeButtons();
    refreshTypeButtons();
}

/** O par de botoes do tipo de exame, com o mesmo desenho do modo. */
static void refreshTypeButtons(void)
{
    bool spot = (hmbl.monitor.examType == EXAM_SPOT);

    lv_obj_set_style_bg_color(bt_typeSpot, spot ? COL_ACCENT : COL_BG_PANEL, 0);
    lv_obj_set_style_border_width(bt_typeSpot, spot ? 0 : 1, 0);
    lv_obj_set_style_text_color(lv_obj_get_child(bt_typeSpot, 0),
                                spot ? COL_ON_ACCENT : COL_TEXT, 0);

    lv_obj_set_style_bg_color(bt_typeCont, spot ? COL_BG_PANEL : COL_ACCENT, 0);
    lv_obj_set_style_border_width(bt_typeCont, spot ? 1 : 0, 0);
    lv_obj_set_style_text_color(lv_obj_get_child(bt_typeCont, 0),
                                spot ? COL_TEXT : COL_ON_ACCENT, 0);
}

static void typeEvent(lv_event_t * e)
{
    hmbl.monitor.examType = (lv_event_get_target(e) == bt_typeSpot)
                                 ? EXAM_SPOT : EXAM_CONTINUOUS;
    refreshTypeButtons();
}

/** Copia o formulario para hmbl.patient. Ate aqui os campos eram enfeite: o
 *  operador digitava e nada era gravado. */
/**
 * A data esta no formato dd/mm/aaaa e e plausivel?
 *
 * Um "11111" digitado no campo era guardado como estava e reaparecia no CSV
 * como se fosse data de nascimento. Texto invalido no arquivo e pior que campo
 * vazio: vazio diz "nao informado", invalido parece informacao.
 */
static bool dobValid(const char * s)
{
    if(!s || lv_strlen(s) != 10) return false;
    if(s[2] != '/' || s[5] != '/') return false;
    for(int i = 0; i < 10; i++) {
        if(i == 2 || i == 5) continue;
        if(s[i] < '0' || s[i] > '9') return false;
    }
    int d = (s[0] - '0') * 10 + (s[1] - '0');
    int m = (s[3] - '0') * 10 + (s[4] - '0');
    int y = (s[6] - '0') * 1000 + (s[7] - '0') * 100 + (s[8] - '0') * 10 + (s[9] - '0');
    /* O dia conferido contra o mes e o ano (R16-36, revisao de 16/10/2026): o
     * limite era 31 para todo mes, e 31/02 passava e ia para o arquivo. */
    return m >= 1 && m <= 12 && y >= 1900 && y <= 2100 &&
           d >= 1 && d <= civilDaysInMonth(y, m);
}

/** Contorno de alerta no campo que nao passou. */
static void markField(lv_obj_t * f, bool ok)
{
    lv_obj_set_style_border_color(f, ok ? COL_BORDER : COL_WARN, 0);
    lv_obj_set_style_border_width(f, ok ? 1 : 2, 0);
}

/* O que o formulario mostrou ao abrir, e o que foi digitado e tem de
 * sobreviver a uma ida a "Buscar paciente". Ver searchEvent. */
static uint16_t s_formW, s_formH;
static bool     s_keepW, s_keepH;
static uint16_t s_typedW, s_typedH;

/* A mesma regra de faixa do commit: fora dela vira zero, "nao informado". */
static uint16_t pesoDoCampo(void)
{
    uint32_t w = (uint32_t)atoi(lv_textarea_get_text(ta_weight));
    return (w >= 1 && w <= 400) ? (uint16_t)w : 0;
}

static uint16_t alturaDoCampo(void)
{
    uint32_t h = (uint32_t)atoi(lv_textarea_get_text(ta_height));
    return (h >= 30 && h <= 250) ? (uint16_t)h : 0;
}

void patientSetupForgetTyped(void)
{
    s_keepW = false;
    s_keepH = false;
}

static void commitPatientForm(void)
{
    const char * s;

    s = lv_textarea_get_text(ta_name);
    strncpy(hmbl.patient.name, s, sizeof(hmbl.patient.name) - 1);
    hmbl.patient.name[sizeof(hmbl.patient.name) - 1] = '\0';

    /* Data invalida vira campo vazio em vez de entrar torta, pela mesma razao
     * que peso fora de faixa vira zero logo abaixo. */
    s = lv_textarea_get_text(ta_dob);
    if(dobValid(s)) {
        strncpy(hmbl.patient.dateOfBirth, s, sizeof(hmbl.patient.dateOfBirth) - 1);
        hmbl.patient.dateOfBirth[sizeof(hmbl.patient.dateOfBirth) - 1] = '\0';
    }
    else {
        hmbl.patient.dateOfBirth[0] = '\0';
    }

    /* Antropometria fora de faixa vira zero em vez de entrar torta: o predito
     * de REE depende dela, e um peso de 800 kg produziria um alvo calorico
     * absurdo com cara de numero medido. */
    hmbl.patient.weightKg = pesoDoCampo();
    hmbl.patient.heightCm = alturaDoCampo();

    hmbl.patient.gender = (patientGender_t)lv_dropdown_get_selected(dd_gender);
}

/**
 * Aponta o que falta e o que isso custa, sem impedir de seguir.
 *
 * Bloquear seria errado: peso desconhecido e comum a beira do leito, e a
 * medida de VO2 e VCO2 nao depende dele — o exame continua valido. O que se
 * perde e o predito de Harris-Benedict e a dose por quilo, e isso o operador
 * precisa saber ANTES de comecar, nao ao abrir o CSV depois.
 *
 * @return true se ha alguma pendencia.
 */
static bool flagMissing(void)
{
    bool dobOk = dobValid(lv_textarea_get_text(ta_dob)) ||
                 lv_textarea_get_text(ta_dob)[0] == '\0';
    bool wOk = hmbl.patient.weightKg > 0;
    bool hOk = hmbl.patient.heightCm > 0;
    bool sexOk = hmbl.patient.gender != UNKNOW;

    markField(ta_dob,    dobOk);
    markField(ta_weight, wOk);
    markField(ta_height, hOk);

    /* PESO E ALTURA TRAZIDOS DE EXAME ANTERIOR pedem conferencia (21/09/2026).
     * So o que continua IGUAL ao trazido: se o operador digitou por cima, ele
     * ja conferiu. A data e a do exame mais antigo entre os que forneceram. */
    uint16_t rw = 0, rh = 0;
    uint32_t re = 0;
    bool trazido = false;
    if(patientArchiveRestored(&rw, &rh, &re)) {
        const bool pesoTrazido   = rw != 0 && hmbl.patient.weightKg == rw;
        const bool alturaTrazida = rh != 0 && hmbl.patient.heightCm == rh;
        trazido = pesoTrazido || alturaTrazida;
        if(pesoTrazido)   markField(ta_weight, false);
        if(alturaTrazida) markField(ta_height, false);
    }

    if(dobOk && wOk && hOk && sexOk && !trazido) {
        lv_label_set_text(lb_missing, "");
        return false;
    }

    if(trazido && dobOk && wOk && hOk && sexOk) {
        struct tm tmv;
        char data[16] = "--";
        if(appLocalTimeFromEpoch(re, &tmv))
            lv_snprintf(data, sizeof(data), "%02d/%02d/%04d",
                        tmv.tm_mday, tmv.tm_mon + 1, tmv.tm_year + 1900);
        lv_label_set_text_fmt(lb_missing, TXT(STR_ANTHRO_FROM_EXAM), data);
        return true;
    }

    /* Sem reaplicacao na troca de idioma, de proposito: esta funcao roda a cada
     * tentativa de Continuar, entao o aviso ja nasce no idioma corrente. E
     * loadPatientSetupScreen() limpa o rotulo ao entrar na tela. */
    if(!dobOk)
        lv_label_set_text(lb_missing, TXT(STR_DOB_INVALID));
    else
        lv_label_set_text(lb_missing, TXT(STR_INCOMPLETE));
    return true;
}

/* "BUSCAR PACIENTE" NAO PODE LEVAR O QUE FOI DIGITADO (21/09/2026).
 *
 * O caminho natural a beira do leito e digitar peso e altura do prontuario e
 * so depois buscar o nome. Ate aqui o formulario so ia ao modelo no Continuar:
 * a busca saia sem gravar, a escolha escrevia o paciente no modelo, e a volta
 * ao cadastro repreenchia os campos a partir dele — o digitado sumia.
 *
 * Guarda-se so o que MUDOU em relacao ao que o formulario mostrou ao abrir:
 * campo intocado ainda e o valor do paciente anterior, e esse tem de ceder ao
 * do escolhido. */
static void searchEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    const uint16_t w = pesoDoCampo();
    const uint16_t h = alturaDoCampo();
    if(w != s_formW) { s_typedW = w; s_keepW = true; }
    if(h != s_formH) { s_typedH = h; s_keepH = true; }
    loadCalPatientsScreen();
}

static void patientBackEvent(lv_event_t * e)
{
    LV_UNUSED(e);

    /* O estado volta junto com a tela.
     *
     * Mesma licao do "Voltar" da calibracao, que carregava a tela do cadastro e
     * deixava o estado em EXAM_CALIBRATING: o botao seguinte caia numa guarda e
     * desistia calado. Sair do cadastro sem continuar significa que nao ha
     * exame — o estado tem de dizer isso.
     *
     * A guarda por EXAM_SETUP nao e decorativa: examFlowAbort() com uma
     * gravacao em curso DESCARTA o exame. Voltar de uma tela nunca pode jogar
     * fora dado de paciente. */
    if(examFlowState() == EXAM_SETUP) examFlowAbort();

    /* Voltar e cancelar: o digitado nao sobrevive, nem o que veio de exame. */
    patientSetupForgetTyped();
    patientArchiveForgetRestored();

    if(guiCanGoBack()) guiBack();
    else               loadCalHomeScreen();
}

static void continueEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    commitPatientForm();

    /* Primeiro toque com pendencia so avisa; o segundo segue. Nao e obstaculo
     * — e garantir que o aviso foi visto, porque depois de comecar o exame ja
     * nao da para voltar e completar o cadastro. */
    if(flagMissing() && !missingShown) {
        missingShown = true;
        return;
    }
    /* Seguiu com o aviso visto: o que veio do exame anterior foi conferido, e
     * nao ha mais digitado a guardar. */
    patientArchiveForgetRestored();
    patientSetupForgetTyped();
    examFlowSetupDone();
}

void patientSetupInit(void)
{
    wd_patientSetupPage = makePage();
    lb_patientTitle = makeTitle(wd_patientSetupPage, STR_PATIENT_TITLE);

    /* Passo de 74 e nao 84: o tipo de exame entrou como quinta linha desta
     * coluna, e com o espacamento antigo ele cairia abaixo dos 440 px da
     * pagina. Rolar para achar uma decisao que se toma uma vez por exame e
     * pior que aproximar os campos em dez pixels — a pagina rola, mas
     * controle que nasce fora da tela nao e encontrado por quem nao sabe
     * que ele existe. */
    ta_name   = makeField(wd_patientSetupPage,  24,  64, 340, &lb_fName);
    ta_dob    = makeField(wd_patientSetupPage,  24, 138, 340, &lb_fDob);
    lv_obj_add_event_cb(ta_dob, dobMaskEvent, LV_EVENT_VALUE_CHANGED, NULL);
    ta_weight = makeField(wd_patientSetupPage,  24, 212, 160, &lb_fWeight);
    ta_height = makeField(wd_patientSetupPage, 204, 212, 160, &lb_fHeight);

    lb_missing = lv_label_create(wd_patientSetupPage);
    lv_label_set_text(lb_missing, "");
    lv_obj_set_style_text_font(lb_missing, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(lb_missing, COL_WARN, 0);
    lv_obj_set_width(lb_missing, 350);
    lv_label_set_long_mode(lb_missing, LV_LABEL_LONG_WRAP);
    /* Coluna direita: a esquerda vai ate o campo Sexo em y=340, e o aviso
     * caia por cima dele. Aqui sobra o vao entre a explicacao dos modos e o
     * botao Continuar, e o aviso fica ao lado do botao que ele qualifica. */
    /* Depois do botao de buscar paciente, que ocupa 248..292. */
    lv_obj_set_pos(lb_missing, 420, 300);

    lb_fSex = lv_label_create(wd_patientSetupPage);
    lv_obj_set_style_text_font(lb_fSex, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_fSex, COL_TEXT_SEC, 0);
    lv_obj_set_pos(lb_fSex, 24, 290);

    lv_obj_t * dd = lv_dropdown_create(wd_patientSetupPage);
    dd_gender = dd;
    {
        char sexOpts[96];
        sexOptions(sexOpts, sizeof(sexOpts));
        lv_dropdown_set_options(dd, sexOpts);
    }
    lv_dropdown_set_symbol(dd, ICON_DOWN_OPEN);
    lv_obj_set_pos(dd, 24, 314);
    lv_obj_set_size(dd, 340, TOUCH_MIN);
    lv_obj_set_style_bg_color(dd, COL_BG_PANEL, 0);
    lv_obj_set_style_border_color(dd, COL_BORDER, 0);
    lv_obj_set_style_text_font(dd, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(dd, COL_TEXT, 0);

    /* ----- tipo de exame -----
     *
     * ORTOGONAL ao modo, e por isso um seletor proprio e nao uma terceira
     * opcao no de cima: "por onde o paciente respira" e "por quanto tempo se
     * mede" sao perguntas diferentes, e junta-las obrigaria a inventar
     * combinacoes que nao existem.
     *
     * Fica na coluna ESQUERDA, junto do cadastro, porque e decisao sobre este
     * exame — a direita ja esta cheia e empurraria o aviso de cadastro
     * incompleto para cima dos botoes. */
    lb_fType = lv_label_create(wd_patientSetupPage);
    lv_obj_set_style_text_font(lb_fType, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lb_fType, COL_TEXT_SEC, 0);
    lv_obj_set_pos(lb_fType, 24, 368);

    /* 140 e nao 160: com 160 o segundo botao termina em 364, a vinte pixels do
     * "Voltar" que comeca em 384 — os quatro se leem como uma fileira so, e a
     * vinte pixels o dedo com luva erra de grupo. Estreitando, sobram 64 px de
     * separacao e as duas fileiras voltam a ser duas coisas. */
    bt_typeSpot = makeButton(wd_patientSetupPage, "", true,
                             140, LV_ALIGN_TOP_LEFT, 24, 390);
    bt_typeCont = makeButton(wd_patientSetupPage, "", false,
                             140, LV_ALIGN_TOP_LEFT, 180, 390);
    lv_obj_add_event_cb(bt_typeSpot, typeEvent, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(bt_typeCont, typeEvent, LV_EVENT_CLICKED, NULL);

    /* ----- modo de teste ----- */
    lv_obj_t * lbMode = lv_label_create(wd_patientSetupPage);
    lb_modeTitle = lbMode;
    lv_obj_set_style_text_font(lbMode, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(lbMode, COL_TEXT_SEC, 0);
    lv_obj_set_pos(lbMode, 420, 64);

    /* Sao apenas dois modos, simplificacao deliberada frente aos tres dos
     * equipamentos de referencia (ERU-M01, ERU-M02). Com dois, botoes lado a
     * lado mostram as opcoes de uma vez — melhor que esconder numa lista. */
    bt_modeVent = makeButton(wd_patientSetupPage, "", true,
                             170, LV_ALIGN_TOP_LEFT, 420, 88);
    lv_obj_set_height(bt_modeVent, 64);
    bt_modeSpont = makeButton(wd_patientSetupPage, "", false,
                              170, LV_ALIGN_TOP_LEFT, 600, 88);
    lv_obj_set_height(bt_modeSpont, 64);

    lv_obj_add_event_cb(bt_modeVent,  modeEvent, LV_EVENT_CLICKED, NULL);
    lv_obj_add_event_cb(bt_modeSpont, modeEvent, LV_EVENT_CLICKED, NULL);

    lv_obj_t * hint = lv_label_create(wd_patientSetupPage);
    lb_modeHint = hint;
    /* Fonte 16 como as outras dicas do aparelho. Com 20 esta explicacao
     * ocupa quatro linhas de ~26 px e vai de 164 a 268, e nao sobra altura
     * nesta coluna para o botao de buscar paciente antes do aviso de
     * cadastro incompleto. */
    lv_obj_set_style_text_font(hint, &lv_font_tt_16, 0);
    lv_obj_set_style_text_color(hint, COL_TEXT_TER, 0);
    /* Sem largura fixa o label cresce ate sair da tela e a segunda linha fica
     * cortada na borda. 350px e o que sobra ate a margem direita. */
    lv_obj_set_width(hint, 350);
    lv_label_set_long_mode(hint, LV_LABEL_LONG_WRAP);
    lv_obj_set_pos(hint, 420, 164);

    bt_continue = makeButton(wd_patientSetupPage, "", true,
                             200, LV_ALIGN_BOTTOM_RIGHT, -24, -24);
    lv_obj_add_event_cb(bt_continue, continueEvent, LV_EVENT_CLICKED, NULL);

    /* Nao vai no canto inferior esquerdo como nas outras telas: o dropdown de
     * Sexo ocupa 24..364 em y=340..384, e o botao ali cairia por cima dele.
     * Fica a esquerda do "Continuar", com 32 px de folga — perto o bastante
     * para o par se ler junto, longe o bastante para nao trocar um pelo
     * outro no toque. */
    /* "Buscar paciente" fica na coluna direita, ABAIXO da explicacao dos modos
     * e acima do aviso de cadastro incompleto.
     *
     * Estava em y=200 e caia POR CIMA da explicacao — o texto continuava
     * legivel nas bordas e o botao parecia flutuar no meio da frase. A
     * explicacao ocupa 164..240 com fonte 16; daqui saem 248..292 para o botao
     * e 300 em diante para o aviso. */
    bt_search = makeButton(wd_patientSetupPage, "", false,
                           250, LV_ALIGN_TOP_LEFT, 420, 248);
    lv_obj_add_event_cb(bt_search, searchEvent, LV_EVENT_CLICKED, NULL);

    bt_patientBack = makeButton(wd_patientSetupPage, "", false,
                                160, LV_ALIGN_BOTTOM_RIGHT, -256, -24);
    lb_patientBack = lv_obj_get_child(bt_patientBack, 0);
    lv_obj_add_event_cb(bt_patientBack, patientBackEvent, LV_EVENT_CLICKED, NULL);

    /* Teclado por ultimo, para ficar acima de tudo na ordem de desenho. */
    kb = lv_keyboard_create(wd_patientSetupPage);
    lv_obj_set_size(kb, 800, 232);
    lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(kb, COL_BG_SURFACE, 0);
    lv_obj_set_style_text_font(kb, &lv_font_tt_20, 0);
    lv_obj_set_style_bg_color(kb, COL_BG_PANEL, LV_PART_ITEMS);
    lv_obj_set_style_text_color(kb, COL_TEXT, LV_PART_ITEMS);
    lv_obj_set_style_border_color(kb, COL_BORDER, LV_PART_ITEMS);
    lv_obj_set_style_border_width(kb, 1, LV_PART_ITEMS);
    lv_keyboard_set_map(kb, LV_KEYBOARD_MODE_USER_1, dateKbMap, dateKbCtrl);
    lv_keyboard_set_textarea(kb, NULL);
    lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);

    /* O teclado e filho da pagina, entao rolaria junto com ela e sairia da
     * tela justamente quando esta em uso. FLOATING o desliga da rolagem. */
    lv_obj_add_flag(kb, LV_OBJ_FLAG_FLOATING);

    /* Folga ao pe da pagina, para haver PARA ONDE rolar.
     *
     * O conteudo termina nos botoes, no rodape, entao sem isto a faixa de
     * rolagem e zero e lv_obj_scroll_to_y nao sai do lugar. Nao da para usar
     * pad_bottom: o padding entra na area de conteudo, e "Voltar" e
     * "Continuar" estao alinhados ao FUNDO dela — desceriam 232 px junto.
     *
     * Nao clicavel, para nao entrar na varredura de alvos de toque como um
     * comando invisivel de 1 px. */
    lv_obj_t * folga = lv_obj_create(wd_patientSetupPage);
    lv_obj_set_pos(folga, 0, SCR_H);
    lv_obj_set_size(folga, 1, KB_H);
    lv_obj_set_style_bg_opa(folga, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(folga, 0, 0);
    lv_obj_remove_flag(folga, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_remove_flag(folga, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_add_flag(wd_patientSetupPage, LV_OBJ_FLAG_SCROLLABLE);

    /* LV_DIR_NONE, e nao LV_DIR_VER: esta pagina NUNCA rolou por dedo.
     *
     * Quem a rola e o lv_obj_scroll_to_y() das linhas 282/288/803, para o campo
     * acompanhar o teclado. O `folga` acima existe so para dar curso a essa
     * chamada. Nao ha, em lugar nenhum, um gesto de rolagem previsto aqui.
     *
     * Com LV_DIR_VER o gesto existia mesmo assim, e cobrava caro: escorregar
     * TOUCH_SCROLL_LIMIT px durante o toque fazia o lv_indev classificar como
     * rolagem e ENGOLIR o clique (lv_indev.c:1526). Esta e a unica das 39 telas
     * que ficava exposta a isso — as outras 38 removem SCROLLABLE.
     *
     * O scroll_to_y continua funcionando: ele passa por lv_obj_scroll_by_bounded,
     * que so limita pelo tamanho do conteudo e NAO consulta o scroll_dir. Quem
     * consulta e o lv_indev_find_scroll_obj (lv_indev_scroll.c:343) — ou seja,
     * exatamente o caminho do dedo, e so ele. */
    lv_obj_set_scroll_dir(wd_patientSetupPage, LV_DIR_NONE);
    /* A rolagem dura o MESMO que o deslize do teclado. Com tempos diferentes o
     * campo e o teclado chegam separados, e o olho segue o que se mexe por
     * ultimo — que e justamente o teclado, nao o campo que se quer ver. */
    lv_obj_set_style_anim_duration(wd_patientSetupPage, GUI_SLIDE_MS, 0);
    lv_obj_set_scrollbar_mode(wd_patientSetupPage, LV_SCROLLBAR_MODE_OFF);

    refreshModeButtons();
}

static void refreshCalibration(void);

void testFlowTranslateWidgets(void)
{
    lv_label_set_text(lb_fName,   TXT(STR_ID));
    lv_label_set_text(lb_fDob,    TXT(STR_DOB));
    lv_label_set_text(lb_fWeight, TXT(STR_WEIGHT));
    lv_label_set_text(lb_fHeight, TXT(STR_HEIGHT));
    lv_label_set_text(lb_fType, TXT(STR_EXAM_TYPE));
    lv_label_set_text(lv_obj_get_child(bt_typeSpot, 0), TXT(STR_TYPE_SPOT));
    lv_label_set_text(lv_obj_get_child(bt_typeCont, 0), TXT(STR_TYPE_CONT));
    lv_label_set_text(lb_fSex,    TXT(STR_SEX));
    lv_label_set_text(lb_patientBack, TXT(STR_BACK));
    lv_label_set_text(lb_modeTitle,   TXT(STR_TEST_MODE));
    lv_label_set_text(lb_modeHint,    TXT(STR_MODE_HINT));
    lv_label_set_text(lb_calNote,     TXT(STR_CAL_SENSORS_NOTE));
    lv_label_set_text(lb_patientTitle, TXT(STR_PATIENT_TITLE));
    lv_label_set_text(lb_calTitle,     TXT(STR_CALIB_TITLE));

    /* makeButton cria o rotulo como filho 0. Guardar seis ponteiros repetiria
     * o que lv_obj_get_child ja da, e cada ponteiro a mais e um a esquecer. */
    lv_label_set_text(lv_obj_get_child(bt_modeVent, 0),  TXT(STR_MODE_VENT));
    lv_label_set_text(lv_obj_get_child(bt_modeSpont, 0), TXT(STR_MODE_SPONT));
    lv_label_set_text(lv_obj_get_child(bt_continue, 0),  TXT(STR_CONTINUE));
    lv_label_set_text(lv_obj_get_child(bt_calBack, 0),   TXT(STR_BACK));
    lv_label_set_text(lv_obj_get_child(bt_start, 0),     TXT(STR_START_TEST));
    lv_label_set_text(lb_calRedo,                       TXT(STR_CAL_REDO));
    lv_label_set_text(lv_obj_get_child(bt_search, 0),    TXT(STR_SEARCH_PATIENT));

    /* O dropdown de sexo se reescreve por inteiro: as tres opcoes sao uma
     * string so, separada por \n. */
    {
        char opts[96];
        sexOptions(opts, sizeof(opts));
        uint32_t sel = lv_dropdown_get_selected(dd_gender);
        lv_dropdown_set_options(dd_gender, opts);
        lv_dropdown_set_selected(dd_gender, sel);
    }

    refreshCalibration();
}

/**
 * Modelo -> campos. O sentido que faltava.
 *
 * Esta tela trabalha com os WIDGETS como fonte da verdade: o commitPatientForm
 * rele todos eles ao tocar "Continuar". Sem escrever o modelo nos campos ao
 * abrir, quem escolhesse um paciente na busca via a tela em branco — e o
 * primeiro toque em "Continuar" apagava do modelo o paciente recem-escolhido,
 * porque os campos vazios sobrescrevem.
 *
 * Zero em peso ou altura vira campo VAZIO e nao "0": zero aqui significa "nao
 * informado", e escrever o digito faria o operador achar que ja preencheu.
 */
static void fillFormFromModel(void)
{
    char buf[16];

    /* O que foi digitado antes de "Buscar paciente" vence o que a escolha
     * trouxe — ver searchEvent. Consumido aqui, uma vez. */
    if(s_keepW) hmbl.patient.weightKg = s_typedW;
    if(s_keepH) hmbl.patient.heightCm = s_typedH;
    s_keepW = false;
    s_keepH = false;
    s_formW = hmbl.patient.weightKg;
    s_formH = hmbl.patient.heightCm;

    lv_textarea_set_text(ta_name, hmbl.patient.name);
    lv_textarea_set_text(ta_dob,  hmbl.patient.dateOfBirth);
    lv_dropdown_set_selected(dd_gender, (uint32_t)hmbl.patient.gender);

    if(hmbl.patient.weightKg > 0) {
        lv_snprintf(buf, sizeof(buf), "%u", (unsigned)hmbl.patient.weightKg);
        lv_textarea_set_text(ta_weight, buf);
    }
    else lv_textarea_set_text(ta_weight, "");

    if(hmbl.patient.heightCm > 0) {
        lv_snprintf(buf, sizeof(buf), "%u", (unsigned)hmbl.patient.heightCm);
        lv_textarea_set_text(ta_height, buf);
    }
    else lv_textarea_set_text(ta_height, "");
}

void loadPatientSetupScreen(void)
{
    fillFormFromModel();

    /* O aviso e o "ja mostrei" recomecam a cada entrada: cadastro novo tem de
     * mostrar a pendencia de novo, senao o segundo paciente passaria direto
     * com o aviso que o primeiro ja tinha lido. */
    missingShown = false;
    lv_label_set_text(lb_missing, "");
    markField(ta_dob, true);
    markField(ta_weight, true);
    markField(ta_height, true);

    refreshModeButtons();

    /* Fecha o teclado e volta ao topo.
     *
     * Sair da tela com o teclado aberto e voltar deixava o cadastro comecando
     * pelo meio, com metade da tela ocupada por um teclado que ninguem pediu.
     * Pior: enquanto ele estava la, "Buscar paciente", "Continuar" e o seletor
     * de sexo ficavam sob ele — o toque nao chegava a nenhum, e a tela parecia
     * travada. Encontrado em 18/08/2026 pela varredura de alvos de toque, que
     * acusou 12 comandos inalcancaveis em duas telas. */
    lv_keyboard_set_textarea(kb, NULL);
    lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
    lv_obj_scroll_to_y(wd_patientSetupPage, 0, LV_ANIM_OFF);

    guiShowPage(wd_patientSetupPage);
}

/**
 * A volta de "Buscar paciente" sem escolher ninguem (AUD-CORE-APP-018).
 *
 * Nao passa por loadPatientSetupScreen: ela repreenche do modelo, e o formulario
 * so vai ao modelo no Continuar, entao nome e nascimento digitados sumiriam.
 * Peso e altura guardados por searchEvent saem da reserva, porque continuam nos
 * campos.
 */
void patientSetupResume(void)
{
    s_keepW = false;
    s_keepH = false;
    lv_keyboard_set_textarea(kb, NULL);
    lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
    lv_obj_scroll_to_y(wd_patientSetupPage, 0, LV_ANIM_OFF);
    guiShowPage(wd_patientSetupPage);
}

/* ---------------------------------------------------------------------------
 * Tela 2 — Calibracao e conexao
 *
 * Status por sensor com OK / Em andamento / Falha (ERU-K01, ERU-K02). O botao
 * de iniciar so libera com todos aprovados (ERU-K03).
 *
 * Nao ha ganho, offset nem nenhum parametro tecnico de calibracao na tela: isso
 * fica em log interno. O operador precisa saber se pode comecar, nao ajustar o
 * sensor a beira do leito.
 * ------------------------------------------------------------------------- */

#define SENSOR_COUNT 3

/* ⚠ A TELA DE CALIBRACAO DURA O QUE O MAG LEVA, E O NUMERO NAO E REPETIDO.
 *
 * Ate 31/08/2026 o temporizador era de 900 ms fixos: seis passos, 5,4 s, e a
 * tela anunciava "calibracao aprovada" com o analisador ainda aquecendo. Quem
 * apertasse "Iniciar teste" ali ganhava um exame que comecava do NOSSO lado
 * enquanto o 0xCB nunca saia -- magIniciaExame() recusa antes dos 40 s, e o
 * retorno e descartado de proposito (ver examFlow.c). Divergencia silenciosa
 * entre a tela e o analisador, que e o pior tipo num aparelho de medida.
 *
 * Agora sai de MAG_AUTOCAL_MS por divisao com arredondamento PARA CIMA: seis
 * passos de 6667 ms dao 40002 ms, DOIS milissegundos DEPOIS de o MAG ficar
 * pronto. Para baixo daria 39996 e reabriria a janela, estreita mas real.
 *
 * Se o tempo do MAG mudar, esta tela acompanha sozinha. */
#define CAL_PASSOS  ((uint32_t)SENSOR_COUNT * 2u)
#define CAL_TICK_MS_APARELHO ((MAG_AUTOCAL_MS + CAL_PASSOS - 1u) / CAL_PASSOS)

/* NO SIMULADOR, 1 s POR SENSOR (22/09/2026, pedido: "diminuir estes tempos, 1
 * segundo cada"). La nao ha MAG aquecendo, e os 40 s viravam espera de
 * apresentacao sem nada por tras. So no simulador: no aparelho a regra acima
 * continua, e a bateria cobra as duas (testFlowCalDuracaoAparelhoMs). */
#ifdef QT_SIM
#define CAL_TICK_MS 500u
#else
#define CAL_TICK_MS CAL_TICK_MS_APARELHO
#endif

/* Identificadores, e nao as strings: o nome do sensor tem de acompanhar a
 * troca de idioma. Guardar o id em vez do texto tambem deixa um lugar so para
 * o nome — a tabela do i18n — em vez de dois que podem divergir. */
static const strId_t sensorNameId[SENSOR_COUNT] = {
    STR_SENSOR_O2, STR_SENSOR_CO2, STR_SENSOR_FLOW
};

static struct
{
    lv_obj_t * row;
    lv_obj_t * lb_name;
    lv_obj_t * lb_state;
    calStatus_t status;
} sensorRow[SENSOR_COUNT];

static lv_timer_t * calRunTimer;

/** Passo da cenografia de calibracao. Fica no escopo do arquivo e nao dentro de
 *  calRunTick porque precisa ser zerado ao reentrar na tela: como static local
 *  ele guardava o valor final do exame anterior, o primeiro tick ja encontrava
 *  step >= SENSOR_COUNT*2, pausava o timer na hora e os tres sensores ficavam
 *  em "Aguardando" para sempre — o segundo exame nao calibrava e "Iniciar
 *  teste" nunca liberava. */
static uint8_t calStep;

/* Quando a ultima calibracao terminou e se passou. Guardado aqui, onde o
 * resultado e conhecido, e lido pela tela de servico. Zero = nunca calibrou.
 *
 * Desde 14/08/2026 o calStore.c restaura estes dois no arranque, entao zero
 * voltou a significar "nunca calibrou" de verdade, e nao "nao lembro desde que
 * liguei". A tela de Servico continua dizendo "sem registro" porque, num
 * aparelho novo, e isso mesmo — e o caso do bloco corrompido, que tambem cai
 * em zero, ela distingue por calStoreLastResult(). */
static uint32_t calLastEpoch;
static bool     calLastPassed;

/** Desfecho desta corrida ja carimbado? Zerado a cada entrada na tela. */
static bool     calOutcomeRecorded;

static lv_obj_t * lb_overall;
static lv_obj_t * lb_start;

/**
 * Executa a calibracao: cada sensor passa por "em andamento" e termina
 * aprovado, um a um.
 *
 * Enquanto nao ha sensor de verdade, isto e cenografia — mas cenografia
 * necessaria: sem ela o botao "Iniciar teste" nunca libera e o fluxo fica
 * intransitavel no simulador. Quando o MAG4 existir, quem chama
 * calibrationSetStatus() e o driver, e este timer sai.
 */
static void calRunTick(lv_timer_t * t)
{
    LV_UNUSED(t);

    uint8_t sensor = calStep / 2;
    if(sensor >= SENSOR_COUNT) { lv_timer_pause(calRunTimer); return; }

    calibrationSetStatus(sensor, (calStep % 2 == 0) ? CAL_RUNNING : CAL_PASS);
    calStep++;
}

/**
 * Recomeca a calibracao do zero.
 *
 * Extraido do loadCalibrationScreen em 29/08/2026, quando a tela ganhou o botao
 * "Calibrar de novo" — antes so havia um jeito de recalibrar, que era sair da
 * tela e voltar, e ninguem descobre isso sozinho.
 *
 * calOutcomeRecorded volta a false de proposito: sem isso a nova corrida nao
 * carimbaria o desfecho, e o registro de calibracao continuaria mostrando a
 * hora da anterior.
 */
/**
 * Quanto tempo a tela de calibracao leva do inicio ao fim.
 *
 * Existe para o TESTE poder cobrar a regra: a tela nao pode terminar antes de
 * o MAG ficar pronto. Sem um numero observavel, o caso teria de espiar um
 * temporizador estatico -- ou pior, repetir a formula, e ai passaria verde
 * conferindo a conta contra ela mesma.
 */
uint32_t testFlowCalDuracaoMs(void)
{
    return CAL_TICK_MS * CAL_PASSOS;
}

/** A duracao que o APARELHO usa, mesmo compilado para o simulador: a regra do
 *  MAG continua cobrada pela bateria, que so roda no simulador. */
uint32_t testFlowCalDuracaoAparelhoMs(void)
{
    return CAL_TICK_MS_APARELHO * CAL_PASSOS;
}

static void calRestart(void)
{
    /* Manda o AUTOCAL para o MAG junto com o reinicio da tela. Enquanto nao
     * houver serial ligada isto so anda a maquina de estado -- ver mag.h. */
    (void)magAutoCal();

    for(uint8_t i = 0; i < SENSOR_COUNT; i++) sensorRow[i].status = CAL_PENDING;
    calStep = 0;
    calOutcomeRecorded = false;
    lv_timer_reset(calRunTimer);
    lv_timer_resume(calRunTimer);
}

/**
 * Pedido por quem usou o aparelho: "adicionar a possibilidade de calibrar
 * novamente apos a primeira calibracao" (29/08/2026).
 *
 * Faz sentido clinico: o operador pode ter corrigido uma conexao, trocado a
 * linha de amostragem ou simplesmente querer confirmar antes de comecar um
 * exame que dura uma hora.
 */
static void calRedoEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    calRestart();
    refreshCalibration();
}

static void calBackEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    if(calRunTimer) lv_timer_pause(calRunTimer);

    /* examFlowEnterSetup e nao loadPatientSetupScreen: voltar tem de devolver
     * o ESTADO ao cadastro, e nao so a tela.
     *
     * Carregando so a tela, o estado ficava em EXAM_CALIBRATING; o "Continuar"
     * chama examFlowSetupDone(), que comeca com if(state != EXAM_SETUP) return
     * e desistia em silencio. O operador ficava preso no cadastro, apertando
     * um botao que nao fazia nada. */
    examFlowEnterSetup();
}

static void startEvent(lv_event_t * e)
{
    LV_UNUSED(e);
    examFlowCalibrationPassed();
}

/** Verde/ambar/vermelho aqui NAO contradizem a regra de cor: sao estados, e
 *  falha de calibracao e exatamente a condicao que o vermelho existe para
 *  sinalizar. O que a regra proibe e cor como identidade de parametro. */
static void refreshCalibration(void)
{
    uint8_t pass = 0, fail = 0;

    for(uint8_t i = 0; i < SENSOR_COUNT; i++) {
        const char * txt;
        lv_color_t c;

        switch(sensorRow[i].status) {
        case CAL_PASS:    txt = TXT(STR_CAL_OK);      c = COL_OK;       pass++; break;
        case CAL_RUNNING: txt = TXT(STR_CAL_RUNNING); c = COL_WARN;     break;
        case CAL_FAIL:    txt = TXT(STR_CAL_FAIL);    c = COL_ALARM;    fail++; break;
        default:          txt = TXT(STR_CAL_WAITING); c = COL_TEXT_TER; break;
        }

        lv_label_set_text(sensorRow[i].lb_state, txt);
        lv_obj_set_style_text_color(sensorRow[i].lb_state, c, 0);

        /* O nome tambem, e nao so o estado: ele e escrito na criacao da linha,
         * entao sem isto ficaria no idioma em que a tela nasceu. Cabe aqui
         * porque testFlowTranslateWidgets() termina chamando esta funcao. */
        lv_label_set_text(sensorRow[i].lb_name, TXT(sensorNameId[i]));
    }

    bool ready = (pass == SENSOR_COUNT);

    /* A nota explica por que "Iniciar teste" esta travado, entao so faz
     * sentido enquanto o desfecho e desconhecido. Depois ela vence: ficava
     * dizendo "o teste so pode comecar com os tres sensores aprovados" logo
     * abaixo de "Calibracao aprovada", e no caso reprovado repetia, em tom de
     * instrucao, o que a linha de status ja diz de forma acionavel. */
    if(ready || fail > 0) lv_obj_add_flag(lb_calNote, LV_OBJ_FLAG_HIDDEN);
    else                  lv_obj_remove_flag(lb_calNote, LV_OBJ_FLAG_HIDDEN);

    /* "Calibrar de novo" so existe depois que a corrida TERMINOU, aprovada ou
     * reprovada. Durante o andamento ele nao teria o que reiniciar, e um botao
     * que aparece e some no meio de uma sequencia automatica vira ruido. */
    if(ready || fail > 0) lv_obj_remove_flag(bt_calRedo, LV_OBJ_FLAG_HIDDEN);
    else                  lv_obj_add_flag(bt_calRedo, LV_OBJ_FLAG_HIDDEN);

    if(fail > 0) {
        lv_label_set_text(lb_overall, TXT(STR_CAL_FAILED));
        lv_obj_set_style_text_color(lb_overall, COL_ALARM, 0);
    }
    else if(ready) {
        lv_label_set_text(lb_overall, TXT(STR_CAL_PASSED));
        lv_obj_set_style_text_color(lb_overall, COL_OK, 0);
    }
    else {
        lv_label_set_text(lb_overall, TXT(STR_CAL_IN_PROGRESS));
        lv_obj_set_style_text_color(lb_overall, COL_TEXT_SEC, 0);
    }

    /* O botao so libera com tudo aprovado (ERU-K03). Desabilitado de verdade,
     * nao apenas apagado: comecar um teste com sensor reprovado produz um
     * numero que parece valido e nao e. */
    /* Registra o desfecho no instante em que ele fica conhecido, e nao quando
     * o operador aperta "Iniciar teste": calibracao que passou e depois foi
     * abandonada continua tendo acontecido.
     *
     * UMA VEZ POR CORRIDA, e nao a cada refresh. Esta funcao tambem roda na
     * troca de idioma e ao redesenhar a tela, e sem a trava o carimbo de hora
     * avancava sem que calibracao nenhuma tivesse acontecido — o registro
     * passaria a dizer "calibrado agora" sobre um resultado de meia hora atras.
     * Passou a importar mais desde que o desfecho e gravado em disco: sem isto
     * cada redesenho viraria uma escrita. */
    if((ready || fail) && !calOutcomeRecorded) {
        calOutcomeRecorded = true;
        calLastEpoch  = appNowEpoch();
        calLastPassed = ready;
        calStoreSaveIfChanged();
    }

    if(ready) {
        lv_obj_remove_state(bt_start, LV_STATE_DISABLED);
        lv_obj_set_style_bg_color(bt_start, COL_ACCENT, 0);
        lv_obj_set_style_text_color(lb_start, COL_ON_ACCENT, 0);
    }
    else {
        lv_obj_add_state(bt_start, LV_STATE_DISABLED);
        lv_obj_set_style_bg_color(bt_start, COL_BG_PANEL, 0);
        lv_obj_set_style_text_color(lb_start, COL_TEXT_TER, 0);
    }
}

void calibrationSetStatus(uint8_t sensorIdx, calStatus_t st)
{
    if(sensorIdx >= SENSOR_COUNT) return;
    sensorRow[sensorIdx].status = st;
    refreshCalibration();
}

void calibrationInit(void)
{
    wd_calibrationPage = makePage();
    lb_calTitle = makeTitle(wd_calibrationPage, STR_CALIB_TITLE);

    for(uint8_t i = 0; i < SENSOR_COUNT; i++) {
        lv_obj_t * row = lv_obj_create(wd_calibrationPage);
        lv_obj_remove_flag(row, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_size(row, 560, 64);
        lv_obj_set_pos(row, 24, 72 + i * 76);
        lv_obj_set_style_bg_color(row, COL_BG_PANEL, 0);
        lv_obj_set_style_border_color(row, COL_BORDER, 0);
        lv_obj_set_style_border_width(row, 1, 0);
        lv_obj_set_style_radius(row, 6, 0);
        lv_obj_set_style_pad_all(row, 0, 0);

        lv_obj_t * n = lv_label_create(row);
        lv_label_set_text(n, TXT(sensorNameId[i]));
        lv_obj_set_style_text_font(n, &lv_font_tt_20, 0);
        lv_obj_set_style_text_color(n, COL_TEXT, 0);
        lv_obj_align(n, LV_ALIGN_LEFT_MID, 16, 0);

        lv_obj_t * s = lv_label_create(row);
        lv_obj_set_style_text_font(s, &lv_font_tt_20, 0);
        lv_obj_align(s, LV_ALIGN_RIGHT_MID, -16, 0);

        sensorRow[i].row = row;
        sensorRow[i].lb_name = n;
        sensorRow[i].lb_state = s;
        sensorRow[i].status = CAL_PENDING;
    }

    lb_overall = lv_label_create(wd_calibrationPage);
    lv_obj_set_style_text_font(lb_overall, &lv_font_tt_20, 0);
    lv_obj_set_pos(lb_overall, 24, 308);

    lv_obj_t * note = lv_label_create(wd_calibrationPage);
    lb_calNote = note;
    lv_obj_set_style_text_font(note, &lv_font_tt_20, 0);
    lv_obj_set_style_text_color(note, COL_TEXT_TER, 0);
    lv_obj_set_pos(note, 24, 336);

    bt_calBack = makeButton(wd_calibrationPage, "", false, 160,
                                       LV_ALIGN_BOTTOM_LEFT, 24, -24);
    lv_obj_add_event_cb(bt_calBack, calBackEvent, LV_EVENT_CLICKED, NULL);

    calRunTimer = lv_timer_create(calRunTick, CAL_TICK_MS, NULL);
    lv_timer_pause(calRunTimer);

    /* Entre "Voltar" (24..184) e "Iniciar teste" (556..776), com folga dos dois.
     * Secundario de proposito: recalibrar e uma acao de correcao, nao o
     * caminho normal — o botao primario da tela continua sendo o que segue. */
    bt_calRedo = makeButton(wd_calibrationPage, "", false, 200,
                            LV_ALIGN_BOTTOM_LEFT, 200, -24);
    lb_calRedo = lv_obj_get_child(bt_calRedo, 0);
    lv_obj_add_event_cb(bt_calRedo, calRedoEvent, LV_EVENT_CLICKED, NULL);
    lv_obj_add_flag(bt_calRedo, LV_OBJ_FLAG_HIDDEN);

    bt_start = makeButton(wd_calibrationPage, "", true,
                          220, LV_ALIGN_BOTTOM_RIGHT, -24, -24);
    lb_start = lv_obj_get_child(bt_start, 0);
    lv_obj_add_event_cb(bt_start, startEvent, LV_EVENT_CLICKED, NULL);

    /* Aqui e nao no fim de patientSetupInit: testFlowTranslateWidgets chama
     * refreshCalibration, que toca widgets criados NESTA funcao. O splash
     * inicializa o cadastro antes da calibracao, entao chamar la encontraria
     * ponteiros nulos — e lv_label_set_text(NULL) dispara LV_ASSERT, cujo
     * handler e while(1): trava no arranque sem crash e sem log.
     *
     * Sem esta chamada os rotulos dos campos ficavam com o "Text" padrao do
     * LVGL, porque makeField deixou de escrever o texto quando passou a
     * devolver o rotulo para a tabela de traducao. */
    testFlowTranslateWidgets();
}

lv_obj_t * patientContinueButton(void) { return bt_continue; }
lv_obj_t * calibrationBackButton(void) { return bt_calBack; }
lv_obj_t * patientBackButton(void)     { return bt_patientBack; }
lv_obj_t * patientModeTitle(void)      { return lb_modeTitle; }
lv_obj_t * patientTypeSpotButton(void) { return bt_typeSpot; }
lv_obj_t * patientTypeContButton(void) { return bt_typeCont; }
lv_obj_t * patientNameField(void)   { return ta_name; }
lv_obj_t * patientDobField(void)    { return ta_dob; }
/* Para o teste olhar o teclado, e nao so o estado do foco: sair da tela com
 * ele aberto ja cobriu tres comandos sem ninguem perceber. */
lv_obj_t * patientKeyboard(void)    { return kb; }
lv_obj_t * patientWeightField(void) { return ta_weight; }
lv_obj_t * patientHeightField(void) { return ta_height; }

lv_obj_t * patientSearchButton(void)   { return bt_search; }
lv_obj_t * patientModeHint(void)       { return lb_modeHint; }
lv_obj_t * patientMissingLabel(void)   { return lb_missing; }
lv_obj_t * calibrationStartButton(void){ return bt_start; }

void patientSetFieldsForTest(const char * name, const char * dob,
                             uint16_t weightKg, uint16_t heightCm,
                             patientGender_t gender)
{
    char buf[16];
    /* Escreve no dropdown e nao em hmbl.patient: commitPatientForm rele o
     * widget, entao escrever no modelo seria sobrescrito no proximo toque. */
    lv_dropdown_set_selected(dd_gender, (uint32_t)gender);
    lv_textarea_set_text(ta_name, name);
    lv_textarea_set_text(ta_dob, dob);
    lv_snprintf(buf, sizeof(buf), "%u", (unsigned)weightKg);
    lv_textarea_set_text(ta_weight, buf);
    lv_snprintf(buf, sizeof(buf), "%u", (unsigned)heightCm);
    lv_textarea_set_text(ta_height, buf);
}

uint32_t calibrationLastEpoch(void)  { return calLastEpoch; }
bool     calibrationLastPassed(void) { return calLastPassed; }

void calibrationSetLastRecord(uint32_t epoch, bool passed)
{
    calLastEpoch  = epoch;
    calLastPassed = passed;

    /* NAO mexe em calOutcomeRecorded: ele e da corrida em andamento, e nao ha
     * corrida em andamento no arranque. Restaurar o registro do disco nao pode
     * impedir que a proxima calibracao carimbe o desfecho dela. */
}

uint8_t calibrationDebugStep(void)
{
    return calStep;
}

void loadCalibrationScreen(void)
{
    /* Recomeca do zero a cada entrada: reaproveitar o resultado anterior
     * deixaria passar um teste com sensor que ja nao esta conectado. */
    calRestart();

    guiShowPage(wd_calibrationPage);
    refreshCalibration();
}
