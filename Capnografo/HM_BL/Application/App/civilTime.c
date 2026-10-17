/**
 * @file civilTime.c
 * @brief Aritmetica de calendario, sem libc de tempo (ver civilTime.h).
 */

#include "civilTime.h"

#define CIVIL_YEAR_MIN  1970
#define CIVIL_YEAR_MAX  2099

bool civilIsLeapYear(int y)
{
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

static int daysInMonth(int y, int m)
{
    static const uint8_t dm[12] = { 31,28,31,30,31,30,31,31,30,31,30,31 };
    if(m < 1 || m > 12) return 0;
    if(m == 2 && civilIsLeapYear(y)) return 29;
    return dm[m - 1];
}

int civilDaysInMonth(int year, int month)
{
    return daysInMonth(year, month);
}

/**
 * Dias desde 1970-01-01, algoritmo days_from_civil (Howard Hinnant).
 *
 * O ano e deslocado para comecar em marco (`y -= (m <= 2)`) de proposito: com
 * isso o 29 de fevereiro passa a ser o ULTIMO dia do ano deslocado, e a conta
 * fica sem nenhum caso especial no meio. Trocar essa linha por um "if fevereiro
 * entao" e o caminho mais rapido para errar bissexto.
 *
 * `era` e o bloco de 400 anos, que tem exatamente 146097 dias — e por onde a
 * regra do seculo (2000 bissexto, 2100 nao) entra sem tratamento a parte.
 */
static int32_t daysFromCivil(int y, int m, int d)
{
    y -= (m <= 2) ? 1 : 0;

    int era = (y >= 0 ? y : y - 399) / 400;
    int yoe = y - era * 400;                            /* ano na era,  0..399    */
    int mp  = (m + 9) % 12;                             /* marco = 0, fevereiro = 11 */
    int doy = (153 * mp + 2) / 5 + d - 1;               /* dia no ano,  0..365    */
    int doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;    /* dia na era,  0..146096 */

    return (int32_t)era * 146097 + doe - 719468;
}

/** Inverso de daysFromCivil(), mesmo autor, mesma ideia de era. */
static void civilFromDays(int32_t z, int * y, int * m, int * d)
{
    z += 719468;

    int era = (z >= 0 ? z : z - 146096) / 146097;
    int doe = (int)(z - (int32_t)era * 146097);                       /* 0..146096 */
    int yoe = (doe - doe/1460 + doe/36524 - doe/146096) / 365;        /* 0..399    */
    int yy  = yoe + era * 400;
    int doy = doe - (365 * yoe + yoe/4 - yoe/100);                    /* 0..365    */
    int mp  = (5 * doy + 2) / 153;                                    /* 0..11     */

    *d = doy - (153 * mp + 2) / 5 + 1;                                /* 1..31     */
    *m = mp + (mp < 10 ? 3 : -9);                                     /* 1..12     */
    *y = yy + (*m <= 2 ? 1 : 0);
}

bool civilToEpoch(const struct tm * t, uint32_t * out)
{
    if(!t || !out) return false;

    int year = t->tm_year + 1900;
    int mon  = t->tm_mon + 1;

    /* Fora da faixa nao ha resposta certa a dar. O caso que importa na pratica
     * e o dominio de backup perdido: HAL_RTC_GetTime/GetDate falham, o driver
     * devolve a struct zerada, tm_year = 0 vira ano 1900 e cai aqui. */
    if(year < CIVIL_YEAR_MIN || year > CIVIL_YEAR_MAX)        return false;
    if(mon < 1 || mon > 12)                                   return false;
    if(t->tm_mday < 1 || t->tm_mday > daysInMonth(year, mon)) return false;
    if(t->tm_hour < 0 || t->tm_hour > 23)                     return false;
    if(t->tm_min  < 0 || t->tm_min  > 59)                     return false;
    /* Segundo 60 existe no POSIX para segundo bissexto; o RTC do STM32 nao
     * gera, e aceitar deslocaria a conta em 1 s sem ninguem notar. */
    if(t->tm_sec  < 0 || t->tm_sec  > 59)                     return false;

    int32_t days = daysFromCivil(year, mon, t->tm_mday);

    *out = (uint32_t)days * 86400u
         + (uint32_t)t->tm_hour * 3600u
         + (uint32_t)t->tm_min  * 60u
         + (uint32_t)t->tm_sec;
    return true;
}

void civilFromEpoch(uint32_t epoch, struct tm * out)
{
    if(!out) return;

    int32_t days = (int32_t)(epoch / 86400u);
    uint32_t rem = epoch % 86400u;

    int y, m, d;
    civilFromDays(days, &y, &m, &d);

    out->tm_year = y - 1900;
    out->tm_mon  = m - 1;
    out->tm_mday = d;
    out->tm_hour = (int)(rem / 3600u);
    out->tm_min  = (int)((rem % 3600u) / 60u);
    out->tm_sec  = (int)(rem % 60u);
    /* 1970-01-01 foi uma quinta-feira (tm_wday 4). */
    out->tm_wday = (int)((days + 4) % 7);
    out->tm_yday = 0;
    out->tm_isdst = 0;
}
