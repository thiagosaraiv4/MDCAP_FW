/**
 * @file app.h
 * @brief Header file for the main application module.
 *
 * This header file provides declarations for the main application functionalities
 * using LVGL (Light and Versatile Graphics Library).
 *
 * @date 2024-04-21
 * @author Samuel Almeida
 */

#ifndef APP_H
#define APP_H

#ifdef __cplusplus
extern "C" {
#endif

#include <lvgl.h>
#include <time.h>
#include <main.h>

#define ICON_MUSIC  			"ý"
#define ICON_FLASH  			"þ"
#define ICON_MINUS_CIRCLED  	"ÿ"
#define ICON_OK_CIRCLED  		"Ā"
#define ICON_USER  				"ā"
#define ICON_LOCK_OPEN  		"Ă"
#define ICON_LOCK  				"ă"
#define ICON_HOME  				"Ą"
#define ICON_CLOCK  			"ą"
#define ICON_CALENDAR  			"Ć"
#define ICON_ZOOM_IN  			"ć"
#define ICON_ZOOM_OUT  			"Ĉ"
#define ICON_GLOBE  			"ĉ"
#define ICON_ADJUST  			"Ċ"
#define ICON_BAT1  				"ċ"
#define ICON_BAT2  				"Č"
#define ICON_BAT3  				"č"
#define ICON_BAT_CHARGE  		"Ď"
#define ICON_BAT4  				"ď"
#define ICON_DOWN_OPEN  		"Đ"
#define ICON_BLOCK  			"đ"
#define ICON_CANCEL_ALT_FILLED  "Ē"
#define ICON_ATTENTION  		"ē"
#define ICON_BELL  				"Ĕ"
#define ICON_COG  				"ĕ"
#define ICON_WRENCH  			"Ė"
#define ICON_BLOCK_1  			"ė"
#define ICON_RIGHT_BIG  		"Ę"
#define ICON_PLUS_CIRCLED  		"ę"
#define ICON_CANCEL_CIRCLED  	"Ě"
#define ICON_HEART_EMPTY  		"ě"
#define ICON_WARNING_EMPTY  	"Ĝ"
#define ICON_LEFT_BIG  			"ĝ"
#define ICON_UP_BIG  			"Ğ"
#define ICON_DOWN_BIG  			"ğ"
#define ICON_LEFT_OPEN  		"Ġ"
#define ICON_RIGHT_OPEN  		"ġ"
#define ICON_UP_OPEN  			"Ģ"
#define ICON_OK  				"ģ"
#define ICON_LEVEL_UP  			"Ĥ"
#define ICON_LUNG  				"ĥ"
#define ICON_KEYBOARD			"Ħ"
#define ICON_ELLIPSIS_VERT		"ħ"
#define ICON_SLIDERS			"Ĩ"
#define ICON_WIFI				"ĩ"
#define ICON_BELL_OFF_EMPTY		"Ī"
#define ICON_TRASH				"ī"
#define ICON_HEARTBEAT			"Ĭ"
#define ICON_VENUS				"ĭ"
#define ICON_MARS				"Į"
#define ICON_BLUETOOTH			"į"
#define ICON_ADDRESS_CARD		"İ"

/**
 * @brief Weak attribute definition.
 *
 * This attribute is used to define weakly linked functions.
 */
#ifndef __WEAK
#define __WEAK __attribute__((weak))
#endif

#define IDIOM hmbl.settings.general.idiom

/**
 * @brief Enumeration for sensor types.
 */
typedef enum
{
    EtCO2, /**< End-tidal CO2 sensor. */
    SpO2,  /**< Oxygen saturation sensor. */
    FR,    /**< Respiratory rate sensor. */
    PR,    /**< Pulse rate sensor. */
    REE,   /**< Resting Energy Expenditure (calorimetry). */
    RQ,    /**< Respiratory Quotient (calorimetry). */
    VO2,   /**< Oxygen consumption (calorimetry). */
    VCO2,  /**< CO2 production (calorimetry). */
    FiO2,  /**< Fraction of inspired O2 (calorimetry). */
    FeO2,  /**< Fraction of expired O2 (calorimetry). */
    FeCO2, /**< Fraction of expired CO2 (calorimetry). */
    _VAR_NUM_ /**< Number of sensor types. */
} sensor_t;

/**
 * @brief Modo de teste do calorimetro (ERU-M01, ERU-M02).
 *
 * Sao apenas dois, simplificacao deliberada em relacao aos tres modos dos
 * equipamentos de referencia. O modo decide quais parametros aparecem na tela
 * de monitoramento: VT/VE/RF so existem com ventilador (ERU-P07).
 */
typedef enum
{
    MODE_VENTILATOR, /**< Paciente sob ventilacao mecanica. */
    MODE_SPONTANEOUS /**< Respiracao espontanea, com mascara. */
} testMode_t;

/**
 * Duracao pretendida do exame. ORTOGONAL ao modo: as duas perguntas sao
 * diferentes — "por onde o paciente respira" e "por quanto tempo se mede".
 *
 * Nao muda o que e gravado, e sim o que a tela assume. Um exame pontual e
 * respondido pela media do trecho estavel; um continuo, pela tendencia dos
 * dias. Abrir um exame de quatro dias procurando os melhores cinco minutos
 * responde a pergunta errada — e leva alguns segundos varrendo 34.560 amostras
 * para isso.
 */
typedef enum
{
    EXAM_SPOT,      /**< Medida pontual, de dezenas de minutos. */
    EXAM_CONTINUOUS /**< Ate o paciente sair do leito: dias. */
} examType_t;

/**
 * @brief Enum representing patient gender.
 */
typedef enum
{
    UNKNOW, /**< Unknown gender */
    MALE,   /**< Male gender */
    FEMALE  /**< Female gender */
} patientGender_t;

/**
 * @brief Enum representing system languages.
 */
typedef enum
{
    PORTUGUESE, /**< Portuguese language */
    ENGLISH,    /**< English language */
    SPANISH,    /**< Spanish language */
    __NUM_LANG__ /**< Number of languages */
} systemLang_t;

/**
 * @brief Enum representing date formats.
 */
typedef enum
{
    DD_MM_AAAA, /**< Day-Month-Year format */
    AAAA_MM_DD, /**< Year-Month-Day format */
    AAAA_DD_MM, /**< Year-Day-Month format */
    __NUM_DATA_F__ /**< Number of date formats */
} dateFormat_t;

/**
 * @brief Enum representing hour formats.
 */
typedef enum
{
    HH_12, /**< 12-hour format */
    HH_24, /**< 24-hour format */
    __NUM_HOUR_F__ /**< Number of hour formats */
} hourFormat_t;

/**
 * @brief Default alarm configuration values for each sensor.
 */
#define DEFAULT_MIN_ENABLE false
#define DEFAULT_MAX_ENABLE true
#define DEFAULT_MIN_THRESHOLD 0
#define DEFAULT_MAX_THRESHOLD 120

/**
 * @brief Padrão de alarme para as variáveis de calorimetria (REE, RQ, VO2, VCO2, FiO2,
 *        FeO2, FeCO2).
 *
 * Estas variáveis ficam com o alarme DESATIVADO de fábrica. O limiar genérico de 120 do
 * DEFAULT_MAX_THRESHOLD não faz sentido nas suas unidades — REE normal ronda os
 * 1800 Kcal/d e VO2 os 250 mL/min, ou seja, um paciente saudável dispararia alarme
 * permanente. Quem liga cada limite é o operador, na tela de limites (gui/calAlarms.c).
 */
#define DEFAULT_CAL_MIN_ENABLE false
#define DEFAULT_CAL_MAX_ENABLE false

// General settings
#define DEFAULT_IDIOM       PORTUGUESE
#define DEFAULT_DATE_FORMAT DD_MM_AAAA
#define DEFAULT_HOUR_FORMAT HH_24
#define DEFAULT_VOLUME 50
#define DEFAULT_BACKLIGHT 70
#define DEFAULT_SAMPLE_INTERVAL_S   10
#define DEFAULT_AVERAGE_INTERVAL_M   5

// SpO2 sensor settings
#define DEFAULT_SPO2_RANGE 150
#define DEFAULT_SPO2_TEND 50
#define DEFAULT_PR_RANGE 80
#define DEFAULT_SPO2_CHART_SPEED 6.3f

// CO2 sensor settings
#define DEFAULT_CO2_RANGE 150
#define DEFAULT_CO2_TEND 50
#define DEFAULT_FR_RANGE 80
#define DEFAULT_CO2_CHART_SPEED 6.3f


/**
 * @brief Structure representing a HM_BL system.
 */
typedef struct
{
    /**
     * @brief Structure containing sensor data.
     */
    struct
    {
    	uint16_t FR;    /**< Respiratory rate. */
    	float REE;      /**< Resting Energy Expenditure (Kcal/d). */
    	float RQ;       /**< Respiratory Quotient (dimensionless). */
    	float VO2;      /**< O2 consumption (mL/min). */
    	float VCO2;     /**< CO2 production (mL/min). */
    	float FiO2;     /**< Fraction of inspired O2 (%). */
    	float FeO2;     /**< Fraction of expired O2 (%). */
    	float FeCO2;    /**< Fraction of expired CO2 (%). */
    	uint16_t VT;    /**< Volume corrente expirado (mL). So no modo Ventilador. */
    	float VE;       /**< Volume minuto (L/min). So no modo Ventilador. */
    } sensorData;

    /**
     * @brief Structure containing system settings.
     */
    struct
    {
        /**
         * @brief Structure containing configurable alarms.
         */
        struct
        {
            bool minEnable; /**< Enable minimum threshold for EtCO2 alarm. */
            bool maxEnable; /**< Enable maximum threshold for EtCO2 alarm. */
            int16_t min;    /**< Minimum threshold for EtCO2 alarm. */
            int16_t max;    /**< Maximum threshold for EtCO2 alarm. */
        } Alarms[_VAR_NUM_];

        /**
         * @brief Structure containing general settings.
         */
        struct
        {
            systemLang_t idiom;     /**< Language of the system. */
            dateFormat_t dateFormat; /**< Format of the data. */
            hourFormat_t hourFormat; /**< Format of the time. */
            uint8_t volume;         /**< Volume level of the system. */
            uint8_t backLigth;      /**< Backlight level of the display. */
            uint16_t sampleIntervalS;    /**< Intervalo entre amostras gravadas (s). */
            uint16_t averageIntervalMin; /**< Janela da media exibida (min). */
        } general;

        /**
         * @brief Structure containing SpO2 sensor settings.
         */
        struct
        {
            uint8_t SpO2Range;     /**< Range of SpO2 values. */
            uint8_t SpO2Tend;      /**< Tendencies of SpO2 values. */
            uint8_t prRange;       /**< Range of pulse rate values. */
            float chartSpeed;      /**< Speed of the chart display. */
        } sensorSpO2;

        /**
         * @brief Structure containing CO2 sensor settings.
         */
        struct
        {
            uint8_t CO2Range;      /**< Range of CO2 values. */
            uint8_t CO2Tend;       /**< Tendencies of CO2 values. */
            uint8_t frRange;       /**< Range of respiratory rate values. */
            float chartSpeed;      /**< Speed of the chart display. */
        } sensorCO2;
    } settings;

    struct
    {
        testMode_t testMode;   /**< Ventilador ou Espontaneo (ERU-M01/M02). */
        examType_t examType;   /**< Pontual ou continuo. Escolhido no cadastro. */
        /** Nitrogenio urinario de 24 h do exame da monitoracao, em decigramas;
         *  0 = nao informado (D-20, 27/10/2026). Zera com exame novo. */
        uint16_t urineN_dg;
        /* Havia aqui um `uint32_t elapsedSec`, o relogio da barra superior.
         * Saiu em 24/09/2026: contava tiques da tela em qualquer estado e
         * nunca era zerado. O cabecalho usa examFlowElapsedSec(). */

        /* Havia aqui um `bool silent`. Saiu em 04/09/2026 junto com silent():
         * era mudo de audio SEM PRAZO, lido por driveTone() e invisivel para
         * alarmsAudioPaused(). O silenciamento do produto e alarmsSilence(),
         * com os 120 s da norma. */
    }monitor;

    /**
     * @brief Structure containing patient information.
     */
    struct
    {
        char name[50];           /**< Patient's name. */
        char dateOfBirth[20];    /**< Date of birth of the patient. */
        patientGender_t gender;  /**< Gender of the patient. */
        uint16_t weightKg;       /**< Peso (kg). Entra no predito de REE. */
        uint16_t heightCm;       /**< Altura (cm). Entra no predito de REE. */
    } patient;

    /**
     * @brief Structure containing battery information.
     *
     * Read battery stats from the BQ27441-G1A
     */
    struct
    {
        unsigned int soc;        /**< Read state-of-charge (%). */
        unsigned int volts;      /**< Read battery voltage (mV). */
        int current;             /**< Read average current (mA). */
        unsigned int fullCapacity; /**< Read full capacity (mAh). */
        unsigned int capacity;   /**< Read remaining capacity (mAh). */
        int power;               /**< Read average power draw (mW). */
        int health;              /**< Read state-of-health (%). */
        bool Charging;           /**< Charging status flag. */
        /**
         * O medidor respondeu?
         *
         * Falso quando nao ha BQ27441 no barramento -- que e o caso do kit de
         * avaliacao. Existe porque, sem ele, "0%" seria indistinguivel de
         * bateria descarregada: o aparelho anunciaria emergencia onde nao ha
         * nem bateria. Com ele, a barra mostra "--%" e esconde o icone.
         *
         * Criterio: tensao igual a zero. Bateria descarregada de verdade
         * ainda reporta uns 3000 mV; 0 mV e o medidor mudo.
         */
        bool valido;
    } batt;

    bool powerOn;

} system_t;


/**
 * @brief Array of strings representing system languages.
 *
 * This type defines an array of constant character pointers (strings)
 * for each language supported by the system.
 */
typedef const char* strLang_t[__NUM_LANG__];

/**
 * @brief External input device for keypad.
 */
extern lv_indev_t * indev_keypad;

/**
 * @brief LVGL object representing the status bar.
 */
extern lv_obj_t * StatusBar;

/** Rotulo do paciente e faixa de alarme da barra de status.
 *
 * Expostos para o teste poder medir a GEOMETRIA dos dois: o defeito de
 * 21/08/2026 foi um escrevendo por cima do outro, e isso nao aparece em
 * nenhuma variavel -- so na posicao. */
lv_obj_t * appStatusPatientLabel(void);
lv_obj_t * appStatusAlarmLabel(void);
/** O "+N" das outras condicoes ativas, ao lado da faixa (D-16), e o sino: a
 *  bateria confere que a contagem fica antes dele. */
lv_obj_t * appStatusAlarmMoreLabel(void);
lv_obj_t * appStatusBellIcon(void);

/**
 * @brief LVGL style for the title.
 */
extern lv_style_t TitleStyle;

/**
 * @brief LVGL style for the main page.
 */
extern lv_style_t mainPageStyle;

/**
 * @brief LVGL style for the state page.
 */
extern lv_style_t statePageStyle;

/**
 * @brief LVGL style for buttons.
 */
extern lv_style_t buttonStyle;

/**
 * @brief LVGL object representing the patient data label.
 */
extern lv_obj_t * lb_patient_data;

/**
 * @brief System structure representing the application state.
 */
extern system_t hmbl;


extern const lv_font_t ubuntu_60;
extern const lv_font_t ubuntu_16; /**< TrueType, size 52 (nome legado). Tem '.', ao contrário de Monitor_val. */
extern const lv_font_t Monitor_val;
extern const lv_font_t lv_font_tt;
extern const lv_font_t lv_font_tt_12;
extern const lv_font_t lv_font_tt_14; /**< Fonte padrao da interface (LV_FONT_DEFAULT). Tem os ICON_* e os acentos. */
extern const lv_font_t lv_font_tt_16;
extern const lv_font_t lv_font_tt_20; /**< Rotulos e unidades das celulas de metrica. */
extern const lv_font_t lv_font_tt_28; /**< Valores secundarios (FiO2, VT, VE, RF). */
extern const lv_font_t lv_font_tt_44; /**< Valores primarios (REE, RQ, VO2, VCO2). */

/**
 * @brief Inicializa o motor TrueType usado por lv_font_tt* e ubuntu_*.
 *
 * OBRIGATORIA. Sem ela a estrutura default_font fica zerada e a primeira
 * medicao de texto entra em laco infinito dentro do stbtt - sem HardFault,
 * porque no STM32H7 o endereco 0x00000000 e ITCMRAM valida e a leitura de
 * ponteiro nulo devolve lixo em vez de falhar.
 *
 * No LVGL 8 esta chamada estava enxertada dentro de lvgl/core/lv_obj.c, e se
 * perdeu quando a pasta da biblioteca foi substituida na migracao para a v9.
 * Agora e chamada a partir do main.c, fora da biblioteca, para nao se perder
 * de novo na proxima atualizacao.
 */
void initTTfont(void);

/**
 * @brief Initialize the application.
 *
 * This function sets up the application, initializing all necessary components
 * and preparing the system for execution.
 */
void appInit(void);
/** Um disparo do timer do alarme com 100 ms fixos, para a bateria. */
void appAlarmTaskForTest(void);
/** Um disparo do timer do alarme como o LVGL o faz, com o tempo real desde o
 *  disparo anterior (PEN-088). */
void appAlarmTaskRealForTest(void);

/**
 * Grava data e hora no RTC.
 *
 * Era `void updateDateTime()` com corpo vazio: a tela de ajustes montava um
 * struct tm, escrevia em hmbl.time — que ninguem le — e chamava esta funcao,
 * que nao fazia nada. Ajustar o relogio pela interface nao tinha efeito
 * NENHUM, e a barra de status continuava mostrando a hora do RTC.
 *
 * @param t hora desejada, em convencao struct tm (tm_mon 0-11, tm_year desde
 *          1900). O driver converte para o formato do RTC.
 * @return false se o RTC recusou.
 */
bool updateDateTime(const struct tm * t);

/** Le a hora corrente do RTC. Existe para as telas em C, que nao alcancam o
 *  objeto Rtc do app.cpp. Devolve hora LOCAL, que e o que o RTC guarda. */
void appGetDateTime(struct tm * out);

/**
 * Hora corrente em segundos desde 1970-01-01 00:00:00 **UTC**.
 *
 * Substitui time(NULL), que no firmware devolve -1: o link usa
 * --specs=nosys.specs e ninguem implementa _gettimeofday. Ver "6-quater" no
 * ESTADO_DO_PROJETO.md.
 *
 * Caminho: RTC (hora local) -> civilToEpoch() (aritmetica pura) -> desconto do
 * fuso -> epoch UTC. Nenhuma etapa usa time(), mktime() ou a variavel TZ.
 *
 * @return 0 se o RTC nao tem hora valida: dominio de backup perdido, ou ano
 *         antes de APP_CLOCK_YEAR_MIN. Zero e "sem hora", e nao uma data: o
 *         chamador precisa decidir o que fazer, em vez de gravar um carimbo
 *         plausivel e errado.
 */
uint32_t appNowEpoch(void);

/**
 * Primeiro ano que o relogio aceita como hora certa (R16-11, decisao D-15 do
 * Thiago, 16/10/2026).
 *
 * O RTC que perde o dominio de backup volta a 01/01/2000, e esse dia existe no
 * calendario: civilToEpoch() o aceitava, o exame saia datado de 2000, a idade
 * do paciente saia contra o ano 2000 e a calibracao "feita no futuro" nunca
 * vencia. Nenhum aparelho deste produto mediu antes de 2026: ano anterior e
 * relogio que ninguem acertou. Sem hora o exame fica sem data, o predito que
 * pede idade fica indisponivel, a idade da calibracao nao e julgada, e um
 * alarme tecnico baixo pede para acertar.
 */
#define APP_CLOCK_YEAR_MIN 2026

/**
 * Estado estacionario: CV ate 10 % em VO2 e em VCO2, num trecho de pelo menos
 * 5 min. E a regra da monitoracao (gui/calorimeter.c, janela de 600 leituras de
 * 500 ms) e, desde a decisao D-11 do Thiago (16/10/2026, R16-09), tambem a da
 * tela de resultado, que dizia "estavel" de qualquer trecho com CV abaixo de
 * 10 %, ate de 30 s. Trecho com menos de 5 min de amostras validas nao se diz
 * estavel nem instavel.
 */
#define APP_STEADY_CV_PCT 10.0f
#define APP_STEADY_MIN_S  300u

/**
 * Deslocamento do fuso, em minutos. Convencao: hora local = UTC + offset,
 * entao UTC-3 e -180.
 *
 * TEMPORARIO: nasce fixo em -180 porque ainda nao existe tela de fuso. Esta
 * separado do formato do exame de proposito — quando a tela existir, os exames
 * ja gravados continuam validos.
 */
int16_t appUtcOffsetMin(void);

/** @return false se estiver fora de [-720, +840], a faixa dos fusos reais. */
bool appSetUtcOffsetMin(int16_t minutes);

/**
 * Epoch UTC -> hora LOCAL, para exibir.
 *
 * O par de appNowEpoch(): o que ele desconta, esta soma de volta. Substitui os
 * blocos localtime_s/localtime_r espalhados pelas telas, e o motivo nao e
 * estetico — `localtime_r` no firmware NAO converte fuso nenhum, porque nao ha
 * TZ nem base de dados de fuso no nosys. O alvo exibiria UTC cru, tres horas
 * antes do relogio que o operador acertou, enquanto o simulador exibiria certo
 * pelo fuso do PC. Divergencia entre os dois e justamente o que faz o simulador
 * deixar de servir para achar defeito.
 *
 * @param epoch 0 significa "sem hora valida" e a saida fica zerada — a tela
 *              decide o que dizer, como ja faz para "nunca calibrado".
 * @return false se epoch e 0 ou esta fora da faixa representavel.
 */
bool appLocalTimeFromEpoch(uint32_t epoch, struct tm * out);

/**
 * Hora do dia no formato escolhido nos Ajustes: "17:19" ou "5:19 PM".
 *
 * Fonte unica dos quatro lugares que exibem hora de relogio — barra de status,
 * lista de exames, tela de servico e fatores de calibracao. Antes de
 * 15/08/2026 os quatro escreviam 24 h fixo e o ajuste "Formato de hora" nao
 * chegava a lugar nenhum.
 *
 * NAO usa %p do strftime: no newlib ele depende de locale e sai vazio com o
 * "C" que o firmware linka — a hora apareceria como "5:19" sem AM nem PM, que
 * e pior que 24 h porque e ambiguo. O sufixo e montado aqui.
 *
 * NAO serve para duracao. "00:50" de janela de media e "1h 20m" de tempo
 * ligado nao sao hora do dia e nunca levam AM/PM.
 *
 * @param withSeconds inclui os segundos. So a barra de status os mostra.
 */
void appFormatClock(const struct tm * t, char * out, uint32_t n, bool withSeconds);

void displayInit(void);

void initPowerManager(void);

void BatteryStats(void);

void main_app(void);

void PowerInit(void);
void PowerDown(void);
void powerOn(void);
void powerOff(void);

/* Versao do firmware, num lugar so. A tela inicial e a de servico liam "v1.0"
 * escrito na mao em cada uma. */
#define HM_BL_VERSION "1.0.0"

void beep(bool en);

/** O menor brilho que se aplica ao painel, em %. E o comeco da faixa do slider
 *  de ajustes (calSettings.c): com o painel apagado o operador nao acharia o
 *  slider para acender de novo. */
#define BACKLIGHT_MIN 10

/**
 * Aplica o brilho ao painel, em % (BACKLIGHT_MIN a 100; fora disso, satura).
 *
 * Ate 13/11/2026 o slider de brilho so guardava o numero em
 * hmbl.settings.general.backLigth, e ninguem o levava ao hardware: no kit o
 * brilho ficava nos 100 % do arranque (main.c), e na placa do produto nos 80 %
 * do TIM15->CCR1 escrito em main_app(). Chamar no arranque, depois de carregar
 * os ajustes, e a cada mudanca do slider.
 *
 * No kit vai pelo BSP (TIM3 canal 4, o retroiluminador); na placa do produto,
 * pelo TIM15 canal 1 (periodo de 1000); no simulador so guarda o valor, para a
 * bateria conferir com backlightApplied().
 */
void backlightApply(uint8_t pct);

/** O ultimo brilho aplicado, em %, ja saturado. 0 antes da primeira vez. */
uint8_t backlightApplied(void);

/** Carrega os valores de fabrica em hmbl. Chamada uma vez pelo splash, antes
 *  de qualquer tela existir. Definida em appDefaults.c. */
void resetSettings(void);

/** So os limites de alarme de fabrica (com as sugestoes de calorimetria
 *  desligadas). Parte de resetSettings(), e chamada tambem a cada cadastro de
 *  paciente novo (decisao 2 do RT, DOC-SW-15). Definida em appDefaults.c. */
void resetAlarmLimits(void);

#ifdef __cplusplus
}
#endif

#endif // APP_H
