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
 */
#define EXAM_FORMAT_VERSION 1

#define EXAM_NAME_LEN 50
#define EXAM_DOB_LEN  20

/** Bits de examSample_t.flags. */
#define EXAM_FLAG_STEADY   (1u << 0)  /**< CV abaixo do limiar: medida confiavel. */
#define EXAM_FLAG_MARKER   (1u << 1)  /**< Marcador de evento inserido pelo operador. */
#define EXAM_FLAG_SUSPECT  (1u << 2)  /**< Sinal comprometido no instante da amostra. */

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
    uint16_t reserved; /**< Fecha o registro em 44 bytes, multiplo de 4. */
} examSample_t;

/** Cabecalho do exame. Gravado uma vez, no inicio do arquivo. */
typedef struct
{
    uint32_t magic;
    uint16_t formatVersion;
    uint16_t headerSize;        /**< Permite crescer o cabecalho sem quebrar leitores. */
    uint32_t startEpoch;        /**< Inicio do exame, em segundos desde 1970. */
    uint32_t sampleIntervalMs;
    uint32_t sampleCount;       /**< Preenchido no fechamento. */
    char     patientName[EXAM_NAME_LEN];
    char     patientDob[EXAM_DOB_LEN];
    uint8_t  gender;            /**< patientGender_t */
    uint8_t  testMode;          /**< testMode_t */
    uint16_t weightKg;
    uint16_t heightCm;
    uint16_t reserved;
    uint32_t crc;               /**< Sobre os campos anteriores. */
} examHeader_t;
EXAM_STATIC_ASSERT(sizeof(examHeader_t) == 104, "layout de examHeader_t mudou: subir EXAM_FORMAT_VERSION");

/*
 * O layout E o formato de arquivo: se um compilador diferente inserir padding,
 * exames gravados por uma build deixam de ser legiveis por outra, silenciosamente.
 * Estas verificacoes quebram a compilacao em vez de deixar isso passar — e se
 * um dia falharem de proposito, o que muda junto e EXAM_FORMAT_VERSION.
 */
EXAM_STATIC_ASSERT(sizeof(examSample_t) == 44, "layout de examSample_t mudou: subir EXAM_FORMAT_VERSION");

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
    char     patientName[EXAM_NAME_LEN];
} examInfo_t;

/**
 * Backend de armazenamento. Trocar isto e tudo que separa o simulador do
 * equipamento — nada acima desta struct sabe se ha FatFS, pendrive ou disco.
 */
typedef struct
{
    bool     (*init)(void);
    /** Abre um exame para escrita e devolve seu id, ou 0 em falha. */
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

/** Inicia um exame novo com os dados do paciente atuais de mdcap. */
bool examStoreBegin(uint32_t startEpoch, uint32_t sampleIntervalMs);

/** Acrescenta uma amostra ao exame em curso. */
bool examStoreAppend(const examSample_t * sample);

/** Fecha o exame em curso, gravando a contagem final no cabecalho. */
bool examStoreEnd(void);

/** Descarta o exame em curso sem grava-lo (botao Abortar). */
void examStoreAbort(void);

bool examStoreIsRecording(void);

/** Id do exame em gravacao, 0 se nao ha. Existe para a tela poder dizer
 *  POR QUE o apagar foi recusado: memoria com defeito e exame em curso
 *  pedem acoes diferentes do operador. */
uint32_t examStoreRecordingId(void);

/** Id do exame em gravacao, 0 se nao ha. Existe para a tela poder dizer
 *  POR QUE o apagar foi recusado: memoria com defeito e exame em curso
 *  pedem acoes diferentes do operador. */
uint32_t examStoreRecordingId(void);

/** Lista exames, do mais recente para o mais antigo. Devolve quantos coube. */
/** @param skip quantos pular a partir do mais recente (paginacao). */
uint32_t examStoreList(examInfo_t * out, uint32_t max, uint32_t skip);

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

/** Cabecalho do exame: paciente, inicio, contagem de amostras. */
bool examStoreReadHeader(uint32_t id, examHeader_t * out);

/** Quantas amostras o exame tem. 0 se nao der para ler. */
uint32_t examStoreSampleCount(uint32_t id);

/** Amostra de indice `i` (0 = primeira). */
bool examStoreReadSample(uint32_t id, uint32_t i, examSample_t * out);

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
