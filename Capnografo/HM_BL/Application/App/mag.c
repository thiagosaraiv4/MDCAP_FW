/**
 * @file mag.c
 * @brief Protocolo do MAG I -- montagem das mensagens e maquina de estado.
 *
 * Ver mag.h para as faixas do protocolo B01.40 (26/11/2026) e para o aviso de
 * nunca mandar texto pelo fio.
 *
 * Este arquivo nao toca em periferico nenhum, de proposito: quem entrega os
 * bytes e o transporte registrado. Isso e o que permite ao simulador conferir
 * a SEQUENCIA de bytes, que e a unica coisa que o MAG vai enxergar.
 */

#include "mag.h"
#include "magProto.h"

static magTransporte_t s_tx;
static magEstado_t     s_estado;
static uint32_t        s_faltaMs;
static uint32_t        s_falhasEnvio;

static uint32_t        s_recusas;
static uint32_t        s_livres;
static uint32_t        s_desconhecidos;
static int32_t         s_estadoRemoto = -1;

/* A espera pelas respostas (01/12/2026). Ver magEsperaConfirmacao. */
static bool            s_espera;          /* configuracao: o magReset nao mexe */
static uint32_t        s_zeraMs;          /* > 0: o MAG esta zerando            */
static bool            s_semResposta;
static bool            s_inicioRecusado;
static uint32_t        s_desdeInicioMs;   /* desde o 0xCB */
static uint32_t        s_quadrosNoInicio;
static uint32_t        s_quadrosVistos;   /* contagem ate aqui ja explicada     */
static uint32_t        s_desdeFimMs = UINT32_MAX / 2u;   /* desde o 0xCF        */
static bool            s_respondeuFim;    /* 0xF1 "1" durante a espera          */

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

    /* ENVIA SE PUDER, MAS O ESTADO ANDA DE QUALQUER JEITO.
     *
     * Ate 29/08/2026 esta funcao devolvia o resultado do transporte, e quem
     * chamava desistia da transicao quando ele falhava. Com o CDC registrado e
     * o cabo desligado -- que e o caso normal na bancada -- isso CONGELAVA a
     * maquina: nenhum comando saia, nenhum estado mudava, e o fluxo de exame
     * parava sem dizer nada. Antes do USB o modulo nao tinha transporte, o
     * envio era um no-op bem-sucedido, e ninguem tinha notado a diferenca.
     *
     * A maquina de estado modela a NOSSA intencao, nao o fio. "Pedi
     * calibracao" continua verdade mesmo que ninguem tenha ouvido. Quem quiser
     * saber se alguem ouviu le magFalhasEnvio(): hoje so por SWD. Ligar o
     * contador a tela de servico e do R-7 (AUD-CORE-APP-056).
     *
     * Achado por revisao independente. */
    if(s_tx && !s_tx(msg, sizeof(msg))) s_falhasEnvio++;

    return true;
}

void magSetTransport(magTransporte_t tx)
{
    s_tx = tx;
}

void magReset(void)
{
    s_estado        = MAG_OCIOSO;
    s_faltaMs       = 0;
    s_falhasEnvio   = 0;
    s_recusas       = 0;
    s_livres        = 0;
    s_desconhecidos = 0;
    s_estadoRemoto  = -1;
    s_zeraMs         = 0;
    s_semResposta    = false;
    s_inicioRecusado = false;
    s_desdeInicioMs  = 0;
    s_desdeFimMs     = UINT32_MAX / 2u;
    s_respondeuFim   = false;
    s_quadrosVistos  = magProtoContagem()->quadrosExame;
}

/* Comeca a contar a espera. */
static void armaEspera(void)
{
    s_zeraMs       = MAG_ZERAMENTO_MAX_MS;
    s_semResposta  = false;
    s_respondeuFim = false;
}

void magEsperaConfirmacao(bool liga)
{
    s_espera = liga;
    if(!liga) s_zeraMs = 0;
}

bool magPodeIniciar(void) { return s_zeraMs == 0u; }

static bool toma(bool * f)
{
    const bool v = *f;
    *f = false;
    return v;
}

bool magTomaInicioRecusado(void) { return toma(&s_inicioRecusado); }
bool magTomaSemResposta(void)    { return toma(&s_semResposta); }

uint32_t magFalhasEnvio(void) { return s_falhasEnvio; }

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
    s_inicioRecusado = false;   /* a recusa de um inicio anterior nao e deste */

    /* A GUARDA E O PONTO DESTE MODULO.
     *
     * Comecar o exame antes de a autocalibracao terminar produz numeros que
     * parecem medida e nao sao -- o analisador ainda esta aquecendo. Recusar
     * aqui e o que transforma os 40 s em regra, e nao em recomendacao que
     * alguem cumpre de memoria. */
    if(s_estado != MAG_PRONTO) return false;

    /* O MAG ainda zera: ele recusaria, e o exame sairia vazio (visto no kit em
     * 01/12/2026). */
    if(!magPodeIniciar()) return false;

    /* O que ja estava na fila e de antes deste comando. */
    if(s_espera) magProcessaRespostas();
    s_semResposta     = false;
    s_desdeInicioMs   = 0;
    s_quadrosNoInicio = magProtoContagem()->quadrosExame;
    s_quadrosVistos   = s_quadrosNoInicio;

    if(!enviaCmd(MAG_CMD_EXAM_START)) return false;

    s_estado = MAG_EM_EXAME;
    return true;
}

bool magEncerraExame(void)
{
    if(s_estado != MAG_EM_EXAME) return false;

    /* Um 0xF1 "0" que ja esperava na fila e do passado, e nao deste fim. */
    if(s_espera) {
        magProcessaRespostas();
        /* E a recusa do inicio podia estar nela: o MAG nao entrou em exame, e
         * nao ha o que encerrar. */
        if(s_estado != MAG_EM_EXAME) return false;
    }

    if(!enviaCmd(MAG_CMD_EXAM_END)) return false;

    s_desdeFimMs    = 0;
    s_quadrosVistos = magProtoContagem()->quadrosExame;
    if(s_espera) armaEspera();

    /* Volta para PRONTO e nao para OCIOSO: a calibracao continua valendo, e
     * obrigar a recalibrar entre dois exames seguidos custaria 40 s por nada.
     * Quem quiser recalibrar tem o botao. */
    s_estado = MAG_PRONTO;
    return true;
}

/* As mudancas de estado cuja resposta "1" quer dizer "recusado, ocupado"
 * (secao 5). O 0xD2 fica de fora: ali "1" e "Gascal fase 1 concluida". */
static bool ehRecusa(uint8_t codigo, const char * txt, uint8_t n)
{
    if(n != 1u || txt[0] != '1') return false;
    return codigo == MAG_ECO(MAG_CMD_AQUECE)     ||   /* 0xD0 */
           codigo == MAG_ECO(MAG_CMD_AUTOCAL)    ||   /* 0xD1 */
           codigo == MAG_ECO(0xCAu)              ||   /* VVM */
           codigo == MAG_ECO(MAG_CMD_EXAM_START) ||   /* 0xDB */
           codigo == MAG_ECO(0xCCu)              ||   /* afericao */
           codigo == MAG_ECO(0xCDu)              ||   /* exame alternativo */
           codigo == MAG_EVT_LIVRE;                   /* 0xCF sem nada em curso */
}

void magProcessaRespostas(void)
{
    magResposta_t r;

    while(magProtoResposta(&r)) {
        if(r.codigo == MAG_RSP_DESCONHECIDO) {
            s_desconhecidos++;
        }
        else if(ehRecusa(r.codigo, r.texto, r.n)) {
            s_recusas++;

            /* "Nada em curso": nao libera (zerando, ele tambem poderia dizer
             * isso), mas no teto nao se diz que ele nao respondeu. */
            if(r.codigo == MAG_EVT_LIVRE && s_zeraMs > 0u) s_respondeuFim = true;

            /* A recusa do NOSSO inicio: dentro da janela e sem quadro nenhum
             * deste exame. O MAG esta ocupado, entao volta a esperar. */
            if(s_espera && r.codigo == MAG_ECO(MAG_CMD_EXAM_START) &&
               s_estado == MAG_EM_EXAME && s_desdeInicioMs <= MAG_RECUSA_JANELA_MS &&
               magProtoContagem()->quadrosExame == s_quadrosNoInicio) {
                s_estado         = MAG_PRONTO;
                s_inicioRecusado = true;
                armaEspera();
            }
        }
        else if(r.codigo == MAG_EVT_LIVRE && r.n == 1u && r.texto[0] == '0') {
            s_livres++;
            s_zeraMs      = 0;
            s_semResposta = false;
        }
        else if(r.codigo == MAG_ECO(MAG_CMD_ESTADO) && r.n >= 1u && r.n <= 2u) {
            /* "0".."16", tabela da secao 6. Outro texto nao e estado. */
            int32_t v = 0;
            bool ok = true;
            for(uint8_t i = 0u; i < r.n; i++) {
                if(r.texto[i] < '0' || r.texto[i] > '9') { ok = false; break; }
                v = v * 10 + (r.texto[i] - '0');
            }
            if(ok && v <= 16) s_estadoRemoto = v;
        }
    }
}

uint32_t magRecusas(void)       { return s_recusas;       }
uint32_t magLivres(void)        { return s_livres;        }
uint32_t magDesconhecidos(void) { return s_desconhecidos; }
int32_t  magEstadoRemoto(void)  { return s_estadoRemoto;  }

void magTick(uint32_t dtMs)
{
    magProcessaRespostas();

    if(s_zeraMs > 0u) {
        if(dtMs >= s_zeraMs) { s_zeraMs = 0; s_semResposta = !s_respondeuFim; }
        else                 s_zeraMs -= dtMs;
    }

    /* O MAG FICOU EM EXAME, E NOS NAO (01/12/2026, achado da revisao). Sem isto,
     * um 0xCF perdido ou um reinicio nosso no meio do exame travava o aparelho:
     * todo inicio era recusado e desfeito, e so um 0xCF, que ninguem mandava,
     * o tiraria de la. Na espera o prazo nao recomeca: o teto e o teto. */
    if(s_desdeFimMs < UINT32_MAX / 2u) s_desdeFimMs += dtMs;
    {
        const uint32_t q = magProtoContagem()->quadrosExame;
        if(q > s_quadrosVistos && s_espera && s_estado != MAG_EM_EXAME &&
           s_desdeFimMs >= MAG_REENVIA_FIM_MS) {
            (void)enviaCmd(MAG_CMD_EXAM_END);
            s_desdeFimMs = 0;
            if(s_zeraMs == 0u) armaEspera();
        }
        s_quadrosVistos = q;
    }
    if(s_estado == MAG_EM_EXAME && s_desdeInicioMs <= MAG_RECUSA_JANELA_MS)
        s_desdeInicioMs += (dtMs > MAG_RECUSA_JANELA_MS) ? MAG_RECUSA_JANELA_MS + 1u : dtMs;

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
