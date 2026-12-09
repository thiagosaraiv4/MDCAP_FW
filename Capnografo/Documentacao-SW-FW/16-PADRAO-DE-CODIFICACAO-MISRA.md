# DOC-SW-16: padrão de codificação, MISRA C:2025

**Situação:** **adotado em 08/12/2026 pelo RT**: "vamos adotar o misra". Fecha a pergunta do item 52 da folha de 03/12 e da PEN-058. **Ainda não há declaração de conformidade:** as condições para fazê-la estão na §5.

Este documento atende à IEC 62304, 5.1.4: o plano declara padrões, métodos e ferramentas. O critério de aceitação das unidades (5.5.3) passa a incluir este padrão. O plano de verificação regra a regra é o **Anexo A** ([16-ANEXO-A-TABELA-MISRA-C2025.md](16-ANEXO-A-TABELA-MISRA-C2025.md), com o CSV ao lado).

## 1. Decisão

| | |
|---|---|
| Padrão | **MISRA C:2025**, a edição vigente, publicada em março de 2025 |
| Por que essa edição | É a atual, e a numeração é quase toda a do C:2012. Segundo os fornecedores de ferramentas, ela também deixa de aplicar (*Disapplied*) a regra do ponto único de saída (15.5), que sozinha soma 482 achados na linha de base de produto; o Addendum 6 ainda a lista como Advisory, e só o texto normativo confirma (§3, §7). Recomendação de engenharia, aceita pelo RT em 08/12 |
| Onde vale | Código próprio em C (§2) |
| Ferramentas | GCC 14.3 do CubeIDE, cppcheck 2.19.1 com o complemento MISRA gratuito, `tools/misra-busca.py`, a bateria do simulador e a revisão. **Nenhuma ferramenta paga** |
| Quem decide desvios | O RT, um a um (§6) |

## 2. Escopo

**Dentro:** os arquivos `.c` e `.h` de `HM_BL/Application/App`, `HM_BL/Application/Commons`, `HM_BL/Core/Src` e `HM_BL/Core/Inc`.

**Fora**, e assim deve ser declarado na auditoria:

- **Código próprio em C++:**
  - `app.cpp` e `powerManager.cpp`;
  - `Commons/*.hpp`;
  - `Application/Drivers/Rtc/Rtc.hpp`;
  - `Application/Library/String`.
  - O padrão para esse código seria o MISRA C++:2023, e essa é uma decisão à parte, ainda não tomada.
- **Código de terceiros**, que o *MISRA Compliance:2020* chama de *adopted code*:
  - LVGL, HAL, CMSIS, BSP, NemaGFX e a pilha USB da ST;
  - `Application/Fonts` (porte do stb_truetype) e `Application/Devices`.
  - Esse código entra pelo DOC-SW-06 (SOUP), e não por este documento.
  - Quem é terceiro se decide pelo autor de cada arquivo, não pela pasta. Em 07/12, `Application/Drivers` estava marcado como de terceiros por engano.
- **Arquivos gerados pela ST dentro de `Core`**, também *adopted code*, embora fiquem nas pastas do escopo: `system_stm32u5xx.c`, `stm32u5xx_hal_conf.h`, `mx66uw1g45g_conf.h`, `stm32u5g9j_discovery_conf.h` e `gt911_conf.h`. As ferramentas os analisam junto, e os achados neles não contam como violação do código próprio. Os arquivos de `Core` que o CubeMX gerou e que nós editamos, como `main.c`, `stm32u5xx_it.c` e `usbd_cdc_if.c`, ficam dentro. A classificação dos outros `usbd_*.c` fica para a revisão do escopo.

## 3. Documentos de referência

| Documento | Custo | Situação |
|---|---|---|
| MISRA C:2025 (as diretrizes, com o texto normativo) | pago. A loja do MISRA anuncia "a partir de £15", e o RT viu cerca de 45 € no checkout. A licença é individual, em nome de uma pessoa | **não adquirido.** Condição da §5 |
| MISRA C:2025 Addendum 6 | gratuito | usado: dele saem a lista das 223 diretrizes, a categoria, a decidibilidade e o escopo de análise |
| MISRA Compliance:2020 | gratuito | **baixar.** Define o que é conformidade: plano de verificação, desvios, recategorização e *adopted code* |
| MISRA C:2012 Permits | gratuito | **baixar.** São modelos de desvio prontos, para os desvios da §6 |

Os gratuitos estão em `misra.org.uk/publications/`. Baixar precisa do OK do RT, como todo download neste projeto.

Até o PDF ser comprado, o assunto de cada diretriz no Anexo A é um resumo nosso, montado a partir de fontes públicas. Ele não substitui o texto normativo.

## 4. Como cada diretriz é verificada

O Anexo A tem uma linha por diretriz. Em resumo, no commit de 08/12/2026:

| Verificação | Diretrizes |
|---|---:|
| Ferramenta que para o build (erro do compilador, ou `-Werror` no `make`) | 7 |
| Busca: a construção não existe no código próprio (`tools/misra-busca.py`) | 45 |
| Ferramenta (GCC ou cppcheck) mais revisão | 145 |
| Teste mais revisão | 2 |
| Só revisão (3 delas com a lista de onde olhar) | 16 |
| Processo, ou desvio a registrar | 7 |
| Não aplicada no C:2025 (15.5) | 1 |
| **Total** | **223** |

### Portões

Só os portões 1 e 2 estão ligados e têm controle negativo (08/12). O 3 e o 4 ainda são a fazer.

1. **`-Werror` no código próprio** (`HM_BL/Makefile`, `PORTAO=1` por padrão). Qualquer aviso de `-Wall -Wextra -Wshadow -Wswitch-default -Wimplicit-fallthrough -Wvla -Wundef` em `Application/App`, `Application/Commons` ou `Core/Src` para o build. O controle negativo pegou uma variável sem uso em `Application/App` e um `-Wshadow` em `Application/Commons`. `make PORTAO=0` só serve para emergência: compila em outra pasta (`build-sem-portao/`), para não misturar objetos com o build com portão, e o binário assim gerado não vai para o cliente.
2. **`python tools/misra-busca.py`**, que sai com código 1 se aparecer uma construção proibida ou um cabeçalho sem guarda de inclusão estrita (`#ifndef`/`#define` nas duas primeiras linhas, `#endif` na última). Com o `.map` como segundo argumento, ela confere também quem puxa o `malloc`: pela tabela de referência cruzada do `make` (`--cref`) e, no `.map` do CubeIDE, que não a tem, pela lista dos símbolos conhecidos. O controle negativo pegou as seis sabotagens plantadas.
3. **cppcheck sem achado novo** em relação à linha de base (`D:\arquivo-capnografo\cppcheck\misra-2025\base-produto`). Hoje a comparação é à mão; **falta o script**.
4. **Revisão**, com a lista das diretrizes marcadas como "Revisão". **Falta a lista completa**, que depende do texto normativo.

**O build do CubeIDE**, o do botão Run, **não tem os portões 1 a 3**. Por isso, antes do commit e da liberação, valem o `make` e o `misra-busca.py`, além da bateria.

## 5. Condições para declarar conformidade

Pelo *MISRA Compliance:2020*, conformidade quer dizer: toda diretriz Mandatory cumprida, e toda Required cumprida ou com desvio aprovado. Para chegar lá, falta:

1. **o texto normativo:** comprar o PDF do MISRA C:2025, que destrava a lista de revisão e as três categorias a confirmar (11.4, 11.11 e 15.5). A compra está na PEN-176;
2. **os desvios** da §6 decididos e registrados;
3. **as Required com achado aberto** baixadas ou desviadas: 34 na linha de base de produto. A conta usa a categoria dos fornecedores. Se a 11.4 for Advisory, como diz o Addendum 6, ficam 33. A 1.3 conta só pelo falso positivo da 9.1 (`general.c:492`). A 20.15 já foi corrigida no código em 08/12 e sai na próxima linha de base. As maiores:
   - 15.6, chaves obrigatórias: 871 achados;
   - 17.7, retorno ignorado: 415;
   - 10.4, mistura de tipos: 331;
   - 7.3, sufixo `l` minúsculo: 104;
4. **a revisão** das 20 diretrizes não verificadas: 16 só com revisão (3 delas com a lista de onde olhar), 2 com teste e revisão e 2 de processo;
5. **a revisão** das diretrizes "Ferramenta + revisão": o "0 achados" de uma ferramenta parcial não prova conformidade;
6. **os itens de processo** da §4 escritos (comportamentos definidos pela implementação, rastreabilidade);
7. **as configurações não analisadas:** a linha de base só viu produto e demonstração. `QT_SIM`, `HM_BL_DIAG_LCD` e `HM_BL_MAG_PELO_USB` ficaram de fora;
8. **os arquivos em que a ferramenta caiu:** o complemento do cppcheck cai em `perf_measure.c` (erro interno na regra 20.9), e esse arquivo fica sem análise MISRA;
9. **as emendas de 2025** às regras 11.3, 11.4 e 11.6 e à Dir 4.6, que o complemento, com a semântica de 2012, não verifica;
10. **o build do CubeIDE**, que não tem os portões: a liberação tem de sair do `make`, ou o CubeIDE tem de receber as mesmas opções.

Nenhuma violação Mandatory é conhecida: das 22, as duas que a ferramenta acusa são falsos positivos triados (Anexo A, regras 9.1 e 17.3). Isso não prova que as outras estão cumpridas, porque várias Mandatory são indecidíveis e dependem da revisão (item 5). As Advisory com achado não exigem desvio formal, mas os achados devem ficar registrados.

## 6. Desvios propostos

O RT decide cada um. Nenhum está aprovado.

| # | Diretriz | Uso | Justificativa proposta |
|---|---|---|---|
| D-1 | Dir 4.12 (sem memória dinâmica) | O LVGL aloca do próprio heap, de 512 KB: são 667 chamadas no código próprio. A newlib puxa o `malloc` pela `Library/String`, pelo `snprintf` e pelo `mktime` | O heap do LVGL é um pool fixo. O pico medido no kit foi de ~264 de 512 KB (bancada 9). O `_sbrk` recusa todo pedido e cai em falta fatal (`HmblSbrkRecusado`), então o `malloc` da newlib não tem como entregar memória |
| D-2 | Dir 1.2 (extensões da linguagem) | 6 usos escritos de `__attribute__`, `aligned` e `section` (`calCharts.c`, `splash.c`, `lvgl_port.c`, `main.c`), e 3 que chegam pelas macros da ST `__ALIGN_BEGIN`/`__ALIGN_END` em `usbd_desc.c`. O `weak` saiu: o `__WEAK` de `app.h` não era usado e foi removido em 08/12 | São necessários para o DMA2D e a GPU (alinhamento) e para o mapa de memória (seção). O compilador é fixo (GCC 14.3) |
| D-3 | Dir 4.2 (assembly documentado) | Intrínsecos do CMSIS em 6 lugares: `__disable_irq` (`main.c`, `stm32u5xx_it.c`), `__NOP` nos laços de espera e `__DMB` em `usbd_cdc_if.c`. E o `startup_stm32u5g9xx.s` | São asm encapsulado, fornecido pela ARM e pela ST, e não asm escrito a mão (Dir 4.3) |
| D-4 | Rule 5.10 (identificador reservado) | `_close`, `_read`, `_write`, `_sbrk` e outros, em `syscalls.c` | A newlib exige esses nomes |
| D-5 | Rule 17.11 (função sem retorno marcada como tal) | Ficam sem `noreturn` de propósito: `FaltaFatal` e quem só a chama, isto é, os tratadores `NMI_Handler`, `HardFault_Handler`, `MemManage_Handler`, `BusFault_Handler`, `UsageFault_Handler` e `SecureFault_Handler`, e as funções `HmblLvAssertFalhou` e `HmblSbrkRecusado` (todos em `stm32u5xx_it.c`). Fica também o `Error_Handler` de `main.c` | Assim a chamada fica um `bl`, e o depurador ainda mostra quem chamou (comentário em `stm32u5xx_it.c`) |

## 7. Recategorização

Nenhuma por enquanto, mas com uma ressalva: segundo os fornecedores, o C:2025 já deixa de aplicar a regra 15.5, e o Addendum 6 a lista como Advisory. Até o texto normativo confirmar, a tabela a trata como não aplicada; se for Advisory, os 482 achados passam a ser registrados, sem exigir desvio. As Advisory seguem Advisory. Rebaixar alguma, ou deixar de aplicá-la, fica para depois do texto normativo e é decisão do RT.

## 8. Em cada mudança de código

1. `make` nas configurações de sempre (portão 1).
2. `python tools/misra-busca.py` (portão 2).
3. A bateria do simulador e os testes de unidade, como antes.
4. Na revisão, conferir as diretrizes "Revisão" que a mudança toca. Código novo não pode aumentar os achados do cppcheck da regra nem do arquivo (portão 3).

## 9. Histórico

- **02/12/2026:** primeira linha de base do cppcheck, com 3.909 achados MISRA C:2012 em `DEMO=1`.
- **07/12/2026:**
  - os cinco avisos do GCC passaram a valer no código próprio, e os protótipos que faltavam foram escritos (`cd47759`). A regra 8.2 ficou cumprida; a 8.4 segue com achados abertos na linha de base;
  - a tabela regra a regra foi feita como proposta e revisada por três revisores adversariais.
- **08/12/2026:** o RT adotou o MISRA C:2025. Também nessa data:
  - entraram o `-Werror` no código próprio (com `PORTAO=0` compilando em `build-sem-portao/`) e o `tools/misra-busca.py`;
  - foram removidos o código morto `screenTemplateTask` e `lb_continue` e o bloco `__WEAK` sem uso de `app.h`, com binário idêntico;
  - a linha de base foi refeita no `cd47759`, com `Application/Commons`: 3.823 achados na configuração do produto (3.341 sem a 15.5) e 3.949 na de demonstração (3.456 sem a 15.5), rodadas uma de cada vez. Nas duas, só `perf_measure.c` ficou sem análise, porque o complemento caiu nele;
  - uma segunda revisão adversarial corrigiu a tabela e este documento. Entre as correções: a guarda de inclusão estrita na busca, a Dir 4.10 passada para a busca, os fatos dos desvios D-2, D-3 e D-5, o escopo dos arquivos da ST em `Core` e as condições da §5.
