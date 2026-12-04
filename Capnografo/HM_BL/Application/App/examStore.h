/**
 * @file examStore.h
 * @brief Armazenamento de exames e exportacao CSV (FW04, FW05).
 *
 * SEPARACAO EM DUAS CAMADAS
 * Esta camada nao sabe onde os dados moram. Ela define o formato do registro,
 * o cabecalho versionado e a geracao do CSV; ler e escrever bytes fica com um
 * backend (examBackend_t). Hoje existe o do simulador, gravando no disco do
 * PC; no equipamento entra um sobre FatFS.
 *
 * Isso permite desenvolver e validar FW04 e FW05 por inteiro sem hardware —
 * formato, colunas, telas de listagem e exportacao — e trocar so o backend
 * quando a placa existir.
 *
 * BINARIO PARA GUARDAR, CSV PARA EXPORTAR
 * Formatar texto durante a aquisicao gastaria 3 a 4 vezes mais espaco, CPU no
 * caminho quente, e perderia precisao convertendo float para string. O CSV e
 * formato de apresentacao e so aparece na exportacao.
 */

#ifndef APPLICATION_APP_EXAMSTORE_H_
#define APPLICATION_APP_EXAMSTORE_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/* Este header e incluido de C (firmware) e de C++ (backend do simulador), e a
 * palavra-chave difere entre os dois. */
#ifdef __cplusplus
    #define EXAM_STATIC_ASSERT(cond, msg) static_assert(cond, msg)
#else
    #define EXAM_STATIC_ASSERT(cond, msg) _Static_assert(cond, msg)
#endif

/** "MDCA". Identifica o arquivo antes de qualquer interpretacao. */
#define EXAM_MAGIC          0x4D444341u

/**
 * Versao do formato. INCREMENTAR a cada mudanca no layout de examHeader_t ou
 * examSample_t.
 *
 * Existe porque exame e registro clinico com retencao: o firmware de 2028 tem
 * de conseguir abrir um exame gravado hoje. Sem este campo, a unica saida
 * seria adivinhar pelo tamanho do arquivo.
 *
 * VERSAO 1 — exame de bancada
 *     [cabecalho][amostras...][notas...]
 *   As notas vinham DEPOIS das amostras, entao so podiam ser gravadas no
 *   fechamento, quando enfim se sabia onde as amostras terminavam. Ate la
 *   ficavam em RAM.
 *
 * VERSAO 2 — internacao de dias (18/08/2026)
 *     [cabecalho][area de notas, EXAM_NOTE_MAX fixas][amostras...]
 *   A area de notas passou para a FRENTE, com tamanho fixo. Isso e o que
 *   permite gravar cada nota no instante em que ela e escrita, em vez de
 *   acumular horas de anotacao numa RAM que a falta de energia zera.
 *   E, como as amostras passam a comecar num deslocamento CONHECIDO, a
 *   contagem delas pode ser deduzida do tamanho do arquivo — que e o que torna
 *   legivel um exame de quatro dias interrompido no terceiro.
 *
 *   O preco e 16 KB reservados por exame. A alternativa seria um segundo
 *   arquivo por exame, o que mudaria examBackend_t inteiro.
 *
 * Exames da versao 1 CONTINUAM SENDO LIDOS: os deslocamentos consultam a
 * versao. O que nao da para fazer e recuperar um arquivo v1 interrompido — no
 * layout dele, o inicio das notas depende da contagem que se perdeu.
 *
 * VERSAO 3 — nitrogenio urinario (D-20, 27/10/2026)
 *     [cabecalho de 108 bytes][area de notas][amostras...]
 *   O cabecalho ganhou urineN_dg e dois bytes de reserva, ANTES do crc, que
 *   tem de ser o ultimo campo: 104 bytes ate a v2, 108 desde a v3. Nao havia
 *   mais byte livre: o noteCount e o examType ja tinham ocupado o reservado
 *   e o preenchimento. Todo deslocamento sai de examHeaderBytes(), que olha
 *   a versao: exame v1 e v2 continua sendo lido, com N = 0 ("nao
 *   informado"). O que nao se faz e gravar o N num exame v1 ou v2: o
 *   cabecalho dele nao tem onde, e crescer o cabecalho empurraria notas e
 *   amostras do arquivo inteiro. examStoreSetUrineN() recusa.
 */
#define EXAM_FORMAT_VERSION 3

/** Bytes do cabecalho no ARQUIVO, por versao: 104 ate a v2, 108 desde a v3.
 *  Os 100 primeiros sao os mesmos em todas; o que muda e o que vem antes do
 *  crc. */
#define EXAM_HEADER_BYTES_V2  104u
#define EXAM_HEADER_BYTES_V3  108u

/**
 * Gravacao ABERTA: o bit alto de formatVersion (R16-07, decisao D-14 de
 * 16/10/2026).
 *
 * examStoreBegin grava o cabecalho com ele ligado, e examStoreEnd o desliga na
 * escrita final. Exame que o tem no disco e nao e o que esta gravando ficou
 * aberto: o aparelho reiniciou no meio da gravacao. Ate aqui nada distinguia
 * esse arquivo de um exame completo.
 *
 * O bit nao muda o layout e nao subiu EXAM_FORMAT_VERSION, que era 2 quando
 * ele entrou; a v3 veio depois, pelo nitrogenio (D-20), e nao por ele. Exame
 * encerrado le igual em qualquer firmware que conheca a versao dele; so o
 * interrompido e recusado por firmware anterior a esta regra, que nao conhece
 * o bit. Comparar versao sempre com EXAM_VERSION_OF().
 */
#define EXAM_VERSION_OPEN  0x8000u
#define EXAM_VERSION_OF(v) ((uint16_t)((v) & (uint16_t)~EXAM_VERSION_OPEN))

#define EXAM_NAME_LEN 50
#define EXAM_DOB_LEN  20

/** Texto de uma nota de evento, com o terminador. */
#define EXAM_NOTE_LEN 60
/**
 * Quantas notas cabem num exame.
 *
 * 256 e nao 32 desde a versao 2 do formato. O alvo deixou de ser um exame de
 * bancada de 40 minutos e passou a ser uma internacao inteira, de dias: cada
 * aspiracao, mudanca de decubito e troca de dieta e um evento, e 32 acabam no
 * primeiro dia.
 *
 * Custa 16 KB por exame, RESERVADOS no arquivo mesmo que ninguem anote — ver o
 * layout em EXAM_FORMAT_VERSION. Contra os 1,45 MB de quatro dias a 10 s, e
 * 1 %. Marcador continua sem teto: o que e limitado e a NOTA.
 */
#define EXAM_NOTE_MAX 256

/** Bits de examSample_t.flags. */
#define EXAM_FLAG_STEADY   (1u << 0)  /**< CV abaixo do limiar: medida confiavel. */
#define EXAM_FLAG_MARKER   (1u << 1)  /**< Marcador de evento inserido pelo operador. */
/** A amostra NAO vale para media. Resumo de `invalidWhy`, que diz o porque. */
#define EXAM_FLAG_SUSPECT  (1u << 2)

/**
 * POR QUE a amostra nao vale — bits de examSample_t.invalidWhy.
 *
 * O sinalizador de suspeita existia sozinho, e um bit sem motivo nao serve para
 * o que o modo continuo precisa: numa internacao de dias havera aspiracao,
 * transporte, nebulizacao e troca de circuito, e o total de 24 h sai errado se
 * esses trechos entrarem. Para descontar e preciso saber o que descontar, e
 * para o relatorio defender o numero e preciso dizer o que ficou de fora.
 *
 * SO ENTRA AQUI O QUE O APARELHO CONSEGUE DETECTAR SOZINHO. Nebulizacao e
 * mudanca de decubito nao produzem assinatura propria nos gases; para esses o
 * caminho e o marcador de evento com nota, que o operador insere. Inventar
 * deteccao que o hardware nao sustenta seria pior que nao ter: o arquivo
 * afirmaria uma causa que ninguem mediu.
 */
#define EXAM_WHY_IMPLAUSIBLE (1u << 0)  /**< Valor fora da faixa fisiologica possivel. */
#define EXAM_WHY_SENSOR      (1u << 1)  /**< Sensor mudo ou em falha no instante. */
#define EXAM_WHY_FIO2_HIGH   (1u << 2)  /**< FiO2 acima do limite de confiabilidade. */
#define EXAM_WHY_CALIB       (1u << 3)  /**< Calibracao vencida no instante. */
#define EXAM_WHY_NO_FLOW     (1u << 4)  /**< Sem ventilacao: desconexao, aspiracao. */

/**
 * Uma amostra. Tamanho fixo, sem ponteiro e sem padding implicito, para que o
 * arquivo seja indexavel por multiplicacao e legivel por qualquer versao que
 * conheca a mesma EXAM_FORMAT_VERSION.
 */
typedef struct
{
    uint32_t t_s;      /**< Segundos desde o inicio do exame. */
    float    REE;      /**< kcal/dia */
    float    RQ;       /**< adimensional */
    float    VO2;      /**< mL/min */
    float    VCO2;     /**< mL/min */
    float    FiO2;     /**< % */
    float    FeO2;     /**< % */
    float    FeCO2;    /**< % */
    float    VE;       /**< L/min */
    uint16_t VT;       /**< mL */
    uint16_t FR;       /**< irpm */
    uint16_t flags;    /**< EXAM_FLAG_* */
    /** Bits EXAM_WHY_*, ou 0 quando a amostra vale.
     *
     *  Ocupa o antigo `reserved`, que sempre foi gravado zerado — exame gravado
     *  antes desta versao le 0, que e "sem motivo declarado", e continua certo.
     *  Por isso o formato NAO precisou mudar de numero outra vez. */
    uint16_t invalidWhy;
} examSample_t;

/**
 * A amostra relida do disco tem numeros que podem ser medida?
 *
 * Valor que nao e numero ou de modulo impossivel so chega aqui por disco
 * estragado: a entrada ja o recusa (R16-01), e so o cabecalho tem CRC. UM
 * predicado para os tres leitores, o resultado, o grafico ampliado e o CSV
 * (AUD-CORE-APP-013): o R16-28 tinha posto a conferencia so no primeiro.
 */
bool examSampleMeasurable(const examSample_t * s);

/** Cabecalho do exame. Gravado uma vez, no inicio do arquivo. */
typedef struct
{
    uint32_t magic;
    uint16_t formatVersion;
    uint16_t headerSize;        /**< So informativo: quem diz o tamanho e a versao, e nenhum leitor consulta isto (AUD-CORE-APP-051). */
    uint32_t startEpoch;        /**< Inicio do exame, em segundos desde 1970. */
    uint32_t sampleIntervalMs;
    uint32_t sampleCount;       /**< Reescrito a cada EXAM_FLUSH_SAMPLES, a cada nota e no fechamento (examStore.c); no exame aberto, a leitura o corrige pelo tamanho do arquivo. */
    char     patientName[EXAM_NAME_LEN];
    char     patientDob[EXAM_DOB_LEN];
    uint8_t  gender;            /**< patientGender_t */
    uint8_t  testMode;          /**< testMode_t */
    uint16_t weightKg;
    uint16_t heightCm;
    /** Quantas notas de evento o exame tem.
     *
     *  Ocupa o antigo `reserved`, que examStoreBegin sempre zerou com memset —
     *  entao exame gravado antes deste campo le noteCount = 0, que e a
     *  verdade sobre ele. Na v1 o bloco de notas ficava DEPOIS das amostras;
     *  desde a v2 ele fica na area reservada ENTRE o cabecalho e as amostras
     *  (ver o layout em EXAM_FORMAT_VERSION e noteOffset() em examStore.c). */
    uint16_t noteCount;
    /** examType_t: pontual ou continuo.
     *
     *  Ocupa os DOIS BYTES DE PREENCHIMENTO que sempre existiram aqui — o `crc`
     *  precisa de alinhamento de 4 e o campo anterior termina em 98. Eram
     *  zerados pelo memset do inicio e ja entravam no CRC, entao o layout, o
     *  tamanho e a validacao nao mudam, e exame gravado antes le 0 = pontual,
     *  que e a verdade sobre ele. */
    uint16_t examType;
    /** Nitrogenio urinario de 24 h, em DECIGRAMAS (125 = 12,5 g/24 h); 0 = nao
     *  informado. Desde a v3 (D-20, 27/10/2026). Digitado pelo operador, a
     *  qualquer momento, porque o resultado da urina de 24 h costuma chegar
     *  depois do exame. Com ele, a composicao separa a proteina e corrige o
     *  RQ nao proteico (substrates.h). */
    uint16_t urineN_dg;
    uint16_t reserved3;         /**< Zerado. Mantem o crc alinhado em 4. */
    uint32_t crc;               /**< Sobre os campos anteriores. */
} examHeader_t;
EXAM_STATIC_ASSERT(sizeof(examHeader_t) == EXAM_HEADER_BYTES_V3, "layout de examHeader_t mudou: subir EXAM_FORMAT_VERSION");
/* Os 100 bytes de antes do urineN_dg sao o cabecalho v2 inteiro sem o crc:
 * e isso que deixa a v2 ser lida por copia. */
EXAM_STATIC_ASSERT(offsetof(examHeader_t, urineN_dg) == EXAM_HEADER_BYTES_V2 - 4u, "o cabecalho v2 deixou de ser prefixo do v3");

/*
 * O layout E o formato de arquivo: se um compilador diferente inserir padding,
 * exames gravados por uma build deixam de ser legiveis por outra, silenciosamente.
 * Estas verificacoes quebram a compilacao em vez de deixar isso passar — e se
 * um dia falharem de proposito, o que muda junto e EXAM_FORMAT_VERSION.
 */
EXAM_STATIC_ASSERT(sizeof(examSample_t) == 44, "layout de examSample_t mudou: subir EXAM_FORMAT_VERSION");

/**
 * Uma nota de evento, presa a amostra pelo tempo dela.
 *
 * Presa pelo TEMPO e nao pelo indice: o indice de uma amostra depende de
 * quantas vieram antes, e uma gravacao que falha no meio (que este projeto ja
 * trata, ver ALARM_TECH_STORAGE_FAIL) desloca todos os indices seguintes. O
 * t_s de uma amostra e o mesmo antes e depois do buraco.
 *
 * Fora do examSample_t de proposito: nota e rara e o registro de amostra e
 * lido em laco para desenhar e exportar. Engordar 44 para 104 bytes por causa
 * de um texto que aparece em meia duzia de linhas multiplicaria o arquivo por
 * dois e o tempo de leitura junto.
 */
typedef struct
{
    uint32_t t_s;                 /**< Mesmo instante da amostra marcada. */
    char     text[EXAM_NOTE_LEN]; /**< Terminado em NUL. */
} examNote_t;
EXAM_STATIC_ASSERT(sizeof(examNote_t) == 64, "layout de examNote_t mudou: subir EXAM_FORMAT_VERSION");

/** Quantos exames ha no armazenamento. */
uint32_t examStoreCount(void);

/** Teto de uma pagina de listagem. Dimensiona o buffer de ids na pilha de
 *  examStoreList e o numero de linhas que a tela mantem. */
#define EXAM_PAGE_MAX 32

/** Resumo para a tela de listagem, sem abrir o exame inteiro. */
typedef struct
{
    uint32_t id;
    uint32_t startEpoch;
    uint32_t sampleCount;
    /** Intervalo com que ESTE exame foi gravado, nao o ajuste corrente.
     *
     *  Sem ele a tela de exames so tinha a contagem de amostras e supunha 10 s
     *  para calcular a duracao — entao mudar o intervalo nos Ajustes fazia a
     *  lista mentir sobre exames antigos, que continuavam com o intervalo
     *  deles. Vem do cabecalho, que e validado por CRC, entao vale tambem para
     *  o que ja esta gravado em disco: nao houve mudanca de formato. */
    uint32_t sampleIntervalMs;
    uint8_t  testMode;
    /** examType_t: pontual ou continuo.
     *
     *  Vem do cabecalho, que ja o grava desde 19/08/2026 -- o que faltava era
     *  chegar ate a tela. Sem ele a lista mostrava um exame de quatro dias e um
     *  de quarenta minutos com exatamente a mesma cara, e a unica diferenca
     *  visivel era a duracao, que o operador tinha de interpretar.
     *
     *  Exame gravado antes de 19/08 le 0 = pontual, que e a verdade sobre ele:
     *  o modo continuo nao existia. */
    uint16_t examType;
    /** Ficou aberto por um reinicio no meio da gravacao (R16-07). */
    uint8_t  interrupted;
    /** O cabecalho nao se le: EXAM_UNREADABLE_*, 0 quando se le (revisao de
     *  24/11/2026, B-1 e B-2). Com ele, so o id vale; o resto vem zerado. Ate
     *  esta data o exame ilegivel era pulado: contava no total, mas nao
     *  aparecia, nao se apagava, e o rasgado por uma queda sumia com horas de
     *  amostras intactas e sem aviso. Nao e campo do arquivo. */
    uint8_t  unreadable;
    char     patientName[EXAM_NAME_LEN];
} examInfo_t;

/**
 * Backend de armazenamento. Trocar isto e tudo que separa o simulador do
 * equipamento — nada acima desta struct sabe se ha FatFS, pendrive ou disco.
 *
 * O CONTRATO que a recuperacao de exame interrompido (RS-FLX-07) supoe, e que
 * todo backend tem de cumprir (revisao de 24/11/2026, B-3):
 *  - write so devolve true com o dado DURAVEL: depois de true, uma queda de
 *    energia nao o perde (no FatFS, f_sync antes de devolver);
 *  - size e o MAIOR deslocamento efetivamente escrito, e nao o tamanho de
 *    uma vaga pre-alocada (f_expand, arquivo pre-dimensionado, flash com
 *    vaga fixa);
 *  - read de regiao nunca escrita falha, em vez de devolver o que houver la.
 * O examStore so usa o tamanho para recuperar exame ABERTO; o encerrado
 * confia na contagem do cabecalho. Mesmo assim, um aberto num backend fora
 * do contrato soma amostras de lixo.
 */
typedef struct
{
    bool     (*init)(void);
    /** Abre um exame para escrita e devolve seu id, ou 0 em falha.
     *
     *  O ID NAO SE REPETE, nem depois de apagar o exame que o usava (achado
     *  D6, 17/11/2026). A aplicacao guarda ids fora do armazenamento
     *  (lastExamId, interruptedId, a vista dos graficos e a do resultado); um
     *  id reaproveitado faria qualquer um deles apontar para o exame de outro
     *  paciente. "Maior existente + 1" NAO serve: apagar o mais novo devolve
     *  o id dele. */
    uint32_t (*create)(void);
    bool     (*write)(uint32_t id, uint32_t offset, const void * data, uint32_t len);
    bool     (*read)(uint32_t id, uint32_t offset, void * data, uint32_t len);
    uint32_t (*size)(uint32_t id);
    /** Ids do mais recente para o mais antigo, pulando os `skip` primeiros.
     *
     *  O `skip` existe porque sem ele nao ha paginacao possivel: o backend
     *  devolvia no maximo `max` ids sempre a partir do mais novo, e tudo que
     *  ficasse alem disso era inalcancavel pela tela — inclusive para apagar.
     *  Com 76 exames guardados e teto de 32, os 44 mais antigos nao tinham como
     *  sair da memoria. */
    uint32_t (*list)(uint32_t * ids, uint32_t max, uint32_t skip);
    /** Quantos exames existem ao todo. A tela precisa disto para saber quantas
     *  paginas ha, sem enumerar tudo. */
    uint32_t (*count)(void);
    bool     (*remove)(uint32_t id);
    /** Abre destino de exportacao (pendrive). NULL se nao suportado. */
    bool     (*exportOpen)(const char * path);
    bool     (*exportWrite)(const char * text, uint32_t len);
    bool     (*exportClose)(void);
} examBackend_t;

/** Instala o backend. Chamar antes de qualquer outra funcao. */
void examStoreSetBackend(const examBackend_t * backend);

bool examStoreInit(void);

/** Inicia um exame novo com os dados do paciente atuais de hmbl. */
bool examStoreBegin(uint32_t startEpoch, uint32_t sampleIntervalMs);

/** Acrescenta uma amostra ao exame em curso. */
bool examStoreAppend(const examSample_t * sample);

/**
 * Anexa uma nota de evento ao instante `t_s` do exame em curso.
 *
 * Grava a nota no disco na hora, na area reservada (desde a v2 do formato), e
 * reescreve o cabecalho com a nova contagem; nao espera examStoreEnd(). Texto vazio
 * e recusado — nota em branco no CSV e pior que nenhuma, porque parece que
 * alguem escreveu e o texto se perdeu.
 *
 * @return false se nao ha exame gravando, se o texto e vazio, se o exame ja
 *         tem EXAM_NOTE_MAX notas, ou se a nota ou o cabecalho nao gravaram
 *         (PEN-115: a contagem volta ao que era, e a proxima nota ocupa a
 *         mesma vaga). O chamador AVISA o operador nesse caso: a
 *         alternativa e engolir o texto que a pessoa acabou de digitar.
 */
bool examStoreNote(uint32_t t_s, const char * text);

/** Quantas notas o exame em curso ja tem. Para a tela dizer quando lotou. */
uint16_t examStoreNoteCount(void);

/** Le a i-esima nota do exame EM CURSO, do disco.
 *
 *  Le do arquivo e nao da memoria de proposito: desde a versao 2 do formato a
 *  nota vai para o disco no instante em que e escrita, e o que este acessor
 *  precisa provar e exatamente isso — que ela ja esta la antes de o exame
 *  fechar. Um acessor que lesse RAM passaria verde com a gravacao quebrada. */
bool examStoreNoteAt(uint16_t i, examNote_t * out);

/** Fecha o exame em curso, gravando a contagem final no cabecalho. */
bool examStoreEnd(void);

/** Descarta o exame em curso sem grava-lo (botao Abortar).
 *  @return false se nao havia exame gravando, ou se o arquivo dele NAO saiu do
 *          disco (PEN-115): a gravacao acaba nos dois casos, mas no segundo o
 *          arquivo fica, aberto, e a lista o mostra como interrompido. */
bool examStoreAbort(void);

bool examStoreIsRecording(void);

/** Id do exame em gravacao, 0 se nao ha. Existe para a tela poder dizer
 *  POR QUE o apagar foi recusado: memoria com defeito e exame em curso
 *  pedem acoes diferentes do operador. */
uint32_t examStoreRecordingId(void);

/** Id do exame em gravacao, 0 se nao ha. Existe para a tela poder dizer
 *  POR QUE o apagar foi recusado: memoria com defeito e exame em curso
 *  pedem acoes diferentes do operador. */
uint32_t examStoreRecordingId(void);

/** Por que o cabecalho de um exame da lista nao se le (examInfo_t.unreadable). */
#define EXAM_UNREADABLE_DAMAGED 1u  /**< CRC, magico ou leitura: dano no disco. */
#define EXAM_UNREADABLE_NEWER   2u  /**< Formato de firmware mais novo que este. */

/** Lista exames, do mais recente para o mais antigo. Devolve quantos coube.
 *  O de cabecalho ilegivel VEM, com `unreadable` dizendo por que: quem abre o
 *  exame tem de olhar o campo (ou reler o cabecalho, que falha). */
/** @param skip quantos pular a partir do mais recente (paginacao). */
uint32_t examStoreList(examInfo_t * out, uint32_t max, uint32_t skip);

/** O exame `id` ficou aberto por um reinicio no meio da gravacao? Falso para
 *  o que esta gravando agora (ver EXAM_VERSION_OPEN). */
bool examStoreIsInterrupted(uint32_t id);

/**
 * Exporta um exame em CSV para o caminho dado.
 *
 * O CSV sai em convencao pt-BR: separador ponto e virgula e virgula decimal.
 * Com virgula nos dois papeis, o Excel brasileiro quebraria as colunas — e o
 * destinatario deste arquivo e o medico, num Excel em portugues.
 */
/* ----- releitura de um exame gravado -----
 *
 * Existiam so para a exportacao CSV, por dentro. A tela de resultado precisa
 * das mesmas amostras para achar os melhores 5 minutos e para calcular a media
 * de um intervalo escolhido — e ler o arquivo de novo, em vez de guardar o
 * exame inteiro em RAM, mantem o custo em uma amostra de cada vez. */

/** Cabecalho do exame: paciente, inicio, contagem de amostras. Exame v1 ou
 *  v2 sai com urineN_dg = 0. */
bool examStoreReadHeader(uint32_t id, examHeader_t * out);

/**
 * Grava o nitrogenio urinario (decigramas por 24 h; 0 apaga) no cabecalho
 * do exame `id` (D-20). Vale para o que esta gravando e para um exame ja
 * fechado, inclusive o interrompido, que continua marcado como tal. Recusa
 * exame v1 ou v2, que nao tem o campo (ver EXAM_FORMAT_VERSION).
 */
bool examStoreSetUrineN(uint32_t id, uint16_t dg);

/** O exame `id` tem onde guardar o nitrogenio (versao 3 ou mais nova)? */
bool examStoreHasUrineN(uint32_t id);

/** Quantas amostras o exame tem. 0 se nao der para ler. */
uint32_t examStoreSampleCount(uint32_t id);

/** Quantas amostras o cabecalho do exame `id` conta e o arquivo nao tem
 *  (PEN-111): o exame foi cortado no fim. 0 = inteiro, ou nao se le. A
 *  contagem que os outros leitores veem ja vem recortada ao que existe. */
uint32_t examStoreSamplesCut(uint32_t id);

/** Amostra de indice `i` (0 = primeira). */
bool examStoreReadSample(uint32_t id, uint32_t i, examSample_t * out);

/**
 * Le `n` amostras seguidas a partir de `first`. Devolve quantas leu.
 *
 * Existe por causa do arrasto no grafico. `examStoreReadSample` abre o arquivo
 * UMA VEZ POR AMOSTRA — aceitavel para ler uma, ruinoso para encher uma janela
 * de 60 pontos a cada quadro enquanto o dedo desliza. Aqui o bloco inteiro sai
 * numa leitura so.
 *
 * Trunca em silencio no fim do exame: pedir alem do fim devolve o que existe, e
 * quem chama compara o retorno com o `n` que pediu.
 */
uint32_t examStoreReadSamples(uint32_t id, uint32_t first, uint32_t n,
                              examSample_t * out);

/**
 * Resumo do intervalo de media, para o cabecalho do CSV.
 *
 * A tela de resultado escolhe um trecho do exame e calcula a media dele — e e
 * ESSE numero que vira prescricao. Sem isto no arquivo, o CSV saia com as
 * amostras cruas e nada mais: quem abrisse a planilha teria de refazer a media
 * na mao, sem saber qual trecho o operador escolheu.
 */
typedef struct {
    uint32_t startSec;   /**< inicio da janela, segundos desde o inicio do exame */
    uint32_t endSec;
    uint32_t samples;
    uint32_t suspect;    /**< quantas amostras da janela vieram marcadas */
    float    REE;        /**< kcal/dia */
    float    RQ;
    float    VO2;        /**< mL/min */
    float    VCO2;
    float    cvVO2;      /**< % */
    float    cvVCO2;
} examCsvSummary_t;

/** @param s resumo do intervalo escolhido, ou NULL para exportar so as
 *           amostras. NULL nao e erro: exportar sem resumo continua valendo
 *           para quem quer o dado cru. */
bool examStoreExportCsv(uint32_t id, const char * destPath,
                        const examCsvSummary_t * s);

bool examStoreDelete(uint32_t id);

#ifdef __cplusplus
}
#endif

#endif /* APPLICATION_APP_EXAMSTORE_H_ */
