/**
 * @file mag.c
 * @brief Protocolo do MAG I -- montagem das mensagens e maquina de estado.
 *
 * Ver mag.h para os grupos do protocolo e para o aviso sobre os valores dos
 * comandos, que estao em conflito entre o documento e o que foi dito por
 * mensagem.
 *
 * Este arquivo nao toca em periferico nenhum, de proposito: quem entrega os
 * bytes e o transporte registrado. Isso e o que permite ao simulador conferir
 * a SEQUENCIA de bytes, que e a unica coisa que o MAG vai enxergar.
 */

#include "mag.h"

static magTransporte_t s_tx;
static magEstado_t     s_estado;
static uint32_t        s_faltaMs;

/**
 * Uma mensagem e um byte de comando mais o CR.
 *
 * Sem o CR o MAG nao considera a mensagem terminada -- o documento repete isso
 * em cada grupo. Mandar os dois numa chamada so, e nao um byte de cada vez,
 * evita que um transporte com buffer parta a mensagem.
 */
static bool enviaCmd(uint8_t cmd)
{
    const uint8_t msg[2] = { cmd, MAG_EOM };

    /* Sem transporte, o modulo AINDA anda de estado. E de proposito: permite
     * exercitar o fluxo inteiro sem nenhuma serial ligada, que e a situacao
     * do kit de avaliacao enquanto nao houver o conversor no CN1. */
    if(!s_tx) return true;

    return s_tx(msg, sizeof(msg));
}

void magSetTransport(magTransporte_t tx)
{
    s_tx = tx;
}

void magReset(void)
{
    s_estado  = MAG_OCIOSO;
    s_faltaMs = 0;
}

magEstado_t magEstado(void) { return s_estado; }

uint32_t magFaltaCalibracaoMs(void)
{
    return (s_estado == MAG_CALIBRANDO) ? s_faltaMs : 0u;
}

bool magAutoCal(void)
{
    /* Recalibrar no meio de um exame descartaria a medida em andamento sem
     * dizer nada. Quem quiser recalibrar encerra o exame primeiro. */
    if(s_estado == MAG_EM_EXAME) return false;

    if(!enviaCmd(MAG_CMD_AUTOCAL)) return false;

    s_estado  = MAG_CALIBRANDO;
    s_faltaMs = MAG_AUTOCAL_MS;
    return true;
}

bool magIniciaExame(void)
{
    /* A GUARDA E O PONTO DESTE MODULO.
     *
     * Comecar o exame antes de a autocalibracao terminar produz numeros que
     * parecem medida e nao sao -- o analisador ainda esta aquecendo. Recusar
     * aqui e o que transforma os 40 s em regra, e nao em recomendacao que
     * alguem cumpre de memoria. */
    if(s_estado != MAG_PRONTO) return false;

    if(!enviaCmd(MAG_CMD_EXAM_START)) return false;

    s_estado = MAG_EM_EXAME;
    return true;
}

bool magEncerraExame(void)
{
    if(s_estado != MAG_EM_EXAME) return false;

    if(!enviaCmd(MAG_CMD_EXAM_END)) return false;

    /* Volta para PRONTO e nao para OCIOSO: a calibracao continua valendo, e
     * obrigar a recalibrar entre dois exames seguidos custaria 40 s por nada.
     * Quem quiser recalibrar tem o botao. */
    s_estado = MAG_PRONTO;
    return true;
}

bool magPedeAmostra(void)
{
    if(s_estado != MAG_EM_EXAME) return false;
    return enviaCmd(MAG_CMD_SAMPLE);
}

void magTick(uint32_t dtMs)
{
    if(s_estado != MAG_CALIBRANDO) return;

    /* Subtracao com piso, e nao `s_faltaMs -= dtMs`: um dt maior que o que
     * falta daria a volta no unsigned e a calibracao passaria a faltar 49
     * dias. */
    if(dtMs >= s_faltaMs) {
        s_faltaMs = 0;
        s_estado  = MAG_PRONTO;
    }
    else {
        s_faltaMs -= dtMs;
    }
}
