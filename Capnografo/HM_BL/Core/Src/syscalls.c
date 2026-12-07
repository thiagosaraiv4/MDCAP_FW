/**
 * @file syscalls.c
 * @brief Os oito stubs de sistema que a libnosys forneceria — e reclamaria.
 *
 * ─── por que este arquivo existe ───────────────────────────────────────────
 *
 * O firmware nao tem sistema de arquivos nem console: ninguem chama read(),
 * write(), close(). Mas a libc precisa que esses simbolos EXISTAM para linkar,
 * e quem os fornecia era a `libnosys` -- que os fornece COM UM AVISO cada:
 *
 *     warning: _close is not implemented and will always fail
 *
 * Sao oito, e eles nao atrapalhavam nada... ate 01/09/2026, quando o build
 * rodou dentro do STM32CubeIDE pela primeira vez e a IDE anunciou
 *
 *     Build Failed. 8 errors, 15 warnings.
 *
 * COM O BINARIO PRONTO E CORRETO ao lado. O analisador de saida do CDT le a
 * linha que o `ld` imprime antes de cada aviso --
 *
 *     ld.exe: ...libc_nano.a(libc_a-closer.o): in function `_close_r':
 *
 * -- e classifica `arquivo: in function X:` como ERRO. Oito avisos, oito
 * "erros". Nenhum deles e erro: `grep "error:"` no log inteiro da zero, e o
 * .elf sai com o mesmo tamanho do build por linha de comando.
 *
 * Isso importa mais do que parece. Quem abre o projeto pela primeira vez ve
 * "Build Failed" e conclui que o pacote esta quebrado -- e vai procurar
 * defeito onde nao ha, possivelmente por horas. Definir os stubs aqui e o
 * arranjo que os proprios projetos gerados pelo CubeIDE usam.
 *
 * Os oito abaixo sao os que a libnosys reclamava. O comportamento deles nao
 * muda: continuam devolvendo erro, como antes. O que muda e o silencio.
 *
 * ─── e o _sbrk, desde 26/11/2026 ───────────────────────────────────────────
 *
 * Aqui havia um aviso "NAO acrescente _sbrk", dizendo que o do linker script
 * ja era usado e que o heap carregava o pool do LVGL. As duas coisas estavam
 * erradas (auditoria de 30/10/2026): o linker script nao define _sbrk -- ele
 * vinha da libnosys, SEM LIMITE, subindo de `end` em direcao a pilha (P-20) --
 * e o pool do LVGL e um vetor estatico na .bss, que nao passa pelo _sbrk.
 *
 * O firmware nao usa o `malloc` da newlib. Ele so continua no binario porque
 * o snprintf e o mktime o referenciam em caminhos que este codigo nao toma
 * (buffer que cresce, variavel TZ); medido no kit em 26/11, o heap ficou em
 * 0 B. O _sbrk abaixo transforma essa constatacao em regra: QUALQUER pedido
 * cai em falta (g_falta = 8), em vez de crescer calado ate a pilha. Depois
 * do BSP_LED_Init e do LCD no main(), a falta e visivel: tela vermelha e LEDs
 * alternando. Antes deles (construtores globais, comeco do main) a placa so
 * para, e o 8 se le por SWD -- igual a um HardFault no mesmo ponto. Um
 * `malloc` acidental vindo no futuro aparece na primeira chamada, na
 * bancada, e nao como corrupcao rara.
 *
 * Efeito no mapa: sem o _sbrk da libnosys, ninguem mais referencia `end`,
 * e o PROVIDE do linker script deixa de defini-lo. Para achar o fim da .bss
 * use `__bss_end__` (ou `_ebss`).
 */

#include <errno.h>
#include <stddef.h>
#include <sys/stat.h>
#include <sys/types.h>

#include "main.h"   /* HmblSbrkRecusado */

/* Prototipos proprios (MISRA 8.4, 07/12/2026): quem chama e a newlib, pelo
 * nome, e o <unistd.h> dela so os declara sob guardas que este build nao
 * liga. Mesmo motivo do _sbrk, mais abaixo. */
int _close(int arquivo);
int _fstat(int arquivo, struct stat * st);
int _getpid(void);
int _isatty(int arquivo);
int _kill(int pid, int sinal);
int _lseek(int arquivo, int posicao, int origem);
int _read(int arquivo, char * destino, int tamanho);
int _write(int arquivo, char * origem, int tamanho);

int _close(int arquivo)
{
    (void)arquivo;
    return -1;
}

int _fstat(int arquivo, struct stat * st)
{
    (void)arquivo;
    /* S_IFCHR, e nao zero: e o que a newlib espera de um descritor que nao e
     * arquivo regular. Com zero, quem chamasse isattty/fseek poderia tentar
     * posicionar num dispositivo de fluxo. */
    if(st != NULL) st->st_mode = S_IFCHR;
    return 0;
}

int _getpid(void)
{
    /* 1 e nao 0: PID zero nao existe, e devolve-lo faria uma checagem
     * ingenua de "processo valido" falhar. Nao ha processo nenhum aqui, mas
     * o valor devolvido deve ao menos ser coerente. */
    return 1;
}

int _isatty(int arquivo)
{
    (void)arquivo;
    return 0;
}

int _kill(int pid, int sinal)
{
    (void)pid;
    (void)sinal;
    errno = EINVAL;
    return -1;
}

int _lseek(int arquivo, int posicao, int origem)
{
    (void)arquivo;
    (void)posicao;
    (void)origem;
    return -1;
}

int _read(int arquivo, char * destino, int tamanho)
{
    (void)arquivo;
    (void)destino;
    (void)tamanho;
    /* Zero significa fim de arquivo, e e o certo aqui: nao ha de onde ler, e
     * -1 faria a libc tratar como erro recuperavel e tentar de novo. */
    return 0;
}

int _write(int arquivo, char * origem, int tamanho)
{
    (void)arquivo;
    (void)origem;
    /* Devolve "escrevi tudo". Nao ha console; fingir sucesso evita que um
     * printf esquecido em codigo de depuracao trave o aparelho num laco de
     * repeticao. O byte nao vai a lugar nenhum, e e o esperado. */
    return tamanho;
}

/* Prototipo proprio: o <unistd.h> da newlib so o declara sob guardas que este
 * build nao liga, e o GCC 14 do ARM recusa funcao sem prototipo. */
void * _sbrk(ptrdiff_t incremento);

void * _sbrk(ptrdiff_t incremento)
{
    (void)incremento;
    /* Ate o _sbrk(0) do primeiro malloc (o nano-malloc o usa para achar o
     * comeco do heap) ja e um pedido: nao ha chamada inocente aqui. */
    HmblSbrkRecusado();

    /* Nao chega aqui (FaltaFatal nao volta). Fica a resposta que a newlib
     * espera de um _sbrk sem memoria, para o caso de alguem um dia trocar a
     * queda por um registro. */
    errno = ENOMEM;
    return (void *)-1;
}
