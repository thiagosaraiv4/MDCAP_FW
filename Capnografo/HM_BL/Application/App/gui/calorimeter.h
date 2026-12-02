/**
 * @file calorimeter.h
 * @brief Tela de monitoramento em tempo real do calorimetro (modos Ventilador
 *        e Espontaneo).
 *
 * Cobre as telas 3 e 4 de "Sugestao de telas — Calorimetro hospitalar UTI".
 * Os dois modos dividem o mesmo esqueleto; o modo decide apenas quais
 * parametros ocupam a faixa secundaria (ERU-P07).
 */

#ifndef APPLICATION_APP_GUI_CALORIMETER_H_
#define APPLICATION_APP_GUI_CALORIMETER_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl.h"

extern lv_obj_t * wd_calorimeterPage;

void calorimeterInit(void);
void loadCalorimeterScreen(void);

/** Botao "Iniciar gravacao / Finalizar teste" do rodape.
 *
 * Exposto para o teste de navegacao poder disparar o evento real em vez de
 * repetir a sequencia por fora. Repetindo, o teste passaria a validar a si
 * mesmo: tirar a navegacao daqui nao o quebraria. Disparando o evento, ele
 * tambem cobre o callback estar registrado — falha que ja aconteceu neste
 * rodape e que nada mais detecta. */
lv_obj_t * calorimeterRecordButton(void);
/** O texto do botao: "Iniciar gravacao", "Salvar / Finalizar" ou "Novo exame"
 *  (este, num exame encerrado: D-12). */
lv_obj_t * calorimeterRecordLabel(void);
/** Rotulo do cabecalho onde as mensagens passageiras aparecem. */
lv_obj_t * calorimeterHeaderMsg(void);
/** Rotulo de estado da faixa ("Coletando dados", "Teste finalizado", ...). */
lv_obj_t * calorimeterStateLabel(void);
lv_obj_t * calorimeterElapsedLabel(void);

/**
 * Escreve a duracao do exame como o cabecalho da monitoracao mostra: mm:ss
 * abaixo de uma hora, h:mm:ss abaixo de um dia, "Nd h:mm" dali em diante.
 * Separada para a bateria cobrar as fronteiras sem precisar de um exame de
 * dias.
 */
void calorimeterFormatElapsed(uint32_t seg, char * buf, size_t n);

/** Botao "Info" do rodape e o painel que ele abre. Expostos para o teste
 *  disparar o evento real e conferir que o painel aparece — o botao ja passou
 *  por aqui uma vez desenhado e sem callback nenhum. */
/** Quantas amostras de variabilidade ja entraram na janela, e quantas a janela
 *  comporta. Expostos para o teste conferir que "estavel" exige a janela
 *  cheia — o criterio de cinco minutos nao da para verificar por captura. */
/** Executa um ciclo do task de monitoracao. Existe para o teste encher a
 *  janela de variabilidade sem esperar cinco minutos de relogio. */
void calorimeterTaskForTest(void);

/** O modelo da monitoracao avanca dtMs de tempo real: janela de 5 min,
 *  plausibilidade, energia e tendencias. Sem tela. Chamado por examTimerTick(). */
void calorimeterModelTick(uint32_t dtMs);

/** Fileira secundaria (FiO2, VT/FeO2, VE/FeCO2, RF), i de 0 a 3: a caixa e o
 *  rotulo, para a bateria conferir o que a tela mostra em cada modo. */
lv_obj_t *   calorimeterSecondaryCell(uint32_t i);
const char * calorimeterSecondaryLabel(uint32_t i);

uint16_t calorimeterVarCount(void);
/** CV da janela de 5 min, em %; negativo quando nao ha dado (R-5). */
float    calorimeterCvVO2(void);
float    calorimeterCvVCO2(void);
/** Rotulo do arco de variabilidade: 0 = VO2, 1 = VCO2. */
lv_obj_t * calorimeterVarLabel(uint32_t i);
uint16_t calorimeterVarWindow(void);
/** A linha "% do predito" do cartao de REE: "--%" com percentual absurdo e
 *  "predito indisponivel" sem predito (D-18). */
lv_obj_t * calorimeterREEPredLabel(void);
/** Arcos de substrato: 0 = GORD, 1 = CARB, 2 = PROT (D-20). Sem RQ mostram
 *  "--" (14/10/2026); o PROT, tambem sem o nitrogenio. */
lv_obj_t * calorimeterSubstrateLabel(uint32_t i);
lv_obj_t * calorimeterSubstrateArc(uint32_t i);
/** A celula do arco PROT, que abre o painel do nitrogenio ao toque. */
lv_obj_t * calorimeterProtCell(void);
/** O valor do RQ no cartao e na pilula da monitoracao larga. */
lv_obj_t * calorimeterRQValue(void);
lv_obj_t * calorimeterPillRQ(void);
/** O numero de cada cartao, na ordem da tela: 0 = REE, 1 = RQ, 2 = VO2,
 *  3 = VCO2, 4 a 7 = fileira secundaria; NULL fora disso. A pilula da REE,
 *  na vista larga. Para a bateria conferir o "--" sem medida (R16-02). */
lv_obj_t * calorimeterValueLabel(uint32_t i);
lv_obj_t * calorimeterPillREEValue(void);

lv_obj_t * calorimeterMarkerButton(void);
/** O botao "Limites" do rodape (decisao 4 do RT), para a bateria. */
lv_obj_t * calorimeterLimitsButton(void);
lv_obj_t * calorimeterInfoButton(void);
/** O botao de sair/abortar, que mora na barra de status e nao na pagina. */
lv_obj_t * calorimeterHomeButton(void);
/** O resumo diario, para a bateria: o seletor de data e as duas linhas que
 *  mudam com o dia escolhido. */
lv_obj_t * calorimeterDailyDropdown(void);
lv_obj_t * calorimeterDailyEnergy(void);
lv_obj_t * calorimeterDailyQuality(void);
/** A linha de estado da medida ao vivo ("Estavel · Sinal ..."). */
lv_obj_t * calorimeterDailyStatus(void);

/** Vista larga (desenho 01): graficos na largura toda, REE e RQ em pilulas.
 *  Alterna tambem tocando no bloco REE/RQ. */
void calorimeterSetWide(bool wide);
bool calorimeterIsWide(void);
lv_obj_t * calorimeterPillREE(void);
lv_obj_t * calorimeterREECard(void);
lv_obj_t * calorimeterTopChart(void);
lv_obj_t * calorimeterBottomChart(void);
/** Os mesmos dois, pela grandeza: a posicao mudou em 22/09/2026. */
lv_obj_t * calorimeterGasChart(void);
lv_obj_t * calorimeterMetabChart(void);
lv_obj_t * calorimeterPanelColumn(void);
lv_obj_t * calorimeterInfoPanel(void);
lv_obj_t * calorimeterNotePanel(void);

/* Confirmacao de abortar a gravacao (R-8), para a bateria: o painel, o veu,
 * a pergunta e os dois botoes ("Manter Exame", "Descartar Exame"). */
lv_obj_t * calorimeterAbortPanel(void);
lv_obj_t * calorimeterAbortScrim(void);
lv_obj_t * calorimeterAbortAsk(void);
lv_obj_t * calorimeterAbortKeep(void);
lv_obj_t * calorimeterAbortDiscard(void);
lv_obj_t * calorimeterNoteTextarea(void);
lv_obj_t * calorimeterNoteKeyboard(void);

/* --- historico das tendencias ---------------------------------------------
 *
 * Exposto para as telas de grafico ampliado espelharem a MESMA serie em vez de
 * manterem a propria. Duas fontes acumulando em paralelo divergiriam assim que
 * uma das telas ficasse escondida e a outra nao, e o operador veria duas
 * historias diferentes do mesmo exame. */
typedef enum {
    CAL_TREND_VO2,
    CAL_TREND_VCO2,
    CAL_TREND_RQ,     /**< em centesimos: 86 = 0,86 */
    CAL_TREND_REE,
    CAL_TREND_FIO2,   /**< em % inteiro */
    CAL_TREND_ENERGY, /**< kcal acumulados; LV_CHART_POINT_NONE no que falta */
    CAL_TREND_COUNT
} calTrendId_t;

/**
 * Teto de pontos de tendencia, para quem precisa DIMENSIONAR vetor.
 *
 * `calorimeterTrendPoints()` devolve o valor corrente, que nao serve para
 * declarar array. Quem espelha a serie — a tela de graficos ampliados — precisa
 * de um numero de compilacao, e ate 19/08/2026 usava um 64 escrito a mao.
 *
 * O 64 concordava com os 60 pontos de hoje por folga, e o proprio documento de
 * estado convida a aumentar TREND_POINTS agora que a memoria do U5 sobra —
 * passar de 64 faria a tela ler alem do fim do vetor, sem aviso. O
 * static_assert em calorimeter.c casa os dois; subir TREND_POINTS acima disto
 * vira erro de compilacao, e nao leitura fora do lugar.
 */
#define CAL_TREND_POINTS_MAX 64u

uint32_t        calorimeterTrendPoints(void);
const int32_t * calorimeterTrendData(calTrendId_t id);

/** Instala a barra vertical do marcador de evento num grafico de tendencia.
 *
 *  Chamar uma vez, na criacao. O grafico passa a desenhar uma barra verde em
 *  cada ponto da janela que caiu sobre um marcador. */
void calorimeterAttachMarkerBars(lv_obj_t * chart);

/** O mesmo, com a fonte das marcas dada por funcao.
 *
 *  Existe para quem troca de fonte com a tela aberta — a tela de graficos
 *  ampliados le do buffer ao vivo quando esta no agora e do arquivo do exame
 *  quando o operador arrasta para o passado. */
void calorimeterAttachMarkerBarsFrom(lv_obj_t * chart,
                                     const uint8_t * (*fonte)(void));

/** Lavagem neutra sobre os trechos que nao entram na media. */
void calorimeterAttachBadBands(lv_obj_t * chart);
void calorimeterAttachBadBandsFrom(lv_obj_t * chart,
                                   const uint8_t * (*fonte)(void));

/** O mesmo, para o grafico de ENERGIA acumulada.
 *
 *  Existe separado porque a energia nao rola: ela acumula do inicio e
 *  decima ao encher, entao o indice de um ponto dela nao e o mesmo
 *  instante que o da tendencia. */
void calorimeterAttachEnergyMarkerBars(lv_obj_t * chart);

/** Os TREND_POINTS pontos, 1 onde ha marcador. Indice 0 = o mais antigo. */
const uint8_t * calorimeterTrendMarks(void);

/** As marcas de evento da curva de energia acumulada, no eixo dela. */
const uint8_t * calorimeterEnergyMarks(void);

/** Idem, 1 onde a amostra daquele instante nao valia para media. */
const uint8_t * calorimeterTrendBad(void);

/**
 * Indice do ponto MAIS ANTIGO dentro do array devolvido acima.
 *
 * As series presas a um lv_chart em LV_CHART_UPDATE_MODE_SHIFT sao ANEL: o
 * LVGL nao desloca nada, escreve em start_point e avanca. Quem le o array cru
 * sem isto ve a serie rotacionada — dado certo, ordem errada.
 *
 * As series proprias (FiO2, energia) sao lineares e devolvem 0.
 */
uint32_t calorimeterTrendStart(calTrendId_t id);

/** kcal acumulados no exame corrente. Zera quando uma gravacao comeca. */
void  calorimeterResetEnergy(void);

/**
 * Esquece a historia inteira da monitoracao: curvas, janela de variabilidade,
 * marcas e energia acumulada.
 *
 * Chamada por examFlowStartRecording() desde 25/09/2026 (R-3, decisao D-3): o
 * exame novo comeca sem nada do anterior nem do tempo em "Pronto". O simulador
 * tambem a chama ao trocar o exame que reproduz.
 *
 * NAO chamar no meio de uma gravacao: apagaria a historia do exame em curso.
 */
void  calorimeterRestartHistory(void);

/** Guarda as curvas, as marcas e a energia do exame encerrado, e as devolve: o
 *  "Repetir" que o MAG recusou ja as tinha zerado (01/12/2026). A janela de
 *  variabilidade nao volta: ela e de agora, e o exame encerrado nao a usa. */
void  calorimeterGuardaHistoria(void);
void  calorimeterDevolveHistoria(void);
float calorimeterEnergyKcal(void);

/** Quantos pontos da serie de energia ja existem (o resto e POINT_NONE). */
uint32_t calorimeterEnergyCount(void);
void calorimeterTranslateWidgets(void);

/** Troca entre Ventilador e Espontaneo, remontando a faixa secundaria. */
void calorimeterSetMode(testMode_t mode);

/**
 * @brief Diz se a variabilidade esta abaixo do limiar de estado estacionario.
 *
 * O exame usa este mesmo criterio ao gravar cada amostra, para que o arquivo e
 * a tela nunca discordem sobre a confiabilidade de um instante.
 */
bool calorimeterIsSteady(void);

/**
 * @brief Sinal plausivel?
 *
 * Falso quando os valores recebidos sao fisicamente impossiveis — o que indica
 * sensor desconectado ou falha de leitura, nao paciente atipico. O exame marca
 * essas amostras com EXAM_FLAG_SUSPECT, para que quem ler o CSV depois saiba
 * que aquele instante nao era confiavel.
 */
bool calorimeterSignalOk(void);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_GUI_CALORIMETER_H_ */
