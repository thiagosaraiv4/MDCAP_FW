# Anexo A do DOC-SW-16: tabela de verificação MISRA C:2025

**Adotado em 08/12/2026** pelo Thiago, como RT: MISRA C:2025 no código próprio em C (item 52 da folha de 03/12, PEN-058). Esta tabela é o plano de verificação por diretriz (*Guideline Enforcement Plan*). Ela diz como cada uma das 223 diretrizes é verificada sem ferramenta paga e em que estado o código está hoje.

**Ainda não há declaração de conformidade.** Ela depende de três condições:

- ter o texto normativo, isto é, o PDF do MISRA C:2025, ainda não comprado;
- registrar os desvios;
- baixar ou desviar os achados abertos das regras Required.

As condições estão no DOC-SW-16, §5.

Gerado por `gerar-tabela.py` e `gerar-md.py`, em `D:\arquivo-capnografo\cppcheck\misra-2025\`. Para mudar a tabela, mude o gerador e gere de novo; não edite este arquivo à mão.

## Por que uma tabela e não uma ferramenta

O MISRA não pede uma ferramenta: pede um **plano de verificação por diretriz**, que o documento *MISRA Compliance:2020* chama de *Guideline Enforcement Plan*. Para cada diretriz, o plano diz:

1. como é verificada (compilador, ferramenta, busca, teste, revisão ou processo);
2. qual foi o resultado;
3. quais desvios foram aceitos e por quê.

Nenhuma ferramenta, nem paga, fecha todas as regras. As indecidíveis, como a "sem comportamento indefinido", não têm verificação automática completa. Por isso, mesmo com ferramenta, sobra revisão.

## Escopo

**Dentro:** o código próprio em C, ou seja, os arquivos `.c` e `.h` de `Application/App`, `Application/Commons`, `Core/Src` e `Core/Inc`.

**Fora:** o MISRA C não cobre estes arquivos, e é preciso declarar isso na auditoria.

- **Código próprio em C++:**
  - `app.cpp` e `powerManager.cpp`;
  - `Commons/*.hpp`;
  - `Application/Drivers/Rtc/Rtc.hpp`;
  - `Application/Library/String`, que é quem puxa o `malloc` (ver Dir 4.12).
  - A norma para esse código seria o MISRA C++:2023, e essa é uma decisão à parte.
- **Código de terceiros**, que o MISRA chama de *adopted code*:
  - LVGL, HAL, CMSIS, BSP, NemaGFX e a pilha USB da ST;
  - `Application/Fonts` e `Application/Devices`.
  - A classificação como terceiro precisa ser confirmada pelo autor de cada arquivo. Em 07/12, `Application/Drivers` estava marcado como de terceiros e não era.

## De onde vem a lista

- **Categoria, decidibilidade e escopo de análise:** vêm do *MISRA C:2025 Addendum 6*, publicado pelo próprio MISRA em março de 2025 e público. Ele traz as 223 diretrizes.
- **Conferência:** a tabela do CodeSonar e os anúncios de LDRA, Qt, Perforce, Parasoft e MathWorks. Dois levantamentos independentes chegaram aos mesmos 223 identificadores e às mesmas categorias.
- **Divergências entre as fontes:** nas regras 11.4, 11.11 e 15.5 a tabela usa a categoria dos fornecedores (Required, Required e Disapplied), e o ADD6 diz Advisory nas três. Elas estão marcadas como "categoria a confirmar". Só o texto do MISRA C:2025, que é pago, resolve essas três.
- **Assunto:** a coluna é um resumo nosso, não o texto normativo.

## As camadas de verificação

| Camada | O que é | Quando roda |
|---|---|---|
| GCC | Avisos do `arm-none-eabi-gcc` 14.3. **Erro** quer dizer que o compilador para em qualquer build. No `make`, desde 08/12, qualquer aviso no código próprio também para o build (`-Werror`, portão 1), e por isso "só no make" e "ambos" contam como erro no make. No build do CubeIDE, que não recebe o `WARN_PROPRIO` nem o `-Werror`, esses avisos não param nada. | todo build |
| cppcheck-MISRA | O complemento gratuito `misra.py` do cppcheck 2.19.1. Ele implementa o MISRA C:2012 com as emendas 1 e 2. Muitas checagens cobrem só uma fatia da regra, e a coluna Detalhe diz qual. | a cada mudança |
| cppcheck-núcleo | As checagens normais do cppcheck, como variável não inicializada, ponteiro nulo e índice fora do vetor. Cobrem sempre só parte da regra. | a cada mudança |
| Busca | `tools/misra-busca.py` (cópia em `busca-ausencias.py`) confirma que uma construção **não aparece** no nosso código, como `union`, `_Generic`, threads ou `ctype.h`. Se aparecer, o script sai com código 1. Ele também lista onde aparecem as construções que são desvio. | a cada commit |
| Teste | A bateria do simulador (1813 casos) e os testes de unidade (37). | a cada commit |
| Revisão | A lista de revisão, aplicada pelo revisor de cada mudança. | a cada mudança |
| Processo | Um documento ou registro de desvio no DOC-SW. | uma vez, e revisto a cada versão |

## Como ler as colunas

- **Verificação:** a camada que **sustenta** a diretriz.
  - **Ferramenta (para o build):** só onde o compilador dá erro. É a única classe que dispensa revisão.
  - **Ferramenta + revisão:** a ferramenta acha a maioria, e a revisão cobre o resto.
- **Estado:** o resultado hoje, no commit `cd47759`.
  - **ABERTO:** há achados na linha de base.
  - **0 achados:** a ferramenta não acusou nada, mas isso **não prova** conformidade enquanto a revisão não for feita.
  - **Desvio a registrar:** o código usa a construção de propósito, e falta o registro formal.
  - **Não verificado:** a diretriz só tem revisão, e a revisão ainda não foi feita.

**"Verificável" não é "cumprida".** Nenhuma regra Required com achado aberto pode entrar numa declaração de conformidade.

## Linha de base

- cppcheck 2.19.1 no commit `cd47759`, só nos arquivos `.c` próprios.
- Inclui `Application/Commons`, que ficou fora da base de 02/12.
- Duas configurações:
  - **Produto** (`HM_BL_DEMO=0`, `HM_BL_USB_ANDAIME=0`): 3823 achados do complemento.
  - **Demonstração** (`HM_BL_DEMO=1`): 3949 achados.
- O complemento cobre 129 das 223 diretrizes.
- A regra 15.5 não entra no estado: os fornecedores dizem que ela é Disapplied no C:2025, e o ADD6 diz Advisory (a confirmar). Sem ela, o produto tem 3341 achados.
- O complemento `misra.py` caiu em `perf_measure.c` (IndexError na regra 20.9) nas duas configurações, e esse arquivo não tem achados MISRA na base. O `rodar-base.sh` conta e lista os arquivos que caíram.
- As duas bases rodam uma de cada vez: rodadas juntas, em 08/12, a de demonstração ficou sem memória e perdeu 8 arquivos.

## Portões (desde 08/12/2026)

| Portão | Estado |
|---|---|
| `-Werror` no código próprio (`make`, `PORTAO=1` por padrão): qualquer aviso de `-Wall -Wextra` ou dos cinco do MISRA para o build | **ligado.** O controle negativo pegou uma variável sem uso em `Application/App` e um `-Wshadow` em `Application/Commons`. `make PORTAO=0` libera, só para emergência |
| `python tools/misra-busca.py` antes do commit, junto com a bateria | **ligado.** O controle negativo de 08/12 pegou as 6 sabotagens plantadas |
| cppcheck sem achado novo em relação à linha de base, por regra e por arquivo | **a fazer.** Falta o script de comparação; hoje se compara à mão com `base-produto/` |
| lista de revisão com as diretrizes marcadas como "Revisão" e "Teste + revisão" | **a fazer.** Ela depende do texto normativo para sair completa |

O build do CubeIDE, que é o do botão Run, **não tem os portões**. Por isso, antes do commit e da liberação, valem o `make` e o `misra-busca.py`.

## Limitações desta tabela

- O complemento segue a semântica de 2012. As emendas de 2025 às regras 11.3, 11.4 e 11.6 e à Dir 4.6 não estão verificadas.
- **Escopo das configurações:** o GCC e o cppcheck só veem a configuração analisada. As alternativas `QT_SIM`, `HM_BL_DIAG_LCD` e `HM_BL_MAG_PELO_USB` não passaram pela linha de base.
- **Mapa do GCC:** foi testado com casos pequenos no GCC 14.3. Nas regras 11.4 e 11.6, o aviso do GCC não pega nada no ARM de 32 bits, e por isso saiu da tabela.

## Arquivos (em `D:\arquivo-capnografo\cppcheck\misra-2025\`)

- **`gerar-tabela.py`:** gera `tabela-de-verificacao.csv` e `resumo.json`.
- **`gerar-md.py`:** gera este documento.
- **`busca-ausencias.py`:** a camada de busca. A versão em uso fica no repositório, em `tools/misra-busca.py`. O controle negativo foi refeito em 08/12, depois da reescrita: as seis sabotagens plantadas foram pegas.
- **`rodar-base.sh`:** a linha de base. Usa `CONFIG=...` para escolher a configuração.
- **`fontes/`:** o levantamento das 223 diretrizes, o ADD6 extraído e o CSV do CodeSonar.


## Resumo: como cada diretriz é verificada

| Verificação | Mandatory | Required | Advisory | Disapplied | Total |
|---|---:|---:|---:|---:|---:|
| Ferramenta (para o build) | 2 | 4 | 1 | 0 | 7 |
| Busca (construcao ausente) | 10 | 29 | 6 | 0 | 45 |
| Ferramenta + revisao | 10 | 107 | 28 | 0 | 145 |
| Teste + revisao | 0 | 2 | 0 | 0 | 2 |
| Revisao (com localizador) | 0 | 3 | 0 | 0 | 3 |
| Revisao | 0 | 5 | 8 | 0 | 13 |
| Processo | 0 | 2 | 0 | 0 | 2 |
| Processo (desvio) | 0 | 2 | 3 | 0 | 5 |
| Nao aplicada no C:2025 | 0 | 0 | 0 | 1 | 1 |
| **Total** | 22 | 154 | 46 | 1 | **223** |

## Resumo: estado hoje (commit cd47759)

| Estado | Mandatory | Required | Advisory | Disapplied | Total |
|---|---:|---:|---:|---:|---:|
| cumprida (o build para) | 2 | 4 | 1 | 0 | 7 |
| cumprida pela busca | 10 | 29 | 6 | 0 | 45 |
| ABERTO | 1 | 34 | 21 | 0 | 56 |
| 0 achados na ferramenta (não prova: falta a revisão) | 9 | 73 | 7 | 0 | 89 |
| desvio a registrar | 0 | 2 | 3 | 0 | 5 |
| nao verificado | 0 | 12 | 8 | 0 | 20 |
| nao se aplica | 0 | 0 | 0 | 1 | 1 |

## Tabela regra a regra

O assunto de cada linha é um resumo nosso, não o texto do MISRA. O texto normativo está no documento pago.

| Diretriz | Cat. | Decid. | Escopo | Assunto | Verificação | Estado | Métodos | Detalhe |
|---|---|---|---|---|---|---|---|---|
| Dir 1.1 | R | - | n/a | documentar comportamento definido pela implementação usado | Processo | nao verificado | processo | processo: documento dos comportamentos definidos pela implementacao (GCC ARM, newlib nano) |
| Dir 1.2 | A | - | n/a | minimizar o uso de extensões da linguagem | Processo (desvio) | desvio a registrar | cppcheck-MISRA; busca (inventario); processo | inventario: extensoes GNU: 6 escritas (__attribute__ aligned/section) e 3 pelas macros __ALIGN_BEGIN/__ALIGN_END da ST em usbd_desc.c; o __WEAK de app.h saiu em 08/12 / processo: DESVIO: lista das extensoes GNU usadas / complemento: so ?: binario e ({}) -- __attribute__ nao e visto / 2025: renumerada em 2025 (era Rule 1.2 em C:2023); regra convertida em diretiva |
| Dir 2.1 | R | - | n/a | código-fonte compila sem erros de tradução | Ferramenta (para o build) | cumprida (o build para) | GCC (erro) total | GCC: erro de compilacao |
| Dir 3.1 | R | - | n/a | código rastreável até requisitos documentados | Processo | nao verificado | processo | processo: rastreabilidade requisito -> codigo (DOC-SW) |
| Dir 4.1 | R | - | n/a | minimizar falhas em tempo de execução | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-nucleo; teste | nucleo: nullPointer, zerodiv, arrayIndexOutOfBounds, integerOverflow / teste: bateria do simulador (1813) e testes de unidade (37) |
| Dir 4.2 | A | - | n/a | documentar e isolar uso de assembly | Processo (desvio) | desvio a registrar | busca (inventario); processo | inventario: intrinsecos CMSIS: 6 usos (__NOP, __disable_irq, __DMB); startup_stm32u5g9xx.s / processo: DESVIO documentado: intrinsecos CMSIS e startup .s |
| Dir 4.3 | R | - | n/a | assembly encapsulado e isolado | Revisao (com localizador) | nao verificado | busca (inventario) | inventario: asm escrito a mao: 0; asm so via intrinsecos CMSIS e no startup .s isolado |
| Dir 4.4 | A | - | n/a | não deixar código comentado desativado | Revisao | nao verificado | - |  |
| Dir 4.5 | A | - | n/a | identificadores no mesmo espaço tipograficamente distintos | Revisao | nao verificado | - |  |
| Dir 4.6 | A | - | n/a | usar typedefs com tamanho e sinal explícitos | Revisao | nao verificado | - | 2025: mesmo número; emendada em 2025 (LDRA: tipos de ponto flutuante saíram do escopo) |
| Dir 4.7 | R | - | n/a | testar informação de erro retornada por funções | Revisao | nao verificado | - |  |
| Dir 4.8 | A | - | n/a | ocultar implementação de ponteiro para estrutura quando possível | Revisao | nao verificado | - |  |
| Dir 4.9 | A | - | n/a | preferir funções a macros tipo função | Revisao | nao verificado | - |  |
| Dir 4.10 | R | - | n/a | proteger cabeçalhos contra inclusão múltipla | Busca (construcao ausente) | cumprida pela busca | busca | ausente: .h sem guarda estrita (#ifndef/#define nas 2 primeiras linhas, #endif na ultima; #pragma once e guarda repetida recusados) |
| Dir 4.11 | R | - | n/a | validar argumentos passados a funções de biblioteca | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-nucleo; teste | nucleo: invalidFunctionArg, invalidFunctionArgBool / teste: testes de unidade nas bordas |
| Dir 4.12 | R | - | n/a | não usar alocação dinâmica de memória | Processo (desvio) | desvio a registrar | busca (inventario); processo | inventario: alocacao pelo LVGL: 667 chamadas (lv_*_create, lv_timer_create, lv_label_set_text) / processo: DESVIO: heap proprio do LVGL (LV_MEM_SIZE 512 KB) e malloc puxado por Library/String, snprintf e mktime; _sbrk recusa e cai em falta fatal |
| Dir 4.13 | A | - | n/a | funções de recurso chamadas na sequência adequada | Revisao | nao verificado | - |  |
| Dir 4.14 | R | - | n/a | validar valores vindos de fontes externas | Teste + revisao | nao verificado | teste | teste: casos com quadro invalido do MAG na bateria |
| Dir 4.15 | R | - | n/a | evidenciar tratamento de NaN e infinitos em ponto flutuante | Teste + revisao | nao verificado | teste | teste: casos com NaN/infinito nos calculos |
| Dir 5.1 | R | - | n/a | sem corrida de dados entre threads | Revisao (com localizador) | nao verificado | - | sem threads (busca); a concorrencia real e ISR x laco principal (UART4 do MAG, fila SPSC): revisar volatile e secoes criticas |
| Dir 5.2 | R | - | n/a | sem deadlock por ordem de travas | Busca (construcao ausente) | cumprida pela busca | busca | ausente: threads C11/RTOS |
| Dir 5.3 | R | - | n/a | sem criação dinâmica de threads | Busca (construcao ausente) | cumprida pela busca | busca | ausente: threads C11/RTOS |
| Rule 1.1 | R | D | unidade | respeitar sintaxe, restrições e limites de tradução | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | GCC (erro) parcial | GCC: erros do compilador (-Wpedantic daria mais) |
| Rule 1.3 | R | I | sistema | sem comportamento indefinido ou não especificado crítico | Ferramenta + revisao | ABERTO: nucleo 1 / 1 (o achado do nucleo e o mesmo falso positivo da 9.1 (general.c:492)) | cppcheck-nucleo; GCC (erro no make) parcial; teste | nucleo: uninitvar, nullPointer, zerodiv, shiftTooManyBits, integerOverflow / GCC: -Wsequence-point -Wuninitialized -Wstrict-aliasing -Wreturn-type / teste: bateria e testes de unidade |
| Rule 1.4 | R | D | unidade | não usar recursos emergentes da linguagem | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA | complemento (2012) acusa _Noreturn/_Atomic/_Generic/_Alignas, que em 2025 sao regidos por outras regras |
| Rule 1.5 | R | I | sistema | não usar recursos obsolescentes da linguagem | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | GCC (erro no make) parcial | GCC: -Wold-style-declaration; -Wold-style-definition a ligar |
| Rule 2.1 | R | I | sistema | sem código inalcançável | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-nucleo; GCC (erro no make) parcial | nucleo: unreachableCode, duplicateBreak / GCC: -Wswitch-unreachable |
| Rule 2.2 | R | I | sistema | sem operações sem efeito (código morto) | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA; cppcheck-nucleo; GCC (erro no make) parcial | nucleo: redundantAssignment, unreadVariable, constStatement / GCC: -Wunused-value / complemento: so +0, -0, *0, *1 literais |
| Rule 2.3 | A | D | sistema | sem declarações de tipo não usadas | Ferramenta + revisao | ABERTO: complemento 5 produto / 5 demo | cppcheck-MISRA; GCC (erro no make) parcial | GCC: -Wunused-local-typedefs |
| Rule 2.4 | A | D | sistema | sem tags não usadas | Ferramenta + revisao | ABERTO: complemento 2 produto / 2 demo | cppcheck-MISRA |  |
| Rule 2.5 | A | D | sistema | sem macros não usadas | Ferramenta + revisao | ABERTO: complemento 100 produto / 82 demo | cppcheck-MISRA; GCC a ligar parcial | GCC: -Wunused-macros |
| Rule 2.6 | A | D | unidade | sem rótulos não usados em função | Ferramenta (para o build) | cumprida (o build para) | GCC (erro no make) total | GCC: -Wunused-label (calado por __attribute__((unused))) |
| Rule 2.7 | A | D | unidade | sem parâmetros de função não usados | Ferramenta + revisao | ABERTO: complemento 2 produto / 1 demo | cppcheck-MISRA; GCC a ligar total | GCC: -Wunused-parameter (desligado por -Wno-unused-parameter; calado por __attribute__((unused))) |
| Rule 2.8 | A | D | sistema | sem definições de objeto não usadas | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | GCC (erro no make) parcial | GCC: -Wunused-variable -Wunused-but-set-variable |
| Rule 3.1 | R | D | unidade | sem sequências de abertura de comentário dentro de comentário | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA; GCC (erro no make) parcial | GCC: -Wcomment |
| Rule 3.2 | R | D | unidade | sem continuação de linha em comentário de linha | Ferramenta (para o build) | cumprida (o build para) | GCC (erro no make) total | GCC: -Wcomment |
| Rule 4.1 | R | D | unidade | sequências de escape octal/hex terminadas corretamente | Ferramenta + revisao | ABERTO: complemento 6 produto / 6 demo | cppcheck-MISRA |  |
| Rule 4.2 | A | D | unidade | não usar trígrafos | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA; GCC (erro no make) parcial | GCC: -Wtrigraphs |
| Rule 5.1 | R | D | sistema | identificadores externos distintos | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA | complemento: so variaveis, 63 caracteres |
| Rule 5.2 | R | D | unidade | identificadores no mesmo escopo distintos | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA | complemento: so variaveis e nomes de escopo |
| Rule 5.3 | R | D | unidade | identificador interno não esconde externo | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | GCC (erro no make) parcial | GCC: -Wshadow |
| Rule 5.4 | R | D | unidade | identificadores de macro distintos | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 5.5 | R | D | unidade | macros distintas de outros identificadores | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA | complemento: so variaveis e nomes de escopo |
| Rule 5.6 | R | D | sistema | nome de typedef único | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 5.7 | R | D | sistema | nome de tag único | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 5.8 | R | D | sistema | identificador de ligação externa único | Ferramenta + revisao | ABERTO: complemento 6 produto / 8 demo | cppcheck-MISRA |  |
| Rule 5.9 | A | D | sistema | identificador de ligação interna único | Ferramenta + revisao | ABERTO: complemento 114 produto / 116 demo | cppcheck-MISRA |  |
| Rule 5.10 | R | D | unidade | não declarar identificador ou macro reservados | Processo (desvio) | desvio a registrar | cppcheck-MISRA; busca (inventario); processo | inventario: identificadores reservados declarados: 12 (stubs da newlib em syscalls.c; struct _lv_display_t do LVGL em perf_measure) / processo: DESVIO: stubs _close/_read/_write/_sbrk exigidos pela newlib / complemento: so nomes da biblioteca padrao, nao _X / 2025: renumerada em 2025 (era Rule 21.2 em C:2023) |
| Rule 6.1 | R | D | unidade | campos de bits só com tipos apropriados | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 6.2 | R | D | unidade | campo de bits com sinal de um bit proibido | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 6.3 | R | D | unidade | campo de bits fora de união | Busca (construcao ausente) | cumprida pela busca | busca | ausente: union declarada |
| Rule 7.1 | R | D | unidade | não usar constantes octais | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 7.2 | R | D | unidade | sufixo u em constante sem sinal | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 7.3 | R | D | unidade | sufixo l minúsculo proibido | Ferramenta + revisao | ABERTO: complemento 104 produto / 104 demo | cppcheck-MISRA |  |
| Rule 7.4 | R | D | unidade | literal de string só para ponteiro const char | Ferramenta + revisao | ABERTO: complemento 2 produto / 2 demo | cppcheck-MISRA; GCC a ligar parcial | GCC: -Wwrite-strings |
| Rule 7.5 | M | D | unidade | argumento de macro de constante inteira adequado | Busca (construcao ausente) | cumprida pela busca | busca | ausente: INTn_C |
| Rule 7.6 | R | D | unidade | não usar macros de constante inteira mínima de tamanho | Busca (construcao ausente) | cumprida pela busca | busca | ausente: INTn_C |
| Rule 8.1 | R | D | unidade | tipos declarados explicitamente | Ferramenta (para o build) | cumprida (o build para) | cppcheck-MISRA; GCC (erro) total | GCC: -Wimplicit-int (erro no GCC 14) |
| Rule 8.2 | R | D | unidade | protótipos com parâmetros nomeados | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA; GCC a ligar parcial | GCC: -Wstrict-prototypes -Wold-style-definition |
| Rule 8.3 | R | D | sistema | declarações do mesmo objeto/função compatíveis | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-nucleo | nucleo: funcArgNamesDifferent, funcArgOrderDifferent |
| Rule 8.4 | R | D | unidade | definição externa precedida de declaração compatível visível | Ferramenta + revisao | ABERTO: complemento 12 produto / 13 demo | cppcheck-MISRA; GCC a ligar parcial | GCC: -Wmissing-prototypes -Wmissing-variable-declarations |
| Rule 8.5 | R | D | sistema | objeto/função externa declarado em um só arquivo | Ferramenta + revisao | ABERTO: complemento 3 produto / 3 demo | cppcheck-MISRA; GCC a ligar parcial | GCC: -Wredundant-decls |
| Rule 8.6 | R | D | sistema | identificador externo com exatamente uma definição | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 8.7 | A | D | sistema | evitar ligação externa se referenciado em uma só unidade | Ferramenta + revisao | ABERTO: complemento 266 produto / 298 demo | cppcheck-MISRA |  |
| Rule 8.8 | R | D | unidade | static em todas as declarações de ligação interna | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 8.9 | A | D | sistema | objeto definido no menor escopo (bloco) possível | Ferramenta + revisao | ABERTO: complemento 50 produto / 54 demo | cppcheck-MISRA |  |
| Rule 8.10 | R | D | unidade | função inline declarada static | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 8.11 | A | D | unidade | array externo com tamanho explícito | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 8.12 | R | D | unidade | valores implícitos de enumeração únicos | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 8.13 | A | I | sistema | ponteiro aponta para const quando possível | Ferramenta + revisao | ABERTO: nucleo 24 / 28 | cppcheck-nucleo | nucleo: constParameterPointer, constVariablePointer, constParameterCallback, constVariable |
| Rule 8.14 | R | D | unidade | não usar restrict | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 8.15 | R | D | sistema | alinhamento explícito consistente em todas as declarações | Busca (construcao ausente) | cumprida pela busca | busca | ausente: _Alignas (o alinhamento usado e __attribute__((aligned)), ver Dir 1.2) |
| Rule 8.16 | A | D | unidade | não usar alinhamento zero | Busca (construcao ausente) | cumprida pela busca | busca | ausente: _Alignas (o alinhamento usado e __attribute__((aligned)), ver Dir 1.2) |
| Rule 8.17 | A | D | unidade | no máximo um especificador de alinhamento | Busca (construcao ausente) | cumprida pela busca | busca | ausente: _Alignas (o alinhamento usado e __attribute__((aligned)), ver Dir 1.2) |
| Rule 8.18 | R | D | unidade | sem definições tentativas em cabeçalho | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | GCC (erro) parcial | GCC: -fno-common (padrao desde o GCC 10): definicao repetida vira erro de link / 2025: nova em 2025 |
| Rule 8.19 | A | D | unidade | sem declarações externas em arquivo-fonte | Revisao | nao verificado | GCC a ligar parcial; busca (inventario) | GCC: -Wnested-externs (so extern dentro de bloco) / inventario: extern em .c: 2 (power.c:23, stm32u5xx_it.c:175) / 2025: nova em 2025 |
| Rule 9.1 | M | I | sistema | não ler objeto automático antes de inicializar | Ferramenta + revisao | ABERTO: nucleo 1 / 1 (falso positivo triado em 02/12: general.c:492, daysInMonth() devolve 28..31 (LINHA-DE-BASE.md:77)) | cppcheck-nucleo; GCC (erro no make) parcial | nucleo: uninitvar, uninitdata / GCC: -Wuninitialized -Wmaybe-uninitialized |
| Rule 9.2 | R | D | unidade | inicializador de agregado entre chaves | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA; GCC (erro no make) parcial | GCC: -Wmissing-braces |
| Rule 9.3 | R | D | unidade | arrays não inicializados parcialmente | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 9.4 | R | D | unidade | elemento inicializado no máximo uma vez | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA; GCC (erro no make) parcial | GCC: -Woverride-init |
| Rule 9.5 | R | D | unidade | tamanho explícito com inicializador designado de array | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 9.6 | R | D | unidade | inicializador encadeado não mistura com designado | Revisao | nao verificado | - |  |
| Rule 9.7 | M | I | sistema | objetos atômicos inicializados antes de acesso | Busca (construcao ausente) | cumprida pela busca | busca | ausente: _Atomic/stdatomic |
| Rule 10.1 | R | D | unidade | operandos de tipo essencial apropriado | Ferramenta + revisao | ABERTO: complemento 18 produto / 19 demo | cppcheck-MISRA; GCC (erro no make) parcial | GCC: -Wint-in-bool-context -Wbool-operation |
| Rule 10.2 | R | D | unidade | tipo caractere só em soma/subtração adequadas | Ferramenta + revisao | ABERTO: complemento 3 produto / 3 demo | cppcheck-MISRA |  |
| Rule 10.3 | R | D | unidade | atribuição sem estreitar ou mudar categoria essencial | Ferramenta + revisao | ABERTO: complemento 19 produto / 19 demo | cppcheck-MISRA; GCC a ligar parcial | GCC: -Wconversion -Wsign-conversion (so -Wenum-conversion ativo) |
| Rule 10.4 | R | D | unidade | operandos aritméticos da mesma categoria essencial | Ferramenta + revisao | ABERTO: complemento 331 produto / 339 demo | cppcheck-MISRA; GCC (erro no make) parcial | GCC: -Wsign-compare |
| Rule 10.5 | A | D | unidade | cast para tipo essencial apropriado | Ferramenta + revisao | ABERTO: complemento 1 produto / 1 demo | cppcheck-MISRA |  |
| Rule 10.6 | R | D | unidade | expressão composta não atribuída a tipo mais largo | Ferramenta + revisao | ABERTO: complemento 2 produto / 2 demo | cppcheck-MISRA |  |
| Rule 10.7 | R | D | unidade | composta com operando mais largo convertida antes | Ferramenta + revisao | ABERTO: complemento 1 produto / 1 demo | cppcheck-MISRA |  |
| Rule 10.8 | R | D | unidade | cast de composta sem alargar ou mudar categoria | Ferramenta + revisao | ABERTO: complemento 36 produto / 39 demo | cppcheck-MISRA; GCC a ligar parcial | GCC: -Wbad-function-cast |
| Rule 11.1 | R | D | unidade | sem conversão entre ponteiro de função e outro tipo | Ferramenta + revisao | ABERTO: complemento 2 produto / 2 demo | cppcheck-MISRA; GCC (erro no make) parcial | GCC: -Wcast-function-type -Wincompatible-pointer-types |
| Rule 11.2 | R | D | unidade | sem conversão de ponteiro para tipo incompleto | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 11.3 | R | D | unidade | sem conversão entre ponteiros de objeto distintos | Ferramenta + revisao | ABERTO: complemento 2 produto / 2 demo | cppcheck-MISRA; GCC a ligar parcial | GCC: -Wcast-align=strict / complemento: semantica 2012; emenda de 2025 (intptr_t) nao verificada / 2025: mesmo número; emendada em 2025 (Perforce: passa a cobrir família intptr_t) |
| Rule 11.4 | R | D | unidade | sem conversão entre ponteiro de objeto e tipo aritmético | Ferramenta + revisao | ABERTO: complemento 52 produto / 61 demo | cppcheck-MISRA | complemento: misra_11_4 + misra_11_7 (absorvida em 2025) / categoria a confirmar: ADD6 diz Advisory; Parasoft, MathWorks e CodeSonar dizem Required / 2025: revisada em 2025: Advisory->Required (Parasoft, MathWorks, CodeSonar); título ampliado a tipo aritmético, absorvendo a antiga 11.7 (inferido). ADD6 e SciTools ainda dizem Advisory |
| Rule 11.5 | A | D | unidade | evitar conversão de void* para ponteiro de objeto | Ferramenta + revisao | ABERTO: complemento 15 produto / 29 demo | cppcheck-MISRA |  |
| Rule 11.6 | R | D | unidade | sem conversão entre void* e tipo aritmético | Ferramenta + revisao | ABERTO: complemento 19 produto / 19 demo | cppcheck-MISRA | complemento: semantica 2012; emenda de 2025 (intptr_t) nao verificada / 2025: mesmo número; emendada em 2025 (Perforce: passa a cobrir família intptr_t) |
| Rule 11.8 | R | D | unidade | cast não remove const/volatile do apontado | Ferramenta + revisao | ABERTO: complemento 3 produto / 7 demo | cppcheck-MISRA; GCC a ligar total | GCC: -Wcast-qual |
| Rule 11.9 | R | D | unidade | NULL como única constante de ponteiro nulo | Ferramenta + revisao | ABERTO: complemento 11 produto / 16 demo | cppcheck-MISRA |  |
| Rule 11.10 | R | D | unidade | não usar _Atomic com void | Busca (construcao ausente) | cumprida pela busca | busca | ausente: _Atomic/stdatomic |
| Rule 11.11 | R | D | unidade | ponteiro não comparado implicitamente a NULL | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA (como Rule 14.4/Rule 10.1) | nova em 2025; achados aparecem como 14.4/10.1 do complemento quando o operando e ponteiro / categoria a confirmar: ADD6 e LDRA dizem Advisory; MathWorks, CodeSonar e SciTools dizem Required / 2025: nova em 2025 [categoria em conflito: MathWorks, CodeSonar e SciTools dizem Required; ADD6 (mar/2025) e LDRA dizem Advisory] |
| Rule 12.1 | A | D | unidade | precedência explícita com parênteses | Ferramenta + revisao | ABERTO: complemento 522 produto / 537 demo | cppcheck-MISRA; GCC (erro no make) parcial | GCC: -Wparentheses |
| Rule 12.2 | R | I | sistema | deslocamento dentro da largura do tipo | Ferramenta + revisao | ABERTO: complemento 15 produto / 15 demo | cppcheck-MISRA; cppcheck-nucleo; GCC (erro no make) parcial | nucleo: shiftTooManyBits, shiftNegative / GCC: -Wshift-count-overflow -Wshift-negative-value |
| Rule 12.3 | A | D | unidade | não usar operador vírgula | Ferramenta + revisao | ABERTO: complemento 72 produto / 74 demo | cppcheck-MISRA |  |
| Rule 12.4 | A | D | unidade | constantes sem estouro sem sinal | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 12.5 | M | D | unidade | sizeof não aplicado a parâmetro array | Ferramenta (para o build) | cumprida (o build para) | GCC (erro no make) total | GCC: -Wsizeof-array-argument |
| Rule 12.6 | R | D | unidade | não acessar membros de estrutura atômica diretamente | Busca (construcao ausente) | cumprida pela busca | busca | ausente: _Atomic/stdatomic |
| Rule 13.1 | R | I | sistema | listas de inicialização sem efeitos colaterais | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 13.2 | R | I | sistema | valor da expressão independe da ordem de avaliação | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-nucleo; GCC (erro no make) parcial | nucleo: unknownEvaluationOrder / GCC: -Wsequence-point |
| Rule 13.3 | A | D | unidade | incremento/decremento isolado de outros efeitos | Ferramenta + revisao | ABERTO: complemento 28 produto / 30 demo | cppcheck-MISRA |  |
| Rule 13.4 | A | D | unidade | não usar resultado de atribuição | Ferramenta + revisao | ABERTO: complemento 28 produto / 28 demo | cppcheck-MISRA; GCC (erro no make) parcial | GCC: -Wparentheses |
| Rule 13.5 | R | I | sistema | operando direito de && e || sem efeitos colaterais | Ferramenta + revisao | ABERTO: complemento 1 produto / 1 demo | cppcheck-MISRA |  |
| Rule 13.6 | R | D | unidade | operando de sizeof sem efeitos colaterais | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 14.1 | R | I | sistema | contador de laço não é ponto flutuante | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 14.2 | R | I | sistema | laço for bem formado | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 14.3 | R | I | sistema | expressões de controle não invariantes | Ferramenta + revisao | ABERTO: nucleo 3 / 3 | cppcheck-nucleo; GCC (erro no make) parcial | nucleo: knownConditionTrueFalse, duplicateCondition / GCC: -Wtype-limits -Wtautological-compare |
| Rule 14.4 | R | D | unidade | condição de if/laço com tipo booleano essencial | Ferramenta + revisao | ABERTO: complemento 66 produto / 67 demo | cppcheck-MISRA |  |
| Rule 15.1 | A | D | unidade | não usar goto | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 15.2 | R | D | unidade | goto só para frente na mesma função | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 15.3 | R | D | unidade | rótulo do goto no mesmo bloco ou envolvente | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 15.4 | A | D | unidade | no máximo um break/goto de saída por laço | Ferramenta + revisao | ABERTO: complemento 1 produto / 1 demo | cppcheck-MISRA |  |
| Rule 15.5 | D | D | unidade | ponto único de saída ao fim da função | Nao aplicada no C:2025 | nao se aplica | cppcheck-MISRA | categoria a confirmar: ADD6 (mar/2025) diz Advisory; Perforce, Qt, MathWorks e CodeSonar dizem Disapplied / os 482 achados da base de produto (cd47759) nao contam / 2025: passou a Disapplied em 2025 (era Advisory); Perforce, Qt, MathWorks, CodeSonar; ADD6 ainda mostra Advisory |
| Rule 15.6 | R | D | unidade | corpo de laço/seleção sempre em bloco | Ferramenta + revisao | ABERTO: complemento 871 produto / 871 demo | cppcheck-MISRA; GCC (erro no make) parcial | GCC: -Wmisleading-indentation -Wempty-body |
| Rule 15.7 | R | D | unidade | cadeia if...else if termina com else | Ferramenta + revisao | ABERTO: complemento 14 produto / 14 demo | cppcheck-MISRA |  |
| Rule 16.1 | R | D | unidade | switch bem formado | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA; GCC (erro no make) parcial | GCC: -Wswitch-default -Wimplicit-fallthrough -Wswitch-unreachable |
| Rule 16.2 | R | D | unidade | rótulo de switch só no corpo direto | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 16.3 | R | D | unidade | cláusula de switch termina com break | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA; GCC (erro no make) parcial | GCC: -Wimplicit-fallthrough (aceita comentario fallthrough, a regra nao) |
| Rule 16.4 | R | D | unidade | switch com rótulo default | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA; GCC (erro no make) parcial | GCC: -Wswitch-default |
| Rule 16.5 | R | D | unidade | default primeiro ou último no switch | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 16.6 | R | D | unidade | switch com pelo menos duas cláusulas | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA | complemento: conta break/return, nao clausulas |
| Rule 16.7 | R | D | unidade | expressão de switch não booleana | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA; GCC (erro no make) parcial | GCC: -Wswitch-bool |
| Rule 17.1 | R | D | unidade | não usar recursos de stdarg.h | Ferramenta + revisao | ABERTO: complemento 5 produto / 5 demo | cppcheck-MISRA |  |
| Rule 17.2 | R | I | sistema | sem recursão direta ou indireta | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA; GCC (erro no make) parcial | GCC: -Winfinite-recursion / complemento: so recursao dentro de uma unidade |
| Rule 17.3 | M | D | unidade | sem declaração implícita de função | Ferramenta (para o build) | cumprida (o build para) ; falso positivo: __NOP do CMSIS; o GCC 14 da erro em declaracao implicita | cppcheck-MISRA; GCC (erro) total | GCC: -Wimplicit-function-declaration (erro no GCC 14) / achados do complemento em __NOP sao falso positivo; o GCC 14 da erro |
| Rule 17.4 | M | D | unidade | função não void retorna valor em todo caminho | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-nucleo; GCC (erro no make) parcial | nucleo: missingReturn / GCC: -Wreturn-type (nao avisa em main nem em static nao usada) |
| Rule 17.5 | R | I | sistema | argumento array com número adequado de elementos | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | GCC (erro no make) parcial | GCC: -Wstringop-overflow -Warray-parameter / 2025: mesmo número; possivelmente absorveu a antiga 17.6 (inferido, sem fonte explícita) |
| Rule 17.7 | R | D | unidade | valor de retorno não void deve ser usado | Ferramenta + revisao | ABERTO: complemento 415 produto / 444 demo | cppcheck-MISRA; GCC (erro no make) parcial | GCC: -Wunused-result (so funcoes marcadas) |
| Rule 17.8 | A | I | sistema | não modificar parâmetro de função | Ferramenta + revisao | ABERTO: complemento 21 produto / 21 demo | cppcheck-MISRA |  |
| Rule 17.9 | M | I | sistema | função _Noreturn não retorna | Busca (construcao ausente) | cumprida pela busca | busca | ausente: _Noreturn |
| Rule 17.10 | R | D | unidade | função _Noreturn com retorno void | Busca (construcao ausente) | cumprida pela busca | busca | ausente: _Noreturn |
| Rule 17.11 | A | I | sistema | função que nunca retorna declarada _Noreturn | Processo (desvio) | desvio a registrar | GCC a ligar parcial; processo | GCC: -Wsuggest-attribute=noreturn / processo: DESVIO candidato: FaltaFatal sem noreturn de proposito (o depurador ve a chamada) |
| Rule 17.12 | A | D | unidade | identificador de função só chamado ou com & | Revisao | nao verificado | - |  |
| Rule 17.13 | R | D | unidade | tipo de função não qualificado | Revisao | nao verificado | - |  |
| Rule 18.1 | R | I | sistema | aritmética de ponteiro dentro do mesmo array | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-nucleo; GCC (erro no make) parcial | nucleo: arrayIndexOutOfBounds, pointerOutOfBounds / GCC: -Warray-bounds -Wstringop-overflow |
| Rule 18.2 | R | I | sistema | subtração só entre ponteiros do mesmo array | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-nucleo | nucleo: comparePointers |
| Rule 18.3 | R | I | sistema | comparação relacional só entre ponteiros do mesmo objeto | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-nucleo | nucleo: comparePointers |
| Rule 18.4 | A | D | unidade | evitar +, -, += e -= em ponteiros | Ferramenta + revisao | ABERTO: complemento 17 produto / 17 demo | cppcheck-MISRA |  |
| Rule 18.5 | A | D | unidade | no máximo dois níveis de indireção | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA | complemento: fatia |
| Rule 18.6 | R | I | sistema | endereço de automático não sobrevive ao objeto | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-nucleo; GCC (erro no make) parcial | nucleo: returnDanglingLifetime, autoVariables / GCC: -Wreturn-local-addr -Wdangling-pointer |
| Rule 18.7 | R | D | unidade | não usar membro de array flexível | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 18.8 | R | D | unidade | não usar array de tamanho variável | Ferramenta (para o build) | cumprida (o build para) | cppcheck-MISRA; GCC (erro no make) total | GCC: -Wvla |
| Rule 18.9 | R | D | unidade | objeto temporário array não modificado nem acessado depois | Revisao | nao verificado | - |  |
| Rule 18.10 | M | D | unidade | sem ponteiro para tipo de array variável | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | GCC (erro no make) parcial | GCC: -Wvla |
| Rule 19.1 | M | I | sistema | sem atribuição/cópia entre objetos sobrepostos | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-nucleo; GCC (erro no make) parcial | nucleo: overlappingWriteFunction / GCC: -Wrestrict |
| Rule 19.2 | A | D | unidade | evitar union | Ferramenta + revisao | ABERTO: complemento 2 produto / 2 demo | cppcheck-MISRA |  |
| Rule 19.3 | R | I | sistema | membro de union lido só depois de escrito | Revisao (com localizador) | nao verificado | busca (inventario) | inventario: lv_style_value_t (union do LVGL) lida em guiSame.h:84 e :93 / a busca nao ve union que vem por typedef de terceiro / 2025: nova em 2025 |
| Rule 20.1 | A | D | unidade | include precedido só de diretivas ou comentários | Ferramenta + revisao | ABERTO: complemento 2 produto / 3 demo | cppcheck-MISRA |  |
| Rule 20.2 | R | D | unidade | sem caracteres proibidos em nome de cabeçalho | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 20.3 | R | D | unidade | include com nome de arquivo bem formado | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 20.4 | R | D | unidade | macro não define palavra-chave | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 20.5 | A | D | unidade | evitar #undef | Ferramenta + revisao | ABERTO: complemento 4 produto / 4 demo | cppcheck-MISRA |  |
| Rule 20.6 | R | D | unidade | diretivas não aparecem em argumentos de macro | Revisao | nao verificado | - |  |
| Rule 20.7 | R | D | unidade | parâmetros de macro entre parênteses na expansão | Ferramenta + revisao | ABERTO: complemento 4 produto / 4 demo | cppcheck-MISRA |  |
| Rule 20.8 | R | D | unidade | condição de #if/#elif resulta 0 ou 1 | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 20.9 | R | D | unidade | identificadores em #if definidos antes | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA; GCC (erro no make) parcial | GCC: -Wundef (so a configuracao compilada) / complemento e GCC so veem a configuracao analisada |
| Rule 20.10 | A | D | unidade | evitar operadores # e ## | Ferramenta + revisao | ABERTO: complemento 6 produto / 6 demo | cppcheck-MISRA |  |
| Rule 20.11 | R | D | unidade | parâmetro após # não seguido de ## | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 20.12 | R | D | unidade | parâmetro de # ou ## não expandido em outro uso | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 20.13 | R | D | unidade | linha com # é diretiva válida | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 20.14 | R | D | unidade | #else/#elif/#endif no mesmo arquivo do #if | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 20.15 | R | D | unidade | sem #define/#undef de nome reservado | Ferramenta + revisao | ABERTO: complemento 1 produto / 0 demo | cppcheck-MISRA | complemento: perde #define NULL sem corpo e #undef / o achado da base (__WEAK em app.h) foi corrigido em 08/12: o bloco saiu de app.h; a base e do cd47759 / 2025: renumerada em 2025 (era Rule 21.1 em C:2023) |
| Rule 21.3 | R | D | unidade | não usar malloc/free da stdlib | Busca (construcao ausente) | cumprida pela busca | cppcheck-MISRA; busca | ausente: malloc/calloc/realloc/free/aligned_alloc no codigo proprio / complemento: lista de 2012 (sem aligned_alloc); a busca cobre |
| Rule 21.4 | R | D | unidade | não usar setjmp.h | Busca (construcao ausente) | cumprida pela busca | cppcheck-MISRA; busca | ausente: setjmp/signal |
| Rule 21.5 | R | D | unidade | não usar signal.h | Busca (construcao ausente) | cumprida pela busca | cppcheck-MISRA; busca | ausente: setjmp/signal |
| Rule 21.6 | R | D | unidade | não usar E/S padrão de stdio | Ferramenta + revisao | ABERTO: complemento 40 produto / 40 demo | cppcheck-MISRA |  |
| Rule 21.7 | R | D | unidade | não usar atof, atoi, atol, atoll | Ferramenta + revisao | ABERTO: complemento 2 produto / 2 demo | cppcheck-MISRA |  |
| Rule 21.8 | R | D | unidade | não usar funções de término/ambiente da stdlib | Busca (construcao ausente) | cumprida pela busca | cppcheck-MISRA; busca | ausente: abort/exit/_Exit/quick_exit/atexit / complemento: lista de 2012 (inclui getenv, sem _Exit); a busca cobre |
| Rule 21.9 | R | D | unidade | não usar bsearch nem qsort | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 21.10 | R | D | unidade | não usar funções de data e hora | Ferramenta + revisao | ABERTO: complemento 10 produto / 10 demo | cppcheck-MISRA |  |
| Rule 21.11 | A | D | unidade | evitar tgmath.h | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA | 2025: existia no C:2012 como Required; virou Advisory até o C:2023; igual em 2025 |
| Rule 21.12 | R | D | unidade | não usar recursos de exceção de fenv.h | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA | 2025: existia no C:2012 como Advisory; virou Required até o C:2023; igual em 2025 |
| Rule 21.13 | M | I | sistema | argumento de ctype.h representável como unsigned char | Busca (construcao ausente) | cumprida pela busca | busca | ausente: ctype.h |
| Rule 21.14 | R | I | sistema | não usar memcmp para comparar strings | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 21.15 | R | D | unidade | memcpy/memmove/memcmp com ponteiros compatíveis | Ferramenta + revisao | ABERTO: complemento 4 produto / 4 demo | cppcheck-MISRA |  |
| Rule 21.16 | R | D | unidade | memcmp só com tipos adequados | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 21.17 | M | I | sistema | funções de string não acessam fora dos limites | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-nucleo | nucleo: bufferAccessOutOfBounds |
| Rule 21.18 | M | I | sistema | argumento size_t de string.h válido | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-nucleo | nucleo: bufferAccessOutOfBounds |
| Rule 21.19 | M | I | sistema | ponteiros de localeconv/getenv tratados como const | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 21.20 | M | I | sistema | ponteiro de getenv/strerror não reutilizado após nova chamada | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 21.21 | R | D | unidade | não usar system | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 21.22 | M | D | unidade | argumentos de tgmath.h com tipo apropriado | Busca (construcao ausente) | cumprida pela busca | busca | ausente: tgmath.h |
| Rule 21.23 | R | D | unidade | argumentos de tgmath.h com tipos coerentes | Busca (construcao ausente) | cumprida pela busca | busca | ausente: tgmath.h |
| Rule 21.24 | R | D | unidade | não usar gerador aleatório rand/srand | Busca (construcao ausente) | cumprida pela busca | busca | ausente: rand/srand |
| Rule 21.25 | R | D | unidade | ordenação de memória só sequencialmente consistente | Busca (construcao ausente) | cumprida pela busca | busca | ausente: _Atomic/stdatomic |
| Rule 21.26 | R | I | sistema | mtx_timedlock só com mutex de tipo adequado | Busca (construcao ausente) | cumprida pela busca | busca | ausente: threads C11/RTOS |
| Rule 22.1 | R | I | sistema | recursos obtidos dinamicamente sempre liberados | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-nucleo | nucleo: memleak, resourceLeak |
| Rule 22.2 | M | I | sistema | liberar só memória alocada dinamicamente | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-nucleo; GCC (erro no make) parcial | nucleo: doubleFree, mismatchAllocDealloc / GCC: -Wfree-nonheap-object -Wmismatched-dealloc |
| Rule 22.3 | R | I | sistema | arquivo não aberto simultaneamente para ler e escrever | Busca (construcao ausente) | cumprida pela busca | busca | ausente: FILE/fopen |
| Rule 22.4 | M | I | sistema | não escrever em fluxo aberto só para leitura | Busca (construcao ausente) | cumprida pela busca | busca | ausente: FILE/fopen |
| Rule 22.5 | M | I | sistema | não desreferenciar ponteiro para FILE | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 22.6 | M | I | sistema | não usar FILE após fechamento | Busca (construcao ausente) | cumprida pela busca | busca | ausente: FILE/fopen |
| Rule 22.7 | R | I | sistema | comparar EOF só com retorno não modificado | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 22.8 | R | I | sistema | zerar errno antes de função que o define | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 22.9 | R | I | sistema | testar errno após função que o define | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 22.10 | R | I | sistema | testar errno só após função que o define | Ferramenta + revisao | 0 achados (nao prova: falta a revisao) | cppcheck-MISRA |  |
| Rule 22.11 | R | I | sistema | thread unida ou desanexada uma única vez | Busca (construcao ausente) | cumprida pela busca | busca | ausente: threads C11/RTOS |
| Rule 22.12 | M | I | sistema | objetos de thread só pelas funções padrão | Busca (construcao ausente) | cumprida pela busca | busca | ausente: threads C11/RTOS |
| Rule 22.13 | R | D | unidade | objetos de thread com duração de armazenamento adequada | Busca (construcao ausente) | cumprida pela busca | busca | ausente: threads C11/RTOS |
| Rule 22.14 | M | I | sistema | objetos de sincronização inicializados antes do uso | Busca (construcao ausente) | cumprida pela busca | busca | ausente: threads C11/RTOS |
| Rule 22.15 | R | I | sistema | objetos de thread não destruídos antes do fim | Busca (construcao ausente) | cumprida pela busca | busca | ausente: threads C11/RTOS |
| Rule 22.16 | R | I | sistema | mutex travado sempre destravado pela mesma thread | Busca (construcao ausente) | cumprida pela busca | busca | ausente: threads C11/RTOS |
| Rule 22.17 | R | I | sistema | destravar ou esperar só mutex já travado | Busca (construcao ausente) | cumprida pela busca | busca | ausente: threads C11/RTOS |
| Rule 22.18 | R | I | sistema | mutex não recursivo não travado recursivamente | Busca (construcao ausente) | cumprida pela busca | busca | ausente: threads C11/RTOS |
| Rule 22.19 | R | I | sistema | variável de condição associada a um só mutex | Busca (construcao ausente) | cumprida pela busca | busca | ausente: threads C11/RTOS |
| Rule 22.20 | M | I | sistema | armazenamento específico de thread criado antes do uso | Busca (construcao ausente) | cumprida pela busca | busca | ausente: threads C11/RTOS |
| Rule 23.1 | A | D | unidade | seleção genérica só dentro de macro | Busca (construcao ausente) | cumprida pela busca | busca | ausente: _Generic |
| Rule 23.2 | R | D | unidade | seleção genérica sem efeitos colaterais na expressão controladora | Busca (construcao ausente) | cumprida pela busca | busca | ausente: _Generic |
| Rule 23.3 | A | D | unidade | seleção genérica com ao menos uma associação não default | Busca (construcao ausente) | cumprida pela busca | busca | ausente: _Generic |
| Rule 23.4 | R | D | unidade | associação genérica de tipo apropriado | Busca (construcao ausente) | cumprida pela busca | busca | ausente: _Generic |
| Rule 23.5 | A | D | unidade | seleção genérica sem conversão implícita de ponteiro | Busca (construcao ausente) | cumprida pela busca | busca | ausente: _Generic |
| Rule 23.6 | R | D | unidade | tipo essencial e padrão da controladora coincidem | Busca (construcao ausente) | cumprida pela busca | busca | ausente: _Generic |
| Rule 23.7 | A | D | unidade | expressão de seleção genérica avaliada uma vez | Busca (construcao ausente) | cumprida pela busca | busca | ausente: _Generic |
| Rule 23.8 | R | D | unidade | default primeiro ou último na seleção genérica | Busca (construcao ausente) | cumprida pela busca | busca | ausente: _Generic |
