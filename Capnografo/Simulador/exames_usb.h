#ifndef EXAMES_USB_H
#define EXAMES_USB_H

/*
 * Exames em CSV para o simulador reproduzir, lidos de um pendrive.
 *
 * SO DO SIMULADOR. Nada aqui entra no firmware: o aparelho mede, nao reproduz.
 * Reproduzir dado gravado como se fosse medido tem de ser impossivel na versao
 * clinica, e a forma mais simples de garantir isso e o codigo nao existir la.
 *
 * O QUE O ARQUIVO PRECISA TER -- dois formatos, reconhecidos pelo cabecalho:
 *
 *  1. O do loop (o que o pai do Thiago mandou em 16/09/2026). Uma linha de
 *     cabecalho com nomes de coluna, e uma linha por amostra:
 *        obrigatorias  FR_rpm  VE_Lmin  VO2_mLmin  VCO2_mLmin
 *        opcionais     FiO2_pct (20,93 se faltar)  FiCO2_pct (0,04)
 *                      FeO2_pct  FeCO2_pct  (por Haldane, se faltarem)
 *                      t_s  (o passo entre amostras; 10 s se faltar)
 *     Outras colunas sao ignoradas. A ordem nao importa.
 *
 *  2. O CSV que o proprio aparelho exporta ("Exportar CSV"): o bloco de
 *     cabecalho, e a tabela que comeca em "Tempo (s);REE (kcal/dia);...". O
 *     passo sai de "Intervalo (s)". Assim um exame gravado aqui volta a ser
 *     reproduzido.
 *
 * Separador ";" ou ","; decimal "," ou "." (com separador "," o decimal tem de
 * ser "."). Codificacao: os nomes de coluna sao ASCII, entao UTF-8 ou a do
 * Excel servem igual.
 *
 * RQ, REE e substratos, se vierem, sao IGNORADOS: quem os calcula e a
 * aplicacao, como no aparelho. Ver o comentario de sim_stubs.cpp.
 */

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QVector>
#include <cstdint>
#include <lvgl.h>

/** Uma amostra, com o que o MAG4 entregaria no quadro. */
struct ExameLinha {
    float FR, VE, VO2, VCO2, FiO2, FeO2, FeCO2;
};

struct ExameCsv {
    bool     ok = false;
    QString  nome;              /**< nome do arquivo, para mostrar */
    QString  origem;            /**< caminho completo; vazio no embutido */
    QString  erro;              /**< quando !ok: o que e em que linha */
    QString  formato;           /**< "loop" ou "exportacao" */
    uint32_t passoMs = 10000u;  /**< duracao de cada amostra na reproducao */
    bool     calculouFe = false;/**< FeO2/FeCO2 sairam por Haldane */
    QVector<ExameLinha> linhas;
};

/* Tetos. Um pendrive pode ter qualquer coisa: um CSV de planilha de 200 MB
 * travaria o simulador na frente da plateia. 20 000 amostras a 10 s sao 55 h. */
constexpr qint64   EXAME_CSV_BYTES_MAX  = 4 * 1024 * 1024;
constexpr int      EXAME_CSV_LINHAS_MAX = 20000;
constexpr int      EXAME_USB_ARQS_MAX   = 60;

/** Le e CONFERE um exame. Nunca aborta: arquivo ruim volta com ok=false e o
 *  motivo em `erro`, com o numero da linha do arquivo. */
ExameCsv exameCsvLer(const QByteArray & bytes, const QString & nome);

/** Idem, a partir de um caminho, respeitando EXAME_CSV_BYTES_MAX. */
ExameCsv exameCsvAbrir(const QString & caminho);

/** Onde procurar: toda unidade do Windows que seja REMOVIVEL ou esteja num
 *  disco no barramento USB (pendrive, HD e SSD externos, cartao SD), menos a
 *  do proprio Windows; mais as pastas de HM_BL_USB (separadas por ";"), que
 *  servem para usar o recurso no PC e para a bateria testar sem pendrive. So
 *  entram as que existem agora. */
QStringList exameUsbRaizes();

/** Os *.csv da raiz e da pasta METABOLIX dela, sem descer mais. Caminhos
 *  completos, em ordem alfabetica, no maximo EXAME_USB_ARQS_MAX. */
QStringList exameUsbListar(const QString & raiz);

/* ----- a fonte que o simulador esta reproduzindo (sim_stubs.cpp) ----- */

/** Passa a reproduzir este exame, da primeira amostra. false se !e.ok. */
bool     simLoopUsar(const ExameCsv & e);
/** Volta ao exame embutido no executavel. */
void     simLoopUsarEmbutido(void);
/** Nome do arquivo em reproducao, para mostrar. */
QString  simLoopNome(void);
/** Caminho completo; vazio no embutido. E o que distingue dois arquivos de
 *  mesmo nome, um na raiz e outro em METABOLIX. */
QString  simLoopOrigem(void);
bool     simLoopEhEmbutido(void);
uint32_t simLoopPassoMs(void);

/* ----- o seletor na tela (exames_usb.cpp) ----- */

/** Abre a lista de exames desta raiz por cima de qualquer tela. */
void       exameUsbSeletorAbrir(const QString & raiz);
void       exameUsbSeletorFechar(void);
bool       exameUsbSeletorAberto(void);
/** Mensagem curta no rodape da tela, que some sozinha. Nao bloqueia toque. */
void       exameUsbAviso(const QString & texto);

/* Para a bateria. */
/** Fecha o seletor e apaga o aviso JUNTO com o temporizador dele. Apagar o
 *  objeto por fora deixaria o temporizador apagando memoria ja liberada. */
void       exameUsbLimpa(void);
lv_obj_t * exameUsbSeletorFundo(void);
int        exameUsbSeletorLinhas(void);
lv_obj_t * exameUsbSeletorLinha(int i);
lv_obj_t * exameUsbSeletorMensagem(void);

#endif // EXAMES_USB_H
