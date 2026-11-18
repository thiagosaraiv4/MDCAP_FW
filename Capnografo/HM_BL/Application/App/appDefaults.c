/**
 * @file appDefaults.c
 * @brief Valores de fabrica do modelo da aplicacao.
 *
 * resetSettings() morava em gui/settings.c, a tela de configuracoes do
 * capnografo. Saiu de la porque aquela tela esta sendo removida e isto nao e
 * codigo de tela: e a inicializacao do modelo, chamada uma vez pelo splash
 * antes de qualquer tela existir. Se tivesse saido junto com o arquivo, o
 * firmware arrancaria com configuracao zerada — e o intervalo de amostragem em
 * zero pararia a gravacao de exame sem dizer por que.
 */

#include "app.h"
#include "predicted.h"
#include "alarms.h"

/* Os limites de alarme de fabrica. Separado de resetSettings() em 18/11/2026
 * porque o cadastro de paciente novo tambem os repoe (decisao 2 do RT,
 * DOC-SW-15, AUD-CORE-APP-011): o ajuste de limite vale para um paciente. */
void resetAlarmLimits(void)
{
    for(int i = 0; i < _VAR_NUM_; i++) {
        /* So EtCO2, SpO2, FR e PR tem limiar de fabrica. As variaveis de
         * calorimetria nascem com o alarme desativado — ver
         * DEFAULT_CAL_MAX_ENABLE em app.h. */
        bool isCalorimetry = (i > PR);

        hmbl.settings.Alarms[i].minEnable = isCalorimetry ? DEFAULT_CAL_MIN_ENABLE : DEFAULT_MIN_ENABLE;
        hmbl.settings.Alarms[i].maxEnable = isCalorimetry ? DEFAULT_CAL_MAX_ENABLE : DEFAULT_MAX_ENABLE;
        hmbl.settings.Alarms[i].min       = DEFAULT_MIN_THRESHOLD;
        hmbl.settings.Alarms[i].max       = DEFAULT_MAX_THRESHOLD;
    }

    /* Por cima do laco acima, que deu 0 e 120 a TODAS as variaveis. Em
     * kcal/dia e mL/min esses numeros nao significam nada — um maximo de 120
     * para VO2 dispararia alarme com qualquer paciente vivo. Os limites de
     * calorimetria continuam desabilitados, mas ja com valor plausivel para
     * quando forem ligados. */
    alarmsApplySuggestions(false);
}

void resetSettings(void)
{
    resetAlarmLimits();

    hmbl.settings.general.idiom              = DEFAULT_IDIOM;
    hmbl.settings.general.dateFormat         = DEFAULT_DATE_FORMAT;
    hmbl.settings.general.hourFormat         = DEFAULT_HOUR_FORMAT;
    hmbl.settings.general.volume             = DEFAULT_VOLUME;
    hmbl.settings.general.backLigth          = DEFAULT_BACKLIGHT;
    predictedSelect(PRED_HARRIS_BENEDICT);
    hmbl.settings.general.sampleIntervalS    = DEFAULT_SAMPLE_INTERVAL_S;
    hmbl.settings.general.averageIntervalMin = DEFAULT_AVERAGE_INTERVAL_M;

    /* Ninguem le os blocos sensorSpO2 e sensorCO2. Saem com a struct, junto com
     * a decisao sobre o enum de alarmes: sensor_t indexa Alarms[], e o FR maximo
     * ligado de fabrica depende da ordem dele (AUD-CORE-APP-046). */
    hmbl.settings.sensorSpO2.SpO2Range  = DEFAULT_SPO2_RANGE;
    hmbl.settings.sensorSpO2.SpO2Tend   = DEFAULT_SPO2_TEND;
    hmbl.settings.sensorSpO2.prRange    = DEFAULT_PR_RANGE;
    hmbl.settings.sensorSpO2.chartSpeed = DEFAULT_SPO2_CHART_SPEED;

    hmbl.settings.sensorCO2.CO2Range   = DEFAULT_CO2_RANGE;
    hmbl.settings.sensorCO2.CO2Tend    = DEFAULT_CO2_TEND;
    hmbl.settings.sensorCO2.frRange    = DEFAULT_FR_RANGE;
    hmbl.settings.sensorCO2.chartSpeed = DEFAULT_CO2_CHART_SPEED;
}
