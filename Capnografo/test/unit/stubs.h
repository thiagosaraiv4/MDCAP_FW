/* Controles dos stubs de test/unit/stubs.c (PEN-065). */
#ifndef STUBS_UNIDADE_H
#define STUBS_UNIDADE_H
#include <stdbool.h>
#include <stdint.h>
#include "alarms.h"

#define STUB_ALARMES_MAX 32u
extern bool     stubAlarmeAtivo[STUB_ALARMES_MAX];
extern uint32_t stubAlarmeChamadas[STUB_ALARMES_MAX];
void stubAlarmesZera(void);

extern bool stubSinalOk;
#endif
