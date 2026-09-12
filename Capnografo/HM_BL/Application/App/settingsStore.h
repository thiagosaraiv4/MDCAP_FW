/**
 * @file settingsStore.h
 * @brief Persistencia dos AJUSTES DE CONFORTO entre reinicios.
 *
 * ESCOPO, e ele e estreito de proposito: so o bloco
 * hmbl.settings.general — idioma, formatos de data e hora, brilho, volume,
 * intervalo entre amostras e intervalo de media.
 *
 * NAO cobre limites de alarme nem fatores de calibracao. Os tres foram
 * separados por decisao de 14/08/2026 porque tem donos, meios e travas
 * diferentes (ver 6-sexies no ESTADO_DO_PROJETO.md):
 *
 *   - calibracao ganhou store proprio no mesmo dia, o calStore.h, e nao e um
 *     settingsStore com outro nome: recusa, validacao e momento de gravar sao
 *     diferentes, pelas razoes que aquele arquivo explica;
 *   - limites de alarme ganharam store proprio no mesmo dia, o alarmStore.h.
 *     A planilha de ERU, que nunca chegou, traz os NUMEROS validados — nao o
 *     mecanismo de guardar o que o servico clinico ajustou;
 *   - conforto nao trava em nada, e e o que este arquivo resolve.
 *
 * A forma copia a do examBackend_t, que ja provou funcionar: a camada de cima
 * nao sabe se ha arquivo, flash ou FRAM embaixo. Hoje so o simulador instala
 * backend; no MCU, sem backend instalado, settingsStoreLoad() devolve false e
 * o firmware fica exatamente como estava — nos valores de fabrica.
 */

#ifndef APP_SETTINGSSTORE_H_
#define APP_SETTINGSSTORE_H_

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Backend de persistencia.
 *
 * @param buf  bloco opaco; o formato e problema do settingsStore, nao do meio.
 * @return     load: false se nao ha nada gravado ou a leitura falhou.
 */
typedef struct
{
    bool (*load)(void * buf, uint32_t size);
    bool (*save)(const void * buf, uint32_t size);
} settingsBackend_t;

/** Sem chamar isto, o store vira no-op — que e o estado do MCU hoje. */
void settingsStoreInstall(const settingsBackend_t * backend);

/**
 * Le o bloco gravado e aplica em hmbl.settings.general.
 *
 * Chamar DEPOIS de resetSettings(), no arranque: o que estiver gravado
 * sobrescreve os valores de fabrica, e o que faltar continua de fabrica.
 *
 * @return true se aplicou. False cobre "nao ha backend", "nao ha nada
 *         gravado" e "o que havia foi recusado" — e nos tres casos o modelo
 *         fica intacto, com os padroes que resetSettings() ja pos.
 */
bool settingsStoreLoad(void);

/**
 * Le SO o tema gravado, sem aplicar nada ao modelo.
 *
 * Existe porque o tema tem de ser conhecido ANTES de themeInstallLvgl() e do
 * appInit() -- que criam o tema da LVGL, o estilo dos botoes, a StatusBar e os
 * estilos compartilhados --, e o settingsStoreLoad() completo so roda depois,
 * dentro do SplashInit(). Mesmas checagens do load: magic, versao, tamanho, CRC
 * e plausibilidade.
 *
 * @return true e *out preenchido se houver bloco valido.
 */
bool settingsStorePeekTheme(uint8_t * out);

/**
 * Grava se algo mudou desde a ultima gravacao.
 *
 * Chamar ao SAIR das telas de ajuste, e nao a cada alteracao: o slider de
 * brilho dispara a cada passo do arraste, e gravar por evento castigaria a
 * flash do MCU sem necessidade.
 *
 * @return true se gravou. False se nada mudou, se nao ha backend, ou se a
 *         gravacao falhou.
 */
bool settingsStoreSaveIfChanged(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_SETTINGSSTORE_H_ */
