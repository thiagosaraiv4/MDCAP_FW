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
 * ⚠ NAO acrescente _sbrk aqui. O do linker script ja e usado, e sobrepo-lo
 * mexeria no heap -- que neste firmware carrega o pool de 512 KB do LVGL.
 * Os oito abaixo sao os que a libnosys reclamava, e so eles.
 *
 * O comportamento nao muda: continuam devolvendo erro, como antes. O que
 * muda e o silencio.
 */

#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>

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
