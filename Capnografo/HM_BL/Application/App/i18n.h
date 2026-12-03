/**
 * @file i18n.h
 * @brief Tabela central de textos.
 *
 * As telas do calorimetro nasceram com texto fixo em portugues, e o seletor de
 * idioma herdado do capnografo so mudava a propria tela de ajustes gerais — um
 * controle que prometia o que o aparelho nao fazia.
 *
 * Aqui a tabela e uma so, indexada por identificador e idioma. Cada tela chama
 * TXT(ID) e nao guarda literal nenhum, entao acrescentar um idioma passa a ser
 * preencher uma coluna, sem tocar em tela alguma.
 *
 * NAO ENTRAM AQUI: nomes de parametro e unidades — VO2, VCO2, RQ, FiO2,
 * kcal/d, mL/min, irpm. Sao internacionais e traduzi-los criaria divergencia
 * entre a tela e o CSV, que o medico abre em qualquer idioma.
 *
 * COM ACENTOS: os textos da tabela em i18n.c sao acentuados (pt e es, por
 * exemplo STR_SUBTITLE e STR_EXAMS em i18n.c). Este cabecalho e os
 * comentarios seguem sem acento, como o resto do codigo; o que a tela mostra
 * vem da tabela.
 *
 * >>> INGLES E ESPANHOL PRECISAM DE REVISAO <<<
 * As frases clinicas foram traduzidas por quem escreveu o codigo, nao por
 * falante nativo nem por profissional da area. "Avalie hiperalimentacao" e
 * "verifique vazamento" carregam sentido clinico que uma traducao literal pode
 * perder. Antes de qualquer uso fora de bancada, precisam passar por alguem
 * que domine o idioma E o dominio.
 */

#ifndef APPLICATION_APP_I18N_H_
#define APPLICATION_APP_I18N_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "app.h"

typedef enum {
    /* ----- comuns ----- */
    STR_BACK, STR_START, STR_CANCEL, STR_YES_NO_PLACEHOLDER,

    /* ----- tela inicial ----- */
    STR_SUBTITLE,
    STR_NEW_EXAM, STR_NEW_EXAM_HINT,
    STR_EXAMS, STR_EXAMS_HINT,
    STR_SETTINGS_CARD, STR_SETTINGS_HINT,
    STR_READY, STR_READY_HINT,
    STR_READY_CHECK, STR_READY_CHECK_HINT,
    STR_NOT_READY, STR_NOT_READY_HINT,
    STR_EXAM_RUNNING, STR_EXAM_RUNNING_HINT,
    STR_EXAM_FINISHED, STR_RESUME_HINT,
    /* exame encerrado pelo teto de 24 h (P-23) */
    STR_AUTO_FINISHED, STR_AUTO_FINISHED_HOME, STR_AUTO_FINISHED_HINT,
    STR_INTERRUPTED_HOME, STR_INTERRUPTED_LAST, STR_INTERRUPTED_NOTE, STR_INTERRUPTED,
    STR_NO_DATE,
    STR_EXAM_DAMAGED, STR_EXAM_NEWER, STR_ONLY_DELETE,
    /* Desenho 1b. Os rotulos das celulas de leitura reaproveitam
     * STR_SENSOR_O2/CO2/FLOW da calibracao — e o mesmo sensor. */
    STR_HOME_BATTERY, STR_HOME_CAL_GAS, STR_HOME_CALIBRATE,

    /* ----- paciente e modo ----- */
    STR_PATIENT_TITLE, STR_ID, STR_DOB, STR_WEIGHT, STR_HEIGHT, STR_SEX,
    STR_SEX_UNKNOWN, STR_SEX_MALE, STR_SEX_FEMALE,
    STR_TEST_MODE, STR_MODE_VENT, STR_MODE_SPONT, STR_MODE_HINT,
    STR_CONTINUE, STR_DOB_INVALID, STR_INCOMPLETE, STR_ANTHRO_FROM_EXAM,

    /* ----- calibracao ----- */
    STR_CALIB_TITLE, STR_SENSOR_O2, STR_SENSOR_CO2, STR_SENSOR_FLOW,
    STR_CAL_WAITING, STR_CAL_RUNNING, STR_CAL_OK, STR_CAL_FAIL,
    STR_CAL_IN_PROGRESS, STR_CAL_PASSED, STR_CAL_FAILED, STR_CAL_NEED_ALL,
    STR_CAL_REDO,
    STR_START_TEST,

    /* ----- monitoracao ----- */
    STR_MODE_VENT_HDR, STR_MODE_SPONT_HDR,
    STR_COLLECTING, STR_TEST_DONE, STR_READY_TO_START, STR_SIGNAL_BAD,
    STR_HOME, STR_ABORT, STR_INFO, STR_MARKER, STR_MARKER_NEXT,
    STR_MARKER_NEED_REC, STR_START_REC, STR_SAVE_FINISH, STR_NEW_EXAM_BTN,
    STR_MAG_WAIT_BTN, STR_MAG_BUSY, STR_MAG_NO_REPLY,
    /* nota do marcador de evento */
    STR_NOTE_TITLE, STR_NOTE_HINT, STR_NOTE_SAVE, STR_NOTE_SKIP,
    STR_NOTE_SAVED, STR_NOTE_FULL, STR_NOTE_FAILED,
    /* confirmacao de abortar a gravacao (R-8) */
    STR_ABORT_ASK, STR_ABORT_WARN_SUB, STR_ABORT_KEEP, STR_ABORT_DISCARD,
    /* repetir exame do encerrado (decisao 3) e o acesso aos limites (4) */
    STR_REPEAT_ASK, STR_REPEAT_WARN, STR_REPEAT_WARN_SUB, STR_LIMITS_BTN,
    STR_TRENDS,
    STR_SPAN_ALL,
    /* tipo de exame: pontual ou continuo */
    STR_EXAM_TYPE, STR_TYPE_SPOT, STR_TYPE_CONT, STR_TYPE_HINT,
    STR_SUBSTRATES, STR_FAT, STR_CARB, STR_PROT_NA,
    /* D-20 (27/10/2026): o PROT pelo nitrogenio urinario. */
    STR_PROT, STR_UREN_TITLE, STR_UREN_UNIT, STR_UREN_HINT, STR_UREN_RANGE,
    STR_UREN_SAVE, STR_UREN_REMOVE, STR_UREN_OLD, STR_UREN_FAIL, STR_UREN_BTN,
    /* rotulos da linha de identificacao da monitoracao */
    STR_HDR_PATIENT, STR_HDR_AGE, STR_HDR_HEIGHT, STR_HDR_WEIGHT,
    STR_PRED_NA, STR_PRED_PCT, STR_PRED_PCT_RES, STR_RQ_NORMAL,

    /* ----- painel de informacoes ----- */
    STR_INFO_PATIENT, STR_INFO_NOT_ID, STR_INFO_AGE, STR_INFO_NO_AGE,
    STR_INFO_ENERGY, STR_INFO_MEASURED, STR_INFO_PREDICTED,
    STR_INFO_PRED_NOTE, STR_INFO_PRED_MISSING,
    STR_INFO_EXAM, STR_INFO_ELAPSED, STR_INFO_INTERVAL, STR_INFO_MARKERS,
    STR_INFO_QUALITY, STR_INFO_VARIATION, STR_INFO_STEADY, STR_INFO_NOT_STEADY,
    STR_INFO_SIGNAL_OK, STR_INFO_SIGNAL_BAD, STR_CLOSE,
    /* resumo diario (desenho do William, 21/09/2026) */
    STR_DAILY_TITLE, STR_DAILY_HINT, STR_DAILY_ENERGY, STR_DAILY_EXAM,
    STR_DAILY_QUALITY, STR_DAILY_PRED_NOTE, STR_DAILY_VALID, STR_DAILY_STEADY,
    STR_DAILY_DAY_N, STR_DAILY_TODAY, STR_DAILY_NOW,

    /* ----- exames ----- */
    STR_EXAMS_TITLE, STR_NO_EXAMS, STR_EXPORT_CSV, STR_EXPORTED,
    STR_EXPORT_FAIL, STR_UNIDENTIFIED, STR_MIN_SHORT, STR_SEC_SHORT,
    /* Horas e dias existem por causa do modo continuo: um exame de quatro
     * dias aparecia como "5760 min", que e um numero que ninguem le. */
    STR_HOUR_SHORT, STR_DAY_SHORT,

    /* ----- barra de status e desligamento ----- */
    STR_NO_PATIENT, STR_RECORDING, STR_SHUTTING_DOWN,

    /* Legenda do grafico metabolico. O painel de Info nao entra aqui: todas as
     * strings dele ja existem na secao "painel de informacoes", acima. */
    STR_KCAL_DAY,

    /* ----- configuracoes ----- */
    STR_SETTINGS_TITLE, STR_SAMPLE_INTERVAL, STR_SAMPLE_HINT,
    STR_AVG_INTERVAL, STR_BRIGHTNESS, STR_VOLUME, STR_ALARM_CANNOT_MUTE,
    STR_DATETIME_LANG, STR_OPEN_GENERAL, STR_ALARM_LIMITS, STR_SERVICE_DIAG,

    /* ----- limites de alarme ----- */
    STR_LIMITS_TITLE, STR_LIMITS_WARN, STR_MIN, STR_MAX, STR_LOAD_SUGGESTED,

    /* ----- servico ----- */
    STR_SERVICE_TITLE, STR_LINK, STR_LINK_STATE, STR_LINK_UP, STR_LINK_DOWN,
    STR_FRAMES_RX, STR_FRAMES_LOST, STR_SINCE_LAST,
    STR_IDENT, STR_FIRMWARE, STR_UPTIME, STR_LAST_CALIB, STR_NO_RECORD,
    STR_CAL_RECORD_LOST,
    STR_MAINT, STR_ALARM_AUDIBLE_Q, STR_TEST_ALARM, STR_PLAYING,
    STR_HEARD_THREE, STR_RESET_COUNTERS, STR_FACTORY_RESET,
    STR_FACTORY_CONFIRM, STR_RESTORE,

    /* ----- alarmes ----- */
    STR_AL_FIO2_LOW, STR_AL_FIO2_HIGH, STR_AL_VO2_LOW, STR_AL_VO2_HIGH,
    STR_AL_VCO2_LOW, STR_AL_VCO2_HIGH, STR_AL_REE_LOW, STR_AL_REE_HIGH,
    STR_AL_RQ_LOW, STR_AL_RQ_HIGH, STR_AL_FR_LOW, STR_AL_FR_HIGH,
    STR_AL_SENSOR_LINK, STR_AL_SENSOR_FAIL, STR_AL_SIGNAL_BAD,
    STR_AL_CALIB_EXPIRED, STR_AL_STORAGE_FAIL, STR_AL_LIMITS_LOST, STR_AL_CONFIG_SAVE,
    STR_AL_CLOCK_UNSET,
    STR_REC_FAIL, STR_SAVE_FAIL,
    STR_DELETE, STR_DELETE_ASK, STR_DELETE_WARN, STR_DELETED,
    STR_DELETE_WARN_SUB, STR_DELETE_EXAM, STR_DEL_WHEN, STR_DEL_DURATION,
    STR_DELETE_FAIL, STR_DELETE_BUSY, STR_OF,
    STR_ENERGY_ACC, STR_FIO2_LIMIT, STR_ACCUMULATED,

    /* ----- fatores de calibracao (tela de calibracao) ----- */
    STR_CALF_WARMUP, STR_CALF_AMB_PRESS, STR_CALF_ANA_PRESS,
    STR_CALF_O2_TRIM, STR_CALF_O2_GAIN, STR_CALF_O2_BASE_SPONT,
    STR_CALF_O2_BASE_VENT, STR_CALF_CO2_TRIM, STR_CALF_CO2_GAIN,
    STR_CALF_CO2_BASE, STR_CALF_FIO2, STR_CALF_FICO2,
    STR_CAL_TITLE, STR_CAL_BTN, STR_CAL_NEVER, STR_CAL_LAST,
    STR_CAL_PASS, STR_CAL_OUT_OF_RANGE, STR_CAL_RANGE, STR_CAL_DEFAULTS,
    STR_CAL_REFS, STR_CAL_REF_HINT, STR_CAL_GAS_O2, STR_CAL_GAS_CO2,
    STR_CAL_WARMUP_HINT, STR_CAL_DEFAULTS_CONFIRM,

    /* ----- cadastro e calibracao pre-exame ----- */
    /* STR_TEST_MODE, STR_MODE_HINT e STR_START_TEST ja existiam mais acima —
     * estavam na tabela e NINGUEM os usava, como a faixa de alarme. */
    STR_CAL_SENSORS_NOTE, STR_PRED_EQ, STR_PRED_HINT, STR_LICENSES,
    STR_LIC_INTRO, STR_LIC_BTN,
    STR_RESULT_TITLE, STR_BEST_WINDOW, STR_WINDOW_START, STR_WINDOW_END,
    STR_SAMPLES, STR_SUSPECT_SAMPLES, STR_STEADY_YES, STR_STEADY_NO,
    STR_STEADY_SHORT,
    STR_EXAM_TOO_SHORT, STR_NO_VALID_WINDOW, STR_GO_TO_EXAMS, STR_OPEN,
    STR_SEARCH_PATIENT, STR_FILTER_BY_NAME, STR_NO_PATIENTS,
    STR_NO_PATIENT_MATCH, STR_EXAMS_SHORT, STR_EXAM_SHORT_ONE,

    /* ----- ajustes gerais (eram tabela propria em general.c) ----- */
    STR_GEN_TITLE, STR_GEN_LANG_OPTS, STR_GEN_LANG, STR_GEN_HOURFMT_OPTS,
    STR_GEN_THEME, STR_GEN_THEME_OPTS, STR_GEN_THEME_HINT,
    STR_GEN_HOURFMT, STR_GEN_DATEFMT, STR_GEN_DATEFMT_OPTS,
    STR_GEN_HOUR, STR_GEN_MIN, STR_GEN_SEC,
    STR_GEN_DAY, STR_GEN_MONTH, STR_GEN_YEAR, STR_GEN_MONTHS,

    STR_COUNT
} strId_t;

/** Texto no idioma corrente. */
const char * TXT(strId_t id);

/** "exame" ou "exames", conforme a contagem, no idioma corrente. Ate
 *  14/10/2026 a contagem saia sempre no plural: "1 exames". */
const char * txtExams(uint32_t n);

/** Reaplica todos os textos das telas. Chamada quando o idioma muda. */
void i18nRetranslateAll(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_I18N_H_ */
