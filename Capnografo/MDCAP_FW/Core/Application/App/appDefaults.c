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
#include "alarms.h"

void resetSettings(void)
{
    for(int i = 0; i < _VAR_NUM_; i++) {
        /* So EtCO2, SpO2, FR e PR tem limiar de fabrica. As variaveis de
         * calorimetria nascem com o alarme desativado — ver
         * DEFAULT_CAL_MAX_ENABLE em app.h. */
        bool isCalorimetry = (i > PR);

        mdcap.settings.Alarms[i].minEnable = isCalorimetry ? DEFAULT_CAL_MIN_ENABLE : DEFAULT_MIN_ENABLE;
        mdcap.settings.Alarms[i].maxEnable = isCalorimetry ? DEFAULT_CAL_MAX_ENABLE : DEFAULT_MAX_ENABLE;
        mdcap.settings.Alarms[i].min       = DEFAULT_MIN_THRESHOLD;
        mdcap.settings.Alarms[i].max       = DEFAULT_MAX_THRESHOLD;
    }

    mdcap.settings.general.idiom              = DEFAULT_IDIOM;
    mdcap.settings.general.dateFormat         = DEFAULT_DATE_FORMAT;
    mdcap.settings.general.hourFormat         = DEFAULT_HOUR_FORMAT;
    mdcap.settings.general.volume             = DEFAULT_VOLUME;
    mdcap.settings.general.backLigth          = DEFAULT_BACKLIGHT;
    mdcap.settings.general.sampleIntervalS    = DEFAULT_SAMPLE_INTERVAL_S;
    mdcap.settings.general.averageIntervalMin = DEFAULT_AVERAGE_INTERVAL_M;
    mdcap.monitor.silent                      = DEFAULT_SILENT_MODE;

    /* Os blocos sensorSpO2 e sensorCO2 continuam sendo inicializados mesmo com
     * as telas de sensor removidas: os campos seguem no modelo e ler lixo deles
     * seria pior que manter quatro atribuicoes mortas. Saem quando sair a
     * struct, junto com a decisao sobre o enum de alarmes. */
    mdcap.settings.sensorSpO2.SpO2Range  = DEFAULT_SPO2_RANGE;
    mdcap.settings.sensorSpO2.SpO2Tend   = DEFAULT_SPO2_TEND;
    mdcap.settings.sensorSpO2.prRange    = DEFAULT_PR_RANGE;
    mdcap.settings.sensorSpO2.chartSpeed = DEFAULT_SPO2_CHART_SPEED;

    mdcap.settings.sensorCO2.CO2Range   = DEFAULT_CO2_RANGE;
    mdcap.settings.sensorCO2.CO2Tend    = DEFAULT_CO2_TEND;
    mdcap.settings.sensorCO2.frRange    = DEFAULT_FR_RANGE;
    mdcap.settings.sensorCO2.chartSpeed = DEFAULT_CO2_CHART_SPEED;

    /* Por cima do laco acima, que deu 0 e 120 a TODAS as variaveis. Em
     * kcal/dia e mL/min esses numeros nao significam nada — um maximo de 120
     * para VO2 dispararia alarme com qualquer paciente vivo. Os limites de
     * calorimetria continuam desabilitados, mas ja com valor plausivel para
     * quando forem ligados. */
    alarmsApplySuggestions(false);
}
