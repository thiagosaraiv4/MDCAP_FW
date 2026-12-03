/**
 * @file civilTime.h
 * @brief Conversao puramente calendaria entre campos de data/hora e segundos.
 *
 * ATENCAO AO QUE ESTA FUNCAO **NAO** FAZ.
 *
 * Ela nao conhece fuso horario, nao le a variavel de ambiente TZ, nao chama
 * tzset(), nao chama mktime(), nao chama time() e nao toca no RTC. Ela e
 * aritmetica de calendario e nada mais: recebe campos (ano, mes, dia, hora,
 * minuto, segundo) e devolve quantos segundos separam aqueles campos de
 * 1970-01-01 00:00:00 **na mesma referencia em que os campos foram dados**.
 *
 * Ou seja: ela NAO sabe se os campos sao hora local ou UTC, e nao tem como
 * saber. Quem decide isso e quem chama. No equipamento essa decisao mora em
 * appNowEpoch() (app.cpp), que le o RTC (hora local) e aplica o deslocamento
 * de fuso para produzir o epoch UTC que vai para o arquivo.
 *
 * Por que existe: o firmware liga com --specs=nosys.specs e nao implementa
 * _gettimeofday, entao time() devolve (time_t)-1. Convertido para uint32_t
 * isso vira 0xFFFFFFFF, que nao aparece como erro — aparece como 07/02/2106,
 * uma data bem formada em cima de um registro de paciente. Ver
 * "6-quater" no ESTADO_DO_PROJETO.md.
 *
 * Faixa representavel: 1970-01-01 00:00:00 a 2099-12-31 23:59:59.
 *   - o piso e o zero da contagem;
 *   - o teto e o do RTC do STM32, cujo campo de ano tem dois digitos sobre
 *     2000.
 * O topo da faixa da 4102444799, que cabe em uint32_t (max 4294967295) com
 * 192522496 s de folga, e nenhum produto intermediario transborda.
 */

#ifndef APP_CIVILTIME_H_
#define APP_CIVILTIME_H_

#include <stdbool.h>
#include <stdint.h>
#include <time.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Campos de calendario -> segundos desde 1970-01-01 00:00:00 (mesma referencia).
 *
 * Le tm_year, tm_mon, tm_mday, tm_hour, tm_min e tm_sec. **Ignora tm_wday,
 * tm_yday e tm_isdst de proposito**: o driver do RTC preenche o primeiro, nao
 * preenche o segundo e fixa o terceiro em zero, e nenhum dos tres entra na
 * conta.
 *
 * @return false, sem escrever em out, se a data nao existe (31 de abril,
 *         29/02 em ano nao bissexto), se algum campo esta fora de faixa, ou se
 *         o ano esta fora de [1970, 2099]. Recusar e o comportamento correto:
 *         devolver um numero para uma data invalida seria repetir exatamente o
 *         defeito que este arquivo veio eliminar.
 */
bool civilToEpoch(const struct tm * t, uint32_t * out);

/**
 * Inverso de civilToEpoch(), na mesma referencia.
 *
 * Preenche tm_year, tm_mon, tm_mday, tm_hour, tm_min, tm_sec e tm_wday. Zera
 * tm_isdst. **Nao preenche tm_yday** — nada no projeto le esse campo, e
 * preenche-lo daria a impressao de que a struct veio da libc.
 *
 * Em uso (conferido em 02/12/2026): appLocalTimeFromEpoch(), em app.cpp, a
 * chama, e e por ela que as telas convertem o epoch do exame em data e hora;
 * nao sobrou localtime_r() na aplicacao. Este comentario ainda dizia que ela
 * "ainda nao estava em uso", que ja nao era verdade. O teste de ida-e-volta continua sendo o
 * que de fato prova a aritmetica.
 */
void civilFromEpoch(uint32_t epoch, struct tm * out);

/** true se o ano e bissexto no calendario gregoriano (regra dos 4/100/400). */
bool civilIsLeapYear(int year);

/** Quantos dias tem o mes `month` (1 a 12) do ano `year`; 0 com mes invalido.
 *  Exposta para o cadastro conferir a data de nascimento (R16-36): o 31/02
 *  passava. */
int civilDaysInMonth(int year, int month);

#ifdef __cplusplus
}
#endif

#endif /* APP_CIVILTIME_H_ */
