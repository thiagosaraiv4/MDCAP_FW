/*
 * sim_stubs.cpp
 *
 * Substitui, no simulador Qt, o codigo do firmware que fala direto com
 * hardware I2C. Core/Application/App/powerManager.cpp nao entra na build do
 * simulador (depende dos CIs BQ24295/BQ27441 via hi2c4); estes stubs ocupam
 * o lugar dele, com valores fixos plausiveis para a barra de status.
 */

#include <app.h>

void initPowerManager()
{
    /* Sem PMIC no simulador. */
}

void BatteryStats()
{
    /* Bateria ficticia: 76%, descarregando, para a barra de status ter o que
     * mostrar. Corrente negativa = descarga (positiva acionaria o icone de
     * carregamento em app.cpp). */
    mdcap.batt.soc          = 76;
    mdcap.batt.volts        = 3900;
    mdcap.batt.current      = -250;
    mdcap.batt.fullCapacity = 2200;
    mdcap.batt.capacity     = 1672;
    mdcap.batt.power        = -975;
    mdcap.batt.health       = 98;
}
