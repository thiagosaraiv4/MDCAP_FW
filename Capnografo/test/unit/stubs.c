/* Simbolos que os modulos testados pedem e que, no aparelho, vem de
 * arquivos com LVGL (PEN-065). Cada suite liga so o que precisa; os stubs que
 * colidiriam com um modulo real ficam atras de uma chave -D. */
#include <string.h>
#include "app.h"
#include "stubs.h"
#ifdef STUB_CALORIMETRO
#include "gui/calorimeter.h"   /* prototipo do calorimeterSignalOk */
#endif

system_t hmbl;

#ifdef STUB_ALARMS
/* alarmsSetCondition de mentira: guarda o ultimo valor e conta as chamadas
 * por condicao, para o caso afirmar o que o modulo empurrou. */
bool     stubAlarmeAtivo[STUB_ALARMES_MAX];
uint32_t stubAlarmeChamadas[STUB_ALARMES_MAX];
void alarmsSetCondition(alarmTech_t id, bool active)
{
    if((unsigned)id < STUB_ALARMES_MAX) {
        stubAlarmeAtivo[id] = active;
        stubAlarmeChamadas[id]++;
    }
}
void stubAlarmesZera(void)
{
    memset(stubAlarmeAtivo, 0, sizeof(stubAlarmeAtivo));
    memset(stubAlarmeChamadas, 0, sizeof(stubAlarmeChamadas));
}
#endif

#ifdef STUB_CALORIMETRO
bool stubSinalOk = true;
bool calorimeterSignalOk(void) { return stubSinalOk; }
#endif
