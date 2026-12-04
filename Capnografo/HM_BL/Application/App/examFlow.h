/**
 * @file examFlow.h
 * @brief Maquina de estados do exame (FW07 — regra de negocio).
 *
 * Ate aqui as telas eram desenhos soltos: os campos de cadastro nao escreviam
 * no modelo, "Iniciar teste" nao iniciava nada e "Finalizar" nao salvava. Este
 * modulo e o que amarra tudo — ele decide o que cada botao significa conforme
 * o estado, e e o unico lugar que fala com examStore.
 *
 * As telas nao guardam estado de exame. Elas chamam examFlow* e perguntam
 * examFlowState() para se desenhar. Assim nao ha duas fontes de verdade sobre
 * "estamos gravando?", que e o tipo de divergencia que produz exame perdido.
 */

#ifndef APPLICATION_APP_EXAMFLOW_H_
#define APPLICATION_APP_EXAMFLOW_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

typedef enum
{
    EXAM_IDLE,        /**< Nenhum exame em curso. */
    EXAM_SETUP,       /**< Cadastro de paciente e escolha de modo. */
    EXAM_CALIBRATING, /**< Calibracao dos sensores. */
    EXAM_READY,       /**< Calibrado: mostra dados ao vivo, ainda sem gravar. */
    EXAM_RECORDING,   /**< Gravando amostras. */
    EXAM_FINISHED,    /**< Exame salvo. */
    EXAM_STATE_COUNT  /**< Sentinela, nao e estado: fica sempre por ultimo
                           (a mascara de trocaEstadoDe[] em examFlow.c). */
} examState_t;

void        examFlowInit(void);
examState_t examFlowState(void);

/**
 * @brief O que o exame representa agora: a UNICA definicao de "exame ativo".
 *
 * R-2, 25/09/2026. Antes, 12 lugares decidiam isso cada um por conta propria,
 * e dois divergiam de verdade: em FINISHED o alarme fisiologico valia e o de
 * plausibilidade nao. Agora todo lugar que precisa saber se o dado atual vem de
 * paciente pergunta aqui.
 *
 *  EXAM_CTX_NONE  IDLE: sem exame; o sensor le o ar.
 *  EXAM_CTX_PREP  SETUP e CALIBRATING: cadastro e calibracao; o analisador le ar
 *                 ou gas de referencia.
 *  EXAM_CTX_LIVE  READY e RECORDING: o dado atual vem do paciente. Aqui valem
 *                 os alarmes fisiologicos e a plausibilidade.
 *  EXAM_CTX_DONE  FINISHED: exame salvo, mascara retirada. Sem alarme
 *                 fisiologico (decisao D-1 de 25/09/2026: o ar ambiente ali so
 *                 daria falso alarme). SALVO o encerrado pelo teto de 24 h, em
 *                 que ninguem tirou a mascara (D-10): ver
 *                 examFlowPatientConnected().
 */
typedef enum {
    EXAM_CTX_NONE = 0,
    EXAM_CTX_PREP,
    EXAM_CTX_LIVE,
    EXAM_CTX_DONE
} examContext_t;

examContext_t examFlowContext(void);

/**
 * O paciente esta ligado ao aparelho? (R16-03, decisao D-10 do RT, 16/10/2026)
 *
 * Exame ao vivo, OU encerrado pelo teto de 24 h. O teto finaliza e salva o
 * exame sozinho (D-4), e ninguem tirou a mascara nem desligou o ventilador: a
 * premissa da D-1, "mascara retirada", so vale para o encerramento pelo
 * operador. Ate 16/10 o teto levava ao contexto DONE e calava os alarmes
 * fisiologicos com o paciente ligado: na 24a hora, de madrugada, um alarme de
 * FiO2 ativo apagava sozinho. Decidido pelo Thiago em 16/10: depois do teto os
 * alarmes do paciente continuam.
 *
 * Perguntam aqui o que depende de haver paciente no sensor: os alarmes
 * fisiologicos, a plausibilidade e o cabecalho da monitoracao, e o paciente do
 * simulador. O resto (historico, tela inicial) segue pelo contexto.
 */
bool examFlowPatientConnected(void);

/**
 * No arranque: o exame mais recente ficou aberto por um reinicio? (R16-07,
 * decisao D-14 de 16/10/2026)
 *
 * Chamada pelo SplashRestoreSaved(), com o armazenamento de exames ja instalado.
 * Guarda o id e a hora local da ultima amostra para a tela inicial avisar, ate
 * comecar outro exame. A gravacao NAO recomeca sozinha: ninguem confirmou que o
 * paciente continua ligado.
 */
void     examFlowCheckInterrupted(void);
uint32_t examFlowInterruptedId(void);
/** Epoch da ultima amostra do exame interrompido; 0 se nao ha relogio. */
uint32_t examFlowInterruptedLastEpoch(void);

/** Comeca um exame novo: leva ao cadastro. */
void examFlowStartSetup(void);

/** Entra no cadastro sem descartar exame anterior. Usado tambem pelos atalhos
 *  do simulador, para que entrar numa tela ponha a maquina no estado dela.
 *  Gravando, nao faz nada (P-24): trocar o estado deixaria a gravacao aberta. */
void examFlowEnterSetup(void);

/** Entra na calibracao. Gravando, nao faz nada (P-24). */
void examFlowEnterCalibration(void);

/** Entra na monitoracao. Se ja estiver gravando, nao interrompe; num exame
 *  encerrado, continua encerrado (D-12): o "Retomar" da tela inicial nao volta
 *  a "Pronto". De qualquer outro estado, vai a READY. */
void examFlowEnterMonitoring(void);

/** Cadastro concluido; leva a calibracao. */
void examFlowSetupDone(void);

/** Todos os sensores aprovados (ERU-K03); leva ao monitoramento. */
void examFlowCalibrationPassed(void);

/** Inicia a gravacao (ERU-R04). Devolve false se o estado nao permitir, se o
 *  armazenamento recusar ou se o MAG ainda estiver zerando (magPodeIniciar). */
bool examFlowStartRecording(void);

/** O MAG recusou o inicio e a gravacao foi desfeita? Le e apaga; a tela avisa. */
bool examFlowTomaInicioRecusado(void);

/** Marca o instante atual como evento (ERU-R02). */
/**
 * FiO2 acima da qual a calorimetria indireta perde confiabilidade.
 *
 * Nao e limite de alarme e nao e sobre o paciente: acima desta fracao a
 * transformacao de Haldane amplifica o erro da medida. E o mesmo 60 % que o
 * grafico de FiO2 desenha desde sempre — a constante existe para os dois
 * lugares saírem do mesmo numero.
 */
#define FIO2_RELIABLE_MAX_PCT 60

/**
 * Abaixo deste volume-minuto o paciente nao esta sendo ventilado.
 *
 * NAO e limite clinico: e a fronteira do "o ar parou de passar", que e como
 * aspiracao, desconexao de circuito e transporte aparecem nos gases. Um adulto
 * ventila 5 a 10 L/min, entao 1 L/min esta muito abaixo de qualquer respiracao
 * de verdade e nao confunde paciente hipoventilando com circuito aberto.
 */
#define VE_DISCONNECT_LPM 1.0f

/** Bits EXAM_WHY_* que valem para o instante corrente. 0 = medida vale. */
uint16_t examFlowWhyInvalid(void);

void examFlowMarker(void);

/**
 * Prende um texto ao marcador mais recente do exame em curso.
 *
 * Chamar DEPOIS de examFlowMarker(). A marcacao em si e instantanea de
 * proposito — o operador aperta quando o evento acontece, nao quando termina
 * de digitar —, e a nota vem em seguida, opcional.
 *
 * @return false se nao ha gravacao, se o texto e vazio, se nao houve marcador
 *         ainda, ou se o exame ja tem EXAM_NOTE_MAX notas. Quem chama AVISA:
 *         engolir o texto que a pessoa acabou de digitar e o pior desfecho.
 */
bool examFlowMarkerNote(const char * text);

/** Descarta o exame em curso sem salvar. */
void examFlowAbort(void);

/** Fecha e salva o exame. Devolve o id gravado, ou 0 em falha. */
uint32_t examFlowFinish(void);

/** O exame `id` foi apagado da memoria: esquece-o, se for o da monitoracao ou o
 *  do aviso de interrompido (AUD-CORE-APP-033). */
void examFlowNotifyDeleted(uint32_t id);

/** Teto de uma sessao de exame (decisao D-4 de 25/09/2026): 24 h continuas.
 *  Ao chegar nele o exame e finalizado e salvo sozinho. Mantem o tempo do exame,
 *  em ms num uint32_t, a 49 dias de distancia do estouro. */
#define EXAM_MAX_DURATION_MS (24u * 3600u * 1000u)

/** No teto, com o armazenamento falhando, de quanto em quanto o fechamento e
 *  tentado de novo (R16-20, revisao de 16/10/2026). Era a cada volta do laco,
 *  de 5 ms: 200 tentativas de escrita por segundo. */
#define EXAM_CAP_RETRY_MS 1000u

/**
 * @brief O relogio do exame. Chamar do LACO PRINCIPAL, com o tempo real.
 * @param deltaMs milissegundos decorridos desde a chamada anterior
 *
 * R-4, decisao D-4. No firmware o delta vem de HAL_GetTick(); no simulador, da
 * base monotonica dele; na bateria, o caso injeta o delta que quer. Avanca o
 * modelo da monitoracao (calorimeterModelTick) e depois o exame (examFlowTick).
 * Nao depende de tela nenhuma estar aberta.
 */
void examTimerTick(uint32_t deltaMs);

/** true se o exame em FINISHED foi encerrado pelo teto de 24 h, e nao pelo
 *  operador. Vale ate o proximo exame comecar. */
bool examFlowAutoFinished(void);

/**
 * @brief Avanca o tempo do exame em dtMs e grava a amostra quando o intervalo
 *        vence. Chamado por examTimerTick(); a bateria tambem o chama direto.
 * @param dtMs milissegundos desde a chamada anterior
 *
 * A amostragem do exame (uma a cada 10, 30 ou 60 s) e independente da taxa de
 * atualizacao da tela: o acumulador vive aqui para que mudar o ritmo da
 * interface nao altere o conteudo do registro clinico.
 *
 * ATRASO (D-4): se passou mais de um intervalo desde a ultima amostra, grava-se
 * UMA amostra, com o tempo real decorrido. Nada de amostras repetidas para
 * "recuperar" as que faltaram.
 */
void examFlowTick(uint32_t dtMs);

/** Segundos decorridos do exame, para o cabecalho da tela. */
uint32_t examFlowElapsedSec(void);

/**
 * Intervalo de gravacao em milissegundos.
 *
 * Gravando, devolve o intervalo CONGELADO no inicio do exame — o mesmo que
 * esta no cabecalho. Fora da gravacao, devolve o ajuste corrente.
 *
 * Existe para a tendencia da tela andar no mesmo passo do arquivo. Quem
 * desenhar cadencia por conta propria recria a divergencia entre tela e CSV.
 */
uint32_t examFlowSampleIntervalMs(void);

/** Id do ultimo exame gravado com sucesso, 0 se nenhum nesta sessao. */
uint32_t examFlowLastExamId(void);

/** Id do exame descartado (Abortar, cadastro novo durante a gravacao ou inicio
 *  recusado pelo MAG) cujo arquivo nao saiu do disco nem na segunda tentativa
 *  (PEN-115); 0 se o ultimo descarte deu certo. Ate a decisao 61 da folha de
 *  03/12, nenhuma tela o mostra. */
uint32_t examFlowDescarteQueFicou(void);

/** O exame que a monitoracao mostra: o que grava, ou o encerrado (D-12). 0 se
 *  nenhum. Quem abre uma tela a partir da monitoracao pergunta aqui, e nao
 *  guarda o id (AUD-CORE-APP-002). */
uint32_t examFlowMonitorExamId(void);

/**
 * Nitrogenio urinario de 24 h do exame da monitoracao, em decigramas (0
 * apaga), digitado no arco PROT (D-20, 27/10/2026). Vai para o cabecalho do
 * exame que grava, ou do encerrado que a monitoracao mostra; em Pronto, fica
 * para o exame que vai comecar. Falso se o armazenamento recusar, ou se o
 * exame for de formato antigo (examStoreSetUrineN).
 */
bool examFlowSetUrineN(uint16_t dg);

/** O mesmo, para um exame gravado qualquer (a tela de resultado). */
bool examFlowSetUrineNOf(uint32_t id, uint16_t dg);

/** Marcadores efetivamente gravados neste exame.
 *  Conta no instante em que a flag entra na amostra, e nao no toque: entre um
 *  e outro passa ate um intervalo inteiro, e contar o toque diria que ha
 *  marcador onde o arquivo ainda nao tem. */
uint16_t examFlowMarkerCount(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_EXAMFLOW_H_ */
