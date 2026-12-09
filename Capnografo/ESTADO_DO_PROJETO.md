# Estado do projeto — Calorímetro Metabolix M1

> **Nome longo (08/12/2026, noite, com o kit; commitado e enviado, verificacao incompleta).** Com um nome de 49 letras, no kit, a barra de status, o cabeçalho do resultado e o Resumo diário quebravam a linha (`LV_LABEL_LONG_DOT` com altura automática quebra em vez de cortar). O Thiago achou demais o nome aparecer 3 vezes na mesma tela e aprovou a regra: **o nome aparece uma vez por tela**. Gravando com o gráfico deste exame, a barra diz só "gravando". Gravando com outro exame na frente, a barra mostra o nome encurtado e "- gravando". Sem gravar, no resultado e no gráfico, a barra fica vazia.
> - **Feito (commit do nome longo, enviado com o MISRA `37ba2e9`):**
>   - `guiFitTail` e `guiCurrentPage` (`guiNav.c/h`): encurtam o nome e deixam a cauda inteira (data, peso, "gravando");
>   - `statusPatientRefresh`, com cache, e o gancho `appStatusPatientRefreshForTest` (`app.cpp/h`);
>   - `calChartsViewIsLive`;
>   - `calResultsWhoFit`, que substitui `calResultsWhoText` (removida, sem chamador);
>   - Resumo diário;
>   - altura de uma linha em `lb_dEnergy`, na lista de exames (`rowLabel`/`rowMeta`) e em `lb_confirmName`;
>   - âncoras M1 (`auditoria-medios.py`) e C8 (`relogio.py`) atualizadas;
>   - controles novos `tools/controles/nome-longo.py` (L1 a L7).
> - **Verificado:**
>   - bateria sem janela com **1821 ok, 0 falhas** (8 casos `NOME-LONGO` novos, conferidos no registro);
>   - `--ancoras` com 582 sabotagens, nenhuma com problema;
>   - firmware nas 3 configurações, com `PORTAO` (`bancada-12\kit-0812\fw-nome-longo-2`), 5 avisos de terceiros;
>   - `unit.sh` com 37 casos e 0 falhas, `misra-busca.py` ok, `varre-controle.py` com total 0.
> - **Falta:**
>   - rodar os controles: `nome-longo.py` (interrompido na L1 pelo Thiago, sabotagem desfeita à mão e conferida), `auditoria-medios.py M1` e `relogio.py C8`;
>   - gravar no kit e olhar a barra, o resultado e o resumo;
>   - PEN-119 (busca de paciente com nome longo);
>   - ainda sem correção: `rowNote` e `rowValue` do `calCalib`.
>   - Commit e push autorizados pelo Thiago ("pode fazer os comits e push"), com os controles negativos ainda por rodar.
>
> Última atualização: **08/12/2026, MISRA C:2025 adotado** (`37ba2e9`) e nome longo; tudo enviado ao origin.
>
> O Thiago decidiu ("vamos adotar o misra"): **MISRA C:2025** no código próprio em C. O PDF das diretrizes (pago, licença individual) não foi comprado; sem ele não se declara conformidade.
>
> - **DOC-SW-16** (novo): decisão, escopo (o C++ e os terceiros ficam fora e declarados), documentos de referência, portões, condições para declarar conformidade e os desvios propostos D-1 a D-5, que esperam o RT. **Anexo A:** a tabela das 223 diretrizes (lista do *Addendum 6*, gratuito e oficial) com o método e o estado de cada uma; gerada em `D:\arquivo-capnografo\cppcheck\misra-2025\`.
> - **Portão 1:** `-Werror` no código próprio no `make` (`PORTAO=1`; `PORTAO=0` só em emergência). Para isso saiu o código morto `screenTemplateTask` (`screenTemplate.c`) e `lb_continue` (`testFlow.c`).
> - **Portão 2:** `tools/misra-busca.py`, que falha se aparecer `union`, `_Generic`, threads, `ctype.h`, `malloc` e afins, ou um `.h` sem guarda.
> - O build do CubeIDE (botão Run) não tem os portões: antes do commit, valem o `make` e a busca.
>
> **Verificado** (depois da segunda revisão adversarial, que também corrigiu a tabela, o DOC-SW-16, o 01-PLANO e o 00-INDICE): as três configurações com os mesmos sha256 de antes (`37839b75`, `6e6eeb7a`, `2314bf8b`; `bancada-12\sem-kit-0312\fw-portao-2`) e 5 avisos, todos de terceiros; o produto (`DEMO=0`, sem andaime USB) compila com `05eadc85`, e `PORTAO=0` dá o mesmo binário em `build-sem-portao/` sem tocar o `build/`. Controle negativo: variável sem uso em `Application/App` e `-Wshadow` em `Application/Commons` param o build; `PORTAO=2` aborta; a busca reescrita (guarda estrita, macros da ST, referência cruzada do `.map`) pegou 6 de 6 sabotagens e passa no produto com o `.map` (código 0). Linha de base do cppcheck no `cd47759` com `Application/Commons`, uma configuração por vez: 3.823 achados MISRA no produto (3.341 sem a 15.5) e 3.949 na demo; só `perf_measure.c` ficou sem análise (o complemento cai nele). 34 regras Required abertas pela categoria dos fornecedores (33 se a 11.4 for Advisory; a 20.15 já foi corrigida); nenhuma violação Mandatory conhecida. Bateria sem janela 1813 ok / 0 falhas (0 sumiram, 6 novos contra a referência de 1807); unidade 37/0; `varre-controle.py` 0.
>
> **Fica:** comprar o PDF (**PEN-176**, decisão do Thiago); os desvios D-1 a D-5 (DOC-SW-16 §6, decisão do Thiago); baixar os gratuitos *MISRA Compliance:2020* e *Permits* (com OK); o script do portão 3 (cppcheck sem achado novo); a lista de revisão; as condições da §5 do DOC-SW-16.

> Antes, **07/12/2026, avisos do GCC para o MISRA e protótipos, sem kit.** Sem commit; o `main` está 2 à frente do origin (`d4bca33`, `edf676c`).
>
> O Thiago pediu ("pode ligar os cinco avisos e corrigir os protótipos"):
>
> - O Makefile liga `-Wshadow -Wswitch-default -Wimplicit-fallthrough -Wvla -Wundef` (regras MISRA 5.3, 16.4, 16.3, 18.8 e 20.9) só para `Application/App`, `Application/Commons` e `Core/Src`.
> - Nessas compilações, os cabeçalhos da HAL e do USB da ST entram por `-isystem`. Só o `make`: o build do CubeIDE não recebe.
> - Protótipos: 21 `f()` viraram `f(void)` (regra 8.2). As funções sem protótipo ganharam um no cabeçalho (regra 8.4): `BoardShim_*`, `HmblGpuNaoRespondeu` e `HmblPainelDeFalta` em `main.h`, os tratadores de interrupção em `stm32u5xx_it.h` e os syscalls no próprio `syscalls.c`.
> - `#if defined(...)` no DMA2D de `stm32u5xx_it.c`. O parâmetro `hrtc` do `Rtc.hpp` virou `handle`: escondia o global de `main.h`. Quem achou foi a revisão, porque o primeiro Makefile punha `Application/Drivers` em `-isystem` e calava o aviso.
>
> **Verificado:** as três configurações com os 7 avisos de sempre e os MESMOS sha256 (`37839b75`, `6e6eeb7a`, `2314bf8b`; `bancada-12\sem-kit-0312\fw-misra-3`); a placa final compila; bateria sem janela 1813/0 (0 sumiram); testes de unidade 37/0. Controle negativo: um arquivo com as cinco infrações dispara os cinco avisos em `Application/App` e nenhum em `Application/Library`; o `hrtc` devolvido ao `Rtc.hpp` volta a dar `-Wshadow`. Dois revisores só de leitura: nenhum defeito nas assinaturas; o do `-isystem` foi corrigido. Medição em `D:\arquivo-capnografo\cppcheck\gcc-avisos\`. A adoção do MISRA (C:2025, recomendada) segue com o Thiago (item 52, PEN-058).

> Antes, **04/12/2026, segunda revisão do firmware, sem kit e sem MAG.** Sem commit (o `d4bca33` de 03/12 segue local, sem push).
>
> Dois revisores só de leitura conferiram contra o código antigo (`b89421d`) os 8 itens de firmware de 03/12. **Existiam:** PEN-112 (o mais importante: a placa final compilava sem falar com o MAG), PEN-117 (os quatro limites da referência do cilindro eram inalcançáveis pelo botão) e PEN-115. **Latentes:** 109, 111, 116 e 130. **Não era defeito:** 169 (as 18 combinações dão o mesmo de antes).
>
> **Corrigido a partir da revisão:**
>
> - PEN-111: o exame que grava não é mais cortado pelo tamanho (um `size()` atrasado, como FatFS sem `f_sync`, esconderia amostras).
> - PEN-115: o remover é tentado duas vezes, e os três caminhos de descarte passam por `descartaGravacao()`, que guarda o id em `examFlowDescarteQueFicou()`. O que a tela mostra é a decisão 61.
> - PEN-169: `EXAM_STATIC_ASSERT` para a máscara de 8 bits (conferido à mão: com a sabotagem o build falha).
> - PEN-112: a configuração da placa final (MAG pela UART4, sem o USB de andaime) compila com os 7 avisos e nenhum símbolo de USB (`bancada-12\sem-kit-0312\produto-sem-andaime`). Backlight e buzzer continuam presos a `HM_BL_BOARD_DK2`.
>
> **Fica:** PEN-109 não detecta o MAG congelado (o firmware numera os quadros dele): nova PEN-175. PEN-130: a placa final precisa de U5G9 com SMPS (sufixo Q) ou de `PWR_LDO_SUPPLY`, senão o firmware novo para no arranque. PEN-116: firmware antigo lendo o bloco MDCL perde os limites (falha segura, para as notas de liberação).
>
> **Verificado:** bateria sem janela **1813/0**; controles `pendencias-0312c.py` C1 a C6 pegos e as âncoras refeitas (M7, Z20, Z26, S115b); firmware em `bancada-12\sem-kit-0312\fw-final-4\` (D1-U0 `37839b75`, D0-U0 `6e6eeb7a`, D0-U1 `2314bf8b`, iguais ao `fw-final-3`: as mudanças da terceira rodada não geram código), 7 avisos. O `fw-final-2` ficou velho.
>
> **Terceira rodada (os mesmos dois revisores, sobre a árvore de trabalho):** PEN-111 resolvida; PEN-115 certa no código, mas os casos só cobriam o Abortar, e trocar o cadastro novo ou o início recusado de volta para `examStoreAbort()` passaria verde. Agora há um caso por chamador (controles C5 e C6). No começo o C6 passou verde: o caso lia o id 115 deixado pelo caso anterior, e foi corrigido com um descarte bom antes e a pré-condição `limpo`. PEN-169: o assert dependia de `EXAM_FINISHED` ser o último do enum; agora há a sentinela `EXAM_STATE_COUNT`. Conferido à mão numa cópia: com três estados depois de `EXAM_FINISHED` o build para no assert, e o original compila. O comentário da PEN-111 foi corrigido (a contagem é a do cabeçalho gravado, não a da RAM). **Fica para a decisão 61:** a marca do descarte tem uma vaga só, não sobrevive ao reset e nenhuma tela a mostra; o órfão aparece como "interrompido". A placa final (`produto-sem-andaime-4`) compila, 7 avisos, sem símbolo de USB (o único `usb` do `nm` é `StatusBar`).

> Antes, **03/12/2026, tarde e começo da noite, sem kit e sem MAG** ("faça as que dá pra fazer sem kit e mag e à noite fazemos com o kit"). **Commit local, sem push.**
>
> **Código** (casos na bateria e controles em `tools/controles/pendencias-0312b.py`, 37 de 37 pegos):
>
> - **PEN-109:** sequencial repetido não renova o enlace (só conta), e salto acima de `SENSOR_SALTO_MAX` ressincroniza sem somar perdidos. A revisão achou que o repetido saía antes de reavaliar o sinal ruim: corrigido (`reavaliaSinalRuim`, `sensors.c`).
> - **PEN-111:** arquivo menor que o cabeçalho conta só o que existe, e o CSV diz quantas amostras se perderam no fim.
> - **PEN-112:** chaves de placa em `Core/Inc/placa.h`, com `#error` para placa sem transporte do MAG. **PEN-130:** o arranque cai em `Error_Handler` se a escala de tensão ou a alimentação falharem.
> - **PEN-065:** testes de unidade em C puro (`tools/unit.sh`, `test/unit/`) e o controle deles (`tools/unit-controle-negativo.py`).
> - **Lote B:** PEN-115 a 117, 119, 120, 122, 127 a 129, 135, 136, 139, 141, 142 e 169. As partes que pedem decisão estão nas perguntas 58 a 63 da folha (`Folha de decisões 2026-12-03.md`, no cofre).
> - **Controles antigos:** sete âncoras refeitas (p25, r8, retomar, mag-validade, auditoria-medios, temas). A M16 (piso de heap) passava verde desde a rodada 1547, quando a folga subiu de ~40 KB para ~96 KB; foi refeita e agora é pega. O caso de preparação da PEN-129 falhou uma vez com a máquina lenta e passou a correr no relógio virtual.
>
> **Não feito:** o caso da PEN-142 ("nenhuma amostra sem paciente sai estável") passa por construção, e a guarda `janelaComPaciente` não tem caso próprio (anotado na PEN-142).
>
> **Verificado:** bateria sem janela **1807/0** (referência `D:\arquivo-capnografo\referencias\navtest-1807-revisao-0312-sem-janela.log`). Firmware nas três configurações com os 7 avisos de sempre (`bancada-12\sem-kit-0312\fw-final-2\`, D1-U0 `0a4e8421`, D0-U0 `256f4566`, D0-U1 `d245faeb`). **Nada disto foi visto no kit:** o roteiro da noite está no cofre (`Roteiro do kit 2026-12-03 noite.md`).

> Antes, **03/12/2026, madrugada, sem o kit** — **PENDÊNCIAS DO CLAUDE** ("vou sair e tirar o kit, pode seguir trabalhando"). Commit **`b89421d`**, enviado ao GitHub em 03/12 com o OK do Thiago ("pode fazer o push").
>
> **Código** (casos novos na bateria e controles em `tools/controles/pendencias-0312.py`, 6 de 6 pegos):
>
> - **PEN-088 (R16-14):** a pausa do som conta o tempo real. A tarefa do alarme (`app.cpp`) mede o intervalo com `lv_tick_get`, em vez de passar 100 ms fixos, e com o laço parado 1 s a pausa desconta 1 s. O pisca e os pulsos andam no máximo 100 ms por chamada (`alarms.c`), sem rajada depois da parada. `appAlarmTaskForTest` segue com 100 ms fixos; o caminho real é `appAlarmTaskRealForTest`.
> - **PEN-124:** o RQ dos gráficos é arredondado: no afastado do arquivo, no de 10 min ao vivo e na média do afastado sem arquivo. A média sem arquivo não tem controle: com o vivo já arredondado, a sabotagem passaria verde.
> - **PEN-118:** o topo do eixo da energia acompanha o degrau do total e volta a 25 kcal no exame novo.
> - **PEN-123:** o "último exame" da busca de paciente é o mais novo, mesmo sem hora.
>
> **Comentários e documentos** (três agentes, conferidos):
>
> - PEN-146 e PEN-170: comentários falsos em `examStore`, `i18n.h`, `perf_measure.h`, `lv_conf.h`, `.ld`, `calibration` e `demo_backends.c`. O diff só mexe em comentário.
> - PEN-147: o buraco da ECC cai no FB1 nas duas configurações.
> - PEN-152: o licRam (14.733 B) entrou no DOC-SW-04 §2.2.
> - PEN-153: a linha do RS-ARM-05.
> - PEN-148: `tools/LEIA-ME.md` posto em dia.
> - 43 capturas no lugar de 41 onde o texto fala no presente.
>
> **Revisão antes do commit** (dois agentes): achou o RQ ainda truncado no vivo e a falta de caso para o teto dos pulsos. Os dois foram corrigidos e controlados.
>
> **Verificado:** bateria sem janela **1729/0** (referência `mag4\navtest-base0312.log`, de 1715/0; o novo está em `mag4\navtest-pend0312.log`). Firmware nas três configurações com os 7 avisos (`bancada-12\pend0312\`, D0-U1 `057d9eb8`). **Nada disto foi visto no kit.**

> Antes, **03/12/2026, madrugada** — **BANCADA 12: RELÓGIO PELO CRISTAL** ("kit ligado", "pode fazer o 1 e o 2", "pode fazer a mudança"). **Visto no kit** com `1bd60a9` (`DEMO=0 MAG_USB=1`, MAG emulado pelo SWD), por toque do Thiago e leitura do SWD:
>
> - exame gravado e salvo;
> - janela "10 min";
> - pausa do som de 120,9 s no PC;
> - 0xCF e zeramento;
> - "sem data" na busca;
> - relógio pelos cinco campos.
>
> **Mudado:** `SystemClock_Config` (`main.c`) tira o PLL1 do MSI e o põe no HSE de 16 MHz (M=4, N=80, R=2, como no port de referência), e liga o CSS (`HAL_RCC_EnableCSS`). O `NMI_Handler` (`stm32u5xx_it.c`) chama `SystemCoreClockUpdate()` antes da falta. Sem isso, depois de o CSS passar o SYSCLK para o MSI, o LED piscaria 40 vezes mais devagar; o achado veio da revisão de dois agentes antes do commit. **Medido no kit:** a deriva caiu de +0,91 % para **+0,001 %** em 605 s; o `RCC` confirma HSE, CSS e PLL1 do HSE; tela normal, e o RTC não se perdeu. O pico do pool do LVGL foi **237 848 de 524 288 B (45,4 %)**, passando por todas as telas com exame. **Sem prova:**
>
> - a reação do CSS a uma falha do HSE, que não foi provocada;
> - o baud da UART4 com o MAG real;
> - o esgotamento do heap.
>
> O `main.c` fica fora da bateria, e o simulador não muda. Documentos postos em dia: DOC-SW-03, 07, 08, 10, 13 e 14, REVISAO-2026-10-16, AUDITORIA-CORE-APP, ROTEIRO-BANCADA-1, PRIMEIRA-GRAVACAO e o `HISTORICO_ALTERACOES.txt`. Painel: PEN-072, 073 e 087 em andamento. Cofre: `Sessões/2026-12-03 Bancada 12`. Builds e registros em `D:\arquivo-capnografo\bancada-12\`. O firmware final, com o NMI, está em `hse-nmi\` (D1-U0 `64721b04`, D0-U0 `63995cde`, D0-U1 `33412ce7`, os 7 avisos de sempre). O D0-U1 está gravado e verificado no kit; pelo SWD, `g_bootStep` 8, `g_falta` 0, e HSE, CSS e PLL1 do HSE no `RCC`.

> Antes, **02/12/2026, noite** — **PAINEL DE PENDÊNCIAS NO COFRE** ("vamos fazer o 5"). **A lista viva do que falta é agora `D:\arquivo-capnografo\MDI\Capnografo\Pendências.base`**: 174 notas `Pendências\PEN-nnn …`, uma por problema, juntando auditorias, revisões, bancadas e Decisões pendentes (dos 441 itens do levantamento; 49 já feitos estão em `Pendências\_fechadas-no-levantamento.md`). Cada nota tem `tipo`, `gravidade`, `quem` (Thiago 78, Claude 49, bancada 30, empresa 12, fornecedor do MAG 5), `estado`, `ids` e `proximo_passo`. **Ao fechar uma pendência:** `estado: "feito"`, `fechado_em` e uma linha no Histórico da nota com o commit. Sessão nova: ler este topo e depois a visão do painel que interessa. Gerador: `D:\arquivo-capnografo\trabalho\gera-pendencias.py`.

> Antes, **02/12/2026, tarde** — **LEVANTAMENTO E SEGUNDO LOTE** ("veja oq ficou de todas as auditorias…" e "pode fazer o comit e as alteraçoes que precisa do meu ok so nao apaga ainda os 13gb"). Levantamento de 441 itens (auditorias, cofre, `D:\arquivo-capnografo`, `C:\dev`, Área de Trabalho) em `D:\arquivo-capnografo\revisoes\levantamento-2026-12-02.txt`. **Achado conferido:** o alarme de calibração vencida (RS-ALM-12) nunca dispara no aparelho: o único chamador de `calFactorsMarkDone` fora da bateria é `calStore.c:189`, ao carregar o salvo; ligá-lo é decisão do RT (a calibração é cenográfica, P-14). **Feito:** `c2505d7` (o lote da manhã); depois, a hora recusada pelo RTC volta aos seletores (AUD-CORE-APP-036, `general.c`, com `Rtc::refusing()` só no simulador); caso do sino da barra pelo toque; comentários de `demo_backends.c` e `civilTime.h`; guias de entrega reescritos para o build de hoje (LEIA-PRIMEIRO, COMECE-AQUI, COMPILAR, LEIA-ME, UART §5/7/8/12); DOC-SW-01/04/10/11, cabeçalhos das auditorias e REVISAO-2026-10-16 postos em dia; `HISTORICO_ALTERACOES.txt` até 02/12; itens já feitos riscados no cofre. **Verificado:** bateria sem janela **1715/0** (`mag4\navtest-pend0212b.log`); **4 de 4 sabotagens pegas** (`tools/controles/pendencias-0212b.py`); T8 e T9 do `relogio-tela.py` (âncora nova) em `mag4\controles-relogio-T8T9.txt`; três firmwares com os 7 avisos (`bancada-12\pend0212b\`). Nada visto no kit. Os 13 GB de sobras seguem no D:, por pedido. Cofre: `Sessões/2026-12-02 Levantamento de pendências`.

> Antes, **02/12/2026** — **PENDÊNCIAS QUE SÓ PEDIAM O OK DO THIAGO** ("Pode fazer os que so precisa do meu ok"). O botão e as legendas da janela dos gráficos dizem o tempo que ela cobre (eram "10 min" a 30 e 60 s); a busca de paciente diz "sem data" (era 00/01/1900); o 0xCF sai depois de salvar (com a escrita falhando, o MAG seguia fora do exame); a pilha mínima passou a 16 KB; casos novos para VCO2, REE e FR, a prioridade do RQ, o teto da FiO2, e a pausa de 120 s, a validade de 24 h e a FiO2 de 60 % em número; `ufl-verbatim.py` e `sim-rodar.ps1` voltaram a funcionar; `controle-negativo.py` confere a bateria limpa antes de sabotar e aplica âncora de várias linhas em CRLF também nos controles de toque; os guias da UART descrevem o firmware de hoje; cppcheck 2.19.1 instalado, com linha de base em `D:\arquivo-capnografo\cppcheck\LINHA-DE-BASE.md` (36 avisos, nenhum defeito provável; 3.909 MISRA, ainda sem decisão de adotar). **Verificado:** bateria sem janela **1713/0** (19 casos novos; 5 renomeados); **19 de 19 sabotagens pegas** (`tools/controles/pendencias-0212.py`), depois da bateria limpa; três firmwares compilam e ligam com a pilha de 16 KB, com os 7 avisos de antes (`bancada-12\pend0212\`). Nada visto no kit. Cofre: `Sessões/2026-12-02 Pendências sem decisão clínica`.

> Antes, em **01/12/2026, noite** — **A TELA DE DATA E HORA NÃO INVENTA CAMPO, E O "REPETIR" RECUSADO DEVOLVE A TELA DO EXAME** (pedido do Thiago: "pode corrigir 1 e 2"). Os dois defeitos foram **reproduzidos no kit** antes: mudar só a hora, com o RTC em 01/01/2000, gravava 01/01/2026 e apagava o "Relógio sem hora"; e o "Repetir" recusado pelo MAG (defeito do `9180469`) deixava o encerrado com 0 kcal, sem o dia e com uma marca falsa. Agora, sem hora, hora, minuto, dia, mês e ano abrem em "--" e nada grava até os cinco; com hora, só o campo mexido muda, os seletores andam com o relógio e encostar sem mudar não grava. O recusado devolve energia, curvas, marcas, dia e o aviso de falha de gravação. **Verificado:** bateria sem janela **1699/0** (1662 mais 37; nenhum nome da referência sumiu); **45 de 45 sabotagens pegas** (38 novas, `tools/controles/relogio-tela.py`, e 7 antigas cujo trecho mudou; a T38, o segundo gravando sem hora, passou verde na primeira rodada e ganhou caso); três firmwares com os 7 avisos (`316c960b…`, `48943b52…`, `da254415…`, em `bancada-11\fix12\`); **no kit (`da254415…`), com o MAG emulado: confirmado pelo Thiago e por SWD**. Nunca com o MAG. A revisão independente achou um alto e três médios na primeira versão (dia 31 que virava 29 passando por fevereiro), corrigidos antes do kit. Antes disto, no mesmo dia: revisão ampla (28 agentes Sonnet) e verificação (5 no Opus 5.5), só de leitura, em `D:\arquivo-capnografo\revisoes\`. Cofre: `Sessões/2026-12-01 Relógio e Repetir recusado`. Sem push.

> Antes, em **01/12/2026, madrugada e manhã** — **O EXAME SEGUINTE ESPERA O MAG ZERAR** (pedido do Thiago: "pode implementar e fazer o commit, DEMO=1 fica como hoje"). "Repetir exame" e "Iniciar gravação" esperam o MAG terminar de zerar (0xF1 "0"; teto de 60 s com aviso); o botão diz "Aguarde, zerando"; início recusado (0xDB "1" até 5 s, sem quadro) desfaz a gravação, volta ao estado de antes e avisa; quadro de exame com o kit fora de exame reenvia o 0xCF. Só `DEMO=0`; no `DEMO=1` a função nem entra no binário. **Verificado:** bateria sem janela **1662/0** (1613 mais 49 "MAG zerando: …", nenhum nome sumiu); **42 de 42 sabotagens pegas** (`tools/controles/mag-zerando.py`); três firmwares com os 7 avisos (`DEMO=1` `09ec5451…`, `DEMO=0` `4e8dd904…`, `DEMO=0 MAG_USB=1` `bf863609…`, em `bancada-11\zerando-2\`). **Revisão independente:** 20 achados, 18 confirmados; os defeitos foram corrigidos (o pior era regressão minha: MAG preso em exame recusaria todo início) e oito lacunas de teste ganharam caso. **Limitação:** com a memória de 4 exames em RAM cheia, o início recusado já reciclou o mais antigo (R10). **Não verificado:** a tela no kit (desligado); ele ficou com o `74b86be2…`, a primeira versão, **anterior às correções da revisão**. Cofre: `Sessões/2026-12-01 Espera do zeramento do MAG`. Sem push.

> Antes, em **01/12/2026, madrugada** — **R3/R9 CONFIRMADO NO KIT: "REPETIR EXAME" COM O MAG ZERANDO GRAVA UM EXAME SEM DADO E NÃO AVISA A RECUSA.** O kit mandou CF às 23:59:25 e, 12,8 s depois, em ritmo normal de operador, CB. O emulador recusou (0xDB "1"); o kit seguiu em gravação até 00:00:16, 38 s sem nenhum quadro, e **não avisou que o MAG recusou**. **Na tela (Thiago): "--" e alarme aceso.** No kit, `s_recusas` 2 (o 0xDB "1" e o 0xF1 "1" do CF seguinte), `g_falta` 0. O resultado desse exame na tela não foi relatado. Os 60 s são do emulador: o zeramento real é pergunta em aberto; se ele passar dos ~13 s que se leva para repetir, o defeito aparece no uso normal. O botão da tela é "Repetir exame"; o "Novo exame" da inicial passa por cadastro e calibração. E, antes, com o zeramento de 5 s: exame de 38 quadros, 38 aceitos, e o **alarme não piscou (Thiago)**.

> Antes, em **30/11/2026, noite** — **O ALARME DE COMUNICAÇÃO NÃO PISCA MAIS NO EXAME NORMAL: O QUADRO DO MAG VALE 2,5 RESPIRAÇÕES, TETO DE 15 S** (decisão do Thiago). O quadro do MAG vale 2,5 respirações pela própria FR, nunca menos de 3 s nem mais de 15 s; em ritmo fixo seguem os 3 s. Ao iniciar um registro, o valor de antes deixa de valer (senão o último valor do exame anterior, talvez de outro paciente, entraria nas primeiras amostras). Código: `validoMs` em `sensorReading_t`, `sensors.c`, `magSensor.c`, `examFlow.c`. **Medido no kit por SWD** (`tools/mag-mede-enlace.py`, sem tocar na tela), mesmo emulador, dois firmwares: antigo (`681c0142…`), FR 12, caído **40 %** do tempo e queda em 3,0 s; novo (`11060859…`), **0 %** com FR 6, 12 e 20, e queda em 15,0, 12,5 e 7,5 s. **Verificado:** bateria sem janela **1613/0** (1591 mais 22 "validade MAG: …", nenhum nome sumiu); **10 de 10 sabotagens pegas** (`tools/controles/mag-validade.py`); os três firmwares com os 7 avisos (`DEMO=1` `06cba36d…`, `DEMO=0` `7a8fce18…`, `DEMO=0 MAG_USB=1` `11060859…`, em `bancada-11\validade\`). **Contrapartidas:** o MAG que para, ou a apneia, só acende "Sem comunicação" depois do prazo (era 3 s), e até lá o último valor fica na tela e entra nas amostras. Com FR 4 ou menos o alarme volta a piscar. Ao iniciar o registro o alarme fica aceso até a primeira respiração. **Não mudou:** fora do exame o MAG não manda nada e a tela segue "Sem comunicação" (R8, batimento 0xA0 não feito). **O kit está com o `11060859…` (`DEMO=0 MAG_USB=1`).** Sem push.

> Antes, em **30/11/2026** — **EMULADOR DO MAG NO KIT, SÓ PELO ST-LINK: 19 QUADROS DE EXAME, 19 ACEITOS.** Sem cabo na CN2 e sem adaptador, `tools/mag-por-swd.py` grava os bytes na fila `magRx` por SWD (OpenOCD, sem parar o núcleo) e deduz os comandos do `mag.c`; antes de escrever, confere a flash contra o ELF e exige o build `MAG_USB=1`. Kit com `MAG_USB-DEMO0` (`681c0142…`); o build pintado da bancada 10 saiu. Thiago viu na tela VO2 260, VCO2 220 e RQ 0,85 (quadros 0,26/0,22) e o **alarme de comunicação piscando entre as respirações** (R2/R7 da proposta, confirmado no kit). "Novo exame" vazio (R3/R9) **não reproduzido**: o kit não mandou CB depois do CF. **Achado novo:** VO2/VCO2 com 2 casas em L/min = degraus de 10 mL/min; com RQ real 0,85 e VO2 de 200 a 300, o RQ de um quadro vai de 0,81 a 0,885 e o Weir erra até 2,4 %. **Não provado:** UART4, CN1, USB e os bytes transmitidos. Roteiro e registro em `D:\arquivo-capnografo\bancada-11\`.

> Antes, em **27/11/2026** — **MAG PELA CN2, PARA O EMULADOR SEM ADAPTADOR (`make DEMO=0 MAG_USB=1`).** O Thiago perguntou se dava para simular o MAG falando com o kit "usando a outra usb". Dá: com `MAG_USB=1` o que o PC escreve na porta virtual da CN2 entra na fila `magRx` (a mesma da UART4) e os comandos ao MAG saem por ela; a UART4 nem sobe, para a fila seguir com um produtor só, e a cópia da CN2 fica desligada (devolveria os quadros ao emulador como comandos). O emulador (`tools/emulador-mag.py`, Python com pyserial) não mudou: só a porta. O Makefile recusa `MAG_USB=1` com `DEMO=1` ou `DIAG=1` e o nome errado `MAG_PELO_USB` (as três recusas conferidas). **Conferido:** os builds normais saíram **idênticos byte a byte** aos da bancada 11 (`5b46cd08…`, `c41aa5e0…`); o de bancada compila com os 7 avisos (`681c0142…`), e na desmontagem o `cdcReceive` chama `magRxPoe` e o `magUartInit` faz `magRxReset` → `usbCdcLigaMag` → `magSetTransport`. O `--teste` do emulador segue 7 de 7. **Não conferido:** nada no kit (ausente); bloco 3a novo no roteiro da bancada 11, com o build em `D:\arquivo-capnografo\bancada-11\MAG_USB-DEMO0\` e os endereços dele. Este modo NÃO prova a UART4 nem o CN1. Sem simulador: os dois arquivos são do `Core`.

> Antes, em **26/11/2026, noite** — **O PROTOCOLO DO MAG CHEGOU (B01.40) E A RECEPÇÃO FOI FEITA: FILA, LEITOR E BACKEND, NO SIMULADOR; O FLUXO COM O MAG REAL FICOU COMO PROPOSTA.** O Thiago recebeu do fornecedor o "Protocolo de Comunicacao Serial MAG - EVOG1", firmware B01.40 (PDF em `D:\arquivo-capnografo\mag4\`, fora do repositório), e pediu "faz 1 3 e 4"; à noite, "siga trabalhando e anotando tudo no obsidian". **1:** `ESPEC_INTERFACE_MAG4.md` ganhou a seção do B01.40 (o que respondeu, o que segue aberto, perguntas novas) e o `mag.h` os códigos reais; saíram as respostas F2/F3/FB/FE e o "pedir amostra" 0xEB, que não existem. **3:** a fila saiu do `mag_uart.c` para `App/magRx.c` (16 bits por posição, com **marca de corte** no lugar de byte com erro e no buraco de fila cheia); **byte com FE/NE/PE não entra mais**; o laço tem leitor próprio e a CN2 virou cópia por fila própria; o `DEMO=0` passou a instalar o backend do MAG, a memória em RAM e o tique de 500 ms (`sensoresBomba`, nos dois builds; o comentário que mandava tiquear na chegada de quadro foi corrigido). **4:** `App/magProto.c` lê o quadro de exame (9 campos, formato estrito, números em milésimos inteiros, sem `strtod`) e as respostas; `App/magSensor.c` converte L→mL e L/min→mL/min, marca `fault` com CO2 0,00 e ciclo não fechado, e usa **FiO2 suposta de 20,93 %, provisória (decisão do RT)**; o `mag.c` conta recusas, 0xF1, 0xE0 e o estado do 0xA0, **sem mudar o fluxo**. **Verificado:** firmware `DEMO=1` e `DEMO=0` com os 7 avisos; bateria **1591/0 sem janela** (de 1547: −3 do 0xEB, +47 "MAG B01.40: …", lista de nomes comparada); **9 de 9 sabotagens pegas** (`tools/controles/mag-b0140.py`). **Revisão independente** (3 lentes, verificador por achado): 11 achados, 10 confirmados. Corrigidos: o corte do ORE ia antes do byte bom (agora depois; conferido na desmontagem) e o espelho da CN2 perdia o que passava de 64 bytes por volta. Os outros oito (enlace de 3 s contra um quadro por respiração; nada fora do exame; fim de exame sem esperar o 0xF1; Autocal por relógio e sem 0xC0; recalibrar reinicia o relógio; piscina em RAM de ~4 h) estão em **`HM_BL/Docs/PROPOSTA-FLUXO-MAG-B0140.md`**, com as decisões do Thiago. **Não verificado:** a interrupção da UART4 (fora do simulador) e qualquer coisa com o MAG. Cofre: `Sessões/2026-11-26 Protocolo do MAG B01.40`. Depois: o `b440bbf` conferido em cópia limpa (binários idênticos nos dois builds) e com a bateria **1591/0** e a mesma lista de nomes; **`64beb49`: emulador do MAG no PC** (`tools/emulador-mag.py`, pelo adaptador USB-serial no CN1; `--teste` passa uma sessão inteira pelo nosso leitor compilado com o gcc, 7 de 7, e 3 sabotagens do emulador pegas). **Bancada 11 preparada** em `D:\arquivo-capnografo\bancada-11\ROTEIRO.md`: o que sobrou da 10, o fio no CN1 e o emulador no `DEMO=0`, com os endereços novos (`g_falta` em `0x201C79C8`). Sem push.

> Antes, em **26/11/2026, tarde** — **O `_sbrk` RECUSA E PARA (`g_falta` 8).** O Thiago perguntou se o `malloc` é usado e seguro; pedido "faz sim" à proposta de fechar o heap da newlib. O `_sbrk` agora é o de `HM_BL/Core/Src/syscalls.c`: qualquer pedido chama `HmblSbrkRecusado()` → `FaltaFatal(FALTA_HEAP_LIBC = 8)`, tela vermelha e LEDs alternando depois do `BSP_LED_Init`; antes dele a placa só para e o 8 se lê por SWD (igual a um HardFault ali). O aviso antigo "NÃO acrescente _sbrk aqui" estava errado (auditoria de 30/10): o `_sbrk` vinha da libnosys, sem limite. **Conferido:** os dois builds (`DEMO=1` e `DEMO=0`) com os 7 avisos; no `.map`, `_sbrk` vem de `syscalls.o` e a `libnosys.a(sbrk.o)` não entra; pela desmontagem, os seis chamadores de `_malloc_r` (todos da newlib) ficam fechados em operação: `snprintf` monta o FILE sem `__SMBF`, o `stderr` do `__assert_func` é sem buffer, o `TZ` não existe (sem `setenv`/`putenv`, `environ` vazio), o `ungetc` só vem do `sscanf` do ramo do `TZ`; os construtores globais não alocam. Três revisores independentes tentaram refutar e não acharam caminho (`D:\arquivo-capnografo\bancada-10\dis-sbrk1.txt`). **Não conferido:** a falta 8 acontecendo de fato; isso só na bancada (item K-SBRK no roteiro). Sem caso de bateria: o simulador não liga esse `_sbrk`. Efeito colateral: sem o `_sbrk` da libnosys, o símbolo `end` some do ELF (use `__bss_end__`); o `pinta_pilha.py` o referencia e por isso continua funcionando. O código 8 estava proposto para o `assert()` da newlib (R16-16, aberto): fica com o próximo livre. Achado à parte, antigo: o construtor global do `powerManager.cpp` chama `HAL_I2C_Mem_Read` antes do `HAL_Init` e recebe `HAL_BUSY` (o carregador fica "ausente"). Documentos: DOC-SW-01, 03 (RS-PLT-08), 06, 07 (P-20), 08 (gerado), 10 e 13 (tabela do `g_falta`).

> Antes, em **26/11/2026, madrugada** — **BANCADA 10: O `main` NO KIT, A PILHA MEDIDA (5.480 B) E O K15 PELO OLHO; E UMA AFIRMAÇÃO MINHA DE 25/11 ESTAVA ERRADA: O `malloc` DA NEWLIB NÃO SAIU DO BINÁRIO.** Roteiro e medidas em `D:\arquivo-capnografo\bancada-10\ROTEIRO.md`. Gravado no kit o build **pintado** do `main` `a5e5b80` (`DEMO=1`, o `main` mais a pintura da pilha no começo do `main()`, `pinta_pilha.py`; `.hex` SHA-1 `5365fb92…`); o `main` limpo (`a5e5b80-DEMO1`, `.hex` `c003eaaa…`, igual byte a byte ao build da árvore) e o `DEMO=0` estão guardados. Arranque sem falta (`g_falta` 0, `g_bootStep` 8). **K7, pilha: passou.** Lida por SWD: 5.476 B logo depois do arranque e **5.480 B** depois de um percurso completo do Thiago (cadastro, exame, os quatro gráficos ampliados, resultado com nitrogênio, Exames, Limites, Serviço, Licenças): o ponto mais fundo é a montagem das telas, e não o caminho dos gráficos; folga de 2,7 KB até o `_Min_Stack_Size` de 8 KB; a estimativa estática de 8.880 B é conservadora. **K15: passou pelo olho** ("não vi nada estranho"). O Thiago desligou o kit (modo remoto): **o kit ficou com o build pintado**; na volta, gravar o `main` e seguir K14, B1, B3 e K11. **Correção:** o `987d0ec` e cinco documentos diziam que o `malloc` da newlib tinha saído do binário com a `String`. Não saiu: `_malloc_r`, `free` e `_sbrk` seguem no ELF, referenciados pelo `snprintf` e pelo `mktime` (mapa de ligação; a auditoria de 30/10 já avisava). Medido no kit: o `_sbrk` não foi chamado (heap da newlib em 0 B). Corrigidos DOC-SW-01, DOC-SW-04 §2.1, DOC-SW-06 (duas linhas), o relatório e a nota do cofre; a mensagem do commit já enviado fica como está.

> Antes, em **25/11/2026, fim da noite** — **PACOTE 1.0.16 DO SIMULADOR** (`C:\dev\MetabolixM1_simulador_v1.0.16.zip`, 16.828.497 bytes, 23 arquivos, SHA-1 `be5d6840b906f6eea7de4bb695483df34e668ce1`). Pedido do Thiago depois de achar o tema que não gravava. Build release de uma cópia limpa do `main` `3b2148b` (`git archive` em `D:\arquivo-capnografo\trabalho\rel-1016`); `MetabolixM1.exe` 1.971.712 bytes, SHA-1 `fbac3696…`. Montagem `monta_pacote_1016.py`, auditoria `audita_pacote_1016.py` (log `auditoria-1016.log`): extraído pelo Explorador, 23 de 23 idênticos; diferem da 1.0.15 `-com-manual` só o exe e o `LEIA-PRIMEIRO.txt` (versão 1.0.16, bloco do manual, frase do tema que grava na hora e aparece ao reabrir; `3b2148b`); DLLs e PDF iguais. Da cópia extraída, PATH só do Windows, pasta vazia, `qoffscreen.dll` só na cópia de auditoria: bateria **1547/0**, nomes iguais aos da referência (`D:\arquivo-capnografo\referencias\navtest-1547-grava-ao-escolher-sem-janela.log`); sem `lv_assert.txt`. Capturas contra o exe da 1.0.15 tiradas do mesmo jeito: 43 contra 42 (a 43, teclado do nitrogênio, é nova); 7 mudaram, olhadas: a Manutenção do Serviço com os botões inteiros (`e9434ae`, bancada 9) e, nos gráficos, só o relógio. Entram também as revisões de 24/11 e o seletor de exames com a duração certa (`2fd0d3a`). O tema continua mudando só ao reabrir: o Thiago testou e pediu a troca ao vivo, como o idioma; estudado por três agentes e adiado por decisão dele ("certo vamos deixar assim"; cofre, `Sessões\2026-11-25 Tema que não gravava e pacote 1.0.16.md`). Sem tag. Os 11 commits de `7c63f77` a `b975d8c` foram ao GitHub em 25/11 a pedido do Thiago (`ec82a96..b975d8c`).

> Antes, em **25/11/2026, fim da noite** — **AJUSTES GERAIS GRAVAM AO ESCOLHER (`dcecb27`, sem push).** O Thiago testou o ZIP 1.0.15 `-com-manual` e achou a causa do que reclamavam: escolher o tema e fechar sem tocar em Voltar perdia a escolha, porque idioma, formatos e tema só iam a disco no Voltar (`general.c`). Opção 1, escolhida por ele: cada seletor grava na hora; o tema segue valendo no próximo arranque, como a tela avisa. Aplicar o tema na hora (reiniciar sozinho, ou repintar como o idioma) ficou para depois, e no kit depende do A-02 (ajustes em RAM). Verificado: o tema claro gravado abre certo no exe do ZIP pelo arranque normal (foto, sem toque: o acesso de controle da tela foi recusado); bateria sem janela **1547 ok / 0 falhas** (5 casos novos, um reinício por seletor); controles G1 a G5 pegos (`tools/controles/grava-ao-escolher.py`; na 1ª rodada o G4 passou verde e o caso foi refeito); sem caso: formato de data. Firmware `DEMO=1` 530.544 B, `DEMO=0` 528.336 B, os 7 avisos. Nada foi ao kit. O exe do ZIP não roda sem janela (só traz `qwindows.dll`): a tentativa abriu uma caixa de erro na tela do Thiago.

> Antes, em **25/11/2026, noite** — **GRUPO 1 SEM BANCADA: RELATÓRIO DE SW E FW EMITIDO, PILHA ANALISADA, COBERTURA MEDIDA, BQ24295 E `String` CORRIGIDOS.** Pedido do Thiago ("faz o 1", do que dá para fazer sem kit nem terceiros). Tudo no `main`, sem push: **`1c61017`** relatório de SW e FW, emissão de 25/11 (§3.6 com 11 a 25/11, resultados de 25/11, a fronteira do kit em §1.1, §6.1 e §6.6-bis, §7.5 "o que falta por quem destrava", conclusão; afirmações velhas varridas: "a atual não foi gravada", RS-232, 1262 verificações). **`8d16c2b`** `tools/pilha-pior-caso.py` sobre o `-fcallgraph-info=su` do GCC (o `.bin` sai idêntico): `main` 1.344 B, pior callback 3.668 B (`chartTapEvent` → `fillFromFile`, que tem 2.912 B de quadro), limite composto 8.880 B contra ~171 KB livres; 29 funções em recursão; 422 chamadas por ponteiro (`HM_BL/Docs/PILHA-PIOR-CASO-2026-11-25.md`); e o `getRegister()` do BQ24295 sem o `HAL_I2C_Mem_Write` de 0x01 (só `Mem_Read`). **`987d0ec`** tira a `String batt` do `powerManager.cpp`: sai do binário a `String` (**corrigido em 26/11:** o `malloc` da newlib NÃO saiu, ao contrário do que esta entrada e a mensagem do commit diziam; ele segue referenciado pelo `snprintf` e pelo `mktime`) (`DEMO=1` 530.496 B, `DEMO=0` 528.288 B, os 7 avisos de sempre). **`ea2a38d`** DOC-SW-04 §2.1, justificativa do pool do LVGL. **`41c54ec`** `tools/sim-cobertura.sh`: a bateria (1542/0 no build com `--coverage`) executa **96,9 % das linhas e 79,2 % dos desvios** de `Application/App`; achado: o `silenceEvent` (sino da barra) nunca é disparado pela bateria (`HM_BL/Docs/COBERTURA-BATERIA-2026-11-25.md`). DOC-SW-01 §11.1 e DOC-SW-06 em dia. **Nada disto foi ao kit** (ele segue com o `e9434ae`); BQ24295 e `String` só existem na placa do produto. **Não feito, com o motivo:** análise estática (o cppcheck não está instalado; instalar pede o OK do Thiago), padrão de codificação (escolha do RT; a proposta do DOC-SW-01 é MISRA C:2012 com desvios), teste de unidade isolado, e os backends de som e armazenamento (buzzer ou DAC e o meio de armazenamento estão em aberto). Proposta sem mudança: subir `_Min_Stack_Size` de 8 para 16 KB (hoje abaixo do limite composto). ESTADO: hashes do ZIP `-com-manual` na entrada abaixo corrigidos pelo disco.

> Antes, em **25/11/2026, tarde** — **MANUAL DO USUÁRIO.** Pedido do Thiago: um manual "como o da COSMED", com a função de cada botão, como informar a proteína e como desligar. Saiu `D:\arquivo-capnografo\manual-usuario\Manual-do-Usuario-Metabolix-M1.pdf` (17 páginas, fonte em `MANUAL-DO-USUARIO.html` na mesma pasta, capturas do percurso de hoje), e o ZIP `C:\dev\MetabolixM1_simulador_v1.0.15-com-manual.zip` (mesmo programa 1.0.15, PDF e um bloco no `LEIA-PRIMEIRO.txt`; o ZIP antigo ficou intacto). **Não há comando de desligar:** o `powerOff()` de `gui/power.c` não tem chamador, e a tecla do produto não está definida; o manual diz isso e o que acontece se desligar gravando (D-14). Decisão do Thiago: a tecla e se haverá "Desligar" na tela. `4ce2bfd`: captura 43, o teclado do nitrogênio, no percurso do simulador; bateria 1541/0. Nota no cofre: `Sessões\2026-11-25 Manual do usuário.md`. **Depois, versão do simulador:** `Manual-do-Simulador-Metabolix-M1.pdf` (17 páginas na versão final, sem o que só o aparelho tem), gerado do manual do produto por `gera-manual-simulador.py` na mesma pasta, com a tabela do que o simulador não faz (sem som, sem perda de conexão, brilho sem efeito, bateria fixa em 76 %, relógio do PC); o ZIP `-com-manual` foi refeito com ele (versão final: SHA-1 `041fbe195e26…`, 16.881.016 bytes, conferido no disco em 25/11). `2fd0d3a`: o seletor de exames dizia "106 amostras, 17 min 40 s" do embutido, que tem 56; agora sai do arquivo; controle S1 pego, bateria 1542/0; o `.exe` do ZIP 1.0.15 ainda tem o texto antigo. Enviado ao GitHub em 25/11 a pedido do Thiago (`02cbfba..ec82a96`, 12 commits).

> Antes, em **25/11/2026, madrugada, sessão autônoma depois da bancada 9** — **SESSÃO AUTÔNOMA DEPOIS DA BANCADA 9: O5 RETIRADO, A9, C-B3, B-3 E OS DOCUMENTOS D-11 A D-17 NO `main` DE `728dcd0` A `5f9312c`, SEM PUSH.** Pedido do Thiago ao sair: *"pode corrigir o REE que invade o kcal/d ... pode seguir fazendo tudo que precisar, não esqueça de registrar no obsidian"*. **O REE não invade:** antes de mexer, medi pixel a pixel nas três capturas do kit; os dígitos ocupam as linhas 111 a 138 e o "kcal/d" começa na 146 (8 px de folga). O que eu vi era artefato da minha ampliação com interpolação. Sem mudança de código; o5 retirado no roteiro, no ESTADO (`728dcd0`) e no cofre. **`154f2fc`:** A9 (três comentários: o MAG não é RS-232, o sequencial repetido não é detectado, o `sensorsInit` é chamado) e C-B3 (máximo, limite exato e RQ em centésimos, controles X1 a X4 de `disparo-fisiologico.py`). **`edf58e8`:** B-3, só o exame aberto se recupera pelo tamanho do arquivo, e o contrato do backend fica escrito em `examStore.h` (controles T1 e T2 de `recupera-tamanho.py`). **`5f9312c`:** D-11 a D-17 (DOC-SW-13 §4 com `g_falta`, tela vermelha e as medidas da bancada 9; DOC-SW-10; regras sem requisito; referências por nome; RS-ARM-02 sem "idem" e o gerador recusando "idem"; RS-IHM-02 e RS-PLT-02). Bateria **1539/0**; todos os controles novos pegos; firmware com e sem demonstração com os 7 avisos; rastreabilidade em dia. **Não gravado no kit:** ele foi desconectado antes; o kit está com o `e9434ae`, e o `.hex` do `5f9312c` está em `D:\arquivo-capnografo\bancada-9\5f9312c-DEMO1`. O o7 (pisca da alta 300/200) é o AUD-CORE-APP-019, já anotado no RS-ALM-01. **`7e997e6`:** B-7, a parte sem decisão: o bloco de limites com variável repetida é recusado, e o comentário do `count` deixa de prometer migração grátis (o bloco do firmware anterior é recusado inteiro; aceitar bloco menor é do RT). A primeira versão do caso copiava só o `var`, a recusa vinha da checagem de faixa, e o controle W1 passou verde; refeito com a entrada inteira, W1 pega. Bateria **1541/0**. **Falha intermitente:** numa rodada intermediária, a mesma árvore deu 1540/1 com "heap: sete ciclos de uso nao perdem memoria", e a seguinte 1541/0; não investigada. DOC-SW-08 §3 ganhou a linha de 25/11. O `.hex` do `7e997e6` está em `bancada-9\7e997e6-DEMO1` (SHA-1 `3edb3bd8…`), para gravar quando o kit voltar. Falta das revisões: C-B1, C-B2 (do RT), D-12 em parte (achados de 18/11 trazidos para o DOC-SW-10).
>
> Antes, em **25/11/2026, madrugada, com o Thiago no kit** — **BANCADA 9, BLOCO 2: PASSARAM K1, K2, K3, K6, K7 (pool), K9, K10 e K12; O K5 FALHOU (+0,95 %, P-45) E O K8 CONFIRMOU O RESÍDUO DO P-02.** Firmware `e9434ae` `DEMO=1` no kit; `.hex` e `.elf` de `DEMO=0` e `DEMO=1` guardados em `D:\arquivo-capnografo\bancada-9`. Detalhes e telas em `bancada-9\ROTEIRO.md`. **K5:** `uwTick` contra o relógio do PC em 15 min: o kit adianta **+0,954 %** (+8,6 s), contra o critério de 0,5 %. São ~13,7 min em 24 h, no `elapsedMs`, no `t_s` e no teto. A causa é o PLL1 do MSI; a correção prevista no P-45 é o PLL1 do HSE, sem mudança feita (decisão de bancada/RT). **K8:** PC inválido (`g_falta` 1), assert (7) e GPU presa (`g_gpu2dErro` 0x80000000) dão tela vermelha. A **IRQ sem tratador** (IRQ 49 pendurada) prende o núcleo no `Default_Handler`, para o `uwTick` e deixa a tela inicial **congelada com aparência normal**, sem vermelho: é o P-02 que só um watchdog pega (R-1, decisão do Thiago). **K9:** a média pisca 787 a 823 ms; a alta alterna 300/200 ms (ciclo de 500 ms, tique de 100 ms, o7). **K10:** sem sensores (o `be` de `sensors.c` trocado pelo gdb), alta "Sem comunicação" em ~3 s e "--" na inicial e na gravação, que segue. **K7:** o pool do LVGL chegou a ~264 de 512 KB; a pilha ficou pendente. **K12:** com `DEMO=0`, o enlace aparece caído desde o arranque. **Novas observações:** o5 (o REE "invadindo" o "kcal/d") **foi retirado depois**: medido pixel a pixel, há 8 px de folga, e a "invasão" era artefato da minha ampliação com interpolação; o8 ("--% do predito" sem leitura, "predito indisponível" com leitura). Falta do roteiro: K11, K14, K15, B1, B3, a pilha do K7 e o bloco 3 (fio no CN1). Sem commit de código.
>
> Antes, em **24/11/2026, noite, com o Thiago no kit** — **BANCADA 9: AS CORREÇÕES DE 24/11 NO KIT. PASSARAM E1 A E6 E O K6.** Gravado o `458ce35` com `DEMO=1` (`.hex` SHA-1 `defbd4b75d73…`, gravação verificada). Telas baixadas por SWD, roteiro único dos relatórios A, B, C e D e resultados em `D:\arquivo-capnografo\bancada-9\ROTEIRO.md`. Resultados: **exame ilegível** (B-1/B-2): o danificado e o de versão mais nova aparecem na lista, só apagam, a pergunta tem os campos "-", e o apagar libera a vaga; o mais novo danificado acende "Exame interrompido por reinício" sem hora, e o mais novo de versão maior não acende. **Ressalva:** na `DEMO=1` a conferência roda na abertura **antes** da semeadura, então `examFlowCheckInterrupted()` foi chamada pelo gdb (`ST-LINK_gdbserver -g`). **Restaurar padrões** (D-05): o primeiro toque só pergunta, Cancelar não muda nada byte a byte, Restaurar devolve limite e brilho 70. **Sinalização** (C-M4): alta vermelha (FiO2 acima do máximo, na monitoração), média âmbar, baixa azul fixa, sino de pausa com a faixa piscando. **Teto de 24 h** (K6): `elapsedMs` adiantado por SWD encerra sozinho, "Encerrado: limite de 24 h" na monitoração e "Teste encerrado às 24 h" na inicial, valores seguem ao vivo. **Não feito:** E7 (falha de gravação na RAM só depois de ~4 h). **Achado (o4):** no Serviço, os botões "Testar alarme" e "Zerar contadores" saem 18 px para fora do painel Manutenção (108 px com `pad_all` 12; botões em y 56 com 44 px), e o alvo útil deve ficar em ~26 px: anterior a 24/11, sem correção ainda. **Observações:** o texto do Restaurar não diz que o brilho volta (o1); `HM_BL_VERSION` fixo em "1.0.0" (o2); "Tempo ligado" sai do RTC e fica 0 sem hora (o3); o REE "1.867" encosta na unidade (o5); "nunca calibrado" depois do exame (o6, a confirmar). **Corrigido depois, a pedido do Thiago, em `e9434ae` (local, sem push):** painel Manutenção 108 → 126 px (o4); pergunta do Restaurar diz que brilho, volume, idioma e demais ajustes voltam e que calibração e exames ficam (o1), caixa 180 → 200; e um defeito achado ao ler o código: o Restaurar voltava o idioma ao português sem retraduzir as telas, agora chama `i18nRetranslateAll()`. A `sweepTouchSize` da bateria passa a descontar o recorte dos ancestrais (por isso não tinha pegado o o4). Bateria 1534/0; controles `servico-bancada9.py` V1 a V5 e `brilho.py` L1 a L7 pegos (o primeiro V2 passou verde e foi trocado); firmware com e sem demonstração com os 7 avisos. Gravado no kit (`DEMO=1`, `.hex` `85747c23…`): botões inteiros e texto novo conferidos na tela baixada por SWD; o idioma no kit não foi conferido. Ficam com o Thiago: o2 (versão) e o3 (tempo ligado).
>
> Antes, também em **24/11/2026, tarde, sessão autônoma** (kit fora do PC) — **QUATRO REVISÕES SEM BANCADA; AS CORREÇÕES ESTÃO NO `main` DE `a039fdc` A `458ce35`, SEM PUSH.** Pedido: *"pro projeto não ficar parado enquanto não consigo ir para bancada, rode agentes específicos para o que achar necessário ser revisado"*. Relatórios em `D:\arquivo-capnografo\revisoes-2026-11-24` (A protocolo do MAG, B persistência, C alarmes contra a 60601-1-8, D rastreabilidade 62304). Feito: `a039fdc` (casos de RS-IHM-11 e RS-ALM-10, guia do MAG, cadeia de risco); `026564c` (B-1/B-2: exame de cabeçalho ilegível aparece na lista como danificado ou de versão mais nova, só pode ser apagado, e o danificado conta como interrompido; documentos D-01 a D-10); `ae17463` (B-4: o simulador grava os blocos de configuração com `QSaveFile`); `d6d75b1` (D-06: caso de cada lado de cada limite de plausibilidade de RS-MED-03); `458ce35` (C-M4: cor da faixa e do sino por prioridade, sino da pausa, prioridade da FiO2 e do VO2). Bateria **1531/0**; controles novos `exame-ilegivel.py` I1 a I6, `gravacao-atomica.py` A1, `plausibilidade.py` P1 a P10, `alarme-sinalizacao.py` S1 a S6, `brilho.py` L7, todos pegos; âncoras dos 46 arquivos em dia. **Achado sobre o próprio teste:** o caso de D-05 em `a039fdc` comparava o vetor de limites consigo mesmo (`auto` de vetor C copia o ponteiro) e passava sempre; corrigido em `458ce35` com o controle L7. **Não codificado de propósito:** A3 (tirar o MAG PRONTO quando o enlace cai) depende de o MAG mandar quadros fora do exame; se não mandar, a correção força 40 s de autocalibração entre exames. Pergunta ao fabricante e ao RT. Também ficam para o RT a condição nova de mesma prioridade durante a pausa (C-M4), o bloco ausente depois de gravado (B-4) e as tags `v1.0.14`/`v1.0.15` (D-09): `Decisões pendentes.md` do cofre. Firmware não gravado no kit; o B-1/B-2 muda `examStore.c`, `examFlow.c` e telas e precisa de bancada. Falta: textos velhos de A9, baixos D-11 a D-17, B-3, B-7, C-B1 a C-B3. Os commits desde `0696043` foram ao GitHub em 24/11 com o OK do Thiago (`05a4c1f..7a66681`); sem tag.
>
> Antes, também em **24/11/2026, com o Thiago** — **PACOTE 1.0.15 DO SIMULADOR, PARA UM MÉDICO** (`C:/dev/MetabolixM1_simulador_v1.0.15.zip`, 16.074.305 bytes, 22 arquivos, SHA-1 `7f75c9ff83a9331956bd81146a7eb540c7b7aa6a`). Pedido: *"gere um zip com o simulador para mandar para um médico"*; primeiro com o texto curto (ZIP `f30a5777`, guardado em `D:/arquivo-capnografo/pacotes`), depois, a pedido, com a folha completa da 1.0.14 atualizada (`a6463bc`: cadastro vazio e "Buscar paciente", "Limites", "Repetir exame", sigla do predito, limites de fábrica a cada paciente, brilho em Ajustes; cada frase conferida no código). `MetabolixM1.exe` 1.942.528 bytes, SHA-1 `347670e5`, build release de uma cópia limpa do `main` `1ea84e7` (`git archive`, em `D:/arquivo-capnografo/trabalho/rel-1015`); DLLs idênticas às da 1.0.14; Montagem `monta_pacote_1015.py`, auditoria `audita_pacote_1015.py`: extraído pelo Explorador, 22 de 22 idênticos; da cópia extraída, PATH só do Windows e pasta vazia, bateria **1498/0** com os mesmos nomes da revisão de 18/11; 42 capturas, 13 mudadas e olhadas, só a data (24/11) e o relógio dos gráficos; sem `lv_assert.txt`. Não testado com janela nem com toque real (a tela do PC fica com o Thiago). Sem tag.
>
> Antes, em **18/11/2026, tarde, sessão autônoma** (kit fora do PC) — **REVISÃO DAS MUDANÇAS DE 17 E 18/11 POR CINCO AGENTES NO OPUS 5.5; AS CORREÇÕES ESTÃO NO `main` EM `edc4f07`, SEM PUSH.** Relatórios em `D:\arquivo-capnografo\revisoes-2026-11-18` (A alarmes e armazenamento, B trava e paradas, C GPU, D abertura, E decisões do RT); nenhum achado alto. **Corrigido com caso e controle negativo:** E-M1 (quadro com `fault` não acende mais o sinal ruim, R6b); A-M1 (qualquer troca de prioridade recomeça a rajada do alarme, K2/K4); A-M2 (ilegível como suspeita no caminho rápido, J3); E-M2 (pergunta do "Repetir" numa linha com reticências, captura 42, R3d); e um **defeito novo achado ao capturar o E-M2: o temporizador da monitoração fechava a pergunta do "Repetir" no tique seguinte** (vinha do `87bc6e0`, nunca gravado no kit; caso escrito antes, falhou e passou; R3e). **Só texto:** P-02 e RS-PLT-03 parciais (B-2), S-01/S-04 (C-1), R16-05 fechado (C-2), comentários do `main.c`/`board_shim.c` (B-6), `splash.c` (D-5), `examFlow.c` (A-M3). **Correção desta casa (B-1):** a entrada de 17/11 abaixo diz "toda parada"; não é toda: IRQ sem tratador (`Default_Handler`) e a espera `nema_wait_irq_brk` da GPU ainda giram sem tela vermelha, e laço vivo segue sendo P-02 até haver watchdog. Bateria 1498/0 offscreen, controles `sem-medida`, `alarmes-armazenamento`, `resultado-janela` e `decisoes-rt` todos pegos, âncoras 0, firmware com e sem demonstração com os 7 avisos de sempre, `varre-controle` 0, rastreabilidade em dia. **Para o RT** (cofre, `Decisões pendentes.md`): texto do RS-ALM-10 (A-M3), tom na parada (B-8), tratador de IRQ órfã (B-1), rajada que recomeça também na descida (A-M1), duas linhas para nome longo (E-M2). Nota no cofre: `Sessões\2026-11-18 Revisão Opus 5.5.md`. Pendente: push de `0696043`, `87bc6e0`, `d0826f6`, `edc4f07` e deste ESTADO; gravar o `main` no kit e olhar a abertura, o "Repetir exame" (pergunta aberta, nome longo), "Limites" e o predito.
>
> Antes, em **18/11/2026, manhã, sessão autônoma** (o Thiago tirou o kit do PC e pediu: a abertura nova no `main`, as decisões 1 a 7 do DOC-SW-15, tudo no cofre e depois a revisão das alterações do dia por agentes no Opus 5.5) — **A ABERTURA FLUIDA (`0696043`) E AS DECISÕES 1 A 7 DO RT (`87bc6e0`) ESTÃO NO `main`, SEM PUSH.** **Abertura:** bancada 8 (`D:\arquivo-capnografo\bancada-8`), vista fluida no kit pelo Thiago com o build da sonda; o build final do `main`, sem a sonda, não foi gravado. O brilho só começa depois da montagem das 15 telas (~1,3 s no kit), a marca é uma imagem composta pela CPU (desenho de 14–19 ms para 0,6–0,8 ms por quadro), o vetor da imagem é `uint16_t` alinhado (o `LV_DRAW_BUF_DEFINE_STATIC` não alinha neste `lv_conf.h`, e a GPU lia os bytes trocados). A barra de carregamento continua aos saltos: fatiar as 5 telas mais pesadas (opção A) **não foi decidido**. **Decisões 1 a 7** ("1 a 7 aceito"): cadastro novo vazio (RS-FLX-18); limites de fábrica e gravados a cada paciente novo (RS-ALM-17); "Repetir exame" que pergunta com o nome (RS-FLX-19); botão "Limites" no rodapé da monitoração (RS-ALM-18); a sigla da equação no "% do predito" (RS-MED-14); quadro com `fault` não é medida (RS-MED-13, **a confirmar com o contrato do MAG4**); sem medida de agora, a faixa mostra a causa técnica (RS-ALM-19). Bateria 1493/0, controles `decisoes-rt.py` (11) e `sem-medida.py` (14) pegos, âncoras 0 com problema, firmware sem aviso novo com e sem demonstração, 13 capturas mudadas e olhadas (rodapé e relógio dos gráficos). **Achado pelo caso de largura:** a linha do predito em inglês e espanhol invadia a composição do RQ; só nessa linha passou a "of pred." e "del pred.". **Nada disto foi visto no kit.** Pendente: push de `0696043` e `87bc6e0` (precisa do OK), gravar o `main` no kit e olhar abertura, "Repetir exame" e "Limites"; revisão por agentes (nota no cofre, `Sessões\2026-11-17 Kit, bancadas e decisões do RT.md`).
>
> Antes, em **18/11/2026, madrugada, com o Thiago e o kit** — **BANCADA 5 MEDIDA; O ENVIO POR LISTA E A VOLTA DO CONTADOR DA GPU ENTRARAM NO `main` (`9c4291e`, sem push), PROVADOS NO KIT.** O push de `d7ef017` foi feito com o OK dele. **Bancada 5** (resultado no fim de `D:\arquivo-capnografo\bancada-5\ROTEIRO.md`): tela idêntica pixel a pixel com cada chave e as três juntas na tela inicial (fora os números ao vivo), nos gráficos VO2/VCO2 e RQ/EE de um exame e nas licenças; desempenho deslizando nos gráficos ampliados: **o pior quadro não muda** (26,4 a 27,2 ms, preso à varredura), o pior desenho cai de 17,7 para 16,2 ms, as esperas da GPU por quadro de 188 para 80 e os envios de 5,6 para 2,4 mil/s; o texto direto não teve efeito mensurável; a volta do contador, forçada a 0xFFFFF0 pelo SWD, deu `g_clVoltas` 1 com a tela idêntica. **Escolha do Thiago: E p3 e E p4; B p1 e B p2 de fora.** Aplicados sem chave (o envio por lista sempre ligado, a configuração "lista" da bancada 5) e com o teto do A nos dois laços novos (`D:\arquivo-capnografo\trabalho\gpu-lista-main.py`). **Bancada 7** (`D:\arquivo-capnografo\bancada-7`): VO2/VCO2 e RQ/EE idênticos ao `main` gravado antes, licenças idênticas à referência da bancada 5, volta forçada com `g_clVoltas` 1 e sem falta. Bateria 1473/0; firmware sem aviso novo com e sem demonstração; o `main` compila byte a byte o que está no kit (`030d2fb30784`). DOC-SW-06: quinto ponto no S-01, e o S-04 deixou de dizer "não modificado" (o teto das paradas tinha entrado sem atualizar o documento).
>
> Antes, em **17/11/2026, noite, com o Thiago e o kit** — **A TRAVA DO GESTO E AS PARADAS VISÍVEIS ENTRARAM NO `main` (`9a97bde` e `aa4c7a4`, sem push), as duas provadas no kit.** **Trava:** o Thiago testou com o dedo o firmware `77bad96` (deslize vertical torto, arraste horizontal tremendo, vertical depois do arraste, diagonal em pé, exame curto): "funcionou certo em todos". **Paradas:** gravado o `paradas-DEMO1`, as três falhas provocadas por SWD deixaram a tela vermelha e os LEDs piscando, visto pelo Thiago e lido nos registradores (falta dura com o PC num periférico: `g_falta` 1, `LTDC_BCCR` 0xFF0000, camada desligada; assert: `g_falta` 7; GPU presa com a IRQ 132 desligada: entre 1 e 3 s, `g_gpu2dErro` 0x80000000). **O roteiro errava no teste 1:** PC em 0x60000000 não cai (a região lê zeros e o núcleo os executa). Um *lockup* dentro do laço de espera do `FaltaFatal` apareceu uma vez, logo depois dessa execução de zeros e sem reiniciar; partindo de reset, duas vezes, não voltou (registro em `D:\arquivo-capnografo\bancada-6\ROTEIRO.md`). **`main` juntado:** bateria 1473/0; T1 a T5 e J1, J2 pegos; firmware compila com e sem demonstração (7 avisos de sempre); o kit ficou com ele (`bancada-6\main-aa4c7a4-DEMO1`, `8509e28afd4f`) e arrancou normal. O `arrasto-toque.py` é do arnês de toque real e não roda pelo `controle-negativo.py` (pela bateria, A2 passa verde por não ter caso): falta rodá-lo pelo `controle-negativo-toque.py`, que toma a tela do PC.
>
> Antes, em **17/11/2026, mais tarde** — **DECISÕES DO THIAGO SOBRE AS AUDITORIAS. As paradas visíveis do Agente A estão no ramo `paradas-tela-vermelha` (`35ef3c3`), FORA DO `main`, esperando o kit:** toda parada (faltas do núcleo e `Error_Handler`; **não** IRQ sem tratador nem laço vivo, ver a entrada de 18/11 tarde) desliga a camada do LTDC e deixa só o fundo **vermelho** (cor aprovada por ele), sem tocar no framebuffer; o `LV_ASSERT` do MCU grava `g_falta = 7` e pisca, em vez do `while(1);` mudo; a espera da GPU tem teto de 2 s (bit 31 de `g_gpu2dErro`) e o estouro de 40 ms do VBR é contado em `g_vbrEstouros`. Firmware compila com `DEMO=0` e `DEMO=1`, sem aviso novo; 434 chamadas ao tratador do assert no binário; bateria 1467/1 (a folga do heap, que oscila; o simulador não passa por estas mudanças). Roteiro no kit, com os endereços deste binário e como provocar cada falha por SWD (PC num endereço sem memória, PC no tratador do assert, IRQ 132 desligada no NVIC): `D:\arquivo-capnografo\bancada-6\ROTEIRO.md`, binário `paradas-DEMO1` (`9eb6804d614f`). Só depois dos três testes no kit vai ao `main`. Também decidido: as correções de conta do Agente C ficam no `main` (já estavam); medir P1 e P2 da bancada 5 quando o kit voltar; os três itens clínicos (energia acumulada, amostra gravada, "sem ventilação") seguem no cofre. Kit desconectado nesta rodada.
>
> Antes, em **17/11/2026** — **CINCO AUDITORIAS DE AGENTES (16 e 17/11; nota no cofre, `Sessões\2026-11-16 Três agentes no Fable.md`). No `main`, sem push: `8fa73f2` (contas: melhor minuto com duas amostras a 60 s, amostra ilegível conta como descartada, RQ do gráfico como razão das somas; controles J1 e J2) e `75c4d9d` (a falha de gravação sai com o exame descartado; a rajada da alta recomeça na subida; id de exame não se repete; controles K1 a K3).** Bateria 1468/0; firmware compila. As fórmulas (Weir, RQ, previsto, substratos) foram conferidas e estão certas. **Bancada 5 pronta, sem gravar** (`D:\arquivo-capnografo\bancada-5`, `ROTEIRO.md`): desenho com chaves por SWD (texto direto do cache, um envio por curva, envio por lista cheia com barreiras; ganho estimado de 1 a 3 ms, não medido), volta do contador de envios da GPU (R16-05), tela vermelha na parada, `LV_ASSERT` visível e teto de 2 s na espera da GPU. **O ramo `arrasto-trava-direcao` ganhou `77bad96`** (a trava só prende o gesto no tempo com intenção horizontal clara e com passado para ver; T1 a T5 pegos) e espera o dedo do Thiago no painel. **Decisões do Thiago no cofre** (`Decisões pendentes`): energia acumulada em trecho inválido, amostra gravada do instante ou média do intervalo, "sem ventilação" no modo Espontâneo, a pausa que cala condição nova de mesma prioridade, a calibração com data adiante do relógio, a cor da tela de falha, e o caso de folga do heap.
>
> Antes, em **14/11/2026, madrugada, sessão autônoma** (o Thiago fora, kit desligado; nota no cofre, `Sessões\2026-11-14 Madrugada autônoma.md`) — **RAMO `arrasto-trava-direcao` (`fc1132c`), FORA DO `main`, ESPERANDO O DEDO NO PAINEL:** o arrasto no tempo disparava num deslize vertical (o LVGL manda PRESSING com o tileview rolando; 12 px de escorregão na janela de 10 min tiravam o gráfico do ao vivo, e ele ficava fora ao soltar). Trava de direção: quem passa primeiro de 10 px fica com o gesto até soltar (horizontal anda no tempo e tira a rolagem do tileview; vertical troca de gráfico). 3 casos pelo dedo simulado, controles T1 a T3 (`tools/controles/gesto-direcao.py`), bateria 1465/0, firmware compila (`D:\arquivo-capnografo\bancada-4\ramo-trava\DEMO1`, hex `e96e92b4284b`). Para juntar: o Thiago desliza entre gráficos com o dedo torto e arrasta no tempo tremendo. — **O CASO DE HEAP INTERMITENTE ERA CORRIDA COM ANIMAÇÃO; DOCUMENTOS CONTRADITÓRIOS CORRIGIDOS; MARCADORES E LICENÇAS COM CASO DE TELA.** (1) "heap: sete ciclos" falhava às vezes: com uma sonda, em toda rodada com 6987 blocos no ciclo 3 havia 16 animações rodando contra 10 e a árvore de objetos era a mesma, ou seja, 6 animações da última troca de tela ainda em curso (a bateria roda no relógio real), e não vazamento; o caso agora espera as animações antes de medir (3 rodadas estáveis). **Pendente, decisão do Thiago:** o caso de FOLGA ("32 KB livres, 12 KB contíguos") falhou 1 vez em 9 rodadas por fragmentação (maior bloco 11,7 KB, nas outras ~20,6 KB; antes da mudança já oscilava de 15 a 24 KB); o pool do simulador, de ponteiros de 8 bytes, tem só ~13 KB de folga no pico. Não mexi no piso. (2) Documentos: "arquivos protegidos" corrigido onde é estado atual (DOC-SW-03, 05, 10) e anotado no histórico do ESTADO; `06-SOUP.md` dizia que o LVGL espera a GPU antes da entrega (falso com `LV_OS_NONE`); linha do rasgo fechada no DOC-SW-10; RS-IHM-10 com 5 casos; rastreabilidade regenerada; "17 mil" virou 14,7 mil. O RS-PLT-07 (aviso de demonstração na tela) **não está implementado**, e agora depende só de ser priorizado. (3) Abrir os gráficos num gráfico diferente escondia os marcadores por 150 ms (o posicionamento do tileview também é rolagem): trava `rolagemDaAbertura`, caso com o vizinho (rolagem de verdade continua escondendo), controles M1 e M2 (`marcadores-abertura.py`). (4) Licenças: caso novo que olha a TELA (cada bloco visível, inteiro, na ordem, com uma linha entre eles), controles B3 a B6 (`licencas-blocos.py`; agora o vão tem controle). Bateria 1462/0 em 2 de 3 rodadas (a outra, a folga do heap).
>
> Antes, em **14/11/2026, madrugada** — **O SLIDER DE BRILHO PASSOU A MUDAR O PAINEL.** Até aqui ele só guardava o número (`hmbl.settings.general.backLigth`, gravado na memória), e ninguém o aplicava: no kit o painel ficava nos 100 % do `BSP_LCD_SetBrightness(0, 100)` do `main.c`, e na placa do produto nos 80 % do `TIM15->CCR1 = 800` do `main_app()`. Agora `backlightApply()` (`app.cpp`) leva o valor ao hardware (kit: BSP, TIM3 canal 4; produto: `TIM15->CCR1 = pct*10`; simulador: só guarda), com piso de 10 % (o começo da faixa do slider: painel apagado esconderia o próprio slider). Chamado no arranque depois de ler os ajustes (`splash.c`), a cada passo do slider (`calSettings.c`) e ao restaurar a fábrica (`calService.c`). **Visto no kit pelo Thiago:** "ao deslizar, o brilho aumenta e diminui como esperado". Bateria 1460/0 (4 casos "brilho: ..."), controles `tools/controles/brilho.py` (L1 a L4); a âncora S4 de `persistencia.py` mudou junto. **A placa do produto não foi conferida** (não existe ainda): lá o caminho é o `TIM15`. Com isto o kit arranca nos 70 % de fábrica, e não mais nos 100 %.
>
> Antes, em **13/11/2026, noite** — **ESCALAS COMO IMAGEM E DISPLAY A 8 MS: TROCA DE GRÁFICOS DE 31 PARA ~62 QUADROS/S NA MAIOR PARTE DO DESLIZE.** Sessão autônoma de dia (relatório e revisores no cofre, `Sessões\2026-11-13 Os quatro gráficos ampliados.md`), e à noite no kit com o Thiago. **O que prendia a troca dos gráficos ampliados em 31 q/s eram as escalas**, e não as curvas: com um build que conta quantas varreduras do painel cada quadro fica na tela (`D:\arquivo-capnografo\bancada-4`, R1 a R4, ferramentas em `bancada-2\ferramentas-perfil`: `le_ritmo.py`, `chave-r3.sh`, `chave-r4.sh`, `compara-r4.sh`), todo par com o tile do RQ/EE (duas escalas) ficava 76 a 90 % em 2 varreduras, e o estado da tendência não mudava nada (a hipótese da linha de 60 % da FiO2 caiu). Escondendo as duas escalas, 81 % em 1. **Correção (`calCharts.c`):** as quatro escalas fixas (VO2, RQ, EE, FiO2) são desenhadas UMA vez, na primeira abertura, num vetor fixo de 177 KB (fora do pool do LVGL, que no simulador tem só 43 KB livres), e uma `lv_image` flutuante toma o lugar de cada uma; a da energia continua desenhada. Três tropeços vistos na tela baixada do kit e guardados por caso: `lv_snapshot_take` não serve (100 px de margem do `lv_scale`), a imagem mais alta que o tile o fazia rolável (barra na borda e risco de roubar o deslize; resolvido com `LV_OBJ_FLAG_FLOATING`), e meia linha vertical fora. **E `main.c`:** temporizador do display a 8 ms (o `HAL_Delay` somava um tique e o pedido saía a 16-17 ms, perdendo varredura); só o do display, não o do toque. **Medido no kit:** deslizando pelos quatro, 34 para 83 % dos quadros a 62,6 q/s; no `main`, 48,9 quadros/s e pior quadro de 26,3 ms (antes 23 a 31 q/s, pior 35 a 49 ms). Tela igual pixel a pixel: no kit, nas quatro escalas; na bateria, quadro inteiro de VO2, RQ/EE e FiO2. **Bateria 1456/0** (6 casos novos) em 3 de 4 rodadas sem janela; na outra, o caso "heap: sete ciclos de uso não perdem memória" falhou por uma leitura **transitória** do ciclo 3 (6987 blocos, contra 6969 nas outras; o ciclo 10 sai sempre 6969 a 6976, sem vazamento). **Pendente** entender se a mudança contribui (antes dela a variação era de −3 a +7). Controles `tools/controles/escalas-imagem.py`: E1 a E8 pegos, cada um pelo caso certo (E3 com folga zero; E7 refazendo as imagens uma vez, depois de o caso passar a contar as imagens nos tiles). O Thiago: "está bem melhor, com certeza é um bom avanço para a meta". **Builds de bancada** (não no `main`) têm a tela de calibração em 5 s, a pedido dele. RAM do `DEMO=1`: sobram ~249 KB.
>
> Antes, em **13/11/2026, madrugada, mais tarde** — **LICENÇAS EM BLOCOS (`af8189f`), O FIM DOS ARQUIVOS PROTEGIDOS E A DESISTÊNCIA DO TERCEIRO FRAMEBUFFER.** **Não há mais arquivos protegidos:** o Thiago, "pode anotar que não tem mais arquivos protegidos"; `mag_uart.*` e `demo_backends.*` mudam como qualquer outro (DOC-SW-09 regra 4, DOC-SW-12). As condições de bancada do R-1 e do R-7 continuam. **Licenças em blocos:** o texto é copiado uma vez para um vetor fixo e partido em 9 blocos de até 30 linhas (o maior com 560 px), um rótulo por bloco; a constante legal não muda. Com um rótulo só, cada quadro refazia as quebras de linha de até 1024 px acima do visível (o *hint* do LVGL). No kit, arrastando: pior volta de 142 para 70,5 ms, 12,6 para 19,1 quadros/s (531 ms e 6 antes das duas correções); o Thiago, "não trava mais". Casos novos na bateria (o texto dos blocos juntado é a constante, caractere a caractere; nenhum bloco chega a 1024 px) e controles negativos pegos (`tools/controles/licencas-blocos.py`, B1 e B2; o S5 de `licencas.py` mudou para o último bloco). A primeira tentativa copiava o texto para o heap do LVGL e estourou o heap do simulador: a bateria caiu sem escrever o registro, e o script leu o registro velho com "1448 ok"; agora o registro é apagado antes de cada rodada. Bateria 1450/0; capturas das licenças idênticas pixel a pixel; `DEMO=0` compila. **Terceiro framebuffer: desistido**, pelo Thiago. Ficou registrado o porquê técnico: o modo DIRECT com três buffers do LVGL 9.5 espera a entrega anterior antes da cópia de sincronia e copia também para o segundo buffer de reserva (que pode estar na tela); para render de verdade, teria de mudar o `lv_refr.c`, além de abrir 768 KB.
>
> Antes, em **13/11/2026, madrugada** — **GRÁFICOS AMPLIADOS E LICENÇAS, COM O THIAGO NO PAINEL. DUAS CORREÇÕES NO `main` (`98a2936`, `11e9f39`). O RESTO ESTÁ NO COFRE, `Sessões\2026-11-13 Gráficos ampliados e licenças.md`.** O Thiago pediu para "tentar manter 40 fps"; a alternância entre os gráficos ampliados caía para menos de 30. **Com a espera da troca do LTDC, os ritmos possíveis são 62,6, 31,3 e 20,9 quadros/s**: só se sente diferença quando o quadro atravessa 32 ms ou 16 ms. **Gráfico ampliado, com a tendência cheia** (10 min de exame; as primeiras medidas, com 2 a 5 pontos, subestimaram): 185 tarefas de desenho por gráfico, 120 delas marcadores redondos que a NemaGFX recortava em triângulos na CPU. Medido com chaves por SWD no mesmo build: círculo na GPU, tela do gráfico de 28,5 para 23,0 ms; marcadores escondidos no arraste, pior quadro de 48,8 para 35,0 ms e 31 quadros/s estáveis. **Escolha do Thiago: o círculo na GPU no `main` (`11e9f39`, DOC-SW-06 S-01, quarto ponto); o esconder no arraste ficou de fora e, logo depois, ele pediu para aplicar também (commit seguinte, `gui/calCharts.c`): os marcadores somem no primeiro passo da rolagem do tileview e voltam 150 ms depois do último; ele conferiu no painel que somem e voltam. Nenhum caso da bateria cobre o sumiço.** **Licenças:** 6 quadros/s ao arrastar, 476 ms da pior volta medindo o texto de 17 mil caracteres 4 vezes. No LVGL 9.5 qualquer mudança visual de estado refaz o estilo de todos os filhos (`lv_obj.c`, `update_obj_state`), e o estado "rolando" do container disparava isso. Sem o estilo do tema nesse estado (`98a2936`): pior volta de 531 para 142 ms; o Thiago, "uns 80 % melhor". Dividir o texto em parágrafos fica para depois (mexe nos casos RS-IHM-10). **Terceiro framebuffer:** pico do pool do LVGL lido no kit, 237 KB dos 512 KB; cabe no build de produto, não no de demonstração sem mexer em `demo_backends.c` (protegido). Adiado para a fase dos 60 quadros/s, por decisão do Thiago. **Verificado:** bateria sem janela 1448/0 com as licenças; firmware das licenças igual byte a byte ao medido; build final olhado pelo Thiago. O círculo não tem cobertura da bateria (o simulador não compila a NemaGFX).
>
> Antes, em **12/11/2026, fim da noite** — **BANCADA 3, COM O THIAGO NO PAINEL: O RASGO NAS TROCAS DE TELA ERA O LVGL DESENHANDO NO BUFFER QUE O LTDC AINDA VARRIA. CORRIGIDO NO `main` (`2a3e333` e `9686731`), VISTO NO PAINEL.** Os builds de diagnóstico foram recompilados sobre o `d2f2380` (`D:\arquivo-capnografo\bancada-3\d2f2380\`). **`D1`, só contadores:** com a tela parada, nenhum quadro começa no buffer da tela; com quadros seguidos, 95,5 %; trocando entre monitoração e gráfico de uma curva, 54,8 %, faltando em média 7,5 ms para o fim da varredura. O Thiago viu **rasgo (tearing)**. Nenhum FIFO underrun nem erro de transferência do LTDC em todas as medidas. **`E1`, espera a troca do LTDC:** 0 % nos dois cenários, e **o rasgo sumiu** no painel. Custo: com a tela inteira redesenhada, 38,1 para 31,0 quadros/s (6 ms de espera média); com a tela parada, nada. **`E2`, a página entra sem esmaecer:** o Thiago "não sentiu muita diferença" na troca, e o rasgo voltou (o `E2` não tem a espera). **`E3`, os dois:** 0 % no buffer da tela. O mecanismo 1 da nota de arquitetura (o quadro com a página vazia no começo do esmaecimento) **não foi percebido** pelo Thiago; o esmaecimento fica. **`E4`, espera a GPU antes da entrega:** nenhuma entrega com a GPU ocupada em 591 quadros com a tela inteira redesenhada e em 342 trocando de tela; a maior espera desde o arranque foi 1,9 ms, numa entrega; com a GPU livre custa 1 µs. **Escolha do Thiago: o `E1` e o `E4` para o `main`, com o esmaecimento, sem os contadores.** Dois commits: `2a3e333` (um `flush_wait_cb` espera o `LTDC_SRCR.VBR` cair, com limite de 40 ms; o `flush_cb` deixa de chamar `lv_display_flush_ready`) e `9686731` (antes de trocar o endereço, `wait_for_finish_cb` de toda unidade de desenho). **Verificado no kit com o código final:** arranque; tela parada igual (2 quadros/s, pior volta 6,4 ms); tela inteira redesenhada a 31,0 quadros/s com o desenho em 25,6 ms e cada quadro em 32,0 ms, duas varreduras do painel; e o Thiago navegou pelas telas e não viu rasgo nem nada estranho. `DEMO=0` compila. **O simulador não compila `main.c`: a bateria não cobre estas duas mudanças.** Também nesta noite: a correção da invalidação (`d2f2380`), medida e enviada antes desta rodada.
>
> Antes, em **12/11/2026, noite** — **COM O THIAGO E O KIT: A CORREÇÃO DA INVALIDAÇÃO FOI MEDIDA E ENTROU NO `main`.** O Thiago pediu o commit dos documentos (`c0b7316`), que o carregador BQ24295 ficasse só documentado, e que a correção fosse para o `main` depois de medida. **Registradores reais do `A2`, lidos por SWD** (`D:\arquivo-capnografo\bancada-3\registros-A2.txt`): ICACHE ligada em 2 vias, DCACHE1 e DCACHE2 desligadas, `SRAMCACHED` = 0, MPU desligada, 812 x 492 pontos a 25 MHz (62,58 Hz), ECC da SRAM2 e da SRAM3 desligada, e **nenhum FIFO underrun nem erro de transferência no LTDC desde o arranque**: tudo o que a análise afirmava pelo código, confirmado. **A correção, medida no kit.** Com o perfilador (`P4`, contra os perfis `P2` e `P3` de 11/11): na troca de vista, pior volta do laço de 125,8 para 77,5 ms, tratador do toque de 24,5 para 3,3 ms, leiaute de 42,5 para 13,9 ms, o desenho igual; alternando monitoração e gráfico de uma curva, pior volta de 87,8 para 61,3 ms. Sem perfilador (`F1`, contra o `A2` de 11/11): alternando monitoração, gráfico e tendências, pior quadro de 95,7 para 64,6 ms, pior volta de 143,6 para 68,2 ms, antes do desenho de 42,3 para 13,6 ms, tique da monitoração de 14,7 para 2,5 ms no pior; exames e melhores minutos, pior quadro de 39,9 para 32,7 ms (primeira vez abaixo de 33 ms neste cenário) e pior volta de 160 para 126,5 ms, o resto sendo a busca dos melhores minutos (87 ms, sem mudança). **Verificado:** 41 capturas iguais com e sem a linha, fora a hora de início do exame (relógio do PC); bateria sem janela 1448 ok / 0 falhas; o firmware recompilado da árvore saiu byte a byte o `F1` medido (`.hex` `10d4a7aa`). **Sem controle negativo:** a bateria não mede trabalho por invalidação; a prova é a sonda do simulador e a medida no kit. A rodada oficial com janela não foi feita. Registrado no DOC-SW-06 (S-01) como o terceiro ponto alterado no LVGL. **Ainda fora do critério**: a troca de página continua desenhando a página inteira em 50 a 60 ms. Os testes de estabilidade (`D1`, `E1` a `E4`) não foram feitos nesta rodada.
>
> Antes, em **12/11/2026, tarde** — **AUDITORIA DO CÓDIGO ATRÁS DE DESEMPENHO, COM O THIAGO LONGE E O KIT DESLIGADO. ACHADO PRINCIPAL PROVADO NO SIMULADOR: CADA INVALIDAÇÃO PERCORRE OS 817 OBJETOS ESCONDIDOS. NADA APLICADO NO `main`.** Três auditorias só de leitura (telas; laço e periféricos; LVGL, GPU e fontes), com cada achado principal conferido no código depois; registro no cofre, `Sessões\2026-11-12 Auditoria do código.md`. **Achado principal:** no LVGL 9.5 toda invalidação chama `lv_obj_tree_walk` na tela inteira procurando *blur* (`core/lv_obj_pos.c`, `blur_walk_cb`), sem olhar se o objeto está escondido; as páginas do aparelho são todas filhas da mesma tela, e 817 dos 865 objetos estão escondidos. No simulador, uma troca de vista faz 37 a 55 invalidações de cerca de 470 visitas cada; com uma linha que pula os escondidos, cerca de 50, e o tempo no PC cai de 1,4 a 1,8 ms para 0,41 ms. O aplicativo não usa *blur*, e o quadro mostrado é idêntico pixel a pixel com e sem a linha, no mesmo estado, com o controle também idêntico; bateria do simulador com a linha 1448 ok / 0 falhas. Explica os 2,5 ms por mudança de estilo medidos no kit. Não medido no kit: builds `F1-pula-escondido` e `P4-perfil-com-F1` em `D:\arquivo-capnografo\bancada-3\`. **Estabilidade:** com `LV_OS_NONE`, o LVGL não espera a GPU terminar antes de entregar o quadro (`lv_draw_wait_for_finish` só age com sistema operacional), e a cópia de sincronia pode ler o buffer com a GPU ainda escrevendo; build `E4-espera-a-gpu`. **Outros, sem mudar a tela:** rótulos do tique com tamanho pelo conteúdo e alinhados à direita (leiaute e invalidações a cada leitura); o timer da monitoração nunca é pausado; preenchimento arredondado tesselado na CPU (pela desmontagem da NemaGFX); rótulos, gráficos e imagens "roláveis"; kerning procurado a cada letra sem a fonte ter tabela; cache de glifo desalinhado; bordas de raio 0 no software. **Mudando a tela:** pontas dos arcos, transições do tema, borda ao pressionar. **Fora de desempenho:** o `getRegister()` do carregador BQ24295 escreve 1 no registrador antes de ler (corromperia a configuração na placa do produto); o toque do BSP tem timeout de 1 s; a GPU lê um campo além do fim da descrição da fonte TrueType. **Correção minha:** o parágrafo de 11/11 dizia que o esmaecimento redesenha a página "umas 8 vezes"; são 3 a 4.
>
> Antes, em **12/11/2026, madrugada** — **SEGUNDA ETAPA: ARQUITETURA GRÁFICA, BUFFERS, CACHES E A OSCILAÇÃO COM TELA PRETA NAS TROCAS. ANÁLISE POR CÓDIGO E PELOS DOCUMENTOS DA ST CONCLUÍDA; DOIS MECANISMOS IDENTIFICADOS; NADA CORRIGIDO NO `main`; A VALIDAÇÃO FÍSICA ESTÁ PENDENTE PORQUE O KIT ESTAVA DESCONECTADO.** Pedido do Thiago: saber se memória, caches e entrega de quadros estão corretas, e tratar a oscilação à parte do desempenho. O registro completo, com as páginas dos documentos, está no cofre, em `Capnografo\Arquitetura gráfica.md`. **Documentos lidos (os cinco PDFs locais abriram):** RM0456 Rev 7, DS14102 Rev 5, UM3223 Rev 2, ES0595 Rev 4 e DB5075 Rev 1 (o `stm32u5g9j-dk2.pdf` é o *data brief* da placa). **Caches e memória, conferido e correto:** o Cortex-M33 deste chip não tem cache de dados para a SRAM interna (RM §9.3, p. 383: a DCACHE1 só cobre memória externa e a SRAM passa direto); a DCACHE2 serve à GPU2D e a SRAM está fora dela (`SRAMCACHED` = 0), que é o que o RM recomenda com a GPU ativa (p. 651); a ICACHE está ligada (32 KB, 2 vias; 6 % do tempo em falhas, medido em 11/11); não há MPU configurada nem manutenção de cache no código, e não precisa haver. Alinhamento de linha de cache, barreiras e regiões de MPU, que mandavam no H7, não se aplicam aqui. O DMA2D não é usado (`LV_USE_DRAW_DMA2D` 0 com a GPU ligada). A errata ES0595 Rev 4 não tem entrada para LTDC, GPU2D, DMA2D, ICACHE nem DCACHE. **Mapa:** `FB2` em `0x20050BC0` (SRAM1, a SRAM2 inteira e SRAM3) e `FB1` em `0x2010C3C0` (SRAM3 e SRAM5), 768.000 B cada, RGB565; pool do LVGL de 512 KB; 446.896 B livres no build de demonstração. O LTDC e a GPU alcançam SRAM1/2/3/5/6 (RM §2.1, p. 131 a 133). **Painel:** 812 x 492 pontos a 25 MHz, 62,58 Hz, 15,98 ms por quadro, apagamento vertical de 0,39 ms; o relógio do painel (HSE/PLL3) é independente do do sistema (MSI/PLL1). **Mecanismo 1 da tela preta, comprovado no simulador:** `guiShowPage()` esconde a página antiga e anima a nova a partir da opacidade zero; o primeiro quadro de toda troca é a área da página vazia e escura (luminância 19 de 255, igual em todas as trocas; `D:\arquivo-capnografo\bancada-2\sonda-transicao-simulador.txt`), e no kit ele fica na tela o tempo do quadro seguinte, 50 a 100 ms. O código de navegação é o mesmo desde o H7. **Mecanismo 2, comprovado no código e NÃO medido:** o `flush_cb` chama `lv_display_flush_ready()` logo depois de pedir a recarga do LTDC, sem esperar a troca; o LVGL, que em modo DIRECT com dois buffers só espera esse aviso para copiar e desenhar no outro buffer (`lv_refr.c`, `wait_for_flushing`), pode então desenhar no buffer que ainda está na tela por até 16 ms. O driver de referência do LVGL para o LTDC da ST espera a recarga. E o RM diz que o registrador sombreado não pode ser reescrito antes da recarga (§43, p. 1722), o que o `flush_cb` também não garante. Estava como suspeita "a olhar" no roteiro da bancada 1. **Descartado:** cache incoerente, MPU, DMA2D e errata. **Em aberto:** LTDC sem dado por disputa de barramento (`LTDC_ISR.FUIF` nunca foi lido). **Propostas, nenhuma aplicada:** A, esperar o LTDC trocar antes de liberar o LVGL (cerca de 20 linhas em `main.c`; em animação o ritmo vira múltiplo de 16 ms); B, A mais a página entrando de uma vez, sem esmaecer (muda o que a tela mostra: decisão do Thiago); C, três buffers (faltam cerca de 320 KB hoje) ou transição por foto. **Prontos para a bancada 3**, em `D:\arquivo-capnografo\bancada-3\` com `ROTEIRO.md`: `D1` (só contadores), `E1` (espera a troca), `E2` (sem esmaecer) e `E3` (os dois), todos a partir do `fb45972`, com as edições em `edicoes.patch`; a árvore voltou ao que era depois de cada build. **Bateria com a troca sem esmaecer (`E2`) no simulador, sem janela: 1448 ok / 0 falhas**, nenhum nome sumido (`D:\arquivo-capnografo\bancada-3\navtest-E2-sem-janela.log`): a mudança não quebra caso nenhum, e também quer dizer que nenhum caso confere o esmaecimento. O `main` não foi tocado, então a bateria oficial não foi repetida. **Não verificado:** tudo o que depende do kit: os registradores reais, a contagem do mecanismo 2, e se o que o Thiago chama de oscilação some com cada correção. Nenhum problema está declarado resolvido.
>
> Antes, em **11/11/2026, fim da noite** — **DIAGNÓSTICO DA TROCA DE TELA, MEDIDO NO KIT POR FUNÇÃO. NÃO HÁ DEFEITO ESCONDIDO: É O LVGL QUE GASTA MUITO POR OBJETO E POR LETRA, E COM AJUSTES A TROCA DE PÁGINA INTEIRA NÃO CHEGA A 55 QUADROS/S NESTE HARDWARE. NADA MUDOU NO CÓDIGO; ESPERA DECISÃO DO THIAGO SOBRE O CAMINHO.** O `main` foi enviado ao GitHub em `fb45972` com o OK do Thiago, que pediu o próximo alvo. **Como foi medido:** builds de diagnóstico `P1`, `P2` e `P3` (em `D:\arquivo-capnografo\bancada-2\`, fora do repositório) com um perfilador que usa os ganchos do próprio LVGL (`LV_USE_PROFILER`) e marcas a mais por tipo de desenho, no leiaute e nas funções que abrem tela; acumula tempo por rótulo e guarda a anatomia da pior volta do laço e do pior ciclo de desenho; lido por SWD. As ferramentas estão em `D:\arquivo-capnografo\bancada-2\ferramentas-perfil\` e os resultados nos `perfil-*.txt`. O perfilador custa: o quadro cheio vai de 25,6 para 30 ms com ele. **Hipóteses que caíram, por medida:** kerning (a Ubuntu embutida não tem tabela de kerning); `LV_OBJ_STYLE_CACHE 1` (build `A3`: 25,6 → 23,9 ms no quadro cheio da tela inicial); `-O2` (`A4`: 24,3 ms; a conclusão da bancada 1 era de antes dos caches de fonte e foi refeita); os dois juntos (`A5`: 22,8 ms, 42,5 quadros/s, 11 %); cache de instrução (contadores da ICACHE somados no firmware: 0,45 milhão de falhas/s, cerca de 6 % do tempo); leiaute largo demais (sonda no simulador: 10 a 34 objetos sujos de 865 por troca). **Onde o tempo está, página de monitoração inteira, 59 ms:** texto 15,6 ms (64 rótulos, 310 letras, cerca de metade na ida e volta à GPU por letra); arcos dos medidores 9,3 ms, por software (9 arcos; `LV_USE_NEMA_VG` desligado); preenchimentos 8,8 ms (15, com o fundo da tela e o da página um sobre o outro); eventos de depois do desenho 5,0 ms; linhas e bordas 4,5 ms; o resto é custo fixo por objeto. **Troca de vista da monitoração, pior volta do laço de 126 ms:** o tratador do toque 24,5 ms (7 mudanças de estilo a 2,5 ms), leiaute 42,5 ms (68 recálculos de tamanho a 0,3 ms e 9 leiautes flex a 1,6 ms), desenho 58 ms. **Tique da monitoração com leitura nova: 14,3 ms**, 7,6 deles em 11 rótulos refazendo o texto. **O que isto diz da meta:** o esmaecimento redesenha a página inteira em 180 ms, e a página custa 50 a 59 ms; são 3 a 4 redesenhos, e não 8 como dizia a primeira versão deste parágrafo (corrigido em 12/11); somando tudo o que apareceu, ela chegaria a 30 a 35 ms, perto dos 33 ms de um quadro e longe dos 18 ms de 55 quadros/s. **Caminhos postos ao Thiago:** (1) trocar a transição (sem esmaecimento, ou esmaecer uma foto da página): muda o que a tela mostra; (2) baratear a página sem mudar a aparência (`-O2` com cache de estilo, fundo duplo, barras de rolagem, arcos); (3) rever o critério: latência para troca de tela, quadros/s só para movimento contínuo; (4) letras em lote na GPU, que mexe no LVGL e foi descartado em 11/11 pelos 2 a 6 % dos cenários reais; no desenho de página inteira o texto é 26 %. Um erro meu no caminho: um script de gravação seguiu medindo depois de a gravação falhar, e duas linhas "A3" entraram no CSV medindo o `A2`; foram apagadas e refeitas, e o script agora para se a gravação não for verificada. O kit ficou com o `A2`, que é o `main`. Bateria não rodada: o código não mudou.
>
> Antes, em **11/11/2026, tarde** — **PREPARAÇÃO DA BANCADA 2, A PEDIDO DO THIAGO: A BASE GUARDADA, CONTADORES NOVOS NO FIRMWARE E TRÊS CORREÇÕES COM A TELA IDÊNTICA. À NOITE, COM O OK DO THIAGO: COMMIT (`e9c1a38`), RODADA OFICIAL E A BANCADA 2 MEDIDA NO KIT, COM E SEM TOQUE. NENHUM CENÁRIO COM MOVIMENTO PASSOU NO CRITÉRIO.** **À noite, com o OK do Thiago ("pode fazer o commit e o kit já está no PC, pode usar a tela"): commit, rodada oficial e a primeira medida no kit, só o que não pede toque.** Os três binários foram gravados em sequência e medidos por SWD na tela inicial (`D:\arquivo-capnografo\bancada-2\medidas.csv`). **Tela inicial parada:** A0 e A1, 12,8 quadros/s, pior quadro 28,7 e 28,9 ms, pior volta do laço 47 ms; **A2, 2,0 quadros/s, pior quadro 8,0 ms, pior volta 10,9 ms** (os 2 por segundo são os três números do demo mudando). No A1, 150 invalidações por segundo, 9 a 11 áreas por quadro e 10,8 ms entre o começo do ciclo e o do desenho (o leiaute medido responde por 2,5); no A2, 12 invalidações por segundo, 3 áreas e 3,4 ms. **Quadro cheio (estresse) na tela inicial:** 35,3, 35,1 e 37,7 quadros/s; o desenho segue em 25,6 ms nos três, e o pior quadro foi de 37,5 para 29,6 ms. **Estouro de áreas: zero** nos dois cenários, a favor de não mexer no `LV_INV_BUF_SIZE`; falta a monitoração para fechar. **Espera da GPU, o dado da etapa 3:** com o quadro cheio são 406 esperas por quadro, 24 a 26 % do tempo com a CPU parada nelas (média 17 µs, pior 2,3 ms); com a tela parada, 0,1 %. Tirar a espera inteira valeria no máximo uns 6,5 ms dos 25,6, e 55 quadros/s pedem 18,2: a etapa 3 é o maior item conhecido e sozinha não fecha a meta nesta tela. O `--zera` falhou 4 vezes em 7 com o estresse ligado ("Failed to download data" ao escrever na RAM), e passou na repetição; sem estresse não falhou. **Depois, com o Thiago no painel, os cenários com toque, no A2 e no A1** (o commit `e9c1a38` é o A2; um clone limpo dele compilou byte a byte o `.hex` gravado). A1 → A2, 20 a 30 s por medida: **monitoração parada**, 12,6 → 2,1 quadros/s, pior quadro 46,0 → 27,5 ms, pior volta do laço 77 → 42 ms, tarefa da monitoração 30,6 → 14,6 ms; **gráfico de uma curva parado** (o espelho), 12,8 → 0,1 quadro/s, pior quadro 21,7 → 12,0 ms: só desenha quando entra ponto; **trocando de aba no gráfico**, 19,0 → 20,1 quadros/s, pior quadro 53 → 49 ms, laço 155 → 143 ms; **alternando monitoração, gráfico e tendências** (o cenário dos 91 a 93 ms da bancada 1), pior quadro 109 → 96 ms, laço 256 → 144 ms: **segue fora, e não é o que as etapas 1 e 2 atacam**; no pior quadro, 41,5 ms são leiaute e 53,7 ms desenho; **lista de exames e melhores minutos**, a busca 173 → 87 ms no pior caso, laço 247 → 160 ms, pior quadro 44 → 40 ms: caiu à metade e ainda para o laço. **Estouro de áreas: zero em todos os cenários** (o maior quadro teve 21 áreas no A1 e 14 no A2, contra 32): o `LV_INV_BUF_SIZE` fica como está, agora por medida. **Espera da GPU nos cenários reais com movimento: 2 a 6 % do tempo** (os 24 a 26 % são só do quadro cheio artificial): a etapa 3 valeria 1 a 3 ms nos quadros de 49 a 96 ms; a recomendação foi não mexer no LVGL por isso, e **o Thiago decidiu na mesma noite: "certo vamos ficar com a com lgvl"**, lido como ficar com o LVGL como está, sem a etapa 3. O próximo alvo é a troca de tela. **Nenhum cenário com movimento passou no critério** de 55 quadros/s e 33 ms. **Dúvida fechada na mesma noite:** na vista dos dois gráficos largos da monitoração, parada, a primeira medida do A2 teve um quadro de 72 ms (37,5 de leiaute) contra 18 ms do A1; uma repetição não valeu (o kit já estava na tela inicial, visto na captura); a segunda, com a captura conferida antes e depois, deu **pior quadro de 22,6 ms e leiaute de 2,2 ms**: os 72 ms eram a troca de vista caindo dentro da medida. O primeiro "C3" dos dois builds mediu essa vista, e não o gráfico de uma curva: o contador do espelho parado denunciou, e o cenário foi refeito como C3b. Na captura do C3b do A2 o rodapé mostra "th" onde a do A1 mostra "thiago": o Thiago confirmou que foi o nome que digitou naquele exame. O kit ficou com o A2 gravado. Estas medidas entraram nos documentos depois do `e9c1a38`, em commit próprio, só de documentos. Dois agentes leram o `main` em busca do que falta para os 55 quadros/s (relatório no cofre, `Sessões\2026-11-11 Caminho para os 55 fps.md`); o Thiago pediu um build da versão atual guardado, as etapas 1 e 2, e a etapa 3 (a espera da GPU por letra) só com o kit ligado. **Três binários em `D:\arquivo-capnografo\bancada-2\`**, com o roteiro (`ROTEIRO.md`): `A0-base` (o `7d83e8b`, byte a byte a B13), `A1-contadores` (a base mais os contadores, mesmo comportamento) e `A2-etapas-1-2`. **Etapa 1:** o `g_perf` ganhou 20 campos no fim (tempo até o desenho começar e o do leiaute, pixels a copiar entre os buffers, áreas invalidadas por quadro e estouros para tela inteira, pixels desenhados, espera da GPU, duração do espelho dos gráficos, do tique da monitoração e da busca dos melhores minutos); os de quadro saem de eventos do display, em `perf_measure.c`, e valem também no simulador; a espera da GPU é medida em `lv_draw_nema_gfx_stm32_hal.c` (DOC-SW-06 S-01); o `tools/bancada-desempenho.py` os lê, lê o cache de glifo e segue lendo o `.elf` da base. **Etapa 2, com a tela idêntica:** (a) o espelho dos gráficos ampliados só manda redesenhar o gráfico cujas séries, marcas ou faixas mudaram, em vez de todos a cada 500 ms; (b) nas telas com tarefa periódica, regravar o mesmo texto ou a mesma cor não pede desenho (`gui/guiSame.h`); (c) a busca dos melhores minutos lê cada amostra uma vez e soma os termos de um anel na mesma ordem da conta antiga, que ficou como referência e para a janela maior que o anel. **O `LV_INV_BUF_SIZE` NÃO foi mexido:** a hipótese era a monitoração passar de 32 áreas num quadro, e no simulador ela pede 17 (11 depois das correções); o contador de estouros decide no kit. **Medido no simulador, antes e depois:** tela inicial parada, 23 pedidos de desenho por disparo de 500 ms para 0; barra sem alarme, 3 por tique de 100 ms para 0; monitoração com os mesmos valores, 33 por leitura para 0, e com todos os números mudando, 43 para 19; gráfico ampliado parado, um redesenho do gráfico inteiro por disparo para 0. Bateria **1448 ok / 0 falhas sem janela** (`D:\arquivo-capnografo\referencias\navtest-1448-bancada2-sem-janela.log`), 0 nomes sumiram e 39 novos contra a rodada oficial de 1409; a **rodada oficial com janela, feita à noite com o OK do Thiago, deu os mesmos 1448 ok / 0 falhas**, sem nome sumido nem novo (`D:\arquivo-capnografo\referencias\navtest-1448-bancada2-oficial.log`). As 41 capturas, tiradas no mesmo dia da árvore sem as mudanças e com elas, são iguais fora a hora de início do exame escrita na tela. Na busca dos melhores minutos, a nota de cada posição é igual à da conta antiga bit a bit em sete exames de ensaio (comum, com suspeitas e NaN, empate, tudo suspeito, curto, 10 min a 1 s, janela maior que o anel). **Controles negativos** (`tools/controles/bancada-2.py`, 20 sabotagens, uma por build, sem janela): 19 pegas na primeira rodada e **uma passou verde**, a G4 (a comparação do espelho esquece as faixas de trecho inválido): no caso, a marca de evento do passo anterior ainda andava pela janela, e era a comparação das marcas que pedia o desenho. O caso foi refeito (a marca sai da tela, um disparo de controle dá zero pedidos, e só então a faixa entra; um caso a mais, daí os 1448) e a G4 passou a ser pega, com a G1 e a G3 repetidas e pegas; as 20 pegas. Sem controle, e dito no cabeçalho do arquivo: o `forca` do espelho ao abrir a tela, a amostra ilegível na busca rápida, e a espera da GPU e os tempos, que o simulador não tem como medir. O `A2` foi recompilado da árvore no fim e saiu byte a byte o guardado (`.hex` SHA-1 `d387570b`). Firmware `A2`: 521.852 B de código (+3.192 sobre a base), `.bss` +26,7 KB (o anel de 24 KB e as cópias dos gráficos), os 7 avisos de sempre, e `DEMO=0` compila. **Não verificado:** o build pelo CubeIDE. O Makefile do simulador precisou de um `qmake` para conhecer o `guiSame.h`: sem isso, mexer no cabeçalho não recompilava as telas. **O ramo `lvgl-9.6` não tem nada disto**, e a 9.6 espera a GPU depois de toda tarefa de desenho sem sistema operacional (`lv_draw_nema_gfx.c:382` no ramo): pode medir pior que a B13. Também se soube que **o firmware não usa ThreadX**: é um laço único (`LV_USE_OS LV_OS_NONE`), e a tarefa longa de uma tela para o desenho e a aquisição juntos.
>
> Antes, em **10/11/2026, bancada** — **PRIMEIRA SESSÃO NO KIT, COM O THIAGO NA FRENTE: A CAUSA DO PESO ERA A FONTE, E O CACHE DE GLIFO ENTROU, COM COMMIT A PEDIDO DO THIAGO E SEM PUSH; O KIT ESTÁ COM O B13.** Medidas em `D:\arquivo-capnografo\bancada-1\medidas.csv`, binários e telas na mesma pasta. B0 (`0813f7b`): tela inicial parada com pior quadro de 117 ms; monitoração 123 ms; troca de página 283 a 350 ms; estresse 4,4 quadros/s com 77 % do tempo na fonte. B2 (`LV_NEMA=0`) e B1 (`-O2`): mesmos números (estresse 4,6 e 5,0), então nem GPU nem otimização. B7 (cache em `Application/Fonts/tt_font.c`, 96 KB em `.bss`, `.bin` SHA-1 `ff4dec57`): parado 34 ms, monitoração 51 a 64 ms, troca de página 93 a 111 ms, estresse 29 quadros/s, fonte 2 %. Simulador com o cache, sem janela: 1403 ok / 0 falhas com os mesmos nomes, e 41 capturas iguais às do build sem cache, fora o minuto do rodapé em seis. Depois: rodada oficial 1409 ok / 0 falhas (`navtest-1409-cache-glifo-oficial.log`), capturas em `tiros-20261110-cache-glifo`, e seis controles negativos pegos (`tools/controles/cache-glifo.py`, logs em `controles-cache-20261110`). O sétimo caso e a recusa de caixa diferente vieram depois da oficial: 1410 ok / 0 falhas só sem janela. **Ainda fora do critério (55 quadros/s, nenhum quadro acima de 33 ms).** O Thiago vê a monitoração arrastada na B7: parte é o quadro de até 64 ms, parte é a tela atualizar a 2 Hz (`CAL_TASK_MS` 500), que é decisão dele mudar. **Defeito novo, visto no kit e não no simulador:** as teclas de símbolo do teclado (apagar, Enter, setas, teclado) saem como retângulos pretos com a GPU, e certas com `LV_NEMA=0`: é o desenho da fonte bitmap de reserva (Montserrat 14) pela NemaGFX; telas em `B0-teclado.png` e `B2-teclado.png`. **R16-05 medido:** de 730 a 3.150 submissões da GPU por segundo em uso, a numeração de 24 bits volta entre 1,5 e 6,4 h, menos que as 24 h de um exame. **Depois, na mesma sessão:** a causa dos retângulos é o `_draw_letter` de `lvgl/src/draw/nema_gfx/lv_draw_nema_gfx_label.c`, que decidia o formato pela fonte pedida e não pela que resolveu a letra; corrigido na árvore (SOUP alterado, sem commit) e visto certo no kit (`B8-teclado.png`). B8 = cache + essa correção, `.bin` SHA-1 `dfd244d7`, é o que está gravado. B9 (B8 com `-O2`): quadro cheio 29,1 ms contra 30,5. B10 (B8 com `LV_NEMA=0`): 36,1 ms. Ou seja, o quadro cheio da tela inicial custa uns 30 ms com qualquer uma, e 55 quadros/s com a tela inteira mudando não sai por aí. Teclado em estresse na B8: 49 ms. **O kit termina a sessão com o B13** (`.bin` SHA-1 `16e42e69`: o B12 mais a recusa de caixa diferente, com os mesmos números; parado 28 ms, quadro cheio 25 ms). **B12** (`.bin` SHA-1 `b6658560`): B8 mais um cache de métrica de glifo no mesmo `tt_font.c` (tabela de 1024 em `.bss`; o kerning segue calculado por par). Tela inicial parada: quadro típico 1,9 ms, pior 28 ms; estresse 24,9 ms por quadro cheio (37 quadros/s). Troca de página misturada: pior quadro 63 a 92 ms. Por tela, na B12: inicial e lista, pior quadro 41,6 ms; lista, abrir exame e "melhores 5 minutos", pior quadro 39,7 ms mas o laço fica 246 ms sem desenhar (AUD-CORE-APP-020 medido, com os exames curtos da demonstração); monitoração, gráfico ampliado e tendências, pior quadro 91 a 93 ms, com 49 a 50 ms de desenho. B11 (B8 sem o esmaecimento, só na cópia de bancada): pior quadro 109 a 129 ms, sem ganho; o esmaecimento não é a causa. Simulador com os dois caches, sem janela: 1403 ok / 0 falhas com os mesmos nomes, e 41 capturas iguais às do build sem cache, fora os minutos do rodapé em seis. A barra do kit passou a mostrar data e "Equipamento pronto" no meio da sessão; foi o Thiago que acertou o relógio durante os toques. Impressão dele da B12: "um pouco mais fluida que a primeira". **Próximos, em código:** a monitoração com gráficos (pior quadro 91 a 93 ms) e fatiar a abertura de exame e os melhores minutos (AUD-CORE-APP-020); e o R16-05 antes de exame longo. Não medidos: C4, C5, C6; B3 a B6 não compilados; a referência `GRAVAR-3` não foi gravada.
>
> Antes, no mesmo dia — **O DEV KIT CHEGOU E ESTÁ LIGADO NESTE PC (ST-LINK `0038000D4142501520353451`, COM4), COM O `0813f7b` GRAVADO.** Antes de gravar, a flash de fábrica (demo TouchGFX) foi copiada: `D:\arquivo-capnografo\bancada-1\fabrica-flash-4MB.bin`, SHA-1 `e37efd46`; só a flash interna. B0 compilado de cópia limpa (518.076 B, 7 avisos; `.bin` SHA-1 `d143019c`), gravado e verificado pelo gravador. Lido por SWD: `g_bootStep` 8, `g_falta` 0, `g_gpu2dErro` 0, 160 MHz; tela baixada e olhada (`B0-inicial-2.png`): tela inicial com "Relógio sem hora" e "nunca calibrado". Uma medida só, 10 s na tela inicial sem toque: 10 quadros/s, pior quadro 121 ms, pior desenho 99 ms, fonte 31 % do tempo, 785 submissões da GPU por segundo, o que faz a numeração de 24 bits voltar em 5,9 h (R16-05: menos que o teto de 24 h). **Nenhum toque foi feito, e o roteiro da bancada (C1 a C7, B1 a B7) não começou:** pede o Thiago na frente do kit. As variantes B1 a B7 e a referência `GRAVAR-3` não foram gravadas; a referência está em `D:\arquivo-capnografo\sandboxes-da-raiz-do-C\aud2\base\binarios-prontos\`. A verificação de 02/11 por dois agentes (11 de 14 sabotagens novas verdes, cinco defeitos baixos, documentos a corrigir) segue sem tratar: evidência em `D:\arquivo-capnografo\referencias\verificacao-agentes-20261102`.
>
> Antes, em **31/10/2026, noite** — **ACHADOS SEM TRAVA DA AUDITORIA: 030 A 034, 037 A 041, 043, 046, 048, 049, 051, 052 E 055.** Commit da prioridade 1 é o `f7534d6`, e o trabalho da noite veio no commit seguinte, os dois enviados ao GitHub em 01/11, a pedido do Thiago: 1403 ok / 0 falhas na rodada oficial. 30 controles negativos, sem janela, todos pegos pelo caso esperado: os 19 novos (B1 a B19), L4 e C5, com âncora nova, e os antigos dos caminhos alterados (P10, P11, P12, P19, P20, L3, L6, L7, L8); os demais controles antigos não foram repetidos, e as âncoras de todos conferem. **Sem placa.** Detalhe logo abaixo.
>
> Antes, em **31/10/2026** — **PRIORIDADE 1 DA AUDITORIA E ACHADOS MÉDIOS SEM DECISÃO CORRIGIDOS NO SIMULADOR: 001, 002, 003, 005, 006, 007, 012, 013, 017, 018 E N-3, E 019 EM PARTE.** O aviso de exame interrompido funciona no arranque real; os gráficos mostram sempre o exame certo e dizem de quem é; o painel do nitrogênio não atravessa paciente; a marca final vai ao arquivo; exame sem amostras não mostra o anterior; amostra corrompida fica fora do gráfico e do CSV; o exame começa inteiro ou nada muda; a busca volta ao cadastro com o digitado; a equação do predito persiste. Bateria: 1371 ok / 0 falhas na plataforma normal, 0 sumiram e 61 novos (`navtest-1371-aud-medios-oficial.log`), com 37 sabotagens novas pegas (23 em `auditoria-p1.py`, 14 em `auditoria-medios.py`), mais 13 antigas refeitas. **Heap do LVGL com folga curta, sem vazamento: ver abaixo.** **Commit `f7534d6`, sem placa.** Detalhe logo abaixo.
>
> Antes, em **30/10/2026** — **AUDITORIA DE `Core` E `Application/App`: 58 ACHADOS, QUATRO ALTOS, NENHUM CORRIGIDO.** Leitura arquivo por arquivo de 105 arquivos sobre o `c856017`, com cinco revisores, sete achados reproduzidos em execução e conferência contra DS14102, UM3223, ES0595 e RM0456. **O que muda para quem retoma: o aviso de exame interrompido (D-14, R16-07) não funciona no arranque real, e a bateria o dava por verificado.** Código e firmware não mudaram; os documentos foram postos em dia. Relatório em `HM_BL/Docs/AUDITORIA-CORE-APP-2026-10-30.md`, verificações em `Documentacao-SW-FW/14-VERIFICACOES-DA-AUDITORIA.md`, detalhe logo abaixo.
>
> Antes, em **28/10/2026, madrugada** — **D-20: O PROT VOLTA, PELO NITROGÊNIO URINÁRIO DE 24 H DIGITADO NO PRÓPRIO ARCO.** Pedido do Thiago em 27/10, com as duas escolhas dele nas perguntas. Tocar no arco PROT abre um teclado de números; com o nitrogênio, a proteína sai do VO2 e do VCO2 antes, e GORD, CARB e PROT somam 100 % da energia; sem ele, o PROT fica "--" e o resto é a D-19 ponto por ponto. O valor vai no cabeçalho do exame (formato v3, 108 bytes), no resultado e no CSV, e pode ser digitado depois, no botão "Nitrogênio" do resultado. Bateria **1310 ok / 0 falhas** na plataforma normal, duas vezes; 31 sabotagens, todas pegas; firmware 515.708 B de código (+5.296 B), `.bss` 2.474.816 B, sem aviso novo. As constantes e a faixa pedem conferência clínica. **O pacote 1.0.14 foi refeito com ela, e é o que vai para o médico**: `C:/dev/MetabolixM1_simulador_v1.0.14.zip`, SHA-1 `4beb541c`, conferido da cópia extraída pelo Explorador (bateria 1310 ok / 0 falhas, 41 capturas iguais, janela, toque real 6 de 6). Ver a seção da D-20 e a do pacote, logo abaixo.
>
> Antes, em **27/10/2026** — **PACOTE 1.0.14 DO SIMULADOR, PARA UM MÉDICO INTERESSADO NO APARELHO** (`C:/dev/MetabolixM1_simulador_v1.0.14.zip`, SHA-1 `54e505fc`). Build release do `ae5aede`, com uma folha simples (`LEIA-PRIMEIRO.txt`) no lugar do material da Advantech, e refeito na mesma noite a pedido do Thiago: imagem centralizada, título só com o nome e ampliação mais nítida (SHA-1 novo `54e505fc`). Da cópia extraída pelo Explorador, sem Qt no `PATH`: bateria 1262 ok / 0 falhas com os mesmos nomes, 41 capturas iguais fora a data, aberto com janela, e o toque real do Windows passando (6 de 6 em cada modo; saída 12 de 12). Ver a seção do pacote, logo abaixo.
>
> Antes, em **24/10/2026, noite** — **A INSTRUMENTAÇÃO DE QUADROS E O SCRIPT DA BANCADA, PARA O ROTEIRO DOS 60 FPS.** O `g_perf` ganhou onze campos no fim, lidos por SWD sem nada na tela: quadros entregues, tempo de desenho e da atualização inteira (último e pior), letras rasterizadas e o tempo delas, a leitura do toque, o relógio da própria leitura e um estresse que invalida a tela inteira (só no build de demonstração). O `tools/bancada-desempenho.py` tira endereços e deslocamentos do `.elf` pelo `gdb`, lê pela placa em `mode=hotplug` e imprime as taxas, com a volta da numeração da GPU (R16-05). Firmware pelo Makefile com os 7 avisos de sempre, +320 B; bateria sem janela 1262 ok / 0 falhas com os mesmos nomes; 7 capturas mudaram, todas na data (referência de 17/10), olhadas; o `--confere` do script com quatro sabotagens, todas pegas. **Nada disto rodou na placa ainda.**
>
> Antes, em **24/10/2026, tarde** — **O ROTEIRO DA PRIMEIRA SESSÃO COM O DEV KIT, COM FOCO EM 60 QUADROS POR SEGUNDO (`HM_BL/Docs/ROTEIRO-BANCADA-1-DEVKIT.md`).** O painel varre a 62,6 Hz, e o orçamento é 16 ms por quadro. Os suspeitos, lidos no código: a fonte TrueType rasterizada a cada redesenho e a GPU esperada a cada letra; o esmaecimento das páginas numa camada de 24 KB; a cópia entre os dois framebuffers pela CPU; o `-Os`. O build do Makefile de hoje tem o mesmo arranjo de RAM do `GRAVAR-3`, que rodou fluido. Antes da sessão, falta contar quadros entregues: hoje o `g_perf` conta voltas do laço. Só documentação.
>
> Antes, em **24/10/2026** — **A COBRANÇA AO FORNECEDOR DO MAG4 FOI ENVIADA, E O THIAGO ESPERA OS PROTOCOLOS REVISADOS; NESTA SEMANA CHEGA SÓ UM DEV KIT DO STM32U5, SEM O MAG.** Com o dev kit, entra na bancada o que não depende do MAG (item 2 da lista do que falta); o R-1 e o R-7 continuam esperando o MAG. Só documentação.
>
> Antes, em **23/10/2026, noite** — **A LISTA DO QUE FALTA POSTA EM DIA, E A ANÁLISE DAS NORMAS DE 16/10 REGISTRADA NO DOC-SW-01 §11.1.** Na lista: os nove achados da R16 que pedem a bancada, cada um com o que é; a pergunta da Owen na D-18; o desempenho essencial e a escolha de um processador entre as decisões; o que a análise das normas deixou para fazer sem a placa (MISRA, teste de unidade com cobertura, análise de pilha); e as normas sem nada escrito. No DOC-SW-01, a avaliação ponto a ponto contra a classe C, com os números de hoje, o que o texto de referência dizia e a norma não diz, e as duas recomendações; e a lista de normas corrigida, que dizia que a IEC 60601-1 é só da placa. Só documentação: nenhum código mudou.
>
> Antes, em **23/10/2026** — **ANOMALIAS CONHECIDAS DA NEMAGFX E DAS TRÊS BIBLIOTECAS ARDUINO LEVANTADAS (DOC-SW-06 §1.3): TRÊS POSSÍVEIS NA TELA DA PLACA, PARA OLHAR NA BANCADA, E UM DEFEITO LATENTE NO DRIVER DO CARREGADOR.** Da NemaGFX não há lista do fabricante; o rastreador do LVGL, que distribui o binário, foi percorrido, e o nosso `.a` é idêntico ao da 9.6.0 e do `master`. Podem aparecer na placa: ícones com cor errada, porque o `lv_conf.h` não pede o alinhamento de 4 bytes que a GPU exige (lvgl#9975, relatado no nosso kit); o resto de um rótulo em retângulos brancos depois de um caractere que falta na fonte (lvgl#9966, corrigido na 9.6.0); e um triângulo mais escuro nas barras de rolagem (lvgl#7337). E a lvgl#9362 mostra que a falta de espera da `40a64b3` já corrompeu o framebuffer de outra U5. Nas bibliotecas Arduino, nenhum CVE, e nada delas roda no kit; para a placa do produto, o `getRegister()` do BQ24295 grava 0x01 no registrador antes de ler (latente: hoje só lê registradores só de leitura), e o BQ27441 não espera os 66 µs que a TI pede entre pacotes. Só leitura e documentação: nenhum código mudou.
>
> Antes, em **17/10/2026, madrugada, perto das 4 h** — **R16-28, R16-29, R16-30 E R16-36 CORRIGIDOS NO SIMULADOR: A R16 FICA COM 27 DOS 36 ACHADOS CORRIGIDOS.** O que vem do disco passa a ser conferido (cabeçalho e amostras); o arquivo vazio de um começo que falhou é removido; o rasterizador tem o teto de 255; 31/02 não passa no cadastro, e a exportação que falha devolve o exame da tela. Ficam nove achados: R16-05, R16-14, R16-16, R16-17 e R16-31 a R16-34, que pedem a bancada (com o fio do VBAT do R16-11), e o R16-35, no `mag_uart.c` protegido. Bateria **1262 ok / 0 falhas** na plataforma normal, duas vezes; 8 sabotagens, todas pegas; firmware 510.092 B de código, `.bss` 2.474.688 B, sem aviso novo.
>
> Antes, em **17/10/2026, madrugada, mais tarde** — **R16-20, R16-21, R16-23, R16-24 E R16-25 CORRIGIDOS NO SIMULADOR.** No teto de 24 h com o armazenamento falhando, o fechamento é tentado uma vez por segundo; a cor do RQ julga o número mostrado, e os tempos da janela são os instantes gravados; duas notas da mesma amostra se juntam; os gráficos de um exame salvo usam o intervalo dele; o CSV não leva fórmula nem coluna partida no nome e nas notas. Bateria **1253 ok / 0 falhas** na plataforma normal, duas vezes; 13 sabotagens, todas pegas; firmware 509.916 B de código, `.bss` 2.474.688 B, sem aviso novo.
>
> Antes, em **17/10/2026, madrugada** — **R16-19, R16-22, R16-26 E R16-27 CORRIGIDOS NO SIMULADOR, COM AS DECISÕES D-16 A D-19.** Com mais de um alarme ativo a faixa mostra "+N"; o botão de gravar ignora o primeiro segundo depois de trocar de função; o predito é só de adulto, e percentual absurdo sai "--"; os arcos GORD/CARB passam à fração da energia, pela tabela de Lusk. Bateria **1242 ok / 0 falhas** na plataforma normal, duas vezes; 17 sabotagens, todas pegas; firmware 509.460 B de código, `.bss` 2.474.688 B, sem aviso novo.
>
> Antes, em **16/10/2026, noite** — **R16-11, R16-09 E R16-18 CORRIGIDOS NO SIMULADOR, COM AS DECISÕES D-15, D-11 E D-12.** O relógio antes de 2026 é relógio sem hora: o exame fica sem data, a idade do paciente indisponível, e um alarme técnico baixo pede para acertar; o seletor de ano começa em 2026. "Estável" na tela de resultado só com 5 min de amostras válidas e CV ≤ 10 %, a regra da monitoração; trecho mais curto sai "trecho curto". "Retomar" não tira mais o exame do encerrado. Bateria **1219 ok / 0 falhas** na plataforma normal, duas vezes; 20 sabotagens, todas pegas; firmware 508.756 B de código, `.bss` 2.474.672 B, sem aviso novo.
>
> Antes, em **16/10/2026, tarde** — **R16-13, R16-15 E R16-07 CORRIGIDOS NO SIMULADOR, COM AS DECISÕES D-13 E D-14.** A gravação de limites, ajustes ou calibração que falha vira alarme técnico baixo ("Ajustes não gravados - valem até desligar"), e a tela de limites não apaga mais o aviso de limites perdidos sem ter gravado (D-13). O espelho dos gráficos ampliados para ao sair da tela. O exame que um reinício interrompeu fica marcado, a tela inicial avisa, a lista e o CSV dizem "interrompido", e a gravação não recomeça sozinha (D-14). Decididas e a implementar: D-11 ("estável" no resultado), D-12 ("Retomar") e D-15 (relógio sem hora). Bateria **1189 ok / 0 falhas** na plataforma normal, duas vezes; 22 sabotagens, todas pegas; firmware 508.396 B de código, `.bss` 2.474.664 B, sem aviso novo.
>
> Antes, em **16/10/2026, fim da manhã** — **R16-03 COM A DECISÃO D-10 DO THIAGO: DEPOIS DO TETO DE 24 H O PACIENTE SEGUE LIGADO.** O teto finaliza e salva o exame sozinho, e o contexto ia para "encerrado", onde a D-1 cala os alarmes fisiológicos: com o paciente ventilado, um alarme de FiO2 ativo apagava na 24ª hora. Agora `examFlowPatientConnected()` (exame ao vivo, ou encerrado pelo teto) mantém os alarmes fisiológicos, a plausibilidade e o "Sem comunicação" do cabeçalho até começar outro exame; o encerramento pelo operador continua inibindo (D-1). Bateria **1165 ok / 0 falhas** na plataforma normal, duas vezes; 6 sabotagens, todas pegas; firmware 507.076 B de código, `.bss` 2.474.656 B, sem aviso novo. **Com isto ficam feitos os três itens do pedido de 16/10 ("faz 1, 2 e 3").**
>
> Antes, em **16/10/2026, meio da manhã** — **R16-04, R16-06, R16-08, R16-10 E R16-12 CORRIGIDOS NO SIMULADOR: O QUE VAI PARA O LAUDO E PARA O CSV.** O CSV de um exame contínuo sai igual exportado da lista ou aberto (uma regra de janela só); o "% do predito" do resultado é o do paciente do exame, na data dele, e a tela diz de quem e de quando é o exame; a exportação que falha no meio diz que falhou; o CSV traz o início e a versão; sem amostra válida, `--` e campo vazio, e "Nenhum trecho válido" no lugar de "Exame curto demais". Bateria **1155 ok / 0 falhas** na plataforma normal, duas vezes; 14 sabotagens, todas pegas; firmware 507.052 B de código, `.bss` 2.474.656 B, sem aviso novo.
>
> Antes, em **16/10/2026, manhã** — **R16-01 E R16-02 CORRIGIDOS NO SIMULADOR: SEM MEDIDA DE AGORA, O ÚLTIMO VALOR NÃO PASSA POR LEITURA.** Com o enlace caído ou com o quadro recusado do sensor, `hmbl.sensorData` guarda o último valor aceito, e até aqui tudo o tratava como leitura. Agora o `sensors.c` responde se há medida de agora (`sensorsReadingCurrent()`), e sem ela: a monitoração mostra `--` e "Sem comunicação" ("Sinal comprometido" com o quadro recusado); a janela de 5 min recomeça; a energia não soma; as curvas recebem ponto vazio; a amostra sai suspeita, com motivo de sensor, e os melhores 5 min não caem mais no trecho congelado. Bateria **1141 ok / 0 falhas** na plataforma normal, duas vezes; 14 sabotagens, todas pegas; firmware 506.196 B de código, `.bss` 2.474.640 B, sem aviso novo. Detalhe na entrada "16/10, manhã" de ONDE ESTAMOS e no §7 da revisão.
>
> Antes, em **16/10/2026** — **REVISÃO INDEPENDENTE POR QUATRO REVISORES: 36 ACHADOS, CINCO ALTOS, EM `HM_BL/Docs/REVISAO-2026-10-16.md`.** Pedida pelo Thiago em 15/10 (memória, segurança clínica, camada baixa, cálculos), só de leitura. Os altos: quadro recusado do sensor gravado como amostra válida (R16-01); enlace caído com a monitoração mostrando o valor velho como de agora (R16-02); o teto de 24 h calando os alarmes fisiológicos com o paciente ligado (R16-03, decisão do RT); o CSV de exame contínuo mudando conforme a navegação (R16-04); a numeração de 24 bits das listas da GPU que volta e faz a espera passar direto (R16-05, bancada). Nada corrigido ainda; a ordem sugerida está no §6 do documento.
>
> Antes, em **14/10/2026, noite** — **ANOMALIAS CONHECIDAS DOS SOUP: UMA AFETA O FIRMWARE.** Levantadas na web para LVGL, stb_truetype, USB da ST e newlib (DOC-SW-06 §1.3). A que afeta: no LVGL 9.5.0 sem sistema operacional, a NemaGFX dá a tarefa por pronta antes de a GPU terminar; a 9.6.0 corrigiu (commit `40a64b3`). Latente e nunca visto; **não foi aplicada**, porque mexe na sincronia da GPU e só se mede no alvo: está na lista da bancada. A 9.6.0 também corrige dois laços infinitos, que, lidos pelos diffs, pedem condições que o aparelho não monta (raio enorme; mínimo e máximo de tamanho): pouco prováveis como causa do P-02. Subir de versão ou aplicar uma a uma é decisão do projeto. stb_truetype, USB e newlib: os CVEs publicados não se aplicam, e o porquê está conferido no binário.
>
> Antes, na mesma noite, commit `034b639` — **A CAPTURA DO ROTEIRO É REPRODUZÍVEL, E HÁ UMA FERRAMENTA QUE ACUSA A TELA QUE MUDOU.** Na captura o relógio do LVGL anda em tiques fixos, e três rodadas da mesma árvore deram as mesmas 41 fotos. Com `tools/compara-capturas.py`, olha-se uma rodada inteira e, nas seguintes, só as telas acusadas. Referência: `D:/arquivo-capnografo/referencias/tiros-20261014-relogio-virtual`. Bateria **1121 ok / 0 falhas**.
>
> Antes, na mesma tarde, commits `7a4be4a` e `4a880b2` — **A VERIFICAÇÃO QUE NÃO ERA REFEITA DESDE 22/09: CAPTURAS EM INGLÊS, ESPANHOL E NOS TEMAS CLARO E CONTRASTE, E O TOQUE REAL DO WINDOWS.** O Thiago voltou, viu a sessão reiniciar e mandou seguir até o fim do uso. As 164 capturas foram olhadas uma a uma; acharam "1 exames" na busca de paciente, nos três idiomas, corrigido com `txtExams()` e três casos. Toque real: sete dos oito modos passaram: o padrão (mouse e toques de 10, 80 e 150 ms e duplo, 6 de 6 cada, nenhum clique de mouse duplicando toque), --widgets, --usb e --barra; --nota, --abortar e --arrasto com mouse e dedo iguais em todas as checagens. No --saida as sete checagens do gesto passaram, e as cinco da seta do mouse ficaram inconclusivas: o Windows não via mouse ligado (SM_MOUSEPRESENT = 0) e assim esconde a seta no sistema inteiro; refazer com o mouse ligado. Bateria **1121 ok / 0 falhas**; firmware 505.708 B.
>
> Antes, na mesma madrugada, commit `8cec9c6` — **GRUPO 5, QUINTA LEVA: ALVO DE TOQUE NAS TELAS MODAIS E CINCO ITENS DA AUDITORIA DE TEMAS.** Cada tecla dos dois teclados, em todos os modos, passou a ser medida pela área de clique que o LVGL usa (a menor tem 64×58 px), e o painel da nota com o teclado aberto também; o contorno de edição deixou de ser o vermelho de alarme (A-07); o seletor de tema tem caso que casa cada opção pelo nome nos três idiomas (A-11); e A-09, A-10 e A-13 foram feitos sem caso (latentes ou comentário). Bateria **1118 ok / 0 falhas**; firmware 505.684 B. **Do grupo 5 sobram A-05 e A-08, que são decisões de desenho, e A-06 e A-12, de bancada.**
>
> Antes, na mesma madrugada, commit `91e7e38` — **GRUPO 5, QUARTA LEVA: `-Wextra` NO MAKEFILE DO FIRMWARE, SEM AVISO NOVO E SEM DEFEITO ACHADO.** Antes de ligar, duas passadas numa cópia (`-Wextra`, e depois sombra, formato, condição duplicada, ponteiro nulo e promoção a `double`) não acharam defeito no código próprio; os detalhes estão na seção "grupo 5, quarta leva". Os `check-arm*.sh` não existem mais e o backlog dizia que estavam quebrados. **Do grupo 5 sobram o alvo de toque nas telas modais e a auditoria de temas A-05 a A-13.**
>
> Antes, na mesma madrugada, commit `cb28e87` — **GRUPO 5, TERCEIRA LEVA: SEM RQ, OS ARCOS DE SUBSTRATO E O RQ MOSTRAM "--"; A GUARDA DE `MemVertex` GANHOU CASO; A ESPECIFICAÇÃO DO MAG4 FOI ATUALIZADA E HÁ UM RASCUNHO DE COBRANÇA.** Feito com o Thiago fora do PC, que delegou a tela, os commits e os pushes até o fim do uso da sessão. A monitoração mostrava "GORD 100 %", "CARB 0 %" e RQ "0,00" em âmbar quando não há VO2 (P-12); agora `--` em cor neutra, e RQ medido fora da faixa continua em âmbar. O `ESPEC_INTERFACE_MAG4.md` ganhou uma seção de 14/10 com quatro perguntas novas (condição do gás, validade da calibração, leitura de ar, recusa de comando) e perdeu duas afirmações envelhecidas; o `RASCUNHO-MENSAGEM-MAG4.md` é a mensagem curta para o Thiago revisar e enviar. Bateria **1111 ok / 0 falhas**; firmware 505.668 B.
>
> Antes, na mesma data, commits `bc53901` e `63905db` — **GRUPO 5, SEGUNDA LEVA: OS DRIVERS ANTIGOS DE SpO2 E EtCO2 SAÍRAM, E A TELA DE LICENÇAS CITA AS TRÊS BIBLIOTECAS QUE FALTAVAM.** Os drivers eram inertes (nenhuma das duas UARTs é inicializada e a HAL recusava o `start()`), mas o de SpO2 estava preso à UART4 do MAG; foram apagados do repositório com o OK do Thiago, e nenhum símbolo deles sobra no ELF (P-21 controlado). A tela de Licenças passou a citar `String` e `BQ24295` (LGPL) e `BQ27441` (MIT, pelo repositório de origem); o texto completo da LGPL não está na tela, e se isso basta é da análise jurídica. Bateria **1103 ok / 0 falhas**; cinco sabotagens, todas pegas; firmware 505.428 B. **O resto do grupo 5** (alvo de toque nas telas modais, auditoria de temas A-05 a A-13, mais avisos de compilação e os `check-arm*.sh`, o caso do `MemVertex`, os arcos com "GORD 100 %") **fica para depois da bancada.**
>
> Antes, em **13/10/2026**, commit `decf2cd` — **GRUPO 5 DA LISTA DE PENDÊNCIAS, PRIMEIRA LEVA.** O Thiago pediu a lista completa do que falta e, dela, "faz o grupo 5 começando pelo aviso do teto de 24 h". Entraram: **o aviso do encerramento pelo teto de 24 h** (P-23: texto e cor próprios na monitoração e na tela inicial; não é alarme; o recomeço do exame contínuo segue em aberto); **casos de bateria para a persistência de ajustes e de limites** (RS-ARM-05 e RS-ALM-11 não tinham verificação automática); e **a faixa de alarme conferida nas 41 telas do roteiro** (RS-ALM-07). Bateria **1099 ok / 0 falhas**; quinze sabotagens, todas pegas; captura 41/41; firmware 503.548 B. **Falta do grupo 5:** alvo de toque nas telas modais, tirar do build os drivers de SpO2 e EtCO2, citar três bibliotecas na tela de Licenças, itens A-05 a A-13 da auditoria de temas, compilar com mais avisos, os scripts de checagem ARM e um caso para a guarda de `MemVertex`.
>
> Antes, em **12/10/2026** — **P-25 IMPLEMENTADO NO SIMULADOR (decisão D-9 do Thiago), commit `419b12b`: AS CURVAS DO EXAME ANTERIOR NÃO APARECEM MAIS EM "PRONTO".** A história da monitoração zera ao começar um exame novo e ao abortar a gravação, e o cadastro e a calibração não a alimentam; quem volta para olhar um exame finalizado continua vendo as curvas dele. Bateria **1074 ok / 0 falhas**, os 1065 anteriores conferidos pelo nome; oito sabotagens, todas pegas. Captura 39/39, olhada; firmware 503.092 B. **Regra nova de trabalho:** bateria, captura e sabotagem abrem o simulador e tomam a tela do PC; só rodam com o aviso do Thiago, e o ensaio antes é na plataforma sem janela. Ficam abertos o P-23 (teto de 24 h × exame contínuo), a recusa do sinal negativo na entrada e o CV populacional × amostral. A Fase 3 pede a bancada: em 12/10 não havia ST-LINK ligado.
>
> Antes, em **08/10/2026, madrugada** — **FASE 2 IMPLEMENTADA NO SIMULADOR: R-5 E R-9** (commit `b52c7ea`, de 12/10). Commit e push em 12/10/2026, com o "seguimos" do Thiago; a árvore é a verificada em 08/10, sem mudança depois. **R-5:** sem consumo medido (VO2 abaixo de 1 mL/min, ou VCO2 negativo) o RQ e o REE valem zero, em vez de RQ infinito e de gasto sem oxigênio; o CV sem dado passa a ser "sem dado" (`--`) na monitoração, no painel de Info, no resultado e no CSV, onde saía "0 %" em verde e "estável". **R-9:** todos os vetores estáticos do rasterizador de fontes ganharam limite; o que não cabe não é desenhado. Bateria **1065 ok / 0 falhas**, os 1034 anteriores conferidos pelo nome; vinte sabotagens, uma por build, todas pegas (uma do R-5 passou verde na primeira rodada e mostrou um teto que eu tinha duplicado). Captura 39/39, olhada; firmware 503.092 B. **No alvo falta ler.** Ficam abertos: a recusa do sinal negativo na entrada (pede o contrato do MAG4), P-23 e P-25. Das fases do backlog resta a **Fase 3**, que pede a placa e o MAG na bancada.
>
> Antes, em **08/10/2026** — **TOQUE REAL: `--nota` E `--arrasto` VOLTARAM A CHEGAR AO QUE TESTAM** (commit `8160da3`). Só verificação: `HM_BL/Application` não mudou, e a Fase 1 segue fechada no simulador. Os dois modos andavam pelo tour com PageDown e ficaram trancados na tela 14 desde o R8-02 (24/09). O `--nota` passou a chegar pelo **fluxo real** (F2 e dois cliques de mouse); o `--arrasto`, por um **gancho de teste do simulador**, `HM_BL_TOUR=30`, que passa pela mesma guarda das teclas (`tourOpen`) e só vale no arranque. **Código 0 nos dois**, com o mouse e com o dedo (4 e 3 checagens), cinco rodadas de cada; nove sabotagens novas, uma por build, todas pegas; bateria **1034 ok / 0 falhas** com os nomes de 07/10 conferidos, e a guarda do R8-02 vista falhar em dois casos com ela desfeita no lugar novo. Commit e push em 08/10, com o OK do Thiago. Não cobre: painel físico, o alvo, nem os outros modos do toque real, que seguem sem refazer desde 22/09. **P-23 e P-25 seguem abertos.** Próximo: Fase 2 (R-5 e R-9).
>
> Antes, em **07/10/2026** — **FASE 1 FECHADA NO SIMULADOR: R-8 IMPLEMENTADO, COM A GUARDA DO P-24.** Abortar pede confirmação de dois toques (D-5): o primeiro toque abre a pergunta "Deseja realmente cancelar este exame?", e o exame segue gravando por trás. Cadastro e calibração não se alcançam mais gravando. Bateria **1034 ok / 0 falhas**; Dez sabotagens (`tools/controles/r8.py`), uma por build, todas pegas. Captura 39/39; firmware 502.532 B. **Com toque real do Windows a pergunta foi exercitada na noite de 07/10** (`tools/toque-real-windows.py --abortar`, modo novo: código 0, 12 checagens com o mouse e 12 com o dedo; sete sabotagens, uma por build, todas pegas; commit e push em 08/10, com o OK do Thiago). **No alvo falta exercitar.** De passagem: o `--nota` não chegava mais à sua tela (rodado: inválido, código 3) e o `--arrasto` usava o mesmo caminho (achado de 07/10, corrigido em 08/10). Em 07/10 o Thiago delegou a escolha sobre os pontos abertos em 06/10: o P-24 entrou; **P-23 e P-25 seguem abertos**, com proposta (em "ONDE ESTAMOS"). Próximo: Fase 2 (R-5 e R-9).
>
> Antes, em **06/10/2026** — **FASE 1: R-4 IMPLEMENTADO, E O ROTEIRO DE CAPTURA CORRIGIDO** (commit `bba6019`). O relógio do exame saiu do timer da tela: `examTimerTick(deltaMs)`, chamado do laço principal, com o tempo real (D-4); depois de um atraso, uma amostra só; teto de 24 h, com o exame finalizado e salvo. Bateria **1014 ok / 0 falhas**, os 988 anteriores conferidos pelo nome; cinco sabotagens do R-4 e cinco do roteiro, todas pegas. Firmware 500.540 B. **No alvo falta medir.** Olhar as capturas refeitas mostrou que o roteiro fotografava o ar no lugar do paciente desde o R-2, e duas telas com "Falha ao gravar" pelo menos desde 22/09: corrigido, e a bateria passou a percorrer o roteiro. **Três pontos ficam para o Thiago decidir** (em "ONDE ESTAMOS", no bloco de 06/10). Da Fase 1 falta o R-8.
>
> Antes, em **25/09/2026, noite** — **R-2 E R-3 IMPLEMENTADOS** (commit `c97d105`, bateria 988/0). No mesmo dia, **OS ACHADOS DA AUDITORIA DA DOCUMENTAÇÃO FORAM APLICADOS** (frentes 1 e 2, autorizadas pelo Thiago). Frente 1: SOUP completa, com as três bibliotecas que faltavam e o legado da MDI; ThorVG fora; build oficial = CubeIDE (decisão do Thiago), com a lacuna de não existir a configuração `DEMO=0`; LGPL registrada como risco de conformidade legal; diagramas, relatório e matriz corrigidos; cadeia perigo → requisito → teste; registro de mudanças reconstituído; gerador das tabelas em `tools/gera-rastreabilidade.py`. Frente 2: **34 casos novos** (`runAuditoriaTests`), bateria **966 ok / 0 falhas** com os 932 anteriores conferidos pelo nome; oito sabotagens, uma por build, cada uma derrubando só os casos do próprio requisito. Firmware 500.180 B. Ficam as lacunas de processo da norma e as decisões da empresa.
>
> Antes, em **25/09/2026, tarde** — **A DOCUMENTAÇÃO FOI AUDITADA E AINDA NÃO PASSOU.** Um agente sem contexto, no papel de auditor externo, concluiu que o conjunto `Documentacao-SW-FW/` **não pode ir para um auditor como está**: 18 achados, um bloqueador (três bibliotecas de terceiros no binário fora da lista de SOUP, duas delas LGPL). Nada foi aplicado. Relatório inteiro em `Documentacao-SW-FW/AUDITORIA-2026-09-25.md`; o plano está na seção "AUDITORIA DA DOCUMENTAÇÃO".
>
> Antes, em **25/09/2026** — **DOCUMENTAÇÃO DE AUDITORIA DE SW/FW** (IEC 62304) em `Documentacao-SW-FW/`: 14 documentos, do plano ao registro de liberação, com os esquemas de arquitetura, a matriz requisito → teste e a lista de decisões que são da empresa (classe de segurança, severidades, limiares, D-1 a D-8). Conferidos no código; nada aprovado formalmente ainda. E a **nova emissão do `RELATORIO_SW_FW.md`**, de 24/09. O código não mudou.
>
> Antes, em **24/09/2026, noite** — **FASE 1: OS CINCO ITENS SEM DECISÃO CORRIGIDOS.** São o R3-04 (Info com resumo de outro exame), o R3-05 (cronômetro), o R4-02 (entrar na tela andava o exame), o R4-03 (energia em double) e o R8-02 (teclas do tour no simulador). A bateria dá **932 ok / 0 falhas**, com os 913 de antes conferidos pelo nome e 19 casos novos. Cada caso novo passou pelo controle negativo, uma sabotagem por build. O firmware compila com 500.172 B. Continuam faltando as cinco decisões do Thiago para o resto da Fase 1.
>
> Antes, em **24/09/2026** — **SEGUNDA REVISÃO DA FASE 1.** Um segundo agente sem contexto confrontou a primeira revisão com o código, só nos itens da Fase 1 (R-2, R-3, R-4, R-8). Ele mediu no simulador, com uma sonda. **Confirmou** o histórico que atravessa exames, o relógio por contagem e o abortar que apaga com um toque. **Refutou** que faltar alarme fisiológico no cadastro e na calibração seja defeito: é decisão escrita no código. **Achou três defeitos novos**, um de gravidade alta: o painel Info mostra o resumo de outro exame com o nome do paciente atual. Deixou **cinco decisões** para o Thiago (seção "SEGUNDA REVISÃO — FASE 1"). A bateria passa 913/0 com todos os defeitos presentes. **Nenhum código mudou.**
>
> Antes, em **23/09/2026** — **FIRMWARE REVISADO E CONGELADO.** Uma revisão independente do firmware (agente sem contexto) concluiu que ele serve **só como demonstrador de interface**: nenhum dado real chega do MAG, não há watchdog, "exame ativo" tem várias definições e o histórico não zera entre exames. Os achados viraram o backlog R-1 a R-9, com a ordem de ataque decidida pelo Thiago (seção "REVISÃO INDEPENDENTE DO FIRMWARE"). **Nenhum código mudou:** o firmware fica no `3a36955` até a próxima rodada. De quebra, o revisor achou um erro na mensagem do grupo: o máximo de FR **nasce ligado em 35**, e não "tudo desligado". A mensagem foi corrigida.
>
> Antes, em **22/09/2026, noite** — **CICLO DO SIMULADOR FECHADO.** O pacote **1.0.13** (`C:/dev/MetabolixM1_simulador_v1.0.13.zip`, SHA-1 `795c239b…`) está **aprovado e congelado** para a apresentação na Advantech, com a tag **`v1.0.13`** no `1807cff`. Uma **auditoria externa independente** (agente sem o contexto da sessão) deu **GO com condições**: nenhum bloqueador; o alto risco é o alarme de FR baixa se alguém carregar os limites sugeridos (o exame novo tem FR = 0). As condições foram para a mensagem do grupo. **Próximo passo: a instalação pelo Ricardo ou pelo Vítor e o teste no painel físico.** **Comece por "ONDE ESTAMOS", logo abaixo.**
> Ponto de partida para retomar o trabalho. Sessão nova lê daqui antes de mexer
> em qualquer coisa, e atualiza isto ao sair.

---

## 🧹 ACHADOS SEM TRAVA DA AUDITORIA (31/10/2026, noite)

**Pedido do Thiago:** *"pode fazer o commit do que foi feito e seguir com os que podem
ser feitos"*. O commit do que estava feito é o `f7534d6`, conferido numa cópia
limpa: firmware com 516.604 B de código e 7 avisos, igual à árvore. O trabalho abaixo
veio no commit seguinte, com o push dos dois, quando ele pediu em 01/11: *"pode fazer o
commit e o push"*.

| Achado | O que mudou | Onde |
|---|---|---|
| 030 | A marca e a nota só saem da fila quando a amostra entra no arquivo: recusada a amostra, vão na seguinte. No CSV, nota sem amostra não segura mais as seguintes, inclusive em arquivo já gravado | `examFlow.c`, `examStore.c` |
| 031 | Leitura de nota que falha faz a exportação devolver falha | `examStore.c` |
| 032 | O id do exame fechado é guardado antes de fechar, e não relido da lista: a leitura que falha depois não vira "falha ao salvar", nem derruba a D-10 no teto | `examFlow.c` |
| 033 | `examFlowNotifyDeleted`: apagar o exame da monitoração leva a sem exame; apagar o interrompido tira o aviso | `examFlow.c`, `gui/examList.c` |
| 034 | O painel Info aberto acompanha a medida, sem refazer a escolha do dia | `gui/calorimeter.c` |
| 037 | `PRED_AGE_INFANT`: idade conhecida abaixo de um ano não é "desconhecida". Sem predito nas seis equações, na monitoração e no resultado | `predicted.c`, `gui/calResults.c` |
| 038 | A tela inicial pergunta por `sensorsReadingCurrent()`: quadro recusado sai `--` | `gui/calHome.c` |
| 039 | Restaurar padrões pede confirmação, nomeando o que se perde, nos três idiomas | `gui/calCalib.c`, `i18n.*` |
| 040 | O Info usa `predictedPercent()`: acima do teto, sem percentual | `gui/calorimeter.c` |
| 041 | O painel do nitrogênio passou a `USER_2` | `gui/nitroPanel.c` |
| 043 | Depois do `alarmsInit`, o enlace volta a ser declarado caído, se ele não subiu | `app.cpp` |
| 046 | Saíram `recording`, `showAverage`, `iginore*`, `EtCo2`, `Spo2`, `*Wave`, `PR`, `time` e `STR_PATIENT_NAME_SIZE`. O `mktime` ficou: ele preenche o `tm_wday` | `app.h`, `gui/general.c` |
| 048, 051, 052, 056 | Comentários; o `_Static_assert` tautológico saiu | `board_shim.c`, `main.h`, `lv_conf.h`, `Rtc.hpp`, `app.*`, `Makefile`, `sensors.c`, `examStore.h`, `mdiTheme.c`, `mag.c` |
| 049 | DOC-SW-05 cita função, e não número de linha | `05-PROJETO-DETALHADO.md` |
| 055 | SVGs e gerador em `tools/icons/`, com caminho relativo | `tools/icons/`, `gui/lucide.*` |
| 027, parte | O aviso no roteiro da bancada. O comentário de `demo_backends.c` continua falso: arquivo protegido | `ROTEIRO-BANCADA-1-DEVKIT.md` |

**Escolhas minhas, que o Thiago pode mudar:**

- **Apagar o exame encerrado pelo teto não leva a sem exame:** o paciente segue ligado, e a
  D-10 manda manter os alarmes. O exame sai do estado, e o nitrogênio recusa gravar nele.
- **A marca de uma amostra recusada vai no instante da amostra seguinte,** e não no pedido.
- **`DEMO=0` agora arranca com o alarme de enlace aceso, e ele fica:** ninguém roda
  `sensorsTick` nesse build (N-7). É o que o `sensors.c` promete, mas muda a tela.
- **Nascimento no futuro segue idade desconhecida,** e não menor de um ano: ESPEN e Owen calculam.
- **Do 046 não saíram `sensorSpO2`, `sensorCO2` nem o enum:** o enum indexa `Alarms[]`, e a
  ordem dele decide o FR máximo ligado de fábrica, que é decisão do RT.

**Como foi verificado.** Cada caso entrou ANTES da correção: 17 falhas
(`D:\arquivo-capnografo\referencias\navtest-baixos-vermelho.log`). Depois, 1403 ok / 0
falhas na **rodada oficial** (Thiago liberou a tela), 0 sumiram e 32 novos contra os 1371;
log em `navtest-1403-aud-baixos-oficial.log`. 30 controles negativos, sem janela, todos pegos pelo caso esperado: os 19 novos (B1 a B19), L4 e C5, com âncora nova, e os antigos dos caminhos alterados (P10, P11, P12, P19, P20, L3, L6, L7, L8); os demais controles antigos não foram repetidos, e as âncoras de todos conferem. Capturas na plataforma normal: 41,
7 diferenças contra `tiros-20261031-aud-p1`, as mesmas da rodada sem janela. Abri a 14 e a
32: nos gráficos só a hora do rodapé, e na 14 a variação em `0%`, e não `--`, porque o Info
agora acompanha a medida. Nova referência: `tiros-20261031-aud-baixos`. Firmware pelo
Makefile: 518.076 B de código, `DEMO=0` 515.908 B, os 7 avisos de sempre. Sem placa.

**O que ficou de fora, e por quê:** 029, 035 e 045 são decisões (§14); 036 pede lugar de
mensagem na tela geral, e a recusa do RTC só existe na placa; 042, 044, 053 e 058 pedem
placa; 047 é jurídico; 050 quebraria os atalhos da bateria, e o desenho depende da
decisão do 010; 054 fica porque a remoção em lote depende do Anexo A, que não entrou no
documento, e o `FT5xx6` pode ser da placa do produto.

**O que falta:** as decisões do DOC-SW-15, e a placa.

---

## 🛠️ PRIORIDADE 1 DA AUDITORIA E ACHADOS MÉDIOS SEM DECISÃO (31/10/2026)

**Pedidos do Thiago.** Em 30/10, a prioridade 1 da §16. Em 31/10, ao desligar o
monitor: *"pode seguir ate terminar faz a de maior e media prioridade amanha reviso"*.
Li assim: a prioridade 2 da §16 são decisões do RT, que não entram em delegação, e
por isso viraram o DOC-SW-15, com proposta; dos achados de severidade alta e média,
corrigi os que não dependem de decisão, de bancada nem de arquivo protegido. O commit
veio depois, a pedido dele: `f7534d6`. Cada caso entrou ANTES da
correção e foi visto falhar: 28 falhas na primeira leva
(`D:\arquivo-capnografo\referencias\navtest-p1-vermelho.log`). Na segunda, 14
(`navtest-p2-vermelho.log`), das quais 9 sumiram com a correção. As outras 5 eram
montagem minha: três da equação rodavam sem backend de ajustes e foram refeitas, e
quem prova a regra são os controles M10 a M13; um caso inválido saiu; o piso de heap
era chute e virou 12 KB, como guarda de regressão.

| Achado | O que mudou | Onde |
|---|---|---|
| 001 | `examFlowInit` não apaga mais o aviso: ele vale até começar a gravar outro exame, como a D-14 diz. O simulador instala o armazenamento antes do `main_app`, como o `main.c` | `examFlow.c`, `lvglsimulator.cpp` |
| 002 | Toda abertura diz a fonte, e o rodapé da tela de gráficos diz paciente e data, do cabeçalho do exame mostrado | `calCharts.c`, `calorimeter.c`, `calResults.c` |
| 003 | Exame salvo lê sempre o arquivo. Total de energia de outro exame sai `--`, e o do exame em curso não congela mais com a janela afastada | `calCharts.c` |
| 005 | O painel do nitrogênio fecha ao voltar à monitoração, no botão da barra e ao abrir outro resultado | `calorimeter.c`, `calResults.c` |
| 006 | Ao finalizar ou no teto, com marca pendente, grava-se uma amostra final com ela, fora da cadência, como depois de um atraso (D-4). Segunda nota que não cabe diz que não gravou; nota recusada vira alarme; o painel da nota fecha quando o exame acaba, e diz se perdeu texto | `examFlow.c`, `calorimeter.c` |
| 007 | Exame sem amostras mostra o nome dele, `--`, "0 amostras" e nenhuma curva, e somem Tendências e Nitrogênio | `calResults.c`, `examResults.c` |
| 012 | A equação do predito grava com os ajustes, num byte do `pad`, sem mudar `sizeof`. Bloco antigo lê 0, Harris-Benedict. A tela de ajustes mostra a que vale, e restaurar a fábrica volta ao padrão | `settingsStore.c`, `appDefaults.c`, `calSettings.c` |
| 013 | `examSampleMeasurable`, um predicado para resultado, gráfico e CSV. No CSV, campo vazio com o motivo "valor ilegivel" | `examStore.c`, `calCharts.c`, `examResults.c` |
| 017, N-3 | O arquivo abre antes de falar com o MAG: recusado, o analisador, o nitrogênio e o intervalo ficam como estavam. Cadastro novo com gravação em curso encerra o MAG | `examFlow.c` |
| 018 | "Voltar" da busca volta ao cadastro sem repreencher: nome, nascimento, peso e altura digitados continuam | `calPatients.c`, `testFlow.c` |
| 019, em parte | Pisca e pulso guardam o resto do tique: com 100 ms, a média é a do projeto, e cada fase oscila um tique. Falta o delta real (R16-14) e a conferência contra a norma | `alarms.c` |
| 024, 026 | Só comentários: `beep()` não é o alarme, e nenhuma conta lê os fatores do cilindro | `app.cpp`, `Makefile`, `calibration.*` |

**Heap do LVGL, achado pelo controle P8.** Sabotada, a bateria caiu sem registro. O
`gdb` mostrou o porquê: o pool esgotou, o `lv_malloc_zeroed` do `update_obj_state`
devolveu NULL, e o LVGL escreve nele sem conferir. Medi por bloco da bateria e por 20
ciclos completos de uso: **não há vazamento** (6.857 a 6.865 blocos), e 23 KB eram
fila de `lv_obj_delete_async` parada, porque aquela parte da bateria não roda o laço
do LVGL. Mas **a folga é curta**: com todas as telas criadas sobram 43 KB de 465, o
maior bloco tem 15 KB e o pico é de 448 KB. O comentário do `lv_conf.h` dizia 52 %. É
em ponteiro de 8 bytes: **a placa, de 4, não foi medida**. Registrado no DOC-SW-10;
a decisão entre aumentar o pool e criar telas sob demanda depende da medida na placa.
Os casos "heap: …" foram provados pelos controles M15 (vazamento de 400 B por ciclo) e
M16 (piso). Um vazamento grande não chega a eles: sem o `lv_obj_delete_async(kb)` do
painel do nitrogênio a bateria cai antes, com 136 B livres, agora no assert do LVGL ao
criar o teclado. Por isso a M14 saiu do controle, com o motivo escrito lá.

**Duas escolhas minhas, que o Thiago pode mudar:**

- **O marco da D-14 ficou o texto dela:** o aviso some ao começar a gravar, e não ao
  tocar em "Novo exame". É a pergunta 11 da §14.
- **Total de energia de exame salvo é `--`, e não reconstruído do arquivo:** a soma
  sobre as amostras não é a mesma conta da monitoração, e daria dois números para o
  mesmo exame. Curva e marcas do tile somem junto.

**Processo (item 7).** `itReinicia()` passou à ordem do aparelho, e foi isso que
derrubou o "R16-07: …". A bateria espera o splash acabar: ela começava por relógio,
com ele em pé. Revisei os `calChartsSetSource` da bateria: agora equivalem ao toque.
O alarme ganhou caso com `ALARM_TICK_MS`, que mudou do `app.cpp` para o `alarms.h`.

**Como foi verificado.** 1371 ok / 0 falhas na plataforma normal, 0 sumiram e 61 novos (`navtest-1371-aud-medios-oficial.log`), os 1310 de 28/10 pelo nome. Controles: 37 sabotagens novas pegas (23 em `auditoria-p1.py`, 14 em `auditoria-medios.py`), mais 13 antigas refeitas.
Rodaram numa cópia isolada, que difere da árvore só em comentários e no `#include` do
`calPatients.c`. Capturas na plataforma normal: 41, das quais 24 idênticas à referência
de 28/10, 7 só com a data do dia e 10 gráficos com o rodapé novo, as 17 abertas; a
referência nova é `tiros-20261031-aud-p1`. Firmware pelo Makefile: 516.604 B de código
(+896 B), `.bss` 2.474.832 B (+16 B), os 7 avisos de sempre; `DEMO=0` compila (514.436
B de código). O firmware pegou um protótipo que faltava e o compilador do simulador
deixou passar.

**O que ficou de fora, e por quê:** 004, 021, 024 (som), 025 e 028 pedem trabalho novo
ou decisão; 008, 009, 010, 011 e 016 são decisões (DOC-SW-15); 014, 015, 020 e 057
pedem backend ou placa; 022 mexe em periférico sem bancada; 023 e 027 mexem em
arquivo protegido. Na prioridade 3, seguem 043 e N-7.

**O que falta:** a placa. O pacote
1.0.14 entregue continua com os defeitos antigos, e a tag `v1.0.14` segue sem criar.

---

## 🔎 AUDITORIA DE `Core` E `App` — 58 achados, nenhum corrigido (30/10/2026)

**Pedido do Thiago, só leitura.** `HM_BL/Core` e `HM_BL/Application/App`, sobre o
`c856017`: 103 arquivos lidos por inteiro, 2 em parte (`Logo.c` e `battery.c`).
Cinco revisores, e as divergências entre eles foram
resolvidas por execução ou por leitura. Depois, conferência contra os documentos
da ST que o Thiago mandou. **A auditoria não autorizava correção: nenhum `.c`, `.h`
ou `.cpp` mudou.**

| | |
|---|---|
| Relatório | `HM_BL/Docs/AUDITORIA-CORE-APP-2026-10-30.md` |
| Verificações | `Documentacao-SW-FW/14-VERIFICACOES-DA-AUDITORIA.md` (DOC-SW-14) |
| Evidência | `D:\arquivo-capnografo\trabalho\aud-2026-10-30\guardado\` |
| Achados | 0 críticos, 4 altos, 25 médios, 22 baixos, 7 informativos |

**Os quatro altos.**

- **`AUD-CORE-APP-001`, o aviso de exame interrompido não aparece.** O `SplashTask`
  chama `examFlowInit` depois da checagem e apaga o aviso. A tela diz "Equipamento
  pronto". A marca na lista e no CSV funciona. É o defeito original do R16-07, de
  volta, e vira mais sério com o R-1, em que o reinício no meio da gravação passa
  a ser esperado.
- **`AUD-CORE-APP-002` e `003`, gráficos de outro exame.** Aberta pela monitoração,
  a tela de gráficos ampliados mostra o exame anterior (VO2 200 no lugar de 300);
  num exame salvo, um toque na janela passa ao buffer ao vivo.
- **`AUD-CORE-APP-004`, não há configuração de produção.** Já se sabia: `DEMO=0` é
  a demonstração menos os dados, sem entrada de dado e sem alarme de enlace.

**Reproduzidos em cópia do simulador, com controle:** 001, 002, 003, 005, 006, 007
e 019. O 005 é da D-20: o painel do nitrogênio aberto sobrevive à saída da tela e
grava o valor no cabeçalho do paciente seguinte (120 dg, reproduzido). **A conta
do PROT está certa; o defeito é de tela.**

**O padrão mais forte: bateria verde em caminho que o aparelho não percorre.** O
`itReinicia()` usa a ordem de arranque invertida, os casos chamam
`calChartsSetSource(0)` à mão e o alarme é medido com tique de 10 ms, quando o
produto usa 100 (o pisca de alta sai com 300 ms, e não 250). **Os 1310 ok não
cobrem nada disso.**

**Da conferência com a ST, para o R-7 e a bancada.**

- O MSI não tem margem garantida: −5,5 a +4,5 % de pior caso, contra **3,33 %** de
  tolerância da UART4. Pesa a favor de resolver o R16-17 antes do R-7 (PLL1 do
  HSE). Travar o MSI no LSE tem armadilha nova: errata 2.2.12.
- **R16-33 confirmado:** a faixa do PLL3 está errada no BSP, e corrige-se
  sobrescrevendo `MX_LTDC_ClockConfig`, que é fraca, sem mexer no BSP.
- A errata não lista limitação de LTDC, GPU2D, cache, GPDMA nem OTG_HS: R16-05 e o
  rasgo no `flush_cb` não têm explicação conhecida no silício. Não é prova de
  ausência. A sombra do LTDC sem esperar `VBR` (058) e o bus error espúrio no
  toque (057, hipótese) entraram no roteiro.
- `PRH_EN` e `LTDC_EN` não são pinos livres: PD0 e PD1 são LCD_B4 e LCD_B5.

**O que mudou nos documentos.** RS-ARM-10 e mais 12 requisitos saíram de ✅ para 🟡,
com o motivo na linha (DOC-SW-03); P-30 e P-38 saíram do verde, e entraram P-40 a
P-45 (DOC-SW-07), o P-44 trazendo o N-7, que estava fora do registro de risco.
Nenhuma decisão clínica foi tomada aqui. **O pacote 1.0.14 tem estes defeitos:** o
código do ZIP é o auditado. **A tag `v1.0.14` segue sem criar**, à espera de
aprovação.

**Próximo passo sugerido:** a prioridade 1 da §16 do relatório, toda verificável no
simulador, marcando **antes** o caso que falha hoje. Falta o Thiago pedir; as
perguntas da §14 estão no item 4 da lista abaixo.

---

## 🧮 D-20 — O PROT PELO NITROGÊNIO URINÁRIO DIGITADO (27 e 28/10/2026)

> Pedido do Thiago, olhando os arcos da monitoração: *"esta bom mas mais uma
> coisa que tinha esquecido vamos adicionar o prote que é o indicardor de
> proteina"*. Nas perguntas ele escolheu o **nitrogênio urinário digitado** e o
> **toque no arco PROT**, na monitoração e no resultado de um exame salvo.

**O que faz.**
- Cinco arcos na monitoração; o quinto, PROT, em cinza neutro (as cores que
  sobram no tema são reservadas a alarme, aviso, RQ e aprovado). Tocar nele abre
  o painel "Nitrogênio urinário", com um teclado só de dígitos e vírgula, na
  mesma disposição do teclado da data de nascimento.
- Aceita de 0,5 a 60 g/24 h, com uma casa, vírgula ou ponto. Fora da faixa o
  painel fica aberto, com o número digitado e a faixa em vermelho. "Remover"
  apaga; "Cancelar" fecha sem gravar.
- A conta (`substrates.c`, uma só para a monitoração, o resultado e o CSV): VO2
  e VCO2 em litros por dia (× 1,44), menos 5,92 L de O2 e 4,75 L de CO2 por grama
  de N; o RQ não proteico dá GORD e CARB pelos equivalentes de Lusk (D-19); a
  proteína rende 4,485 kcal por litro de O2. Nitrogênio que não cabe no O2 ou no
  CO2 medidos não dá composição. **Sem o nitrogênio, nada muda**: a bateria
  confere a D-19 ponto por ponto, de RQ 0,650 a 1,050.
- O nitrogênio é do exame: digitado em "Pronto", vai para o exame que começa;
  gravando, o cabeçalho é reescrito na hora; encerrado, só o cabeçalho, com o
  CRC refeito (o exame interrompido continua interrompido). Zera no exame novo e
  no cadastro novo.
- O resultado mostra "GORD x % · CARB y % · PROT z % · N 12,0 g/24 h", e o
  rodapé ganhou o quarto botão, "Nitrogênio" (150, 170, 170 e 211 px, com 17 px
  entre eles). O CSV ganhou "Nitrogenio urinario (g/24h)" (ou "nao informado") e
  as três linhas da composição da energia.
- **Formato do exame v3**: o cabeçalho foi de 104 a 108 bytes, com o nitrogênio
  antes do crc. Exame v1 e v2 continuam abrindo, com o nitrogênio "não
  informado", e não o guardam: o painel abre para dizer que o formato é antigo,
  sem Salvar. Um firmware anterior a esta mudança recusa os exames v3.

**Conferido.**
- Bateria **1310 ok / 0 falhas** na plataforma normal, duas vezes (e sem janela),
  com os 1262 nomes da referência e 48 casos novos ("D-20: …",
  `runProteinaTests()`). Os números esperados foram calculados fora do firmware,
  em Python, e nenhum fica a menos de 0,08 ponto do arredondamento. Referência
  nova em `D:/arquivo-capnografo/referencias/navtest-1310-d20.log`.
- **Controle negativo**: `tools/controles/proteina.py`, 31 sabotagens (N1 a N30,
  mais o N17b), todas pegas pelo caso certo; e as quatro antigas que a conta
  mudada de lugar deixou sem âncora (S1, S3 e S5 do `substratos.py`, A11 do
  `grupo3a.py`), re-ancoradas em `substrates.c` e pegas.
- **Firmware** pelo Makefile, numa cópia limpa: 515.708 B de código e `.bss`
  2.474.816 B, contra 510.412 B e 2.474.736 B do commit anterior (`d64474f`)
  compilado do mesmo jeito; os 7 avisos de sempre.
- **Capturas**: 41, comparadas com as de 17/10 (`tiros-20261017-lote3b1`).
  Mudaram 13, todas olhadas: sete pela fileira de arcos, com o PROT em "--" e os
  outros quatro com os mesmos números (02, 03, 11, 14, 27, 34 e 40); o resultado
  (22), com a linha da composição e o quarto botão; e cinco só pela data (06, 08,
  17, 23 e 38). Referência nova em `tiros-20261028-d20`.
- **O painel pelo toque do Windows**, com janela (`InjectTouchInput`, com as
  guardas do toque real): o toque no arco abriu o painel; "1" e "2" deram "12";
  Salvar fechou e pôs PROT 12 % (GORD 70, CARB 18, que bate com a conta); o
  arco reabriu com "12,0"; "123,9" foi recusado com o painel aberto e a faixa em
  vermelho; Remover voltou o PROT a "--". Fotos em
  `D:/arquivo-capnografo/trabalho/fotos-d20`.

**Achado e corrigido durante a verificação.** Gravando, a escrita do cabeçalho
que falhava deixava o número novo na RAM do exame: o painel dizia que não tinha
gravado, os arcos ficavam no valor de antes, e o número ia para o arquivo no
flush seguinte, sem a tela saber. Agora a falha devolve o valor de antes.
Casos: "com o armazenamento recusando…", gravando e com o exame encerrado.

**Tropeços do próprio controle, para não repetir.**
- Seis sabotagens "não compilaram": o `cp` do exe achou o arquivo preso
  ("Device or resource busy"). O `tools/sim-construir.sh` passou a tentar por
  até 60 s.
- Duas derrubavam a bateria antes de ela gravar o registro: com o painel fechado
  pela sabotagem, o caso seguinte escrevia num campo que não existia mais. Os
  auxiliares do teste não tocam mais em objeto do painel fechado. Isso só muda
  o caminho que antes derrubava a bateria, e por isso as 19 sabotagens pegas
  antes da mudança continuam valendo.
- O N17 de 27/10 passou verde porque estava errado: a célula do LVGL já nasce
  clicável, e tirar o `lv_obj_add_flag` não muda nada. Viraram duas sabotagens,
  sem o tratador do toque e com o arco clicável, as duas pegas.
- O N9 passou verde por uma segunda guarda: lido com 108 bytes, um cabeçalho v2
  pega o "crc" da área de notas e é recusado de qualquer jeito. O v2 forjado
  passou a trazer ali o crc que essa leitura conferiria, e o N9 foi pego.
- O primeiro script das fotos mandou um toque logo depois do outro, sem pausa:
  os dois viraram um arrasto, e pareceu que o painel não reabria. Com a pausa,
  reabre.

**Para o Thiago e a equipe clínica** (DOC-SW-03 §8, D-20; DOC-SW-07, P-39):
- as constantes: 5,92 L de O2, 4,75 L de CO2 e 4,485 kcal por litro de O2 por
  grama de N (Frayn, 1983, usa 6,04 e 4,89);
- a faixa de 0,5 a 60 g/24 h;
- o RQ não proteico fora de 0,707 a 1,00, que hoje é limitado como o RQ, sem
  aviso: com 60 g e VO2 250 a conta dá 99 % de proteína;
- o REE, que continua pela Weir abreviada mesmo com o nitrogênio conhecido (a
  Weir completa tira 2,17 kcal por grama de N por dia, uns 1,5 % com 12 g);
- o cinza do arco PROT.

**Não conferido.** A placa: o firmware compila e liga, mas não foi gravado. O
teclado do painel no toque do painel de verdade.

---

## 📦 PACOTE 1.0.14 — para um médico interessado no aparelho (27/10/2026, refeito em 28/10 com a D-20)

> Pedido do Thiago: *"prepare um zip para enviar para um medico interessado no
> beira de leito e instruçoes simples para ele rodar o simulador"*.

**Refeito em 28/10, madrugada, com a D-20 (o PROT).** Pedido do Thiago antes
de sair: *"pode usar oq precisar e dps gere o zip para eu enviar amanha"*.
**Este é o ZIP a enviar.**
- `C:/dev/MetabolixM1_simulador_v1.0.14.zip`: 16.010.512 bytes, 22 arquivos,
  SHA-1 `4beb541c36634605001363da95c5626da42451a2`. `MetabolixM1.exe` 1.793.024
  bytes, SHA-1 `ef984d560e4f2075d7d493e454909d2b3c6c565e`, build release
  (`CONFIG+=release`) de uma cópia da árvore igual à do commit `0765b93`
  (conferida com `diff -r`), em `D:/arquivo-capnografo/trabalho/rel-d20`, para
  não disputar o diretório de build com os controles negativos. As 20 DLLs e
  plugins, idênticos por SHA-1 aos da 1.0.13.
- A folha `LEIA-PRIMEIRO.txt` ganhou o PROT: tocar no arco abre o teclado do
  nitrogênio urinário, que também entra depois, pelo botão "Nitrogênio" do
  resultado; uma pergunta ao médico, se o nitrogênio de 24 h fica pronto na
  hora do exame; e a limitação das constantes ainda não conferidas.
- O ZIP de 27/10 (SHA-1 `54e505fc`, sem o PROT) ficou guardado em
  `D:/arquivo-capnografo/pacotes/MetabolixM1_simulador_v1.0.14-sem-prot-54e505fc.zip`.
- **Conferido como em 27/10** (`D:/arquivo-capnografo/trabalho/audita_pacote_1014b.py`
  e `janela_pacote_1014b.py`): extraído pelo Explorador, 22 de 22 arquivos
  idênticos aos montados; da cópia extraída, com o `PATH` só do Windows e pasta
  de exames vazia, bateria **1310 ok / 0 falhas** com os mesmos nomes da
  referência `navtest-1310-d20`, e 41 capturas iguais às de hoje
  (`tiros-20261028-d20`) fora o relógio; nenhum `lv_assert.txt`. Com janela:
  título "Metabolix M1", a interface de x = 60 a 1859 com preto dos dois lados,
  fechou limpo pelo X. Toque real do Windows no pacote: mouse e toques de 10, 80
  e 150 ms e duplo, 6 de 6 cada, nenhum clique de mouse duplicando toque.
- **O `--saida` saiu INVÁLIDO, e não falhou**: o Windows não via mouse ligado
  (`SM_MOUSEPRESENT = 0`; o mouse sem fio dormiu com o Thiago fora). O gesto de
  saída passou nas 7 checagens dele; as 5 da seta pedem o mouse. Em 27/10 deram
  12 de 12, e o código da seta não mudou. Refazer com o mouse ligado.

**A montagem de 27/10, para o histórico:**

**`C:/dev/MetabolixM1_simulador_v1.0.14.zip`**: 15.990.184 bytes, 22 arquivos,
SHA-1 `54e505fc8cb256e4310f03d820bef5defa449f74`. `MetabolixM1.exe` 1.750.016
bytes, SHA-1 `0defa9e2986a9d4f4510feb584a472586e0294ec`, build release
(`CONFIG+=release`, pasta própria `Simulador/build/rel1014`) do commit
`ae5aede`, com a árvore limpa: tudo o que entrou desde a 1.0.13, inclusive as
correções da R16.

**Refeito na mesma noite, antes de sair daqui.** O primeiro ZIP (SHA-1
`e398b810`, do `7fb6da8`) foi aberto com janela e o Thiago pediu: *"centraliza
e tira os números do título e aumenta a nitidez ainda os pixels estão mt
grande"*. No `ae5aede`: a imagem centralizada com moldura preta (sobravam 120
px cinza à direita); o título só "Metabolix M1" no release (os números de
desempenho ficam no de depuração); e a ampliação passou a dobrar cada ponto
pelo maior múltiplo inteiro e suavizar só o resto, no tamanho físico da tela
(com a escala do Windows acima de 100% o Qt não amplia de novo). **A
interface continua com 800x480 pontos**: a ampliação ficou mais nítida, mas
os pontos continuam do tamanho de 2,25 pixels de um monitor de 1080p. Nitidez
de 1080p de verdade pediria desenhar a interface em outra resolução, e o
simulador deixaria de ser o aparelho.

**Mais enxuto que a 1.0.13, de propósito.** Saíram o LEIA-ME de 24 KB para quem
apresenta, o passo a passo da Advantech, os três `.bat` do quiosque e o exemplo
do pendrive. Entrou uma folha só, `LEIA-PRIMEIRO.txt` (fonte em
`Simulador/pacote/medico/`): o que é e o que não é, como abrir (extrair, dois
cliques, o aviso do SmartScreen e o caso do Smart App Control), um percurso de
10 minutos, o que gostaríamos de saber, as limitações e como remover. Ela pede
para não digitar nome de paciente real, porque fica gravado no computador. As
20 DLLs e plugins são idênticos, por SHA-1, aos da 1.0.13.

**Conferido, sem usar a tela do PC:**
- o ZIP extraído pelo mecanismo do Explorador (`Shell.Application`), e não pela
  ferramenta que o criou: 22 de 22 arquivos idênticos aos montados;
- da cópia extraída, com o `PATH` só das pastas do Windows (sem Qt nem
  compilador alcançáveis) e uma pasta de exames virgem: bateria **1262 ok /
  0 falhas**, com os mesmos 1262 nomes da referência `navtest-1262-lote3b2`;
  41 capturas, iguais às de 24/10 fora a data (as 7 que mudaram, olhadas: só o
  dia); nenhum `lv_assert.txt`. Sem janela: para isso o `qoffscreen.dll` foi
  posto só na cópia de auditoria, e não no pacote.

**O ZIP refeito, conferido da mesma forma (27/10, noite, com a tela autorizada
pelo Thiago):** extraído pelo Explorador, 22 de 22 arquivos idênticos aos
montados; da cópia extraída, `PATH` só do Windows e pasta de exames vazia:
bateria 1262 ok / 0 falhas com os mesmos nomes; 41 capturas, as mesmas 7
mudanças de data, nos mesmos pixels; aberto com janela no monitor de
1920×1080: tela inicial certa, interface de x = 60 a 1859 com preto dos dois
lados, título "Metabolix M1", bordas mais firmes que no primeiro ZIP (antes e
depois recortados lado a lado); toque real do Windows no pacote: mouse e toques
de 10, 80 e 150 ms e duplo, 6 de 6 cada, nenhum clique de mouse duplicando
toque; `--saida`, 12 de 12 (seta, gesto de saída e de volta, janela com o X
dentro da tela). Fechou limpo, sem `lv_assert.txt`. Fora da tela cheia a
janela fica em 1,98x, abaixo do degrau inteiro: ali a ampliação continua só
suavizada.

**Não conferido:** o computador do médico. Sem tag `v1.0.14`: fica para quando
o Thiago aprovar o pacote.

---

## 📋 O QUE FALTA, LISTA COMPLETA (13/10/2026, posta em dia em 23/10)

Pedida pelo Thiago em 13/10 ("o que ainda falta, lista completa de tudo que
precisa"). Montada dos requisitos (DOC-SW-03), da análise de risco (DOC-SW-07),
do backlog (DOC-SW-10), do documento de liberação (DOC-SW-11) e do relatório
(§7), no estado do commit `419b12b`, e posta em dia em 23/10 sobre o `2ca79eb`,
com a R16 e a análise das normas (DOC-SW-01 §11.1). **Quase tudo depende de três coisas fora do
código: o formato dos dados do MAG4, a placa na bancada e decisões do Thiago ou
da equipe clínica.** Quem mexer num item atualiza esta lista.

**1. Depende do fornecedor do MAG4**
- o formato dos quadros de dados, prometido para 01/09 e não recebido: sem ele não
  há parser da recepção (R-7) e nenhum dado real chega à tela;
- dados calculados ou crus: se crus, faltam detecção de ciclo respiratório,
  integração de fluxo, Haldane e Weir sobre sinal cru, que não existem no código
  nem estão dimensionados nas horas;
- condição do gás, STPD ou ATPS (D-7), de que depende o Haldane (R-6);
- validade da calibração (D-8): o alarme de calibração vencida não dispara em
  build nenhum;
- taxa de publicação e integridade do quadro (CRC ou soma);
- recusas do MAG a comandos, hoje descartadas; a calibração da tela sempre aprova;
- o que o MAG entrega no cadastro e na calibração, e se entrega negativo ao ler ar.

**Enviada.** A cobrança de 14/10 (`RASCUNHO-MENSAGEM-MAG4.md`, com o
`ESPEC_INTERFACE_MAG4.md` atualizado e as perguntas acima) foi mandada pelo
Thiago. Em 24/10 ele contou que espera os **protocolos revisados**; o MAG ainda
não tem data. O que chega nesta semana é só o dev kit do STM32U5 (item 2).

**2. Depende da placa na bancada** (em 12/10 não havia ST-LINK ligado)

**Em 24/10 o Thiago avisou que um dev kit do STM32U5 foi enviado e deve chegar
nesta semana, sem o MAG.** Com ele dá para fazer o que está abaixo e não depende
do MAG. O R-1 (watchdog) e o R-7 (recepção da UART) continuam esperando a
bancada com o MAG ligado, como o Thiago decidiu.

**O roteiro da primeira sessão está em `HM_BL/Docs/ROTEIRO-BANCADA-1-DEVKIT.md`**
(24/10), com o foco que o Thiago pediu: o firmware a 60 quadros por segundo, já
que as gravações de 10/09 rodaram "pesadas". O painel varre a 62,6 Hz. Feitos
em 24/10, sem placa: a instrumentação de quadros no `g_perf` e o script de
medida por SWD (`tools/bancada-desempenho.py`). Falta compilar as variantes
(B0 a B7).

- gravar o firmware atual: nada foi gravado desde o pacote de 10/09, então
  nenhuma correção desde 24/09 rodou no alvo;
- medir no alvo: relógio do exame (R-4), pergunta de abortar (R-8), contador de
  recusas do rasterizador (R-9), desempenho com as telas atuais;
- R-1, watchdog (vetado sem a placa no depurador); R-7, recepção da UART;
- memória: pilha com guarda, limite do heap, ECC da SRAM3;
- corrida na transmissão da USB; possível rasgo de imagem (inferência);
- acertar o relógio do kit;
- aplicar e medir a correção do LVGL 9.6.0 para a NemaGFX sem sistema
  operacional (commit `40a64b3`: esperar a GPU no fim de cada desenho), achada
  em 14/10 (DOC-SW-06 §1.3). O diff está pronto, sem aplicar, em
  `HM_BL/Docs/patch-lvgl-40a64b3-nemagfx-sem-so.diff` (`git apply` na raiz do
  repositório). Medir antes e depois: o roteiro na placa sem artefato, os
  quadros por segundo da barra de desempenho, e nenhum travamento;
- refazer o build oficial do CubeIDE, criar a configuração `DEMO=0` e provar que
  gera o mesmo binário do Makefile (DT-1);
- da revisão de 16/10 (`HM_BL/Docs/REVISAO-2026-10-16.md` §6), os achados que o
  simulador não alcança, começando pela sanidade por SWD (SHCSR, PWR_VOSR,
  PLL3CFGR):
  - R16-05: a numeração das listas da GPU volta a zero e a espera passa direto;
  - R16-14: a pausa do silêncio (120 s) dura de ~140 a ~200 s, a medir;
  - R16-16: os `assert()` do rasterizador continuam no firmware, e o `_exit`
    congela a tela (parte do R-1);
  - R16-17: o relógio do exame sai do MSI, sem o LSE travando nem supervisão: −5,5
    a +4,5 % de pior caso, contra 3,33 % da UART4 (DOC-SW-14 §4), e por isso
    convém resolver antes do R-7;
  - R16-31: MemManage, BusFault e UsageFault desligadas, tudo vira HardFault;
  - R16-32: os retornos da configuração de tensão e de alimentação descartados;
  - R16-33: a faixa de entrada da PLL3 do LTDC, **errada: confirmado no RM0456**;
    corrigir sobrescrevendo `MX_LTDC_ClockConfig`, e medir antes e depois;
  - R16-34: o HSE parado sem supervisão, com o painel congelando;
  - do R16-11, o fio do VBAT e o domínio de backup (a regra do relógio sem
    hora já está feita);
  - o R16-35, o RX solto, é no `mag_uart.c` protegido: item 4;
- dos SOUP, em 23/10 (DOC-SW-06 §1.3): ligar o alinhamento de 4 bytes do LVGL
  e olhar os ícones (lvgl#9975); aplicar a `672e8f5` ou desligar o substituto
  de glifo (lvgl#9966); olhar as barras de rolagem e os cantos arredondados
  pequenos (lvgl#7337 e #7866).

**3. Depende da eletrônica do produto**
- som de alarme (não há backend de áudio nem buzzer no kit);
- armazenamento não volátil (exames, ajustes, limites e calibração em RAM);
- exportação por USB: host com alimentação, ou a placa como disco;
- energia: módulo de carga e bateria herdado, não adaptado; antes de ligar o
  carregador, corrigir o `getRegister()` do BQ24295, que grava antes de ler, e
  os 66 µs entre pacotes do BQ27441 (DOC-SW-06 §1.3).

**4. Depende de decisão do Thiago ou da equipe clínica**
- as 15 perguntas da auditoria de 30/10 (§14 do relatório). As que pesam em dado de
  paciente: "Novo exame" abre vazio ou com o anterior; limites voltam ao padrão no
  paciente novo; o marco que apaga o aviso da D-14; e se as curvas da D-9 ficam;
- limiares clínicos de alarme (D-6; a planilha nunca chegou);
- faixas de plausibilidade e limiar de estado estacionário (provisórios);
- coeficientes das seis equações de predito (não conferidos por profissional);
- P-23: o exame contínuo de vários dias recomeça sozinho depois do teto de 24 h?
  (o aviso do encerramento foi feito em 13/10);
- CV da monitoração (populacional) × CV do resultado (amostral);
- da revisão de 16/10: como mostrar a calibração feita com o relógio sem hora,
  que hoje aparece como "nunca calibrado" (R16-11, do lado seguro);
- da D-18 (17/10): a pergunta citou três equações de predito (Harris-Benedict,
  Mifflin e ESPEN), e a regra "só adultos" pegou também a de Owen; Schofield e
  OMS já recusavam menores. Confirmar, ou tirar a Owen da regra;
- da D-20 (28/10): as constantes da proteína, a faixa do nitrogênio, o RQ não
  proteico fora de 0,707 a 1,00 (hoje limitado em silêncio), o REE pela Weir
  completa quando o nitrogênio é conhecido, e o cinza do arco PROT (ver a
  seção da D-20);
- exame abortado guardado como "interrompido" em vez de apagado (débito da D-5);
- quem pode calibrar: operador ou só serviço autorizado;
- classe de segurança do software (proposta: C) e as severidades e
  probabilidades da análise de risco, em branco;
- o desempenho essencial do M1 (IEC 60601-1, 4.3) e a indicação de uso, de que
  dependem a classe e a validação do PEMS (DOC-SW-01 §11.1);
- um processador ou dois: a recomendação de 16/10 é manter um, tratar tudo
  como classe C e investir no R-1 (DOC-SW-01 §11.1);
- autorização para mexer em `demo_backends.*` e `mag_uart.c`: dela dependem o
  aviso "dados de demonstração", o tema que se perde ao reiniciar e o R16-35
  (RX sem pull-up lê ruído com o cabo solto). E um comentário velho: a conta
  da piscina de exames do `demo_backends.c` começa nos 104 bytes do cabeçalho
  v2; desde a v3 são 108, e as amostras começam em 16.492. As 1.487 amostras
  continuam cabendo nos 80 KB, agora com folga de zero byte (eram 4);
- nome da fonte Ubuntu modificada (a licença pede renomear);
- daltonismo: âmbar perto do vermelho de "Apagar", curva de EE perto do vermelho
  de alarme;
- LVGL: subir para a 9.6.x ou aplicar uma a uma as correções da 9.6.0 que tocam
  o que o aparelho usa (DOC-SW-06 §1.3). Os dois laços infinitos corrigidos
  nela foram lidos em 14/10 e são pouco prováveis como causa do travamento P-02:
  pedem raio enorme ou mínimo/máximo de tamanho, que o aparelho não usa.

**5. Software que dá para fazer sem bancada** (o Thiago pediu este grupo em 13/10)
- ✅ aviso do encerramento pelo teto de 24 h;
- ✅ casos de bateria para a persistência de ajustes e limites;
- ✅ faixa de alarme conferida em todas as telas do roteiro;
- ✅ alvo de toque nas telas modais (14/10: cada tecla dos dois teclados, em todos os modos, e o painel da nota);
- ✅ tirar do build os drivers antigos de SpO2 e EtCO2 (14/10: apagados; −1.872 B de código);
- ✅ citar na tela de Licenças as três bibliotecas que faltavam (14/10; a da BQ27441 é MIT, lida no repositório de origem);
- 🟡 itens A-05 a A-13 da auditoria de temas (14/10: A-07, A-09, A-10, A-11 e A-13 feitos; A-05 e A-08 são decisão de desenho do Thiago; A-06 e A-12, de bancada);
- ✅ compilar com mais avisos além de `-Wall` (14/10: `-Wextra` no Makefile, sem aviso novo e sem defeito achado); os `check-arm*.sh` não existem mais, e o backlog dizia que sim;
- ✅ caso para a guarda de `MemVertex` do rasterizador (14/10; a do glifo composto continua sem caso);
- ✅ visto em 13/10: arcos de substrato com "GORD 100 %" quando o RQ é zero (14/10: `--` nos arcos e no RQ);
- ✅ correções da revisão de 16/10 que o simulador alcança (§7 do documento): 27
  dos 36 achados, em 16 e 17/10, com as decisões D-10 a D-19 (commits `613c9f5`
  a `d6cbfd8`); os nove que faltam estão no item 2, e o R16-35, no item 4.
  **Em 30/10: o R16-07 voltou a aberto (corrigido em 31/10), e R16-02, R16-08, R16-23,
  R16-26 e R16-28 ficaram parciais** (§12.2 da auditoria);
- ✅ prioridade 1 da auditoria de 30/10 (31/10: 001, 002, 003, 005, 006, 007 e 013; 019 em parte);
- as decisões do DOC-SW-15, que destravam 008, 009, 010, 011 e 016;
- ✅ anomalias conhecidas da NemaGFX e das bibliotecas Arduino (23/10,
  `2ca79eb`; DOC-SW-06 §1.3);
- o que a análise das normas de 16/10 deixou (DOC-SW-01 §11.1): uma linha de
  base MISRA em `Application/App` (cppcheck com o complemento MISRA, ou
  ferramenta paga); teste de unidade com cobertura (Unity, CMock e Ceedling, e
  gcov) nos arquivos que controlam perigo; análise de pilha, com o pior caso e
  a procura de recursão; e a justificativa do pool do LVGL;
- tirar a `String` do driver do carregador, montada a cada segundo e nunca lida,
  e deixar prontas, sem aplicar, as correções de bancada dos SOUP: o
  alinhamento de 4 bytes, o substituto de glifo e o `getRegister()` do BQ24295
  (DOC-SW-06 §1.3).

Os três primeiros estão no commit `decf2cd` (14/10). Os drivers e a tela de
Licenças, na segunda leva, commits `bc53901` e `63905db` (14/10; o primeiro subiu
incompleto e sem compilar, e o segundo o completa: ver a memória
"git add que falha não para o commit"). Os arcos de substrato e o `MemVertex`, na
terceira leva (`cb28e87`); os avisos de compilação, na quarta (`91e7e38`); o alvo de toque nas telas
modais e cinco itens da auditoria de temas, na quinta (`8cec9c6`). Do grupo 5 sobram só
decisões: A-05 (a mensagem de alarme em 3,74 no ardósia, que pede mudar o
visual do alarme) e A-08 (tracejado na curva de VCO2).

**6. Verificação que não era refeita desde 22/09** (refeita em 14/10)
- 🟡 toque real do Windows, refeito em 14/10: sete dos oito modos passaram: o padrão (mouse e toques de 10, 80 e 150 ms e duplo, 6 de 6 cada, nenhum clique de mouse duplicando toque), --widgets, --usb e --barra; --nota, --abortar e --arrasto com mouse e dedo iguais em todas as checagens. No --saida as sete checagens do gesto passaram, e as cinco da seta do mouse ficaram inconclusivas: o Windows não via mouse ligado (SM_MOUSEPRESENT = 0) e assim esconde a seta no sistema inteiro; refazer com o mouse ligado;
- ✅ capturas em inglês e espanhol e nos três temas (14/10: 164 olhadas; achado e corrigido o "1 exames");
- ✅ fidelidade ao desenho e cor, refeitas em 14/10: os mesmos números de
  21-22/09 (a pílula da vista larga 17 px acima é da linha do paciente
  encolhida em 22/09, e o LEIA-ME dos desenhos foi corrigido); quiosque não
  refeito, porque o pacote ainda é o 1.0.13 e a auditoria de 22/09 vale para
  ele até sair pacote novo.

**7. Documentação, processo e legal**
- 🟡 DT-2: anomalias conhecidas e CVEs dos SOUP, ✅ para todos os SOUP do
  binário (14/10: LVGL, stb_truetype, HAL/CMSIS/BSP, USB e newlib; 23/10:
  NemaGFX e as três bibliotecas Arduino; DOC-SW-06 §1.3, com as ações na
  bancada e no módulo de energia); falta a avaliação do software legado;
- DT-3: LGPL ligada estaticamente (a tela de Licenças cita as duas desde 14/10,
  sem o texto completo da LGPL: análise jurídica da empresa); a licença da
  terceira biblioteca, a BQ27441, foi achada em 14/10: MIT, no repositório de
  origem;
- DT-4: aprovação e controle de versão dos documentos, quem executou cada teste,
  plano de integração, unidades de software;
- avaliação formal das mudanças de 06/10 a 17/10 (as de 14 a 17/10 já
  registradas no DOC-SW-07 §3.1, com o efeito sobre risco; a avaliação em si é
  do RT), e a de usabilidade da pergunta de abortar;
- padrão de codificação, análise estática e ferramenta de teste de unidade:
  nenhum adotado, e o plano tem de declará-los (IEC 62304, 5.1.4; DOC-SW-01
  §11.1);
- normas sem nada escrito: a cláusula 14 da IEC 60601-1 (PEMS), a ISO 80601-2-55
  (monitor de gases respiratórios), o arquivo de usabilidade da IEC 62366-1 e o
  sistema de gestão da qualidade (ISO 13485, RDC 665/2022), que a IEC 62304
  pressupõe (DOC-SW-01 §4);
- a constante de versão do firmware continua em 1.0.0.

**8. Simulador de apresentação: ✅ concluído, sai da lista.** Em 15/10/2026 o
Thiago informou que o simulador já foi para o evento ("a 6 já foi, então pode
sair da lista, foi para o evento com o simulador"). Os três pontos que estavam
aqui (o retorno da instalação no painel Advantech, pacote novo depois da 1.0.13 e
o nome do ZIP sem a versão) deixam de ser pendência. Pacote novo do simulador só
volta à lista se houver outro evento ou outra entrega. **Houve em 27/10:** a
1.0.14, para um médico (seção do pacote, acima), aberta com janela em 27/10.

---

## 🧭 ONDE ESTAMOS, PARA QUEM RETOMAR (22/09/2026)

**Pacote na mão do Thiago:** `C:/dev/MetabolixM1_simulador_v1.0.13.zip`,
SHA-1 `795c239b8b06d060a31c17d78cdf98773d2c27dd`, 15.923.037 bytes, 27 arquivos.
Binário `MetabolixM1.exe` SHA-1 `0ff26847…`, build release do commit `1807cff`.
Traz:

- as cinco telas do William, com a tinta branca no cartão de REE e na faixa
  âmbar;
- a **revisão do pai do Thiago**: RQ/EE em cima, EE vermelho, escala em 12 px,
  linha do paciente menor, eixos 100–500 e 1.000–4.000, a tela inicial com o
  ar quando não há exame, calibração de 1 s por sensor;
- o exame de 19–20/09 como dado (56 amostras, sem FR);
- **modo Espontâneo** na abertura e o paciente "Demo Espontâneo" (masculino,
  42 anos, 170 cm, 80 kg, predito 1.738 kcal/d);
- a curva de RQ violeta, a correção de peso e altura, o modo quiosque (três
  `.bat`) e o `ADVANTECH-PASSO-A-PASSO.txt`.

**Aprovado e congelado pelo Thiago em 22/09** como o pacote oficial de
distribuição para a apresentação na Advantech. Tag git **`v1.0.13`** no commit
`1807cff`, de onde saiu o `.exe` (build release com a árvore limpa); os seis
arquivos do pacote que vêm do repositório (LEIA-ME, passo a passo, os três
`.bat` e o exame do pendrive) têm o mesmo conteúdo desse commit, conferido.
O commit seguinte, `f659258`, só registra a auditoria.

**O que vem agora: o teste no painel físico.** Nada muda no pacote até lá.

**Firmware: revisado em 23/09 e congelado no `3a36955` até 24/09**, quando
entraram os itens da Fase 1 que não dependem de decisão (ver abaixo). A revisão
independente (seção "REVISÃO INDEPENDENTE DO FIRMWARE", logo abaixo, e o
relatório inteiro em `HM_BL/Docs/REVISAO-FIRMWARE-2026-09-23.md`) diz que o
firmware serve na bancada **como demonstrador de interface**, e não para medir
ninguém. **Decidido pelo Thiago:**
- em 23/09, só documentação; nenhum código muda;
- quando mexer, a ordem é:
  1. **Fase 1:** R-2, R-3, R-4 e R-8 (ciclo de vida e operação do exame);
  2. **Fase 2:** R-5 e R-9 (integridade numérica e memória);
  3. **Fase 3:** R-1 (watchdog), R-7 (recepção da UART) e R-6 (Haldane), só
     com a placa no depurador e o MAG na bancada;
- `demo_backends.*` e `mag_uart.c` continuam protegidos até autorização
  expressa, alinhada com a equipe. *(Encerrado em 13/11/2026: não há mais
  arquivos protegidos, DOC-SW-09 regra 4. Nota de 14/11.)*

**Auditoria da documentação (25/09): achados aplicados no mesmo dia** (frentes 1
e 2). Ver a seção "AUDITORIA DA DOCUMENTAÇÃO", logo abaixo, em "Aplicado".

**Débitos técnicos para as etapas pré-clínicas** (decidido pelo Thiago em 25/09;
também no `Documentacao-SW-FW/10-PROBLEMAS-E-BACKLOG.md` §3):

| # | Débito | Onde está descrito |
|---|---|---|
| DT-1 | **Configuração de produção no CubeIDE** (`DEMO=0`). Hoje o `.cproject` só tem "Debug" com `DEMO=1`, e com `DEMO=0` o firmware não tem sensor nem armazenamento. Provar também que o build do CubeIDE e o Makefile geram o mesmo binário | DOC-SW-09 §3, DOC-SW-11 §2 |
| DT-2 | **Anomalias conhecidas e CVEs dos SOUP**, avaliadas contra o uso no produto (§7.1.3), mais a avaliação do software legado da MDI (§4.4) | DOC-SW-06 §1.3 e §3 |
| DT-3 | **Conformidade da LGPL** (`String`, `BQ24295`) ligada estaticamente: isolar ou trocar por alternativa permissiva; citar as três bibliotecas na tela de Licenças; obter a licença da `BQ27441` | DOC-SW-06 §1.1 |
| DT-4 | **Lacunas de processo da IEC 62304:** aprovação e controle de versão dos documentos, registro de quem executou cada teste, plano de integração, unidades de software identificadas, classe de segurança atribuída | auditoria de 25/09 §3; DOC-SW-01 §11 |

**A Fase 1 está fechada no simulador** (R-2, R-3, R-4 e R-8). **Próximo passo: a Fase 2.**
**Decisões D-1 a D-5 homologadas pelo Thiago em 25/09/2026 — não reabrir:**
- **D-1:** alarmes fisiológicos **inibidos em FINISHED** (opção b). Exame
  finalizado, máscara retirada: limites de VO2/VCO2 ali só dariam falso alarme.
- **D-2:** **FR não é julgada no modo Espontâneo**, que não mede FR.
- **D-3:** a janela de 5 min do estado estacionário **zera ao começar a gravar**;
  o tempo em "Pronto" não conta (acomodação e vedação). Zera junto as curvas
  (R3-03), a janela de CV (R3-01) e o marcador fantasma (R3-02).
- **D-4:** amostra em atraso = **uma amostra só**, com o tempo real decorrido,
  sem amostra repetida nem zerada; **teto clínico de 24 h** por sessão (o
  `uint32_t` sobra); base de tempo por **`examTimerTick(deltaMs)`** chamada do
  laço principal (`HAL_GetTick` no firmware, base monotônica no simulador), com a
  bateria injetando o delta.
- **D-5:** abortar pede **diálogo de confirmação** de dois toques ("Deseja
  realmente cancelar este exame? [Manter Exame] [Descartar Exame]"), no padrão da
  lista de exames; o destino continua **apagar** (sem mudar o formato do arquivo).
  Guardar como "interrompido" fica como débito para quando houver banco de dados.

Ordem: R-2 e R-3 primeiro, depois R-4 e R-8. Rotina: casos na bateria, uma
sabotagem por build para cada caso novo, firmware compilado (código, `.bss`,
warnings).

**25/09, noite: R-2 e R-3 implementados.**
- **R-2:** `examFlowContext()` (`EXAM_CTX_NONE`, `PREP`, `LIVE`, `DONE`) é a única
  definição de "exame ativo". Usada por `alarms.c` (fisiológicos só em LIVE, D-1),
  `calorimeter.c` (plausibilidade e histórico), `calHome.c` e o simulador, que só
  entrega paciente com o exame ao vivo. **D-2:** FR pulada no Espontâneo.
- **R-3 (D-3):** `examFlowStartRecording()` chama `calorimeterRestartHistory()`
  depois de zerar os marcadores; `calorimeterResetTrends` ganhou guarda para
  grafico ainda não criado.
- **Casos:** `runFase1R2R3Tests()`, 22 casos. Dois casos antigos dependiam da
  história que vazava ("usb seletor: e a janela…" e "no detalhe o ponto e o
  instante") e tiveram a **preparação** corrigida, com comentário.
- **Bateria 988 ok / 0 falhas**, os anteriores conferidos pelo nome.
- **Cinco sabotagens:** quatro pegas de primeira. **A do marcador fantasma passou
  verde**: o caso não criava a precondição (o passo da tendência lê a contagem
  antes de a amostra incrementar). Corrigido com 41 tiques e a precondição
  cobrada; refeita, a sabotagem é pega.
- **Firmware** (Makefile): 500.356 B de código, `.bss` 2.475.024 B, nenhum
  warning novo.
- Commit `c97d105`. Faltavam o R-4 e o R-8; o R-4 está no bloco abaixo.

**06/10: R-4 implementado (D-4).**
- **O relógio:** `examTimerTick(deltaMs)` em `examFlow.c`, chamado do laço
  principal (`Core/Src/main.c`, com `HAL_GetTick`; `LvglSimulator::tick`, com o
  tique do LVGL). Ele avança o modelo da monitoração
  (`calorimeterModelTick`: janela de 5 min, tendências, energia) e depois o
  exame. O timer da tela (`calorimeterTask`) **só redesenha**.
- **Atraso:** uma amostra só, com o tempo real (`sinceSampleMs %= intervalMs`).
- **Teto de 24 h:** `EXAM_MAX_DURATION_MS`; ao chegar nele `examFlowTick`
  finaliza e salva, e `examFlowAutoFinished()` diz que foi por isso.
- **Casos:** `runFase1R4Tests()`, 21 casos: 600 s em passos de 500, 480/520 e
  37 ms dão o mesmo exame (61 amostras, 12,0000 kcal); amostra única depois
  de 35 s parado; teto de 24 h. Cinco sabotagens (`tools/controles/r4.py`),
  todas pegas.
- **O que a bateria não alcança:** a ligação do relógio no laço do simulador,
  porque ela roda de dentro dele. Conferida por execução: na captura da tela
  34 o cronômetro passa dos 10:00 injetados (10:02).
- **Firmware** (Makefile): 500.540 B de código, `.bss` 2.475.032 B, nenhum
  warning novo; `examTimerTick` está no ELF e o `main` o chama. **No alvo
  falta medir**: lá o delta vem de `HAL_GetTick`.

**06/10: o roteiro de captura estava fotografando errado, e ninguém olhou.**
Defeito do instrumento, e não do produto. A captura dava "38 png, código 0" e
a bateria seguia verde, com:
- **o ar no lugar do paciente** nas telas com exame, desde o R-2 (25/09): o
  simulador só entrega o paciente com o exame ao vivo, e os roteiros que gravam
  em laço fechado gravavam a leitura que a tela anterior deixou;
- **gráficos vazios** nas telas 09, 10 e 34, desde o R-3: a gravação zera o
  histórico, e essas telas contavam com o que sobrava;
- **"Falha ao gravar" na faixa** das telas 19 e 22, pelo menos desde 22/09 (está
  nas capturas do pacote 1.0.12, em `C:/dev/comparacoes/telas-1.0.12`): a tela
  14 fica gravando, a 15 trocava o estado sem fechar a gravação, e o
  armazenamento recusava todas as seguintes.

Corrigido no roteiro (`leituraDoPaciente`, `monitoracaoParaOGrafico`, e a tela
15 aborta antes). `runRoteiroTests()`, 5 casos, percorre o roteiro na ordem e
recusa tela com o ar, com falha de gravação ou com o gráfico sem curva. Cinco
sabotagens (`tools/controles/roteiro.py`): **uma passou verde na primeira
rodada**, porque a leitura do paciente punha uma leitura na janela e o caso da
tela 34 cobrava só "> 0"; passou a cobrar a janela cheia, e a sabotagem é
pega. A captura grava agora `estado.csv`, com o estado do exame, os alarmes e
a primeira amostra de cada foto. **Captura feita antes de 06/10 não vale para
as telas com exame.**

**Bateria: 1014 ok / 0 falhas**, em duas rodadas seguidas; os 988 de 25/09
conferidos pelo nome, 26 novos. Registro de referência em
`D:/arquivo-capnografo/referencias/navtest-1014-r4-roteiro.log`.

**Ferramentas que passaram a morar no repositório** (a pasta temporária da
sessão foi apagada pelo Windows no intervalo de 25/09 a 06/10):
`tools/sim-construir.sh`, `tools/sim-rodar.ps1` (`-bateria [-referencia]`,
`-tiros`), `tools/controle-negativo.py` e `tools/controles/`.

**Três pontos para o Thiago decidir, abertos em 06/10:**
1. **Teto de 24 h × exame contínuo (P-23).** A D-4 manda um teto de 24 h por
   sessão; o tipo de exame "contínuo" e o resumo diário foram desenhados para
   vários dias. Hoje o exame é finalizado e salvo sozinho às 24 h, **sem aviso
   próprio** ao operador. A decidir: o aviso, e se o contínuo recomeça sozinho.
2. **Cadastro e calibração alcançados gravando (P-24).** `examFlowEnterSetup`
   e `examFlowEnterCalibration` trocam o estado mesmo gravando, sem fechar a
   gravação: ela fica aberta e toda gravação seguinte é recusada até
   reiniciar. A navegação não chega lá gravando; o roteiro de captura chegava.
   Proposta: uma guarda nas duas funções, junto do R-8 (mesmo arquivo).
3. **Curvas do exame anterior em "Pronto" (P-25).** O histórico zera ao
   começar a gravar (D-3). Antes disso, na tela de monitoração do exame
   seguinte, as curvas ainda são as do anterior, inclusive de outro paciente
   (dá para ver na captura 35). Não vai para o arquivo; fica na tela.
   Proposta: zerar também em `examFlowStartSetup`.

Commit `bba6019`. Faltava o R-8, que está no bloco abaixo.

**07/10: R-8 implementado (D-5), com a guarda do P-24. A Fase 1 está fechada no
simulador.** O Thiago respondeu em 07/10 "faz o commit e o push e o que você
achar melhor para o projeto": o R-4 foi commitado (`bba6019`), e a escolha
sobre os três pontos de 06/10 ficou delegada.
- **R-8:** gravando, o botão vermelho da barra **só pergunta**. O painel
  (`wd_abort`, em `gui/calorimeter.c`) é modal, no padrão do "Apagar este
  exame?" da lista: "Deseja realmente cancelar este exame?", a faixa âmbar de
  irreversibilidade, e "Manter Exame" (esquerda, neutro) e "Descartar Exame"
  (direita, vermelho). O exame **segue gravando** com a pergunta aberta. Ela
  fecha sozinha se o exame acaba, e ao reentrar na tela. "Descartar" só
  descarta se o estado ainda é RECORDING. O destino continua **apagar**.
- **P-24 (ponto 2 de 06/10): feito.** `examFlowEnterSetup` e
  `examFlowEnterCalibration` não entram gravando.
- **Casos:** `runFase1R8Tests()`, 20 casos (16 do R-8, 4 do P-24). Dez sabotagens (`tools/controles/r8.py`), uma por build, todas pegas.
- **Bateria 1034 ok / 0 falhas.** Os 1014 de 06/10 conferidos pelo nome; dois
  mudam de nome porque levam a contagem de telas (38 → 39). Referência em
  `D:/arquivo-capnografo/referencias/navtest-1034-r8.log`.
- **Roteiro de captura:** tela nova, `39-abortar-confirmacao`. As 39 saíram,
  código 0, sem falha de gravação no `estado.csv`.
- **Firmware** (Makefile): 502.532 B de código, `.bss` 2.475.072 B, só os dois
  warnings antigos.
- **Toque real do Windows: verificado em 07/10, à noite** (bloco abaixo).
  **Não verificado: no alvo.**

**07/10, noite: a pergunta de abortar com toque real do Windows.** Modo novo,
`tools/toque-real-windows.py <exe> --abortar`. Commit e push em 08/10/2026,
com o OK do Thiago (é o commit seguinte ao `6387d7e`). Nenhum fonte de
`HM_BL/` nem de `Simulador/` mudou.
- **O que roda:** o percurso duas vezes, cada uma num simulador novo e com
  dados novos: com o mouse (controle) e com o dedo (`InjectTouchInput`). O
  exame começa pelo F2 e por um clique em "Iniciar gravação", e **não** pela
  tela 39 do tour, que abre a pergunta pelo mesmo botão que se quer testar.
- **Resultado: código 0**, 12 checagens com o mouse e 12 com o dedo, as mesmas
  nos dois. Build de depuração da árvore do `6387d7e`, monitor 1920×1080.
  Quatro rodadas com 0: três na escala 2,25 e uma com `--escala 0.8`.
  1. um toque no botão vermelho abre a pergunta, e o exame segue gravando no
     mesmo arquivo;
  2. com ela aberta, o toque em "Finalizar teste" não finaliza, e a pergunta
     continua aberta;
  3. "Manter Exame" fecha a pergunta, e o exame segue gravando na monitoração;
  4. botão vermelho e "Descartar Exame": tela inicial, nenhum arquivo de
     exame, nenhuma gravação em curso;
  5. cinco toques chegaram ao app como cinco toques, e os cinco cliques de
     mouse que o Windows fabrica a partir deles foram ignorados.
- **De onde sai cada resposta, sem gancho novo no simulador:** "está gravando"
  de uma tecla do tour, que o app recusa por escrito (a regra do R8-02);
  "exame salvo" dos arquivos `exame-*.bin` da pasta de dados; "pergunta
  aberta" do botão vermelho e da faixa âmbar na tela. As fotos foram olhadas.
- **Controle negativo:** `tools/controle-negativo-toque.py
  tools/controles/abortar-toque.py` (novo), **sete sabotagens, uma por build,
  todas pegas**, cada uma pela checagem esperada:
  - cinco desfazem a **regra** e falham com o mouse e com o dedo: o primeiro
    toque descarta; o véu não engole; "Manter" descarta; "Descartar" só fecha;
    "Descartar" **salva** em vez de apagar (aqui a tela fica certa, e só a
    contagem de arquivos vê);
  - duas desfazem o **caminho do toque** em `Simulador/mainwindow.cpp` e
    falham **só com o dedo**: o aperto do dedo não chega ao LVGL; e o clique
    de mouse fabricado do toque é aceito. Nesta segunda o percurso inteiro
    passa neste PC, e só a contagem de entradas acusa (5 toques, 7 cliques).
  - `calorimeter.c` e `mainwindow.cpp` voltaram idênticos (SHA-1 `91550cd5…` e
    `e812d4c2…`, e `git diff` vazio em `HM_BL/` e `Simulador/`); no build
    limpo o modo voltou a sair com 0.
- **Uma rodada abortou (código 4):** o Firefox tomou a frente no meio da
  terceira sabotagem, com o Thiago usando o PC. A guarda não mandou nada para
  ele. A sabotagem foi repetida sozinha e pega.
- **O que este resultado não cobre:** é o simulador no Windows com toque
  **injetado**, e não um painel de toque físico nem o alvo; toque de 80 ms, sem
  toque longo; tema padrão.
- **Achado de passagem, corrigido em 08/10:** `--nota` saía **inválido (código 3)**.
  Ele andava pelo tour com PageDown, a tela 14 deixa um exame gravando, e
  desde o R8-02 (24/09) as teclas do tour são recusadas gravando: parava na
  14, sem chegar à 27. O `--arrasto` usava o mesmo laço até a tela 30 (não
  rodado em 07/10). Os dois tinham sido aprovados em 22/09 e não tinham sido
  refeitos desde então.
  O primeiro roteiro que deixa um exame gravando tranca as teclas: pelo
  PageDown é a tela 14; pulando com F15, a 19; pelo PageUp, a 39. As telas 20
  a 38 não têm caminho só de teclas: o conserto pede outro jeito de chegar.
  **Corrigido em 08/10** por uma sessão separada: bloco seguinte.

**08/10, madrugada: `--nota` e `--arrasto` voltaram a chegar ao que testam.**
**Código 0 nos dois**, no build de depuração, monitor 1920×1080, com toque real
do Windows. Commit e push em 08/10/2026, com o OK do Thiago (é o commit seguinte ao
`b8e9105`). `HM_BL/Application` não
mudou; mudaram `Simulador/` (um gancho de teste) e `tools/`. O Thiago liberou
o PC ("pode rodar agora, vou sair do PC"); as rodadas foram de 00:55 a 01:21,
e no build de depuração nenhuma abortou nem saiu inválida.
- **`--nota` chega pelo fluxo real:** F2, um clique de mouse em "Iniciar
  gravação" e outro em "Marcar evento". É o caminho do operador, e a regra que
  trancou o tour não tranca o botão. O campo chega vazio (a tela 27 do tour
  punha um texto): "Anotar" só fecha, e gravar a nota continua sendo caso da
  bateria.
- **`--arrasto` chega por gancho, `HM_BL_TOUR=30`** (novo, em `Simulador/`): o
  simulador abre a tela 30 do tour quando o splash acaba. Arrastar para o
  passado exige mais de uma janela (60 amostras) de exame gravado, e desde o
  R-4 o relógio do exame é o tempo real: pelo fluxo real seriam mais de dez
  minutos por percurso. Um clique de mouse em AO VIVO devolve ao agora, e o
  modo só mede depois de ver o botão sumir.
- **A guarda do R8-02 mudou de função, e não de regra:** saiu de
  `LvglSimulator::tourKey` e foi para `tourOpen`, por onde passam as teclas e o
  gancho. O gancho vale uma vez, no arranque, e fica fora da captura e da
  bateria; número inválido encerra o simulador com código 2.
- **Achado a mais:** o `--arrasto` antigo estava quebrado por dois motivos, e
  só o primeiro aparecia. Depois da tela 30 ele apertava F9, que desde 06/10
  (`monitoracaoParaOGrafico`) aborta o exame e monitora sem gravar.
- **Os dois modos viraram dois percursos**, mouse (controle) e dedo, cada um
  num simulador novo, no formato do `--abortar`; a preparação é sempre com o
  mouse. No `--abortar` só o despacho virou função (`dois_percursos`); o corpo
  do modo não foi tocado. O estado é lido pela assinatura do que se espera
  ver: o "Anotar" verde, que muda de lugar com o teclado, a cor das teclas, e
  o botão AO VIVO. As fotos foram olhadas.
- **Resultado do `--nota`:** 4 checagens com o mouse e 4 com o dedo, as
  mesmas: abre sem teclado; o campo sobe o teclado e o painel sobe junto;
  "Anotar" fecha tudo e a monitoração volta; cada entrada chegou uma vez
  (2 toques, e os 2 cliques de mouse fabricados deles ignorados).
- **Resultado do `--arrasto`:** 3 e 3, as mesmas: arrastar no gráfico mostra
  o passado; arrastar na faixa da escala também; cada entrada chegou uma vez.
- **Cinco rodadas com 0 de cada modo:** quatro na escala 2,25 (antes dos
  controles, no build limpo de cada controle e duas depois de todos) e uma
  com `--escala 0.8`.
- **Bateria 1034 ok / 0 falhas**, na plataforma normal, com os 1034 nomes de
  07/10 conferidos (0 sumiram, 0 novos). Com a guarda tirada de `tourOpen`
  (`tools/controles/tour.py`, novo) caem dois casos, e só eles, ambos do
  R8-02.
- **Controle negativo do toque real: nove sabotagens novas, uma por build,
  todas pegas**, cada uma pela checagem esperada:
  - `tools/controles/nota-toque.py`: o painel abre com teclado, como era até
    21/09; o campo não sobe o teclado; "Anotar" não fecha (as três falham com
    o mouse e com o dedo); o aperto do dedo não chega ao LVGL; o clique de
    mouse fabricado do toque é aceito (as duas falham só com o dedo);
  - `tools/controles/arrasto-toque.py`: o arrasto não anda no tempo; a faixa
    da escala fica muda, como era até 17/09 (mouse e dedo); o movimento do
    dedo não chega ao LVGL; o clique fabricado é aceito (só dedo);
  - a primeira do `--nota` mexe no que "Marcar evento" abre, por onde o modo
    chega ao painel: saiu **falhou**, e não inválido. Nas duas do clique
    fabricado o percurso inteiro passa neste PC, e só a contagem de entradas
    acusa (2 toques, 5 cliques).
- **`--abortar` refeito** por causa do despacho: código 0, 12 e 12, e duas
  das sete sabotagens de 07/10 repetidas e pegas, uma de cada tipo (T1 e T6).
- **Fontes de volta:** `git diff` vazio em `HM_BL/`; a ferramenta confere o
  SHA-1 a cada sabotagem (`calorimeter.c` segue em `91550cd5…`, o de 07/10).
- **O que este resultado não cobre:** o de 07/10 (toque injetado, e não painel
  físico nem o alvo; tema padrão). Os modos de dois percursos pedem binário
  de 24/09 em diante, e o `--arrasto` de 08/10 em diante. Rodados contra o
  pacote 1.0.13 extraído, os dois saem **inválidos** (código 3), dizendo por
  quê: no `--nota`, o F1 abre a tela inicial com o exame gravando, porque
  aquele binário é anterior ao R8-02; no `--arrasto`, falta o gancho. Os modos
  padrão, `--widgets`, `--saida`, `--barra` e `--usb` não foram refeitos desde
  22/09.
- **Onde estão as saídas brutas:**
  `D:/arquivo-capnografo/referencias/toque-real-nota-arrasto-2026-10-08.txt`,
  com `controle-tour.txt`, `controle-nota-toque.txt`,
  `controle-arrasto-toque.txt` e `navtest-1034-tour-0810.log`.
- **Antes das rodadas, sem tela:** o gancho foi ensaiado na plataforma
  `offscreen` do Qt, que não cria janela (`HM_BL_TOUR=30` abre a tela; `abc`,
  `0` e `40` saem com código 2), e a bateria também (1034/0). Não vale como
  resultado: a regra do projeto é a plataforma normal, e é dela o número acima.

**Continuam abertos, com proposta minha e sem decisão:**
- **P-23, teto de 24 h × exame contínuo.** Proposta: aviso próprio na tela ao
  encerrar pelo teto. Se o contínuo recomeça sozinho é decisão clínica.
- **P-25, curvas do exame anterior em "Pronto".** Não é uma linha: zerar em
  `examFlowStartSetup` tira as curvas de outro paciente, mas o cadastro e a
  calibração voltam a encher a tendência com o ar, e zerar ao entrar na
  monitoração apagaria as curvas de quem volta para olhar um exame
  finalizado. Precisa de uma regra de produto antes do código.

**08/10: Fase 2 implementada (R-5 e R-9), a pedido do Thiago ("veja as outras
sessões e pode seguir"). Commit e push em 12/10, depois do "seguimos" dele.**

*R-5, proteções numéricas (M-2 e M-3 da revisão de 23/09).*
- `sensors.c`, `derive()`: só calcula com VO2 ≥ 1 mL/min (`DERIVE_VO2_MIN`) e
  VCO2 ≥ 0; fora disso RQ e REE valem zero. Antes a guarda era "VO2 > 0": VO2
  minúsculo dava RQ infinito, e com VO2 zero o REE seguia em 1,59 × VCO2.
- **A entrada já recusava módulo absurdo**: `calFactorsIsMeasurable()` tem o teto
  `CAL_MEASURABLE_ABS_MAX` (10⁶). Eu acrescentei um segundo teto igual em
  `sensors.c`, e a sabotagem dele **passou verde**: foi assim que a duplicata
  apareceu. Saiu. Ficaram os dois casos, que a regra não tinha no sensor.
- **O sinal negativo NÃO é recusado na entrada**, de propósito: um analisador
  lendo o ar pode entregá-lo, e recusar o quadro em qualquer estado acenderia
  alarme técnico na tela inicial. Durante o exame a plausibilidade o acusa.
  Fechar isto pede o contrato do MAG4 (R-6).
- `gui/calorimeter.c`: `coefVariation()` devolve `CV_NO_DATA` (−1) com menos de
  duas leituras ou média abaixo de 1 mL/min; o arco mostra `--` em cor neutra; o
  painel de Info escreve `--`; `calorimeterIsSteady()` recusa o sentinela.
- **O mesmo predicado estava em mais três lugares**: `examResults.c` (três
  saídas com CV 0), a tela de resultado (`gui/calResults.c`, que escrevia
  "CV 0,0% estável" em verde para um exame de uma amostra) e o CSV
  (`examStore.c`, que agora deixa o campo vazio). A busca dos melhores 5 min
  não mudou: ali o "sem dado" continua valendo zero.
- Casos: `runFase2R5Tests()`, 22. Sabotagens: `tools/controles/r5.py`, 15.

*R-9, rasterizador de fontes (A-8 da revisão).*
- `HM_BL/Application/Fonts/gl_true_type.c`: o alocador das arestas ativas faz a
  conta em bytes e recusa quando o vetor acaba; a mesma guarda em `MemVertex`
  (dois sítios), `scanline_data`, `MemEdge`, `Mempoint` e
  `Memwinding_lengths`. O que não cabe **não é desenhado**. Saiu o
  `assert(z != NULL)`: quem chama já testa o NULL, e assert no firmware é tela
  congelada.
- Diagnóstico novo, para a bateria e para ler por SWD: `glTrueTypeRefusals()`,
  `glTrueTypeLastRefusal()`, `glTrueTypeHeapPeak()`, `glTrueTypeHeapSize()`.
- **Medido:** em toda a bateria (três idiomas, três temas) o heap das arestas
  chegou a 2.056 de 4.096 bytes no PC, e nenhum glifo foi recusado. No ELF do
  alvo `Memhheap_chunk` tem 2.048 bytes; o bloco, pelas contas da estrutura,
  1.796: cabe um.
- **Sem caso:** a guarda de `MemVertex` (pede fonte com glifo de mais de 511
  vértices) e a conta em bytes do alocador (o vetor só comporta um bloco).
- Casos: `runFase2R9Tests()`, 9. Sabotagens: `tools/controles/r9.py`, 5.
- **A quinta sabotagem saiu "passou verde" por defeito da ferramenta**, e não do
  caso: âncora de duas linhas num arquivo CRLF (`gl_true_type.c`) não era
  aplicada, e o build ia sem sabotagem. `tools/controle-negativo.py` passou a
  trocar em LF, devolver o CRLF e parar se a troca não mudar nada. Refeita, é
  pega.

*Os números.* Bateria **1065 ok / 0 falhas**, os 1034 de 07/10 conferidos
pelo nome, 31 novos; referência em
`D:/arquivo-capnografo/referencias/navtest-1065-fase2.log`. Captura 39/39,
código 0, olhada. Firmware (Makefile): 503.092 B de código, `.bss` 2.475.064 B;
os avisos são os de antes.

**Abertos depois da Fase 2:**
- a recusa do sinal negativo na entrada (contrato do MAG4);
- o CV da monitoração é populacional e o do resultado, amostral (decisão);
- P-23 (teto de 24 h × exame contínuo) e P-25 (curvas do exame anterior em
  "Pronto"), com proposta acima.

**12/10: P-25 implementado, com a decisão D-9. Commit e push em 13/10**: ao
liberar a tela ele escreveu "se precisar de escolhas minhas, faz a que você
recomendaria", e o commit era a que eu recomendava. O Thiago voltou em 12/10
("veja as outras sessões e seguimos"): as outras sessões estavam paradas desde
08/10, a Fase 2 foi commitada (`b52c7ea`) e, perguntado, ele escolheu o P-25 e
respondeu **"eu aviso"** para o uso da tela do PC.
- **A regra (D-9):** a história da monitoração (os dois gráficos e a janela de
  5 min) zera ao começar um exame novo; o cadastro e a calibração não a
  alimentam; voltar à monitoração depois de finalizar **mantém** as curvas do
  exame. A D-3 (zerar ao começar a gravar) continua valendo.
- **Código:** `forgetPreviousExam()` (`examFlow.c`) chama
  `calorimeterRestartHistory()`, e vale para `examFlowStartSetup` e para o
  abortar gravando; em `gui/calorimeter.c` o histórico só recebe com o exame ao
  vivo ou encerrado (`EXAM_CTX_PREP` saiu).
- **Casos:** `runP25Tests()`, 8. Sabotagens: `tools/controles/p25.py`, 4; uma é
  a alternativa recusada (zerar ao entrar na monitoração).
- **Um caso do R-5 mudou de preparação:** enchia a janela de 5 min no
  cadastro, que saiu do histórico; passou a enchê-la com o exame encerrado.
  As três sabotagens do R-5 que o derrubam (S6, S7, S8) foram refeitas.
- **Como rodou:** tudo ensaiado antes com `QT_QPA_PLATFORM=offscreen`, que
  não abre janela; a rodada oficial, na plataforma normal, em 13/10, de 01:00
  a 01:31, depois do "pode rodar" do Thiago. Com o monitor desligado roda
  igual: a bateria e a captura leem a memória do simulador, e não a tela.
- **A tela 35 do roteiro** contava com as curvas que a 34 deixava; com o
  P-25 saiu quase vazia, e só olhando a captura se viu. Passou a medir os
  próprios dez minutos, com caso em `runRoteiroTests()` e sabotagem
  (`tools/controles/roteiro.py`, S6). Sabotagens ao todo: 4 do P-25, 3 do
  R-5 refeitas e 1 do roteiro, todas pegas.
- **Números:** bateria **1074 ok / 0 falhas**; referência em
  `D:/arquivo-capnografo/referencias/navtest-1074-p25.log`. Captura 39/39,
  olhada. Firmware 503.092 B, o mesmo de 08/10: a chamada nova entrou como
  salto de cauda (conferido no ELF).

**Abertos em 12/10:** P-23 (teto de 24 h × exame contínuo), a recusa do sinal
negativo na entrada (contrato do MAG4) e o CV populacional × amostral.

**13/10: grupo 5 da lista de pendências, primeira leva.** A lista completa do
que falta foi dada ao Thiago em 13/10 (oito grupos: MAG4, bancada, eletrônica do
produto, decisões, software sem bancada, verificação a refazer, documentação e
simulador de apresentação). Ele pediu o grupo 5, o do software sem bancada.
- **P-23, o aviso:** `STR_AUTO_FINISHED` na faixa da monitoração
  ("Encerrado: limite de 24 h", em `COL_WARN`) e `STR_AUTO_FINISHED_HOME` com a
  linha de baixo na tela inicial, quando `examFlowAutoFinished()`. Some ao
  começar outro exame. Casos: `runP23Tests()`, 8, um deles conferindo que o
  texto cabe numa linha da faixa estreita nos três idiomas. Telas 40 e 41 no
  roteiro. **Não é alarme, não tem som, e o exame contínuo não recomeça
  sozinho**: isso continua decisão clínica.
- **Persistência:** `SplashRestoreSaved()` saiu do `SplashInit()` para a
  bateria poder chamá-la; não muda o que faz. Casos: `runPersistenciaTests()`,
  14, com o requisito no nome ("RS-ARM-05:", "RS-ALM-11:"), porque
  "persistencia:" já era o prefixo dos casos do arquivo de pacientes.
- **RS-ALM-07:** `runAlarmeVisivelTests()`, 3 casos, percorre as 41 telas com
  uma condição técnica levantada depois de carregar. Em todas a faixa aparece
  e não fica coberta; o texto longo passa por baixo dos botões da barra, que é
  a anomalia já conhecida.
- **Sabotagens:** `tools/controles/p23.py` (5), `persistencia.py` (7),
  `alarme-visivel.py` (3), todas pegas, rodadas na plataforma sem janela em 13/10, cujos veredictos bateram com os da normal em 08/10 e 12/10; a bateria (duas vezes) e a captura oficiais rodaram na plataforma normal, na madrugada de 14/10.
- **Números:** bateria **1099 ok / 0 falhas**, referência em
  `D:/arquivo-capnografo/referencias/navtest-1099-grupo5a.log`; captura
  41/41, olhada; firmware 503.548 B, `.bss` 2.475.064 B.
- **Visto de passagem, sem mexer:** com RQ zero os arcos de substrato mostram
  "GORD 100 %" (DOC-SW-10).

**17/10, madrugada, perto das 4 h: R16-28, R16-29, R16-30 e R16-36.** Os baixos técnicos, segunda
parte, e o fim do que o simulador alcança da R16.
- **R16-28:** no `readHeader`, terminador no nome e na data de nascimento e
  sexo conferido; no `examResults.c`, amostra que não é medida conta como
  suspeita na média e vira buraco na curva.
- **R16-29:** `examStoreBegin` remove o arquivo quando o cabeçalho não grava.
- **R16-30:** `if (m > 255) m = 255;` no `gl_true_type.c`, como no original.
- **R16-36:** `civilDaysInMonth()` no `civilTime.c`, usado pelo `dobValid`; e
  a exportação que falha devolve o exame da tela.
- **Casos:** `runBaixosTecnicosBTests()`, com o arquivo forjado direto no
  armazenamento do simulador.
- **Controles:** `tools/controles/grupo3b2.py`.
- **Números:** bateria **1262 ok / 0 falhas**, referência em
  `D:/arquivo-capnografo/referencias/navtest-1262-lote3b2.log`; as 41 capturas iguais às do grupo 3b1 (`tiros-20261017-lote3b1`), fora o relógio: o teto do rasterizador não mudou nenhum pixel das telas do roteiro, e a referência continua aquela;
  firmware 510.092 B, `.bss` 2.474.688 B.

**17/10, madrugada, mais tarde: R16-20, R16-21, R16-23, R16-24 e R16-25.** Os baixos técnicos,
sem decisão clínica, primeira parte.
- **R16-20:** `EXAM_CAP_RETRY_MS` (1 s) no `examFlow.c`. O 0xCF "em rajada" do
  achado não acontecia: o `mag.c` manda o CF uma vez só.
- **R16-21:** a cor do RQ pelo inteiro de centésimos que o `formatBR` mostra;
  `examResultsSampleSec()` para os tempos da janela, na tela e no CSV.
- **R16-23:** a segunda nota pendente se junta à primeira, com " / ".
- **R16-24:** `viewIntervalSec()` no `calCharts.c`, lido do cabeçalho do exame
  mostrado a cada chamada (um id volta a ser usado depois de apagar o exame
  mais recente, e guardar por id daria o intervalo de outro exame).
- **R16-25:** `csvTexto()` no `examStore.c`, na exportação.
- **Texto velho:** o §1 do DOC-05 dizia que o teto não avisava o operador.
- **Casos:** `runBaixosTecnicosATests()`; ganchos novos no armazenamento do
  simulador (tentativas de escrita, falha de escrita sem falhar a criação,
  contagem de arquivos).
- **Controles:** `tools/controles/grupo3b1.py`; o S6 do `substratos.py`
  repetido, com a âncora nova.
- **Números:** bateria **1253 ok / 0 falhas**, referência em
  `D:/arquivo-capnografo/referencias/navtest-1253-lote3b1.log`; as 41 capturas comparadas com as do grupo 3a (`tiros-20261017-lote3a`): mudou só a 22, o resultado, olhada: a janela passou de "00:00 - 04:50" a "00:10 - 05:00", porque a primeira amostra do exame do roteiro está gravada em 10 s, e a tela agora mostra os instantes gravados, os mesmos da tabela do CSV. Referência nova em `D:/arquivo-capnografo/referencias/tiros-20261017-lote3b1`;
  firmware 509.916 B, `.bss` 2.474.688 B.

**17/10, madrugada: R16-19 (D-16), R16-22 (D-17), R16-26 (D-18) e R16-27 (D-19).** O
Thiago decidiu os quatro na noite de 16/10, pelas perguntas.
- **R16-19 (D-16):** rótulo próprio para o "+N" na barra (`lb_alarmMore`).
  Com "+N", a faixa tem a altura de uma linha e a largura que deixa a contagem
  antes do sino; sem "+N", é a de sempre. Com largura fixa e altura livre, o
  LVGL 9 quebrava a faixa em duas linhas: o RS-ALM-07 acusou nas 41 telas.
- **R16-22 (D-17):** `RECORD_LOCK_MS` (1 s) no `calorimeter.c`; a troca de
  função é vista no redesenho do botão (o teto também a troca), e abrir a tela
  zera a trava.
- **R16-26 (D-18):** `PRED_AGE_MIN` (18) nas seis equações, Owen incluída: a
  pergunta citou três, e a regra escolhida foi "só adultos";
  `predictedPercent()` com teto de 999 %.
- **R16-27 (D-19):** os equivalentes de Lusk (5,047 e 4,686 kcal por litro de
  O2), que reproduzem a tabela: a bateria confere RQ 0,80, 0,85, 0,90 e 0,95.
- **Texto velho:** o §4 do DOC-05 dava a plausibilidade só com exame ao vivo
  (D-10) e a janela que não zera e o CV de 0 % (D-3, D-9, R-5) por abertos.
- **Casos:** `runAlarmeContagemTests()`, `runToqueDuploTests()`,
  `runPreditoAdultoTests()` e `runSubstratosEnergiaTests()`.
- **Controles:** `tools/controles/grupo3a.py`, com o A4 passando verde até o
  caso da D-16 redesenhar em português antes de apagar; o `substratos.py`
  repetido.
- **Números:** bateria **1242 ok / 0 falhas**, referência em
  `D:/arquivo-capnografo/referencias/navtest-1242-lote3a.log`; as 41 capturas comparadas com as da noite de 16/10 (`tiros-20261016-lote2b`): mudaram doze, todas olhadas. Seis pelos arcos de substrato (02, 03, 14, 27, 34 e 40: em RQ 0,78, GORD 74 % e CARB 26 % passaram a 73 % e 27 %, o que a tabela de Lusk dá), e sete só pela data, que passou da meia-noite e a máscara não cobre (06, 08, 14, 17, 22, 23 e 38). Nenhuma faixa de alarme do roteiro tem "+N": lá há um alarme por vez. Referência nova em `D:/arquivo-capnografo/referencias/tiros-20261017-lote3a`;
  firmware 509.460 B, `.bss` 2.474.688 B.

**16/10, noite: R16-11 (D-15), R16-09 (D-11) e R16-18 (D-12).** O segundo grupo
do pedido "vamos seguir oq ainda falta da r16?".
- **R16-11 (D-15):** `APP_CLOCK_YEAR_MIN` (2026) em `app.h`; `appNowEpoch()` e
  `patientAgeYears()` recusam ano anterior; `ALARM_TECH_CLOCK_UNSET` (baixa),
  puxado a cada tique pelo `evaluateClock()`; "sem data" na lista, na
  confirmação de apagar e no resultado; o seletor de ano começa em 2026. Fica:
  o fio do VBAT (bancada); a calibração feita sem hora aparece como "nunca
  calibrado", do lado seguro.
- **R16-09 (D-11):** `APP_STEADY_CV_PCT` e `APP_STEADY_MIN_S` em `app.h`, lidos
  pela monitoração e pelo resultado. A frase da decisão, "trecho curto para
  dizer", passava 23 px da margem em português e em espanhol (medido pela
  bateria): na tela ficou "trecho curto".
- **R16-18 (D-12):** `examFlowEnterMonitoring()` não tira o FINISHED. Nenhum
  caso dependia do contrário, fora os dois do RS-FLX-01, renomeados; o
  `demo_backends.c` (protegido) chama a função entre os dois exames de
  demonstração, e a gravação seguinte já partia de FINISHED.
- **Texto velho:** o DOC-04 e o DOC-05 não tinham a D-10 (a tabela de estados
  e o "quando vale" dos fisiológicos) nem a D-13 e a D-14 (a tabela de
  condições técnicas, a persistência, o exame interrompido).
- **Casos:** `runRelogioSemHoraTests()`, `runEstavelResultadoTests()` e
  `runRetomarEncerradoTests()`.
- **Controles:** `tools/controles/relogio.py`, `estavel.py`, `retomar.py`; o
  `p25.py` repetido, com o S3 passando verde até entrar o caso "P-25: voltar
  a monitoracao em Pronto mantem as curvas do paciente"; o S14 do `r5.py`
  saiu (DOC-SW-08). O `controle-negativo.py`
  passou a gravar com novas tentativas: o `p25.py` caiu com `OSError 22` ao
  abrir o `examFlow.c` que o `retomar.py` acabara de restaurar.
- **Números:** bateria **1219 ok / 0 falhas**, referência em
  `D:/arquivo-capnografo/referencias/navtest-1219-lote2b.log`; as 41 capturas comparadas com as da tarde (`tiros-20261016-lote2a`): mudou só a 08, o seletor de ano, que agora começa em 2026 (sem o 2025 acima), olhada; a 22, o resultado, não mudou, porque a janela dela tem 30 amostras de 10 s e segue "estável"; referência nova em `D:/arquivo-capnografo/referencias/tiros-20261016-lote2b`;
  firmware 508.756 B, `.bss` 2.474.672 B.

> **Nota de 30/10:** o R16-07 abaixo foi dado por corrigido, e não estava. Corrigido
> em 31/10: ver a prioridade 1 da auditoria, no alto deste arquivo.

**16/10, tarde: R16-13 (D-13), R16-15 e R16-07 (D-14).** O Thiago pediu
"vamos seguir oq ainda falta da r16?" e decidiu D-11 a D-15 nas perguntas.
- **R16-13:** `ALARM_TECH_CONFIG_SAVE` (baixa), alimentada por
  `alarmsReportConfigSave()` com um bit por bloco (limites, ajustes,
  calibração), que as três gravações chamam; `alarmStoreLastSaveResult()`; a
  tela de limites só apaga `LIMITS_LOST` se a gravação não falhou. Sem backend
  não acusa: é o build (P-18).
- **R16-15:** o `mirrorTick()` se pausa ao achar a tela escondida; abrir a
  tela o retoma.
- **R16-07:** bit alto de `formatVersion` (`EXAM_VERSION_OPEN`) no cabeçalho
  enquanto grava, desligado só pela escrita final; `EXAM_VERSION_OF()` nas
  comparações de versão. No `SplashRestoreSaved()`,
  `examFlowCheckInterrupted()` olha o exame mais recente. No firmware de
  demonstração o armazenamento é RAM e nasce vazio: lá isto só passa a achar
  algo com memória não volátil.
- **Casos:** `runGravacaoConfigTests()`, `runEspelhoGraficosTests()` e
  `runInterrompidoTests()`.
- **Controles:** `tools/controles/gravacao.py`; o `persistencia.py` repetido,
  com as âncoras S2 e S3 refeitas.
- **Números:** bateria **1189 ok / 0 falhas**, referência em
  `D:/arquivo-capnografo/referencias/navtest-1189-lote2a.log`; as 41 capturas comparadas com as do fim da manhã (`tiros-20261016-d10`): nenhuma mudou fora das máscaras de relógio, e nenhuma faltou; referência nova em `D:/arquivo-capnografo/referencias/tiros-20261016-lote2a`;
  firmware 508.396 B, `.bss` 2.474.664 B.

**16/10, fim da manhã: R16-03 com a decisão D-10.** O Thiago aprovou em 16/10 a
recomendação ("faz 3"): depois do teto de 24 h os alarmes do paciente
continuam ligados.
- **Regra:** `examFlowPatientConnected()` em `examFlow.c` = exame ao vivo, ou
  encerrado pelo teto (`examFlowAutoFinished()`, que só vale em FINISHED).
  Perguntam a ela `measuringPatient()` (alarms.c), a plausibilidade e o
  "Sem comunicação" do cabeçalho (calorimeter.c) e o paciente do simulador
  (sim_stubs.cpp). Sair do encerrado (outro exame, retomar) devolve a regra
  ao contexto.
- **Casos:** `runD10Tests()` ("D-10: …"). O `p23AoTeto()` passou a gravar com
  leitura pelo sensor: sem enlace, depois do teto o cabeçalho diria
  "Sem comunicação" no lugar do aviso que aqueles casos conferem.
- **Controles:** `tools/controles/d10.py` (6); `p23.py` repetido.
- **Números:** bateria **1165 ok / 0 falhas**, referência em
  `D:/arquivo-capnografo/referencias/navtest-1165-d10.log`; as 41 capturas comparadas com as do meio da manhã: mudaram a 40 e a 41, que vêm depois do teto (o paciente no sensor, e não o ar), olhadas; e a 06, só porque a hora passou de 09 para 10 e a máscara de 14/10 começava em x = 140, com o "1" em x = 136 (corrigida para 132, depois do fim da data); referência nova em `D:/arquivo-capnografo/referencias/tiros-20261016-d10`;
  firmware 507.076 B, `.bss` 2.474.656 B.

**16/10, meio da manhã: R16-04, R16-06, R16-08, R16-10 e R16-12 corrigidos no simulador.**
- **Janela padrão:** `examResultsDefaultWindow()` (examResults.c), pelo tipo do
  cabeçalho, chamada pela tela de resultado e pela exportação.
- **Predito do exame:** `predictedSubject_t`, `predictedAgeAt()` e
  `predictedREEFor()` em `predicted.c`; o resultado monta o paciente do
  cabeçalho, com a idade na data do exame. Na linha do título, nome e início.
- **Exportação:** `exportOk` em `examStore.c`, com `emit()` e
  `leAmostraExport()`; no simulador, `examStoreSimFailExportAt()` e
  `examStoreSimFailReadsFrom()` injetam a falha. "Inicio" e "Exportado pela
  versao" no CSV; a versão que gravou não está no cabeçalho.
- **Sem amostra válida:** `--` na tela, campo vazio no CSV, e
  `examResultsFindBestWindow()` diz se o exame é curto ou se não tem trecho
  válido (`STR_NO_VALID_WINDOW`).
- **Casos e controles:** `runLaudoTests()` ("R16-04: …" a "R16-12: …");
  `tools/controles/laudo.py` (14 sabotagens).
- **Números:** bateria **1155 ok / 0 falhas**, referência em
  `D:/arquivo-capnografo/referencias/navtest-1155-laudo.log`; as 41 capturas comparadas com as da manhã: mudou só a 22 (o nome e o início do exame na linha do título), olhada; a hora desse rótulo entrou nas máscaras de `tools/compara-capturas.py`, como a das telas 06, 08, 12 e 17; referência nova em `D:/arquivo-capnografo/referencias/tiros-20261016-laudo`;
  firmware 507.052 B, `.bss` 2.474.656 B.

**16/10, manhã: R16-01 e R16-02 corrigidos no simulador.** Pedido do Thiago:
"faz 1, 2 e 3" (os três primeiros passos do §6 da revisão de 15-16/10).
- **Regra nova:** `sensorsReadingCurrent()` (enlace de pé e último quadro
  aceito) e `sensorsFrameRejected()`, em `sensors.c`. Perguntam a ela: a
  amostra (`examFlowWhyInvalid`, motivo de sensor); a plausibilidade (o
  quadro recusado é sinal ruim no exame ao vivo, e o enlace caído não, para
  o arquivo não dizer "valor implausivel" de um cabo solto); a monitoração
  (`--`, "Sem comunicação" no cabeçalho, janela de 5 min que recomeça,
  energia que não soma, curvas com ponto vazio, "estável" que não sai); e o
  painel Info.
- **Achado no caminho:** com buraco no meio da curva, o gráfico afastado sem
  arquivo (`fillFromLive`, em `calCharts.c`) contava os pontos cheios um a um
  e perdia o começo do exame; passou a contar do primeiro ponto.
- **Casos:** `runSemMedidaTests()` (20, "R16-01: …" e "R16-02: …"), com o
  cenário da revisão: 6 min medidos, 6 de quadros recusados e 6 medidos, e
  os melhores 5 min longe do trecho congelado. Um caso antigo mudou de
  preparação: "P-23: ao comecar outro exame o aviso some" gravava sem
  enlace, e passou a receber uma leitura pelo sensor.
- **Controles:** `tools/controles/sem-medida.py` (14 sabotagens); o
  `p23.py` repetido, por causa do caso acima; e o S2 do `roteiro.py`, que
  não rodava desde que a âncora passou a aparecer duas vezes, com âncora
  única. `python tools/controle-negativo.py --ancoras` confere todas as
  âncoras em segundos: vale depois de mexer em código que algum controle
  sabota. O `controle-negativo.py` chama o `sh` do Git: rodar do Git Bash,
  e não do PowerShell, onde ele não está no caminho.
- **Números:** bateria **1141 ok / 0 falhas**, referência em
  `D:/arquivo-capnografo/referencias/navtest-1141-sem-medida.log`; as 41 capturas comparadas com as de 14/10: mudou a 11 (alarme ativo: `--` e "Sem comunicação", onde antes ficavam os últimos números com "Pronto para iniciar"), e seis só na data do calendário (06, 08, 14, 17, 23 e 38), todas olhadas; referência nova em `D:/arquivo-capnografo/referencias/tiros-20261016-sem-medida`;
  firmware 506.196 B, `.bss` 2.474.640 B.

**14/10, noite: captura reproduzível.**
- **Como:** `s_tickVirtual` em `Simulador/lvglsimulator.cpp`. Com
  `HM_BL_SHOTS`, o `tick_get_cb()` devolve um contador que anda 16 ms por
  `tick()` (e 10 ms por volta do `settleAnims()`), e o `captureStep()` espera
  94 tiques por tela. Bateria, toque real e uso normal seguem em relógio real.
- **Para comparar:** `python tools/compara-capturas.py <referência> <nova>`;
  as máscaras (06, 08, 12 e 17) são só de relógio de parede, cada uma com o
  motivo. Referência desta árvore, já olhada: `D:/arquivo-capnografo/referencias/tiros-20261014-relogio-virtual`. Mudança de
  tela de propósito = olhar as acusadas e trocar a referência.
- **Descartado:** pausar os temporizadores do aparelho na captura (tirou as
  faixas de alarme e pôs valor ao vivo na tela 40).
- **Plataforma normal × sem janela:** a captura com janela saiu igual, pixel a pixel, à sem janela (0 telas mudadas fora do relógio de parede).

**14/10, tarde: a verificação refeita.**
- **Capturas:** `D:/arquivo-capnografo/trabalho/tiros-8cec9c6/` tem as cinco
  pastas (pt, en, es, claro, contraste), 41 cada. `HM_BL_LANG=en|es` antes do
  `sim-rodar.ps1 -tiros` escreve na mesma pasta do português: copiar antes.
- **"1 exames":** `STR_EXAM_SHORT_ONE` e `txtExams(n)` em `i18n.c`, usados no
  `calHome.c` e no `calPatients.c`. Casos `runPluralTests()` ("plural: …"),
  com paciente de nome único e os exames apagados no fim. O cartão da tela
  inicial não tem o singular conferido na tela: a bateria nunca chega ali
  com exatamente um exame no arquivo.
- **Toque real:** sete dos oito modos passaram: o padrão (mouse e toques de 10, 80 e 150 ms e duplo, 6 de 6 cada, nenhum clique de mouse duplicando toque), --widgets, --usb e --barra; --nota, --abortar e --arrasto com mouse e dedo iguais em todas as checagens. No --saida as sete checagens do gesto passaram, e as cinco da seta do mouse ficaram inconclusivas: o Windows não via mouse ligado (SM_MOUSEPRESENT = 0) e assim esconde a seta no sistema inteiro; refazer com o mouse ligado. Registros em
  `D:/arquivo-capnografo/referencias/toque-real-*-20261014.txt`.
- **Números:** bateria **1121 ok / 0 falhas**, referência em
  `D:/arquivo-capnografo/referencias/navtest-1121-plural.log`; firmware
  505.708 B, `.bss` 2.474.640 B.

**14/10: grupo 5, quinta leva.**
- **RS-IHM-06:** `runTecladosTests()` lê `button_areas` da matriz de botões
  (`lv_buttonmatrix_private.h`) e aplica a folga de `get_button_from_point()`;
  modos medidos: minúsculas, maiúsculas e símbolos nos dois teclados, e mais
  números e data no do cadastro. Sabotagens em `tools/controles/teclados.py`.
- **Auditoria de temas:** A-07 (`themeInstallLvgl()` com `T_ACCENT_2` de
  secundária), A-09 (estilo iniciado uma vez), A-10 (`themeCol()` confere o
  tema ativo), A-11 (caso pelo seletor, nos três idiomas) e A-13 (comentários
  do `settingsStore.c` e do `lv_conf.h`). Sabotagens em `tools/controles/temas.py`.
  Antes de fechar o A-07 vi que o tema padrão da LVGL também pinta de
  secundária o fundo de botão CHECKED; nenhum botão do aparelho é marcável, e
  as 41 capturas comparadas pixel a pixel (`D:/arquivo-capnografo/trabalho/
  compara_capturas.py`) só mudaram no que depende da hora.
- **Observação, sem mexer:** três capturas mudam de uma rodada para outra sem
  mudança de código: a 29 dá 19 ou 21 kcal, a 09 muda o último ponto da curva e
  a 40 dá CV de 10 ou 11 %, o que troca o arco de verde para âmbar. As
  demonstrações partem de leituras do laço de sensores simulado, que anda pelo
  relógio real. Para comparar capturas entre rodadas, essas três ficam de fora
  até as demonstrações usarem leitura fixa.
- **Números:** bateria **1118 ok / 0 falhas**, referência em
  `D:/arquivo-capnografo/referencias/navtest-1118-grupo5e.log`; firmware
  505.684 B, `.bss` 2.474.640 B. Sabotagens rodadas na plataforma sem janela em 14/10, cujos veredictos bateram com os da normal em 08/10 e 12/10; a bateria (duas vezes) e a captura oficiais rodaram na plataforma normal.

**14/10: grupo 5, quarta leva.** `HM_BL/Makefile` com `WARN = -Wall -Wextra
-Wno-unused-parameter`. Medido numa cópia no D: antes de ligar: `-Wextra` deu 15
avisos na árvore inteira, 8 de parâmetro sem uso (quase todos do LVGL e da HAL);
uma segunda passada com `-Wshadow -Wformat=2 -Wformat-truncation=2
-Wduplicated-cond -Wduplicated-branches -Wlogical-op -Wnull-dereference
-Wdouble-promotion` deu, no código próprio, 16 promoções a `double` (somas de
propósito em `examResults.c` e `calCharts.c`), 4 truncamentos possíveis em
`appFormatClock()` (`snprintf` limitado, o pior caso de quem chama), 2 formatos
não literais (tabela de tradução e de formato de data) e um par de ramos iguais
em `appDefaults.c` (duas macros que hoje valem o mesmo). Nenhum é defeito. O build
real sai com os mesmos 7 avisos e 505.668 B. Os `check-arm*.sh` não existem desde
o `MDCAP_FW`; backlog e relatório corrigidos.

**14/10: grupo 5, terceira leva.**
- **P-12, sem RQ:** `updateSubstrates()` e a célula do RQ em `gui/calorimeter.c`;
  "sem RQ" é `!(rq > 0)`, o que pega também NaN. Casos em
  `runSubstratosTests()` ("P-12: …"), com o backend do R-5; sabotagens em
  `tools/controles/substratos.py`.
- **R-9, MemVertex:** caso em `runFase2R9Tests()`, com o vetor quase cheio posto
  à mão (`MemHead`) e o "O" da fonte do aparelho. A guarda do glifo composto
  segue sem caso.
- **MAG4:** `ESPEC_INTERFACE_MAG4.md` (seção de 14/10) e
  `RASCUNHO-MENSAGEM-MAG4.md`, na raiz do projeto. **Não foi enviado**: é o
  Thiago quem manda.
- **Números:** bateria **1111 ok / 0 falhas**, referência em
  `D:/arquivo-capnografo/referencias/navtest-1111-grupo5c.log`; firmware
  505.668 B, `.bss` 2.474.640 B. Sabotagens rodadas na plataforma sem janela em 14/10, cujos veredictos bateram com os da normal em 08/10 e 12/10; a bateria (duas vezes) e a captura oficiais rodaram na plataforma normal.

**14/10: grupo 5, segunda leva.**
- **P-21, drivers antigos:** saíram `Application/Devices/Spo2`,
  `Application/Devices/EtCO2`, `Application/Drivers/Uart` e
  `Simulador/Devices`; o `app.cpp` não cria mais `Spo2Sensor` nem
  `EtCO2Sensor`. O `Uart.cpp` definia `HAL_UART_ErrorCallback` e
  `HAL_UARTEx_RxEventCallback`, mas nenhuma interrupção chama a
  `HAL_UART_IRQHandler`, e o `mag_uart.c` tem handle e interrupção próprios:
  nada muda no comportamento. O primeiro `git rm` foi barrado pela permissão
  automática; o Thiago aprovou numa pergunta, e a segunda tentativa passou. O `QtLvgl.pro`
  perdeu as cinco linhas e o `INCLUDEPATH` de `Devices`; depois de mexer nele,
  rodar o qmake (o `sim-construir.sh` não roda).
- **RS-IHM-10:** `calLicenses.c` com três blocos no fim; o `LICENSE.md` da
  SparkFun lido em 14/10 está em
  `D:/arquivo-capnografo/referencias/licenca-sparkfun-bq27441-obtida-2026-10-14.md`.
  Casos "RS-IHM-10: …" (4); sabotagens em `tools/controles/licencas.py` (5),
  rodadas na plataforma sem janela em 14/10, cujos veredictos bateram com os da normal em 08/10 e 12/10; a bateria (duas vezes) e a captura oficiais rodaram na plataforma normal.
- **Números:** bateria **1103 ok / 0 falhas**, referência em
  `D:/arquivo-capnografo/referencias/navtest-1103-grupo5b.log`; firmware
  505.428 B (eram 503.548), `.bss` 2.474.640 B.

**Próximo: Fase 3** (R-1 watchdog, R-7 recepção da UART, R-6 Haldane), **só com
a placa no depurador e o MAG na bancada**. Sem bancada, o que resta é decisão
do Thiago sobre os pontos abertos.

**Documentação de auditoria (25/09).** O conjunto IEC 62304 está em
`Documentacao-SW-FW/`, a partir do `00-INDICE.md`. Ele diz, logo no começo, que
o firmware é demonstrador de interface, e lista o que é decisão da empresa. **Todo
commit que muda requisito, arquitetura, SOUP, risco ou verificação atualiza o
documento correspondente**, e a matriz do DOC-SW-08 é gerada do DOC-SW-03.

**Segunda revisão, só da Fase 1 (24/09).** Está na seção "SEGUNDA REVISÃO —
FASE 1", logo abaixo, e na íntegra em
`HM_BL/Docs/REVISAO-FASE1-2026-09-24.md`. **Antes de codificar o resto da
Fase 1, faltam cinco decisões do Thiago**, listadas lá.

**24/09: os cinco itens sem decisão estão corrigidos** (R3-04, R3-05, R4-02,
R4-03 e R8-02). É a primeira mudança de código desde o `3a36955`. Bateria
**932 ok / 0 falhas**, com os 913 de antes conferidos pelo nome; cinco
sabotagens, cada uma derrubando só os casos do próprio item; firmware com
500.172 B. Detalhe na seção "SEGUNDA REVISÃO — FASE 1", em "Corrigidos em
24/09".

**Instalação por terceiros.** O Ricardo ou o Vítor instala no painel, porque o
pai do Thiago não passa lá antes de o equipamento seguir para o aeroporto. A
pasta de envio é `C:/dev/enviar-grupo-v1.0.13/`: o ZIP (cópia com o mesmo SHA-1
do oficial), o passo a passo, a imagem de antes e agora, e `MENSAGEM-GRUPO.txt`,
já com as condições da auditoria externa (seção abaixo). Dentro dela, o ZIP
apareceu renomeado para `MetabolixM1_simulador.zip` logo depois do envio, por
causa desconhecida. O nome certo foi devolvido: conferir antes de citar.

**Auditoria externa independente: GO com condições** (seção "AUDITORIA EXTERNA
DA 1.0.13"). O operador precisa, antes de reiniciar o painel:
- deixar os limites de alarme desligados, sobretudo o **mínimo de FR**, e
  **não** tocar em "Carregar sugeridos". O **máximo de FR** é a exceção: nasce
  ligado em 35 irpm e pode ficar, porque com FR = 0 não toca. A primeira versão
  da mensagem dizia "todos desligados"; foi corrigida em 23/09 (seção da revisão
  do firmware);
- rodar o `instalar` com o mesmo usuário do login automático;
- não tocar em nada no reinício, até o simulador abrir sozinho.

A 1.0.12, a 1.0.11 e a 1.0.10 continuam em `C:/dev/`.

**Também entregue, na madrugada de 22/09:** `C:/dev/MetabolixM1_comparacao_telas.zip`,
SHA-1 `167b0f7b…`, 3.078.924 bytes. Tem sete imagens: cada desenho do William
à esquerda e a tela implementada à direita, 800×480 de cada lado, mais a folha
com as cinco juntas. O ZIP é saída, não fonte: os desenhos estão em
`HM_BL/Docs/desenho-william/` e as telas vêm das capturas do tour.

**Verificação de hoje:**

- bateria **913 ok / 0 falhas**, com 38 telas no tour, também da cópia extraída
  da 1.0.13;
- firmware do U5 compila e liga, com 499.988 B de código;
- toque real nos modos padrão, `--widgets`, `--saida`, `--barra`, `--nota`,
  `--usb` e `--arrasto` (no `--saida`, 1 checagem intermitente: ver a seção da
  1.0.13);
- `tools/auditoria-quiosque.ps1` 24 de 24 na 1.0.13.

Os comandos para reproduzir estão em `RELATORIO_SW_FW.md` §9.

**Decidido pelo Thiago — não reabrir:**

- **Telas do William (01 a 05)**: implementadas em 17 e 21/09.
  - As decisões dos diálogos e da vista larga foram aprovadas em 21/09.
  - A vista larga abre pelo toque no cartão de REE/RQ ou nas pílulas.
  - A nota do evento abre sem teclado, como no desenho.
  - A medida de cada tela contra o desenho está em
    `HM_BL/Docs/desenho-william/LEIA-ME.md`.
- **Curva de RQ**: a paleta violeta/lilás foi aprovada nos três temas. No Alto
  Contraste **fica `#e8d8f8`**, mesmo parecendo quase branco: é o único violeta
  que separa a curva da do EE em daltonismo mantendo a legenda legível.
- **Peso e altura**: a correção foi aprovada. **Limite aceito**: um paciente sem
  nenhum exame gravado não é lembrado depois de reiniciar, porque a lista de
  pacientes sai dos cabeçalhos dos exames.
- **Pacote 1.0.11 com modo quiosque**: liberado.
- **Revisão de 22/09, pedida pelo pai do Thiago** (a seção logo abaixo tem o
  detalhe): a tela inicial com o ar quando não há exame; calibração de 1 s por
  sensor no simulador; escala em 12 px; linha do paciente menor; RQ/EE em cima;
  EE vermelho como no William; o exame de 19–20/09 como dado do simulador.
- **Aprovado pelo Thiago em 22/09, à noite:**
  - a **curva de EE** vermelho/salmão, no estilo do William;
  - **"sinal implausível" só com exame ativo**: sem exame, ler o ar é o
    esperado, e a tela diz "Equipamento pronto";
  - **eixos VO2/VCO2 100–500 e EE 1.000–4.000**;
  - o **simulador abre em Espontâneo**, como o exame de ar ambiente que ele
    reproduz;
  - o **paciente de demonstração**: masculino, 42 anos, 170 cm, 80 kg.

**Backlog da próxima versão de engenharia** (decidido em 22/09: fica como está
na 1.0.13, que está congelada):

- **A faixa âmbar escura, em deuteranopia.** A tinta branca pedida pelo William
  só se lê sobre âmbar escuro, e âmbar escuro fica a ΔE **2,3** do vermelho do
  botão "Apagar exame", logo abaixo (o âmbar claro ficava a 15,8). O que separa
  os dois hoje é texto, ícone e forma. O caminho já medido: voltar só a faixa ao
  âmbar claro com tinta preta, trocando `COL_WARN_DEEP` por `COL_WARN` e a tinta
  por preto no `examList.c` (o cartão de REE não tem esse custo). Separar pela
  claridade pede marrom, que sai do desenho e fica abaixo de 3:1 contra o fundo
  do diálogo.
- **A primeira checagem do `--saida`** falhou uma vez em três rodadas na
  auditoria da 1.0.13 (a seta depois do primeiro movimento do mouse, logo ao
  abrir). Vale medir o tempo até o programa responder ao cursor, antes de mexer
  no teste.
- **Da auditoria externa** (detalhe na seção dela):
  - **o alarme de FR com o exame sem FR:** os limites sugeridos têm FR 8–35
    (`alarms.c:91-93`), e a FR é julgada em qualquer modo, inclusive no
    Espontâneo, que nem mostra FR;
  - **duas cópias do simulador:** o `iniciar_quiosque.bat` confere se já está
    aberto antes dos 8 s de espera, e o exe não tem trava própria;
  - **o texto de alarme passa por baixo do "i" e do sino** na barra de estado
    (desde 17/09);
  - **quatro definições de "exame ativo":** o paciente do simulador e o
    histórico usam "≠ IDLE"; "sinal implausível", "pronto ou gravando"; os
    alarmes fisiológicos, "pronto, gravando ou finalizado". Unificar, e registrar
    a mudança de alarme de 22/09 como mudança de risco (IEC 62304 / ISO 14971).
    A revisão do firmware achou mais: são 12 lugares (A a L). Virou o **R-2**;
  - **o histórico da monitoração não é zerado entre exames no aparelho:**
    `calorimeterRestartHistory()` só é chamado pelo simulador. Virou o **R-3**;
  - **a curva de EE contra o vermelho de alarme em daltonismo:** ΔE ~9,1–9,4, e
    5,0–5,6 contra as barras verdes de marcador em deuteranopia. O LEIA-ME
    exagera ao dizer "distinto inclusive em daltonismo";
  - **teclas do tour ativas no quiosque:** F1–F15 e PageUp/PageDown gravam
    exames de demonstração na pasta real;
  - **o app não reabre se cair** (o assert chama `abort()`) e não se ajusta a
    troca de resolução depois de aberto.

**Decisões pendentes (clínicas ou de produto), em ordem de quem depende delas:**
1. **Substratos**: a conta do aparelho (RQ interpolado) dá ~3,9 pontos a menos de
   carboidrato que a planilha do pai (Frayn + kcal/g), medido no exame antigo. É
   decisão clínica.
2. **Estado estacionário**: pela regra do aparelho (CV ≤ 10% em 5 min), no exame
   antigo nenhuma janela passava (com médias de 1 min, 72 de 106). No de
   19–20/09, **1 das 27** janelas passa, e a melhor fica em 9,8%. É decisão
   clínica sobre a convenção.
3. **VT e RF em zero no modo Ventilador** com o exame de 19–20/09, que não traz
   FR. O simulador abre em Espontâneo, onde esses campos nem aparecem; só vale
   se alguém trocar o modo. Para sumir de vez, o arquivo precisa vir com FR.
4. **Eixo de tempo sob os gráficos**: o desenho tem, a tela não.
5. **O gráfico de energia não arrasta no tempo**: a curva é acumulada, e
   `fillFromFile()` não a reconstrói. As saídas são avisar na tela, reconstruir
   a curva, ou deixar como está.
6. **Tela inicial 1b**: foi para o pacote por decisão do Thiago, mas é um desenho
   de prova sem "aprovado" formal.

**Limites conhecidos:**

- O resumo diário não sobrevive a reinício e não lê exame antigo.
- No MCU, o tema escolhido se perde no reinício (A-02).
- O demo do firmware segue com o gerador antigo, por causa da regra do
  `demo_backends.*`.

**Auditoria de temas:** A-01, A-03 e A-04 estão corrigidos, e os papéis de cor
agora são 20. Em 21/09 entraram `ON_WARN` e `CURVE_RQ`. Em 22/09 entraram
`ACCENT_DEEP`, `WARN_DEEP` e `ON_DEEP`, e o `ON_WARN` saiu; à noite, `CURVE_EE`. Seguem abertos A-02,
A-05, A-06 e os baixos A-07 a A-13. A ordem para retomar está em
`AUDITORIA_TEMAS.md`, na seção "Como retomar".

**Sem hardware para provar, ainda:**

- **O painel da Advantech**: o boot real, o login automático e se a espera de
  ~8 s basta. O passo a passo para o Thiago está em
  `Simulador/pacote/ADVANTECH-PASSO-A-PASSO.txt`, que vai **dentro** da 1.0.12
  (com um trecho para atualizar um painel que já tem a 1.0.11).
- **Pendrive ou HD USB de verdade**: a detecção nunca viu um.
- **A placa com as telas novas**: o firmware compila e liga, mas não foi gravado
  nem visto com elas.

**Antes de testar neste PC:**

- O Thiago pode estar com o simulador aberto. Use uma cópia do executável
  (`QtLvglW.exe`) e `HM_BL_EXAMS` numa pasta de rascunho. Exames e ajustes
  moram em AppData, fora do build (memória "diretório novo não é estado limpo").
- No build de depuração, o `ld` às vezes sai com erro calado e deixa um
  `debug/QtLvgl.exe` zerado. A saída é ligar com outro nome e copiar por cima
  (memória "ligação falha calada").
- Arquivo novo em `App/` ou `App/gui/` precisa entrar no `QtLvgl.pro` e pede um
  qmake de novo. O Makefile do firmware varre as pastas sozinho.
- **O C: é um SSD de 224 GB e estava cheio.** Em 22/09 saíram dele 16 GB de
  sobras de sessões: 41 sandboxes na raiz (`C:\t*`, `C:\aud*`, `C:\sbx*`…),
  compilações velhas, capturas antigas e temporários. Foram **movidas**, não
  apagadas, para `D:\arquivo-capnografo` (HD de 1 TB), que tem um LEIA-ME. Os
  logs das auditorias da 1.0.11 e da 1.0.12 estão lá, no caminho de origem.
  Sandbox de teste vai no scratchpad ou em `D:\`, **nunca na raiz do C:**, e
  sai ao terminar (memória "sandbox não vai na raiz do C:").
- **Para comparações:** `C:\dev\comparacoes` tem as 38 telas da 1.0.12, as sete
  comparações da 1.0.11 e a folha da tinta branca. Os desenhos do William estão
  no repositório, e as propostas do Claude Design em `C:\dev\Capnografo\design-william`.

**Ferramentas de verificação** (todas em `tools/`, com o porquê no cabeçalho;
índice em `tools/LEIA-ME.md`):

| ferramenta | uso |
|---|---|
| `toque-real-windows.py` | toque real nos modos padrão, `--widgets`, `--saida`, `--usb`, `--escala` e `--barra`; e, em dois percursos (mouse e dedo), `--nota`, `--arrasto` e `--abortar` |
| `controle-negativo-toque.py` | uma sabotagem por build para um modo do toque real (`controles/abortar-toque.py`, `nota-toque.py`, `arrasto-toque.py`) |
| `fidelidade-desenho.py` | medida contra os desenhos do William |
| `cor-de-curva.py` | busca e confere cores de curva, com `--prova` |
| `auditoria-quiosque.ps1` | audita os `.bat` a partir do pacote extraído |
| `tinta-sobre-preenchimento.py` | verificação de contraste, com `--prova` |
| `verifica-nul.sh`, `i18n-*.py`, `font-cmap.py` | outras verificações |

---

## 🔎 AUDITORIA DA DOCUMENTAÇÃO — ainda não apta (25/09/2026)

> Pedido do Thiago: um agente Opus **sem o contexto do projeto**, no papel de
> auditor externo de software de dispositivo médico, auditando os 14 documentos
> de `Documentacao-SW-FW/` e a emissão de 24/09 do `RELATORIO_SW_FW.md` (HEAD
> `56ea46c`, código no `c556901`). Ele conferiu cerca de 130 afirmações,
> recompilou o firmware e rodou bateria e captura numa cópia no `D:` (apagada).
> O relatório inteiro está em `Documentacao-SW-FW/AUDITORIA-2026-09-25.md`.

### Veredito

**Não pode ir para um auditor como está.** A documentação é franca sobre os
limites do produto, e a maioria dos fatos conferidos bate com o código. Mas:

1. **BLOQUEADOR (DOC-01):** três bibliotecas de terceiros estão no binário e
   fora da lista de SOUP: `String` (Arduino, **LGPL 2.1**), `BQ24295`
   (**LGPL**) e `BQ27441` (SparkFun, sem licença no arquivo). Nenhuma compila no
   simulador.
2. **ALTO (DOC-03 a DOC-05):** há requisitos marcados como verificados cujo caso
   citado não verifica o que diz:
   - estado estacionário: nenhum caso com CV acima de 10 %;
   - melhores 5 min: só com sinal constante;
   - sinais distintos por prioridade de alarme;
   - trava dos limites que não se cruzam;
   - fuso horário: não existe tela de fuso;
   - VT/VE/RF por modo;
   - visibilidade do alarme em todas as telas;
   - transições da máquina de estados.
3. **ALTO (DOC-06, DOC-07):** o relatório chama de "pronto no alvo" o que nunca
   foi gravado na versão atual. E diz que a bateria cobre a persistência de
   ajustes e limites, que ela não cobre.
4. **ALTO (DOC-08, DOC-09):** falta a cadeia perigo → controle → requisito →
   teste (§5.2.3, §7.3.3). O registro de mudanças com efeito sobre risco é
   descrito como prática, mas não foi seguido em 22/09.

**Médios e baixos:**
- DOC-02: o ThorVG está listado como no binário e não está;
- DOC-10: dois builds (Makefile e CubeIDE) sem prova de equivalência, e o
  parágrafo do `NEMA=0` errado;
- DOC-11: faltam arestas nos diagramas;
- DOC-12: a medida de 247 µs foi feita com a tela parada e antes das telas de
  setembro;
- DOC-13: afirmações velhas no relatório;
- DOC-14: origem contraditória de requisitos;
- DOC-15: casos da matriz citados errado;
- DOC-16: a "espera de 40 s" aparece como controle, mas o exame não bloqueia;
- DOC-17: registro de tendência fora do repositório;
- DOC-18: pontos pequenos.

### Conferido aqui, à parte (25/09)

- DOC-01: os três estão no ELF, com 12, 4 e 14 símbolos; as licenças foram
  lidas nos cabeçalhos.
- DOC-02: `LV_USE_THORVG_INTERNAL 0` e `LV_USE_SVG 0`; nenhum símbolo `tvg`.
- DOC-05: `appSetUtcOffsetMin` só é chamada pelos testes.
- DOC-10: `Makefile:291-293` aborta com `NEMA=0` desde o `9a577fc` (02/09).
- DOC-16: `examFlow.c:179` faz `(void)magIniciaExame();`.

**Erro meu que a auditoria pegou:** o parágrafo do `NEMA=0` saiu da linha do
índice de uma nota de memória velha, sem que eu abrisse o Makefile. A nota foi
corrigida.

### Aplicado em 25/09 (frentes 1 e 2, autorizadas pelo Thiago)

**Decisões do Thiago (frente 3) registradas:**
- **Build oficial:** o do STM32CubeIDE (`.cproject`) para o STM32U5G9; a versão
  clínica final com `DEMO=0`; o binário Qt é ferramenta de verificação. Achado
  no caminho: o `.cproject` tem **uma configuração só, "Debug", com
  `HM_BL_DEMO=1`** — a de produção não existe ainda, e com `DEMO=0` o firmware
  não tem sensor nem armazenamento.
- **LGPL:** registrada como risco de conformidade legal de SOUP, com plano de
  isolamento ou troca por alternativa permissiva em ciclos futuros. Nota técnica
  registrada junto: sem sistema operacional não há ligação dinâmica; o caminho da
  LGPL 2.1 §6 para ligação estática é entregar os objetos para religar. A tela de
  Licenças também não cita essas bibliotecas.

**Frente 1 (documentos):**
- DOC-SW-06 reescrito: as três bibliotecas que faltavam (com os símbolos contados
  no ELF), o software legado da MDI (`Uart`, `Rtc`, `EtCO2`, `Spo2`, `fifo`),
  ThorVG e Octo-SPI fora do binário, versões da NemaGFX e do CMSIS.
- DOC-SW-03: 68 requisitos (entraram RS-PLT-07, aviso de demonstração, e
  RS-PLT-08, memória protegida); situações rebaixadas onde o caso não verificava;
  origem única; "além do escopo" marcado; fuso tirado do RS-IHM-09; seção 9 com
  os requisitos que são controle de risco.
- DOC-SW-07: colunas de item de software e de requisito; controle dos 40 s
  descrito como é; registro de mudanças vigente desde 25/09 e as anteriores
  reconstituídas do relatório §5.
- DOC-SW-04: build oficial; diagramas com as ligações que faltavam (tela →
  alarme, alarme → arquivo, relógio pela tela), as transições da demonstração e
  a nota de que quem guarda as transições é a navegação; arranque com os backends
  de demonstração.
- DOC-SW-08: justificativa do simulador como ambiente de teste; cadeia perigo →
  requisito → verificação. As tabelas geradas saem de
  `tools/gera-rastreabilidade.py`, com `--confere`.
- DOC-SW-09: build oficial e o parágrafo do `NEMA=0` corrigidos. DOC-SW-10:
  registro de tendência trazido para o repositório. DOC-SW-01, 05, 11 e o índice
  alinhados.
- RELATORIO (emissão de 25/09): coluna do alvo sem "pronto" para o que não foi
  gravado; persistência; 247 µs com as condições; SOUP igual ao DOC-SW-06, com o
  risco da LGPL; afirmações velhas (0xE2, peso e altura, `SAMPLE_INTERVAL_MS`,
  `mdcap.`, contagens, "congelado").
- `ESTADO`: os itens de processo P-1 a P-4 viraram PR-1 a PR-4, porque colidiam
  com os perigos P-01 a P-22.

**Frente 2 (casos):** 34 casos novos em `runAuditoriaTests()`, no fim da bateria:
transições do exame uma a uma (RS-FLX-01), limiar do estado estacionário dos dois
lados e as duas grandezas (RS-MED-04), trecho estável entre dois instáveis
(RS-MED-08), pisca e rajada por prioridade (RS-ALM-01), trava dos limites pelo
botão (RS-ALM-04) e campos por modo (RS-FLX-09). Dois acessores de teste novos:
`calAlarmsStepButton` e `calorimeterSecondaryCell/Label`. Bateria **966 ok / 0
falhas**, com os 932 anteriores conferidos pelo nome. **Oito sabotagens**, uma
por build, cada uma derrubando os casos do próprio requisito (a do cadastro
derrubou também cinco casos antigos que dependem da mesma transição). Firmware
500.180 B (+8), `.bss` +96 B (os ponteiros dos botões de passo).

**Ficam:** as lacunas de processo da norma (aprovação de documentos, quem executou
cada teste, plano de integração, unidades de software), a avaliação do software
legado e das anomalias dos SOUP, a análise da LGPL, criar a configuração de
produção no CubeIDE e provar a equivalência com o Makefile.

### Plano proposto (aprovado; frente 3 decidida em 25/09)

1. **Só documento:**
   - SOUP completa e sem o ThorVG;
   - o parágrafo do `NEMA=0`;
   - os diagramas;
   - o que o relatório diz do alvo e da persistência;
   - a cadeia perigo → requisito;
   - reconstituir o registro do §7.4;
   - varrer o relatório contra o código;
   - origem única por requisito;
   - corrigir as citações da matriz.
2. **Rebaixar para parcial** os requisitos cujo caso não verifica. Depois,
   escrever os casos que faltam, com controle negativo.
3. **Decisões da empresa:**
   - as duas bibliotecas LGPL ligadas estaticamente: avaliação jurídica, ou
     tirá-las do build;
   - qual build é o oficial;
   - as lacunas de processo: aprovação de documentos, quem executou cada teste,
     plano de integração, unidades de software.

---

## 🔬 SEGUNDA REVISÃO — FASE 1: confirma, refuta e acha três novos (24/09/2026)

> Pedido do Thiago em 23/09 à noite: um agente Opus **sem o contexto da
> sessão**, com um prompt de revisão adversarial escrito por ele. O foco é só a
> Fase 1 (R-2, R-3, R-4, R-8). A regra do prompt: tratar a primeira revisão como
> hipótese e confrontá-la com o código do `3a36955`. Terminou em 24/09.
>
> **Como verificou:**
> - leu o código e compilou firmware e simulador numa cópia em `D:\` (apagada);
> - no firmware, conferiu no ELF com `nm` e `objdump`;
> - no simulador, rodou uma **sonda** que percorre o fluxo real (cadastro,
>   calibração, toques nos botões de verdade, sensor com valores constantes) e
>   lê o arquivo gravado.
>
> A sonda e os registros estão em
> `D:\arquivo-capnografo\auditoria-fase1-2026-09-24\`, e o relatório inteiro em
> `HM_BL/Docs/REVISAO-FASE1-2026-09-24.md`. Nenhum arquivo do repositório foi
> alterado por ele.
>
> **A bateria passa 913 ok / 0 falhas no `3a36955` com todos os defeitos
> abaixo presentes**: nenhum caso passa por `examFlowStartSetup()`, e o caso de
> estado estacionário aceita a janela já cheia.

### O que mudou em relação à primeira revisão

- **Refutado como defeito:** não haver alarme fisiológico em SETUP e CALIBRATING
  é **decisão escrita** em `alarms.c:248-254`: nessas fases o analisador lê ar
  ou gás de referência. Mas a premissa (o que o MAG manda nessas fases) não tem
  evidência, e o simulador a contradiz, porque entrega dado de paciente ali
  (`sim_stubs.cpp:166-169`). Fica para a análise de risco.
- **Corrigido:** em FINISHED com o paciente desconectado, com os limites de
  fábrica o efeito é **silêncio**, e não alarme falso. O "VO2 abaixo" só aparece
  com os sugeridos ligados.
- **A unificação do R-2 (`examFlowContext()`) muda alarme e não resolve o
  R-3.** A correção mínima do R-3 não depende da decisão do R-2. A ordem
  continua com o Thiago.
- **R-4, a nota das esperas da bateria:** elas **não** devem chamar o relógio
  (ver a correção na seção da primeira revisão). O relógio recebe `nowMs` como
  parâmetro.
- **R-8, o toque longo proposto antes:**
  - `LONG_PRESSED` dispara com o dedo encostado, aos 400 ms, e navegar ali
    contraria a regra de agir ao soltar;
  - o soltar ainda gera `CLICKED` no botão já escondido, então a ação pode
    rodar duas vezes;
  - se a escolha for toque longo: armar no `LONG_PRESSED`, dar retorno na tela
    e agir no soltar.
- **Os "12 lugares" de exame ativo:** existem, mas **só duas divergências mudam
  comportamento**: A contra C em FINISHED (o R2-01), e B em SETUP/CALIBRATING,
  que é problema do R-3.

### Os achados

"Decisão?" diz se a correção espera uma decisão do Thiago.

| id | o que acontece | status | gravidade | decisão? |
|---|---|---|---|---|
| **R3-01** | A flag "Estável" das primeiras amostras do exame novo sai da janela de 5 min do exame **anterior** e vai para o CSV e para o % estável do dia. Sonda: paciente C, amostra 0, `estavel=1`; o controle negativo (primeiro exame depois de ligar) saiu `estavel=0` | confirmado [SIMULADOR]; ausente do ELF | **alto** | sim (3) |
| **R3-04** (novo) | O painel Info mostra "Medido" e "% estável" de **outro exame**, inclusive de um que o abortar acabou de apagar, com o nome do paciente atual. O resumo diário só zera em `examFlow.c:180` | confirmado [SIMULADOR] | **alto** | não; **corrigido em 24/09** |
| **R4-01** | O tempo do exame é o número de voltas × 500 ms. O `lv_timer` joga fora o atraso (`lv_timer.c:348`). Medido: de 81 % a 100 % do tempo real, conforme o período da volta. Com os ~30 fps da placa, entre 0 e ~6 % a menos [INFERÊNCIA]. A energia em kcal é subestimada na mesma proporção | confirmado [SIMULADOR] | **alto** | parcial (4) |
| **R8-01** | Um toque, curto **ou longo**, apaga a gravação, e a tela inicial não avisa. O mesmo botão é a "casa" fora da gravação. Não há disparo duplo nem corrida. Contraste: apagar exame **salvo** pede confirmação (`examList.c:89-107`) | confirmado [SIMULADOR] [COMPILAÇÃO] | **alto** | sim (5) |
| R2-01 | Em FINISHED, o alarme fisiológico vale e o técnico de plausibilidade não | confirmado [SIMULADOR] | médio | sim (1) |
| R3-02 | Marcador fantasma na tendência, também depois de abortar (`trendMarkSeen`, `markerCount` só zera em `StartRecording`) | confirmado [SIMULADOR] | médio | sai com o R3-01 |
| R3-03 | Curvas, FiO2 e faixas "não vale" do exame anterior no gráfico do seguinte | confirmado no código | médio | sai com o R3-01 |
| R3-05 | O cronômetro da tela não é o tempo do exame: marcava `06:55` e `14:54` com 10 s de exame | confirmado [SIMULADOR] | médio | não; **corrigido em 24/09** |
| R4-02 | Cada entrada na tela roda a tarefa inteira: 40 idas e voltas ao gráfico somaram 20 s e 2 amostras sem o tempo passar. Tem sinal oposto ao R4-01, então um esconde o outro | confirmado [SIMULADOR] [COMPILAÇÃO] | médio | não; **corrigido em 24/09** |
| R2-02 | A FR é julgada no modo Espontâneo, que não mostra FR (condicional: só com o mínimo ligado) | provável | baixo | sim (2) |
| R4-03 | Energia em float32: de −1,3 % a +0,7 % em 10 dias, reproduzido. É o menor erro da cadeia de tempo; double sem dt real não resolve o R4-01 | confirmado | baixo | não; **corrigido em 24/09** |
| R4-04 (novo) | `elapsedMs` em `uint32` volta a zero com 49,7 dias, e `t_s` anda para trás | hipótese | baixo | duração máxima (4) |
| R8-02 (novo) | **Só no simulador:** F6, F14 e PageUp/PageDown apagam o exame em gravação; F4 e F5 deixam o arquivo aberto fora de RECORDING, e o próximo exame é recusado até reiniciar. A mensagem do grupo da 1.0.13 já pede para não usar essas teclas | provável | baixo | não; **corrigido em 24/09** |

### Decisões que ficam com o Thiago

1. **R2-01:** em FINISHED, a plausibilidade passa a valer (o "Sinal comprometido"
   volta depois de finalizar) ou os fisiológicos saem?
2. **R2-02:** a FR vale no modo Espontâneo? Depende do que o MAG mede nesse
   modo, e isso não tem evidência.
3. **R3-01:** o tempo em READY, antes de gravar, conta para o "Estável"? Isso
   decide onde zerar o histórico: ao começar a gravar (depois de
   `markerCount = 0`, porque `calorimeterResetTrends` lê o contador) ou no fim
   da calibração.
4. **R-4:** o que gravar quando o dt passa do intervalo de amostra (formato de
   dados), e a duração máxima de um exame (define se o acumulador vai a
   `uint64`).
5. **R8-01:** o gesto (confirmação como a do `examList`, segurar o botão, ou
   separar a casa do descartar) e a retenção (apagar, ou guardar como
   "interrompido"). Guardar exige formato v3: `readHeader` recusa versão mais
   nova (`examStore.c:235`), então o firmware atual não leria esses exames.

**Sem decisão, só código:** R3-04 (`examDailyReset` em `examFlowAbort`
quando gravava e em `examFlowStartSetup`), R3-05 (o cronômetro passa a usar
`examFlowElapsedSec()`), R4-02, R4-03 e R8-02 (recusar os atalhos gravando).
R3-02 e R3-03 saem com o R3-01.

### Corrigidos em 24/09: os cinco itens sem decisão

Pedido do Thiago: "comece pelos itens que não dependem de decisão". O que
mudou no código:

| item | o que mudou | onde |
|---|---|---|
| R3-04 | `forgetPreviousExam()` zera o resumo diário e a contagem de marcadores em `examFlowStartSetup()` e em `examFlowAbort()` **quando gravava**. Fora da gravação o exame, se houve, está salvo, e o próximo só começa pelo `StartSetup` | `examFlow.c` |
| R3-05 | O cabeçalho mostra `examFlowElapsedSec()`. O contador `hmbl.monitor.elapsedSec` saiu do `app.h`. O formato (mm:ss, h:mm:ss, "Nd h:mm") virou `calorimeterFormatElapsed()` | `calorimeter.c/.h`, `app.h` |
| R4-02 | A tarefa virou `calorimeterStep(avanca)`. O timer chama com `true`; a entrada na tela, com `false`, que só redesenha: não anda o exame, a janela de 5 min, a tendência, a energia nem o prazo da mensagem do marcador | `calorimeter.c` |
| R4-03 | `energyKcal` em double. A leitura pública continua float | `calorimeter.c` |
| R8-02 | As teclas do tour passaram para `LvglSimulator::tourKey()`, que recusa (e consome a tecla) com exame gravando. A janela só chama essa função. *Desde 08/10 a recusa mora em `tourOpen()`, que `tourKey()` chama* | `lvglsimulator.cpp/.h`, `mainwindow.cpp/.h` (só simulador) |

**Verificação:**
- **Bateria: 932 ok / 0 falhas.** São os 913 de antes, **conferidos pelo
  nome** contra o registro da revisão, mais 19 casos novos (5 do R3-04, 3 do
  R3-05, 4 do R4-02, 2 do R4-03 e 5 do R8-02). O caso antigo do cronômetro
  passou a cobrar as fronteiras pela função de formato.
- **Controle negativo, uma sabotagem por build:** cada uma derrubou só os casos
  do próprio item.

  | sabotagem | falhas |
  |---|---|
  | `forgetPreviousExam()` vazia | 4 do R3-04 |
  | cabeçalho com contador próprio da tela | 3 do R3-05 |
  | entrada na tela com `calorimeterStep(true)` | 3 do R4-02 |
  | soma da energia em float32 | 1 do R4-03 (em double o erro medido foi de 2e-6 %) |
  | sem a guarda do tour | 2 do R8-02 |

  Os três fontes voltaram com o SHA-1 idêntico e a bateria rodou de novo
  verde.
- **Firmware** (make do CubeIDE, `DEMO=1`): compila, com **500.172 B** de
  código (+184 B) e o `.bss` igual. Nenhum warning novo. As rotinas de double
  já estavam no binário. [COMPILAÇÃO]; nada foi gravado na placa.

**O que apareceu no caminho:**
- **A energia só zerava se a tarefa visse um estado fora da gravação entre duas
  gravações**, e quem via era, muitas vezes, a entrada na tela. Com o R4-02, o
  caso "gravação nova zera a energia acumulada" falhou: finalizar, voltar e
  gravar de novo sem tique no meio levava o total do exame anterior. A
  detecção da gravação nova passou a rodar também na entrada da tela; só a
  soma espera o tique. A fragilidade de fundo continua, igual a antes: duas
  gravações sem nenhuma chamada da tarefa no meio. No aparelho isso pede dois
  toques em menos de 500 ms. Zerar em `examFlowStartRecording()` resolveria de
  vez, e fica junto do R-3.
- **Um caso antigo deixou de rodar calado.** Os 50 mil tiques do teste do R4-03
  enchiam a janela de 5 min, que não zera (R3-01), antes do caso de estado
  estacionário. O "um passo antes da janela cheia" é condicional e sumiu: o
  total deu 931 em vez de 932, sem nenhuma falha. Visto comparando a lista de
  nomes com a de antes. Os casos novos foram para o fim da bateria
  (`runFase1Tests()`).
- **O marcador fantasma (R3-02) mudou de lugar, não de número.** Com a
  contagem de marcadores zerada no `StartSetup`, a barra fantasma aparece no
  primeiro passo da tendência depois do cadastro, e não no começo da gravação.
  Continua uma barra só, e sai com o R3-01.
- **Depois de "Retomar" um exame finalizado**, o cabeçalho mostra a duração
  final congelada até gravar de novo. Cosmético, como a revisão previu.

### O que ele propõe para o R-4

- **O mínimo:** usar dt real, de fonte monotônica. Dá para fazer até dentro do
  `calorimeterTask` (`lv_tick_elaps`). Levar o relógio para o laço principal,
  como decidido, é mais que o mínimo: justifica-se por testabilidade e por
  separar o registro da tela.
- **Onde fica a função:**
  - no firmware, `examClockService(HAL_GetTick())` depois de
    `demoPumpSensors`/`magTick` e antes do `lv_timer_handler` (`main.c:426`);
  - no simulador, `examClockService(lv_tick_get())` logo antes de
    `lvglsimulator.cpp:7346`;
  - ela chama `examFlowTick(dt)` e uma `calorimeterModelStep(dt)` nova, com a
    parte de modelo do `calorimeterTask` (janela, plausibilidade, energia,
    séries). A tela só desenha.
- **A conta:** dt por subtração sem sinal atravessa o estouro do tique. O
  acumulador do exame é que não pode ser `uint32` (R4-04). A janela de 5 min
  precisa do próprio acumulador, para continuar recebendo uma leitura a cada
  500 ms de tempo real. Um buraco maior que o intervalo é decisão de formato.
- **Testes, com relógio sintético:**
  - 1.200 chamadas de +500 ms dão 600 s e 60 amostras;
  - passos alternados de 480 e 520 ms dão o mesmo;
  - 40 × `loadCalorimeterScreen()` não mudam nada;
  - `now = 0xFFFFF000` atravessa o estouro;
  - duas chamadas com o mesmo `now` não mudam nada;
  - integração: o laço lento da sonda, com tolerância de 1 %.

### Testes propostos, e onde estender a bateria

- **R3-01:** o bloco de estado estacionário (`lvglsimulator.cpp:4986-5005`).
  Gravar até a janela ficar estável, abortar ou finalizar, passar por
  `StartSetup` → `SetupDone` → `CalibrationPassed`, gravar e exigir a amostra 0
  **sem** `EXAM_FLAG_STEADY`. Tornar incondicional a checagem de `:4993`.
- **R3-02:** "barra do marcador na tendência" (`:3910-3927`). Finalizar,
  começar novo exame, rodar 21 tiques, e exigir o último ponto em 0.
- **R3-04:** gravar e abortar; levar o seguinte até READY; tocar em Info; exigir
  o ramo "ao vivo" (`STR_INFO_VARIATION`).
- **R3-05:** o caso do cronômetro (`:4213-4267`). Hoje ele escreve o valor à
  mão; passa a exigir `"00:10"` depois de 20 tiques de um exame novo.
- **R8-01:** perto de `:5266-5275`. Gravar 20 tiques, tocar em
  `calorimeterHomeButton()` e exigir o comportamento decidido. Hoje a contagem
  cai 1 e o arquivo some.
- **R4-02:** 40 × (toque no gráfico + `guiBack()`), sem mudar
  `examFlowElapsedSec()` nem `examStoreSampleCount()`.

### Conferido aqui, à parte do revisor

Lido no código em 24/09:
- `examDailyReset` só é chamado em `examFlow.c:180` (R3-04);
- `loadCalorimeterScreen` termina em `calorimeterTask(NULL)`
  (`calorimeter.c:2936`) (R4-02);
- o LVGL emite `LV_EVENT_CLICKED` mesmo depois de toque longo
  (`lv_indev.c:1531`); só o `SHORT_CLICKED` depende de não ter sido longo
  (R8-01);
- a exclusão de SETUP e CALIBRATING está escrita em `alarms.c:248-254`;
- o repositório ficou limpo e a pasta do `D:\` foi apagada.

---

## 🔬 REVISÃO INDEPENDENTE DO FIRMWARE — só demonstrador de interface (23/09/2026)

> Pedido do Thiago: um agente Opus **sem o contexto da sessão**, com o prompt
> de revisão de firmware dele (máquina de estados e limpeza, Haldane/STPD e
> divisão por zero, UART4, ISRs, heap, `volatile`, watchdog). Revisou o
> `3a36955`. Compilou uma cópia em `D:\auditoria-fw-20260923` (apagada ao
> terminar; os mesmos 499.988 B), rodou `-fstack-usage` e conferiu a ISR com
> `nm`/`objdump`. Não gravou nada na placa nem mexeu na árvore.
>
> **O relatório inteiro**, com o código proposto, está em
> `HM_BL/Docs/REVISAO-FIRMWARE-2026-09-23.md`. Esta seção é o backlog.

### Veredito

- **Apto a continuar em bancada**, como demonstrador de interface e para
  exercitar o envio dos comandos ao MAG, sem paciente.
- **Não apto a medir ninguém.** Nenhum número da tela é medida.
- Para a bancada:
  - deixar claro a quem olha que os dados são sintéticos;
  - vigiar os LEDs e o `g_falta` por SWD, porque o travamento é mudo;
  - não concluir nada da recepção do MAG sem a CN2 aberta, porque sem ela o
    anel guarda só os primeiros 1.023 bytes.

### Decidido pelo Thiago em 23/09 — não reabrir

- **O código do firmware fica congelado no `3a36955`.** Em 23/09 entra só
  documentação.
- **O R-1 (watchdog) não começa agora.** Sem a placa ligada ao depurador, um
  IWDG que estoure durante o desenho do LVGL e da NemaGFX vira boot loop, e o
  bring-up do Ricardo na bancada fica mais difícil.
- **Ordem de ataque**, quando for mexer. As fases foram fechadas em 23/09, à
  noite: R-4, R-9 e R-6 ganharam lugar, e o R-8 entrou na Fase 1.
  1. **Fase 1: ciclo de vida e operação do exame.**
     - **R-2:** um contexto de exame só;
     - **R-3:** o histórico zerado a cada exame;
     - **R-4:** o relógio do exame sai da tela e vai para o laço principal;
     - **R-8:** abortar pede toque longo e não apaga a gravação (usabilidade
       clínica e perda de dados).

     R-2, R-3 e R-8 são lógica de aplicação, testável por asserção na
     bateria. O R-4 é o único da fase que mexe no laço principal. **Decidido
     pelo Thiago:** o relógio vira uma função compartilhada (por exemplo,
     `examTimerTick()`), chamada pelos dois laços, porque o simulador não
     compila o `main.c`. Assim o exame continua andando no simulador, e a
     bateria exercita o R-4. Onde ficam os laços:
     - no firmware, no `main.c`, ao lado do `magTick`;
     - no simulador, em `lvglsimulator.cpp:7346`
       (`next_ms = lv_timer_handler()`), e não no `main.cpp`;
     - a bateria tem **esperas próprias** que chamam `lv_timer_handler()`
       direto: `settleAnims` (`:706`) e as de `:2438`, `:2967`, `:2977` e
       `:3055`. **Corrigido em 24/09 pela segunda revisão:** a bateria roda,
       sim, dentro de uma volta do laço (`lvglsimulator.cpp:7368-7375`), mas
       as esperas **não** devem chamar o relógio. Nesta seção eu tinha escrito
       o contrário. A função recebe a hora como parâmetro
       (`examClockService(nowMs)`), e os casos da bateria avançam um relógio
       sintético (`t += 500`). Assim o número de amostras não depende da
       máquina. Detalhe na seção "SEGUNDA REVISÃO — FASE 1".
  2. **Fase 2: integridade numérica e robustez de memória.**
     - **R-5:** proteções numéricas (RQ com VO2 perto de zero) e o sentinela
       de CV;
     - **R-9:** o alocador do `stb`.
  3. **Fase 3: bancada física, com a placa e o MAG.** Só com a bancada ativa.
     - **R-1:** watchdog;
     - **R-7:** recepção da UART;
     - **R-6:** conferência de Haldane, que depende também do contrato do MAG4
       dizer em que condição vem o gás.
  4. **`demo_backends.*` e `mag_uart.c`:** protegidos até autorização expressa,
     alinhada com a equipe. *(Encerrado em 13/11/2026: não há mais arquivos
     protegidos, DOC-SW-09 regra 4; o R-7 continua só com a bancada. Nota de 14/11.)* O R-7 mexe em `mag_uart.c`. O achado de dados
     sintéticos sem aviso, na tabela N-3, mexe em `demo_backends.*`.

**Atenção para quem pegar o R-2:** ele muda o comportamento de alarme, então
entra como mudança de risco (IEC 62304 §7.4, ISO 14971), junto com a regra de
plausibilidade de 22/09. E o próximo pacote do simulador herda a mudança: a
1.0.13 congelada mostra o comportamento de hoje.

### Conferido aqui, à parte do revisor

Lido no código do `3a36955`:
- **Watchdog:** o módulo está ligado em `stm32u5xx_hal_conf.h:63`, mas nenhum
  arquivo de `Core/` ou `Application/` chama o IWDG.
- **Demonstração por padrão:** `DEMO ?= 1` em `HM_BL/Makefile:230`.
- **`calorimeterRestartHistory()`:** o único chamador é
  `Simulador/exames_usb.cpp:423`.
- **Abortar:** `abortEvent` (`calorimeter.c:1365-1371`) chama
  `examFlowAbort()`, que chama `examStoreAbort()` se o exame está gravando
  (`examFlow.c:251`).
- **Máximo de FR ligado de fábrica em 35.**
  - O laço de `resetSettings()` trata como calorimetria só o que vem depois de
    PR no enum (`appDefaults.c:22`). EtCO2, SpO2, FR e PR saem com o máximo
    ligado (`DEFAULT_MAX_ENABLE true`, `app.h:183`).
  - A última linha, `alarmsApplySuggestions(false)`, troca o valor para o
    sugerido (FR 8–35) sem mexer no interruptor.
  - Das quatro, só a FR aparece na tela de limites e no motor de alarmes.
  - Com FR = 0 o máximo não toca. **O que estava errado era o texto:** a
    mensagem do grupo dizia "todos desligados".
  - Visto no código, não na tela: a captura 13 não rola até a linha da FR, e
    nenhum caso da bateria olha a FR de fábrica.
- **Um erro meu no mesmo dia:** eu "corrigi" a mensagem para **60** antes de ler
  `resetSettings()` até o fim. Tinha lido só o laço e o `normalize()` da tela,
  que apara 120 para 60. O revisor tinha escrito 35, e estava certo. A mensagem
  ficou em 35.

### Premissas do prompt que não valem

| premissa | o que o código diz |
|---|---|
| O MAG4 "fala" pela UART4 | Só **transmite** `C1`/`CB`/`CF`. O que chega vai para um anel e para a USB, e ninguém interpreta |
| Haldane, STPD e BTPS no firmware | **Não há.** O firmware só aplica Weir abreviado e `RQ = VCO2/VO2` (`sensors.c:60-72`). O resto é do MAG, e o contrato não diz em que condição o gás vem |
| Existe watchdog | **Não.** O módulo da HAL está ligado e ninguém usa |
| Dois modos de operação | **Só na apresentação.** Não mudam conta, alarme nem o que vai ao MAG |
| Calibração em `testFlow.c` | **Cenografia também no aparelho.** Sempre aprova; `calibration.c` é uma tabela de fatores que nenhuma conta lê |
| Pilha de 8 KB | **Só uma reserva conferida no link** (`.ld:27`). Livres de verdade, ~598 KiB, sem `MSPLIM` e sem MPU |
| Precisa de DMA com IDLE na UART | **Não.** Interrupção por byte custa ~0,5 µs (0,6 % da CPU a 115200 cheio); margem > 100× |
| `printf` em ISR, LVGL fora do laço | **Não há** nenhum dos dois |

### Backlog de firmware, por categoria

Os números de linha valem para o `3a36955`. "INFERÊNCIA" é raciocínio do
revisor ainda não medido; o resto ele leu, compilou ou mediu.

#### Normativo: alarme e risco (IEC 60601-1-8, ISO 14971, IEC 62366-1)

| id | achado | onde | resposta |
|---|---|---|---|
| N-1 | **"Exame ativo" é decidido em 12 lugares (A a L), com critérios diferentes.** Em SETUP e CALIBRATING **nenhum** alarme fisiológico é avaliado, nem o de FiO2, que é de prioridade alta. **A segunda revisão (24/09) refutou esta parte como defeito:** é decisão escrita em `alarms.c:248-254`, porque nessas fases o analisador lê ar ou gás de referência; a premissa sobre o MAG fica para a análise de risco. Em FINISHED os fisiológicos valem, mas o "sinal implausível" não: paciente desconectado depois de "Finalizar" dá VO2, REE e RQ baixos com "Teste finalizado" em verde, um alarme falso sem contexto. A FR é julgada em qualquer modo. O máximo de FR nasce ligado pela ordem do enum | `alarms.c:45`, `:266-276`; `calorimeter.c:2364`, `:2386-2388`; `appDefaults.c:22`; tabela completa no relatório, §1 | **R-2** (Fase 1) |
| N-2 | **O histórico não zera entre exames no aparelho.** As curvas do paciente anterior ficam até 10 min no exame seguinte. A janela de 5 min, já cheia, dá a flag ESTÁVEL, que vai para o CSV, às primeiras amostras do exame novo (`examFlow.c:352`). Aparece um marcador fantasma, porque `markerCount` volta a 0 e `trendMarkSeen` guarda o número antigo. `hmbl.monitor.elapsedSec`, o cronômetro da tela, nunca zera | `calorimeter.c:2364-2371`, `:2509-2536`, `:2529-2532`, `:2540`, `:2695`; `examFlow.c:194` | **R-3** (Fase 1) |
| N-3 | **O dado da tela é sintético e nada avisa.** O build padrão é o de demonstração. A calibração sempre aprova e grava "aprovada". "MAG pronto" é só um relógio de 40 s. As recusas do MAG são descartadas: com recusa, a tela diz "Coletando" do mesmo jeito. `examFlowFinish` encerra o MAG antes de confirmar a gravação. `examFlowStartSetup` descarta a gravação sem encerrar o MAG | `Makefile:230`; `demo_backends.c:70-94`; `testFlow.c:994-1003`, `:1154-1159`; `mag.c:46-48`, `:120-134`; `examFlow.c:91`, `:159`, `:249`, `:262` | sem R; pede o parser do MAG e mexe em `demo_backends.*` (**protegido**) |
| N-4 | **Um toque só**, no botão de 36×30 px da barra, **apaga o exame em gravação**, sem confirmação. Numa internação de dias, é perda do exame por erro de uso | `calorimeter.c:1365-1371`, `:2011`; `examStore.c:223-229` | **R-8** (Fase 1) |
| N-5 | **O alarme é só visual no firmware:** não há backend de áudio (`audioSetBackend` fora do ELF). O relógio de silêncio de 2 min usa dt fixo. Não há histerese nem retenção, com risco de alarme que liga e desliga. Com o enlace caído, os alarmes são avaliados sobre valores congelados | `app.cpp:65`; `alarms.c:345-361` | sem R |
| N-6 | **`ALARM_TECH_CALIB_EXPIRED` nunca dispara:** `calFactorsMarkDone` só roda ao carregar do armazenamento, e `lastEpoch` fica sempre 0 | `calStore.c:188`; `alarms.c:316` | sem R |
| N-7 | **Enlace caído pode não ser detectado.** O tempo sem quadro só conta se `sensorsTick` rodar periodicamente, e o `demo_backends.c` diz que no produto ela seria chamada "pela chegada de quadro". Sensor vivo e congelado (sequencial repetido) não é detectado, embora o `sensors.h` prometa. INFERÊNCIA sobre a intenção | `sensors.c:117`; `demo_backends.c:328` | sem R |

#### Normativo: processo (IEC 62304)

IDs PR-1 a PR-4 desde 25/09/2026. Eram P-1 a P-4 e colidiam com os perigos
P-01 a P-22 do `Documentacao-SW-FW/07-RISCO-DE-SOFTWARE.md`.

| id | achado | resposta |
|---|---|---|
| PR-1 | **SOUP.** A NemaGFX já está na tabela do `RELATORIO_SW_FW.md` §8.2 como binário fechado. O `stb_truetype` está lá, mas **não como modificado**: o `gl_true_type.c` é derivado dele e tem o defeito do R-9 | marcar como modificado (feito no relatório em 23/09) |
| PR-2 | Compila só com `-Wall`, sem `-Wextra`, `-Wconversion` nem análise estática | sem R |
| PR-3 | **O que `QT_SIM` muda e a bateria não vê:** o assert **aborta** no simulador e **trava** no aparelho; a calibração leva 500 ms no simulador e 6.667 ms por passo no aparelho; o modo inicial é Espontâneo no simulador e Ventilador no aparelho (`calorimeter.c:2054-2058`) | listar no plano de verificação |
| PR-4 | A regra de plausibilidade de 22/09 ("sinal implausível" só com exame ativo) ainda não foi registrada como mudança de risco. Vinha da auditoria externa | registrar junto com o R-2 |

#### Arquitetura e robustez

| id | achado | onde | resposta |
|---|---|---|---|
| A-1 | **Sem watchdog, e toda falha termina em laço infinito** com a última imagem na tela, números e faixa de alarme incluídos. O LTDC continua varrendo, então nada mostra que travou. São cinco caminhos: `Error_Handler`, `FaltaFatal`, `LV_ASSERT_HANDLER while(1)`, o `assert()` da newlib (22 chamadas no `gl_true_type.c`) e a espera sem teto pela GPU, cuja interrupção de erro é desligada. A semeadura de exames de demonstração leva até 15 s antes do laço e, com watchdog, teria de alimentá-lo | `main.c:379-386`, `:599-639`; `stm32u5xx_it.c:43-63`; `lv_conf.h:344`; `lv_draw_nema_gfx_stm32_hal.c:142-148`; `board_shim.c:149-154` | **R-1** (Fase 3) |
| A-2 | **O relógio do exame é o timer da interface.** `examFlowTick(500)` roda com intervalo fixo em `calorimeterTask`. Cada abertura da tela de monitoração dá um tique a mais (via `guiBack`). O atraso do timer do LVGL nunca é recuperado | `calorimeter.c:2538`, `:2936`; `guiNav.c:157-159`; `lv_timer.c:348` | **R-4** (Fase 1) |
| A-3 | **UART4 sem recepção útil.** Não há parser. Byte com erro de quadro ou ruído entra no anel como bom. O único consumidor é a ponte para a USB, 64 B por volta, e sem a CN2 aberta o anel enche e fica cheio. **DMA não é necessário**, desde que o parser consuma o anel a cada volta, sem depender da USB, e nada longo trave o laço. Candidatas a trava (INFERÊNCIA): `examResultsBestWindow` O(n·janela), o toque com timeout de 1 s e, no produto, 7 leituras I2C de 100 ms por segundo | `mag_uart.c:92-98`, `:168-186`, `:205-221`; `examResults.c:283-298`; `stm32u5g9j_discovery_bus.c:865`; `powerManager.cpp:36-58` | **R-7** (Fase 3; **protegido**) |
| A-4 | **Código antigo sobre a UART4.** `Spo2Sensor(&huart4)` e `EtCO2Sensor(&huart7)` são iniciados no arranque sobre handles zerados; hoje são inertes (a HAL devolve BUSY). Se algum for ligado: leitura fora do vetor, escrita da FR por ISR sem `volatile`, e **dois handles para a mesma UART4** | `app.cpp:38-39`, `:588-589`; `Spo2.cpp:48-51`; `EtCO2.cpp:68-70`; `board_shim.c:61`; `mag_uart.c:85` | tirar do build ou pôr limites. **Feito em 14/10/2026: apagados do repositório (P-21)** |
| A-5 | **Corrida na USB:** o laço e a ISR fazem leitura-modificação-escrita do `DIEPEMPMSK` sem trava. Só afeta o andaime de bancada | `stm32u5xx_ll_usb.c:851`; `stm32u5xx_hal_pcd.c:1154`, `:2307`; `usbd_cdc_if.c:60-76` | mascarar a interrupção da USB em `usbCdcEnvia` |
| A-6 | **Possível rasgo de imagem:** `flush_cb` libera o buffer sem esperar o recarregamento do LTDC, e o painel (62,6 Hz) e o LVGL (16 ms) andam no mesmo ritmo. Só visual. INFERÊNCIA; o `lvgl_port.h` já registra | `main.c:474-478` | liberar no callback de recarregamento |
| A-7 | **Memória.** O TLSF de 512 KiB aloca a cada `lv_label_set_text`, ~20 vezes a cada 500 ms, e se acabar cai em `while(1)`. O `malloc` da newlib também está ligado, pela `String` do `BQ24295::getStatus` (1 vez por segundo no produto; no kit não roda) e pelo `__assert_func`, com `_sbrk` sem limite. A pilha não tem guarda. A ECC da SRAM3 não é conferida no arranque, e o mapa de RAM contínuo depende dela desligada | `lv_conf.h:116`; `.ld:24-27` | conferir a ECC da SRAM3 e ligar o `MSPLIM` |
| A-8 | **Corrupção de memória latente no rasterizador de fontes:** o alocador soma em unidades de 4 B e incrementa em bytes, e o segundo bloco cairia dentro de `MemVertex`. Não há limite em `MemVertex`, `MemEdge`, `Mempoint` e `scanline_data`. Só com mais de 64 arestas ativas num glifo. Defeito lido no código; alcance é INFERÊNCIA | `gl_true_type.c:483-485` | **R-9** (Fase 2) |
| A-9 | O retorno de `lv_snprintf` vira deslocamento sem teto: estouro se um texto traduzido crescer. INFERÊNCIA quanto ao alcance | `calorimeter.c:701-711`; `predicted.c:43` | sem R |

#### Integridade matemática

| id | achado | onde | resposta |
|---|---|---|---|
| M-1 | **Condição do gás não definida.** O contrato com o MAG não diz se VO2 e VE vêm em STPD. Se vier ATPS tratado como STPD, o erro é de ~11 % a 22 °C e 760 mmHg, e ~23 % a 25 °C e 700 mmHg (INFERÊNCIA). O fator `CAL_F_AMB_PRESS` existe e nenhuma conta o lê. O firmware recebe FiO2, FeO2, FeCO2 e VE e não confere o VO2 contra eles. Sensibilidade de Haldane com VE de 8 L/min: 0,1 ponto percentual de FiO2 muda o VO2 ~4 % a 21 %, ~8 % a 60 % e ~16 % a 80 %, o que justifica o teto de 60 % | `sensors.h:38-46` | **R-6** (Fase 3; depende do contrato do MAG4) |
| M-2 | **RQ infinito.** VO2 positivo e minúsculo passa pela guarda `> 0`, e o RQ vira +Inf. Daí vêm conversões de float para inteiro fora da faixa, que são comportamento indefinido em C (no ARM saturam). O sinal não é conferido: VO2, VCO2 ou VE negativos passam. Com VO2 = 0, o REE continua ≠ 0 (1,59·VCO2) | `sensors.c:62-63`, `:85-93`; `calorimeter.c:2220`, `:2523`; `examStore.c:380` | **R-5** (Fase 2) |
| M-3 | **CV de 0 % em verde sem dado.** Com média ≤ 0, `coefVariation` devolve 0 e o arco mostra "0 %" verde, que se lê como estável. Em SETUP, CALIBRATING e FINISHED, onde `signalOk` é forçado verdadeiro, `calorimeterIsSteady()` chega a dar verdadeiro com uma janela de zeros. O CV da tela usa desvio populacional e o dos resultados, amostral | `calorimeter.c:2273` | **R-5** (Fase 2) |
| M-4 | **Energia em float32 com dt fixo:** −1,3 % a +0,7 % em 4 a 10 dias, só pela precisão. Medido em simulação IEEE float32 no PC, não no alvo | `calorimeter.c:2456` | **R-4** (Fase 1) |

A auditoria externa de 22/09 disse "não há divisão por zero" (`sensors.c:61-65`).
As duas afirmações são verdadeiras ao mesmo tempo: não há divisão por **zero**,
mas há divisão por um valor **minúsculo**, que é o M-2.

### As propostas R-1 a R-9 (código no relatório; nada aplicado)

| R | o que propõe | resolve | toca | ordem |
|---|---|---|---|---|
| R-2 | `examFlowContext()` com NONE, PREP e LIVE, sendo LIVE = pronto, gravando ou finalizado. Um predicado só para alarmes, histórico, plausibilidade e tela inicial. FR só no modo Ventilador. Lista explícita das variáveis de calorimetria no `appDefaults.c`, sem depender da ordem do enum | N-1, PR-4 | `examFlow.c/.h`, `alarms.c`, `calorimeter.c`, `calHome.c`, `appDefaults.c` | **Fase 1** |
| R-3 | `calorimeterRestartHistory()` em `examFlowStartRecording()` e em `examFlowStartSetup()`, que também passa a encerrar o MAG. Zera janela, séries, marcas, energia e `trendMarkSeen` | N-2 | `examFlow.c`, `calorimeter.c` | **Fase 1** |
| R-4 | `appModelService()` no laço principal, com o tempo real decorrido. O exame não roda mais em timer de tela. Energia em double. O cronômetro mostra `examFlowElapsedSec()`. Abrir a tela não dá tique | A-2, M-4, parte do N-2 | `main.c`, `calorimeter.c`, `examFlow.c` e o laço do simulador (`lvglsimulator.cpp`), pela função compartilhada | **Fase 1** |
| R-8 | Toque curto só avisa; toque longo aborta. `examStoreAbort` passa a **marcar** o exame como interrompido no cabeçalho (formato v3), em vez de apagar | N-4 | `calorimeter.c`, `examStore.c`, uma frase nova no i18n | **Fase 1** |
| R-5 | `derive()` só calcula com VO2 ≥ 1 mL/min e VCO2 ≥ 0; fora disso, RQ e REE valem 0. Conferir o sinal na entrada. CV com média ≤ 0 devolve −1, o arco mostra "--" e o estado estacionário recusa | M-2, M-3 | `sensors.c`, `calorimeter.c` | **Fase 2** |
| R-9 | Alocador do `stb` com a conta em bytes e com limite, e a mesma guarda nos outros vetores | A-8 | `gl_true_type.c` (SOUP modificado) | **Fase 2** |
| R-1 | IWDG de ~4 s (LSI/128, recarga 999), alimentado só quando o laço **e** o `alarmTask` bateram. `hmblFatal()` único: grava o código no domínio de backup e reinicia. O `assert` e o `LV_ASSERT_HANDLER` caem nele. Espera da GPU com teto de 200 ms. IWDG congelado no depurador (`DBGMCU_APB1FZR1_DBG_IWDG_STOP`). 4 s e não 2 s porque o `examResultsBestWindow` passaria de 2 s num exame longo | A-1 | arquivo novo `hmbl_safety.c`, `main.c`, `lv_conf.h`, `lv_draw_nema_gfx_stm32_hal.c` (SOUP) | **Fase 3**, só com a placa no depurador |
| R-7 | Continua uma interrupção por byte, mas byte com erro de quadro, ruído ou paridade não entra; um contador de cortes avisa o parser para descartar o quadro em curso. Consumidor `magUartLe()`, independente da USB | A-3 | `mag_uart.c` (**protegido**) | **Fase 3**, só com o MAG, e com autorização |
| R-6 | `sensorsHaldaneConsistent()`: segunda barreira que confere o VO2 contra FiO2, FeO2, FeCO2 e VE, com tolerância de 15 % a calibrar com dado real. Não substitui o MAG | M-1 | `sensors.c` | **Fase 3**; depende do contrato do MAG4 |

**Sem código proposto, só a direção:** liberar o quadro no callback de
recarregamento do LTDC (A-6); tirar `Spo2`/`EtCO2` do build (A-4); mascarar a
interrupção da USB em `usbCdcEnvia` (A-5); conferir a ECC da SRAM3 e ligar o
`MSPLIM` (A-7).

---

## 🔍 AUDITORIA EXTERNA DA 1.0.13 — GO com condições (22/09/2026, noite)

> Pedido do Thiago: um agente **sem o contexto da sessão** (Opus), com um prompt
> de auditor externo (IEC 62304 / IEC 60601-1-8 / ISO 14971), fazendo revisão
> adversária de `fbed90d..1807cff` antes da instalação por terceiros. Só
> leitura: sem commit, sem mexer no ZIP, com dados em pasta temporária e sem
> injetar toque. Ele confirmou que deixou tudo como estava.

### O que ele verificou por conta própria

- **O pacote:** ZIP `795c239b…` e exe `0ff26847…`. Os arquivos vindos do
  repositório são idênticos ao `1807cff`, e os `.bat` são ASCII com CRLF puro.
- **A bateria**, na cópia extraída, com PATH só do Windows: **913 ok / 0
  falhas**, e as 38 capturas.
- **O firmware do `1807cff`**, pelo Makefile (e não pelo build gerenciado do
  CubeIDE): 0 erros e `.text` de 499.988 B. São os mesmos 7 warnings do
  `fbed90d`, **nenhum novo**. No ELF, a calibração tem 6 × 6.667 = 40.002 ms e o
  modo inicial é Ventilador: a aceleração ficou só no simulador.
- **Os eixos e as contas:** as 56 amostras cabem nos eixos novos. Não há
  divisão por zero (`sensors.c:61-65`, `calorimeter.c:2273`).
- **As cores**, recalculadas por ele: os números batem com os do projeto.
- **Os caminhos:** espaço, acento, parênteses e `&` são seguros nos `.bat`.

### Riscos

| severidade | achado | onde |
|---|---|---|
| **bloqueador** | nenhum | — |
| **alto** | alarme "Frequência respiratória baixa" fixo, e "Gasto energético acima da faixa" em 90 s a cada volta, **se** os limites sugeridos forem carregados ou vierem gravados de versão anterior (`alarms.bin` passa entre versões). Verificado por ele num arnês com o `alarms.c` congelado. A bateria não pega porque não instala a persistência (`lvglsimulator.cpp:7202-7208`) | `alarms.c:39-46, 91-93, 345` |
| médio | duas cópias abertas se alguém clicar durante os 8 s de espera (verificado: 2 processos na mesma pasta de dados). **Corrigido em 03/12/2026 (PEN-122):** a espera vem antes da conferência do `tasklist`; sem conferência no painel | `iniciar_quiosque.bat:37-48` |
| médio | texto de alarme por baixo do "i" e do sino (capturas 11 e 22) | `calorimeter.c:2013-2016` |
| médio | quatro definições de "exame ativo" (ver o backlog em ONDE ESTAMOS) | `sim_stubs.cpp`, `calorimeter.c`, `alarms.c:266-276` |
| médio | histórico não zerado entre exames no aparelho | `calorimeter.c:2695` |
| médio | EE a ΔE ~9 do alarme em daltonismo; 5,0–5,6 das barras de marcador em deuteranopia | `mdiTheme.c` |
| médio | arranque do quiosque provado só neste PC; o app não reabre se cair | `mainwindow.cpp`, `lv_conf.h:336-341` |
| médio | teclas do tour gravam exames fictícios na pasta real | `mainwindow.cpp:455-476` |
| cosmético | VT 0 / RF 0 no modo Ventilador com "Demo Espontâneo"; faixa âmbar × "Apagar" (ΔE 2,3 em deuteranopia); "183% do predito" pode gerar pergunta clínica (o loop vai de 126% a 185%); escala em 12 px ilegível a 1,5 m (aceito); a seta que falhou só no primeiro movimento do mouse | — |

### Condições, e onde estão

Foram para a mensagem do grupo (`C:/dev/enviar-grupo-v1.0.13/MENSAGEM-GRUPO.txt`):
- limites de alarme desligados, e não tocar em "Carregar sugeridos". **Correção
  de 23/09:** o máximo de FR nasce ligado em 35, e a mensagem passou a dizer
  isso (ver a revisão do firmware);
- o mesmo usuário do login automático no `instalar`;
- não tocar em nada no reinício;
- não usar teclas F nem PageUp/PageDown;
- Smart App Control: não desligar, chamar o Thiago.

O auditor também sugeriu, para o operador:
- se o simulador fechar sozinho, reabrir pelo `iniciar_quiosque.bat` e mandar o
  `lv_assert.txt` (desde 03/12/2026, PEN-122, aberto pelo atalho da Inicialização
  o `.bat` reabre sozinho o app que caiu; fechado pelo X, não);
- se aparecer um alarme antigo num painel que já tinha versão anterior, não
  apagar `%LOCALAPPDATA%\MetabolixM1\hmbl-exames` sem o OK do Thiago.

**Não verificado por ele nem aqui:** o painel físico (driver de toque, o gesto
naquele vidro, a frente no login real, os 8 s, o Smart App Control, o login
automático) e o build gerenciado do CubeIDE.

---

## 📦 PACOTE 1.0.13 — a revisão aprovada, em modo Espontâneo (22/09/2026, noite)

> O Thiago aprovou as cinco decisões da revisão: EE vermelho/salmão, "sinal
> implausível" só com exame ativo, eixos 100–500 e 1.000–4.000, abrir em modo
> Espontâneo e o paciente masculino, 42 anos, 170 cm, 80 kg. Pediu o pacote
> 1.0.13 com a mesma auditoria.

**`C:/dev/MetabolixM1_simulador_v1.0.13.zip`** — **15.923.037 bytes** (15,2 MiB),
27 arquivos, SHA-1 **`795c239b8b06d060a31c17d78cdf98773d2c27dd`**.
`MetabolixM1.exe` 1.582.592 bytes, SHA-1 `0ff26847740b47f9ad7caf69eaf722c27a478bcb`,
build release (`CONFIG+=release`, pasta própria `Simulador/build/rel1013`) do
commit `1807cff`, árvore limpa.

**Contra a 1.0.12:** 23 arquivos idênticos byte a byte (DLLs, plugins e os três
`.bat`). Mudaram o `.exe`, o `LEIA-ME.txt`, o `ADVANTECH-PASSO-A-PASSO.txt` e o
exame do pendrive, que é o mesmo embutido (conferido por SHA-1).

### O que entrou depois da revisão

- **Modo Espontâneo na abertura, só no simulador** (`QT_SIM` na escolha do modo
  inicial): o aparelho continua abrindo em Ventilador.
- **Paciente de demonstração "Demo Espontâneo"**, masculino, 42 anos, 170 cm,
  80 kg. O nascimento sai do ano corrente (1º de janeiro, 42 anos antes), para
  os 42 não virarem 43 sozinhos no ano que vem. O cartão de REE passou a dizer
  "183% do predito" (predito 1.738 kcal/d) em vez de "predito indisponível". O
  nome deixou de ser "Demo Ventilador", que contradizia a tela.
- **LEIA-ME do pacote** com o exame novo (56 amostras, 9 min 20 s, sem FR), a
  tela inicial com o ar, a calibração de 1 s, a troca dos gráficos, o EE
  vermelho, as faixas novas, o estado estacionário deste exame (1 de 27 janelas
  de 5 min passa, com 9,8%) e o paciente. O aviso de picos acima de 400 e 3.000
  saiu. **Passo a passo da Advantech** na 1.0.13, com "atualizar de uma versão
  anterior" (1.0.11 ou 1.0.12).
- Bateria: 910 → **913** (abre em Espontâneo; 42 anos, 170 cm, 80 kg; predito
  válido). Controles negativos F (volta ao Ventilador) e G (sem nascimento):
  cada um derrubou só os casos dele.

### Auditoria da cópia extraída

Extraída com o **mecanismo do Explorer** (`Shell.Application.CopyHere`) em
`%TEMP%`. PATH mínimo, só com pastas do Windows, **conferido**: sem `qmake` e sem
`Qt6Core.dll` alcançáveis. Dados em pastas temporárias (`HM_BL_EXAMS`).

| verificado | resultado |
|---|---|
| arquivos extraídos × montados | 27 de 27, **0 divergências** de SHA-1 |
| bateria, pasta de exames **virgem** | **913 ok / 0 falhas**, sem `lv_assert.txt` |
| bateria, **cópia** dos 48 arquivos reais deste PC | **913 ok / 0 falhas**; os originais com os mesmos SHA-1 |
| capturas do tour | 38 de 38, sem `lv_assert.txt`, nenhum arquivo a mais; tela inicial, monitoração, cadastro, ampliado e vista larga idênticos às revisadas, fora o relógio |
| toque padrão | 6 de 6 em cada caso; 7 cliques aceitos, 30 do toque descartados |
| `--widgets` | 6 de 6 |
| `--saida` | **1ª rodada: 11 de 12**; 2ª e 3ª: 12 de 12. Ver abaixo |
| `--barra` | 8 de 8 |
| `--arrasto` | dedo 74,5%, mouse 74,5%, faixa da escala 74,6% |
| `--nota` | 2 de 2 |
| `--usb` | 6 de 6 |
| `tools/auditoria-quiosque.ps1` | **24 de 24** |

**A falha intermitente do `--saida`.** Na primeira rodada falhou só "em tela
cheia, mexer o MOUSE mostra a seta", a PRIMEIRA checagem, logo depois de o
programa abrir. Na mesma rodada, "e mexer o mouse de novo traz a seta" passou,
e as duas repetições deram 12 de 12. A checagem lê o cursor 250 ms depois de
mexer o mouse; se o programa ainda estiver terminando de abrir, o Windows não
pediu o cursor novo. Passou nas auditorias da 1.0.11 e da 1.0.12, e nada desta
rodada mexe no cursor. **Não foi escondida** no teste: fica registrada. Para
quem apresenta, o efeito seria a seta aparecer no segundo movimento do mouse.

### O que NÃO foi verificado

O mesmo da 1.0.12: o painel Advantech de verdade e a placa.

### Fechamento (22/09, noite)

O Thiago aprovou e **congelou** a 1.0.13 como o pacote oficial para a
apresentação na Advantech, e manteve a faixa âmbar como está (backlog). Tag
**`v1.0.13`** no `1807cff`, enviada ao GitHub; `main` sincronizada com a
origem e árvore limpa. O ZIP fica em `C:/dev/` como o pacote de distribuição.
Aguardando o teste no painel físico.

---

## 🩺 REVISÃO DO PAI DO THIAGO — sete pedidos, e duas regras do aparelho que eles expuseram (22/09/2026, noite)

> Pedidos por WhatsApp, com capturas anotadas e o exame de 19–20/09 em CSV:
> *"diminuir estes tempos 1 segundo cada"* (calibração); na tela inicial, CO2
> 0,03 e fluxo 0,5 escritos à mão sobre o 3,9 e o 6,2; *"minimizar bastante estes
> números de escala para dar mais espaço para gráfico, deixa mais estilo do
> William"*; diminuir a linha do paciente (*"tem que pensar que vai estar
> afastado de 1,5 m e tem uma tela de 7'"*; o Thiago lembrou que diminuir só
> serve de perto, e a resposta foi *"este é tipo de dado que só interessa de
> perto mesmo"*); *"inverte os gráficos de posição"*; *"a cor do gráfico REE pode
> mudar para não ficar parecido com os de cima… deixa que nem o do William"*; e
> *"usa estes arquivos como dados"* (o exame deste fim de semana).

### O que mudou

| pedido | como ficou |
|---|---|
| CO2 0,03 e fluxo 0,5 sem exame | a tela do aparelho não mudou: ela mostra a leitura corrente, e o comentário dela proíbe inventar "ar ambiente". Mudou o **simulador**: sem exame (estado `IDLE`) ele manda o que o sensor leria sem paciente — O2 do ar, CO2 0,03 %, fluxo 0,5 L/min, VO2 e VCO2 zero. Com exame (do cadastro ao finalizado), o paciente do loop. O CO2 da tela inicial passou a ter **duas casas** ("0,03"; com uma sairia "0,0") |
| calibração de 1 s por sensor | **só no simulador** (`QT_SIM`): 500 ms por passo, 3 s no total. No aparelho a tela continua amarrada aos 40 s do MAG, pela regra de 31/08. A bateria cobra as duas: `testFlowCalDuracaoAparelhoMs() ≥ MAG_AUTOCAL_MS` e 3.000 ms no simulador |
| números de escala menores | 20 → **12 px** (`lv_font_tt_12`, que já existia), faixa da escala 38 → 32 px. **28 cortava o primeiro algarismo** de "500"/"300"/"100" — visto na captura ampliada. Só na monitoração; o ampliado segue em 20 |
| linha do paciente menor | `PAT_H` 58 → **38**: rótulo 12 px, valor 16 px. "Demo Ventilador" agora cabe inteiro. As pílulas da vista larga (36 px) cabem na linha |
| gráficos invertidos | **RQ/EE em cima, VO2/VCO2 embaixo**, na vista de painel e na larga. Os gráficos continuam o que eram (séries, escalas, o toque que abre o ampliado); mudou a ordem, e a faixa de estado da vista larga e a legenda da janela foram para o de cima. Variáveis renomeadas por grandeza (`chartGas`, `chartMetab`); `calorimeterTopChart()` é pela posição |
| EE na cor do William | papel novo **`CURVE_EE`**: `#d85c58` ardósia (4,56:1), `#a83038` claro (ΔE 3,1 do desenho), `#f07878` alto contraste (7,03:1). O EE usava o **mesmo azul do VCO2**. Vermelho: ver a decisão 0a |
| o exame novo | `Simulador/dados/simulador_loop.csv` ← `simulador_loop_65053b70.csv`: **56 amostras de 10 s** (9 min 20 s), ar ambiente, **sem FR** (coluna em zero, e VT sai zero) |

E uma que não foi pedida, mas o dado novo exigia: **faixas dos eixos** VO2/VCO2
100–500 e EE 1.000–4.000 (decisão 3). Com 100–400, a curva de cima ficava cortada
no teto em 36% do exame.

### As duas regras do aparelho que o "ar sem exame" expôs

Nenhuma aparecia antes porque o simulador nunca mandava ar. As duas valem para o
aparelho, onde o MAG lê ar sempre que o paciente não está ligado:

1. **"Sinal implausível" sem exame.** A plausibilidade (VO2 ≥ 30 etc.) era julgada
   o tempo todo, e a tarefa da monitoração não para depois da primeira visita.
   Resultado, medido na bateria: de volta à tela inicial, **alarme técnico médio**
   "sinal implausível", e o cartão deixava de dizer "Equipamento pronto". Agora
   `signalOk` só é julgado com exame pronto ou gravando. A leitura **não finita**
   continua barrada no `sensors.c` em qualquer estado. É mudança de comportamento
   de alarme: decisão 0b.
2. **O histórico da monitoração recebia o ar.** Tendência e janela de
   variabilidade **não são zeradas entre exames**. Sem exame, os pontos de VO2 zero
   entravam como uma queda até o chão no fim do gráfico (visto no ampliado
   capturado depois de finalizar) e como zeros na janela de 5 min do estado
   estacionário do exame seguinte. Agora, sem exame, nada entra no histórico.

A primeira versão ligava o paciente só em pronto e gravando; a queda no gráfico
ampliado, capturado depois de finalizar, mostrou que era cedo demais. Ficou "do
cadastro ao finalizado", que é o que a própria tela inicial chama de exame em
curso.

### Verificação

| o que | resultado |
|---|---|
| bateria | **910 ok / 0 falhas** (888 → 910) |
| casos novos | tela inicial com "0,03" e "0,5" lidos do rótulo; nenhum alarme de sensor e "Equipamento pronto" com a tarefa da monitoração rodando; com exame ao vivo, ler ar **acende** "sinal implausível" (um exame só de ar pelo mesmo leitor); sem exame a tendência não anda, com exame anda; RQ/EE acima de VO2/VCO2; cada gráfico com 195 px (eram 185); calibração do aparelho ≥ MAG e do simulador = 3 s; cor de EE (vermelho, 4,5:1, RQ ≥ 20/15, alarme ≥ 10, VO2/VCO2 ≥ 12); loop com os valores do arquivo novo |
| controles negativos, um por build | A (plausibilidade sem a regra): 3 reprovações · B (paciente sempre): 4 · C (calibração com os 40 s): 1 · D (ordem antiga): 1 · E (tendência anda sem exame): 1 — cada um só nos casos dele |
| toque real (`InjectTouchInput`) | padrão 6/6 em todo caso; `--barra` 8/8 (pílula de REE em (543, 59) desde a linha menor); `--arrasto` 74,5% |
| capturas | 38 de 38 |
| firmware do U5 | compila e liga: 499.988 B |

Um teste antigo mudou: o do espelho do gráfico ampliado rodava logo depois de um
`examFlowAbort()`, sem exame, e dependia da tendência andar. Passou a entrar na
monitoração antes, que é o caminho de verdade.

### Para o próximo pacote

O LEIA-ME do pacote ainda descreve o exame antigo: "106 amostras de 10 s,
17 min 40 s", o paciente para o predito (97 kg, 183 cm), o achado de estado
estacionário (nenhum trecho passa, melhor 12%) e os picos acima de 400 e 3.000.
Precisa ser reescrito com o exame novo, e faltam os dados do paciente dele
(decisão 0d).

**Entregue ao Thiago:** `revisao-22-09.png`, antes (1.0.12) e agora nas três
telas. É saída, e não está no repositório.

---

## 📦 PACOTE 1.0.12 — a tinta branca do William (22/09/2026)

> *"gera a 1.0.12 com a mesma auditoria"* — o Thiago, depois da tinta branca.

**`C:/dev/MetabolixM1_simulador_v1.0.12.zip`** — **15.920.903 bytes** (15,2 MiB),
27 arquivos, SHA-1 **`9ab63e52328f81051503d80a17d9971b57ba131a`**.
`MetabolixM1.exe` 1.578.496 bytes, SHA-1 `1c37372e34469bd864f59e9492f03760c0f8be50`,
build release (`CONFIG+=release`, pasta própria `Simulador/build/rel1012`) do
commit `4d4783b`, árvore limpa.

**Contra a 1.0.11:** 24 arquivos idênticos byte a byte (DLLs, plugins, `.bat`,
exemplo do pendrive). Mudaram o `.exe` e o `LEIA-ME.txt`, e entrou o
`ADVANTECH-PASSO-A-PASSO.txt`.

- **LEIA-ME**: versão 1.0.12, "O que mudou na 1.0.12" (tinta branca, com a
  nota sobre deuteranopia dita como "em avaliação") e a indicação do passo a
  passo na seção do modo quiosque.
- **Passo a passo da Advantech**: agora dentro do ZIP, com a seção "ATUALIZAR
  DA 1.0.11". O `instalar` da pasta nova reescreve o atalho existente; a etapa 6
  da `auditoria-quiosque.ps1` prova isso (instala de uma segunda pasta com o
  atalho da primeira ainda lá e confere o alvo novo). Os exames gravados ficam
  em `%LOCALAPPDATA%\MetabolixM1\hmbl-exames` e passam de uma versão à outra.

### Auditoria da cópia extraída — a mesma da 1.0.11

Extraída com o **mecanismo do Explorer** (`Shell.Application.CopyHere`). PATH
mínimo, só com pastas do Windows. Dados em pastas temporárias (`HM_BL_EXAMS`).

| verificado | resultado |
|---|---|
| arquivos extraídos × montados | 27 de 27, **0 divergências** de SHA-1 |
| bateria, pasta de exames **virgem** | **888 ok / 0 falhas**, sem `lv_assert.txt`; as quatro conferências da tinta branca a 4,71 |
| bateria, **cópia** dos 48 arquivos reais deste PC | **888 ok / 0 falhas**; o original conferido pelos SHA-1, não só pela contagem |
| capturas do tour | 38 de 38, sem `lv_assert.txt`, nenhum arquivo a mais na pasta |
| cores na captura do pacote | cartão e pílula de REE `#108273`, faixa `#946d10`: a expansão RGB565 exata de `#108070` e `#906c10`; regiões idênticas às do build de depuração |
| toque padrão | mouse e toque 10/80/150 ms e duplo, **6 de 6** cada; 7 cliques aceitos, 30 do toque descartados |
| `--widgets` | 6 de 6 |
| `--saida` | 12 de 12 |
| `--barra` | 8 de 8 |
| `--nota` | 2 de 2 |
| `--usb` | 6 de 6 |
| `--arrasto` | dedo 74,5%, mouse 74,5%, faixa da escala 74,6% |
| `tools/auditoria-quiosque.ps1` | **24 de 24**, e o PC ficou como estava |

### O que NÃO foi verificado

O mesmo da 1.0.11: o painel Advantech de verdade (boot, login automático, a
espera de ~8 s) e a placa. E, agora, a atualização de um painel que **já tem** a
1.0.11: o passo a passo foi escrito a partir do comportamento do `instalar`,
provado neste PC, não repetido na Advantech.

---

## 🤍 TINTA BRANCA NO REE E NA FAIXA ÂMBAR — pedido do William (22/09/2026)

> Recado do William, repassado pelo Thiago à 00:53, sobre a imagem de
> comparação: *"Pra mim ficou ótimo, só vou te pedir uma única alteração, que
> seria a aplicação do branco nestes pontos aqui."* Os pontos circulados foram o
> cartão de REE da monitoração e a faixa âmbar do diálogo de apagar exame, que
> estavam com tinta preta.

### Medido antes de mexer: branco sobre as cores de antes não passa

| onde | preenchimento | branco | preto |
|---|---|---|---|
| cartão de REE (ardósia) | `#18a898` | **2,89** | 7,27 |
| faixa âmbar (ardósia) | `#d09810` | **2,47** | 8,49 |
| cartão de REE, **no desenho** | `#018b7c` | 4,27 | — |
| faixa âmbar, **no desenho** | `#9b7719` | 4,22 | — |

O piso é 4,5 (o texto é de 14 a 20 px). Nem os 3:1 de texto grande passam. O que
deixa o branco legível no desenho é o **preenchimento mais escuro**. Mesmo
assim, as cores do desenho ficam um pouco abaixo de 4,5.

### A escolha

Na grade RGB565, a cor mais próxima da do desenho com branco acima de 4,5 (busca
com as funções de `tools/cor-de-curva.py`, cor como o painel mostra):

| papel novo | ardósia | claro | alto contraste |
|---|---|---|---|
| `ACCENT_DEEP` (cartão e pílula de REE) | `#108070`, ΔE 2,9 do desenho | `#107868` (= ACCENT) | `#20c0a8` (= ACCENT) |
| `WARN_DEEP` (faixa) | `#906c10`, ΔE 3,1 do desenho | `#985810` (= WARN) | `#d09810` (= WARN) |
| `ON_DEEP` (tinta sobre os dois) | `#f8fcf8` → **4,71** e **4,71** | `#f8fcf8` → 5,29 e 5,45 | `#000000` → 9,47 e 8,49 |

- **Claro**: nada muda. Lá o ACCENT e o WARN já eram escuros e já levavam branco.
- **Alto contraste**: continua preto. O tema existe para legibilidade, e o par
  que já estava vale o dobro do branco sobre qualquer escuro.
- O `ON_WARN` (de 21/09) **saiu**: a faixa era o único uso dele. Os papéis foram
  de 17 para 19.
- O botão de acento (gravar, exportar, alternâncias) continua `ACCENT` com
  `ON_ACCENT`. Só mudou o que o William circulou, mais a pílula de REE da vista
  larga, que no desenho 01 é teal escuro (`#028774`) com branco.

### ⚠️ O preço, medido: a faixa e o vermelho em deuteranopia

Âmbar escuro tem a claridade do vermelho de alarme, e em deuteranopia o matiz
some. Com isso, `WARN_DEEP` e `ALARM` ficam a **ΔE 2,3** no simulado (Machado
2009). Antes, com o âmbar claro, eram 15,8. O botão "Apagar exame" fica logo
abaixo da faixa.

**Com a claridade de âmbar, não há saída.** Os âmbares mais próximos do desenho
que aguentam branco ficam entre 1,3 e 2,7 do vermelho em deuteranopia, e o
próprio desenho dá 0,9. Separar pela claridade exige marrom: ΔE 10 pede
`#785c18`, a 10,5 do desenho, e aí a faixa cai para **2,68** contra o fundo do
diálogo, abaixo dos 3:1 de elemento gráfico. O tema claro já vive com isso desde
15/09 (5,5). O que separa faixa e botão é texto, ícone e
forma. Está na lista de decisões do Thiago; voltar só a faixa é trocar
`COL_WARN_DEEP` por `COL_WARN` e a tinta por preto.

### Verificação

| o que | resultado |
|---|---|
| bateria | **888 ok / 0 falhas** (877 → 888: +6 travas de valor, +1 par tinta/preenchimento, +4 **na tela**) |
| conferência **na tela** (nova) | lê a cor de cada rótulo e o preenchimento **dos objetos**: cartão e pílula de REE 4,71, faixa 4,71; e, no ardósia, confere que a tinta é CLARA |
| bateria (C++) × busca (Python) | iguais: 4,71 |
| `tinta-sobre-preenchimento.py --prova` | limpo, com o controle achando o plantado |
| `cor-de-curva.py --confere` | todas as regras passam |
| capturas | 38 de 38 |
| firmware do U5 | compila e liga: 499.812 B (+16) |

**Controles negativos**, um por vez, cada um derrubando só o caso certo:

| sabotagem | o que reprovou |
|---|---|
| A: faixa de volta ao âmbar claro, com a tinta branca nova | só "a faixa âmbar lê a ≥ 4,5 NA TELA" (2,47). Os casos de paleta passaram, e é esse o buraco que o caso novo fecha |
| B: faixa como era (âmbar claro, tinta preta) | só "no ardósia a tinta da faixa é CLARA (William)" |
| C: cartão de REE de volta ao teal claro, com a tinta branca | só "a tinta do cartão e da pílula lê a ≥ 4,5 NA TELA" (2,89) |

> **Enum deslocado, cor errada sem erro.** Tirar o `ON_WARN` do meio da lista
> mudou o índice de todo papel depois dele. Um objeto não recompilado pintaria
> **outra cor** sem aviso. No simulador, os objetos da aplicação foram apagados
> antes do build. No firmware (`-MMD`), conferi que todo objeto que depende de
> `mdiTheme.h` e entra no `objects.rsp` é mais novo que ele. Os 16 "velhos" que
> apareceram estão em `build/up/Aplicacao/`, sobra da árvore de 02/09, e não
> entram na ligação.

**Entregue ao Thiago:** a imagem `william-branco.png`, com três colunas (o
desenho, a 1.0.11 e a versão de agora) nas três telas tocadas. É saída, e não
está no repositório.

---

## 📦 PACOTE 1.0.11 — modo quiosque para a Advantech (21/09/2026)

> O Thiago aprovou a correção de peso e altura (*"a confirmação em âmbar com a
> data do último exame no primeiro Continuar é clinicamente impecável"*) e
> aceitou o limite do paciente sem exame. Pediu a liberação da 1.0.11 com
> **inicialização automática** no painel Advantech: três `.bat`, ZIP em
> `C:\dev\`, LEIA-ME atualizado, e auditoria da cópia extraída.

**`C:/dev/MetabolixM1_simulador_v1.0.11.zip`** — **15.917.084 bytes** (15,2 MiB),
26 arquivos, SHA-1 **`52d722ad452e64363efc4c5cad1a57c34522263b`**.
`MetabolixM1.exe` 1.575.936 bytes, SHA-1 `7b7703cc9c9f22b176c7c23cb389a1fef4306f8b`,
build release (`CONFIG+=release`, pasta própria `Simulador/build/rel1011`) do
commit `fe8b340`. Os 23 arquivos do 1.0.10 (mesma lista de DLLs e plugins do
`windeployqt`) mais os três `.bat`. A 1.0.10 continua em `C:\dev\`.

### Os três `.bat` (em `Simulador/pacote/`, ASCII e CRLF)

| arquivo | o que faz |
|---|---|
| `iniciar_quiosque.bat` | `cd /d "%~dp0"` e abre o `MetabolixM1.exe` (que já abre em tela cheia). Não abre segunda cópia (`tasklist`). Sem o `.exe` ao lado, recusa e diz para extrair a pasta inteira. Com `/inicializacao`, espera ~8 s antes de abrir — precaução para a área de trabalho terminar de montar, **não medida no painel**. Desde 03/12/2026 (PEN-122) a espera vem **antes** da conferência do `tasklist`, e com `/inicializacao` o `.bat` fica vigiando: se o app sair com código diferente de 0 (caiu), espera 3 s, confere de novo e reabre; fechado pelo X (código 0), não reabre. Com dois cliques, abre e sai, como antes (o `auditoria-quiosque.ps1` depende disso) |
| `instalar_inicializacao_automatica.bat` | cria `Metabolix M1 - simulador.lnk` na pasta Inicializar do usuário (`[Environment]::GetFolderPath('Startup')`), apontando para o `iniciar_quiosque.bat` desta pasta com `/inicializacao`. PowerShell/WScript.Shell, com os caminhos por **variável de ambiente** — pasta com acento chega inteira. Sem administrador |
| `desinstalar_inicializacao_automatica.bat` | apaga o atalho; rodar sem atalho é inofensivo |

Cuidados de robustez que valem para os três: nada de `%~dp0` dentro de bloco
entre parênteses (um caminho com `(x86)` fecharia o bloco), `PING` como pausa
em vez de `TIMEOUT` (que recusa rodar sem console), `/silencioso` para uso por
script, e só ASCII (acento em `.bat` depende da página de código do painel).
`.gitattributes` novo força CRLF em `*.bat` no repositório.

### Auditoria da cópia extraída

Extraída com o **mecanismo do Explorer** (`Shell.Application.CopyHere`), e não
com a ferramenta que criou o ZIP. PATH mínimo, só com pastas do Windows (nada
de Qt, MinGW ou Git). Dados em pastas temporárias (`HM_BL_EXAMS`).

| verificado | resultado |
|---|---|
| arquivos extraídos × montados | 26 de 26, **0 divergências** de SHA-1 |
| bateria, pasta de exames **virgem** | **877 ok / 0 falhas**, sem `lv_assert.txt` |
| bateria, **cópia** dos 48 arquivos reais deste PC | **877 ok / 0 falhas**; o original não foi tocado |
| capturas do tour | 38 de 38, sem `lv_assert.txt`, nenhum arquivo a mais na pasta |
| toque padrão | mouse e toque 10/80/150 ms e duplo, **6 de 6** cada; 7 cliques aceitos, 30 do toque descartados |
| `--widgets` | 6 de 6 |
| `--saida` (gesto da bateria, seta do mouse) | 12 de 12 |
| `--barra` (casa, resumo diário, seletor, vista larga) | 8 de 8 |
| `--nota` | 2 de 2 |
| `--usb` | 6 de 6 |
| `--arrasto` | dedo 74,6%, mouse 74,5%, faixa da escala 74,6% |
| `.bat` | **25 de 25** — ver abaixo |

**Os `.bat`, pela cópia extraída:** o `iniciar_quiosque.bat` chamado de
`C:\Windows` abre o simulador com a pasta de trabalho no pacote (a prova é o
`navtest.log`, que o simulador grava na pasta de trabalho — apareceu lá, com
877/0, e não em `C:\Windows`); abre em tela cheia (janela 0,0–1920×1080, a tela
inteira); uma segunda chamada não abre outra cópia e avisa; sozinho, sem o
`.exe`, recusa com código 1. O instalar cria o atalho com alvo, argumento e
pasta certos; o atalho, aberto como o Windows abre no login, sobe o simulador
no pacote (877/0, 109 s incluindo a espera); o mesmo numa pasta chamada
`Área de Teste (x86) & cia`. O desinstalar apaga, e repetir é inofensivo. **O PC
ficou como estava**: sem atalho na Inicializar, sem simulador aberto.

> O roteiro virou ferramenta: **`tools/auditoria-quiosque.ps1 -Pacote <pasta>`**.
> A primeira versão travou na etapa da tela cheia — `Start-Process -Wait` no
> PowerShell 5.1 espera também os processos FILHOS, e ali o simulador fica aberto
> de propósito. Defeito do roteiro, não do `.bat`; a etapa foi refeita sem o
> `-Wait` (5 de 5). A ferramenta, do jeito que está no repositório, rodou
> depois contra o mesmo pacote: **24 de 24 numa passada só** (a etapa 2 junta
> duas checagens em uma), e o PC ficou como estava.

### O que NÃO foi verificado

- **O painel Advantech de verdade**: nem o boot real, nem o login automático
  (que é configuração do Windows do painel), nem se a espera de 8 s é
  necessária ou suficiente lá.
- **"Exames em estado virgem"** vale para o pacote (não leva dado nenhum) e
  para um painel que nunca rodou o simulador. Num painel que já rodou, os
  exames ficam em `%LOCALAPPDATA%\MetabolixM1\hmbl-exames`, fora do pacote — e
  não são apagados sozinhos, porque são dado de quem usou.

---

## ⚖️ PESO E ALTURA NÃO PERSISTIAM — corrigido (21/09/2026)

> **Decisões do Thiago antes deste item:** paleta violeta/lilás do RQ
> aprovada nos três temas; no Alto Contraste fica o `#e8d8f8` — *"a alta
> luminância e o contraste de 14,3:1 com ΔE ≥ 15 frente ao EE são a prioridade
> clínica"*.
>
> O relato: *"a altura e o peso cadastrados não ficam gravados ou se perdem
> após o fluxo de salvamento/reinicialização"*. Pedido: investigar a cadeia
> inteira (captura na tela, gravação, carregamento), corrigir, testar e fazer
> controle negativo. **Antes de empacotar a 1.0.11.**

### A cadeia, elo por elo

| elo | o que foi achado |
|---|---|
| **captura na tela** (`testFlow.c`) | o formulário só vai ao modelo no **Continuar** (`commitPatientForm`). O teclado (✓, desfoque, cancelar) só fecha, não grava — e não precisa, porque o Continuar relê os campos. Mas **"Buscar paciente" e "Voltar" saem sem gravar**, e ao voltar a tela é repreenchida a partir do modelo: o digitado some. |
| **gravação** (`examStore.c`) | **certa.** Cabeçalho do exame com `uint16_t` em kg e cm, os mesmos tipos e escala do modelo; o `memset` vem ANTES da cópia; o CRC cobre os campos; o CSV exporta os dois. |
| **o paciente corrente** | **vive só em RAM.** O `settingsStore` grava ajustes, não paciente. Depois de reiniciar, o caminho de volta é a busca. |
| **carregamento** (`patientArchive.c`) | **aqui estava a perda.** A busca reconstrói o paciente a partir dos cabeçalhos dos exames — e `patientArchiveSelect()` **zerava peso e altura de propósito**, com um comentário explicando: "mudam entre internações". A bateria travava essa regra ("peso é zerado para ser reconferido"). |

Reproduzido pelo caminho do operador ANTES de mexer: cadastro pelo formulário →
Continuar → grava exame → "reinicia" → busca → escolhe. Passavam captura e
gravação; **reprovavam** "traz o peso gravado", "traz a altura", "o cadastro
mostra os dois" e os casos do digitado-antes-de-buscar — 8 reprovações.

### A correção

1. **Escolher o paciente traz peso e altura do exame mais recente dele** —
   por campo: um exame sem altura não apaga a altura de um anterior. Nunca os
   do paciente anterior (sem exame com peso, fica vazio).
2. **A intenção da regra antiga continua, por outro meio:** o primeiro
   Continuar marca os campos em âmbar e diz *"Peso e altura vieram do exame de
   21/09/2026. Confira e toque Continuar."* O segundo segue. Se o operador
   digitou por cima, ele já conferiu, e o aviso não aparece.
3. **O digitado antes de "Buscar paciente" sobrevive à escolha** — só o que
   MUDOU em relação ao que o formulário mostrou ao abrir (campo intocado ainda é
   o valor do paciente anterior e tem de ceder). Cadastro novo, Voltar e
   Continuar descartam esse digitado.
4. **"Voltar" continua sendo cancelar**: o digitado não sobrevive a ele. Não
   mudei — é a semântica de voltar.

**Não muda:** o formato do arquivo, e a regra de que paciente é derivado dos
exames (paciente sem exame ainda não existe depois de reiniciar).

### Verificação

| o que | resultado |
|---|---|
| bateria | **877 ok / 0 falhas** (+11 de persistência; dois casos antigos que travavam o zero foram reescritos) |
| captura nova, tela 38 do tour | paciente trazido pela busca com 72 kg / 161 cm e o aviso com a data |
| firmware do U5 | compila e liga |

**Três sabotagens, uma por vez:**

| sabotagem | reprovaram |
|---|---|
| o cabeçalho do exame NÃO salva o peso ("se o dado não for salvo") | 6 — gravação, recarga, campos, aviso, sem-digitar |
| a busca volta a ZERAR peso e altura (a regra antiga) | 7 |
| "Buscar paciente" não guarda o digitado | as 2 do digitado-antes-de-buscar, e só elas |

> **O primeiro controle negativo pegou uma fraqueza do meu teste:** com o nome
> fixo "Persiste Silva", a sabotagem de não salvar o peso derrubou só 1
> checagem — a busca achava exames de RODADAS ANTERIORES, gravados certo, na
> pasta de dados que sobrevive entre execuções. Agora o nome é único por rodada
> e o exame é apagado no fim; aí a mesma sabotagem derrubou 6.

---

## 🟣 A CURVA DE RQ GANHOU COR PRÓPRIA (21/09/2026)

> O Thiago aprovou as decisões dos diálogos e da vista larga, e pediu, **antes
> de qualquer empacotamento** (o ZIP 1.0.11 não foi gerado), para trocar a cor
> da curva "verde" do gráfico de RQ/EE: ela conflitava com o status de
> normalidade (`OK`) e com a curva de VO₂. Três critérios: nada de
> vermelho/magenta nem âmbar/amarelo (IEC 60601-1-8); separar da outra curva
> do gráfico, inclusive em protanopia e deuteranopia; e contraste ≥ 3:1 sobre
> fundo e painel nos três temas.

### O defeito, medido antes de mexer

| tema | RQ era | ΔE ao VO₂ | ΔE ao OK | pior ΔE ao EE (qualquer visão) |
|---|---|---|---|---|
| Ardósia | `#18a898` (o ACCENT) | **0,0** | 6,2 | 12,8 (tritan) |
| Claro | `#107868` | **0,0** | **2,6** | 10,1 (tritan) |
| Alto Contraste | `#20c0a8` | **0,0** | 12,5 | 6,6 (tritan) |

### A escolha: violeta, papel novo `CURVE_RQ`

| tema | cor | contraste mín. | ΔE ao EE normal / prot / deut / trit | ao VO₂ | ao OK |
|---|---|---|---|---|---|
| Ardósia | `#d8b4f8` lavanda | 9,58 | 34,7 / 21,5 / 26,4 / 48,8 | 19,7 | 40,8 |
| Claro | `#7810f8` violeta | 4,71 | 20,0 / 18,5 / 17,7 / 22,4 | 25,2 | 26,4 |
| Alto Contraste | `#e8d8f8` lilás | 14,31 | 32,6 / 15,6 / 20,7 / 44,9 | 16,6 | 38,0 |

Matiz 266–273° nos três (fora do vermelho/magenta e do âmbar), na grade RGB565,
com a cor **como o painel mostra**. O contraste pedido era 3:1; os três passam
de **4,5:1**, porque a legenda "RQ" é escrita na cor da curva e é texto. É
também a cor que o desenho do William já dava ao RQ. Aplicada no gráfico pequeno
da monitoração e no ampliado — a mesma grandeza não troca de cor ao ampliar.

**Como foi escolhida**: `tools/cor-de-curva.py --busca` varre a grade do
painel, lendo a paleta direto de `mdiTheme.c`; ΔE 2000 entre cores simuladas
(Machado 2009, severidade 1,0). `--confere` aplica as regras; `--prova` é o
controle negativo (vermelho de alarme × verde de OK cai de 68,6 para 10,7 em
deuteranopia).

### ⚠️ Dois limites, e o que eles pedem de você

1. **Alto Contraste: o lilás parece quase branco na tela.** É o único violeta
   que separa do EE em daltonismo mantendo a legenda legível, porque lá o EE é
   um azul CLARO (`#58a8d8`): violeta médio fica na mesma claridade dele e, em
   deuteranopia, vira azul. Opções: (a) ficar assim; (b) violeta de verdade
   (`#8860f0`), com separação em deuteranopia caindo para 13,5; (c) escurecer o
   azul do EE nesse tema, que libera espaço — mas mexe numa cor usada em outros
   lugares.
2. **O piso de separação com daltonismo é 15, não 20.** Em visão normal os
   três passam de 20; simulado, o Alto Contraste chega a 15,6 pelo motivo acima.
   O 15 está na bateria como trava contra piorar, com a justificativa escrita.

### Verificação

| o que | resultado |
|---|---|
| bateria | **866 ok / 0 falhas** (+9: três travas de valor e seis de critério) |
| as contas da bateria (C++) × da ferramenta (Python) | iguais até a 1ª casa: 4,71 · 20,0 · 15,6 · 16,6 · 10,7 |
| sabotagem 1: o teal antigo de volta no Ardósia | 4 reprovações — matiz, EE em daltonismo (12,8), **VO₂ 0,0** e a trava |
| sabotagem 2: violeta `#8860f0` no Alto Contraste | reprovam SÓ a separação com daltonismo (13,5) e a trava; matiz e contraste passam |
| capturas nos três temas | 37 telas cada, com `HM_BL_THEME` |

As duas sabotagens foram **uma por vez** — a lição do resumo diário.

> Os testes desta rodada usaram uma cópia do executável (`QtLvglW.exe`) e dados
> isolados (`HM_BL_EXAMS` numa pasta de rascunho): às 20:33 havia um
> `QtLvgl.exe` aberto que não era meu, e o simulador guarda exames e ajustes
> na mesma pasta que a bateria mexe.

---

## 🖼️ AS OUTRAS QUATRO TELAS DO WILLIAM (21/09/2026)

> Mensagem do William, repassada pelo Thiago: *"O Paulo aprovou as telas que
> montei para alguns alinhamentos de espaçamentos, tipografia e cores"*, com
> cinco imagens. Três já estavam no repositório (idênticas, diferença só de
> recompressão do JPEG); duas eram novas e entraram em
> `HM_BL/Docs/desenho-william/` como `04-resumo-diario.jpg` e
> `05-nota-do-evento.jpg`. *"Já fizemos a primeira, certo? Vamos fazer as
> outras."*

### O que foi feito, e quanto ficou do desenho

| tela | o que mudou | medida (`tools/fidelidade-desenho.py`) |
|---|---|---|
| **01 monitoração larga** | segundo arranjo da MESMA tela: coluna da direita recolhida, gráficos na largura toda com os dois do mesmo tamanho, REE e RQ em pílulas na linha do paciente, estado + cronômetro no canto do gráfico | pílula de REE a **1 px** |
| **03 apagar exame** | cartão com nome e três campos (data e hora, tipo, duração), faixa âmbar sólida, dois botões iguais | caixa **1 px**, botão **2 px**, faixa **3 px** |
| **04 Resumo diário** | o painel do botão Info virou diálogo: seletor de data, linha do paciente, linha do tempo, blocos de gasto energético, exame e qualidade | laterais e base **≤ 2 px**; topo 19 px abaixo (barra acesa) |
| **05 Nota do evento** | véu, ícone, dica, campo, "Sem nota"/"Anotar" iguais; abre SEM teclado | caixa **exata**, botão verde **1 px** |
| **02 (ajuste)** | bloco do paciente desceu ao y do desenho (`PAT_H` 46 → 58); "Iniciar gravação" escuro com o ponto vermelho do desenho | — |

### Três coisas novas que não são só visual

1. **`examDaily.c` — o resumo por dia.** O seletor de data do desenho não podia
   ser enfeite. O módulo acumula cada amostra no MESMO instante em que ela é
   gravada no arquivo (e só se a gravação deu certo), agrupada pela data LOCAL:
   média do REE das amostras válidas, marcadores, tempo coberto, fração estável
   pelo critério da própria tela. Relógio sem hora vira "Dia 1", "Dia 2" — data
   não se inventa. Não relê o arquivo (1,5 MB num exame de quatro dias). Custo:
   992 bytes de RAM. **Não sobrevive a reinício e não lê exame antigo.**
2. **Papel de cor `ON_WARN`** (16 papéis agora): tinta sobre o âmbar. Preta no
   ardósia e no contraste (8,18:1), quase branca no claro (5,35:1). Entrou com
   trava na bateria e no par de contraste, como os outros três do A-04.
3. **A nota do predito nomeia a equação escolhida.** O texto antigo escrevia
   "Harris-Benedict" fixo desde antes de existirem seis equações selecionáveis
   — com Mifflin escolhida, o painel nomeava a errada. Achado de passagem.

### Mudança de COMPORTAMENTO, para o Thiago saber

- **A Nota do evento abre sem teclado**, como no desenho. Quem vai digitar paga
  um toque a mais (no campo); quem não vai decide "Sem nota" sem meia tela de
  teclas por cima. Tocando no campo, o teclado sobe e o painel sobe junto,
  inteiro acima dele. Até hoje o teclado subia junto — é reversível se preferir.
- **A vista larga se abre tocando no cartão de REE ou de RQ**, e volta tocando
  numa pílula. O desenho não diz como se chega nela; a escolha é minha, e o toque
  nos gráficos continua abrindo o gráfico ampliado nas duas vistas. Alternativa
  óbvia: um botão na barra de status — que durante alarme não tem folga.
- **Os três diálogos e a nota têm véu** sobre a página (não sobre a barra): o
  toque atrás dele não chega mais nos gráficos. Antes a nota não era modal.

### Verificação

| o que | resultado |
|---|---|
| bateria | **857 ok / 0 falhas** (825 → 857: ON_WARN 4, nota 3, resumo diário 18, vista larga 7) |
| toque real `--barra` (ampliado) | resumo abre 15,0%, lista do seletor abre e fecha 1,8%/1,8%, Fechar 15,0%, cartão → larga 12,9%, pílula → painel 12,9%, casa 21,3%, fora dela 0,0% |
| toque real `--nota` (modo novo) | campo sobe o teclado 17,9%, "Anotar" fecha 16,1% — e a faixa diz "Nota registrada" |
| `--widgets` | 6 de 6 |
| firmware do U5 | compila e liga: +7,8 KB de código, +1,1 KB de RAM |
| `tinta-sobre-preenchimento.py` | limpo |

**Controles negativos**, um por afirmação que não se vê na tela:

| sabotagem | o que reprovou |
|---|---|
| resumo usando a data UTC em vez da local | 4 checagens (os dois dias viram um) |
| média somando as amostras inválidas | 4 checagens (módulo e tela) |
| faixa de estado clicável dentro do gráfico, na larga | "o toque sobre o estado chega no gráfico" |
| medidor: desenho deslocado 12 px / captura deslocada 12 px | as duas caixas acusaram 12 |

> **As duas primeiras sabotagens juntas esconderam uma à outra**: com a data
> errada os dois dias viraram um, e as checagens de média, que estão dentro de
> "se há dois dias", nem rodaram. A de média só foi provada rodando sozinha.

### ⚠️ Build: o qmake de novo

`examDaily.c` é arquivo novo em `App/`, que o `.pro` lista à mão — entrou na
lista e o qmake foi rodado de novo no diretório de build. O firmware pega
sozinho (o Makefile varre `App/`).

---

## 🖼️ A TELA 02 DO WILLIAM, IMPLEMENTADA (17/09/2026)

> *"vamos começar com essa tela"* — a de monitoração com gráficos à esquerda e
> painel de números à direita (`HM_BL/Docs/desenho-william/02-monitoracao-painel.jpg`).
> Duas decisões do Thiago antes de começar: **Início/Abortar e Info na barra do
> topo**, e **só GORD e CARB** nos substratos.

### O que mudou de estrutura

| antes | agora |
|---|---|
| cabeçalho de 34 px com modo, estado e cronômetro | **linha de identificação** com nome, sexo, idade, altura e peso — só na largura dos gráficos |
| rodapé de 48 px com quatro botões | **sem rodapé**: Marcar/Gravar no pé da coluna direita, Início e Info na barra de status |
| grade de números em 416 px à direita, abaixo do cabeçalho | **coluna de 360 px** do alto ao pé, em seis faixas |
| faixa de qualidade sob os gráficos (2 arcos + barra empilhada de 3 segmentos) | **quatro arcos** na coluna: VO2, VCO2 (variação) e GORD, CARB (substratos) |
| REE com borda de acento | REE **preenchida** de acento, com tinta `COL_ON_ACCENT` (só ficou seguro depois do A-04) |
| gráfico de cima com 145 px de altura | **191 px** — os 82 px do cabeçalho e do rodapé voltaram para as curvas |

**Mecanismo novo, e é o que tinha risco:** `guiRegisterChrome(página, objeto,
onlyOnPage)` em `guiNav.c`. A barra de status é o único objeto que
`guiShowPage` nunca esconde — botão posto ali **sem dono** continuaria clicável
em todas as outras telas. São quatro registros: os dois botões e o rótulo do
modo aparecem só na monitoração; a identificação do paciente **sai** da barra
enquanto ela está na frente (senão o nome apareceria duas vezes, e por baixo do
botão de sair).

### Fidelidade, em número e não em opinião

Ferramenta nova: **`tools/fidelidade-desenho.py`**. Ela **não** compara pixel a
pixel — as duas imagens mostram pacientes, curvas e horários diferentes, então
a maior parte da divergência seria conteúdo. Mede a geometria dos blocos, a
partir do perfil de brilho (que sobrevive ao RGB565 e ao JPEG; cor não):

| medida | captura | desenho | diferença |
|---|---|---|---|
| início da coluna da direita | x=444 | x=440 | **4 px** |
| início do primeiro cartão | y=72 | y=57 | **15 px** |
| diferença média por bloco de 50x30 | — | — | 22,6 de 255 (quase tudo conteúdo) |

> **Controle negativo do medidor:** `--prova` compara o desenho com ele mesmo
> deslocado 20 px. Acusa 20 px na vertical e 0 na horizontal — ou seja, o
> detector enxerga. Sem isso, "bate com o desenho" poderia ser o script
> devolvendo sempre a mesma coisa.

Os 15 px são **uma faixa que o desenho não tem**: estado do exame e cronômetro.
O desenho traz o relógio de parede na barra, que não diz há quanto tempo o
paciente está sendo medido, e não tem onde dizer "SINAL RUIM" — que é o rótulo
que informa se os números ao lado valem alguma coisa.

### O que do desenho NÃO foi copiado, e por quê

1. **O arco "PROT 13"** — o aparelho não mede oxidação proteica. O aviso "n/d"
   não sumiu: passou para o painel de Info, porque dois arcos somando 100% sem
   essa frase se leem como "a energia veio só de gordura e carboidrato".
2. **"1.63 cm"** de altura — a tela escreve **170 cm**.
3. **"Gênero"** — a tela escreve **Sexo**, que é como a tela de cadastro chama o
   mesmo campo. Dois nomes para o mesmo dado no mesmo aparelho é pior que
   divergir do desenho.
4. **Eixo de tempo sob os gráficos** (0, 2:00, ... 10:00) — ficou de fora; a
   janela continua escrita na legenda ("10 min"). Não medido, não prometido.

### Verificação

| o que | resultado |
|---|---|
| bateria | **825 ok / 0 falhas** (819 + 6 novas, todas da barra) |
| toque REAL do Windows, modo novo `--barra` | info abre **12,0%**, fecha **12,0%**, casa sai **23,0%**, e fora da tela o mesmo ponto **0,0%** |
| `--widgets` (regressão dos controles) | 6 de 6 |
| firmware do STM32U5 | compila: 491.140 B de texto |
| capturas do tour | 35 telas, sem tela quebrada |

**Dois controles negativos**, porque um não bastava:

| sabotagem | o que a bateria disse |
|---|---|
| tirar o `guiRegisterChrome` dos dois botões | falharam as duas checagens de "o dedo chega no botão" (eles nascem escondidos e nunca aparecem) |
| ...e ainda fazê-los nascer VISÍVEIS | falharam as duas que importam: "fora da monitoração os dois botões somem" e "o mesmo ponto não chega em botão nenhum" |

O segundo é o que prova o caso: com a primeira sabotagem, a checagem do
vazamento passava **pelo motivo errado**.

### Dois defeitos meus, achados por medida e não por leitura

1. **"kcal/d" por cima de "predito indisponível"**: no rodapé do cartão as duas
   dividem a linha, e a frase tem 150 px num cartão de 168. A unidade subiu para
   debaixo do valor. *Apareceu na captura, não na conta.*
2. **O nome do paciente sumindo sem reticência**: `LV_LABEL_LONG_DOT` com altura
   automática **quebra a linha** em vez de cortar — "Demo Ventilador" virava
   "Demo", com o resto escondido embaixo. Altura fixa de uma linha resolve.

E um terceiro que era meu e não do código: o `--barra` acusou "o dedo não abre o
painel" com o dedo chegando **4 px ao lado** do botão. O alinhamento na barra é
relativo à área de CONTEÚDO dela, e o recuo empurra os botões 22 px adiante do
que o código pede: `LEFT_MID, 6` nasce em x=28. As coordenadas da ferramenta
agora são as **medidas**, e a bateria tira o ponto do próprio botão.

### ⚠️ Armadilha de build desta máquina

O `make` liga direto em `debug/QtLvgl.exe` e **isso falha calado**: o `ld` sai
com erro sem mensagem e deixa um arquivo do TAMANHO CERTO cheio de zeros, que o
Windows depois recusa com "arquivo corrompido e ilegível". Ligar com outro nome
e copiar por cima funciona sempre. Antes disso ainda foi preciso **rodar o
qmake de novo** no diretório de build: o Makefile era de 10/09 e não conhecia
`exames_usb.cpp` nem `usb_win.cpp` — 61 referências indefinidas que não apontam
o culpado (é a mesma lição do glob do qmake, já registrada).

---

## 🎨 AS TELAS DO WILLIAM, e a pergunta dos 100% (17/09/2026)

> *"Essa é uma das telas que o William [fez]; veja as diferenças e analise se é
> possível executar com 100% de fidelidade."* Três telas, em
> **`HM_BL/Docs/desenho-william/`** — com um LEIA-ME próprio, porque anexo de
> conversa se perde. **Nada foi implementado** — naquele dia. *Atualizado em
> 21/09/2026: as cinco estão implementadas e medidas; ver as duas seções acima.*

**Resposta: visualmente equivalente sim, pixel a pixel não**, por três motivos
que foram medidos e não estimados:

| motivo | medida |
|---|---|
| o painel é RGB565 | as cores do desenho andam até **7 níveis** ao chegar na tela: `#161616` vira `#101410` |
| a tipografia não é a do aparelho | hoje é um subconjunto da Ubuntu com os ícones dentro; tamanho novo é uma linha (`Fonts/tt_font.c`), família nova exige o arquivo, licença e cobertura de acentos |
| suavização de borda | a ferramenta de desenho e a LVGL suavizam texto de jeitos diferentes |

**A favor:** as três telas são **800×480**, a resolução exata do painel — não há
reinterpretação de tamanho. E quase tudo que elas usam já existe montado: cartão
arredondado, gráfico com escala dos dois lados, arco com número dentro, diálogo
modal com fundo escurecido, e os ícones de lixeira, casa e alerta.

**Único item com custo de CPU:** a sombra desfocada atrás do cartão do diálogo.
A LVGL faz; com ~30 fps já relatados na placa, é para medir com `g_perf` antes de
prometer.

### ⚠️ Três coisas do desenho que não devem ser copiadas

1. **"PROT 13"** — o aparelho não mede oxidação proteica (exige nitrogênio
   urinário de 24 h) e a tela de hoje mostra "n/d" de propósito. Número ali é
   medida inventada.
2. **"1.63 cm"** de altura — são 163 cm.
3. **"10 minutos" com o eixo até 20:00** numa tela e até 10:00 na outra, com o
   mesmo rótulo.

### Proposta — superada

*O Thiago pediu a tela 02 em 17/09 e as outras quatro em 21/09; a medida foi
feita, com ferramenta própria (`tools/fidelidade-desenho.py`).* O texto original:

Implementar **uma** tela — o diálogo de apagar, que é a menor e já existe —,
capturar por `HM_BL_SHOTS` e comparar com o JPEG por diferença de imagem. Aí
"fidelidade" vira percentual em vez de opinião.

---

## 📦 PACOTE 1.0.10 (17/09/2026)

**`C:/dev/MetabolixM1_simulador_v1.0.10.zip`** — 16,0 MB, 23 arquivos, SHA-1
`07895fce920d71bae99129dcef531946aaf5b19c`. `MetabolixM1.exe` SHA-1
`7bccef12615c256a4b68ca35cbd9c609410a3f88`, idêntico ao build release de
`2860440`. A 1.0.9 foi para a Lixeira, conferida antes pelo SHA-1.

**Muda uma coisa só:** arrastar o gráfico ampliado para ver o passado funciona
começando em qualquer ponto da área — inclusive sobre os números da escala, onde
antes não acontecia nada. O LEIA-ME passou a dizer o sentido (direita = passado,
esquerda = volta ao vivo), que o botão AO VIVO devolve de uma vez, que a ENERGIA
não tem arrasto, e que para exame longo o botão de janela responde melhor.

| verificado na cópia extraída pelo Explorer, sem Qt no PATH | resultado |
|---|---|
| arquivos | 23 de 23 |
| bateria, pasta de exames vazia | **819 ok / 0 falhas**, sem `lv_assert.txt` |
| bateria, arquivo deste computador | **819 ok / 0 falhas**, sem `lv_assert.txt` |
| toque padrão | 6 de 6 em mouse e toque de 10/80/150 ms e duplo; 7 cliques aceitos, 30 do toque descartados |
| `--arrasto` | dedo 74,5%, mouse 74,5%, faixa da escala 74,6% |
| `--usb` | 6 de 6 |

---

## 🖐️ O ARRASTO SÓ PEGAVA DENTRO DO GRÁFICO (17/09/2026)

> Continuação do relato. O Thiago insistiu: *"o zip 1.0.9 não está arrastando
> mesmo já tendo pontos do passado, pelo menos com o mouse; para a direita não
> vai, só para cima e para baixo para trocar de gráfico"*.

**O que eu media estava certo, e mesmo assim faltava caso.** No pacote 1.0.9, na
tela ampliada, o arrasto anda no tempo — medido com o dedo **e com o mouse**
(74,5% da região do botão AO VIVO muda nos dois). O que não andava:

| onde o dedo começa | antes | agora |
|---|---|---|
| dentro do retângulo do gráfico | anda | anda |
| na **faixa dos números** (46 px à esquerda), na legenda, na margem | **nada** | anda |
| no gráfico de **energia acumulada** (4º) | nada | **continua nada**, de propósito |

> ⚠️ **CORREÇÃO, no mesmo dia: a zona morta é real, mas NÃO ficou provado que
> era ela que o Thiago encontrou.** Ele retestou o 1.0.9 e conseguiu arrastar
> ("era algum erro meu"). O que está medido é só isto: começando sobre os
> números, o 1.0.9 não anda (0,0%) e depois da correção anda (74,6%). Se foi
> essa a causa do relato, ou o gráfico de energia, ou outra coisa, não se sabe —
> e eu tinha escrito "achei o defeito, você estava certo", que afirma causa sem
> ter medido. A correção continua valendo pelo que ela é: um lugar da tela que
> não respondia ao dedo e agora responde.

O press na faixa caía no objeto da **escala**, que fica por cima do tile e não
repassa evento. Duas linhas: o arrasto passou a ser ligado ao **tile** inteiro
(t0, t1, t2), e a escala deixou de ser clicável — ela é decoração.

**A energia fica de fora porque `fillFromFile()` não a reconstrói**: a curva dela
é acumulada desde o início do exame, e não lida do arquivo. Arrastar ali moveria
a janela sem mover a curva, que é pior que não arrastar.

### Verificação

| o que | resultado |
|---|---|
| bateria | **819 ok / 0 falhas**, sem mudança de contagem |
| toque real `--arrasto` (modo ganhou duas fases) | dedo **74,6%**, mouse **74,5%**, faixa da escala **74,6%** — o botão AO VIVO aparece nos três |
| a faixa da escala, antes da correção | **0,0%** — reproduzido antes de consertar |
| `--widgets` (regressão do gesto vertical) | 6 de 6, inclusive "arrastar para cima troca de gráfico" |

> O critério do modo era "a curva mudou mais que a deriva". **Não serve**: com o
> exame gravando a curva anda sozinha, e os dois números ficam da mesma ordem —
> na mesma rodada ele passou e falhou. Quem decide é o botão AO VIVO, que só
> existe fora do agora. A deriva ficou no relatório como informação.

---

## 🔍 "NÃO CONSIGO PUXAR O GRÁFICO PARA VER O PASSADO" (17/09/2026)

> O Thiago, no gráfico ampliado e com gravação em curso. A bateria dizia que o
> arrasto funciona — mas ela chama `calChartsPanForTest()`, que é a CONTA. O
> caminho do dedo, que passa pelo `lv_indev`, não tinha teste nenhum.

**O arrasto funciona pelo dedo.** Provado com toque real do Windows
(`toque-real-windows.py --arrasto`, modo novo): partindo do agora, um arrasto de
300 px para a direita tira a janela do agora — o botão **AO VIVO** aparece (74,5%
daquela região muda) e a curva muda 1,5% contra **0,0%** de deriva medida sem
tocar. Instrumentando o gráfico, chegam `PRESSED`, 24 × `PRESSING`, `RELEASED`:
nada é sequestrado por rolagem.

### Três vezes em que eu "achei o defeito" e o defeito era meu

| o que eu vi | o que era |
|---|---|
| "arrastei e nada mudou (0,0%)" | eu estava na tela de **calibração**: mandei 29 PageDown a 0,35 s e o app ficou para trás. A foto do fim do teste mostrou a tela errada |
| "a curva mudou 3,9%, então funciona" | era o exame **correndo**: gravando, a curva anda sozinha. Sem medir a deriva, esse número não diz nada |
| "o botão AO VIVO não aparece (0,0%)" | eu fotografava a **barra de estado**: a página dos gráficos começa em y=40, e o botão está em y=44, não em y=4 |

E a quarta: cheguei à tela com a janela já em `viewBack=88`, no começo do exame,
e arrastei **para o passado**. Não se move — corretamente. O modo `--arrasto`
agora toca em AO VIVO antes de medir, confere a tela pelo log do app e mede a
deriva. As três armadilhas estão escritas no cabeçalho dele.

### O que sobra, e é de uso

1. **Arrastar para a ESQUERDA no agora não faz nada** — e não avisa. A janela já
   está no presente; o gesto natural de quem quer "puxar o que passou" pode ser
   esse, e a tela fica muda. Quem arrasta para a **direita** traz o passado.
2. **Abrir o gráfico ampliado não volta para o agora.** `loadCalChartsScreen()`
   mantém o `viewBack` de antes; só o botão AO VIVO devolve. Quem deixou a janela
   no passado, saiu e voltou, encontra a tela parada no passado — parecendo
   travada.

Nenhuma das duas foi mexida: são decisões de interface, e o aparelho é clínico.
Direções possíveis, para decidir: aceitar o arrasto nos dois sentidos com um
aviso curto quando não há para onde ir; voltar ao agora ao abrir a tela; ou uma
alça visível dizendo que dá para arrastar.

---

## 📦 PACOTE 1.0.9 (17/09/2026)

> O Thiago: *"gera com a 1b e o pendrive em qualquer usb o simulador já acharia
> sozinho os exames"*. A tela inicial 1b, que era prova visual, **entra no pacote
> por decisão dele**.

**`C:/dev/MetabolixM1_simulador_v1.0.9.zip`** — 16,0 MB, 23 arquivos, SHA-1
`a22c424bb3075f15ea4b9bac04c420f1d27311f9`. `MetabolixM1.exe` SHA-1
`56f8518cc1b3fbfbc3b7a945eee0c12374926a7e`, idêntico ao build release de
`3b30e14`; o LEIA-ME é o de `f64b7f9`. A 1.0.8 foi para a **Lixeira** (recuperável),
não apagada de vez.

**O que tem de novo:** tela inicial 1b; o exame real em loop; exames do pendrive
(em qualquer USB — ver a nota na seção abaixo); contraste do tema claro (A-04/A-03).
E a pasta **`exemplo-pendrive/METABOLIX/`** com o exame embutido em CSV, para
experimentar o fluxo no painel com um arquivo que se sabe bom.

### Verificação na cópia extraída

| o que | resultado |
|---|---|
| zip | magic `PK`; extraído pelo **Explorer** (`Shell.Application`), e não pelo `zipfile` que o criou: **23 de 23** |
| bateria, **sem Qt no PATH**, pasta de exames vazia | **819 ok / 0 falhas**, código 0, sem `lv_assert.txt` |
| bateria, sem Qt no PATH, arquivo de exames deste computador | **819 ok / 0 falhas**, código 0, sem `lv_assert.txt` |
| toque real, modo padrão | mouse e toque de 10/80/150 ms e duplo: **6 de 6** cada; **7** cliques de mouse aceitos (esperados 7), os 30 do toque descartados |
| toque real, `--usb` | **6 de 6** |
| toque real, `--saida` | **9 de 12** — ver abaixo |

> ⚠️ **As três checagens da SETA falharam, e não é regressão — mas também não
> ficou provado que a seta funciona na 1.0.9.**
>
> Falharam: "em tela cheia, mexer o mouse mostra a seta", "mexer o mouse de novo
> traz a seta" e "fora da tela cheia, a seta volta". As nove do gesto de saída e da
> moldura passaram.
>
> **Controle:** o pacote **1.0.8**, que passou 12 de 12 em 14/09, rodado logo em
> seguida na mesma máquina, falha **exatamente as mesmas três**. E o código da seta
> não mudou: entre `420cc37` (1.0.8) e agora, o `mainwindow.cpp` ganhou só o Ctrl+E.
>
> O que o arnês viu: `flags=2` (seta suprimida pelo Windows) e o movimento de mouse
> **sintético** não a devolve. Suspeita, não medida: as 30 injeções de toque do modo
> padrão, rodado antes, deixaram o Windows no "modo toque", que só sai com mouse de
> verdade. Em 14/09 a ordem ou o estado da máquina foi outro. Fica registrado como
> medida que depende do estado da sessão — a mesma instabilidade que o controle da
> 1.0.7 já tinha mostrado em 14/09.

### O que não foi testado

- **Pendrive, HD ou SSD USB de verdade**: não há nenhum nesta máquina. A consulta
  de barramento foi provada só pelo lado negativo (C: e D: respondem SATA e ficam
  de fora).
- **O painel da Advantech**: nada disto rodou lá. Nem a Reprodução Automática do
  Windows ao espetar o pendrive.
- A seta do mouse na 1.0.9, pelo motivo acima.

---

## 💾 EXAMES DO PENDRIVE NO SIMULADOR DA ADVANTECH (17/09/2026)

> O Thiago: *"no simulador da advantec espetar um pen-drive com exames em csv e
> poder selecionar para simular"*.

**Como fica.** Com o simulador aberto, espetar um pendrive (ou abrir o simulador
com ele espetado) abre, em até ~5 s, a lista **"Exames no pendrive"** por cima de
qualquer tela: o exame embutido, e cada `.csv` da raiz e da pasta `METABOLIX`. Um
toque escolhe; o exame começa da primeira amostra e as curvas recomeçam do zero.
Arquivo que não serve aparece apagado, com o motivo e a linha ("linha 3:
VO2_mLmin inválido"). No PC, `Ctrl+E` abre a lista — e abre mesmo sem pendrive,
só com o embutido: é o caminho de volta a ele, já que tirar o pendrive não para a
reprodução.

**Com gravação em curso a troca é recusada**, com a mensagem na lista. Trocar no
meio gravaria dois pacientes no mesmo exame.

### Os formatos aceitos

1. **O do loop** (o que o pai mandou): cabeçalho com nomes. Obrigatórias `FR_rpm`,
   `VE_Lmin`, `VO2_mLmin`, `VCO2_mLmin`. `FiO2_pct`/`FiCO2_pct` viram ar ambiente
   se faltarem; `FeO2_pct`/`FeCO2_pct` saem **por Haldane**, com as mesmas fórmulas
   da planilha, se faltarem as duas (uma só é recusada). `t_s` dá o passo pela
   **mediana** (sem ela, 10 s).
2. **O CSV que o próprio aparelho exporta** — reconhecido pela tabela "Tempo (s);…",
   passo em "Intervalo (s)". Sai com menos casas decimais que o original, então
   a reprodução de um exame exportado é aproximada.

Separador `;` com vírgula decimal, ou `,` com ponto. BOM do Excel e CRLF aceitos.
RQ, REE e substratos do arquivo são ignorados, como no loop.

### Como está feito

- **Só no simulador**: `Simulador/exames_usb.{h,cpp}` (leitura, lista, seletor) e
  `Simulador/usb_win.cpp` (unidades removíveis do Windows; arquivo próprio porque
  `<windows.h>` define macros que colidem com o LVGL). O firmware ganhou **uma**
  função, `calorimeterRestartHistory()`, documentada como "não chamar no firmware".
- **O exame embutido passa pelo mesmo leitor.** Dois leitores para o mesmo formato
  divergiriam no primeiro ajuste. Só o embutido derruba o simulador se estiver
  errado; arquivo de pendrive nunca derruba.
- **Detecção**: a cada 2 s, unidades `DRIVE_REMOVABLE` com mídia, mais as pastas de
  `HM_BL_USB` (que servem para usar no PC e para testar sem pendrive).
  **Ampliada no mesmo dia**, a pedido ("em qualquer usb ele já acharia sozinho"):
  entra também disco FIXO que esteja no **barramento USB** — HD/SSD externo e
  pendrive que se declara fixo —, perguntado ao disco por
  `IOCTL_STORAGE_QUERY_PROPERTY`; nunca a unidade do Windows. Nesta máquina a
  consulta responde **11 (SATA)** para C: e D:, igual ao `Get-Disk`, e as duas
  ficam de fora. O log registra, quando muda, por que cada unidade entrou ou não. Leitor de
  cartão vazio não abre a caixa "não há disco" por cima da tela cheia
  (`SetThreadErrorMode`). Desligada na captura e na bateria, que precisam ser
  determinísticas.
- Trocar de exame **não** reinicia o sequencial do sensor: `sensors.c` não vê quadro
  perdido nem enlace caindo.

### Verificação

| o que | resultado |
|---|---|
| bateria | **819 ok / 0 falhas** (eram 783; +36). Os 12 do loop continuam verdes depois de o embutido passar pelo leitor novo |
| leitura | os dois formatos, Haldane batendo com a planilha (16,63 e 4,25), vírgula e ponto, BOM+CRLF+colunas fora de ordem, seis arquivos ruins recusados com a linha certa |
| troca | amostra 1 no quadro seguinte; passo de 30 s respeitado (60 quadros); volta ao embutido |
| seletor, pelo caminho real do toque (`lv_indev_search_obj`) | a linha recebe o dedo; fora do painel, o **fundo** recebe — o toque não atravessa para a tela de baixo |
| **5 contra-provas**, uma por vez | tirar o zeramento da história, tirar o bloqueio da gravação, fundo sem clique, Haldane sem FiCO2, média no lugar da mediana: **cada uma derrubou exatamente o seu caso, e só ele** |
| **toque real do Windows** (`toque-real-windows.py --usb`) | **6 de 6**: a lista abre sozinha; toque no CSV ruim não troca nem fecha; **um** toque no bom troca e fecha. Posições das linhas lidas do log do app |

> ⚠️ **Não testado com um pendrive de verdade.** A pasta de mentira entra por
> `HM_BL_USB`; a detecção da unidade removível (`usb_win.cpp`) compilou e roda a
> cada 2 s nesta máquina sem pendrive, mas nunca viu um. Também não foi visto o que
> a Reprodução Automática do Windows faz por cima da tela cheia — o LEIA-ME do
> pacote manda desligá-la. E nada disto rodou no painel da Advantech.

### O que ficou para decidir

- ~~**Pacote.** O pacote 1.0.9 levaria junto a **tela inicial 1b**, que foi feita
  "para ver como ficaria" e não foi aprovada. Não gerei: é preciso decidir se vai
  com ela ou se ela sai do pacote.~~ **Decidido no mesmo dia: vai com a 1b** — ver
  a seção do pacote 1.0.9, acima.
- O aviso "Simulando: …" aparece por 3,5 s sobre o rodapé da tela inicial,
  cobrindo a idade da calibração. Não recebe toque.

---

## 📈 O SIMULADOR REPRODUZ UM EXAME REAL EM LOOP (17/09/2026)

> O pai do Thiago mandou uma planilha e um CSV: *"agora preciso te mandar um
> arquivo com dados mais reais que aqueles, pra ter umas curvas mais corretas de
> alguns minutos e dai tu fica lendo em loop"*.

**O que é o arquivo.** Um exame real do HandyMET, em respiração espontânea e ar
ambiente: **106 amostras de 10 s**, 17 min 40 s. Paciente masculino, 30 anos,
97 kg, 183 cm. As entradas são FR, VE, VO2 e VCO2; o resto sai por fórmula
(Haldane para VI e frações expiradas, Weir abreviada, Frayn sem proteína). As
seis últimas amostras foram ajustadas na origem para a volta ao início não dar
degrau.

> 🔒 O repositório é privado, e ainda assim só entrou o CSV, que tem apenas
> números: `Simulador/dados/simulador_loop.csv`, idêntico ao enviado (SHA-1
> `d745ccdb`). A planilha, que traz o nome do arquivo de origem e a data do
> exame, ficou **fora** do repositório.

### Os dados foram conferidos antes de entrar

| o que | resultado |
|---|---|
| CSV x planilha, célula a célula | 11 divergências em 1.696 células, **todas** nas linhas da rampa (102 a 106): o CSV foi calculado com VO2 sem arredondar (443,333…), a planilha guarda 443,3. Arredondamento |
| fórmulas da planilha, recalculadas | fecham em **zero** |
| Haldane de volta (VI·FiO2 − VE·FeO2 = VO2) | fecha em 3·10⁻¹³ |
| REE que a **aplicação** calcula das mesmas entradas (`sensors.c`) | igual ao da planilha, **0,00 kcal/d** de diferença |

### Como entrou

- **Recurso do Qt** (`Simulador/dados.qrc`), compilado dentro do executável, e não
  arquivo ao lado do `.exe`: o pacote é copiado de máquina em máquina, e um CSV
  esquecido deixaria o simulador sem dados sem ninguém perceber.
- O backend em `sim_stubs.cpp` lê as colunas **pelo nome** (a planilha tem outra
  ordem que o CSV) e confere cada campo; qualquer coisa fora do lugar para o
  simulador com mensagem, em vez de seguir com zeros.
- **Só entra o que o MAG4 entrega no quadro**: FR, VE, VO2, VCO2, FiO2, FeO2,
  FeCO2. RQ, REE e substratos o CSV também traz prontos, e **não** entram: no
  aparelho quem os calcula é a aplicação, e copiá-los esconderia justamente a
  diferença de método dos substratos (abaixo).
- VT não existe no arquivo: sai como VE/FR, que é o volume corrente **médio**.
- O tempo é o das chamadas, não o do relógio: cada quadro vale 500 ms, 20 quadros
  = 1 linha = 10 s.
- As capturas das telas 2 e 3 deixaram de usar `calorimeterSeedTrend()` — uma
  rampa suave calculada do valor do instante — e passaram a **avançar 10 minutos
  do exame pelo caminho de verdade** (sensor + tarefa da tela). A função da rampa
  ficou sem chamador e foi removida.
- A gravação de demonstração (`HM_BL_EXAM_CSV`) marcava "estável" a partir da 19ª
  amostra, escrito à mão. Passou a usar a regra do aparelho.

### ⚠️ Três achados que a senoide escondia

**1. Pela regra do aparelho, este exame NUNCA fica estável.** A regra
(`calorimeter.c`): 5 minutos com CV de VO2 **e** VCO2 até 10%, sobre leituras a
cada 500 ms. Das 106 janelas de 5 minutos deste exame, **nenhuma** passa; a melhor
tem CV de 11,9% e 12,1%. Se o CV fosse calculado sobre **médias de 1 minuto** — uma
convenção que também existe — passariam **72 de 106**. Qual convenção vale é
decisão clínica, e não foi mexida. Na tela: "estável: não" o exame inteiro e os
dois arcos em âmbar.

**2. Os substratos são calculados por outro método que o da planilha.** A
planilha usa Frayn (gramas) e converte em energia com 4,18 e 9,46 kcal/g. A
aplicação (`updateSubstrates`, `calorimeter.c`) interpola o RQ em linha reta entre
0,707 e 1,000. Com as mesmas entradas, a aplicação dá **em média 3,9 pontos a
menos** de carboidrato; em 88 das 106 amostras a diferença é de 3 pontos ou mais,
e chega a 5,4 (RQ 0,829: aplicação 41%, planilha 46,4%). Nenhum caso da bateria
afirma que batem. É decisão de método para a equipe clínica.

**3. O eixo do gráfico corta o exame.** O gráfico de VO2/VCO2 vai de 100 a 400
**de propósito**, com um comentário dizendo que em UTI o VO2 fica entre ~150 e
~350 mL/min. Este paciente (97 kg, espontâneo) passa disso: **10 de 106** amostras
de VO2 acima de 400 (até 486,7), **4** de VCO2 (até 450), e **7** de REE acima do
teto de 3.000 kcal/d (até 3.479). Os picos encostam na borda. O número exato
continua certo na célula. A premissa do comentário é que não vale para todo
paciente — decisão de desenho, não foi mexida.

### Verificação

| o que | resultado |
|---|---|
| bateria | **783 ok / 0 falhas** (eram 771; +12 casos do loop, e nenhum caso antigo dependia do gerador) |
| valores dos casos | escritos **à mão** a partir do CSV, não lidos dele |
| contra-prova: 19 quadros por linha em vez de 20 | reprova **exatamente** os 3 casos previstos antes de rodar; o "21º quadro chega à linha 2" continua passando, como devia |
| contra-prova: travar na última linha em vez de recomeçar | reprova **só** o caso da volta |
| gravação de demonstração exportada | **180 de 180** amostras iguais ao arquivo (amostra i = linha i mod 106); 0 marcadas estáveis; marcador em 600 s |
| capturas | 35 telas; telas 2 e 3 com 10 min reais; gráficos ampliados de gases e FiO2 cheios |

> 🔍 **Na conferência das 180 amostras, sete pareceram divergir, e o erro era meu.**
> Todas caem exatamente no meio: VT de 612,5 mL, VE de 7,35 L/min. O C arredonda
> 612,5 para 613 (para longe do zero); o `round()` do Python arredonda para o par
> (612). A exportação estava certa.

### O que NÃO foi mexido

- **O demo do firmware** (`HM_BL/Core/Src/demo_backends.c`) continua com o gerador
  dele: está na lista do que não se sobrescreve. Se o Ricardo precisar dos dados
  reais na placa, é outra conversa.
- **O paciente de demonstração** continua "Demo Ventilador", 80 kg, 170 cm, e o
  modo padrão continua Ventilador. O LEIA-ME do pacote agora orienta a escolher
  "Espontâneo" e preencher o paciente do exame.
- **Nenhum pacote novo foi gerado.** O LEIA-ME do pacote já descreve os dados
  reais; a seção "o que mudou" entra quando sair a próxima versão.

---

## 🎨 A-04 FECHADO, e o A-03 junto — e a auditoria estava certa (16/09/2026)

> *"fecha o A-04 nos 8 lugares tbm"*. Eram **15**. E no caminho apareceu que os
> números que EU vinha calculando estavam errados, e os da auditoria, certos.

Depois do desenho 1b criar o papel `T_ON_ACCENT`, os lugares antigos continuavam
com `COL_BG_APP` como tinta sobre cor sólida. Agora não resta nenhum, e a lista
de papéis de cor foi de doze para quinze: `T_ON_ACCENT`, `T_ON_OK`, `T_ON_ALARM`.

### Os três papéis, medidos como o painel mostra

| preenchimento | ardósia | claro | contraste | antes (pior) | depois (pior) |
|---|---|---|---|---|---|
| `ACCENT` | `#000000` 7,27 | `#f8fcf8` 5,29 | `#000000` 9,47 | 3,98 | **5,29** |
| `OK` | `#000000` 6,13 | `#f8fcf8` 5,45 | `#000000` 6,13 | 4,11 | **5,45** |
| `ALARM` | `#f8fcf8` 4,94 | `#f8fcf8` 4,94 | `#000000` 5,95 | 3,72 | **4,94** |

O `ALARM` é o que tem menos folga: 4,94 é o melhor que aquele vermelho aceita
com qualquer tinta da grade RGB565. Abrir mais exigiria mexer no `COL_ALARM`, que
é cor normativa e não se mexe sem decisão de projeto.

**O A-03 fechou junto porque é o mesmo botão.** "Apagar exame" (`examList.c:444`)
é o sítio de `ALARM` do A-04. No ardósia, o tema que vai para a placa, foi de
**3,97** para **4,94**.

### Eram 15 sítios, e não 8

| onde | preenchimento | por que não estava na conta |
|---|---|---|
| Iniciar gravação, Iniciar teste, Ao vivo, Melhores, rolete e lista selecionados | `ACCENT` | estavam |
| Anotar | `OK` | estava |
| Apagar exame | `ALARM` | estava (e é o A-03) |
| Exportar, na lista de exames | `ACCENT` | não listado |
| botão primário de `testFlow.c` | `ACCENT` | não listado |
| 4 alternâncias: Ventilador/Espontâneo, Pontual/Contínuo | `ACCENT` | **quebradas em duas linhas** |
| **ícone** do botão de gravar | `ACCENT` | pintado por `footerIcon()`, não por `text_color` |

Os quatro pares escaparam do meu primeiro `grep` porque o `text_color(` está numa
linha e o `COL_BG_APP` na seguinte. O ícone escapou porque eu procurava
`text_color`. O comentário da função dele dizia, textualmente, *"o escuro sobre
o botao de acento"* — a suposição do ardósia, escrita no código.

### Os números: eu medi a tabela, a auditoria mediu a tela

Refazendo a conta, o "Apagar exame" no ardósia deu **3,81**, e a auditoria dizia
**3,97**. Em vez de anotar "não sei explicar", fui ler os **pixels** de uma
captura: **3,97**, ao decimal.

A causa: o painel tem 5 bits de R, 6 de G e 5 de B. Na volta para 8 bits a LVGL
replica os bits altos nos baixos, e o vermelho `#d02c28` da tabela chega ao olho
como `#d62c29`; a tinta `#f8fcf8` chega como `#ffffff`. Refeitos pelo painel, os
**nove** números "antes" da tabela do A-04 batem com a auditoria ao decimal
(6,79 · 3,98 · 9,47 · 5,73 · 4,11 · 6,13 · 3,97 · 3,72 · 5,95). Os imprecisos eram
os meus: medir a tabela erra até **0,31**.

**Consequência na bateria:** ela ganhou `comoOPainelMostra()` e
`contrastePainel()`, e os **seis** casos de contraste — os antigos de tinta sobre
fundo e os três novos de tinta sobre preenchimento — passaram a medir o que se
vê. Nenhum mudou de veredito (conferido antes de trocar: a varredura antiga passa
pelos dois métodos), mas os números que ela reporta agora são os da tela.

### A regra virou ferramenta, e não só asserção

A asserção trava os **valores** da paleta; ela não impede ninguém de escrever
`COL_BG_APP` num botão novo amanhã. Para isso existe
**`tools/tinta-sobre-preenchimento.py`**: varre os fontes de tela atrás de papel
de fundo dentro de chamada que pinta texto ou ícone, atravessando quebra de linha
de propósito. O `--prova` planta um sítio ruim, em duas linhas, e exige que o
detector o ache antes de reportar árvore limpa.

> A varredura de fontes ficou **fora** da bateria de propósito: a bateria roda
> também na cópia extraída do pacote, que não leva os fontes. Lá ela acusaria
> "não abriu" e reprovaria sem defeito nenhum.

### Verificação

| o que | resultado |
|---|---|
| bateria | **771 ok / 0 falhas** (eram 763: +6 travas de valor, +2 pares de contraste) |
| ferramenta contra o código **de antes** (tirado do git) | acha **15 de 15** |
| ferramenta contra o código de agora | **0** |
| controle da ferramenta (`--prova`) | acha o sítio plantado em duas linhas |
| **contra-prova** na paleta: `ARDOSIA_ON_ALARM` de volta ao escuro | reprova em 2 casos — refeita DEPOIS de a asserção passar a medir o painel |
| pixels de captura, "Apagar", claro | antes **3,72**, depois **4,94** — iguais à asserção |
| pixels de captura, "Apagar", ardósia | antes **3,97**, depois **4,94** |

### O que isto NÃO fechou

- **A-05** (mensagem de alarme na barra de status, 3,74 no ardósia) continua
  aberto: é `COL_ALARM` como texto sobre **fundo**, não tinta sobre
  preenchimento. Outro defeito, outra correção.
- Os comentários **mais antigos** de `mdiTheme.c` que citam contraste de texto
  sobre fundo (os do ALARM do claro e do contraste) foram calculados pela
  tabela e não foram refeitos. Erram na casa de décimos, não de veredito.
- **Nada disto rodou em placa.** No MCU o tema é sempre ardósia; lá a mudança
  que se vê é o "Apagar exame", de 3,97 para 4,94.

---

## 🧭 TELA INICIAL, DESENHO 1b — e o papel de cor que faltava (15/09/2026)

> O Thiago mandou o mockup **1b** ("coluna de destinos à esquerda · estado do
> aparelho à direita") e pediu: *"vamos implementar 1b para ver como ficaria"*.
>
> **É uma prova visual, não uma decisão.** Está em `main` porque é assim que se
> olha; desfazer é `git revert` do commit, e a tela anterior volta inteira.

**O que mudou.** Os três destinos deixaram de ficar lado a lado e empilham numa
coluna de 300 px à esquerda; o estado do aparelho, que era uma faixa de 72 px no
rodapé, virou um painel de 424×394 à direita, com quatro células de leitura, uma
linha e um botão. O título "Metabolix M1" saiu da página — já estava na
StatusBar, oito pixels acima, e repeti-lo custava 80 px de altura.

O que **não** mudou: os três destinos, o que cada um faz, o gesto de retomar
exame (agora o painel inteiro é que vira o botão) e os textos de estado que a
bateria lê por `calHomeStateLabel()`.

### ⚠ Três números do mockup não têm fonte no aparelho

O 1b pedia **"O2 ambiente 20,94"**, **"CO2 ambiente 0,04"**, **"Fluxo do
soprador 0,9 L/min"** e um carimbo **"autoteste 14:28"**. Fui procurar a fonte de
cada um:

| o mockup pede | existe no código? | o que entrou no lugar |
|---|---|---|
| O2 ambiente | **não** — o aparelho não mede ar ambiente | `hmbl.sensorData.FiO2`, rotulado "Oxigênio (O2)" |
| CO2 ambiente | **não** | `hmbl.sensorData.FeCO2`, rotulado "Gás carbônico (CO2)" |
| fluxo do soprador | **não** — não há leitura exposta | `hmbl.sensorData.VE`, rotulado "Fluxo" |
| autoteste 14:28 | **não** — não há autoteste com hora | a dica de estado, que existe |
| bateria 82% | **sim** | `hmbl.batt.soc` |
| 14 registros | **sim** | `examStoreCount()` |
| calibração há 6 h | **sim** | `calibrationLastEpoch()` |

`calFactorsRefO2()` devolve 20,94? **Não**: devolve a referência do CILINDRO de
calibração (nominal 16%, faixa 12–20,5). O 20,94 do mockup é o O2 do ar
atmosférico, que ninguém mede aqui. Escrever "ambiente" sobre uma leitura de
FiO2 seria inventar uma medida — que num aparelho médico é o defeito, não o
detalhe. Sem enlace do sensor as três células vão para `--`, e não para 0,0.

### O defeito que EU introduzi, e a medida que o pegou

O cartão "Novo exame" é preenchido com a cor de acento, e eu escolhi
`COL_BG_APP` como tinta, com este raciocínio: *o fundo do app é sempre o oposto
de luminância do acento, então o contraste se mantém nos três temas sem precisar
de cor por tema*. Escrevi isso no comentário da função, com ar de quem sabe.

Medi depois. **É falso no tema claro:**

> ⚠️ **Os números desta seção são da PALETA, e erram um pouco.** Foram
> calculados sobre os valores da tabela de cores; o painel mostra a cor
> expandida de RGB565, que é outra. Pelo painel o cartão errado dava **3,98**
> (e não 3,90), e a tinta certa dá **5,29** (e não 5,19). A conclusão não muda;
> o método mudou em 16/09 — ver a seção do A-04, acima.

| tema | acento | tinta `BG_APP` | contraste |
|---|---|---|---|
| ardósia | `#18a898` claro | `#080c10` escuro | 6,63 ✅ |
| **claro** | `#107868` **escuro** | `#d8dce0` **claro** | **3,90** ❌ |
| contraste | `#20c0a8` claro | `#000000` | 9,17 ✅ |

E a dica do cartão, que eu tinha posto a 70% de opacidade, caía para **3,38**.
Nada disso aparece na captura: o texto continua legível para quem já sabe o que
está escrito. Só a medida pega.

**A correção é um 13º papel de cor, `T_ON_ACCENT`** — a tinta que vai SOBRE
preenchimento de acento, uma por tema: `#000000` no ardósia (7,09), `#f8fcf8` no
claro (5,19), `#000000` no contraste (9,17). A dica deixou de ser apagada: o
máximo de opacidade que passa nos três temas é 90%, apagamento que ninguém
enxerga — a hierarquia fica com o tamanho, 28 px contra 16.

> 🔗 **Isto é exatamente o A-04.** A auditoria de 10/09 já se chamava "*Falta um
> papel de tinta sobre preenchimento*", já apontava os **8 lugares** onde
> `COL_BG_APP` é tinta sobre cor sólida (3,98 no claro), já propunha o nome
> `T_ON_ACCENT` e já dizia que "*o X-macro foi feito para isso*". Ela também
> apontava **um buraco na bateria**: a asserção de contraste conferia tinta
> sobre FUNDO, nunca sobre PREENCHIMENTO — "foi assim que os 3,98 passaram".
>
> O que esta rodada fez: criou o papel, fechou o buraco da bateria para o caso
> do acento, e usou o papel no cartão novo. O que ela **não** fez: trocar os 8
> lugares antigos. **O A-04 continua aberto.** Fechá-lo é uma linha em cada um
> dos 8, mais um `T_ON_ALARM` e um `T_ON_OK` para os outros dois preenchimentos
> (Anotar sobre OK, Apagar exame sobre ALARM).

### Verificação

| o que | resultado |
|---|---|
| bateria, depois da mudança | **763 ok / 0 falhas** (eram 759; entraram 3 travas de valor e 1 de contraste) |
| contraste tinta-sobre-acento, os três temas | pior caso **5,19** (piso 4,5) |
| **contra-prova**: devolver `CLARO_ON_ACCENT` ao valor errado | reprova em **2** casos, com **3,90** — o número calculado à mão antes de compilar |
| capturas | 36 telas × 3 temas, pelos pixels do LVGL (`HM_BL_SHOTS`) |
| avisos de compilação nos arquivos mexidos | nenhum |

A contra-prova importa mais que o verde: o caso novo foi escrito DEPOIS de eu já
saber a resposta, e caso assim passa verde sozinho com facilidade. Ele reprovou
exatamente onde tinha de reprovar, com o valor que eu tinha previsto.

### O que ficou de dívida

- **Terceira cópia da formatação de decimal.** `fmt1()` em `calHome.c` faz o que
  `fmtNum()` de `calCalib.c` e `formatBR()` de `calorimeter.c` já fazem, as três
  estáticas. Se o 1b for adotado, viram uma só — senão um arredondamento vai ser
  corrigido em dois lugares de três.
- **"Ver calibração" não calibra.** A calibração dos três sensores só existe
  dentro do fluxo de exame (`loadCalibrationScreen`, em `testFlow.c`): termina em
  "Iniciar teste" e pressupõe paciente cadastrado. O botão leva aos FATORES. O
  rótulo diz "Ver", e não "Calibrar agora" como o mockup, porque prometer a ação
  e não entregá-la é pior que o rótulo mais fraco.
- **As dicas dos cartões quebram em duas linhas** em português ("Intervalo de
  amostra, brilho e volume."), enquanto o mockup mostra uma linha curta. Encurtar
  é mexer no texto do produto, e isso é decisão do Thiago, não minha.
- **Nada disto rodou em placa.** É o simulador, com os valores do backend de
  demonstração (FiO2 40%, que é paciente ventilado, e não ar de sala).

---

## 🖱️ A SETA SEGUE A ENTRADA: pacote 1.0.8 (14/09/2026)

> O Thiago: *"quero poder usar o mouse no qt de novo"*. Na 1.0.6 e na 1.0.7 a
> seta sumia **sempre** em tela cheia — pedido para o painel de toque. Mas o
> simulador abre em tela cheia também no PC, e ali os cliques funcionavam sem se
> ver onde.
>
> **Pacote: `C:/dev/MetabolixM1_simulador_v1.0.8.zip`**, SHA-1
> `8e503109a24e220aa240d702f90c6d30bcf46cd8`, binário `a74c74af`. Substitui a
> 1.0.7, apagada de `C:/dev`.

**Agora, em tela cheia:** a seta some quando se usa o toque e volta assim que o
mouse de verdade se mexe (`MainWindow::setaDoMouse`). O movimento de mouse que o
Windows fabrica a partir do toque **não** a traz de volta. Fora da tela cheia ela
fica sempre visível. Nasce escondida: no painel ninguém mexe mouse, e no PC o
primeiro movimento a traz. O rastreamento de mouse ficou ligado nos três níveis
da janela, para o movimento **sem botão** chegar até o `mouseMoveEvent`.

| verificação | resultado |
|---|---|
| bateria, dois estados | **759 ok / 0 falhas**; igual na cópia extraída, sem Qt no PATH |
| casos novos (modelo) | clique de mouse traz a seta; toque a esconde; movimento vindo do toque não a traz; movimento de mouse sem botão a traz |
| contra-prova `sab8` (mouse não traz a seta) | falham **exatamente** os dois casos do mouse |
| toque real `--saida`, **cópia extraída** | **12 de 12**: mexer o mouse mostra a seta; depois de um toque ela não desenha nada; mexer de novo a traz; o gesto de saída, a moldura na tela e o gesto de volta seguem certos |
| toque padrão, cópia extraída | 6 de 6, com **7** cliques de mouse aceitos e os 30 do toque descartados |
| controle: 1.0.7 (seta sempre escondida) | "mexer o mouse mostra a seta" **FALHA** |

> ⚠️ **"Depois de um toque a seta não desenha nada" não separa o nosso código do
> Windows.** No build de antes da seta, que nunca a esconde, a checagem também
> passou: depois de um toque o próprio Windows zera o cursor (handle nulo). No
> painel o efeito visível é o mesmo; a lógica nossa só é provada na bateria, pelo
> modelo. O que o nosso código acrescenta de observável é a seta escondida
> **antes** do primeiro toque, e isso não foi medido.

> ⚠️ **Duas medições que não se explicam, registradas como aconteceram.**
> A rodada `--saida` no build **abortou** com código 4: outro processo tomou a
> frente no meio do teste, e a guarda não mandou mais nada. O mesmo binário
> passou nas 12 na cópia extraída. E no controle da 1.0.7, "fora da tela cheia,
> a seta volta" **falhou**, embora a 1.0.6, com o mesmo código de cursor,
> tenha passado nela em 12/09. Essa medida não é estável naquele caso, e não sei
> por quê. Na 1.0.8 ela passou.

---

## 🔎 REVISÃO INDEPENDENTE DO SIMULADOR, e o pacote 1.0.7 (14/09/2026)

> A pedido do Thiago, um agente com Opus 5 revisou **só o simulador da
> Advantech**: caminho do toque, gesto de saída, seta, escala, testes, ferramenta
> e LEIA-ME. Sem mexer no repositório nem injetar entrada.
>
> **Veredito dele: pronto para a apresentação, com ressalvas.** Nenhum defeito
> impeditivo.
>
> **Pacote: `C:/dev/MetabolixM1_simulador_v1.0.7.zip`**, SHA-1
> `4903a4882aa6f054191b36e1957405b637b68fe4`, binário `baea8110`. Substitui a
> 1.0.6, apagada de `C:/dev`.

### Corrigido nesta rodada (decisão do Thiago)

| achado | o defeito | a correção |
|---|---|---|
| **X fora da tela** | `setGeometry()` numa janela de topo posiciona a **área interna**: com y=0, a barra de título ia para y=-31. Depois do gesto de saída, o X que o LEIA-ME prometia não era alcançável | `resize()` + `move()`, que posiciona a **moldura**, na `availableGeometry()` |
| **clique de mouse duplicando o toque** | o Windows gera um clique esquerdo para cada toque, e o código aceitava. Num PC mais lento, um toque podia virar dois cliques, e no arrasto o ponteiro saltava para o ponto de partida | os três handlers de mouse descartam o que vem da tela de toque (origem sintetizada ou dispositivo `TouchScreen`) |
| **gesto repetido nos 300 ms** | soltar pronto e encostar de novo antes da troca fazia a janela trocar com o dedo na tela — o defeito da primeira versão, voltando | a troca não acontece com dedo encostado e é **reagendada pelo último soltar**; só o agendamento mais novo dispara |
| **LEIA-ME** | dizia 31 telas (são 35) e começava o percurso em F4, tecla que o painel não tem | lista completa; o percurso começa tocando em "Novo exame" |
| **ferramenta: guarda com brechas** | o clique de calibração saía antes de conferir a janela da frente (e cairia no canto de outro programa, onde fica o X), o `--widgets` não tinha guarda, e aborto saía com o mesmo código de falha | a conferência mora **dentro** de toda entrada sintética; a janela vem para a frente **sem Alt** (`AttachThreadInput`); aborto sai com **4**; pega a maior janela do processo |
| **zona neutra** | dizia "35 telas" varrendo menos, e sem as bordas | conta as telas varridas (**32**) e inclui x=728, x=799, y=0 e y=39 |

### Verificado, com controle

| verificação | build 1.0.7 | controle |
|---|---|---|
| bateria, dois estados do arquivo de exames | **755 ok / 0 falhas**; igual na cópia extraída, sem Qt no PATH, e nenhum `lv_assert.txt` | `sab7` (mouse do toque aceito + troca com dedo encostado): falham os dois casos, mais "e a troca acontece", que depende do segundo |
| cliques de mouse aceitos num toque padrão | **7** (1 de calibração + 6 do modo mouse); os 30 vindos dos toques foram descartados | **1.0.6: 37 aceitos, 30 a mais** — a mesma conta do revisor |
| moldura da janela depois do gesto | **(99,0)–(1687,984)**, dentro da área útil (0,0)–(1920,1032) | **1.0.6: (99,-31)**, a checagem FALHA |
| `--saida` completo | **11 de 11**, no build e na cópia extraída | — |
| toque padrão e `--widgets` | 6 de 6 | — |

A medida do clique duplicado agora existe: "a tela mudou" nunca distinguiu um
clique de dois, e a contagem de linhas do log distingue.

### Afirmações minhas que a revisão corrigiu

- **"Na janela, o X fecha por toque"** — falso até a 1.0.7. Eu escrevi sem
  medir a moldura.
- **"Zona neutra nas 35 telas"** — eram 32 varridas, e sem as bordas.
- **"Um toque basta"** — verdade, mas a medida não distinguia um clique de
  dois, e cada toque gerava dois apertos.
- **"Seta escondida"** — a bateria confere só o modelo; a prova de tela é a
  ferramenta (`--saida`), que o revisor não rodou e eu rodei.

### Em aberto — decidido não corrigir agora

- **Escala do Windows diferente de 100%**: o toque cai certo, mas a imagem é
  reamostrada duas vezes e o texto sai borrado. Conferir 100% no painel.
- **Painel multitoque**: só o primeiro ponto do evento é usado, e "primeiro" não
  é "primeiro dedo". Um polegar apoiado no vidro pode tirar o toque do
  indicador. Conferir se o painel é resistivo ou capacitivo.
- **Perder o foco no meio do toque ainda entrega CLICKED** ao objeto apertado
  (`cancelTouch` solta, e o LVGL clica).
- **Sem aviso de "pronto" aos 3 s**; o círculo de "tocar e segurar" do Windows
  aparece por volta de 1 s e pode induzir a soltar cedo.
- `lv_assert.txt` sai no diretório de trabalho, que só é o do `.exe` quando se
  abre por duplo clique.
- **Sem cobertura**: os timers do gesto (a bateria chama as funções direto),
  toque e mouse misturados, gestos de borda do Windows, a CPU do painel.

**Conferir no painel antes da apresentação:** escala do Windows em 100%; toque
resistivo ou capacitivo; gestos de borda do Windows (a zona de saída fica na
borda).

---

## 🖥️ PACOTE FINAL DA ADVANTECH: seta escondida e saída sem teclado (12/09/2026)

> **Decisões do Thiago:** A-04 fica como está (3,7–4,1:1 no claro, mencionado no
> LEIA-ME); esconder a seta do mouse em tela cheia; saída de emergência por toque,
> sem teclado.
>
> **Pacote: `C:/dev/MetabolixM1_simulador_v1.0.6.zip`**, SHA-1
> `b4b37cc1b8f39f6ab5a47751ccb1e648182793d8`, com o binário `b8aac489`. Substitui
> a 1.0.5, que foi apagada de `C:/dev`.
>
> **Nada disto rodou no painel Advantech.** Tudo foi medido neste PC, com toque
> injetado pela pilha do Windows. O driver de toque e a escala do Windows do
> painel continuam desconhecidos.

### O que entrou

- **Seta escondida:** `setCursor(Qt::BlankCursor)` na janela em tela cheia e
  `unsetCursor()` fora dela. Ctrl+F e o gesto passam pelo mesmo
  `MainWindow::alternaTelaCheia()`, então a seta acompanha os dois.
  **Até a 1.0.7.** Desde a 1.0.8 (14/09), em tela cheia a seta some com o
  toque e volta com o mouse — ver a seção do topo.
- **Saída sem teclado:** dedo parado **3 s sobre a bateria** (LVGL x ≥ 728,
  y < 40) e **solto** alterna tela cheia ↔ janela. **Alterna, não fecha**: é
  reversível, e disparado por engano não perde exame em andamento. ~~Na janela, o X
  fecha por toque.~~ **Falso até a 1.0.7** (revisão de 14/09): a barra de título
  ficava em y=-31, fora da tela, e o X não era alcançável.
- **Botão direito do mouse deixou de valer como toque.** O Windows transforma
  "segurar o dedo" em clique direito ao soltar.

**Por que a zona começa em 728:** o sino, logo à esquerda, **silencia alarme** e é
clicável até ~716 (a área de clique dele é estendida em 12 px). A bateria ganhou
uma checagem: ~~em **todas as 35 telas**~~ nas telas **varridas** (32: as modais e
uma sem página ficam de fora; e sem as bordas da zona até 14/09), nenhum ponto da
zona cai sobre algo que reaja a toque.

### Três defeitos que os testes pegaram antes de entregar

1. **A primeira versão trocava a janela com o dedo encostado.** Aos 3 s a janela
   encolhia debaixo do dedo, e o soltar caiu **fora dela**: em x=1732, com a
   janela nova terminando em ~1702. O Windows deu a frente para a janela de trás
   (era o Steam). No painel seria pior, porque o canto superior direito de uma
   janela normal é o **X de fechar**. A bateria não viu: ela manda evento
   sintético e chama a verificação direto. **Quem viu foi o toque real**, pela
   guarda de janela da ferramenta. Correção: 3 s só deixa **pronto**, e a troca
   vem **300 ms depois de soltar**, para o clique direito que o Windows gera ao
   soltar ainda cair na tela cheia.
2. **A checagem de zona neutra deu falso positivo na tela 10**, apontando o
   gráfico do quadro de cima do tileview, cuja coordenada lógica vai até y=75. O
   `hitScan` da bateria não respeita o recorte dos ancestrais. Trocado por
   `lv_indev_search_obj`, que é a função com que o LVGL decide quem recebe o
   toque.
3. **A primeira medida da seta dizia "visível" com a correção aplicada.** O
   `Qt::BlankCursor` do Qt no Windows é um cursor **transparente com handle de
   verdade**. Olhar só `hCursor` e `CURSOR_SHOWING` não distingue; a medida
   passou a ler os **pixels** do cursor. A bateria confere só o modelo
   (`cursor().shape()`); quem prova a tela é `tools/toque-real-windows.py --saida`.

### Verificado

| verificação | resultado |
|---|---|
| bateria, dois estados do arquivo de exames | **752 ok / 0 falhas**; igual na cópia extraída, sem Qt no PATH, e nenhum `lv_assert.txt` |
| zona neutra, ~~35~~ 32 telas varridas | **0 pontos**. Contra-prova com a zona sobre o sino: acusa o sino, (670,12)–(681,27), 1 callback |
| toque real `--saida`, **cópia extraída da 1.0.6** | **10 de 10**: seta some em tela cheia e continua sumida depois de clique e toque; toque curto e arrasto que entra no canto não saem; com o dedo encostado não troca; ao soltar sai; o simulador segue na frente; na janela a seta volta; o mesmo gesto volta; a seta some de novo |
| controle: build anterior à seta e ao gesto | seta **visível** em tela cheia (2 FALHOU) e gesto ausente (FALHOU): a medida separa os dois |
| contra-prova: troca com o dedo encostado | toque real: "não troca com o dedo encostado" e "segue na frente" **FALHAM** (o defeito volta). Bateria: 3 falhas, a primeira em "pronto, mas arrastado para fora antes de soltar, não sai". O caso "com o dedo ainda encostado" passou por coincidência, porque a janela trocou duas vezes |
| contra-prova tripla da versão 1 (zona sobre o sino, sem engolir o dedo, sem seta) | 5 falhas, cada uma na sua checagem |
| não-interferência | toque padrão 6 de 6 e `--widgets` 6 de 6 no build; toque padrão 6 de 6 na cópia extraída |

> ⚠️ Uma rodada do `--saida` no build **abortou no início** ("o simulador saiu da
> frente"), antes de qualquer checagem. O mesmo binário passou nas 10 logo
> depois, na cópia extraída. Não se sabe o que tomou a frente naquele instante;
> a guarda recusou mandar input, que é o trabalho dela.

> ⚠️ **Tropeço meu na ferramenta:** um heredoc comeu barras invertidas e gravou
> **3 bytes NUL** em `tools/toque-real-windows.py`. Consertado sem nenhuma barra,
> e `tools/verifica-nul.sh` limpo. Ver a memória do heredoc.

---

## 🖐️ O SIMULADOR PRECISAVA DE DOIS TOQUES — corrigido (10/09/2026)

> O Ricardo, no painel de toque: *"no simulador quando você roda no PC no mouse
> funciona bem, mas quando passa pro touch você tem que 'tocar 2x' no botão pra
> ele ativar."* **Tinha razão**, e eu tinha dito o contrário em 08/09 ("precisa
> de duplo clique? não — medido"). Corrigido no lugar, na rodada de 08/09.

### Reproduzido pelo caminho do painel, e não por evento sintético

`tools/toque-real-windows.py` injeta toque pela pilha do próprio Windows
(`InjectTouchInput`, `PT_TOUCH`), como um painel faria, e toca "Calibração" nas
Configurações — um botão que navega no `LV_EVENT_CLICKED`. Seis vezes por modo,
com o **mouse como controle positivo**:

| | mouse | toque 10 ms | toque 80 ms | toque 150 ms | toque duplo |
|---|---|---|---|---|---|
| antes | 6/6 | **0/6** | **0/6** | **0/6** | 6/6 |
| só a correção 1 | 6/6 | 4/6 | 6/6 | 6/6 | 6/6 |
| **as duas** | 6/6 | **6/6** | **6/6** | **6/6** | 6/6 |
| as duas **sabotadas** | 6/6 | 0/6 | 0/6 | 0/6 | 6/6 |

> ⚠️ **As três primeiras rodadas mediram a coisa errada**, e o controle do
> mouse é que mostrou: o F5 já não abre a tela Geral (a lista do tour mudou), o
> "Voltar" que eu mirava não navega numa tela aberta pelo tour, e o meu limiar
> de "a tela mudou" (15%) era alto demais para uma interface escura — navegar
> troca uns 12% dos pixels. Com o mouse também em 0/6, nenhum daqueles zeros
> dizia nada sobre o toque.

### A causa: o toque virava mouse fabricado pelo Qt, fora de ordem

O simulador não tratava toque: o Qt convertia em `QMouseEvent`
(`AA_SynthesizeMouseForUnhandledTouchEvents`). Com `QT_LOGGING_RULES` ligando
`qt.qpa.events`, a ordem ficou visível:

- **mouse**: aperta → `mousePressEvent` → solta;
- **toque**: aperta → solta → **só então** `mousePressEvent`.

O aperto chegava depois de o dedo sair. O `m_left_button_down` ficava em `true`
para sempre, o LVGL via o dedo preso, nenhum clique saía. No segundo toque vinha
um par aperta/solta normal, e a soltura liberava o clique — o "tocar 2x".

### As duas correções

1. **O toque entra como toque** (`Simulador/mainwindow.cpp`):
   `setAttribute(Qt::WA_AcceptTouchEvents)` e `TouchBegin`/`TouchUpdate`/
   `TouchEnd` tratados no `event()`, direto para o LVGL. Aceitar o evento é o
   que impede o Qt de fabricar o mouse. A posição sai da coordenada global.
2. **O trinco no `touchpad_read_cb`** (`Simulador/lvglsimulator.cpp`): o LVGL
   lê o *estado* do dedo a cada ~16 ms, então apertar e soltar entre duas
   leituras sumia — o 4/6 do toque de 10 ms. Agora um aperto ainda não lido
   conta como apertado uma vez. `cancelTouch()`, usado quando a janela perde o
   foco, solta **e** descarta o aperto guardado, para não virar clique fantasma.

### Verificado

| | resultado |
|---|---|
| bateria, sem `HM_BL_EXAMS` | **731 ok / 0 falhas** (eram 725; +6 casos de toque) |
| os 6 casos novos, com as correções **sabotadas** | **5 falham**, exatamente os esperados; o 6º ("TouchEnd solta") passa porque sem TouchBegin não há o que soltar |
| toque real do Windows | a tabela acima |
| a ferramenta do repositório | mesmo veredito do script de rascunho: corrigido sai 0, sabotado sai 1 |

> ⚠️ ~~**Achado de passagem, NÃO corrigido.**~~ **Corrigido em 11/09/2026 — e
> não era defeito da tela, era da varredura.** Com `HM_BL_EXAMS` numa pasta
> vazia a bateria dava 1 falha em `23-buscar-paciente`: um clicável 739×51 em
> (393,183) "coberto" pelo que ocupa exatamente o mesmo retângulo. O mesmo
> retângulo é a pista: eram **duas linhas da lista ainda na origem** do
> container. A varredura media logo depois de `load()`, **sem rodar o layout**,
> e numa tela com flex as linhas só vão para o lugar no próximo passe. Na tela
> desenhada elas aparecem separadas — conferido na captura.
>
> `lv_obj_update_layout(page)` antes de varrer. Agora dá **731 ok / 0 falhas
> nos dois estados** (pasta vazia e arquivo deste computador), e o número não
> depende mais do dado.
>
> **O falso positivo era o menor problema.** No mesmo estado a varredura ficava
> **cega para sobreposição de verdade** naquelas telas — e achar alvo de toque
> coberto é a única coisa que ela faz. Contra-prova: plantando a linha 1
> exatamente sobre a linha 0, ela acusa **1 inalcançável** na tela da busca.

### O pacote para o Ricardo: `C:\dev\MetabolixM1_simulador_v1.0.3.zip`

15,9 MB (38 MB extraído), 22 arquivos, SHA-1
`350b8ad2e827cf40598f94221a78ea47e712d6a8`. O `.exe` dentro é **o mesmo
binário** das medidas acima (SHA-1 `3028e250`), renomeado para
`MetabolixM1.exe` e empacotado com `windeployqt` pela receita da seção do
simulador.

| verificado na cópia extraída pelo **Explorer**, com o **Qt fora do PATH** | resultado |
|---|---|
| arquivos | 22 de 22 |
| bateria | **731 ok / 0 falhas**, código 0, nenhum `lv_assert.txt` |
| toque real do Windows (`tools/toque-real-windows.py --sem-qt-no-path`) | **todo toque clicou**: mouse, 10, 80 e 150 ms e duplo, 6 de 6 cada |

O `LEIA-ME.txt` do pacote passou a morar no repositório,
`Simulador/pacote/LEIA-ME.txt`. O da 1.0.2 só existia dentro do zip, e estava
velho: 20 telas (são 31), nada de tela cheia nem toque, e a pasta de exportação
errada (`QtLvgl\mdcap-exames`; a certa é `MetabolixM1\hmbl-exames\export`).

> ⚠️ **Vai com o seletor de tema e com o A-01 em aberto.** O tema vale no
> próximo arranque — exatamente onde o A-01 derruba os botões a 1,00:1 no
> "Claro". A própria auditoria recomenda, para a apresentação na Advantech,
> "aplicar o A-01 antes, ou ficar no ardósia". O LEIA-ME manda ficar no
> Ardósia. **Aplicar o patch é decisão do Thiago** (pronto e validado em
> `HM_BL/Docs/auditoria-temas/patch-A01.diff`).

### O ARRASTO também passa pelo dedo (11/09/2026)

Tocar em botão estava provado; **arrastar** não, e a apresentação depende
disso. Com toque real do Windows, na tela do gráfico ampliado:

| gesto | resultado |
|---|---|
| arrasta para CIMA | VO2/VCO2 → **RQ/EE** |
| arrasta para CIMA de novo | RQ/EE → **FiO2** |
| arrasta para BAIXO | FiO2 → **RQ/EE** |

Identificação por comparação com as capturas de referência, não por "mudou a
tela". O arrasto **horizontal** é o outro gesto — andar no tempo — e não foi
medido: sem exame com dados o gráfico está vazio e não há o que arrastar.

> ❌ **E foi assim que apareceu um erro no pacote que eu entreguei ontem.** O
> `LEIA-ME.txt` mandava *"arraste para o lado para passar por eles"*. Está
> errado desde **18/08/2026**, quando os quatro gráficos passaram do
> `lv_tabview` horizontal para o `lv_tileview` **em coluna**: hoje o lado anda
> no tempo e a vertical troca de grandeza (`calCharts.c:880-897`). Eu herdei a
> frase do texto da 1.0.2 sem conferir contra o código. Corrigido.

> ⚠️ **Duas rodadas medindo o lugar errado**, antes de o arrasto funcionar no
> teste: mirei o eixo errado (horizontal, que é o gesto do tempo) e fotografei
> 300 px acima da interface. A ferramenta supunha a superfície no canto
> `(0,0)` — verdade só quando a escala enche a altura. Em escala 1 ela fica
> **centrada na vertical**: `(0,300)` num monitor 1920×1080. Agora
> `tools/toque-real-windows.py` **mede** a posição com um clique de calibração
> na barra de estado e lê o mapeamento no log do próprio app, em vez de supor.

### Os controles da apresentação, um por um, pelo dedo (11/09/2026)

Tocar em botão e arrastar estavam provados. Faltavam os controles que a
apresentação usa e que o toque quebra sozinho — e todos passaram, com toque
real do Windows:

| controle | medida | o que provou |
|---|---|---|
| dropdown do intervalo | lista abre: **11,2%** da área abaixo dele | o dedo abre a lista |
| escolher opção | **"10 s" → "30 s"**, conferido no recorte | o dedo escolhe, não só abre |
| slider do brilho | **19%** do retângulo dele | arrastar move o valor |
| teclado do cadastro | sobe: **25,6%** da metade de baixo | tocar no campo levanta o teclado |
| teclas | **"Demo Ventilador" → "Demo Ventiladorqru"** | as teclas escrevem |
| troca de gráfico | **1,6%**, e a tela identificada muda | o arrasto vertical troca a grandeza |

Ficou em `tools/toque-real-windows.py --widgets`, para dar de repetir antes da
apresentação em vez de virar parágrafo aqui.

> ⚠️ **E este modo é FUMAÇA, não guarda de regressão** — medido, não suposto: o
> binário com o defeito de ordem do toque **sabotado passa nos seis**. Com o
> aperto preso, cada toque produz o efeito do anterior e a sequência inteira
> "funciona" uma ação atrasada. Quem pega aquele defeito é o modo padrão, que
> isola um toque por vez. Os dois modos respondem a perguntas diferentes.

### O A-01 foi aplicado: o tema claro funciona (11/09/2026)

Decisão do Thiago, para a Advantech. O patch estava pronto e validado desde
10/09 (`HM_BL/Docs/auditoria-temas/patch-A01.diff`), e aplicou limpo.

**Provado pelo caminho de produção**, não pelo atalho de teste: `settings.bin`
forjado com o tema claro, arranque normal, foto da tela de configurações.

| | tela de configurações no tema claro |
|---|---|
| sem o patch | os cinco botões **brancos sobre branco**, ilegíveis; barra de estado escura |
| com o patch | os cinco legíveis ("Abrir ajustes gerais", "Calibração", "Serviço e diagnóstico", "Limites de alarme", "Voltar"); barra clara |
| controle, ardósia | **0,000%** de diferença fora da barra de estado — o que muda é o relógio |

Bateria **731 ok / 0 falhas** nos dois estados do arquivo de exames; toque real
6 de 6; firmware **0 errors, 7 warnings**, `text 488.688` (+208 bytes, porque
o `Application/App/` é o mesmo dos dois lados).

**A-04 continua em aberto** e está dito no LEIA-ME: no claro, rótulo escrito
sobre botão colorido fica entre **3,7 e 4,1** de contraste, abaixo dos 4,5 da
norma. Dá para ler; é o ponto fraco do tema.

> ⚠️ **O arnês do A-01 fotografou o Firefox.** O `reproduz-A01.ps1` ativava a
> janela com `AppActivate` e fotografava sem conferir se ela veio. Nesta rodada
> a janela não veio, e ele tirou quatro fotos do navegador do Thiago — e o
> `F7` que ele manda abriu ali a "Navegação com cursor do teclado". Ganhou a
> mesma guarda da ferramenta de toque: traz para a frente e **aborta** se não
> vier. Sem guarda, teclado sintético vai para o programa de outra pessoa.

### A interface ENCOLHE em vez de ser cortada (11/09/2026)

Decisão do Thiago, para o caso de o Windows do painel não estar em 100%. A
Advantech é 800×480 física; a 125% o Qt enxerga **640×384**, e os 800×480 não
cabem. Três travas em 1,0 impediam encolher — `setDisplayScale()`, o cálculo
da escala e a variável `HM_BL_SCALE` — e o resultado seria a última faixa fora
da tela: exatamente a falha da barra de título de 08/09, sem barra de título.

E havia a segunda metade do problema: `toLvgl()` **só dividia pela escala
acima de 1**. Encolhido, o dedo cairia mais para a direita e mais para baixo,
com erro crescendo conforme se afasta do canto.

| verificação | resultado |
|---|---|
| bateria | **732 ok / 0 falhas** (caso novo: "encolhida a 0,8, o toque cai no mesmo ponto do LVGL") |
| contra-prova | devolvendo a divisão só-acima-de-1, **só esse caso** fica vermelho |
| toque real a 0,8 | **6 de 6** em todos os modos |
| toque real com o mapeamento sabotado | a calibração sai do lugar e a ferramenta diz **INVÁLIDO** — a guarda recusa dar veredito de toque quando a geometria não fecha |

`tools/toque-real-windows.py --escala 0.8` roda esse caso quando se quiser.

### O pacote foi REFEITO em 11/09 — use este

Mesmo nome, `MetabolixM1_simulador_v1.0.3.zip`, conteúdo novo:

| | SHA-1 | o que tem |
|---|---|---|
| 10/09 | `350b8ad2` | texto com o gesto **errado** dos gráficos |
| **11/09** | **`a38ef8ee`** | texto corrigido, e o binário com a varredura consertada |

E, mais tarde no mesmo dia, a **1.0.5** substituiu as duas:
`C:\dev\MetabolixM1_simulador_v1.0.5.zip`, SHA-1
`e85724803a7c7c97623ca9942c3262f096c55b84` — com o A-01 aplicado **e** o
encolhimento. Verificada igual: Explorer 22 de 22, bateria **732/0** nos dois
estados sem Qt no PATH, toque real 6 de 6 em escala normal e a 0,8, e os seis
controles respondendo. **Os zips 1.0.3 e 1.0.4 foram apagados de `C:\dev`**
para não circular versão velha; os dois já tinham sido enviados ao Thiago e
saem do commit se precisarem voltar.

> **12/09/2026: a 1.0.6 substituiu a 1.0.5**, e a 1.0.5 foi apagada de `C:/dev`. Ver a seção do topo.

Reverificado inteiro na cópia extraída pelo Explorer, com o Qt fora do PATH:
22 de 22 arquivos, bateria **731 ok / 0 falhas** com o arquivo de exames vazio
**e** com o deste computador, nenhum `lv_assert.txt`, e toque real 6 de 6 em
todos os modos.

---

## 🟡 O PACOTE A TAMBÉM RODOU — "com menos desempenho" (10/09/2026, 14:45)

> O Ricardo: *"Esquece, eu tava compilando errado. Tem que ter todo mundo na
> pasta pra ele reconhecer a dependência. Rodou, mas rodou com menos
> desempenho."* Foi o **A de 06/09**, o sem as naturezas: o v2 ainda não tinha
> sido enviado.
>
> Em seguida o Thiago: *"deve ser a demo"*. E o Ricardo pediu *"só os arquivos
> da interface, sem backend"*, para ver se é o front ou o backend que pesa.

### ⚠️ Em aberto: "menos desempenho" que o quê?

Menos que o `.bat 3`, que rodou fluido, ou menos que o B? Muda a investigação
inteira. **Ainda não perguntado** (em 10/09, 16h). Também não se sabe se
ele rodou pela IDE com **Run** ou com **Debug**.

### "Deve ser a demo": o `.bat 3`, que rodou fluido, TEM a demo

Conferido no ELF dele, `u5-amanha/3-EXPERIMENTO-app-completo-com-gpu.elf`: é
o mesmo binário que foi gravado (o `objcopy` dele dá o SHA-1 do `.bin`,
`e571f8e3`), e tem `demoInstallBackends`, `demoPumpSensors` e `demoSeedExams`.
**A demo estava no que rodou fluido e está no A.** Não é o que separa os dois.

### O que é o "backend" neste firmware

No laço principal (`Core/Src/main.c:393-437`), fora do `lv_timer_handler()`:

| função | o que faz | ritmo |
|---|---|---|
| `demoPumpSensors` | chama `sensorsTick(500)`: um quadro do sensor simulado | **2 por segundo** |
| `magTick` | anda o relógio da autocalibração da MAG | toda volta, 40 bytes de código |
| `magUartDrena` | repassa à CN2 o que a MAG mandou | sem MAG ligada, não há o que repassar |

Somam uns **600 bytes** de código. Todo o resto (desenho, fontes, gráficos e
os timers das telas) roda **dentro** do `lv_timer_handler()`.

> ⚠️ **Tirar o backend engana.** É ele que muda os números na tela; sem ele
> nada se redesenha, e qualquer interface parece leve, inclusive uma pesada. O
> teste "sem backend" responderia "era o backend" mesmo que não fosse.

### `.bat 3` (fluido) contra A: o que é igual e o que não é

| | `.bat 3` (01/09, Makefile, de `110979b`) | A (06/09, CubeIDE, `5c231e7`) |
|---|---|---|
| compilador e flags que geram código | GCC 14.3.1, `-Os`, M33, `fpv5-sp-d16` | **iguais**; o A só soma `-fstack-usage` e `-fcyclomatic-complexity`, que não mudam o código |
| `lv_conf.h` | | **igual**, fora um driver novo que fica desligado (`LV_USE_ST_LTDC 0`) |
| funções | 2.482 | 2.483, e **17 mudaram de tamanho**, todas por poucos bytes (guardas de NaN, calibração) |
| demo | sim | sim |
| **heap da LVGL** (512 KB) | `0x201D93B8`: **SRAM5** | `0x200101C4`: **SRAM1** |
| FB2 (750 KB) | `0x20050CC0`: SRAM1, 2 e 3 | `0x200E0BC0`: SRAM3 |
| FB1 (750 KB) | `0x2010C4C0`: SRAM3 e 5 | `0x2019C3C0`: SRAM3 (15 KB) e 5 |
| como foi gravado | `STM32_Programmer_CLI`, pelo `.bat` | pela IDE |

Limites dos blocos, do `stm32u5g9xx.h`: SRAM1 `0x20000000`, SRAM2 `0x200C0000`,
SRAM3 `0x200D0000`, SRAM5 `0x201A0000`, SRAM6 `0x20270000`.

A disposição mudou porque o Makefile e o CubeIDE entregam os objetos ao linker
em ordens diferentes. **Se** o A for mesmo mais lento que o `.bat 3`, é o que
sobra: onde ficam os buffers, e como foi gravado e rodado. **Não medido**; é o
que resta, não uma causa.

### Como medir sem recompilar

`g_perf` já está no binário (24 bytes, `0x20006B0C` no A). Numa sessão de
**Debug** (depois do **Resume**, porque ela para no `main`), em *Live
Expressions*, pôr `g_perf`:

- `render_us`: quanto durou o último `lv_timer_handler()`, ou seja, desenho
  mais os timers das telas;
- `max_render_us`: o pior, que inclui a montagem das telas no arranque;
- `frame_count`: voltas do laço, e não quadros;
- `font_us`: quanto durou a **última** letra rasterizada.

`flush_us` e `charts_us` **nunca são escritos** por ninguém: ficam em 0, e zero
ali não quer dizer custo zero.

### O pacote SEM a demo — o que o Ricardo pediu (enviado por decisão do Thiago)

O Ricardo pediu *"só os arquivos da interface, sem backend"*. O Thiago decidiu
mandar o firmware **sem a demo**, apesar da ressalva acima (sem backend a tela
para de mudar, e parece mais leve de qualquer jeito).

**Onde fica a chave:** `HM_BL_DEMO`, nos defines do `.cproject`, em **dois**
lugares, porque o projeto tem C e C++: *MCU/MPU GCC Compiler > Preprocessor* e
*MCU/MPU G++ Compiler > Preprocessor*. 1 liga, 0 desliga, e os dois têm de
bater. Quem lê a chave é só o `Core/` (`main.c`, `main.h`, `demo_backends.c`).
No CubeIDE, mudar o define recompila sozinho: a regra de cada objeto depende do
`subdir.mk`, que é regerado com as flags novas. (No `Makefile` não: lá o
`make clean` é obrigatório.)

**O que o DEMO=0 tira:** o sensor simulado (2 quadros por segundo), os dois
exames de exemplo e a memória em RAM de ajustes e calibração. A interface abre
sem dados.

**`C:\dev\Capnografo\HM_BL-sem-demo.zip`**: 24,5 MB, 2.308 arquivos, SHA-1
`7ca2035d6d6322431611ad52156a0fef3ea33c27`. É o v2 com duas trocas: o
`.cproject` (`HM_BL_DEMO=0` nas duas ferramentas, e nenhum outro byte) e um
`HM_BL/LEIA-SEM-DEMO.txt` novo, que explica a chave, o que esperar e o conflito
de nome com o `HM_BL` que ele já tem no workspace.

| verificado | resultado |
|---|---|
| build em workspace novo | **0 errors, 7 warnings** |
| a chave chegou a tudo | as **585** compilações com `-DHM_BL_DEMO=0`, nenhuma com 1 |
| a demo saiu do binário | **0** símbolos `demo*` (eram 37); `sensorsInit` e `sensorsTick` também saíram |
| tamanho | `text 486.328 / data 676 / bss 2.144.632`; com demo, 488.480 / 684 / 2.473.144 |
| zip | extraído pelo Explorer, 2.308 de 2.308; o `.cproject` extraído é o que foi compilado |
| **em placa** | **nunca rodou.** Houve uma configuração `Sem-Demo` em 02/09, e não há registro dela em hardware |

> ⚠️ **A disposição na RAM muda de novo**, porque somem os 320 KB da tabela de
> exames da demo. O heap continua na SRAM1, como no A com demo, mas os
> framebuffers trocam de bloco:
>
> | | heap | FB1 | FB2 |
> |---|---|---|---|
> | `.bat 3` (fluido) | SRAM5 | SRAM3 + SRAM5 | SRAM1 + 2 + 3 |
> | A com demo | SRAM1 | SRAM3 (15 KB) + SRAM5 | SRAM3 |
> | A sem demo | SRAM1 | SRAM3 + SRAM5 | SRAM1 + 2 + 3 |
>
> Então "com demo contra sem demo" compara também duas disposições de
> framebuffer. É uma segunda variável, menor que a do heap, mas existe.

`g_perf` muda de endereço (`0x20006AFC` aqui): no *Live Expressions*, pôr pelo
**nome**, não pelo endereço.

### Sem a demo, rodou — e "não melhorou tanto assim" (16:53)

O Ricardo desligou a demo pelo caminho da IDE e gravou: *"Rodou com o demo em
0, mas não melhorou tanto assim, e agora não simula dados."* E sobre o período:
*"já joguei pra 16 que é 60 fps, mas ele não aguenta, não passa muito de 30."*
Ele sugeriu FreeRTOS; o Thiago, separar a interface do backend.

**O que o código diz sobre isso** (análise, não medida):

- O backend é pequeno (o sensor simulado roda 2 vezes por segundo) e, sem ele,
  o Ricardo viu pouca diferença. **Separar o backend ou pôr RTOS não aumenta
  quadro por segundo**: o trabalho de desenhar cada quadro continua o mesmo.
- O `flush_cb` do firmware (`Core/Src/main.c:448`) agenda a troca de
  framebuffer para o apagamento vertical e **chama `lv_display_flush_ready()`
  na hora, sem esperar por ele**. O ritmo não é preso ao vídeo; então o teto de
  ~30 fps não é o salto 60 → 30 de vsync, e sim **desenho levando uns 33 ms
  por quadro**. É lá que está o custo.
- Efeito colateral a conferir: sem esperar o apagamento, o LVGL pode começar o
  quadro seguinte no buffer que **ainda está na tela** até o apagamento. Pode
  dar rasgo na área redesenhada. Não verificado.

O próximo passo é **medir o desenho por tela** (`g_perf.render_us`, ou o
monitor de desempenho da LVGL), e não mexer na arquitetura. Os suspeitos já
registrados continuam: o texto da NemaGFX sincronizando por letra e a fonte
TrueType sem cache.

### O teste que decide, e custa pouco

Na mesma placa e na mesma sessão: (1) gravar o `.bat 3` de novo, para confirmar
a referência fluida; (2) gravar o A **pelo mesmo caminho** (`.hex` pelo
`STM32_Programmer_CLI`, sem IDE). Se o 2 ficar pesado, é o binário, e a
disposição na RAM é a suspeita principal. Se ficar fluido, era o jeito de rodar
pela IDE.

---

## 🔧 O `.project` NÃO TINHA AS NATUREZAS DE STM32 — corrigido no v2 (10/09/2026)

> Achado ao investigar um relato do Ricardo sobre o pacote A: *"Esse tá sem
> target no stm32cube ide. Ele não tá no formato padrão do projeto e dá pau."*
> ~~**Tinha razão**, e o defeito estava lá desde o primeiro commit do projeto.~~
>
> ❌ **Retificado no mesmo dia, 14:45.** O Ricardo: *"esquece, eu tava
> compilando errado"*. E o A de 06/09, **sem** as naturezas, compilou e rodou na
> placa dele. O defeito do `.project` é real, as naturezas faltavam, mas **não
> era a causa do que ele viu**. Eu o registrei como causa sem que ninguém
> confirmasse. Fica corrigido por ser o formato do assistente, não por ter
> resolvido o sintoma. Ver [[defeito-achado-nao-e-a-causa]].

### O defeito: o `.project` nunca teve as naturezas de STM32

É a lista de naturezas do `.project` que faz o CubeIDE tratar a pasta como
projeto STM32. O nosso tinha só as **4 do CDT**, desde o `9a577fc` (02/09). O
`.cproject` já dizia `STM32U5G9ZJTxQ`, e não bastou.

| `.project` | naturezas | de STM32 (`com.st.stm32cube.ide.mcu.*`) |
|---|---|---|
| pacote A até hoje | 4 | **0** |
| gerado pelo assistente do CubeIDE (`Docs/hm-bl-molde/`) | 10 | 7 |
| pacote B, que abre na IDE do Ricardo | 12 | 9 (tem `.ioc`) |
| **pacote A v2** | **11** | **7**: as do assistente, mais o `ccnature` (há `.cpp`) |

**Não há `MCUCubeProjectNature`, de propósito**: ela liga o projeto a um `.ioc`
na raiz, e o nosso é só referência (`Docs/ioc-referencia/`). Sem ela o CubeMX
nunca regera código por cima do nosso. O porquê ficou num comentário dentro do
próprio `.project`.

**Segundo defeito, menor.** `Docs/port-ricardo/STM32U5G9J-DK2-ThreadX.launch`
ia dentro do A. O CubeIDE lista todo `.launch` que acha no projeto, e aparecia
uma configuração de Run apontando para um projeto `STM32U5G9J-DK2-ThreadX` que
não existe no workspace de quem abre o A. Virou `.launch.ref`, e o LEIA-ME de lá
diz como voltar.

### Por que a verificação de 06/09 não pegou

O pacote foi "provado" pelo builder **headless** do próprio CubeIDE (`-import`
e `-cleanBuild`). Esse caminho **só precisa das naturezas do CDT**: compila sem
erro um projeto que a janela da IDE não reconhece como STM32. A ressalva de
06/09 registrou que a GUI não tinha sido testada, e em seguida concluiu que *"os
dois terminam no mesmo lugar"*. Não terminavam.

É a mesma falha do tar de 06/09, noutra forma: verifiquei por uma porta vizinha
à do consumidor. Ver [[verificar-com-a-ferramenta-que-produziu]].

### O pacote v2 é o A antigo, e não a árvore de hoje

`C:\dev\Capnografo\HM_BL-entrega-v2.zip`: 24,5 MB, 2.307 arquivos, SHA-1
`6b8265781d8acc3d6b65097b1399c9de164ef5b7` (refeito às 16h só com os textos retificados; o firmware e a verificação são os mesmos). O zip antigo
bate **arquivo a arquivo** com o commit `5c231e7` (08/09): 0 diferenças, com
fim de linha normalizado. O v2 é esse conteúdo, byte a byte, com exatamente
quatro trocas:

- `HM_BL/.project`: as naturezas;
- o `.launch` do port, renomeado para `.launch.ref`;
- dois textos: `Docs/port-ricardo/LEIA-ME.md` e `Docs/COMPILAR-NO-CUBEIDE.txt`.

**Os temas de 09 e 10/09 NÃO vão, de propósito.** O Ricardo está comparando
o A com o B em desempenho; mudar o firmware ao mesmo tempo somaria uma
variável. E o tema claro tem o A-01 em aberto.

### O que foi verificado, e o que não foi

| verificação | resultado |
|---|---|
| zip: magic e CRC | `PK\x03\x04`, todos os CRC ok |
| extraído pelo descompactador **do Explorer** (`Shell.Application`), e não pelo Python que o criou | 2.307 de 2.307 |
| importado em workspace **novo** | nenhum aviso de natureza no `.metadata/.log`; `.project` e `.cproject` intactos (SHA-1 antes e depois) |
| build | **0 errors, 7 warnings**, `text 488.480 / data 684 / bss 2.473.144`: **igual ao A antigo**, ou seja, as naturezas não mudam o binário |
| as 11 naturezas contra o `plugin.xml` do CubeIDE 2.2.0 | todas definidas, `requires-nature` satisfeitos, nenhum `one-of-nature` em conflito. O verificador foi conferido contra o B, que abre de verdade |
| **abrir na janela do CubeIDE** | **NÃO feito.** O controle da IDE foi recusado nesta sessão; quem confirma é o Ricardo |

**O que o Ricardo tem de ver**, previsto pelo `plugin.xml`: no Project
Explorer, a pasta do `HM_BL` com o selo **"IDE"** (quadradinho azul-claro,
letras brancas), que é o ícone registrado para `MCUProjectNature`. No pacote
antigo o selo era o **"C"** do `cnature`: projeto C genérico.

> **Dois tropeços meus nesta investigação**, que as verificações pegaram antes
> de virarem afirmação:
> - Um `grep` no `plugin.xml` do plugin de debug achou três menus **"Target"**
>   condicionados à `MCUProjectNature`, que era a palavra exata do Ricardo. O
>   bloco inteiro está **dentro de um comentário XML**: é código morto na 2.2.0.
>   Só um parser de XML, que descarta comentários, mostrou o que está vivo. Ver
>   [[regex-sobre-xml-falha-calado]].
> - O meu verificador de naturezas disse "não definida" para **todas** as de
>   STM32, inclusive as do B, que abre na máquina do Ricardo. O B como controle
>   denunciou o erro, que era meu: `id` de extensão com ponto já é o nome
>   completo, e eu prefixava o do plugin.

---

## 🟢 O PACOTE B RODOU EM PLACA — e rodou pesado (10/09/2026)

> **Primeiro pacote entregue a rodar em hardware.** O Ricardo gravou o
> `STM32U5G9J-DK2-ThreadX-HM_BL.zip` (pacote B, o port dele com a nossa
> aplicação): arrancou, desenhou e respondeu ao toque. Nas palavras dele:
> *"Rodou aqui. Mas rodou bem pior que do outro jeito. Parece que a interface
> tá pesadona, o fps tá muito baixo."*
>
> **"O outro jeito" é o `GRAVAR-3-COM-GPU.bat`** de 02/09 — app completo com a
> GPU, compilado pelo Makefile —, que rodou fluido na mesma placa.

### Por que o suspeito é o B, e não o nosso código

| binário | `.text` | LVGL | vídeo e GPU |
|---|---|---|---|
| GRAVAR-3 (fluido) | 488.276 | 9.5.0 | o nosso |
| **pacote A** | **488.480** | 9.5.0 | o nosso — **204 bytes** a mais |
| pacote B (pesado) | 663.204 | 9.6.0-dev | `lv_st_ltdc` do port |

O A é praticamente o binário que rodou fluido. O B é outra plataforma.

### As diferenças concretas do B, achadas no `lv_conf.h` herdado do port

- **`LV_DEF_REFR_PERIOD 33`** — o nosso é **16**. A tela se redesenha no
  máximo ~30 vezes por segundo, metade do GRAVAR-3, e o toque é lido no mesmo
  ritmo. Quadro que passa do orçamento espera o tick seguinte: ~15/s.
- **`LV_USE_PERF_MONITOR 1` e `LV_USE_MEM_MONITOR 1`** — desenham um contador
  de fps/CPU e um de memória nos cantos da tela, redesenhados sem parar. Muito
  provavelmente é o número que o Ricardo leu como "fps muito baixo".

**Não medido.** São as diferenças concretas encontradas, não uma medida. Os
números do contador foram pedidos ao Ricardo.

### O que foi descartado na investigação, com a prova

| hipótese | por que caiu |
|---|---|
| GPU mais lenta que software | o `.bat` fluido era o **3, com GPU** |
| espera de RTOS por quadro | o B roda `LV_OS_NONE`; "ThreadX" é só o nome da pasta |
| otimização baixa no Debug | o B compila com **`-O3`**, o `.bat` com `-Os` |
| LVGL misturada dentro do zip | conferido: uma só em cada; a 2ª `lv_version.h` do B tem 139 bytes e só redireciona (layout novo da 9.6) |
| `DEBUG`, log ou asserção cara | ninguém reage a `DEBUG`; log e `MEM_INTEGRITY`/`OBJ` desligados |

### Um achado real que fica para depois

Não explica a diferença entre o `.bat` e o B — pesa igual nos dois —, mas é
custo de verdade e oportunidade de otimização:

- **O caminho de texto da NemaGFX sincroniza por letra** com as nossas fontes.
  Só fonte bitmap nativa da LVGL pega o atalho (`lv_draw_nema_gfx_label.c:817`);
  a nossa TrueType cai no ramo que faz `nema_cl_submit` + `nema_cl_wait` **a
  cada glifo** (`:368-369`).
- **E a rasterização não tem cache** (`tt_font.c:184`): cada letra passa pelo
  `stbtt` a cada redesenho.

Converter as fontes para bitmap nativo resolveria os dois de uma vez. Esbarra
na pendência de licença da fonte Ubuntu.

### ⚠️ Armadilha do nome do projeto

O pacote B se chama **`STM32U5G9J-DK2-ThreadX`** — o mesmo nome do port
original do Ricardo, cuja `Debug/` tem **1.032 `.o`** compilados com a
configuração antiga (24 bits, 192 KB, vetorial ligado). Extraído por cima da
pasta dele, ou aberto no mesmo workspace, um Build incremental pode reaproveitar
objeto velho. O resultado desta vez — interface certa, só lenta — não sugere
isso, mas o risco existe enquanto os nomes forem iguais.

### Recomendação

**Gravar o pacote A.** ✅ **Feito às 14:45**: o Ricardo gravou o A de 06/09,
e rodou *"com menos desempenho"*. Ver a seção do topo.

~~É praticamente o GRAVAR-3, e é o caminho de produção. Se o A também ficar
pesado, a causa é do ambiente dele, e a investigação muda de lugar.~~ A
premissa "praticamente o GRAVAR-3" vale para o código e as flags, mas **não
para a disposição na RAM**, que mudou; e "a causa é do ambiente dele" era
conclusão sem base. Ver a comparação na seção do topo.

Se quiserem manter o B como referência, o conserto é `LV_DEF_REFR_PERIOD 16` e
desligar os dois monitores.

---

## 🔍 AUDITORIA DOS TEMAS: o tema claro NÃO está entregue (10/09/2026)

> **Relatório completo: [`AUDITORIA_TEMAS.md`](AUDITORIA_TEMAS.md).** Artefatos
> em `HM_BL/Docs/auditoria-temas/`: o patch validado, o arnês de reprodução e a
> foto antes/depois.
>
> **Estado: registrada, NADA aplicado** — decisão de 10/09: "depois voltamos
> nisso". A árvore continua no `e3f2190`.

### O achado que invalida a tag `tres-temas`

**A-01 · CRÍTICO.** O tema salvo é aplicado **depois** de o tema da LVGL, o
estilo dos botões, a barra de status e a página já terem sido resolvidos:

```
main_app()
  themeInstallLvgl()      <- ainda ARDOSIA
  appInit()               <- StatusStyle e mainPageStyle no ARDOSIA
    SplashInit()
      settingsStoreLoad() -> themeSet(tema salvo)   <- tarde demais
```

Com "claro" gravado, os cinco botões da tela de configurações saem com
contraste **1,00:1** — a tinta do ardósia e o painel do claro arredondam para o
mesmo `#f7f7ff` no RGB565 — e a barra de status sai **escura**.

**Reproduzido pelo caminho de produção** — um `settings.bin` forjado com CRC
válido, lido pelo `settingsStoreLoad()` de verdade. **Conserto validado** numa
worktree isolada: botões 1,00 → **14,89**, controle ardósia idêntico, bateria
**725 / 0**. Falta só o build do firmware.

### 🔴 Por que as 105 capturas não pegaram — e isto corrige a rodada anterior

**O `HM_BL_THEME` chama `themeSet()` antes do `main_app()`, caminho que a
produção nunca toma.** Toda a verificação visual do tema claro — as 105
capturas, a varredura de 33 → 1 tela, as medidas de 14,20 e 15,42 — foi feita
por um atalho de teste que contornava exatamente o defeito. As medidas estavam
certas sobre o que mostravam, e erradas sobre o aparelho.

As 725 asserções também não passam por lá: navtest e captura desligam a
persistência de propósito.

### O resto, em uma linha cada

| ID | Sev. | achado |
|---|---|---|
| A-02 | Médio | no MCU a persistência é em RAM: o aviso "vale no próximo arranque" é **falso** no aparelho |
| A-03 | Médio | **"Apagar exame" em 3,97:1 no ardósia** — ação destrutiva, tema de produção |
| A-04 | Médio | falta papel de "tinta sobre preenchimento": no claro, acento 3,98, OK 4,11, alarme 3,72 |
| A-05 | Médio | **mensagem de alarme da barra de status: 3,74 ardósia / 4,32 claro** |
| A-06 | Médio | pacote B: UART 1.6.3 sobre cabeçalhos DMA/RCC 1.5.0 que diferem |
| A-07…A-13 | Baixo | contorno de foco vermelho, curvas só por matiz, `lv_style_init` duplo, `s_ativo` sem guarda, contrato de ordem do seletor, sonda dupla, comentários falsos |

**Refutados com prova:** vazamento do tema-filho, ponteiro pendente,
sobrescrita de estilo local pelo `apply_cb`, leitura fora da tabela por
`themeId` corrompido, condição de corrida (`LV_OS_NONE`), daltonismo
protan/deutan (ΔE ≥ 21), efeito colateral do brilho da abertura, HAL misturada
no caminho A (é 1.6.3 coerente).

### Veredito

| | |
|---|---|
| firmware, caminho A — bancada | ✅ liberado com ressalvas (A-03 e A-05 ao arquivo de risco) |
| tema claro | ⛔ **não liberado** — A-01 e A-04 |
| apresentação na Advantech | ⚠️ aplicar o A-01 antes, ou ficar no ardósia |
| pacote B — bancada | ⚠️ não recomendado (A-06) |

**Para retomar:** `git apply Capnografo/HM_BL/Docs/auditoria-temas/patch-A01.diff`,
validar com `reproduz-A01.ps1` — **pelo caminho real, não pelo `HM_BL_THEME`** —,
bateria e build do firmware. Detalhe em [`AUDITORIA_TEMAS.md`](AUDITORIA_TEMAS.md#como-retomar).

---

## 🎨 MECANISMO DE TEMAS: as cores saíram dos macros e foram para uma tabela (09/09/2026)

> **Só o mecanismo.** Há **um** tema, e ele é exatamente a paleta de sempre.
> Somar um tema são **dois passos**, e esquecer qualquer um **não compila**.
>
> Esta seção foi **reescrita depois de uma auditoria adversarial** que derrubou
> três afirmações minhas. O texto anterior dizia coisas falsas e verificáveis
> num `objdump` — e era o que a próxima sessão leria antes de implementar o
> seletor de tema.

### O problema que isto resolve

Os doze tokens eram macros que expandiam para `lv_color_hex(0x...)` direto. As
telas usam cor em **484 lugares** (contagem exata; eu vinha dizendo 487),
espalhados por 20 arquivos. Somar um tema significava caçar os 484.

Agora o macro guarda o **nome** e resolve na tabela:

```c
#define COL_ACCENT   themeCol(T_ACCENT)      /* era lv_color_hex(0x18a898) */
```

**Nenhuma das 484 linhas foi tocada.**

### Como somar um tema

Duas listas X-macro em `mdiTheme.h` são a única fonte: o enum, a tabela de cores
e o vetor de nomes saem todos delas.

1. uma linha em `THEME_LIST(X)` — `X(CLARO, "claro")`
2. os doze `#define` de valor em `mdiTheme.c`, prefixados (`CLARO_BG_APP` …
   `CLARO_OK`), mais o `THEME_LINHA_CLARO`

**Esquecer qualquer um dos dois é erro de compilação**, provado por controle
negativo executado:

```
falta o valor de um papel   ->  error: 'ARDOSIA_PAPEL_NOVO' undeclared here
falta a linha de um tema    ->  error: expected '}' before 'THEME_LINHA_CLARO'
```

Isto corrige o achado mais grave da auditoria. Na primeira versão a tabela era
escrita à mão, e **somar um papel sem somar a célula compilava em silêncio**: a
célula faltante virava `{0,0,0}` — preto na tela — com a bateria verde. E havia
o caminho de `themeName()` devolver **NULL**, contra o contrato escrito no
próprio cabeçalho; NULL no motor de fontes do LVGL é HardFault no MCU.

### 🔴 CORREÇÃO: quando `themeCol()` roda de verdade

Eu havia escrito, aqui e no código, que "as chamadas acontecem uma vez na vida
do aparelho, e **nenhuma em laço de desenho**". **É falso.** Medido no assembly:

| | |
|---|---|
| sítios `bl themeCol` no binário | **436** |
| que rodam **depois** da construção das telas | **87 (20%)**, em 31 funções |
| dentro de callbacks `LV_EVENT_DRAW_*` | **3** — `calorimeter.c:1893`, `calorimeter.c:1937`, `calResults.c:123` |
| em tarefas periódicas | `alarmTask` **100 ms**, `calorimeterTask` 500 ms, `calService` refresh 500 ms e tick 180 ms, `calHome` 500 ms |

Com dois gráficos na tela e `LV_DEF_REFR_PERIOD 16`, chega a **~250 chamadas/s**
durante exame ao vivo.

A segunda premissa também caiu: **"`load*Screen()` só chama `guiShowPage()`"** é
falso — **7 das 12** passam por caminho de `refresh` (`calService.c:437` é o
exemplo, 6 cores reavaliadas por navegação).

**O custo por chamada triplicou** (~25 instruções contra ~11). Mas no pior caso
fica **abaixo de 0,01% da CPU a 160 MHz**, então a conclusão "não há problema de
desempenho" continua valendo — agora por medição, e não por premissa errada.

### ⚠️ O que o `themeSet()` faz, e por que ele é perigoso hoje

Eu havia escrito "não repinta". **É meia-verdade, e a metade falsa é a
perigosa.** `themeCol()` lê `s_ativo` da `.bss` a cada chamada. Depois de um
`themeSet()` com telas já montadas:

- os ~349 sítios de construção mantêm o tema **antigo**;
- os **87 sítios de execução repintam com o tema novo** — o primeiro em até
  **100 ms**, pelo `alarmTask`.

Resultado garantido: **tela com dois temas ao mesmo tempo**, atingindo a
semântica de cor de alarme da IEC 60601-1-8. Por isso `themeSet()` só deve ser
chamado **antes de `main_app()` montar a interface** — que é exatamente onde o
`settingsStoreLoad()` o chama.

Reconstruir ao vivo exigiria reatribuir **353 ponteiros de widget** guardados em
`static`/global por 20 módulos. Qualquer um esquecido vira ponteiro solto, e
ponteiro solto no LVGL é HardFault. Adiado por decisão.

### 🔴 CORREÇÃO: as cores cruas do `app.cpp`, e a quarta que eu não vi

`TitleStyle`, `buttonStyle` e `statePageStyle` **são mesmo inertes** — a
auditoria confirmou, lendo a resolução de estilo do LVGL 9 (`lv_obj_style.c:818`
e `:122`) e varrendo os caminhos. Ficam como estão.

Mas duas coisas que escrevi ao lado delas estavam erradas:

1. Eu disse que `mainPageStyle` é sobreposto no splash por `COL_BG_APP`
   (`splash.c:200`). **Não é**: `mainPageStyle` define `bg_opa = LV_OPA_0`
   (`app.cpp:246`) e nem `splash.c` nem `general.c` definem `bg_opa` local — só
   `bg_color`. O objeto fica **transparente**, e esses `COL_BG_APP` não pintam
   pixel. Condição pré-existente, sem regressão.
2. Existe uma **quarta** cor fora da paleta que eu não inventariei:
   `lv_color_white()` em **`splash.c:242`**. Essa **pinta**, e `0xff` nem cai na
   grade do RGB565 — trunca para `0xf8`. Fica registrada como dívida.

### 🔴 O byte NUL, e o detector que não detectava

O commit anterior introduziu um **byte NUL cru** em `lvglsimulator.cpp` onde eu
quis escrever `\0`. Compilava e o teste passava, mas `grep` e `ripgrep` passavam
a **pular os 257 KB do arquivo em silêncio** — a bateria inteira.
`grep -rn "COL_ACCENT" Simulador/` respondia `Binary file ... matches` e zero
linhas; com `-a`, duas.

Pior: **o `tools/verifica-nul.sh` dizia "ok, nenhum byte NUL"** com o byte no
disco. O `lista_fontes()` varria `HM_BL` e `tools` e **não varria `Simulador/`**
— justamente onde vive a bateria. Provado por injeção antes de consertar. A
guarda agora cobre `Simulador/`: de 2.099 para **2.123** arquivos.

É a terceira vez que este projeto perde tempo com NUL cru vindo de heredoc, e é
o que a memória `busca-vazia-por-byte-nul` já avisava.

### ✅ Persistência: o `reserved` virou o tema, e o registro NÃO cresceu

Eu havia dito que somar `themeId` invalidaria os ajustes gravados. **Não
invalida, porque o registro não precisa crescer.** `settingsRecord_t` tinha um
`uint8_t reserved` de padding zerado, que virou `uint8_t themeId`:

- `sizeof` continua **24** — o `settings_size_check` (`settingsStore.c:45`) não
  muda;
- `fillFromModel()` faz `memset(r, 0, sizeof(*r))`, então **todo bloco já
  gravado lê `themeId == 0` = `THEME_ARDOSIA`** — o padrão certo, sem migração e
  sem perda;
- o CRC já cobria o byte;
- `isPlausible()` ganhou `if(r->themeId >= THEME_COUNT) return false;`.

**Por que crescer seria o caminho errado:** com `sizeof` em 28, o bloco de 24 é
recusado pelo backend **e** por `r.size != sizeof(r)`, e idioma, volume, brilho
e intervalos voltam à fábrica **em silêncio** — porque `splash.c:287` descarta o
retorno de `settingsStoreLoad()`.

> 💸 **Dívida registrada:** o comentário `Permite crescer o bloco sem quebrar
> leitores` está nos **três** stores (`settingsStore.c`, `calStore.c`,
> `alarmStore.c`) e é **contradito pelo código nos três** — todos fazem
> `r.size != sizeof(r)` → recusa. Se algum dia for preciso crescer de verdade, o
> conserto é de contrato (ler `size` com `<=` e um backend tolerante a tamanho)
> e tem de ser feito de uma vez para os três. Não misturar com tema.

### Como foi provado que nenhum pixel mudou

A auditoria confirmou, com prova mais forte que a minha:

- os 36 bytes de `.rodata` em `0x080662c4` são byte a byte o que os macros
  produziam;
- contabilidade fechada: **442 `bl lv_color_hex` → 6**, mais **436 `bl
  themeCol`**. Nenhum sítio perdido, nenhum criado;
- a sequência ordenada de cores foi reconstruída por função nos dois binários:
  **65 de 69 idênticas posição a posição**; as 4 restantes divergem só onde o
  GCC reaproveitou registrador, conferidas instrução a instrução.

Minha corroboração por histograma continua válida mas é **fraca**: 10.624 px
diferentes em 13,4 milhões, contra 8.388 que mudam entre **duas capturas do
mesmo binário**.

> ⚠️ **A captura não é determinística.** Comparar o *conjunto* de cores
> dominantes acusou 4 telas entre antes e depois, e **5** no controle sem
> mudança nenhuma. Relógio, lista de exames e o segundo do seletor mudam a cada
> rodada. Use contagem total de pixels por cor, não conjunto.

### 🔴 CORREÇÃO: por que o `.text` encolheu

Eu disse que "487 construções **inline** viraram chamadas". **Errado:**
`lv_color_hex` **nunca foi inline** — é função fora de linha em
`lvgl/src/misc/lv_color.c:282`. Antes e depois há um `bl`.

A economia real está no **argumento**:

```
antes:  ldr  r0,[pc,#120]   ; + uma palavra de 4 B no pool literal
        bl   <lv_color_hex>
agora:  movs r0,#11         ; imediato de 8 bits, sem pool
        bl   <themeCol>
```

Auditado símbolo a símbolo: **nenhum símbolo sumiu**, três apareceram
(`themeCol` 88 B, `s_temas` 36 B, `s_ativo` 1 B), e as funções que encolheram
são exatamente as que usam `COL_*`. Nada foi descartado pelo compilador.

### Medido — a rodada da auditoria

```
simulador   682 ok, 0 falhas        (eram 681; a assercao de nome virou laco)
firmware    0 errors, 7 warnings    os MESMOS 7, nenhum novo
            text 487.424   data 684   bss 2.473.144
verifica-nul  2.123 arquivos de texto, 0 NUL, controle negativo passou
```

O `text` subiu **56 bytes** contra os 487.368 do `e09e382`: e a guarda de NULL
do `themeName()` mais o `themeId` no `settingsStore`. Contra o commit anterior
ao mecanismo (`524c4e6`, 488.520) ainda esta **1.096 bytes menor**. O `bss` nao
mudou em nenhum dos passos.

**Controles negativos executados nesta rodada** — quatro, todos restaurados:

| sabotagem | resultado |
|---|---|
| papel no enum sem o valor | **erro de compilacao** ✅ |
| tema em `THEME_LIST` sem os valores | **erro de compilacao** ✅ |
| um valor de cor trocado | **1 vermelha**, a certa ✅ |
| NUL injetado em `Simulador/` | guarda acusa, `rc=1` ✅ |

### Onde ficou

| | |
|---|---|
| `App/gui/mdiTheme.h` | `THEME_TOKENS` e `THEME_LIST`, os enums gerados, os macros |
| `App/gui/mdiTheme.c` | valores por tema, tabela gerada, `_Static_assert` de completude |
| `App/settingsStore.c` | `reserved` → `themeId`, `sizeof` intacto em 24 |
| `App/app.cpp` | comentário sobre as cores cruas inertes |
| `Simulador/lvglsimulator.cpp` | `runThemeTests()`, 21 asserções |
| `tools/verifica-nul.sh` | passou a cobrir `Simulador/` |

`s_temas` fica em `.rodata` (**Flash**, `0x080662c4`), `s_ativo` é 1 byte de
`.bss`. `mdiTheme.c` entra sozinho nos dois builds: o `.pro` faz glob de
`App/gui/*.c` e o `.cproject` inclui `Application` inteiro.

### ✅ Os três temas, e o seletor (09/09/2026)

**As paletas saíram do estudo do Claude Design**, mapeadas papel a papel pela
estrutura dos artboards — não por frequência de cor. O método foi validado
contra o tema `1a`, que é o ardósia conhecido: o cartão do REE deu `BG_PANEL`, o
rótulo de VO₂ deu `TEXT_SEC`, os dois `stroke` do gráfico deram `ACCENT` e
`ACCENT_2`, e todos bateram com os macros de sempre.

| papel | ardósia | claro (1c) | contraste (1d) |
|---|---|---|---|
| `BG_APP` | `#080c10` | `#d8dce0` | `#000000` |
| `BG_SURFACE` | `#101418` | `#e8ecf0` | `#101418` |
| `BG_PANEL` | `#182028` | `#f0f4f8` | `#101418` |
| `BORDER` | `#283438` | `#a8b8c0` | `#486068` |
| `TEXT` | `#f0f4f8` | `#182028` | `#f8f8f8` |
| `TEXT_SEC` | `#a0b4b8` | **`#304048`** | `#a0b4b8` |
| `TEXT_TER` | `#789098` | **`#486068`** | `#a0b4b8` |
| `ACCENT` | `#18a898` | `#107868` | `#20c0a8` |
| `ACCENT_2` | `#387ca8` | `#285870` | `#58a8d8` |
| `ALARM` | `#d02c28` | `#d02c28` | **`#e85048`** |
| `WARN` | `#d09810` | **`#985810`** | `#d09810` |
| `OK` | `#289c58` | `#187840` | `#289c58` |

**Os quatro em negrito são MEUS, não do desenho.** O motivo de cada um está no
`mdiTheme.c`, no ponto onde alguém iria mexer:

- **`ALARM` e `WARN` não existiam nos mockups** — nenhum dos cinco artboards de
  tema mostra estado de alarme. Tiveram de ser escolhidos.
- **`claro/WARN`**: o âmbar do ardósia dá **1,86:1** sobre fundo claro. Reprova
  até como elemento gráfico. Escurecido, mesmo matiz quente: 4,07.
- **`claro/TEXT_SEC` e `TEXT_TER`**: o desenho punha `#486068` no secundário,
  com 4,84. Como o terciário tem de ser mais claro e ainda ficar acima de 4,5, a
  banda entre os dois seria de 4,50 a 4,84 — dois níveis de tinta que ninguém
  distingue. **A rampa inteira desceu uma casa**: o secundário escureceu e o
  valor do desenho virou o terciário.
- **`contraste/ALARM`**: `#d02c28` dá 3,59 sobre o painel deste tema, fraco
  justamente num tema cuja razão de existir é legibilidade. Clareado para 5,00.

### Contraste, medido e travado por asserção

A conta WCAG está escrita **no teste**, não pré-calculada: piso vindo de tabela
passaria verde depois de alguém mudar uma cor.

```
ok  ardosia:   tinta >= 4,5:1 em todo fundo (pior 4.89)
ok  ardosia:   acento/alarme >= 3,0:1        (pior 3.19)
ok  claro:     tinta >= 4,5:1 em todo fundo (pior 4.84)
ok  claro:     acento/alarme >= 3,0:1        (pior 3.74)
ok  contraste: tinta >= 4,5:1 em todo fundo (pior 8.56)
ok  contraste: acento/alarme >= 3,0:1        (pior 5.00)
```

O `BORDER` fica **fora** de propósito: é um fio de 1 px separando painel de
fundo, não carrega informação, e no tema que está na placa hoje ele dá 1,53.
Exigir 3,0 dele reprovaria a paleta em produção por uma linha decorativa.

> 💸 **Dívida conhecida, com o número.** `ALARM`, `WARN` e `OK` são usados como
> **texto** (8, 6 e 6 chamadas de `lv_obj_set_style_text_color`), então o piso
> correto para eles seria 4,5 e não 3,0. O `ALARM` do ardósia dá **3,19** sobre
> o painel — ou seja, **o tema que está na placa já não cumpre 4,5 para texto de
> alarme**. Subir isso muda a paleta de produção e é decisão de projeto.

### O seletor, e por que ele grava o tema "pendente"

Fica na tela **Ajustes gerais**, ao lado de Idioma e Formato de data — é ajuste
de conforto, e a tela de Configurações está cheia (a coluna direita dela vai até
y=434 numa página de 440). A coluna esquerda passou de passo 90 para **72 px**
para caber o quarto seletor.

O ponto que decide se isto funciona: **o seletor chama `themeSetPending()`, não
`themeSet()`.** Trocar o ativo com as telas montadas repintaria só os 87 sítios
que rodam depois da construção — o primeiro em até 100 ms, pelo `alarmTask` — e
a tela ficaria com **dois temas ao mesmo tempo**. Daí o aviso "Vale no próximo
arranque do aparelho." logo abaixo do campo, que não é cosmético.

O caminho completo:

```
seletor -> themeSetPending()  -> Voltar -> settingsStoreSaveIfChanged()
        -> byte themeId no registro de 24 bytes
        -> arranque seguinte -> settingsStoreLoad() -> themeSet()
        -> SplashInit monta as telas ja com o tema novo
```

### 🔴 O defeito que a asserção pegou

`loadGeneralScreen()` não sincronizava o seletor. Num aparelho com "Claro"
gravado, a tela abriria mostrando **"Ardósia"** — o widget nasce em zero e só
era sincronizado na troca de idioma. Passa por build, passa por captura (a
captura abre a tela num aparelho recém-iniciado, onde zero está certo) e só
apareceria em campo.

Consertado em `syncDropdownsToModel()`, ao lado dos outros três seletores que já
tinham o mesmo cuidado.

### Medido — os três temas e o seletor

```
simulador   725 ok, 0 falhas       (eram 682: +24 de trava de paleta,
                                    +6 de contraste, +13 do seletor)
firmware    0 errors, 7 warnings   os MESMOS 7
            text 488.176   data 684   bss 2.473.176
```

Contra o `c9405e9` (487.424 / 2.473.144): **+752 de `text`** — dois temas de
36 bytes cada em `.rodata`, mais o seletor, os três textos em três idiomas e
o par `themePending`/`themeSetPending` — e **+32 de `bss`**, que são os três
ponteiros de widget novos mais o byte do tema escolhido.

**Verificação visual**: as 35 telas foram recapturadas e a de Ajustes gerais foi
olhada. A primeira tentativa saiu errada de dois jeitos que só a imagem mostra —
o botão "Voltar" saía pela borda de baixo (o `applyMdiTheme()` põe 44 px de
altura nele, e não os 38 declarados) e o seletor novo aparecia com fonte menor,
porque aquela função estiliza **por widget nomeado** e não conhecia os novos.
Os dois corrigidos e conferidos na captura seguinte.

### 🔴 OS 105 PNGs: o tema claro NÃO é entregável (10/09/2026)

`HM_BL_THEME=ardosia|claro|contraste` foi acrescentado ao simulador — **antes**
do `main_app()`, como o tema exige, e recusando nome inválido com saída 2 para a
captura não sair inteira no tema errado sem ninguém notar. 3 × 35 = **105 PNGs**.

Primeiro, o que a captura confirmou: os três temas aplicam de verdade (fundo de
`01-inicial` bate com a expansão RGB565 de cada `BG_APP`), e **o arredondamento
do painel MELHORA o contraste** em quase tudo, +0,1 a +0,7 — só o alarme do claro
cai 0,02. Nenhum piso quebra por causa do RGB565.

**Mas o tema claro tem dois bloqueadores, e os dois têm a mesma raiz:**
`LV_THEME_DEFAULT_DARK 1` (`lv_conf.h:679`). O tema embutido da LVGL é escuro,
é aplicado ao display automaticamente, e **não conhece a nossa tabela**.

| defeito | medida | alcance |
|---|---|---|
| **Texto herdado branco** sobre fundo claro | relógio da barra **1,12:1**; "Marcador de evento" **1,07:1** | **33 das 35 telas**, 7.101 px |
| **Página transparente** mostra o fundo escuro da LVGL | rótulo "Idioma" **1,75:1** | `08-gerais` e `16-abertura` |

O primeiro: widgets que definem **fonte mas não cor** herdam o branco do tema
embutido. Os quatro botões empilhados do `calSettings.c` são o caso típico —
`lv_obj_set_style_text_font(...)` sem `text_color`. No escuro isso acerta por
acidente; no claro fica branco sobre branco. `07-configuracoes` é a pior tela:
**913 px**, com "Voltar", "Abrir ajustes gerais", "Calibração", "Serviço e
diagnóstico" e "Limites de alarme" todos ilegíveis.

O segundo é a escalada do achado BAIXO 7 da auditoria: `mainPageStyle` põe
`bg_opa = LV_OPA_0` e ninguém sobrepõe a **opacidade** — só a cor. A página fica
transparente e o que aparece é o fundo do tema embutido. Medido: `08-gerais` e
`16-abertura` têm fundo `#101418` **nos três temas**, inclusive no claro.

> O conserto provável é uma chamada de `lv_theme_default_init()` no arranque,
> com `dark` e a paleta vindos do tema ativo. **Não fiz**: isso muda a linha de
> base de estilo de TODO widget, inclusive no ardósia que está na placa, e é
> decisão de projeto — não de captura.

**O tema de alto contraste passou.** Os painéis se destacam do preto puro pelo
`#101418`, as bordas `#486068` separam (3,21 sobre o fundo, 2,83 sobre o painel),
os acentos ficaram nitidamente mais legíveis e nada depende de sombra — que é
bom também porque a LVGL desenha sombra em software.

**A tela de Ajustes gerais está conforme**: o seletor mostra "Claro" quando é o
escolhido (prova que o `themePending()` chega ao widget) e o "Voltar" cabe
inteiro. O problema dela é o fundo, não a geometria.

### ✅ As duas causas raízes, resolvidas (10/09/2026)

Nada de remendo em 33 arquivos. **Três** mudanças estruturais — a terceira
apareceu na medição e não estava prevista.

**1. O tema embutido da LVGL passou a seguir o nosso.** `themeInstallLvgl()`
(`mdiTheme.c`) chama `lv_theme_default_init()` com `dark = (tema != CLARO)` e as
cores primária e secundária vindas dos tokens, no lugar do azul e vermelho de
fábrica. Chamada no topo do `main_app()`, **antes do `appInit()`** — o tema só
vale para o que for construído depois.

**2. A página deixou de ser transparente.** `mainPageStyle` foi de
`LV_OPA_0` para `LV_OPA_COVER` com `bg_color = COL_BG_APP`. Ninguém sobrepunha
isso porque as telas sobrepõem a **cor** e não a **opacidade** — e cor sem
opacidade não pinta.

**3. A tinta dos botões, que as duas primeiras não resolveram.** O tema de
fábrica pinta o botão com a cor primária e escolhe a tinta *para ela*; o nosso
código sobrepõe o **fundo** do botão com `COL_BG_PANEL` e não sobrepõe a tinta,
então a premissa do tema quebra. Eram **27 rótulos em 10 arquivos**.

Resolvido num lugar só, do jeito que a própria LVGL documenta
(`examples/styles/lv_example_style_15.c`): um tema-filho com `apply_cb` que
acrescenta um estilo de `text_color` aos objetos da classe `lv_button`. Estilo
de tema fica **abaixo** do estilo local, então rótulo que já define a própria
cor — o "Iniciar gravação" sobre o acento — continua ganhando.

### Tema claro: as novas medidas

| caso | antes | depois |
|---|---|---|
| relógio da barra superior | **1,12** | **14,20** |
| rótulo "Marcador de evento" | **1,07** | **15,42** |
| botão "Voltar" (ajustes) | **1,07** | **15,42** |
| botão "Calibração" | **1,07** | **15,42** |
| botão "Limites de alarme" | **1,07** | **15,42** |
| rótulo "Idioma" (gerais) | **1,75** | **7,96** |

Todos acima do piso de **4,5:1** para texto. E a varredura de tinta herdada:

```
ANTES   33 telas de 35 com branco herdado,  7.101 px
DEPOIS   1 tela  de 35,                        83 px
```

### 🔴 Regressão no ardósia: o que mudou, item a item

O invariante pedido era aparência 100% idêntica no ardósia. **Os itens 1 e 2
cumprem; o item 3 não, e o número está aqui para a decisão ser sua.**

Medido por histograma global sobre as 35 telas, com o par de duas capturas do
**mesmo binário** como piso de ruído (**2.650 px**):

| mudança | pixels | veredito |
|---|---|---|
| item 1 (tema dinâmico + paleta dos tokens) | **0** acima do ruído | ✅ idêntico |
| item 2 (página opaca) | 990.072, **todos** em `08-gerais` e `16-abertura` | ✅ era o pedido |
| item 3 (tinta dos botões) | **40.410** | ⚠️ **decisão** |

O item 1 é o achado mais tranquilizador: trocar a primária de azul para
`#18a898` e a secundária de vermelho para `#d02c28` **não mexeu em um pixel** —
tudo que dependia delas já era sobreposto pelo `applyMdiTheme()`.

O item 3 é rótulo de botão saindo de branco puro (`#ffffff`, herdado) para
`COL_TEXT` (`#f0f4f8`): **−5.282 px de branco, +5.411 de `#f7f7ff`**, mais ~3 mil
de anti-aliasing. Em contraste sobre o painel, 21,0 → 18,4 — os dois muito acima
de qualquer piso, e a diferença é imperceptível a olho. **É alinhamento de cor,
não mudança de layout**: hoje os botões usam um branco e todo o resto da
interface usa outro.

> Se o invariante tiver de valer ao pé da letra, o item 3 pode ficar condicional
> ao tema claro — uma linha. Mas aí um tema futuro de fundo médio traz o defeito
> de volta, e o conserto deixa de ser estrutural.

### Medido — as duas causas raízes

```
simulador   725 ok, 0 falhas       (inalterado; nenhuma assercao olha pixel)
firmware    0 errors, 7 warnings   os MESMOS 7
            text 488.632   data 684   bss 2.473.176
```

**+456 de `text`** contra o `1ac70d9` (488.176): o `themeInstallLvgl()`, o estilo
de botão e o tema-filho. O `bss` **não mudou** — o tema-filho é alocado no heap
do LVGL, uma vez, e o estilo de botão é `static`.

O **tema de alto contraste** também foi conferido: mudou 1.028.726 px, e todos
pelo mesmo motivo do ardósia — `#101418` → `#000000` nas duas telas de fundo
vazado, mais a troca de branco por `COL_TEXT` nos botões. Nenhuma outra tela.

> ⚠️ As 725 asserções **não cobrem nada disto**. Elas não olham pixel. Toda a
> verificação desta rodada é captura e histograma — e a captura não é
> determinística, então o piso de ruído (2.650 px) tem de ser medido junto,
> sempre.

### O que ainda falta no tema claro

**Uma tela, 83 px:** `16-abertura`. É o **brilho decorativo** que varre a logo
(`splash.c:242`, `lv_color_white()` — a quarta cor crua que a auditoria já tinha
apontado). Num fundo claro ele some. A logo de baixo continua em `COL_TEXT` e
legível, então é efeito degradado, não tela quebrada.

Não inventei cor: "qual é o brilho de um destaque sobre fundo claro" é decisão
de desenho. `COL_ACCENT` funcionaria nos três temas, mas mudaria a abertura do
ardósia.

### ✅ DECIDIDO em 10/09/2026, e a rodada fecha aqui

**Item 3 — tinta dos botões: unificação global aprovada.** `COL_TEXT` em todos
os temas, sem condicionamento. Os 40.410 px de mudança no ardósia são aceitos:
alinhamento tipográfico é o comportamento correto, e manter dois brancos na
mesma interface era o defeito, não a correção. **Nenhuma linha muda** — é o que
já está no `09db478`.

**Brilho da abertura (`splash.c:242`): fica como está.** Efeito cosmético de
arranque, dois segundos, sem implicação clínica. O `lv_color_white()` continua
inventariado como a quarta cor crua fora da paleta, agora com decisão registrada
em vez de pendência.

### Os três temas, entregues

> ⛔ **CORRIGIDO em 10/09/2026 pela auditoria: o tema claro NÃO está
> entregue.** Tudo abaixo foi verificado pelo `HM_BL_THEME`, que aplica o tema
> antes do `main_app()`. Pelo caminho real de persistência, o tema salvo chega
> tarde e os botões saem em 1,00:1 — achado **A-01**, ver a seção da auditoria no
> topo e o [`AUDITORIA_TEMAS.md`](AUDITORIA_TEMAS.md). A tabela e as medidas
> abaixo continuam certas sobre o que medem; o que era falso é a palavra
> "entregues".

| | ardósia | claro | contraste |
|---|---|---|---|
| origem da paleta | a de sempre | estudo 1c | estudo 1d |
| tinta ≥ 4,5:1 em todo fundo | 4,89 | 4,84 | 8,56 |
| acento/alarme ≥ 3,0:1 | 3,19 | 3,74 | 5,00 |
| toda cor na grade RGB565 | ✅ | ✅ | ✅ |
| 35 telas capturadas e revisadas | ✅ | ✅ | ✅ |

**O caminho completo de uma troca de tema:**

```
seletor (Ajustes gerais) -> themeSetPending()
   -> Voltar -> settingsStoreSaveIfChanged() -> byte themeId, registro de 24 B
   -> arranque seguinte -> settingsStoreLoad() -> themeSet()
   -> themeInstallLvgl()  -> lv_theme_default_init(dark = tema != CLARO)
                          -> tema-filho com apply_cb (tinta dos botoes)
   -> appInit() monta as telas ja com tudo resolvido
```

**As três peças que fazem isso funcionar, e que não são óbvias:**

1. **`themeSetPending()` e não `themeSet()`** no seletor. Trocar o ativo com as
   telas montadas repinta só os 87 sítios que rodam depois da construção — o
   primeiro em até 100 ms, pelo `alarmTask` — e deixa a tela com dois temas ao
   mesmo tempo, atingindo a semântica de cor de alarme da IEC 60601-1-8.
2. **`themeInstallLvgl()` antes do `appInit()`**. O tema só vale para o que for
   construído depois.
3. **O tema-filho com `apply_cb`**, e não 27 remendos. O tema de fábrica escolhe
   a tinta do botão para a cor primária; nosso código sobrepõe o fundo e não a
   tinta. Um estilo na camada do tema resolve num lugar e deixa quem define a
   própria cor continuar ganhando.

### Números finais da rodada (build limpo de 10/09/2026)

```
firmware    0 errors, 7 warnings      os mesmos 7 de sempre, nenhum novo
            text 488.632   data 684   bss 2.473.176
            FLASH 489.316 B de 4 MB  ->  11,7%
simulador   725 ok, 0 falhas
capturas    105 PNGs (3 temas x 35 telas), todos 800x480
```

Trajetória do `.text` na rodada inteira, para quem for medir o custo depois:

| commit | `.text` | o que somou |
|---|---|---|
| `524c4e6` | 488.520 | antes do mecanismo |
| `e09e382` | 487.368 | tabela de cores (**−1.152**: imediato no lugar de pool literal) |
| `c9405e9` | 487.424 | X-macro, guarda de NULL, `themeId` |
| `1ac70d9` | 488.176 | os dois temas novos e o seletor |
| `09db478` | **488.632** | tema-filho da LVGL e página opaca |

Saldo da rodada: **+112 bytes** de `.text` para três temas, seletor,
persistência e o tema-filho. O `bss` subiu 32 bytes, dos ponteiros de widget do
seletor.

### O que continua em aberto

1. **A dívida de contraste do `ALARM` como texto.** É usado em
   `set_style_text_color` 8 vezes, então o piso correto seria 4,5 e não 3,0 — e
   o ardósia dá **3,19** sobre o painel. **O tema que está na placa já não
   cumpre.** Subir muda a paleta de produção; é decisão de projeto, não de tema.
2. **Nada disto rodou em placa.**

> ⚠️ **As 725 asserções não cobrem os temas visualmente.** Elas travam os 36
> literais, o contraste calculado e o comportamento do seletor — mas **não olham
> pixel**. A verificação de aparência foi captura mais histograma, e a captura
> **não é determinística**: o piso de ruído (2.650 px em 35 telas) tem de ser
> medido junto, sempre, com duas rodadas do mesmo binário.

---

## 🖐️ RODADA: o simulador para o painel de apresentação (08/09/2026)

> **Pergunta que abriu a rodada:** a apresentação vai rodar numa Advantech com
> toque — precisa tratar o clique? precisa de duplo clique?
>
> ~~**Resposta medida: não, e não.**~~ Mas a investigação achou outra coisa, e essa
> era grave.
>
> ❌ **Errado no painel de verdade (10/09/2026).** Com toque do Windows cada
> botão precisava de **dois toques**. A "medida" daqui era com evento sintético
> dentro do Qt e com a leitura do código; nenhuma passava pela pilha de toque do
> Windows. Ver a seção do topo.

### O painel muda o problema

Datasheet da Advantech: **7" TFT, 800×480**, pitch **192,6 × 179 µm**. Ou seja,
**a mesma resolução da interface**. Isso tem duas consequências opostas.

A boa: `displayScaleFor()` resolve para escala **1,0**, e o `mainwindow.ui` tem
todas as margens e o espaçamento em **0**. Em tela cheia os 800×480 do LVGL caem
um a um sobre os do vidro — sem reamostragem, sem faixa cinza. É a mesma
condição do LTDC no aparelho.

A ruim: **a janela não cabia na tela.** O construtor fazia
`setGeometry(100, 100, 800, 480)`. Num painel de 800×480 isso jogava 100 px para
fora pela direita, e mesmo em `(0,0)` a barra de título (~31 px) empurrava a
última faixa para fora por baixo — que é onde ficam "Continuar" e "Iniciar
gravação". **Sem tela cheia a apresentação não funcionava**, e `Ctrl+F` era a
única porta para ela, num painel que pode não ter teclado.

### O que foi respondido, e como

| pergunta | resposta | como foi medida |
|---|---|---|
| precisa de duplo clique? | **não** | `LV_EVENT_CLICKED` 55×, `LV_EVENT_DOUBLE_CLICKED` **0×** nos 20 arquivos de `gui/` |
| duplo toque acidental quebra? | **não** | programa Qt à parte: `press=2`. O `QWidget::mouseDoubleClickEvent` padrão repassa para `mousePressEvent`. Controle negativo (sobrescrevendo com corpo vazio): `press=1` |
| precisa tratar toque? | ~~**não**~~ **SIM** | ~~`AA_SynthesizeMouseForUnhandledTouchEvents = true` no Qt 6.11.1, medido; e nenhum `setAttribute` em `Simulador/` declara `WA_AcceptTouchEvents`~~ — era exatamente o defeito: o mouse que o Qt fabrica a partir do toque do Windows chega com o aperto **depois** da soltura. Corrigido em 10/09 |

> ⚠️ Eu tinha **suspeitado** que o duplo toque perdia o segundo clique. Estava
> errado, e o controle negativo é o que mostra que o teste enxergaria se eu
> estivesse certo.

### As três correções

**1. Nasce em tela cheia** — `setWindowState(Qt::WindowFullScreen)` no
construtor, antes do `show()` do `main()`. E `displayScaleFor()` passou a saber
se vai para tela cheia: aí usa `screen()->geometry()` sem descontar os 80 px da
barra de título, porque em tela cheia ela não existe. Num monitor 1920×1080 isso
sozinho subiu a escala de 2,0 para **2,25**, que preenche a altura exata.
`Ctrl+F` continua saindo e agora recalcula a escala nos dois sentidos.

**2. O toque não fica mais grudado** — `m_left_button_down` só voltava a `false`
no `mouseReleaseEvent`. Perdido o release (teclado virtual do Windows subindo,
notificação roubando a ativação no meio do toque), o `touchpad_read_cb` devolvia
`PRESSED` para sempre e a tela ficava como se houvesse um dedo encostado — só
sai reiniciando. `MainWindow::event()` agora solta em `WindowDeactivate` e
`TouchCancel`. **Não em `Leave`**: durante um arrasto o Qt agarra o mouse e o
`Leave` chega em movimento legítimo, o que cancelaria a panorâmica do gráfico de
tendências.

**3. O clique engolido pela rolagem** — passando de `TOUCH_SCROLL_LIMIT` px de
escorregão, o LVGL classifica o toque como rolagem e **não entrega o clique**:
manda `SCROLL_THROW_BEGIN` no lugar de `LV_EVENT_CLICKED`
([lv_indev.c:1526](HM_BL/Application/Library/lvgl/src/indev/lv_indev.c)). Não há
volta — o clique some ainda que o dedo retorne ao ponto de partida.

O padrão da LVGL é **10 px**, que nestes painéis é 1,79 mm no 7" e 1,36 mm no 5"
`RK050HR18` do DK2. Duas mudanças:

- `TOUCH_SCROLL_LIMIT 20` em `mdiTheme.h`, aplicado em `main_app()` (`app.cpp`)
  a **todos** os indev de ponteiro. Ali, e não no arranque de cada plataforma:
  o simulador e o firmware criam o indev em arquivos diferentes e um dos dois
  esqueceria.
- `wd_patientSetupPage` passou de `LV_DIR_VER` para **`LV_DIR_NONE`**. Essa
  página **nunca rolou por dedo**: quem a rola é o `lv_obj_scroll_to_y()` das
  linhas 282/288/803, para o campo acompanhar o teclado, e o `folga` de `KB_H`
  existe só para dar curso a essa chamada. Era a única das 39 telas exposta ao
  engolimento — as outras 38 removem `SCROLLABLE`.

> A chave que tornou isso possível: **`lv_obj_scroll_to_y()` não consulta o
> `scroll_dir`.** Ele passa por `lv_obj_scroll_by_bounded`, que só limita pelo
> tamanho do conteúdo. Quem consulta é o `lv_indev_find_scroll_obj`
> (`lv_indev_scroll.c:343`) — ou seja, exatamente o caminho do dedo, e só ele.

### A bateria cresceu: 654 → **661**, e 7 delas são inéditas em espécie

**As 654 anteriores nunca atravessaram o `indev`.** Elas clicam com
`lv_obj_send_event()`, que entrega o evento direto ao widget — o próprio
comentário do `whoGetsTouchAt()` já dizia isso. O classificador de rolagem, o
`indev_proc_press` e o `indev_proc_release` eram **código morto para a bateria**.

`runTouchTests()` move o mesmo estado que o `touchpad_read_cb()` lê, com tempo
real passando entre as leituras (o indev é lido a cada 16 ms, e rajada de
`lv_timer_handler()` não faz o relógio andar).

```
ok  toque pelo indev chega ao botao
ok  escorregar 15 px nao perde o clique (o padrao 10 perderia)
ok  escorregar 40 px vira rolagem e o clique some     <- controle POSITIVO
ok  no cadastro, escorregar 40 px ainda clica
ok  a janela principal foi encontrada
ok  ganhar o foco NAO solta o toque                   <- controle do handler
ok  perder o foco solta o toque preso
```

**Controle negativo executado.** Devolvi os dois valores ao estado anterior
(`TOUCH_SCROLL_LIMIT 10` e `LV_DIR_VER`), recompilei e rodei:

```
FALHA escorregar 15 px nao perde o clique (o padrao 10 perderia)
FALHA no cadastro, escorregar 40 px ainda clica
== FALHOU: 2 ==
```

Exatamente as duas esperadas, e só elas — o que também mostra que nenhuma das
outras 659 depende desses valores. Restaurado: **661 ok, 0 falhas**.

A guarda de regressão do `LV_DIR_NONE` **já existia** e ficou verde: `campo
coberto faz a tela subir` mede o `lv_obj_scroll_to_y` e ficaria vermelha se a
mudança tivesse quebrado o teclado.

> ⛔ **NÃO rode a bateria com `-platform offscreen`.** Perdi uma rodada nisso:
> dá **5 falhas** (amostragem do exame, passo do gráfico, botão − da calibração,
> data de nascimento) que **não existem** na plataforma normal. Mesmo binário,
> mesmo commit: `offscreen` → `FALHOU: 5`, normal → `tudo certo`. Antes de
> atribuir uma falha à sua mudança, confira em qual plataforma você rodou.

### Medido

```
simulador   661 ok, 0 falhas          (plataforma normal, nao offscreen)
firmware    0 errors, 7 warnings      os MESMOS 7 de antes, nenhum novo
            text 488.520   data 684   bss 2.473.144
```

O `text` subiu **40 bytes** contra os 488.480 do pacote entregue: e o laço que
varre os indev em `main_app()`. O `bss` não mudou.

### O que NÃO foi verificado

- **Nada disto rodou num painel de 800×480.** A partida em tela cheia foi vista
  rodando aqui; o encaixe 1:1 vem da aritmética da escala mais as margens zero
  do `.ui`, não de medição naquela tela.
- **Nada disto rodou em placa**, como todo o resto.
- **Os dois pacotes já entregues ao Ricardo são anteriores a esta rodada**:
  carregam 654 asserções e nenhuma das três correções. Se forem regravados,
  precisam ser refeitos a partir daqui.

---

## 📦 RODADA FECHADA: HM_BL autocontido, driver de LTDC pronto sem estar ligado, legado apagado (04–05/09/2026)

> **Sete commits, todos em `main` e empurrados.** A rodada atravessou dois dias:
> `3c6bdf2` a `bc72d50` em 04/09 à noite, `dda25d5` e `7c74b89` em 05/09.
>
> | | |
> |---|---|
> | `3c6bdf2` | HM_BL autocontido — 1878 arquivos movidos |
> | `1e6ecac` | driver de LTDC preparado, inerte por construção |
> | `787bad8` | documentação alinhada ao caminho novo |
> | `252c6f6` | legado do H743 apagado, −225.782 linhas |
> | `bc72d50` | `.ld` da bancada salvo no repositório |
> | `dda25d5` | espec do MAG4, que sai da empresa |
> | `7c74b89` | nomenclatura dos documentos de entrega |
>
> 🔴 **NADA DESTA RODADA FOI VERIFICADO EM HARDWARE.** Build verde, mapa fechado
> e 654 asserções verdes provam que o código é consistente consigo mesmo — não
> que a placa acende. A distinção está escrita nos lugares onde alguém iria
> procurar, e é o que a bancada resolve.

### 1. A aplicação mudou de lugar — `3c6bdf2`

`Aplicacao/` deixou de ser pasta irmã e passou a ser **`HM_BL/Application/`**,
dentro do projeto. 1878 arquivos movidos com `git mv`, todos registrados como
rename.

**Por quê:** o `.project` tinha um `<linkedResources>` apontando para
`PARENT-1-PROJECT_LOC/Aplicacao`. Com ele, `Open Projects from File System`
apontado para `HM_BL/` exige a pasta irmã existir ao lado — num pacote só do
`HM_BL` ela não está, o `Application` entra como link quebrado e **todos** os
include paths de `${ProjName}/Application` caem juntos, com três erros que não
citam a aplicação. Foi o que travou o Ricardo em 01/09. A decisão de 02/09 de
mantê-las irmãs está anotada como revertida, com o argumento preservado, mais
abaixo neste documento.

O que motivava a separação **não se perdeu**: continua não havendo cópia. O
simulador compila a mesma árvore, agora por `../HM_BL/Application`.

Sete arquivos apontavam para o caminho antigo: `.project`, `.cproject` (16
paths), `Makefile`, `QtLvgl.pro` (45), `verifica-nul.sh` e os dois scripts de
`Docs/`. O `sourceEntries name="Application"` **não** mudou — a pasta física
ficou com o nome que o recurso ligado tinha.

### 2. O driver de LTDC da LVGL entrou, e está inerte de propósito — `1e6ecac`

`Core/Src/lvgl_port.c` e `Core/Inc/lvgl_port.h`, vindos do port de referência da
LVGL para este kit (recebido do Ricardo em 04/09). **Ninguém chama
`lvgl_port_init()`.** Quem entrega o quadro continua sendo o `flush_cb` do
`main.c`, pelo BSP. Conferido com `nm`: zero símbolos de `st_ltdc` no ELF, porque
sem chamador o `--gc-sections` descarta tudo.

O `lv_st_ltdc.c` já estava na árvore desde sempre e compilava vazio: o
`lv_conf.h` nunca definiu `LV_USE_ST_LTDC`. Nós tínhamos escrito à mão o que ele
faz pronto.

> 🔴 **A TROCA ESPERA A BANCADA. São quatro dependências, e nenhuma se valida
> sem a placa.** Estão numeradas no cabeçalho de `Core/Inc/lvgl_port.h`:
>
> 1. o driver declara `extern LTDC_HandleTypeDef hltdc;` com o nome cravado; o
>    BSP chama o dele de `hlcd_ltdc`.
> 2. `USE_HAL_LTDC_REGISTER_CALLBACKS` — **já feito**, sem isso nem compila.
> 3. **não existe `LTDC_IRQHandler` neste projeto**, e o NVIC do LTDC nunca é
>    habilitado. Em modo direto o driver *espera* o evento de reload: sem a
>    interrupção, `flush_wait_cb` bloqueia para sempre. Interface congelada, sem
>    log.
> 4. quem configura os pinos do LTDC é o `LTDC_MspInit` de dentro do BSP, que
>    sairia junto com o `BSP_LCD_InitEx`. Repor são os ~57 blocos de GPIO do
>    `HAL_LTDC_MspInit` do CubeMX.
>
> Juntas, fazem da troca uma reescrita da subida do display inteira, removendo um
> caminho que roda na placa desde 28/08. **Build verde e mapa fechado não provam
> nada aqui** — a tela pode ficar preta com os dois perfeitos.

**O linker script da bancada está guardado no repositório**, em
`HM_BL/Docs/hardware/PASSO2-linker-RAM2-750K.ld.proposto` — `RAM2` de 750K em
`0x20000000` e `RAM` de 2258K em **`0x200BB800`**. Ele e a troca do `main.c` são
inseparáveis: com `RAM2` levando 750K e o `main.c` ainda declarando os seus
`FB1`/`FB2` na `.bss`, são três framebuffers para a memória de dois e o link
estoura em 161.640 bytes.

> A extensão `.proposto` é a salvaguarda. O build continua usando
> `HM_BL/STM32U5G9ZJTXQ_FLASH.ld`, com a `RAM` única de 3008K, e um arquivo
> parado em `Docs/` é inerte para o CDT — a opção do linker aponta para o nome
> exato. **Não foi criado branch de bancada de propósito:** um branch contendo
> só o `.ld` não compilaria, e um branch que quebra no primeiro build engana
> mais do que ajuda.

> ⚠️ **`0x200BC000` está errado, e o linker não reclamaria.** 750K vale
> `0xBB800`. Arredondar para `0x200BC000` mantendo 2258K põe o fim em
> `0x202F0800`, 2048 bytes além do fim físico da SRAM — e a conta por região
> ainda fecha, então o link passa.

### 3. Decisões de formato registradas

**RGB565 continua**, contra os 24 bits do port do Ricardo. São 375 KB a menos por
framebuffer, é o que já roda na placa, e é o que faz o `DEMO=1` caber. Em RGB888
o `DEMO=1` não cabe: `demoExams` empurra para 906K contra 758K disponíveis.

**`LV_USE_NEMA_VG` fica em 0.** O `lv_conf.h` dele liga, e isso custa um pool de
**385 KB** — visível no `.map` dele, em `lv_draw_nema_gfx_stm32_hal.o`. Adotar o
`lv_conf.h` dele inteiro falharia duas vezes: por esses 385 KB e por
`LV_MEM_SIZE 192K`, abaixo do nosso pico medido de 219K.

**A LVGL dele é 9.6.0-dev**, a nossa é 9.5.0, com **1103 arquivos diferentes** em
`src/`. Não subimos: as 661 asserções estão validadas contra a 9.5.0, e trocar
versão junto com a camada de vídeo mudaria duas variáveis ao mesmo tempo.

### 4. Armadilhas encontradas nesta rodada

- **`LV_USE_ST_LTDC` tem de ser guardado por `#ifdef QT_SIM`.** O `lv_st_ltdc.c`
  faz `#include "main.h"` *dentro* da própria guarda, e o `.pro` do simulador
  compila `src/` inteiro, recursivo, com `Simulador/main.h` no `INCLUDEPATH`.
  Ligado dos dois lados, o Qt compila o driver do LTDC contra o `main.h` errado.
- **Reabrir `src/drivers` em cheio não funciona.** A aposta de que todo driver se
  protege atrás do próprio `#if LV_USE_<algo>` cai em 3 segundos:
  `lv_nuttx_libuv.c` inclui `lvgl_private.h` antes da guarda. São 24 exclusões
  nominais, deixando só `display/st_ltdc` entrar.
- **Regex sobre o `.cproject` mordeu pela terceira vez neste projeto.** Colapsar
  `||` em `|` no arquivo todo corrompe a opção `Defaults` do CDT, que usa `||`
  como separador **com campos vazios**. Mexer só dentro do atributo `excluding=`,
  e conferir que a contagem de `||` não mudou.
- **`git mv` indexa a renomeação, mas não as edições posteriores.** O primeiro
  commit do passo 1 saiu com os 1878 arquivos movidos e **sem** as sete correções
  de caminho — um commit que não compila. Corrigido por `--amend` antes do push.
- **A sessão atravessou a meia-noite, e datei coisa de 05/09 como 04/09.** Pego
  ao fechar, conferindo os carimbos dos próprios commits em vez da memória. Uma
  frase em `PORTE_U5.md` dizia que a seção 6 mudara em 04/09 quando mudou em 05.
  Data escrita de cabeça envelhece igual a comentário.

### 5. O passo 4 fechou: `MDCAP_FW/` não existe mais — `252c6f6`

181 arquivos fora do índice, 162 MB de `Debug/` fora do disco, **−225.782
linhas**. Era firmware do STM32H743, que não linka desde 11/08 de propósito.
Recuperável por `git show`.

> ⚠️ **A pasta não era só legado.** Olhando antes de apagar apareceram NOVE
> arquivos versionados que são da camada de **aplicação** — viva, e que só mudou
> de lugar. Foram resgatados:
>
> `MDCAP_FW/tools/` → **`tools/`** — cinco utilitários de fonte e i18n, entre
> eles o `ufl-verbatim.py`, que confere se a licença Ubuntu exibida no produto é
> verbatim.
>
> `MDCAP_FW/Docs/Font/` → **`HM_BL/Docs/Font/`** — o `UFL-1.0.txt` oficial e as
> duas `.ttf`. **Os três existiam só ali dentro**, e o `UFL-1.0.txt` é artefato
> de conformidade.

**Uma ferramenta que envelheceu, achada por rodar o resgate em vez de supor que
funcionava.** O `ufl-verbatim.py` acusa `DIFERE` — e não é não-conformidade: a
UFL bate inteira, e o que vem depois são outras licenças que a tela passou a
exibir (NemaGFX / Think Silicon). A premissa dele era "a tela mostra exatamente a
UFL, e nada mais", e caiu quando o NeoChrom entrou. Falta recortar a seção da UFL
antes de comparar. Documentado no cabeçalho do próprio arquivo, porque ferramenta
que acusa falha falsa manda alguém caçar defeito onde não há.

### 6. A documentação foi alinhada — `787bad8`, `dda25d5`, `7c74b89`

As citações ao caminho antigo se dividiam em três casos, e só um era renomear:

| caso | o que era | o que foi feito |
|---|---|---|
| **A** | caminho que só mudou de lugar | renomeado |
| **B** | afirmação que virou **falsa** | reescrita, com o que era antes marcado e datado |
| **C** | registro histórico datado | **fica** |

O caso B era a maioria: os documentos *ensinavam* um modo de falha que o
`3c6bdf2` eliminou — "não marque *Copy projects into workspace*", "as duas
pastas têm de continuar irmãs", "o build morre com três erros".

> **A decisão de 02/09 de manter as pastas irmãs está anotada como revertida**,
> com o argumento preservado. Ele continua correto no plano conceitual e mesmo
> assim perdeu, porque cobrava um preço que só apareceu no uso. Apagá-lo faria
> uma auditoria futura reabrir a discussão sem saber que ela já foi tida.

Dois documentos saem da empresa e foram tratados à parte. No
`ESPEC_INTERFACE_MAG4.md`, além dos caminhos, havia um **símbolo renomeado**
(`MDCAP_MAG_BAUD` → `HM_BL_MAG_BAUD`) — caminho errado o leitor contorna,
símbolo errado não — e dois números errados: **359 → 619** verificações e
**25 → 35** telas, ambos medidos rodando as ferramentas, não deduzidos de
contagem de código.

No `PORTE_U5.md` a seção 6 inteira **mandava rodar `check-arm-u5.sh`**, apagado
com o `MDCAP_FW`. Reescrita com as duas verificações que valem hoje, ambas mais
fortes que o `-fsyntax-only` que ela descrevia.

**Ficaram 9 menções a MDCAP nos documentos de entrega, e são de propósito:** o
bloco defensivo sobre o Eclipse continuar mostrando `MDCAP_FW` num workspace que
já importou o H743 (esse nome é o que a pessoa **vê na tela**; trocá-lo tornaria
o aviso inútil), o `-DMDCAP_DEMO` do incidente datado de 31/08, e frases que
registram quando cada coisa mudou de nome.

### 💸 Débito técnico REV-34 — blindagem do `_sbrk` (pós-bring-up)

**Não é impeditivo para a bancada.** Fica registrado aqui porque a decisão de
adiá-lo foi tomada de propósito, em 05/09/2026, e não por omissão.

O `_sbrk` linkado vem de **`libnosys.a`** (`HM_BL.map:281`) e **não valida limite
nenhum**: avança `heap_end` sem comparar com `_Min_Heap_Size`, com `_estack` nem
com o `MSP`. Logo o `_Min_Heap_Size = 0x400` do `.ld` **não impõe nada** — o
comentário ali (*"o link PARA aqui"*) vale só para o `.bss`.

Medido no build de 05/09: `.bss` termina em `0x20259B68` e `_estack` é
`0x202F0000` — **592 KB entre o fim das variáveis e a pilha, sem guarda**, sem
MPU e sem padrão de preenchimento. O pior quadro isolado que os `.su` do projeto
registram é de **2.904 bytes** (`fillFromFile`, `Application/App/gui/calCharts.c:318`).

**Por que não urge:** o LVGL aloca sobre pool estático em `.bss` (TLSF,
`LV_STDLIB_BUILTIN`, 512 KB), e não pelo heap da libc. O `malloc` é alcançável
por `new` em alguns módulos, mas não é caminho crítico de tempo de execução.

> ⚠️ O comentário de `Core/Src/syscalls.c:32` justifica não acrescentar `_sbrk`
> dizendo que "o do linker script ja e usado". A afirmação é **falsa nos dois
> lados**: quem entra é o da `libnosys`, e o pool do LVGL não está no heap da
> libc. Quem seguir esse comentário vai acreditar num limite que não existe.

**O que fazer, na etapa de hardening do produto:** `_sbrk` próprio que confira o
topo contra `__get_MSP()` (com folga), devolva `(void *)-1` em vez de permitir
colisão silenciosa, e dispare asserção de pânico. Achado por auditoria
independente em 05/09/2026.

### 📦 O PACOTE DE ENTREGA — como foi montado e o que foi provado (06/09/2026)

Objetivo declarado: o Ricardo extrai, abre, aperta Build e Run, e a tela acende.
Sem passo manual.

**Como montar.** Com `zipfile` do Python, e **não** com `tar`:

```python
import os, zipfile
EXCLUI_DIR = {'Debug', 'build', '.git'}
EXCLUI_EXT = {'.o', '.d', '.su'}
with zipfile.ZipFile(destino, 'w', zipfile.ZIP_DEFLATED, compresslevel=6) as z:
    for dirpath, dirnames, filenames in os.walk(base):
        dirnames[:] = [d for d in dirnames if d not in EXCLUI_DIR]
        for f in filenames:
            if os.path.splitext(f)[1] in EXCLUI_EXT: continue
            cheio = os.path.join(dirpath, f)
            z.write(cheio, os.path.relpath(cheio, raiz_pai).replace(os.sep, '/'))
```

Sai com **23,4 MB** (108,0 MB crus, compressão 4,6×). As duas pastas de artefato
somavam **975 MB** — `Debug/` 495 MB e `build/` 480 MB (esta última é do
`Makefile`, e é fácil esquecer).

> ⛔ **NÃO use `tar -a -c -f saida.zip ...`.** Foi o que eu fiz em 06/09, e o `-a`
> **não honrou a extensão**: os dois pacotes saíram **TAR com nome `.zip`**.
> Magic `0x484d5f42` e `0x53544d33` em vez de `PK`. O Explorer do Windows recusa,
> e o destinatário recebe um link que não abre. Descoberto pela auditoria de
> liberação de 08/09.
>
> Custou também o tamanho: o tar não comprimia nada. 109,7 → **23,4 MB** e
> 184,7 → **95,0 MB** ao virar ZIP de verdade.
>
> 🔴 **E a lição de método é a pior parte.** Eu tinha "verificado" o pacote
> extraindo com `tar -xf` — **a mesma ferramenta que o criou**. Tar lê tar. Isso
> nunca provou que o descompactador do destinatário abriria. **Verificar com a
> ferramenta que produziu não é verificar**: o teste tem de usar a ferramenta do
> CONSUMIDOR. Ver [[verificar-com-a-ferramenta-que-produziu]].

> **Os `demos/` (30 MB) e `examples/` (11 MB) do LVGL FICAM**, embora estejam
> excluídos do build e nunca compilem. Não é desleixo: o LVGL é SOUP no sentido
> da IEC 62304, e entregar um subconjunto podado muda o que "LVGL 9.5.0"
> significa no registro. Rastreabilidade vale mais que 41 MB.

**O que foi PROVADO, e não presumido:** o zip foi extraído num diretório limpo e
compilado em workspace novo — **0 errors, 7 warnings** — e o binário saiu **byte
a byte igual** ao da árvore: `text 488480 / data 684 / bss 2473144`.

> Ressalva de método: testei por `-import` (o motor do *Import > Existing
> Projects*), não pelo assistente *Open Projects from File System* da janela, que
> não dá para acionar por linha de comando. ~~Como o projeto é autocontido desde
> `3c6bdf2`, os dois terminam no mesmo lugar~~ — mas quem confirmou foi o build,
> não a GUI.
>
> ❌ **A conclusão estava errada (10/09/2026).** Não terminavam no mesmo lugar:
> faltavam ao `.project` as naturezas de STM32, que o build headless não usa e a
> janela usa. ~~Na máquina do Ricardo o pacote abriu *"sem target"*.~~ (O
> "sem target" do Ricardo foi procedimento dele, não isto: o pacote sem as
> naturezas compilou e rodou na placa.) A ressalva apontava o buraco exato e eu
> passei por cima dele. Ver a seção do topo.

Descoberta de passagem: o `.text` **não varia mais** com a pasta de extração. O
caminho embutido pelo `assert` é relativo ao projeto (`../Application/Fonts/...`),
então dois builds de caminhos absolutos bem diferentes deram tamanho idêntico. Os
documentos ainda avisam que varia — resíduo da estrutura antiga.

#### O `.launch`: limpo, mas com uma armadilha de operação

Auditado em 06/09 porque é exatamente o arquivo onde o projeto do Ricardo trazia
o serial da sonda dele cravado. O nosso está limpo:

```
stlink_check_serial_number = false      -> autodetecta qualquer ST-LINK
stlink_txt_serial_number   = ""
PROGRAM_NAME               = "Debug/HM_BL.elf"    (relativo ao projeto)
loadList                   = fPerformBuild: true, fDownload: true
caminho absoluto de disco  = nenhum
enableRtosProxy            = false      (o "threadx" ali é resíduo inerte)
```

> 🔴 **`DEBUGGER_STOP_AT_MAIN = true`.** Vale no modo **Debug**, não no **Run**.
> Quem clicar no **besouro 🐞** grava e **para no `main()`** — tela preta
> esperando *Resume*, com cara de "não funcionou". Tem de ser a **seta verde ▶**.
>
> Está avisado em `HM_BL/PRIMEIRA-GRAVACAO.md` e no roteiro de WhatsApp. É o
> falso defeito mais provável desta entrega.

#### A subida é autônoma — conferido no código e no ELF

Ordem medida: clock → cache → shim → **LCD em RGB565** → toque → GPU → LVGL →
fontes → aplicação. A tela sobe **antes** de qualquer coisa que possa falhar.

- toque **tolerante**: `s_toqueOk = (BSP_TS_Init(...) == BSP_ERROR_NONE)`; falhando,
  acende o LED verde e segue sem toque;
- `magUartInit()` não bloqueia; `usbCdcInit()` falha em silêncio por projeto;
- o `diagLcdPuro()`, que **não retorna**, está atrás de `#if HM_BL_DIAG_LCD` —
  provado no ELF por `nm`: **zero símbolos de diagnóstico** no binário entregue.

### 🔀 CAMINHO B: a aplicação dentro do port do Ricardo (08/09/2026)

Existem **dois** pacotes agora, e a diferença importa.

| | caminho A — produção | caminho B — o do Ricardo |
|---|---|---|
| base | o nosso `HM_BL/` | o `lv_port_stm32u5g9j-dk2` dele |
| LVGL | **9.5.0**, com as 661 asserções validadas | **9.6.0-dev** |
| HAL | 1.6.3 coerente | 1.5.0 **com drivers 1.6.3 enxertados** |
| cor | RGB565 | RGB565 (era 888; ver abaixo) |
| `text/data/bss` | 488.480 / 684 / 2.473.144 | 663.204 / 400 / 1.697.832 |
| avisos | 7 conhecidos | **146**, sendo 132 de API obsoleta |
| pacote | `C:\dev\Capnografo\HM_BL-entrega.zip` | `C:\dev\Capnografo\STM32U5G9J-DK2-ThreadX-HM_BL.zip` |

**O caminho A continua sendo o de produção.** O B existe porque foi o que o
Ricardo pediu em 04/09 — e porque tê-lo pronto responde *"e se usarmos o port
dele?"* com medida em vez de opinião.

> ~~A premissa que motivou o pedido dele **já não vale**: ele disse que o nosso
> projeto não estava no padrão da IDE, e era verdade naquele dia, por causa do
> `<linkedResources>`. O `3c6bdf2` resolveu isso.~~
>
> ❌ **Valia, sim, até 10/09/2026.** O `3c6bdf2` resolveu o `<linkedResources>`,
> mas o `.project` continuou sem as naturezas de STM32. Ver a seção do topo.

**Onde a integração está guardada:** `HM_BL/Docs/port-ricardo/` tem os **oito
arquivos modificados** dentro do projeto dele, mais o `LEIA-ME.md` com a receita
de remontagem. O projeto inteiro e o zip ficam **fora do repositório** — carregam
a LVGL dele, 180 MB. Guardar só o delta é o que é irreproduzível; o resto se
remonta a partir do original dele e da nossa `Application/`.

#### As quatro coisas que a receita "só jogar os arquivos" não previa

1. **`LV_MEM_SIZE` 192K é menor que o nosso pico medido de 219K.** Não trava com
   erro: `LV_ASSERT_MALLOC` dispara e o handler é `while(1)`. Sem crash, sem log,
   em tela diferente a cada execução. Os 192K serviam ao `lv_demo_benchmark`.
2. **`LV_USE_NEMA_VG=1` custa 385 KB** de pool — medido no `.map` do port dele.
3. **RGB888 custa 375 KB a mais POR framebuffer.** Com `DEMO=1` o link estourava
   em **154.056 bytes**. Daí a volta ao RGB565, que é o formato em que esta
   interface foi desenhada e validada.
4. **`MX_GPU2D_Init` colidia com `BoardShim_Gpu2dInit`** — `multiple definition
   of 'hgpu2d'`. Ficou o nosso, provado na placa em 29/08.

> ⚠️ **As quatro peças do RGB565 sobem juntas:** `lv_conf.h`, o `PixelFormat` do
> `MX_LTDC_Init`, o tamanho de `buf_direct_2` no `lvgl_port.c` e o `.ld`. Mexer
> numa só dá **imagem embaralhada, não erro** — o LTDC lê com um formato o que o
> LVGL escreveu com outro. Está escrito nos três arquivos.

#### Memória, medida no `.map`

```
RAM   0x200bb800 / 0x234800  = 2258 KB      .bss 1658 KB   FOLGA 599 KB (27%)
RAM2  0x20000000 / 0x0bb800  =  750 KB      framebuffer 1, fora do .bss
```

#### O `.launch` dele tinha dois defeitos de portabilidade

`stlink_check_serial_number=true` com o serial `002200234142501520353451` cravado,
e `log_file` apontando para `D:\STM32U5G9J-DK2\...`. Os dois removidos.

> **Ficou em autodetect, e não com o serial dele cravado.** Cravar funciona numa
> placa e falha calado em qualquer outra — é exatamente o defeito que o arquivo
> original tinha. Autodetect serve a sonda dele **e** a qualquer outra.

#### O que este caminho ainda não responde

- **132 avisos de API obsoleta** da 9.6.0-dev: `lv_obj_add_flag`,
  `lv_obj_remove_flag`, `lv_obj_has_flag`. Funcionam; as nossas asserções foram
  validadas na 9.5.0.
- **HAL misturada.** Compilou; compilar não é executar.
- ~~**Nunca rodou em placa** — nem este nem o caminho A.~~ **Corrigido em
  10/09/2026:** o B rodou na placa do Ricardo, pesado (ver a seção no topo).
  O pacote A nunca foi gravado como pacote, mas o mesmo código, compilado
  pelo Makefile (GRAVAR-3), rodou fluido.

### ✅ AUDITORIA DE LIBERAÇÃO DOS DOIS PACOTES (08/09/2026)

Feita antes de mandar os links ao Ricardo. Os pacotes foram extraídos em sandbox
descartável e **compilados de lá** — não do original.

| | **A — `HM_BL-entrega.zip`** | **B — `STM32U5G9J-DK2-ThreadX-HM_BL.zip`** |
|---|---|---|
| tamanho | **23,4 MB** (108,0 crus, 4,6×) | **95,0 MB** (179,7 crus, 1,9×) |
| magic PKZIP · CRC | ✅ · ✅ todos | ✅ · ✅ todos |
| pasta raiz | `HM_BL/` única, 0 soltos | `STM32U5G9J-DK2-ThreadX/` única, 0 soltos |
| arquivos | 2.307 | 5.765 |
| `.git/` · `Debug/` · `build/` · `.o/.d/.su` | 0 · 0 · 0 · 0 | 0 · 0 · 0 · 0 |
| lixo de SO | 0 | 0 |
| build em sandbox | **0 errors, 7 warnings** | **0 errors, 146 warnings** |
| `text/data/bss` | 488.480 / 684 / 2.473.144 | 663.204 / 400 / 1.697.832 |

O pacote B **produziu `.hex` e `.bin`** no build da sandbox — os conversores que
foram ligados no `.cproject` dele funcionam.

#### ⚠️ Orçamento de caminho: o pacote B quebra a extração em pasta funda

Descoberto porque a primeira extração **falhou no meio**, num arquivo da LVGL —
o limite de 260 caracteres do Windows.

| | caminho mais longo dentro do zip | a pasta de destino pode ter até |
|---|---|---|
| A | 104 chars | **155 chars** |
| B | 126 chars | **133 chars** |

`C:\WORKSPACE\` gasta 13 e sobra folga. Mas num caminho fundo o descompactador
**para no meio e deixa a árvore pela metade**, com erro fácil de fechar sem ler.
Entra no recado do WhatsApp.

#### Falsos positivos, para não serem reinvestigados

- Os "caminhos absolutos" no `Makefile` do pacote A são a **lista de busca do
  toolchain** (`C:/ST D:/ST E:/ST` mais `%LOCALAPPDATA%` e `%USERPROFILE%`),
  genérica por projeto. Nenhum arquivo aponta para a máquina de origem.
- Os **121 `.bin`/`.hex`** do pacote B são ativos de teste da LVGL dele
  (`cogwheel.A8.bin` e afins), em `lvgl/tests/`, que o `.cproject` já exclui do
  build. Zero vieram do nosso build.
- O `.cproject` do pacote B referencia a biblioteca do NemaGFX por
  `${workspace_loc:/${ProjName}/...}` — **variável**, não caminho cravado. O
  caminho absoluto que aparece no log de build é o Eclipse resolvendo em tempo
  de compilação, e resolve certo na máquina de quem abrir.

### 💸 Débito técnico REV-36 — caminho absoluto no empacotador (menor)

`HM_BL/Docs/gera-bats-de-gravacao.py:30-31` escreve num caminho **absoluto e
cravado na máquina de origem**:

```
C:/Users/thiag/OneDrive/Área de Trabalho/Capnografo/u5-amanha/binarios-prontos
```

(no arquivo o `Á` está escrito como escape `\u00c1`, então procure por
`u5-amanha` e não pelo acento.)

Ele não roda em outra máquina sem edição, e o `binarios-prontos/` que os
documentos de entrega citam sai **daí** — a pasta não está no repositório, e isso
é comportamento, não arquivo perdido. A auditoria de 06/09/2026 reportou a
ausência como defeito; está registrado em `HM_BL/LEIA-ME.md` que não é.

**Correção, quando o empacotamento for revisto:** derivar o destino da raiz do
repositório (ou receber por argumento), em vez de cravar. Menor — só morde quem
tentar empacotar noutra máquina.

### 🔴 OS DOIS PRIMEIROS COMANDOS DE BANCADA — antes de qualquer outra coisa

Assim que a STM32U5G9J-DK2 estiver no SWD (cabo USB-C no CN8, o STLINK-V3EC é
embarcado), **estes dois vêm antes de gravar qualquer coisa nova.** Os dois saem
da auditoria adversarial de 05/09/2026, e nenhum dos dois se responde sem a placa.

**1. Ler o option byte da ECC da SRAM3.**

```
STM32_Programmer_CLI -c port=SWD -ob displ
```

O `.ld` declara 3008 KB de SRAM contígua, e isso **depende de a ECC da SRAM3
estar desligada**. Com ela ligada a SRAM3 cai de 832K para 768K e o mapa ganha um
buraco em `0x20190000`.

> ⚠️ **A conta de 05/09 estava incompleta, e o erro era para menos.** Ela dizia
> que só o `FB1` caía no buraco. Medido de novo em 06/09, por `nm -S`, com a
> aritmética fechada:
>
> | | endereço | dentro do buraco |
> |---|---|---|
> | buraco (ECC ligada) | `0x20190000..0x201A0000` | 65.536 B |
> | `FB2` | `0x200E0BC0..0x2019C3C0` | **50.112 B** |
> | `FB1` | `0x2019C3C0..0x20257BC0` | **15.424 B** |
> | | | soma: 65.536 — fecha exato |
>
> **Os DOIS framebuffers caem lá**, e os 50.112 que eu havia atribuído ao `FB1`
> são a sobreposição do `FB2`.
>
> **E são SÓ eles.** Varredura por `nm -S` em 06/09: exatamente dois símbolos
> atravessam o buraco, `FB1` e `FB2`. Nenhuma variável de aplicação, nenhum pool
> do LVGL, e — o que importa para diagnosticar — **nem `g_bootStep`, nem
> `g_falta`, nem `g_gpu2dErro`**, todos em `0x20257BCx`, acima do buraco. O
> caminho de diagnóstico por SWD sobrevive.

### 🔴 O desfecho: a placa MORRE NO ARRANQUE, e não mostra faixa na tela

A primeira versão desta seção dizia "faixa corrompida ou queda em uso". **Está
errado, e o mecanismo é o seguinte** (correção de 06/09/2026):

O `.bss` vai de `0x200002A0` a `0x20259B54` e **atravessa o buraco**. O
`Reset_Handler` zera essa faixa inteira, no `FillZerobss`, **antes do `main()`**.

No Cortex-M33 o barramento AHB **não descarta escrita em região reservada em
silêncio**: levanta `PRECISERR`, que escala para `HardFault_Handler` — e o
handler é `b .`, laço infinito.

> **Portanto: a placa trava no arranque, antes do primeiro LED.** Sem tela, sem
> pisca, sem log. Indistinguível de placa com defeito de fábrica para quem não
> souber disto.
>
> O piscar alternado topo/rodapé que a versão anterior descrevia seria o desfecho
> se o acesso fosse descartado em silêncio — e não é. Fica registrado só para não
> ser reintroduzido: `FB1` sujaria ~9,6 linhas no topo e `FB2` ~31,3 no rodapé,
> alternando por quadro.

O linker não detecta nada disso, porque `LENGTH(RAM) = 3008K` é **afirmado, não
sondado**.

Este comando está pedido no `.ld` desde 26/08 e **nunca foi rodado**.

#### Se a ECC estiver LIGADA: as saídas, e uma que NÃO funciona

> ⛔ **ENCOLHER `LENGTH(RAM)` NÃO RESOLVE.** Esta foi uma sugestão minha em
> 06/09/2026 e está **errada**. Fica registrada porque parece plausível e
> alguém vai propor de novo.
>
> O buraco está em **offset 1600 KB da ORIGIN** — no MEIO da região, não no fim.
> Reduzir de 3008K para 2944K corta o **topo** (`0x202F0000` → `0x202E0000`). O
> linker aloca de baixo para cima, então `FB2` (`0x200E0BC0`) e `FB1`
> (`0x2019C3C0`) **não se movem um byte** e continuam atravessando os mesmos
> 65.536 bytes proibidos.
>
> O binário sairia com falha idêntica e um `.ld` afirmando que o assunto foi
> tratado. Pior que não fazer nada.

**As saídas que funcionam, em ordem de preferência:**

**(a) Desligar a ECC** pelo Programmer (`-ob ...`), conferindo a polaridade do
bit no manual **antes** de gravar option byte — errar polaridade em OB trava a
placa.

**(b) Particionar a RAM em duas regiões**, pulando o buraco. É a única saída por
software, e exige alocação seletiva — não basta mexer em `LENGTH`:

```
RAM_LOW    0x20000000 .. 0x20190000    1600 KB
   (buraco 0x20190000 .. 0x201A0000      64 KB — ninguém aloca aqui)
RAM_HIGH   0x201A0000 .. 0x202F0000    1344 KB
```

Medido em 06/09, com os números do binário de hoje — **cabe, com folga**:

| | precisa | região | sobra |
|---|---|---|---|
| `FB1` + `FB2` | 1500 KB | `RAM_LOW` (1600) | **100 KB** |
| resto do `.bss` + `.data` + pilha | 915 KB | `RAM_HIGH` (1344) | **428 KB** |

> ⚠️ Duas coisas que a implementação exige, e que não são triviais:
>
> 1. os framebuffers precisam de **seção nomeada** (`__attribute__((section(".fb")))`)
>    com bloco `>RAM_LOW` no `.ld`. Sem isso o linker põe o `.bss` inteiro na
>    primeira região que couber, e nada garante que os FBs fiquem embaixo.
> 2. `_estack` e `._user_heap_stack` passam a sair de `RAM_HIGH`. Esquecer isso
>    faz a pilha nascer em cima do framebuffer.

**(c) Conviver** — não recomendado. Com o desfecho sendo HardFault no arranque,
nem é opção: a placa não sobe.

### 💸 REV-37 — o `.ld` particionado, a fazer

Não implementado. A decisão sensata é levar as duas saídas prontas para a
bancada: se o `-ob displ` mostrar a ECC ligada, ou se desliga o bit (a) ou se
grava um binário que convive com ela (b). Hoje só a (a) está pronta, e ela
depende de mexer em option byte.



**2. Antes de habilitar qualquer interrupção do LTDC, tratar o `LTDC_IT_RR`.**

```
nm HM_BL.elf | grep LTDC_IRQHandler      # hoje: W, no mesmo endereço do Default_Handler
```

Medido: `HAL_LTDC_Reload()` faz `__HAL_LTDC_ENABLE_IT(hltdc, LTDC_IT_RR)`
**incondicionalmente** (`stm32u5xx_hal_ltdc.c:1530`), e o `main.c:476` chama
`BSP_LCD_Reload(...VERTICAL_BLANKING)` **a cada quadro**. Ou seja: a interrupção
de reload já está armada hoje, e o `RRIF` fica pendente sem ninguém limpar.

> ⚠️ **`LTDC_IRQHandler` é `weak` e resolve para `Default_Handler`, que é laço
> infinito.** No instante em que alguém fizer `HAL_NVIC_EnableIRQ(LTDC_IRQn)` —
> que é a dependência 3 de `lvgl_port.h` — a interrupção **já pendente** despacha
> na hora e o firmware trava ali. A ISR tem de existir **antes** do
> `EnableIRQ`, não depois.
>
> O cabeçalho de `lvgl_port.h` atribuía o congelamento ao `flush_wait_cb`. Está
> corrigido: o `Default_Handler` chega primeiro, e por outra porta.

### 7. O que a próxima sessão precisa saber, em uma tela

- 🟢 **BANCADA LIBERADA em 06/09/2026, no `74d8f3b`.** Os dois impeditivos de
  código foram fechados: o NaN no pipeline do sensor (REV-35.1) e a tabela de
  endereços SWD que apontava para dentro do framebuffer (REV-35.2). Árvore limpa,
  sincronizada com `origin` nos dois sentidos.

  > O ponteiro é `74d8f3b` e não o commit desta linha: é ele que fecha os
  > impeditivos. Este aqui só registra o fato.

  **654 asserções** verdes, medidas com o armazenamento persistente apagado
  antes. Firmware: 0 errors, 7 warnings, `text 488480 / data 684 / bss 2473144`.

  O remote ainda se chama `MDCAP_FW.git` — decisão administrativa adiada de
  propósito.

  🔴 **O primeiro comando na bancada continua inegociável**, e é o único que pode
  transformar build verde em corrupção inexplicável:
  `STM32_Programmer_CLI -c port=SWD -ob displ`. Se `SRAM3_ECC` estiver ativo,
  **pare e não grave** — 65.536 bytes dos dois framebuffers estão no buraco.
- 📦 **O pacote de entrega está montado e testado**, em
  `C:\dev\Capnografo\HM_BL-entrega.zip` (23,4 MB, fora do repositório).
  Extraído e compilado em workspace novo: 0 errors, binário byte a byte igual ao
  da árvore. Ver a seção do pacote, acima, para como remontar.
- **A troca do BSP pelo driver de LTDC é o próximo passo, e ele é de BANCADA.**
  As quatro dependências estão numeradas em `HM_BL/Core/Inc/lvgl_port.h`; a pior
  é a ausência de `LTDC_IRQHandler`, que congela a interface sem log.
- **O `.ld` da bancada está no repositório**, em
  `HM_BL/Docs/hardware/PASSO2-linker-RAM2-750K.ld.proposto`. Não foi criado
  branch de bancada de propósito: um branch com só o `.ld` não compilaria.
- **O MAG nunca falou com um módulo real.** `mag_uart.c` compila e o transporte
  troca, conferido no opcode — mas nunca foi ligado num MAG.
- ~~**Faxina que sobra:** os `603` nos `.txt` do pacote~~ — **FEITA em
  05/09/2026.** Todo documento diz agora **654**, o valor medido (eram 643 ate o REV-35 somar 11). As citações
  datadas por emissão (a tabela de colunas do `RELATORIO_SW_FW.md` e a frase
  das emissões anteriores) ficam como estão: são registro do que cada emissão
  mediu, e reescrevê-las seria falsificar histórico. Sobrava também
  entregue, deixados de propósito porque o zip já entregue diz 603; e a linha 19
  do `ESPEC_INTERFACE_MAG4.md`, que afirma "29 casos no simulador" — número que
  não consegui medir com confiança e por isso não troquei.


### 8. AUDITORIA ADVERSARIAL — o que ela pegou, e por que ela vale

Três rodadas de revisão independente, com agentes de contexto limpo instruídos a
**falsificar** as minhas afirmações, não a confirmá-las. Elas derrubaram **seis**
coisas que eu havia dado por certas, e **nenhuma apareceria em build verde**:

| # | o que eu afirmei | o que era |
|---|---|---|
| 1 | *"NADA COMUTA NESTE COMMIT"* (`1e6ecac`) | a flag do LTDC mudava a ordem de energização do painel no `BSP_LCD_InitEx` |
| 2 | bloco de calibração blindado contra não-finito | `calFactorsSetRefO2/CO2` aceitavam NaN |
| 3 | pipeline blindado depois de corrigir dois arquivos | `valuesPlausible()` aceitava NaN, e o alarme não tocava |
| 4 | quatro "diretórios de build limpos" | o estado morava em `AppData\Local\QtLvgl`, fora deles |
| 5 | só o `FB1` cai no buraco da ECC | os **dois**, e a soma fecha os 65.536 B |
| 6 | encolher `LENGTH(RAM)` desvia do buraco | o buraco está no MEIO; encolher corta o topo e não move nada |

**O padrão é sempre o mesmo: proxy tratado como fato.** Comentário lido como
código, diretório novo confundido com estado limpo, flag declarada inerte sem
conferir o que ela mexia, aritmética feita pela metade.

#### O que fez a auditoria funcionar

**Controle negativo obrigatório.** Sem ele a suíte é decoração. Dois resultados
que só apareceram por sabotagem dirigida:

- sabotar `isPlausible()` deixava **zero** asserções vermelhas antes do REV-30, e
  deixa **uma** depois. O caminho de leitura do `calStore` inteiro — magic,
  versão, tamanho, CRC, plausibilidade — era código morto para o teste.
- das duas guardas de NaN do REV-35, **só uma tem dentes**: tirar a da raiz
  (`sensors.c`) derruba 9 asserções; tirar a do `valuesPlausible()` derruba
  **zero**. Está escrito no próprio `calorimeter.c` que aquela é defesa em
  profundidade sem cobertura — prometer teste que não existe é o defeito que a
  auditoria toda existiu para pegar.

#### Onde a auditoria ERROU, e por que registrar isso importa

Ela não é oráculo. Dois achados não se sustentaram:

- **"a bateria falha 618/643 na primeira execução"** — não reproduz. Quatro
  execuções de estado zerado deram 643/643. O auditor havia envenenado o próprio
  armazenamento compartilhado com as sabotagens e atribuiu a falha ao HEAD.
- **"`binarios-prontos/` não existe, e as referências são defeito"** — a pasta é
  **artefato de empacotamento**, gerada por `Docs/gera-bats-de-gravacao.py`. Os
  documentos estão certos para quem lê o zip; erravam só para quem lê o
  repositório, que não dizia isso. Virou nota, não remoção.

> **A lição de método:** quem sabota para controle negativo **envenena estado
> compartilhado**. Limpar entre experimentos, e nunca atribuir ao HEAD uma falha
> medida depois de sabotar sem restaurar. Ver
> [[diretorio-novo-nao-e-estado-limpo]].

---

## 🔬 ESTEIRA SDD: três blocos auditados e blindados (04/09/2026)

Trabalho conduzido como grafo de três nós, **um bloco por vez**, com corte
cirúrgico decidido antes de abrir cada um:

1. **Nó 1 — contrato.** Extrai interfaces e invariantes das declarações e das
   máquinas de estado, confronta com o código, aponta divergências. Sai matriz
   para aprovação **antes** de qualquer auditoria ou código.
2. **Nó 2 — auditoria.** Só as perspectivas necessárias. Cada crítica com
   arquivo, linha e justificativa técnica.
3. **Nó 3 — patch e validação**, com raio de impacto conferido, não presumido.

> **A regra que se provou:** nada entra sem **controle negativo**. Quebrar o
> código de propósito e exigir que a asserção fique vermelha. Verde que não
> ficaria vermelho não é validação — é decoração.

### A infraestrutura de validação — leia isto antes de auditar qualquer coisa

| camada | validador | força |
|---|---|---|
| `HM_BL/Application/` | simulador Qt, **661 asserções** | comportamental, segundos |
| `HM_BL/Core/` | só o build, 1m20s | **compila**, e nada mais |

`HM_BL/Core/` não tem cobertura comportamental, e nenhum script resolve: é
estrutural. `mag.c` é testável porque o transporte é *injetado*; `mag_uart.c`
não é porque escreve em registrador. Fechar isso é decisão de arquitetura.

**Rodar o simulador** (Qt 6.11.1 + MinGW já instalados):

```
export PATH="/c/Qt/6.11.1/mingw_64/bin:/c/Qt/Tools/mingw1310_64/bin:$PATH"
qmake <repo>/Simulador/QtLvgl.pro -spec win32-g++ "CONFIG+=debug"
mingw32-make -f Makefile.Debug -j8
HM_BL_NAVTEST=nav.log ./debug/QtLvgl.exe     # escreve o relatório e sai
```

**Build headless do HM_BL:**

```
stm32cubeidec.exe --launcher.suppressErrors -nosplash \
  -application org.eclipse.cdt.managedbuilder.core.headlessbuild \
  -data C:\ws -import C:\dev\Capnografo\Capnografo\HM_BL \
  -cleanBuild HM_BL/Debug
```

> ⚠️ O `-import` exige **barra invertida**. Com `C:/dev/...` o Eclipse lê o
> `C:` como esquema de URI e morre com `No file system is defined for
> scheme: C`. Perdi uma rodada nisso.

Os `check-arm*.sh` estão **superados, não quebrados**: compilam para
`cortex-m7` (core errado) e são `-fsyntax-only`, e o cabeçalho deles já mandava
preferir um build de verdade — que agora existe e linka. A única parte que
valia foi resgatada para `tools/verifica-nul.sh`.

### Bloco 1 — MAG · `mag.c` + `mag_uart.c` (604 linhas)

Contrato conferido contra a `ESPEC_INTERFACE_MAG4.md`: três comandos
(`0xC1`/`0xCB`/`0xCF`), CR no fim, 115200 8N1, PC10/PC11 no CN1 — **tudo
conforme**, e `0xEB` segue sem ser emitido, como a spec manda.

**Corrigido** (`630769f`): os contadores de diagnóstico da UART eram `uint16_t`
e subiam livres. A 115200 sem drenagem, o de perdidos dava uma volta a cada
**5,7 s e passava por ZERO** — lido por SWD no instante errado, dizia "nenhuma
perda" durante perda contínua. Saturam em `uint32_t`.

**Decidido NÃO vetar:** a guarda dos 40 s existe e é testada, mas os dois
chamadores do produto descartam o retorno (`examFlow.c:153`, `testFlow.c:928`).
Travar o exame antes do bring-up paralisaria o resto do produto. Reabrir na
bancada, junto com a resposta `0xF3`.

**Malha aberta:** nada lê `0xF2`/`0xF3`/`0xFB`/`0xFE`. "Calibrado" significa
"passaram 40 s", nunca "o MAG confirmou".

### Bloco 2 — Calibração · `calStore` + `calibration` (643 linhas)

**Corrigido** (`9e99794`), dois defeitos da mesma família — o aparelho fazendo
a coisa errada em silêncio:

- `calStoreSaveIfChanged()` devolvia `false` por três motivos e os três
  chamadores descartam. Em `DEMO=0` não há backend: a calibração terminava com
  a tela normal e **nada** podia observar que não houve gravação. Agora há
  `calSaveResult_t` + `calStoreLastSaveResult()`. O enum começa em
  `CAL_SAVE_NEVER` **de propósito** — com `OK` valendo zero, o getter afirmaria
  "gravou" antes da primeira gravação.
- `calFactorsSet()` validava só o id, e quem escreve por ela é o driver do MAG.
  Um NaN entrava no modelo, era gravado, e no arranque seguinte fazia o bloco
  **inteiro** ser recusado — com a tela culpando "registro corrompido" por uma
  amostra ruim. Predicado agora é **um só**, `calFactorsIsMeasurable()`,
  compartilhado com o `calStore`.

**Guarda de `-ffast-math` em `calibration.c`.** Sob `-ffinite-math-only` o
compilador fica autorizado a assumir que NaN não existe e **poda a
verificação** — e trocar de idioma não salva, o truque `v != v` cai pela mesma
licença. A defesa é `#error` na entrada. Conferido no desmonte que as três
comparações são emitidas no M33, contra `0x7f7fffff`, `+1e6` e `-1e6`.

**Decidido NÃO consertar (opção c):** `calBackend_t.load` devolve `bool`, então
"nunca gravou" e "gravado e ilegível" chegam iguais e viram `CAL_STORE_EMPTY`.
A forma é compartilhada com `settingsBackend_t` e `examBackend_t`; mexer nas
três antes de existir Flash real não se paga. Revisar quando ele entrar.

> 🔴 **Pendência que destrava o bloco:** não há meio de gravação no produto. Em
> `DEMO=1` o backend é um vetor em RAM (`demo_backends.c`); em `DEMO=0` não há
> backend nenhum. O alvo definitivo é a última página de Flash interna (ou
> EEPROM I2C, se entrar na BOM), e foi decidido **não** acoplar com a HAL antes
> de a placa chegar.

### Bloco 3 — Alarmes · `alarms.c` + `alarms.h` (602 linhas)

O bloco mais bem testado dos três: dez dos doze invariantes já tinham caso.

**Corrigido** (`e10ab34`): havia **duas portas** para calar o alarme. A
canônica é `alarmsSilence()` — 120 s, decai no tique, só arma com alarme em
curso, rearma na subida de prioridade. A outra era `hmbl.monitor.silent`, lido
em `driveTone()`: booleano **sem prazo**, que `alarmsAudioPaused()` não
reportava. Um termo num `if` contornava quatro invariantes de uma vez.

Não chegou a fazer estrago — quem o ligava era `silent()`, que nunca teve
chamador; o sino sempre apontou para `silenceEvent()` → `alarmsSilence()`. Era
**arma carregada, não tiro dado**, e estava exportada em `app.h`. Saiu por seis
pontas, incluindo a macro órfã `DEFAULT_SILENT_MODE`.

**Caso novo:** piso de 10% de volume — o único invariante da matriz sem
asserção. A norma proíbe desligar alarme por configuração e o slider vai a
zero; quem segura é `effectiveVolume()`.

**Decidido MANTER como está:** `alarmsTick` soma a constante `ALARM_TICK_MS`
(100) em vez do tempo decorrido, e o temporizador do LVGL pode atrasar.
Avaliado e recusado: *jitter* de dezenas de ms numa escala de 120 s não é risco
clínico; delta real **quebraria a bateria** (`lv_timer_handler` roda durante os
testes, com esperas de até 8 s em `lvglsimulator.cpp:1451`); e relógio
injetável poluiria `alarms.c` com abstração que ele não deve ter.

### Infraestrutura consertada nesta sessão

- **`tools/verifica-nul.sh`** (`7610c4a`) — a guarda de byte NUL resgatada do
  `MDCAP_FW` **antes do passo 4**. Um NUL cru faz `grep` e `ripgrep` pularem o
  arquivo calados: "nenhum resultado" vira "não procurei", e já aconteceu no
  próprio `ESTADO_DO_PROJETO.md`. Dois defeitos corrigidos no resgate: a
  exclusão nunca excluía (`grep -v` com `|` literal) e a guarda não se testava.
  Agora tem **controle negativo embutido** — fabrica um NUL e exige que o
  detector o encontre antes de dizer que o repositório está limpo.
- **`.gitignore`** (`3e71114`) — dizia `**/QtLvgl/build/`. A pasta virou
  `Simulador/` na migração e a regra ficou órfã: **1186 arquivos de build
  entraram no repositório**, 1166 deles `.o`, 74 MB. Removidos.
- **O simulador não era recompilado desde a migração.** O Makefile gerado, de
  31/08, ainda apontava para `Core/Application/`. O `.pro` está certo desde
  01/09 — só o build gerado ficou para trás.

### Onde eu errei, e a causa (para não repetir)

1. **Afirmei que `ALARM_TECH_CALIB_EXPIRED` não era levantado.** É — em
   `alarms.c:317,321` — e bloqueia o exame em `examFlow.c:302`. A fonte foi um
   comentário em `calStore.h:56-58`, verdadeiro até 18/08 e nunca atualizado.
   **Li comentário como se fosse código.**
2. **Afirmei que o sino desligava o áudio.** Ele sempre apontou para
   `alarmsSilence()`. Presumi o handler pelo nome da função em vez de seguir o
   `lv_obj_add_event_cb`.
3. **Medi cobertura procurando `patient` e `settings`** nas asserções. Elas são
   em português.

As três têm a mesma forma: conclusão tirada de um proxy em vez da fonte.

### Faxina de documentação pendente

- `calStore.h:56-58` — o comentário que causou o erro acima. **Adiado de
  propósito** para não misturar diffs entre módulos.
- **`603` está velho (hoje 619)** em `HM_BL/LEIA-ME.md:397`,
  `HM_BL/Docs/COMPILAR-NO-CUBEIDE.txt:64,445` e
  `HM_BL/Docs/UART-DO-MAG-COMO-USAR.txt:440`. Não mexi: o zip entregue diz 603
  e o código dele produz 603 — estão coerentes entre si. Atualizar junto com o
  próximo pacote, medindo na hora.
- `ESPEC_INTERFACE_MAG4.md:416` diz "359 verificações" e aponta para
  `MDCAP_FW/...` e `MDCAP_U5/...`, caminhos mortos. **Este documento sai da
  empresa.**
- O remoto ainda é `github.com/thiagosaraiv4/MDCAP_FW.git`. O nome sobrevive à
  pasta que o passo 4 vai apagar.

### Próximo bloco, já decidido

**`examStore`, caminho de GRAVAÇÃO** — `Begin → Append → End | Abort`, mais
`Note`, `IsRecording`, `RecordingId`, o formato do cabeçalho e o índice.
Leitura, listagem, `Delete` e `ExportCsv` ficam para um segundo passe: exportar
para pendrive é outro problema e já tem cobertura direta.

Por quê: **1053 linhas**, o maior módulo da cadeia (que inteira são 1993, três
vezes os blocos anteriores — não cabe num passe). É onde mora o prontuário. E
as funções do caminho de escrita **não são chamadas pelo nome** por caso
nenhum — só indiretamente pelo `examFlow`, o que testa o par e não o contrato
do store. Os modos de falha que importam (backend recusando no meio de uma
gravação, o que `Abort` deixa no disco) só se alcançam chamando direto.

---

## ✅ MIGRAÇÃO HM_BL: passos 1, 2 e 3 FEITOS. Falta o 4 (02/09/2026)

### Onde os arquivos estão agora

```
HM_BL/               firmware   (era MDCAP_U5)  build gerenciada do CubeIDE
HM_BL/Application/   fontes     (era MDCAP_FW/Core/Application)
Simulador/           661 testes (era MDCAP_FW/QtLvgl)
MDCAP_FW/            APAGADA em 04/09/2026 — o passo 4, feito
```

### Ponto de retorno

`git reset --hard passo-3-ok` — marca no estado verificado, com a build
gerenciada funcionando. A `passo-2-ok` continua existindo, um passo atrás.

### O que já está provado

| | |
|---|---|
| passo 1, renomear | binário **idêntico** (488.276) e 603/603 |
| passo 2, mover | 488.260, e os **16 bytes explicados**: a string `__FILE__` do path encurtou |
| limpeza final | 488.260 inalterado; **MDCAP zero** em código, build e nome de arquivo |
| **passo 3, build gerenciada** | **488.232**; os 28 bytes têm **duas** causas, não uma (ver abaixo) |
| **revisão de 02/09** | dois revisores independentes; **4 defeitos meus** e 3 anteriores, todos corrigidos |
| **as 4 variantes** | viraram configurações, conferidas pelo que receberam — e em 02/09 **reduzidas a uma** (ver abaixo) |
| **documentação** | seis arquivos varridos; zero `MDCAP_U5` na entrega |

### ✅ Passo 3, feito: o CubeIDE compila sem `make`

`.cproject` é build gerenciada de verdade — o CDT gera o makefile a partir das
opções. Debug e Release dão o mesmo `.text` e **0 erros, 7 avisos** — este texto
dizia "compilam limpas", que se lê como sem avisos. Os sete são preexistentes
(`const` em `stbtt`, variáveis não usadas, um segmento RWX).

Os **28 bytes** contra o Makefile têm **duas causas que quase se cancelam** — eu
escrevi "uma flag só" até a revisão de 02/09 achar a segunda:

| seção | Makefile | gerenciada | |
|---|---|---|---|
| `.text` | 380.712 | 380.668 | **−44** — `-fno-use-cxa-atexit` |
| `.rodata` | 106.912 | 106.928 | **+16** — um `__FILE__` **absoluto** |

E `data`/`bss` batem **no total**, por compensação entre seções (`.data` −8 e
`.fini_array` +8; `.bss` −4 e `._user_heap_stack` +4), não seção a seção.

> 🔴 **PENDÊNCIA ABERTA: o binário da build gerenciada não é reprodutível.**
> Ele embute `C:/dev/.../Application/Fonts/gl_true_type.c`, de um `assert`, porque
> o CDT compilava a pasta por caminho **absoluto** (ela era *linked
> resource*). Noutro diretório o mesmo commit dá 488.224. O build do Makefile é
> reprodutível: MD5 idêntico em duas pastas diferentes. Para equipamento médico
> isso significa que o binário não é rastreável ao commit sozinho.
>
> **Medido de novo em 02/09, agora na pasta do cliente:** o build pelo botão,
> em `...\OneDrive\Área de Trabalho\Capnografo\HM_BL-CubeIDE-02-09-2026\`,
> deu `.text` **488.296** — 80 bytes acima dos 488.216 daqui, com `data` e `bss`
> idênticos. É a mesma causa e é previsível, mas confirma que **cada máquina
> gera um binário diferente do mesmo commit**.
>
> **`-ffile-prefix-map` não resolve, e eu testei:** o `${ProjDirPath}` expande
> certo, mas vira `.../HM_BL/..`, e o gcc casa prefixo por **texto**, não por
> caminho normalizado — a flag nunca casa e vira no-op **silencioso**. Tirei em
> vez de deixar uma correção de mentira. As duas saídas reais são `-DNDEBUG`
> (muda comportamento: `assert` deixa de abortar) ou fazer a aplicação deixar
> de ser *linked resource* (muda estrutura). Nenhuma é para decidir sozinho.

> 🔻 **DECIDIDO EM 02/09/2026, DEPOIS DA REVISÃO: o projeto passa a ter UMA
> configuração** — `Debug`, o aparelho completo **com a GPU NeoChrom**. Build,
> Run, gravar, sem escolher variante. As outras quatro saíram do `.cproject`, e
> os três `.launch` extras com elas.
>
> **A configuração que sobra é a COM a GPU, e isso está sustentado:** o
> NeoChrom foi provado na placa em **29/08/2026**, e em 01/09 a placa foi lida por SWD rodando essa variante — `g_bootStep = 8`,
> `g_falta = 0`, **`g_gpu2dErro = 0`**, e o *framebuffer* baixado mostra a
> interface **desenhada** (`Docs/capturas/2026-09-01-tela-inicial-por-swd.png`).
>
> **O que isso custa:** sai o diagnóstico de LCD, o único binário que separa "o
> painel não liga" de "o software travou antes de desenhar" — e ele continua
> como binário pronto 0, só não se recompila mais pela IDE.
>
> **O que não se perde:** as quatro continuam no pacote como **binários
> prontos**, com `.hex` e `.bat` para gravar por duplo clique. O que saiu foi
> recompilá-las pela IDE. As configurações estão na marca `passo-3-revisado`, e
> voltam com um `git checkout`.
>
> A documentação foi varrida: **zero menções** a configuração que não existe.
>
> ⚠️ Esta linha dizia, até 02/09 à noite, que *"a primeira gravação passou a
> recomendar o binário 1 pronto"*. **Isso foi desfeito na revisão seguinte** do
> mesmo dia: o `LEIA-ME.md` recomenda **Build e depois Run**, e só manda gravar
> o binário 1 se a tela ficar preta com a luz acesa. Escrevi a recomendação de
> manhã, quando eu ainda achava que a GPU nunca tinha rodado.

As quatro variantes de então, com o que cada uma recebeu:

| configuração | defines | biblioteca | text | bss |
|---|---|---|---|---|
| `Debug` | `HM_BL_DEMO=1` | com nemagfx | 488.232 | 2.473.144 |
| `DIAG-LCD` | `+ HM_BL_DIAG_LCD=1` | com | 18.916 | 1.546.968 |
| `Sem-GPU` | `+ HM_BL_NO_NEMA=1` | **sem** | 464.920 | 2.462.392 |
| `Sem-Demo` | `HM_BL_DEMO=0` | com | 486.208 | 2.144.632 |

> Os 328 KB a menos de `bss` na `Sem-Demo` são os `demoExams` — os mesmos que em
> 31/08 sumiram calados quando `\b` não casou em `-DMDCAP_DEMO`.

### ⚠️ O que o passo 3 ensinou, e vale para o 4

**Regex sobre XML me deu três defeitos no mesmo arquivo, e o terceiro só
apareceu no link.** Escrevi só no `c.linker` (mas há fontes C++, então o CDT
liga com `g++` e usa o `cpp.linker`); inventei o valor do enum de otimização
(o real é `.value.os`, e sem ele a Debug ficava em `-O0`); e o `cpp.linker` do
molde é **auto-fechado**, então `<tool[^>]*>` casou o `/>` inteiro e as opções
foram inseridas **fora** do elemento — o CDT as descartou ao reescrever.

> 💡 **O gerador final mexe na árvore XML, não no texto, e confere que cada
> `option` é FILHA da `tool` certa antes de gravar.** Com `minidom` não existe
> "dentro ou fora da tag": ou o nó é filho, ou não é.

**Todo identificador saiu lido do plugin da ST**, não da memória:
`plugins/com.st.stm32cube.ide.mcu.toolchain.arm-none_*.jar` → `plugin.xml`.

**Clonar configuração do CDT: `<extension>` não é id de instância.** É ponto de
extensão do Eclipse (`org.eclipse.cdt.core.ELF`, os *error parsers*). Renomeados
junto com o resto, o CDT perde o parser de binário e o de erros **sem dizer
nada**. E repetir o id da configuração *dentro do próprio* `cconfiguration` é
normal — minha primeira checagem acusou isso como colisão.

**Dois defeitos que build nenhuma pegaria**, os dois achados por leitura e não
por compilar: o `HM_BL.launch` apontava para `build/HM_BL.elf`, que não é mais
gerado (o Run gravaria binário velho, ou nenhum); e a exceção do `.gitignore`
que salva o `.launch` nomeava `MDCAP_U5.launch` — só não quebrou porque o
arquivo já está rastreado.

> ⚠️ **O primeiro estava corrigido pela METADE quando escrevi isto**, e a revisão
> de 02/09 achou a outra ocorrência: o `loadList`, quatro linhas acima do
> `PROGRAM_NAME` no mesmo arquivo. Ver o bloco da revisão, abaixo.

### 🔎 A revisão de 02/09, e o que ela achou em cima do meu trabalho

Dois revisores independentes, escopos separados: build e entrega. Confirmaram o
que mais me preocupava — **os dois builds compilam as mesmas 584 fontes**, zero
diferença nas cinco configurações — e acharam sete defeitos.

**Quatro eram meus, do passo 3, e dois eram silenciosos e no caminho principal:**

| | |
|---|---|
| `.hex` e `.bin` **deixaram de existir** | a build gerenciada só fazia `.elf`, e o `.hex` é o formato que a entrega recomenda: os `.bat` de gravação **abortam** sem ele. Capacidade que sumiu calada |
| o `.launch` apontava para `build/` **num segundo lugar** | corrigi o `PROGRAM_NAME` e não vi o `loadList`, 4 linhas acima — que é o atributo da ST, o que de fato vai para a flash. E `build/HM_BL.elf` **existe** e é outro binário |
| trocar a variante ativa gravava a **errada** | `AUTO_ATTR=true` com `PROGRAM_NAME` literal: ativa `Sem-GPU`, compila `Sem-GPU`, grava `Debug`. E o `COMPILAR` afirmava o contrário |
| linker script cravado no nome do projeto | importar com outro nome falhava **depois** de compilar 584 objetos |

**Três eram anteriores:** faltava `-specs=nano.specs` na *compilação* do Makefile
(estava só no `LDFLAGS`) — ele compilava contra o newlib completo e ligava contra
`libc_nano`, com `struct _reent` de 288 bytes para o compilador e 76 na
biblioteca; faltava `-fno-threadsafe-statics` na gerenciada; e o comentário do
`.project` ainda dizia *"É um MAKEFILE PROJECT"*.

> 💡 **A varredura de documentação de 02/09 olhou `.md` e `.txt` e não olhou
> comentário de XML.** Mesmo padrão de "texto de entrega também envelhece", num
> formato que eu não tinha na lista.

**A lição de método:** eu registrei o defeito do `.launch` como resolvido tendo
corrigido metade dele. Corrigir uma ocorrência e declarar o defeito fechado é o
mesmo erro do `--` no `.cproject` e depois no `.project`: **a checagem tem de
varrer o arquivo inteiro, não o trecho que acabei de escrever.**

**Guarda nova:** `Docs/confere-fontes.py` compara os objetos dos dois builds e
falha com código 1. Hoje 584 = 584, mas as duas listas são construídas por
caminhos diferentes e a do CDT é uma fotografia — um upgrade do LVGL que
acrescente um `.cpp` seria pego só por ela. Controle negativo feito: removi um
`.o` e o script acusou.

### 🔴 Passo 4: o que falta

1. ~~**Apagar `MDCAP_FW/`**~~ — **FEITO em 04/09/2026.** 181 arquivos saíram do
   índice e 162 MB de `Debug/` do disco. O `PORTE_U5.md` já tinha mudado de
   casa para `HM_BL/Docs/`. Antes de apagar foram resgatados os cinco
   utilitários de `MDCAP_FW/tools/` (fonte e i18n — são da aplicação, não do
   H743) para `tools/`, e os três arquivos de referência de
   `MDCAP_FW/Docs/Font/` para `HM_BL/Docs/Font/`. Entre eles o `UFL-1.0.txt`,
   que é o oficial contra o qual se confere a licença exibida no produto.
2. **Varrer o `MDCAP` que resta como registro histórico** — **126** menções em 90 linhas deste
   ESTADO, e as datadas do `RELATORIO`. Critério usado até aqui: **linha datada
   de marco fica como está**; reescrever histórico num relatório de projeto
   médico é pior que nome velho.
3. Decidir o destino do `HM_BL/Makefile` e do `build-cubeide.bat`. O Makefile
   hoje é a conferência independente — foi ele que deu a régua dos 28 bytes. O
   `.bat` ficou sem uso: nada mais o chama.

### ⚠️ Três armadilhas que custaram caro nos passos 1 e 2

**`\b` não casa em `-DMDCAP_DEMO`.** O `D` do `-D` e o `M` são ambos caractere
de palavra, então não há fronteira. O Makefile ficou intacto, o código passou a
testar macro que ninguém definia, e **320 KB saíram do binário compilando sem um
aviso**. Só a comparação de tamanho pegou.

**`--` é ilegal dentro de comentário XML, e eu errei DUAS vezes no mesmo dia** —
`.cproject` e depois `.project`. A segunda quebrou a importação no CubeIDE
(*"project description file is corrupted"*), e nenhum teste pegaria: o Makefile
não lê `.project`. A lição não é lembrar do hífen — é que **a checagem varre o
arquivo inteiro, não o trecho recém-escrito**.

**Substituir por `\bmdcap\b` acerta dentro de string.** `"/mdcap-exames"` virou
`"/hmbl-exames"`, e o simulador passou a abrir numa pasta vazia — um teste de
geometria falhou por *dado ausente*, não por código. Corrigido levando as duas
pastas de dados junto (88 e 43 arquivos).

> 💡 **O CubeIDE recria `.project` órfão.** Depois do `git mv`, uma pasta
> `MDCAP_U5` reapareceu com um `.project` de 1 KB — a IDE tentando abrir o que
> sumiu. Um `find` por MDCAP volta a acusar depois de qualquer importação que
> aponte para caminho antigo.
---

## 🏷️ DECIDIDO EM 01/09/2026: o projeto vira HM_BL, e "MDCAP" some por completo

**HandyMet Beira de Leito.** Não é só trocar nome de pasta: o pedido é que o
projeto *seja ou pareça* todo novo, sem nenhum `MDCAP` em lugar nenhum.

### A estrutura escolhida

```
HM_BL/          firmware — o projeto gerenciado do CubeIDE
Aplicacao/      telas, protocolo, lógica (era MDCAP_FW/Core/Application)
Simulador/      o Qt com os 661 testes (era MDCAP_FW/QtLvgl)
```

**Por que irmãs, e não a aplicação dentro do HM_BL:** o simulador **não é
firmware** — roda em PC e é o banco de ensaio. Pô-lo dentro da pasta do
firmware inverte a relação. E a aplicação é dos dois, então não pertence a
nenhum.

> ⛔ **ESSA DECISÃO FOI REVERTIDA em 04/09/2026** — o parágrafo acima fica como
> registro do que se pensou em 02/09, não como descrição do que existe.
>
> A aplicação foi para **`HM_BL/Application/`**, dentro do projeto. O argumento
> continua correto no plano conceitual e mesmo assim perdeu, porque cobrava um
> preço que só apareceu no uso: manter a aplicação fora exigia um
> `<linkedResources>` no `.project` apontando para `PARENT-1-PROJECT_LOC`, e com
> ele o `HM_BL` **não abre sozinho** no CubeIDE. Quem importasse só o projeto —
> ou marcasse *Copy projects into workspace* — via os include paths caírem todos
> de uma vez, com três erros que não citam a aplicação. Foi o que travou o
> Ricardo em 01/09.
>
> O que motivava a separação não se perdeu: **não há cópia**. O simulador
> compila a mesma árvore, agora por `../HM_BL/Application`. Ver `3c6bdf2`.

### 🔴 A ORDEM, e ela vale mais que a estrutura

**1. Renomear PRIMEIRO, com tudo no lugar onde está.**

Alcance **medido em 01/09/2026**, e não estimado: **44 arquivos** de código
citam `MDCAP`, com **301 usos de `mdcap.`** — a estrutura global. Mais nove
famílias de macro:

`MDCAP_DEMO` · `MDCAP_BOARD_DK2` · `MDCAP_DIAG_LCD` · `MDCAP_NO_NEMA`
`MDCAP_MAG_BAUD` · `MDCAP_CDC_*` · `MDCAP_FW_VERSION` · e os nomes de pasta
`MDCAP_FW` / `MDCAP_U5`, que aparecem dentro de código e de Makefile.

> Anotação anterior dizia "439 usos em 46 arquivos". Era de agosto e não
> conferia mais — o número acima foi contado hoje.

> **Renomear símbolo não pode mudar o binário em um byte.** Com o Makefile
> ainda funcionando, a régua é implacável: recompilar tem de dar exatamente
> **488.276** bytes de texto (sem flag) e **465.036** (`LV_NEMA=0`), e os
> **603 testes** têm de continuar passando. Divergiu? Foi a renomeação, e
> sabe-se onde procurar.

**2. Mover as pastas** para `HM_BL` / `Aplicacao` / `Simulador`, ajustando
caminhos no Makefile, no `.project` (o *linked resource*), no `QtLvgl.pro` e
no empacotador.

**3. Migrar o build** do Makefile para o projeto gerenciado — o plano detalhado
está na seção seguinte deste documento, com defines, includes, exclusões e o
molde do assistente em `Docs/hm-bl-molde/`.

**4. Só então apagar** `MDCAP_U5`, `MDCAP_FW` e o legado do H743.

> ⚠️ **Não junte os passos.** Mover pasta e renomear ao mesmo tempo muda o
> tamanho do binário por causa dos caminhos, e aí a única régua que existiria
> deixa de valer. Cada passo tem a sua; juntos, nenhum tem.

### O que NÃO pode se perder no caminho

| | |
|---|---|
| as **quatro variantes** | `LV_NEMA`, `DEMO`, `DIAG` — o DIAG é o que separa cadeia física de software |
| os **603 testes** | vivem no `lvglsimulator.cpp` e compilam por `qmake`, não pelo Makefile |
| a **guarda do `NEMA`** | o Makefile aborta se digitarem `NEMA=` em vez de `LV_NEMA=` |
| os **endereços de diagnóstico** | mudam a cada compilação; o empacotador confere e aborta se o texto citar endereço inexistente |
| o **`build-cubeide.bat`** | acha o `make` de qualquer versão do CubeIDE — se o build gerenciado o dispensar, ele sai; até lá, fica |

---

## 🚚 O PASSO 3 em detalhe: o build gerenciado do HM_BL, e aposentar MDCAP_U5/MDCAP_FW

Decidido em 01/09/2026. O projeto passa a se chamar **HM_BL** e a ser
**gerenciado pelo CubeIDE** — sem Makefile. O assistente já gerou o esqueleto:

    C:\Users\thiag\STM32CubeIDE\workspace_2.2.0\HM_BL
    device STM32U5G9ZJTxQ, LQFP144, C, sem TrustZone, Executable

Cópias do que ele gerou estão em `HM_BL/Docs/hm-bl-molde/` — é o **molde com
os identificadores certos**, escrito pela própria ferramenta. Era exatamente o
que faltava para fazer isso sem adivinhar XML.

### 🔴 Consertar ANTES de qualquer outra coisa

O assistente deixou **dois arranques e quatro linker scripts**:

    startup_stm32u5g9vjtxq.s   LQFP100  <- APAGAR
    startup_stm32u5g9zjtxq.s   LQFP144  <- este é o nosso
    STM32U5G9VJTXQ_{FLASH,RAM}.ld       <- APAGAR os dois
    STM32U5G9ZJTXQ_{FLASH,RAM}.ld       <- FLASH é o nosso

Com os dois arranques no build dá `Reset_Handler` duplicado. O chip do DK2 é
`STM32U5G9ZJT6Q`, **LQFP144**.

### O que a build gerenciada precisa reproduzir

Sai do `MDCAP_U5/Makefile`, que continua sendo a fonte da verdade até a
comparação fechar:

| | |
|---|---|
| defines | `USE_HAL_DRIVER` `STM32U5G9xx` `MCU=stm32u5xx` `LV_LVGL_H_INCLUDE_SIMPLE` `MDCAP_DEMO=1` `MDCAP_BOARD_DK2=1` |
| includes | 15 caminhos — ver `CFLAGS` do Makefile |
| otimização | `-Os -g3 -Wall -ffunction-sections -fdata-sections -std=gnu11` |
| linker | `-specs=nano.specs -specs=nosys.specs`, `--gc-sections`, script `STM32U5G9ZJTXQ_FLASH.ld` |
| bibliotecas | `-lc -lm -lnosys` **e o NeoChrom**: `-lnemagfx-float-abi-hard` com `-L` em `Library/lvgl/libs/nema_gfx/lib/core/cortex_m33_NemaPVG/gcc` |

> 💡 **O identificador da opção de biblioteca ainda não foi confirmado** — o
> projeto vazio não tem biblioteca, então o assistente não o escreveu. Mas
> **errar aqui falha ALTO**: dá `undefined reference to nema_cl_submit` no
> link. Não é o caso silencioso que exigiria cautela.

### As exclusões — é aqui que se erra calado

    Drivers/STM32U5xx_HAL_Driver/Src/*_template.c
    Application/Devices/**/FT5xx6/**          (o toque do H7, não o do DK2)
    Application/Library/lvgl/src/drivers/**   (69 arquivos)
    Application/Library/lvgl/{demos,examples} (341 arquivos; já não vão no zip)

**Errar uma exclusão não dá erro** — compila e entra código que não devia.

### As quatro variantes viram quatro configurações

`LV_NEMA=0/1`, `DEMO=0/1`, `DIAG=1`. Hoje são flags de `make`; na build
gerenciada viram *build configurations* com defines diferentes. **Não perder o
DIAG**: é o diagnóstico que separa cadeia física de software.

### A verificação que fecha, e sem ela não se apaga nada

Compilar no HM_BL e comparar o `.elf` com o do Makefile:

    sem flag (com GPU)   488.276 bytes de texto
    LV_NEMA=0            465.036 bytes de texto

Se bater, a conversão é fiel. **Se divergir muito, alguma exclusão está errada
ou faltou fonte** — e é o único jeito de saber, porque os dois casos compilam.

> ⚠️ **Só apagar `MDCAP_U5` e `MDCAP_FW` DEPOIS dessa comparação fechar.** Até
> lá o Makefile é a referência. E o `MDCAP_FW/QtLvgl` (simulador, 603 testes)
> **não** é afetado por esta migração: ele compila por `qmake` e continua
> precisando de `Core/Application`.

### O que NÃO migra

`MDCAP_FW_H743_LEGADO` — outro microcontrolador, não linka desde 11/08 de
propósito. Sai fora.

---

## 📏 Medido na placa em 01/09/2026, por SWD e sem ver a tela

Acesso remoto ao PC ligado no DK2, com **apenas o cabo do CN8**. Nenhum
terminal, nenhum cabo na CN2, ninguém olhando para o aparelho. Tudo lido com
`STM32_Programmer_CLI ... mode=hotplug`, que lê **sem parar o processador**.

| símbolo | lido | o que estabelece |
|---|---|---|
| `g_bootStep` | `8` | o arranque completou: relógio, LCD, toque, LVGL e aplicação |
| `g_falta` | `0` | nenhum *HardFault*, nenhuma exceção |
| `g_gpu2dErro` | `0` | o **NeoChrom** não reclamou uma vez — e esta era a variante COM GPU |
| `SystemCoreClock` | `0x09896800` | **160.000.000 Hz exatos** |

### O tique, que é o que sustenta todo o resto

Duas leituras de `uwTick` separadas por **60 s cronometrados pelo Windows**
(`timeout /t 60`), para tirar a contagem humana da conta:

```
0x001E2AEC = 1.977.068 ms
0x001F161B = 2.037.275 ms
diferença  =    60.207 ms   -> erro de +0,34 %
```

Os 207 ms a mais são o tempo de conexão do segundo comando.

> **Isto deixou de ser consistência e virou medida.** O `HAL_GetTick` corre a
> 1 kHz, e ele é a base de tempo de tudo o que o aparelho conta: o intervalo de
> amostragem, a duração do exame, os 40 s de calibração e o ritmo do alarme.
> Antes esses tempos eram **deduzidos** do `SystemCoreClock`; agora estão
> verificados na base.

### O desempenho gráfico, que estava sem medida desde agosto

| contador | medido | |
|---|---|---|
| `render_us` | **247 µs** | quadro corrente, com a tela parada |
| `max_render_us` | **155,2 ms** | o pior desde o arranque |
| `frame_count` | 482.102 | ÷ 163 por s ≈ 49 min, coerente com o tempo ligado |
| `s_estado`, `s_falhasEnvio` | 0, 0 | MAG ocioso, ninguém tocou em nada |

E o laço, medido por delta: **163 voltas por segundo** — que bate com o teto de
5 ms do `HAL_Delay(idle_ms)`, ou seja entre 166 e 200. Se tivesse dado 10 ou
5.000, minha leitura do código estaria errada.

> ⚠️ **Os 155,2 ms não estão explicados**, e isso fica dito. É o máximo desde
> que ligou, e o arranque monta vinte telas — provável que seja de lá. Mas o
> contador guarda o máximo, **não o instante**. Para separar: ler de novo depois
> de uns minutos de uso. Se não subir, o pico ficou no arranque.

### Endereços úteis (binário 3, com GPU)

| endereço | símbolo |
|---|---|
| `0x201C8CCC` | `uwTick` |
| `0x201C7CCC` / `0x201C7CC8` / `0x201C7CC4` | `g_bootStep` / `g_falta` / `g_gpu2dErro` |
| `0x20000008` | `SystemCoreClock` |
| `0x201D6B84` +24 bytes | `g_perf` inteiro |
| `0x201CF478` +12 bytes | `s_falhasEnvio` e `s_estado` |
| `0x400168AC` | `LTDC_L1CFBAR` — diz **qual** framebuffer está no ar |
| `0x20050CC0` / `0x2010C4C0` | `FB2` / `FB1`, 0xBB800 cada, RGB565 800×480 |

> 💡 **A tela pode ser baixada e vista sem câmera.** `-u <fb> 0xBB800 arquivo.bin`
> traz os 768.000 bytes em ~2 s, e eles são a imagem exata do painel. Leia o
> `LTDC_L1CFBAR` antes para saber qual dos dois está sendo varrido — em 01/09
> era o `FB2`, não o primeiro.
>
> ⚠️ E o tamanho no `STM32_Programmer_CLI` é em **bytes**, não em palavras:
> `-r32 <end> 6` lê 6 bytes, não 6 valores. Custou uma leitura truncada.

### ⏱️ A máquina de estados do MAG, exercitada no hardware

**Este era o último item coberto só por simulador.** Escrevendo por SWD
`s_faltaMs = 60000` (`0x201CF47C`) e depois `s_estado = 1` (`0x201CF480`) — nessa
ordem, senão o `magTick` conclui na primeira volta:

```
1a leitura   34.673 ms restantes
2a leitura    4.991 ms restantes   (30 s cronometrados pelo Windows)
contou        29.682 ms            erro -1,1 %
ao fim       s_estado = 2 = MAG_PRONTO
```

O módulo saiu de CALIBRANDO **sozinho**. Ninguém escreveu o 2: o `magTick`
chegou lá.

> **Prova o defeito corrigido em 31/08.** O `magTick` estava pendurado no
> `sensorsTick`, chamado só sob `#if MDCAP_DEMO` — no build do **produto** o
> relógio nunca chegava ao MAG e a calibração não terminava nunca. A correção
> moveu a chamada para o laço principal, e até agora só havia teste de
> simulador, onde eu mesmo chamo `magTick` à mão. Agora está medido na placa.

> ⚠️ **O −1,1 % não está explicado, e fica assim.** O `uwTick` deu +0,35 % e
> este deu −1,1 %; deveriam concordar, porque o `magTick` recebe diferenças de
> `HAL_GetTick` sem perder tique. O mais provável é ruído do método — cada
> comando leva 1 a 2 s para conectar, e o instante da leitura dentro dessa
> janela varia. **A medida sustenta** que o contador anda para baixo, na ordem
> certa, e chega ao fim. **Não sustenta** precisão melhor que ~1 %.

> ✍️ **Isto ESCREVEU na memória de um aparelho rodando.** Duas variáveis
> comuns, sem chamar função, e some ao reiniciar. Foi a única operação
> invasiva do dia; todo o resto foi leitura.

### 🧠 O heap do LVGL, medido no ALVO

Marca d'água **~240 KB de 512 KB**. Sobram 272 KB, 53% do pool. Confirma a
medida de simulador (265 KB nas vinte telas), e o arranque já constrói todas.

Método, e ele importa: o pool nasce zerado por estar em `.bss`, então mede-se a
**densidade de bytes não-nulos por bloco** — 41 a 52% até 232 KB, e zero
absoluto de 240 KB em diante.

> ⚠️ **"Último byte não-nulo" daria 511 KB e diria que o pool está cheio** — o
> TLSF mantém um sentinela no fim. Seria o oposto da verdade. `Docs/analisa-heap.py`
> guarda o método.

### 📋 Estado da aplicação, decodificado

`Docs/decodifica-estado.py`, sobre os 288 bytes da struct `mdcap`:

| | |
|---|---|
| ajustes | pt · `dd/mm/aaaa` · 24 h · volume 50 · brilho 70 · amostra **10 s** · média 5 min |
| paciente | vazio, sem gravação em curso |
| bateria | `valido = false` — correto, não há BQ27441 no kit |
| sensores | `REE 1704 kcal` · `RQ 0,85` · `VO2 242,5` · `FR 18` |

O `RQ` de 0,85 é o valor de livro para dieta mista: **o gerador sintético está
produzindo número clinicamente plausível**, e a aplicação o está consumindo.

> ⚠️ **Dois enganos meus na decodificação, os dois pegos por conferência:**
> chutei o enum de formato de hora invertido (`HH_12=0`, `HH_24=1` — o valor é
> 24 h e eu ia reportar 12 h); e o `elapsedSec` **conta meios-segundos**, o que
> está avisado num comentário do `calorimeter.c` e dobraria o número se ignorado.
>
> Os deslocamentos da struct **não** foram somados à mão: saíram do
> `arm-none-eabi-gdb -ex "ptype /o system_t"` sobre o `.elf`, que é o layout que
> o compilador gerou. Com buracos de alinhamento, somar campo a campo produz
> resultado plausível e errado.

### ⚙️ Cache e MPU: lido do registrador, e corrige texto meu

| registrador | lido | |
|---|---|---|
| `ICACHE_CR` `0x40030400` | `0x5` | cache de **instrução** LIGADO |
| `DCACHE1_CR` `0x40031400` | `0x0` | cache de **dados** DESLIGADO |
| `MPU_CTRL` `0xE000ED94` | `0x0` | MPU DESLIGADA |

**Bate com o código**, que chama só `HAL_ICACHE_Enable()`. Não é defeito — e as
duas decisões se sustentam: a MPU serviria para marcar os *framebuffers* como
não cacheáveis, e sem cache de dados não há o que marcar. Com GPU2D e DMA2D
escrevendo direto na RAM, cache de dados **sem** MPU seria a receita de
corrupção que este projeto já registra.

> ⚠️ **Eu havia escrito "cache, MPU" entre o verificado no alvo.** Impreciso, e
> para mais — o verificado era o cache de instrução. Corrigido no relatório
> depois de ler os registradores. Serve de lembrete: afirmação sobre hardware
> se confere no registrador, não na intenção do código.

### ✅ Os 155 ms do pior quadro: resolvidos

Relido depois de mais tempo de uso, `max_render_us` continuava em `0x00025E47`
— **não subiu**. O pico ficou no arranque, que monta vinte telas e rasteriza
fonte. O regime é os 247 µs. Era o único número do dia sem explicação.

### 🖼️ A tela foi VISTA, sem câmera

`HM_BL/Docs/capturas/2026-09-01-tela-inicial-por-swd.png` — baixada do
framebuffer por SWD e convertida por `Docs/framebuffer-para-png.py`.

Está correta: título, relógio, os três cartões com ícones, tipografia legível,
cores do tema e o rodapé "Equipamento pronto". Nada cortado, nada com cor
trocada. **Era a única pergunta que nenhum contador respondia**, e ela deixou
de depender de alguém estar na frente do aparelho.

> 🔎 **O relógio confirma o resto por caminho independente.** A tela mostrava
> `00:47:58` = 2.878 s, e o `uwTick` na hora da captura dava ~2.900 s. RTC e
> SysTick, hardwares diferentes, contando o mesmo tempo.

> 🟡 **Mas a data é `01-01-2000`** — o padrão de RTC sem hora ajustada. Não é
> defeito do que se viu hoje; é a placa nunca ter tido a hora acertada. A
> consequência é real: **exame gravado agora sai datado de 2000** no arquivo do
> paciente. Acertar é pela tela de ajustes.

### E uma tentativa que NÃO virou medida, registrada como tal

A primeira tentativa foi contando 30 segundos de cabeça, e deu 46.923 ms.
Aquilo **descartava** erro de fator 2 ou 4 — mas 30 contra 46,9 é folga demais
para chamar de medição. Só com o intervalo cronometrado pela máquina a conta
fechou. Fica anotado porque a diferença entre as duas tentativas é a diferença
entre *achar* e *saber*.


## 🔌 ONDE PARAMOS — 31/08/2026, noite

**O MAG deixou de falar por USB e passou a falar por fio.** É a mudança do dia,
e ela move o projeto na direção do produto: a CN2 era andaime de bancada, e o
aparelho final conversa com o analisador por cobre.

### O que ficou decidido, e por quem

| pergunta | resposta | de onde veio |
|---|---|---|
| por onde falar | **UART4, CN1 pinos 16 e 18**, terra em qualquer ímpar | Ricardo, 31/08 |
| velocidade | **115200 8N1**, sem controle de fluxo | foto do RealTerm |
| bytes de comando | **`0xC1`** calibra · **`0xCB`** inicia · **`0xCF`** encerra | "comandos são só 3 … até arrumarem o documento" |
| o MAG responde? | **sim, manda dados** — formato ainda desconhecido | 31/08, 22h04 |
| qual MAG | a **antiga, de `ATxmega128A4U`** — não a do Nordic | 31/08 |
| tem UART antes do RS-232? | **tem** — então nada de MAX3232, é fio direto | 31/08, 21h18 |

### O que entrou no firmware

- `HM_BL/Core/Src/mag_uart.c` — UART4, e a **captura crua** do que chega:
  ISR de recepção, anel de 1024, três contadores legíveis por SWD. Não
  interpreta nada de propósito.
- A CN2 continua subindo, mas virou **espelho**: repete o que sai pelo fio.
- A **tela de calibração passou a durar 40 s**, derivada de `MAG_AUTOCAL_MS`.
  Antes levava 5,4 s e anunciava "aprovada" com o analisador aquecendo — quem
  apertasse "Iniciar teste" ali começava um exame com o `0xCB` nunca saindo.

### 🔴 O que a próxima sessão precisa saber antes de mexer

1. **A UART4 nunca rodou em silício.** Compila, e o byte certo sai — conferido
   no opcode e na tabela de vetores —, mas nenhum fio foi ligado. A CN2 **já
   foi** provada (29/08, RealTerm).
2. **O formato dos dados chega em 01/09.** É o que destrava escrever o
   interpretador. Até lá, a captura crua existe para o formato virar **medida**,
   não leitura de documento — o mesmo documento errou os três comandos.
3. **Onde plugar o parser** está escrito em `HM_BL/Docs/UART-DO-MAG-COMO-USAR.txt`,
   seção 10: em `mag.c`, não no `mag_uart.c`, porque `mag.c` compila no
   simulador e aí dá para testar sem placa.
4. **Não confie nos bytes de resposta do documento** (`0xF2`, `0xF3`, `0xFB`,
   `0xFE`) sem conferir na captura.

### Entregue ao Ricardo em 31/08, à noite

`MDCAP_U5-COMPLETO.zip`, 23,8 MB: projeto inteiro, os quatro binários em
`.elf`/`.bin`/`.hex`, os `.bat`, o `.ioc` com a UART4 **validado pelo CubeMX**,
e três textos — `COMECE-AQUI`, `LEIA-PRIMEIRO` e o novo
`UART-DO-MAG-COMO-USAR`, este último escrito para eles trabalharem um dia
inteiro sem poder perguntar nada.

> ⚠️ **Os textos de entrega agora são versionados** (`HM_BL/Docs/`). Não
> eram, e por isso a varredura de afirmações vencidas que passou pelos `.md`
> não os alcançou: o `LEIA-PRIMEIRO` foi para o pacote ainda **abrindo com "a
> tela fica apagada"**, três dias depois de ela acender. Um `grep` no
> repositório agora encontra os três.


## 🗓️ A data que o relógio aceitava e ninguém tinha pedido (31/08/2026)

**Achado pela suíte**, não por alguém olhando a tela: o caso *"ajustar o mês
chega ao relógio no mês certo"* ficou vermelho (592 ok / 1 falha). Passava nos
dias anteriores — e é aí que está o interesse: **a falha dependia do dia do
mês.** Só aparecia nos dias 29, 30 e 31.

### O defeito

`general.c` lia dia, mês e ano de **três seletores independentes**, montava um
`struct tm` e entregava a `mktime()`. E `mktime()` **normaliza** data impossível
em vez de recusar: 31 de setembro vira 1º de outubro.

O seletor de dia oferecia `01..31` **sempre**, sem olhar o mês. Então não era só
dos dias 29-31: dava para escolher **31 de fevereiro em qualquer dia do ano**, e
o relógio ia para 2 ou 3 de março. O seletor continuava mostrando 31 enquanto o
RTC guardava outra coisa.

> Aqui isso não é cosmético. É um calorímetro indireto, e **o exame é carimbado
> com essa data** — data errada em silêncio é exame datado errado no arquivo do
> paciente. Some com a lista do paciente ou aparece na ordem errada, e nada na
> tela dá pista do porquê.

### A escolha: impedir, não corrigir depois

Três saídas estavam na mesa — encolher o seletor, prender (*clamp*) o dia na
hora de gravar, ou recusar e avisar. Ficou a primeira:

**a lista de dias encolhe junto com o mês** — e com o ano, por causa do
fevereiro bissexto. A data impossível não chega a existir na tela, então o que
o operador lê é o que o RTC recebe. As outras duas deixariam a tela e o relógio
discordando, ou exigiriam um caminho de mensagem de erro que esta tela não tem.

O *clamp* entrou **também**, no manipulador, como cinto e suspensório: se algum
caminho futuro esquecer de chamar `syncDayRollerToMonth()`, o pior caso passa a
ser o último dia do mês certo, e não o mês seguinte.

Uma armadilha de ordem, que custa caro se for esquecida: no `syncRollersToClock`
o **mês e o ano vêm antes do dia**, e a lista é refeita antes de escolher o dia.
`lv_roller_set_selected` prende ao último índice existente — escolher o dia numa
lista curta demais o perderia calado (31 numa lista de 28 vira 28).

### O teste que estava para ficar verde sozinho

O caso original só falhava nos dias 29-31. **Amanhã ele voltaria ao verde sem
nada ter sido corrigido** — o tipo de teste que dá confiança em vez de
segurança. Entrou um caso que **força** a data: 31 de janeiro, troca para
fevereiro, confere que a lista encolheu para 28, que a tela mostra 28 e que o
RTC recebeu fevereiro; depois vai para 2028 e confere que fevereiro volta a
oferecer 29, e que 29/02/2028 chega ao relógio intacto.

**Controle negativo feito, e é o que dá valor ao caso:** com o defeito
restaurado de propósito, 6 verificações ficam vermelhas e o código de saída é 1.
Sem essa conferência não haveria como distinguir "o teste pega o defeito" de "o
teste passa junto".

### Como foi verificado

| | |
|---|---|
| simulador Qt | `602 ok / 0 falhas`, código de saída **0** (eram 593 casos; 9 novos) |
| defeito restaurado | **6 falhas**, saída **1** — o caso novo pega o defeito |
| firmware U5 | `make` limpo, `general.c` recompilado sem aviso, `.elf` linkado (464 796 B de texto) |

Nada disso passou por **hardware** — o `general.c` é do produto e compila no
alvo, mas ninguém girou o seletor no DK2. O que está provado é o modelo e o
caminho até o RTC, não o toque.

Três arquivos mexidos: `gui/general.c`, `gui/general.h` e `lvglsimulator.cpp`.
**Não encosta no MAG**, que já estava commitado e fechado.

---

## 🎉 A TELA LIGOU — 28/08/2026, 22:40

**O porte está vivo.** O binário `1` (`DEMO=1 LV_NEMA=0`) foi gravado no
STM32U5G9J-DK2 e **arrancou de primeira**, sem ajuste nenhum na bancada.

A foto mostra a tela de cadastro de paciente com dados digitados — nome, data de
nascimento, peso, altura, e o botão *Espontâneo* selecionado. Isso prova, de uma
vez, muito mais do que "a tela acende":

| | |
|---|---|
| **cadeia física** | HSE → PLL3 → LTDC → `PE4` → `PE6` → painel, tudo funcionando |
| **LVGL** | desenha, com fontes acentuadas corretas (*Espontâneo*, *respiração*, *máscara*) |
| **toque** | o GT911 responde — alguém navegou até essa tela e digitou nela |
| **aplicação** | `testFlow` rodando, teclado numérico, seleção de modo |
| **desenho por software** | este binário não tem NeoChrom nem Chrom-ART |

> Quem gravou não foi o Ricardo, e sim o pai do Thiago, em casa, seguindo o
> `COMECE-AQUI.txt` e clicando no `GRAVAR-1-PRIMEIRO.bat`. *"Só fiz isto, e já
> saiu funcionando."*

### O que a foto revela além disso

**`01-01-2000 00:06:24` na barra de estado.** O relógio está **correndo** — seis
minutos de ligado. Ou seja:

* **o LSE PARTE nesta placa.** Toda a preocupação da madrugada — o cristal que
  nenhum projeto da ST usa no DK2, o RTC degradável, o susto da SRAM6 — não se
  materializou. O cristal funciona;
* **o RTC nunca foi acertado.** `sDate.Year = 0` → `tm_year = 100` → ano 2000.
  É exatamente o terceiro estado que a revisão da camada de aplicação previu
  (item B3), e significa que **a data dos exames sai errada** até alguém acertar
  o relógio pela tela de ajustes.

### ⚠️ O que NÃO sabemos, e é honesto dizer

**Não sabemos qual das seis correções fez a diferença** — nem se foi alguma
delas. O binário `1` carrega todas juntas, mais os dois aceleradores
desligados. Pode ter sido o HSE, a semeadura, o toque, o DMA2D, ou uma
combinação.

O experimento que responde parte disso é barato e está pronto: **gravar o
binário `3`** (com NeoChrom). Se ele também acender, o acelerador nunca foi o
problema — e aí sabemos que a causa estava na aplicação ou no clock.

### O que fica em aberto

| | |
|---|---|
| 🟢 **binário 3** | o experimento do NeoChrom, agora com linha de base conhecida |
| 🟡 **acertar o relógio** | pela tela de ajustes; sem isso todo exame nasce em 2000 |
| 🟡 **bateria** | a revisão achou que `BatteryStats()` lê pilha não inicializada e pinta lixo na barra — conferir na tela |
| 🟡 **itens 3, 5, 6, 9 e 11** | continuam como estavam; o 11 (nome da fonte, UFL) é o único com risco legal |

---

## 🔌 O MAG e a porta CN2 — o que entrou em 29/08, à noite

### A separação que passou a valer: produto × kit

Foi criada a etiqueta **`v0.1-produto-tela-viva`** (commit `d4f4741`) para marcar
o ponto mais avançado rumo ao **produto**: tela, toque, LVGL, fluxo de exame
completo, protocolo do MAG e a lista do primeiro teste de uso. **Nada disso
depende do kit.**

Tudo o que veio depois é **andaime do kit** e nasce guardado por
`MDCAP_BOARD_DK2` — guarda por **placa**, não por microcontrolador, porque a
placa definitiva também será U5. Se o andaime der errado, é dessa etiqueta que
se volta.

### O protocolo do MAG I — `App/mag.c`

Máquina de estado `OCIOSO → CALIBRANDO → PRONTO → EM_EXAME`, com o CR
obrigatório no fim de cada mensagem. Ligado em três pontos: a tela de
calibração manda AUTOCAL, o início da gravação manda INICIA EXAME, o fim manda
ENCERRA. O relógio anda no `sensorsTick`.

**Emite, mas não bloqueia.** `magIniciaExame()` recusa enquanto a
autocalibração não terminou — a regra certa quando houver MAG de verdade —, mas
o retorno é descartado por ora: virar veto hoje travaria um aparelho que
funciona por causa de um módulo que ninguém ligou.

> 🔴 **Conflito não resolvido, e está escrito no `mag.h`.** O documento diz
> `AUTOCAL=0xE2`, `INICIA=0xEA`, `ENCERRA=0xED`. Por mensagem veio
> *"0xC1, 0xCB, 0xCF"* — que caem na faixa de **estado**, não na de comando, e o
> próprio documento define `0xC1` como "RASP PRONTA". Ficou o que está escrito.
> Se a mensagem estiver certa, são **três linhas, e só no `mag.h`**.

### Oito defeitos achados por revisão, e dois quebravam o build do PRODUTO

Revisão independente do que entrou em 29/08 à noite. Vale registrar porque
**dois deles não apareceriam no kit** — só na placa definitiva.

| | defeito | consequência |
|---|---|---|
| 🔴 | **`magTick` pendurado no `sensorsTick`**, que só é chamado sob `#if MDCAP_DEMO` | com `DEMO=0` — o build do **produto** — o relógio não entra no binário. A calibração começa e os 40 s **nunca terminam** |
| 🔴 | **transporte que falha congelava a máquina** | com o CDC registrado e o cabo fora — o caso normal da bancada — nenhum estado mudava, e o fluxo parava sem dizer nada |
| 🟠 | INICIA EXAME saía **antes** da guarda de gravação | a tela dizia "falha ao gravar" e o analisador já tinha sido mandado começar |
| 🟠 | `examFlowAbort` não mandava ENCERRA | MAG preso em `EM_EXAME` **para sempre** — recalibrar e próximo exame recusados, em silêncio. Só reiniciando |
| 🟡 | FIFO do `CDC_CMD_EP` nunca configurada | sobreposta à de recepção; armadilha armada para quem mandar `SERIAL_STATE` |
| 🟡 | dois comentários meus **errados** | a regra da prioridade estava invertida, e o `g_bootStep` do `usbCdcInit` dizia 7 quando é 6 |

**A lição que fica:** *pendurar relógio de produto dentro de andaime de
demonstração*. O `magTick` foi para o laço principal, que roda nos dois builds.
Vale procurar o mesmo padrão em qualquer coisa nova que dependa de tempo.

Dívida registrada e **não** corrigida: `magPedeAmostra` (`0xEB`) nunca é
emitido — só faz sentido com o MAG real respondendo —, e uma corrida em
`DIEPEMPMSK` entre thread e ISR, herdada da HAL da ST, que precisa de placa
para reproduzir.

### As três portas — e a virada de 31/08: o fio ganhou da CN2

| porta | pinos | serve? |
|---|---|---|
| serial virtual do ST-LINK | UART4 em `PD1`/`PD0` | ❌ são `LCD_B4`/`LCD_B5` — conflita com o painel |
| **CN1, pinos 16 e 18** | **UART4 em `PC10`/`PC11`** | ✅ **é o transporte desde 31/08** |
| CN2 (USB da aplicação) | `PA11`/`PA12` | ✅ livre — virou **espelho**, não transporte |

⚠️ **Não confunda a primeira com as outras.** A resposta "essa porta não dá" foi
dada uma vez sobre a serial do ST-LINK e interpretada como se fosse sobre a CN2.
São coisas diferentes.

**Em 31/08 o Ricardo pediu os pinos em vez da USB, e ele tem razão**: o produto
fala com o analisador por fio. A CN2 era andaime de bancada. O transporte passou
para `Core/Src/mag_uart.c`, e a CN2 continua subindo — o envio pelo fio
**espelha** nela, senão o tráfego ficaria invisível sem um conversor USB-serial.
Quem registra por último vence, e o `main` chama `magUartInit()` depois de
`usbCdcInit()` de propósito.

#### Por que `PC10`/`PC11`, conferido e não suposto

| fato | onde | fonte |
|---|---|---|
| `PC10` = `UART4_TX`, `PC11` = `UART4_RX` (AF8) | DS14102 Rev 5, p.144 | datasheet |
| ambos são `FT_ha`, e `FT` = "5V-tolerant I/O" | p.105 e p.124–125 | datasheet |
| o painel **não** os usa — o LTDC fica em `PC6`–`PC9` | `LTDC_MspInit` | o próprio BSP |
| `PA11`/`PA12` (a CN2) são `TT` = "3.6V-tolerant" | p.123 | datasheet |
| saem no **CN1** pinos **16** (`PC10`) e **18** (`PC11`), listados como *"Spare GPIOs"* | UM3223 Rev 2, Tab. 12 | manual da placa |
| **todos os pinos ímpares do CN1 são `GND`** — os vizinhos 15 e 17 servem | idem | manual da placa |

> ⚠️ **São os pinos PARES, e isso é fácil de ler errado.** A coluna do meio da
> Tabela 12 é uma célula **mesclada** de `GND` que atravessa as 20 linhas. Lida
> de corrido, ela empurra cada sinal uma linha para cima e dá 15/17 — que são
> terra. Conferido pela coordenada da coluna, não pela ordem do texto; eu
> mesmo errei primeiro por essa exata razão.

> 🔴 **5 V tolerante NÃO é RS-232 tolerante — e é aqui que a palavra engana.**
> O kit não tem transceptor: o data brief diz *"VDD at 3.3 V only"*. Os pinos
> aguentam um parceiro de 5 V ligado direto; **não** aguentam RS-232 de verdade
> (±5 a ±15 V, lógica invertida), em que a tensão negativa polariza o diodo de
> substrato e mata o pino. Se o MAG entregar RS-232 num DB9, **tem de haver um
> MAX3232 no meio**. Se entregar no nível do próprio microcontrolador — 3,3 V,
> que é o que "direto do Nordic" quer dizer —, liga fio a fio.

> ⚠️ **Armadilha achada no caminho: `make NEMA=0` compila COM a GPU.** A
> variável se chama **`LV_NEMA`**. O `make` aceita variável desconhecida sem
> reclamar, então o flag errado deixa o padrão valendo e produz um binário
> *com* NeoChrom chamado "sem GPU" — compila, linka, roda, e o nome mente. Só
> apareceu porque os binários 1 e 3 saíram com o **mesmo tamanho**, o que é
> impossível. Agora o Makefile aborta com a correção escrita. Confira a
> variante no binário: `nm | grep -c nema_` tem de dar **0** no build sem GPU.

> ✅ **Velocidade resolvida em 31/08: `115200 8N1`, sem controle de fluxo.**
> Veio com foto da tela do terminal — *"Port: 4 115200 8N1 Non"*. Era chute de
> 9600 por algumas horas; fecha o item 6.2 da ESPEC, em branco desde que foi
> enviado.

> ✅ **E os bytes de comando também, no mesmo dia.** Valem `0xC1` calibra,
> `0xCB` inicia exame, `0xCF` encerra — **e só esses três**. Quem conhece o
> módulo decidiu: *"vamos arrumar assim até arrumarem o documento do
> protocolo"*, ou seja o documento está errado e será corrigido.
>
> ⚠️ **Não "conserte" isso de volta para a faixa `0xE0`.** Os números parecem
> errados a quem só leu o documento: `0xC1` cai na faixa que ele chama de
> ESTADO e lá significa "RASP PRONTA", e `0xCB`/`0xCF` não caem em faixa
> nenhuma dele — ficam no vão entre `0xCA` e `0xD0`. Essa estranheza é a razão
> de o documento ir ser corrigido, não erro de transcrição nosso.

> 🟢 **Os testes deixaram de olhar só o modelo.** Eles comparavam
> `magSaida.at(0) == MAG_CMD_AUTOCAL` — a constante contra ela mesma: mexer no
> `#define` mantinha tudo verde, provando que o byte chegou ao transporte e
> nunca **qual** byte. Enquanto o valor estava em disputa isso era o certo;
> decidido o valor, o teste passou a guardá-lo, com literal e um caso separado
> para a própria constante.

### A pilha USB, e por que a clássica

Para o U5 a ST **só publica a USBX**, e o exemplo CDC do próprio DK2 traz
`app_threadx.h` — exige um RTOS. A biblioteca **clássica** não vem no pacote do
U5, mas vem no do **H7 1.11.2**; ela é independente de família, e o que muda é
a cola sobre `HAL_PCD`, que a HAL do U5 tem.

A sequência de ligar o USB no U5G9 (clock do PHY pelo HSE, `VDDUSB`,
`EnableUSBHSTranceiverSupply`, `EnableOTGPHY`) saiu do `HAL_PCD_MspInit` do
exemplo `Ux_Device_CDC_ACM` da própria ST para esta placa.

> ⚠️ **`VID/PID` são os de exemplo da ST** (`0483:5740`), para o Windows
> carregar o driver CDC sem instalar nada. **Não pode ir para o produto** —
> equipamento médico que se apresenta com o identificador de outro fabricante é
> problema de rastreio. Está escrito no `usbd_desc.c`.

### 🔴 A CN2 **nunca** vai hospedar um pendrive — e isso não é falta de adaptador

Conferido no UM3223 Rev 2 (p.19, Tabela 8), porque a diferença custa uma tarde:

> *"can support a custom USB application (**Sink mode only**)"*

Da CN2 chegam ao STM32 **só `PA11` (D−) e `PA12` (D+)**. O `VBUS` não passa
perto de pino do microcontrolador, e não há chave de carga para a placa
**fornecer** os 5 V. Host USB tem de alimentar o dispositivo; esta porta só
recebe. O `LD5` verde inclusive acende *"when powered by a USB Host"* — ela
nasceu para ser o dispositivo.

Onde os `.md` dizem "não há porta USB A nem pendrive", isso lê como conector
faltando. **Não é.** Um adaptador USB-C→A não resolve, e quem comprar um vai
perder a tarde.

> 💡 **Mas o objetivo tem outro caminho, e ele inverte o sentido.** Exportar
> exame não precisa de pendrive: precisa que o dado chegue ao computador. Com
> a CN2 em modo **MSC** (armazenamento em massa) a placa aparece como um disco,
> e o PC **copia dela** — mesmo resultado, sem host, e usando a flash Octo-SPI
> que a placa já tem. No **produto**, se o pendrive continuar sendo requisito,
> aí sim é preciso prever chave de carga de `VBUS` na eletrônica.

### ✅ E em 29/08 a CN2 foi provada na placa

Captura do RealTerm, com o binário entregue no sábado: a porta COM **apareceu
sozinha**, e por ela saíram `E2 CR`, `E2 CR`, `EA CR`, `ED CR` — calibra,
calibra de novo, inicia exame, encerra. Que é exatamente a nossa máquina de
estados, com os bytes daquele binário (o do documento, antes da troca de 31/08).

O que isso prova, e é bastante: a pilha USB clássica do H7 **funciona no U5**,
o CDC enumera sem driver, a cola sobre `HAL_PCD` está certa, e o módulo do MAG
dirige o transporte de verdade. Nada disso era mais que argumento até sábado.

> ⚠️ **A captura não diz nada sobre quais bytes o MAG espera.** Ela mostra o
> *nosso* firmware falando, não o analisador ouvindo. Os bytes válidos
> continuam sendo `0xC1`/`0xCB`/`0xCF`, decididos em 31/08 — a coincidência de
> a foto trazer os antigos é só a idade do binário.

---

## ⏸️ Decidido e ADIADO: o projeto vai se chamar HM_BL

Em 28/08/2026 veio a instrução: *"não chama mais de MDCAP, é HM_BL este
projeto"*. **A decisão está tomada; a execução foi adiada de propósito.**

**Por que não foi feito na hora:** a tela tinha acendido pela primeira vez
naquela mesma noite. Renomear no dia seguinte confundiria a causa de qualquer
problema no teste do binário 3 — não se saberia se foi a GPU ou o rename. Trocar
uma coisa que funciona por uma que talvez funcione, no dia seguinte ao primeiro
sucesso, é mau negócio.

**O tamanho, medido em 29/08** — não é um `find/replace`:

| | |
|---|---|
| pastas | 2 (`MDCAP_FW`, `MDCAP_U5`) |
| arquivos com MDCAP no nome | 8, incluindo `.ioc` e o `.PrjPCB` do Altium |
| fontes que citam | 46 |
| documentos | 10 |
| **usos da global `mdcap.`** | **439** |
| macros | 10 famílias: `MDCAP_DEMO`, `MDCAP_BOARD_DK2`, `MDCAP_DIAG_LCD`, `MDCAP_NAVTEST`, `MDCAP_EXAMS`, `MDCAP_SHOTS`, `MDCAP_PERF`, `MDCAP_LANG`, `MDCAP_NO_NEMA`, `MDCAP_U5` |
| repositório | `github.com/thiagosaraiv4/MDCAP_FW.git` |

**O plano, em duas etapas separadas de propósito:**

1. **O que é visível de fora** — repositório, pastas, nome nos documentos e no
   pacote de gravação. É isto que atende ao pedido.
2. **O que é interno** — as macros e a global `mdcap`. Não muda nada para
   ninguém de fora, e é onde mora o risco de compilação.

**Antes de começar:** confirmar o que **HM_BL** significa. Isso decide se o nome
entra também nos textos de tela e no relatório, ou apenas nos arquivos.

---

## 📌 O que existe agora — ferramentas e verificação (29/08/2026)

Esta seção descreve o **estado atual das ferramentas**. Se você é uma sessão
nova, é daqui que sai o que dá para usar sem reinventar.

### Os quatro binários, e a escada de bissecção

Todos saem do mesmo fonte, com bandeiras diferentes do `make`:

| # | bandeiras | para quê |
|---|---|---|
| **0** | `DIAG=1 DEMO=0 LV_NEMA=0` | **LCD puro** — para depois do `BSP_LCD_SetBrightness` e pinta quatro barras que se invertem. Sem LVGL (zero símbolos `lv_`), 18 KB. Separa a cadeia física da de software |
| **1** | `DEMO=1 LV_NEMA=0` | **o aparelho** — software puro. **É o que funcionou em 28/08** |
| **2** | `DEMO=0 LV_NEMA=0` | sem dados de demonstração |
| **3** | `DEMO=1 LV_NEMA=1` | com o NeoChrom |

⚠️ **Nenhum dos quatro tem acelerador além do declarado.** Até 28/08 os binários
"sem GPU" tinham o **Chrom-ART ligado** — o `#undef LV_USE_DRAW_DMA2D` mora
dentro do `#if LV_USE_NEMA_GFX`, então com `LV_NEMA=0` ele não rodava. Conferido
no binário: 10 símbolos `lv_draw_dma2d_*` onde não devia haver nenhum. Corrigido
com guarda por família (`STM32U5G9xx`), para não desligar o Chrom-ART do H743,
onde ele é o acelerador legítimo.

### Marcadores legíveis por SWD

| símbolo | o que diz |
|---|---|
| `g_bootStep` | até onde o arranque foi (1 clock … 8 rodando, 9 no diagnóstico) |
| `g_falta` | 0 = não caiu; 1 HardFault, 2 MemManage, 3 BusFault, 4 UsageFault, 5 SecureFault, 6 NMI |
| `g_gpu2dErro` | quantas vezes a GPU reclamou. **Só existe no binário 3** — o `--gc-sections` o descarta onde não há GPU |
| `g_diagTrocas` | só no binário 0. **Conta voltas do laço, não trocas** — prova que o SysTick vive, nada mais |

⚠️ **Os endereços mudam a cada compilação, e já mudaram três vezes.** Nunca
copie de mensagem antiga. Eles saem do `.map`, e o empacotador **aborta** se um
endereço do texto não existir no ELF, ou vice-versa.

### Os LEDs dizem cinco coisas

| | |
|---|---|
| os dois piscando **juntos** | binário 0 rodando, normal |
| os dois **acesos fixos** | só no 0: parou dentro de um `HAL_Delay` — SysTick morto |
| só o vermelho piscando | `Error_Handler` |
| vermelho e verde **alternando** | o firmware **caiu** — leia `g_falta` |
| verde **fixo**, sozinho | o toque não respondeu; a tela funciona assim mesmo |

O ritmo do pisca sai do `SystemCoreClock`. Com a constante fixa que havia antes,
uma falha **antes** do clock subir piscava a cada ~11 s — na prática, aceso fixo.

### O pacote de gravação

Um zip só: `MDCAP_U5-COMPLETO.zip`, com projeto + binários + instruções.

* **três formatos por binário**: `.hex` (recomendado, carrega o endereço),
  `.elf` (idem, e traz símbolos para o depurador) e `.bin` (**sem endereço** —
  exige digitar `0x08000000`);
* **quatro `GRAVAR-*.bat`**: duplo clique, acham o `STM32_Programmer_CLI.exe`
  dentro do CubeIDE sozinhos, imprimem a versão dele e traduzem o resultado.
  Gerador versionado em `HM_BL/Docs/gera-bats-de-gravacao.py`;
* **`COMECE-AQUI.txt`** (uma página, para quem não é da área) e
  **`LEIA-PRIMEIRO.txt`** (o completo). **Uma fonte só** — o `LEIA.md` da pasta
  virou ponteiro depois de divergir do `.txt` em três pontos ao mesmo tempo.

> **Não precisa compilar para gravar.** Foi o que travou em 28/08. O gravador
> vem dentro do CubeIDE (`STM32CubeProgrammer v2.23.0`), em
> `plugins/...cubeprogrammer.win32_*/tools/bin/`.

### O `.ioc` de referência — `HM_BL/Docs/ioc-referencia/`

Existe porque perguntaram três vezes se os pinos estavam certos.

* **34 pinos**, com o mapeamento tirado de `db/mcu/STM32U5G9ZJTxQ.xml`, a base do
  próprio CubeMX — não escrito à mão;
* **validado executando**: o CubeMX foi rodado em modo linha de comando, carregou
  o arquivo e exportou o pinout (`OK`). O CSV com as posições no LQFP144 está na
  pasta, e o `MAPA-DE-PINOS.md` é gerado dele;
* confirmou por fonte independente que `PD0` = `LTDC_B4` e `PD1` = `LTDC_B5`;
* ⚠️ **fica em subpasta de propósito** — o CubeMX gera na pasta do próprio
  `.ioc`, então um "Generate Code" cria um projeto descartável ali e **não**
  encosta em `Core/Src/main.c`.

> **Os projetos da própria ST para o DK2 também não têm o LCD no `.ioc`.** Todos
> declaram `board=custom` e nenhum configura o LTDC. Nesta placa o painel é
> território do BSP.

---

## Histórico — como estava antes de acender (28/08, madrugada)

### A ordem de gravação mudou, e o motivo importa

Até 27/08 o primeiro binário a gravar tinha **a GPU NeoChrom ligada**. Agora o
primeiro tem a GPU **desligada**, e isso veio da segunda revisão independente.

> ✅ **SUPERADO EM 29/08/2026, e o texto abaixo ficou para trás por cinco dias.**
> A leitura por SWD da placa rodando a variante **com** GPU deu `g_bootStep = 8`,
> `g_falta = 0` e **`g_gpu2dErro = 0`**, e o *framebuffer* baixado mostra a
> interface desenhada. A ordem de gravação abaixo era a decisão certa **antes**
> dessa medição; hoje o `Build` produz a versão com GPU e ela é a que se grava.
> O binário 1 continua sendo a comparação quando a tela não acende.
>
> Fica registrado como se perdeu: a medição entrou como **seção nova** e ninguém
> voltou para retirar a afirmação velha. As varreduras de documentação de 02/09
> procuraram nomes e números, e **nenhuma procurou afirmação contradita por
> evidência que já estava no repositório**.

O NeoChrom não desenha nada diferente — mesma imagem, só mais rápido. Em troca
era, até 01/09, o único trecho da cadeia que **nunca tinha rodado em silício**, e
a falha dele é uma
**espera sem teto**: `nema_wait_irq_cl` é `while(last_cl_id < cl_id)` chamando
`lv_thread_sync_wait`, que com `LV_USE_OS == LV_OS_NONE` **retorna na hora**.
Sem contador, sem saída, dependendo de uma interrupção chegar. Se ela não vier:
tela **preta com a luz acesa**, congelada — a mesma cara do defeito de ontem.

Agravantes, todos conferidos: o retorno de `nema_init()` é **descartado** pelo
LVGL, e `nema_init` devolve `-1` se o registrador `0x1EC` não trouxer
`0x86362000`; há três `LV_ASSERT` → `while(1)` dentro do `lv_init`; e o Cube
1.9.0 **não traz um único exemplo de GPU2D** para comparar.

**Isto não é uma acusação ao NeoChrom.** É que ele é a variável não testada, e
num dia de uma tentativa a variável não testada sai da equação.

### Os cinco defeitos, e como cada um foi achado

| | Defeito | Sintoma | Achado por |
|---|---|---|---|
| 1 | HSE do LCD nunca era ligado | tela apagada, sem luz | 1ª revisão (26/08) |
| 2 | `demoSeedExams()` antes do primeiro `lv_timer_handler()` → `LV_ASSERT_NULL` | preta **com luz** | 2ª revisão (27/08) |
| 3 | `BSP_TS_GetState` desreferencia `Ts_Drv` nulo se o GT911 não responder | preta **com luz** (HardFault) | 3ª revisão (28/08) |
| 4 | **RTC/LSE fatal, e antes do LCD** | apagada **sem luz**, ~5 s | 4ª revisão (28/08) |
| 5 | Tratadores de falha mudos (`while(1)`) — **amplificava todos os outros** | preta **com luz** | 4ª revisão (28/08) |

⚠️ **Uma hipótese minha foi refutada:** eu anunciei o TIM3 do buzzer como causa,
em três arquivos e num binário entregue. A macro `__HAL_TIM_DISABLE` é
**condicional** — eu li o ponto de chamada e não a macro. Reconferido em 28/08:
a refutação se sustenta.

### O que mudou nesta madrugada

| | |
|---|---|
| **RTC deixou de ter poder de veto** | falhou, fica ausente e o arranque **continua**; `hrtc.Instance` volta a `NULL` e o `Rtc.hpp` testa isso antes de tocar no periférico |
| **Duas linhas do LSE eram inertes** | `HAL_PWR_EnableBkUpAccess()` escrevia com o clock do PWR **desligado**, e o `LSEDRIVE` caía num BDCR protegido. Hoje era inócuo (`RCC_LSEDRIVE_LOW` = 0), mas o único parâmetro ajustável não podia ser ajustado |
| **Quedas agora se veem** | os seis tratadores piscam **vermelho e verde alternando**; `Error_Handler` continua só vermelho. `g_falta` diz qual foi |
| **Clock da DCACHE2** | a ST diz que ela "opera em conjunto com o GPU2D"; ligávamos só metade do par |
| **Comentário de coerência corrigido** | dizia que as escritas **do CPU** ficariam no cache — o M33 não tem cache de dados para SRAM interna. Quem a DCACHE2 serve é a **GPU**. A conclusão não muda; o motivo sim |

### O que a 4ª revisão conferiu e estava certo

Vale registrar, para ninguém refazer: `SystemClock_Config` é idêntico ao
exemplo da ST (HSE incluso); os nove arquivos do BSP são **byte a byte** iguais
aos do Cube 1.9.0; `MX_LTDC_ClockConfig` é a `__weak` do BSP e não está
sobreposta; os vetores 118/132/133 apontam para os tratadores reais; a sequência
de três passos do `flush_cb` está correta; os dois framebuffers estão alinhados
a 32 e não se sobrepõem; os 3008 KB do linker batem com o script da própria ST
para o DK2; e a **ES0595 não tem nenhum item sobre LTDC, GPU2D, DCACHE ou
GFXMMU**.

### O que só a placa responde

A interrupção do GPU2D chega? O registrador `0x1EC` devolve `0x86362000`? O
GPU2D precisa do clock da DCACHE2 para transacionar? O LSE parte com drive
`LOW`? Nenhuma dessas tem resposta sem silício — e o RM0456 não está aqui.

---

## Leia isto primeiro

### Estado verificado em 27/08/2026

| Instrumento | Resultado |
|---|---|
| `MDCAP_NAVTEST` | **547/547**, código 0 |
| `make` em `MDCAP_U5` | **linka** — 470 KB de flash (11,5%), 2.410 KB de RAM (80,1%) |
| o mesmo `make` **com o `PATH` da IDE** | **linka**, código 0 — sem Git e sem MSYS no caminho (26/08) |
| botão **Build** do STM32CubeIDE 2.2.0 | **0 errors, 0 warnings** em 9,4 s; mesmo tamanho do build por linha de comando (26/08) |
| **NeoChrom VG ligado** no firmware do U5 | linka — 468 KB de flash (11,1%), 2.089 KB de RAM (69,4%); 96 símbolos `nema_` no binário (26/08) |
| **Firmware de demonstração** (`DEMO=1`) | linka — 470 KB de flash (11,5%), **2.410 KB de RAM (80,1%)**; dados sintéticos e persistência em RAM (26/08) |
| **Revisão independente** (Fable 5) | 6 achados, o primeiro fatal (o HSE do LCD); todos corrigidos e reconferidos por mim (26/08) |
| **Gravação num kit de verdade** | ✅ **grava até o fim** — confirmado pelo Ricardo em 27/08 |
| Firmware de teste de terceiro no mesmo kit | ✅ **roda** — prova que placa, boot, jumpers e alimentação estão bons (27/08) |
| 🔴 **A tela acende?** | **NÃO SABEMOS.** Apagava por causa do TIM3; corrigido em 27/08 e **ainda não gravado** |
| Zip de entrega | extraído em diretório limpo, **compila e o `.bin` sai idêntico** ao do repositório |
| `check-arm-u5.sh` | sem erros para **cortex-m33** |
| `MDCAP_SHOTS` | **35/35** telas, código 0 |
| `MDCAP_LANG` × `MDCAP_SHOTS` | 35/35 em **pt, en e es**, código 0 |
| Coluna inglesa do `i18n` | **idêntica ao HEAD anterior**, literal a literal |
| `./check-arm.sh` | sem erros (2 avisos antigos), e **guarda de byte NUL** desde 15/08 |
| `lv_assert.txt` | não apareceu |
| **Percurso completo por toque real** | **passou** — ver "Registro de 14/08/2026" |
| **Persistência dos ajustes** | **passou** — ajustados, processo fechado, reabertos e conferidos; bloco corrompido à mão foi recusado |
| **Persistência da calibração** | **passou** — referências do cilindro e registro pré-exame sobreviveram; bloco corrompido virou aviso na tela de Serviço |
| **Persistência dos limites de alarme** | **passou** — limites e interruptores sobreviveram; bloco corrompido levantou `ALARM_TECH_LIMITS_LOST` |

Tudo commitado e no `main`. **Nada foi testado em hardware** — não existe placa.

> 🟢 **O percurso principal deixou de ser não testado por uso.** Em 14/08/2026
> o fluxo inteiro — cadastro, calibração, monitoração, gravação, marcador,
> finalização, lista e CSV — foi percorrido com mouse e teclado virtual de
> verdade, e o CSV exportado confere campo a campo com o que foi digitado. Isto
> vale **só para esse caminho**, no simulador. As demais telas continuam
> verificadas apenas por captura e injeção de evento.

> 🟢 **Existe projeto para o U5 desde 21/08/2026**, em `MDCAP_U5/` — **irmão** do `MDCAP_FW`, não dentro dele —, e ele
> **linka e RODA NA PLACA** desde 28/08/2026 — 471 KB de flash (11,5% de 4 MB)
> e 2.415 KB de RAM (80,3% de 3.008 KB, com os dois *framebuffers* dentro do
> chip). Ver `MDCAP_FW/PORTE_U5.md` e `MDCAP_U5/LEIA-ME.md`.
>
> ⚠️ **O H743 saiu de cena em 11/08/2026.** Não há mais placa para gravar. Não
> gaste tempo fazendo o firmware do H7 linkar, medindo FPS nele ou
> implementando MPU/cache nele — ver "6-ter. Preparação para o U5G9". O alvo é
> o STM32U5G9.
>
> 🔴 **O que esses números NÃO cobrem.** As 661 verificações e as capturas
> rodam no **simulador**, que não tem LTDC, DMA2D, SDRAM, cache, MPU nem
> interrupções. O `check-arm.sh` era `-fsyntax-only` e ficou superado pelo
> build gerenciado — ver a seção da esteira, 04/09. **O firmware do H7 não
> linka hoje**, então não existe binário de MCU há semanas.
>
> E o teste por uso de 14/08 foi com **mouse**, num PC. Não diz nada sobre
> touchscreen resistivo, dedo com luva, nem tempo de resposta do painel real.
>
> Uma revisão de código do lado do firmware, feita em 11/08/2026, encontrou
> **três defeitos que o simulador é incapaz de ver**, um deles de corrupção de
> memória. Ver "Revisão de firmware" na seção 7 antes de qualquer trabalho no
> alvo.
>
> 🔴 **`time(NULL)` devolve −1 no firmware — CONFIRMADO.** Não há
> `_gettimeofday` e o link usa `nosys.specs`. Todo exame gravado no alvo nasce
> datado de **07/02/2106**, e o relógio da tela continua certo porque lê o RTC
> por outro caminho. **O simulador não vê isto.** Ver "6-quater".

**Do escopo contratado resta só o que depende de terceiros:** FW02 (CIs da
placa) e FW06 (protocolo do MAG4). SW01–SW06 e FW01, FW03, FW04, FW05, FW07
estão fechados. O relatório está em `RELATORIO_SW_FW.md`.

> ⚠️ **O ALVO MUDOU EM 18/08/2026, e isso é maior que o escopo contratado.** O
> aparelho deixou de ser medidor pontual de 40 minutos e passou a ficar lendo
> **até o paciente sair do leito — 3 a 4 dias ou mais**, em linha no ventilador,
> com a tendência completa como entregável. Sem canopy.
>
> Seis frentes já foram fechadas por causa disso (formato de arquivo que
> sobrevive à queda de energia, calibração que vence, arrasto no tempo, períodos
> inválidos, janela de dias, leitura em bloco). O que resta está na seção
> "Modo contínuo" — e três definições de produto continuam pendentes: **retenção**
> (quantos exames ficam no aparelho), **intervalo de amostragem do contínuo** e
> **por onde o dado sai**. As três dimensionam a memória externa; ver 5-bis.

### As armadilhas que já pegaram mais de uma vez

> **Cinco novas entraram em 28-29/08/2026**, quando o firmware finalmente rodou
> em hardware. Estão numeradas de A a E, antes das antigas, porque são as mais
> recentes e nenhuma delas apareceria em revisão de leitura.

**A. `#undef` dentro de outro `#if` — a bandeira que não desliga o que promete.**
O `#undef LV_USE_DRAW_DMA2D` mora dentro do `#if LV_USE_NEMA_GFX`. Com
`LV_NEMA=0` aquele bloco não roda, e o **DMA2D ficava ligado** justamente nos
binários chamados "sem GPU" e "software puro". O comentário noventa linhas acima
dizia "DESLIGADO desde 26/08"; o código dizia o contrário.

*A forma geral:* **bandeira de compilação se confere no BINÁRIO, não no fonte.**
`arm-none-eabi-nm` e conte símbolos. Aqui foram 10 `lv_draw_dma2d_*` onde não
devia haver nenhum — e o binário "com GPU" era o único sem eles.

**B. Campo novo em struct compartilhada → o stub do simulador tem de seguir.**
`app.cpp` e `app.h` são compilados pelos dois alvos; `powerManager.cpp` **só pelo
firmware**. Ao acrescentar `batt.valido`, sem pôr `valido = true` no
`sim_stubs.cpp` o simulador cairia no ramo "sem medidor" e mostraria `--%` para
sempre. *Toda vez que um campo nasce de um lado, procure o stub do outro.*

**C. `.bat`, script de shell e afins se testam EXECUTANDO.** Os `GRAVAR-*.bat`
tiveram dois defeitos — um circunflexo a mais em `2^^>nul` e parênteses dentro do
bloco `if/else`, que o `cmd` rejeita. **Nenhum dos dois apareceria em revisão de
leitura**, e os dois quebravam o arquivo inteiro. Rodar custou trinta segundos.

**D. Duas cópias do mesmo documento divergem — sempre.** O `LEIA.md` da pasta de
entrega e o `LEIA-PRIMEIRO.txt` do zip diziam a mesma coisa. Numa única passada
de conferência apareceram **três divergências**: qual binário gravar primeiro,
quanto esperar, e a tabela de LEDs. Nenhuma das duas estava obviamente errada.
O `LEIA.md` virou ponteiro. *Fonte única, ou nenhuma.*

**E. `git add -A` traz o que a IDE deixou para trás.** Dois arquivos `.launch` do
Eclipse entraram em dois commits sem ninguém notar. Além de serem da máquina de
quem abriu a IDE, ambos tinham `fPerformBuild=true` — mandavam **compilar antes
de gravar**, exatamente o que estávamos tentando evitar. *Olhe o `git status`
antes do `add`, e ponha no `.gitignore` o que a ferramenta gera.*

**G. `--gc-sections` NÃO descarta seção que resolve símbolo fraco.** Com a
pilha USB dentro, o binário de **diagnóstico** — que nunca chama o USB — foi de
18.824 para 25.020 bytes e ganhou 33 símbolos `USBD_`. O motivo: a cola
sobrepõe `HAL_PCD_MspInit` e as callbacks, que são `__weak` na HAL, e o linker
mantém a seção que as resolve.

Isso quebrava a garantia escrita na página de gravação: **o tamanho do binário 0
é a única medida que ele oferece do próprio isolamento.** A correção foi
explícita — `#if defined(MDCAP_BOARD_DK2) && !MDCAP_DIAG_LCD`.

> ⚠️ **A explicação acima estava errada, e a correção importa.** O
> `--gc-sections` **descarta** sim uma seção que resolve símbolo fraco, desde que
> nada alcançável a referencie. O que mantinha a pilha viva era outra coisa: a
> `.isr_vector` é `KEEP` no *linker script*, e o startup referencia
> `OTG_HS_IRQHandler`. Com o tratador definido, a tabela de vetores puxava o
> `HAL_PCD_IRQHandler` → as callbacks `__weak` da HAL → as fortes da nossa cola →
> a pilha inteira.
>
> **Portanto a guarda que sustenta tudo é a do `stm32u5xx_it.c`**; guardar os
> outros três não bastaria. Corrigido após revisão independente.

*A forma geral, essa sim:* **a tabela de vetores é uma raiz de alcance que o
`KEEP` torna imune ao `--gc-sections`.** Definir um tratador de interrupção
arrasta para o binário tudo o que ele alcança, mesmo que nada o chame. E quem
descobre isso é o `nm`, não o raciocínio.

**F. Buffer não inicializado + retorno descartado = a tela mostra a pilha.**
`BQ27441::readWord` declarava `uint8_t data[2];`, ignorava o retorno do I²C e
devolvia o vetor. Sem o medidor no barramento a HAL retorna `HAL_BUSY` **sem
tocar no vetor** — e resto de pilha ia para a barra de estado uma vez por
segundo. Eram **quatro** funções no mesmo arquivo com o padrão, enquanto a
vizinha `readControlWord` sempre fez certo.

*E o corolário:* **corrigir a leitura sozinho deixaria pior.** Tudo zerado, a
barra passaria a anunciar "0% com bateria crítica" — emergência inventada num
aparelho sem bateria. Precisou de um critério físico (tensão 0 mV = medidor
mudo, porque bateria vazia ainda dá ~3000 mV) para separar *sem medida* de
*medida ruim*.


**0. Caso que FABRICA o efeito em vez de criar a causa.** Pegou três vezes em
19/08/2026, e a terceira só apareceu como **instabilidade**, não como falha.

O padrão: o caso chama `alarmsSetCondition(X, true)` para simular uma condição
que **alguém deriva** — `sensors.c` reescreve `SENSOR_FAIL` a cada quadro lido, e
desde 19/08 `alarms.c` reavalia `CALIB_EXPIRED` a cada tick. A marcação manual é
apagada pelo dono da condição, e o caso passa ou falha conforme a corrida.

Enquanto o efeito não tem dono, o caso passa e parece correto. **No dia em que
alguém liga a causa de verdade, ele quebra — ou, pior, fica instável**, o que
ensina a repetir a rodada em vez de olhar.

A forma geral vai além de alarme: vale para qualquer estado que uma tarefa
periódica recalcula. `grep -n "SetCondition" QtLvgl/lvglsimulator.cpp` acha os de
alarme; para o resto, a pergunta é "quem mais escreve isto?".

**1. Guarda silenciosa + função que troca a tela sem trocar o estado.** Pegou
quatro vezes. `examFlowSetupDone()` começa com `if(state != EXAM_SETUP) return;`
— chamar `loadPatientSetupScreen()` em vez de `examFlowEnterSetup()` carrega a
tela e deixa o estado errado, e o botão seguinte desiste calado. O operador fica
apertando um botão morto sem nenhuma mensagem.

A forma geral é mais ampla que o `grep` sugere: **caminho de falha que um botão
alcança e ninguém informa.** `grep -n "if(state !=" App/*.c` acha só a
comparação; o que interessa também são retornos `bool` descartados.

**2. Substituição de código sem asserção não é edição, é aposta.** Um
`.replace()` que não encontra a linha não faz nada e não avisa. Foi assim que
ponteiros estáticos ficaram nulos enquanto os locais continuavam existindo, e o
arranque travou em `LV_ASSERT` — que no MCU é `while(1)`: sem crash, sem log.

Corolário: **a função de retradução só pode ser chamada depois que o último
widget que ela toca existir.** Em `testFlow.c` isso é o fim de
`calibrationInit()`, não o de `patientSetupInit()` — as duas telas moram no
mesmo arquivo e o splash inicializa o cadastro primeiro.

**3. Verde que não prova nada.** O caso mais caro: 256 KB de pool passaram
16/16 na captura uma vez, eu chamei aquilo de "evidência direta de que o heap
comporta as telas", e era sorte — a falha era intermitente. Regras que saíram
disso:

- **Todo caso de teste novo tem de ser visto FALHAR** com a correção desfeita.
- **Confira o código de saída do `make`** antes de acreditar num teste: binário
  velho rodando dá verde que não vale.
- **`grep ... | head` devolve o código do `head`.** Um verificador escrito
  assim nunca dispara o ramo de "teste vazio".

**4. Teste que olha o modelo em vez da tela.** Pegou três vezes, e é o mais
sutil dos quatro: o caso **percorre o caminho certo**, navega certo, e ainda
assim não verifica nada — porque a asserção lê a variável onde o defeito está no
widget.

Em 17/08/2026, o caso da busca de paciente disparava o evento na linha,
confirmava que a navegação ia ao cadastro e afirmava `mdcap.patient.name[0]`.
Verde. O comentário dele dizia "leva ao cadastro **com o nome preenchido**" — a
intenção era a tela; a asserção era o modelo, que estava certo o tempo todo. A
tela abria em branco e o "Continuar" apagava o paciente. Quem achou foi o
operador.

> É diferente da armadilha 3. Lá o teste não exercita o que promete; aqui ele
> **exercita e olha para o lado errado da fronteira** — e isso é pior que caso
> ausente, porque afirma cobertura.

**Regra:** verificar do lado da fronteira em que o operador está. Defeito de
"a tela não mostra" se verifica com `lv_label_get_text()` /
`lv_textarea_get_text()`, nunca com a variável que os alimenta. Ao escrever caso
novo, perguntar **qual mutação o derruba**; se a resposta for "nenhuma que o
operador perceberia", a asserção está no lado errado.
- Teste que compara valores num sinal **constante** não detecta movimento;
  marque o dado com valores distinguíveis.
- Teste cuja premissa depende de fase (índice de anel, acumulador) precisa
  **forçar a premissa e verificar que forçou**.

**5-quater. A ferramenta acha OUTRO programa com o mesmo nome, e não avisa.**
26/08/2026. O botão *Build* do CubeIDE finalmente rodava e parava em `Program
"make" not found in PATH`. A correção óbvia — apontar o `.cproject` para o
`make` que vem dentro do próprio CubeIDE — resolveria **a mensagem**, e o build
morreria logo depois, por um motivo que a mensagem não mencionava.

Porque o `Makefile` varria a aplicação com `find`, e **o `PATH` da IDE não tem o
`find` do Unix**. O que ele tem é `C:\Windows\system32\find.exe`, que existe
desde o DOS e é o comando de **procurar texto dentro de arquivo**. Ele assume o
lugar, lê `-name '*.c'` como o texto a procurar e responde *"Arquivo não
encontrado - \*.c"*.

O resultado não é "`find` não encontrado". É **lista de fontes vazia**, e o build
seguindo em frente. Conferido rodando o `make` com o `PATH` reduzido ao da IDE,
antes de mexer em qualquer coisa.

> A forma geral, e é ela que vale para além deste caso: **um comando que não
> está no `PATH` pode não faltar — pode ser substituído.** `find`, `sort`, `link`
> e `more` existem no Windows com outro significado. O sintoma não é ausência, é
> resposta errada com cara de resposta.

Duas saídas, e escolhi a segunda:

| | |
|---|---|
| pôr o `find` certo no `PATH` | conserta esta máquina. A próxima quebra igual. |
| **não depender de `find`** | a varredura virou `make` puro (`rwildcard`, só `$(wildcard)`). Não há o que faltar nem o que substituir. |

Junto veio o irmão do mesmo problema: a IDE chama o `make` por caminho absoluto
e **não põe o diretório dele no `PATH`**, então o `make` não acha `sh.exe` e cai
no `cmd.exe`, onde `mkdir -p` e `rm -rf` não existem. O `SHELL` passou a ser
derivado do próprio `$(MAKE)` que invocou — o que também faz o build da IDE e o
do terminal rodarem no **mesmo** shell, que é o que a 5-bis logo abaixo pede.

**A verificação teve de mudar junto, e é o ponto.** Não bastava `make` linkar no
terminal — era exatamente isso que dava confiança falsa. Passei a rodar o build
com o `PATH` **reduzido ao que a IDE oferece**, e a comparar a lista de fontes
antes e depois da mudança: **572 fontes, idênticas**. Sem essa comparação, trocar
`find` por `rwildcard` poderia ter perdido arquivos calado — o mesmo defeito que
eu estava consertando, por outra porta.

**5-ter. Projeto dentro de projeto: o Eclipse não importa.** Custou uma volta
inteira em 21/08/2026. Criei o projeto do U5 em `MDCAP_FW/U5`, escrevi `.project`
e `.cproject`, e **nada disso ia funcionar** — o Eclipse mostra o diretório como
*subpasta* do projeto de fora e não oferece importar. Só apareceu quando o
operador mandou a captura do Project Explorer.

A saída foi tirar de dentro: `MDCAP_FW/U5` virou `MDCAP_U5`, irmão. **Quem
"organizar" isso movendo de volta reintroduz o problema**, e por isso o motivo
está escrito dentro do próprio `.project`, e não só aqui.

> A forma geral: **estrutura de diretório é interface com a ferramenta**, não só
> arrumação. Vale para o Eclipse, para o `qmake` (dois fontes de mesmo nome
> colidem no mesmo `.o`) e para o `make` (objeto que espelha o caminho do fonte).

**5-bis. Guarda que roda com flag diferente da do build de verdade.** Pegou em
21/08/2026, e o estrago foi exatamente o que uma guarda deveria impedir.

O `check-arm.sh` existe para responder *"vai compilar no CubeIDE?"*. Ele passava
`-DMCU=stm32h7xx`; **o CubeIDE passa `-DMCU=stm32h7`**. Enquanto a HAL era
incluída colando `MCU` + `"_hal.h"`, as duas grafias davam headers diferentes —
e o check dizia **verde** com o CubeIDE parando em
`stm32h7_hal.h: No such file or directory`.

Pior que não ter guarda: guarda que roda com outra configuração **dá
confiança**. Eu commitei duas mudanças em cima dessa confiança.

Corrigido nos dois lados, e a ordem importa:

1. **Os defines do `check-arm.sh` passaram a ser os do CubeIDE**, copiados do log
   de build — inclusive o `LV_CONF_INCLUDE_SIMPLE`, que também faltava.
2. **A HAL deixou de depender da grafia de `MCU`.** Sai da *macro de
   dispositivo* (`STM32H743xx`, `STM32U5G9xx`), que é obrigatória e única nos
   dois builds — sem ela o CMSIS nem escolhe o header do chip. Vale para
   `commons.hpp`, `perf_measure.h` e `Uart.hpp`, que eram os três lugares.

O passo 2 é o que fecha a classe: com ele, a grafia de `MCU` deixa de importar
para qualquer alvo.

> **A pergunta que a guarda tem de responder é "o build de verdade passa?", e
> não "uma compilação parecida passa?".** Ao escrever verificação que imita um
> build, os flags saem do build — copiados, não lembrados.

**5. Ferramenta que reescreve mais do que você mandou.** Três formas, todas já
custaram retrabalho, e nenhuma delas dá erro:

- **PowerShell `Get-Content -Raw | Set-Content -Encoding utf8` re-codifica o
  arquivo inteiro.** Em 19/08/2026 os ícones do `app.h` viraram mojibake e o
  `git diff --stat` acusou **136 linhas alteradas num arquivo onde a intenção
  era não mudar nada**. Neste projeto isso é grave: os ícones da interface são
  caracteres Unicode dentro do fonte e os textos têm acento desde 17/08 —
  **corrupção de codificação não quebra a compilação, quebra a tela.** Escreva
  com `python` e `io.open(..., encoding='utf-8')`, ou com ferramenta de edição
  que preserve o resto do arquivo.
- **Heredoc come a barra invertida.** `\0` e `\r\n` escritos assim entram no
  fonte como byte NUL e quebra de linha de verdade. Registrado em 15/08; a saída
  é montar a barra com `chr(92)`, ou um marcador trocado depois.
- **Log velho no disco parece resultado novo.** `navtest.log` da rodada anterior
  lido como se fosse desta — e o `PATH` **não persiste entre chamadas de
  ferramenta**, então o Qt sai do caminho e o binário nem chega a rodar (código
  127, que não é falha de teste). Apague o log e ponha o `PATH` **no mesmo
  comando** que roda o teste.

> O que as três têm em comum: a ferramenta faz mais — ou menos — do que a
> intenção, e informa sucesso do mesmo jeito. A defesa também é uma só: **olhar
> o efeito em bytes, não a mensagem.** `git diff --stat` denuncia re-codificação,
> `xxd` denuncia NUL, código de saída denuncia binário que não rodou.

### Os quatro documentos, e o que cada um responde

Quatro `.md` no projeto. Abrir o errado e acreditar nele já aconteceu — três
deles têm partes que são **história**, não estado corrente.

| Arquivo | Responde | Quando muda |
|---|---|---|
| **`ESTADO_DO_PROJETO.md`** (este) | "em que pé está tudo, agora" | toda sessão que mexer no projeto |
| `MDCAP_FW/PORTE_U5.md` | "o que quem for gravar no U5G9J-DK2 precisa saber" | **vai junto com o código, quando ele for enviado** |
| `MDCAP_U5/LEIA-ME.md` | "como compilar e gravar no kit" | quando o build ou a gravação mudarem |
| `RELATORIO_SW_FW.md` | "o que foi entregue contra a proposta" | a cada emissão para o cliente |
| `ESPEC_INTERFACE_MAG4.md` | "o que o firmware precisa receber do sensor" | **para enviar e voltar preenchido** |
| `MIGRACAO_LVGL9_CONTEXTO.md` | "como a migração do LVGL foi feita e por quê" | congelado; só correções de rumo |
| `PERFORMANCE_REPORT_IHM.md` | "que número foi medido, em que máquina" | quando houver medição nova |

**Os dois últimos começam com uma seção 0** que lista o que neles envelheceu —
o LVGL 9.2.2 virou 9.5.0, o H743 saiu do projeto. Medição e registro de
migração **não se apagam por ficarem velhos**: perde-se o porquê das decisões.
O que se faz é datar e dizer o que deixou de valer.

**Serviço prestado entra na seção 3.3 do `RELATORIO_SW_FW.md`**, com data, item
da proposta e como conferir. É o que impede trabalho feito de sumir entre uma
emissão e outra.

### TRABALHO COMEÇADO E NÃO TERMINADO

A lista única do que está pela metade. **Cada sessão que parar no meio escreve
aqui antes de sair**; é o que impede a próxima de ter de ler transcrito de
sessão alheia para descobrir o que existe.

> **E antes de "passar contexto" de uma sessão para outra, olhe o repositório.**
> `git log`, `git status` e um grep neste arquivo respondem em um minuto o que
> ler transcrito alheio não responde. Em 14/08/2026 duas sessões tentaram
> transferir trabalho entre si e não havia nada a transferir: a segunda já tinha
> lido este documento, absorvido o trabalho e ido adiante.
>
> **Datas aqui são LOCAIS (UTC-3).** Depois das 21h o relógio UTC já virou o dia,
> e uma entrada datada pelo UTC não bate com o `git log` nem com o `mtime` dos
> arquivos — aconteceu em 14/08 e foi corrigido.

Feito e fechado não entra aqui — entra no registro do dia. Isto é só o que está
aberto.

| # | O quê | Onde parou | Próximo passo |
|---|---|---|---|
| 1 | ✅ **Epoch do firmware** (seção 6-quater) | **fechado em 14/08.** Passo 5 feito; passos 3 e 4 **cancelados** — ver o porquê abaixo | — |
| 2 | ✅ **Cartão da tela inicial** | **fechado em 14/08**, graduado por prioridade | — |
| 3 | **Quem pode calibrar** — operador ou só serviço | pergunta de produto, 6-sexies | resposta do Ricardo; muda a tela, não o `calStore.c` |
| 4 | ✅ **`averageIntervalMin`** | **fechado em 15/08** — era o mesmo defeito do intervalo de amostra | — |
| 5 | **Limiares de alarme definitivos** | `alarms.c` usa faixas de plausibilidade | planilha de ERU |
| 6 | **Licenças: idioma** | texto mantido na forma original | item 10 da qualidade: confirmação regulatória |
| 7 | ✅ **Licença da fonte Ubuntu** | **fechado em 21/08**: o texto oficial da UFL 1.0 entrou na tela, verbatim e conferido por MD5 — ver a seção do dia | — |
| 8 | ✅ **Pico de 138 ms no render** | **fechado em 21/08**: era do simulador, não da interface — ver a seção do dia | — |
| 9 | **Fadiga de alarme no contínuo** | levantada em 18/08 no mapa do modo contínuo; nada implementado | decisão clínica: o que silencia, por quanto tempo, e o que **nunca** silencia |
| 10 | ✅ **Lista de exames não distingue contínuo de pontual** | **fechado em 26/08** — a linha diz o tipo, e a duração troca de unidade em vez de somar minutos até 5.760 — ver a seção do dia | — |
| 11 | 🔴 **Nome da fonte modificada** | descoberto em 21/08 ao conferir contra a Ubuntu oficial: a fonte embutida é uma *Modified Version* (recortada, com 50 glifos trocados por ícones) mas continua se chamando `Ubuntu Regular` | a UFL exige renomear — 2(b) inteiramente, ou 2(c) com acréscimo tipo `Ubuntu derivative X`. Escolher qual, e regravar a tabela `name` + `gl_system_font.c` |
| 12 | ✅ **A tela do kit acende — SIM** | gravado em **28/08/2026, 22:40**: o binário `1` (`DEMO=1 LV_NEMA=0`) arrancou de primeira. Tela, toque, LVGL com acentos e a aplicação rodando — tudo por desenho de **software** | **FECHADO.** Não se sabe qual das seis correções resolveu: o binário carrega todas juntas. O binário `3` (NeoChrom) responde parte disso |

#### 1. Epoch — FECHADO em 14/08/2026, e dois passos foram cancelados

`time(NULL)` saiu do projeto: **não há mais nenhuma ocorrência**. Detalhe na
6-quater; o resumo é que o passo 5 foi feito e os passos 3 e 4 se revelaram
desnecessários.

### Onde estão as coisas

**O que está pela metade está na tabela logo acima**, não espalhado pelas
seções. Registro do dia em "Registro de 10/08/2026", logo abaixo. Memória e pool em
"O pool tem tamanho medido". Integração com o MAG4 em "Camada de sensores".
Pendências reais e verificadas na seção 7.

---

## Registro de 14/08/2026

### O percurso completo, percorrido a dedo

O fluxo dos oito passos da seção 2 foi executado no simulador com toque e
teclado virtual reais — não por `lv_obj_send_event`, não por captura. Passou
inteiro, sem travar, sem crash: cadastro → modo → calibração → monitoração →
gravação → marcador → finalizar → resultado → lista → CSV.

A prova não é a tela, é o arquivo. O CSV exportado ao fim traz campo a campo o
que foi digitado no teclado virtual, o bloco de média bate com a tela de
resultado, e o marcador aterrissou na amostra certa:

```
Paciente;joao        Nascimento;01/01/1980      Sexo;Masculino
Peso (kg);80         Altura (cm);170            Modo;Ventilador
Intervalo de media;00:00 - 00:40   REE medio;1748   CV VO2;4,7
20;1702;0,86;242;207;40,3;34,7;4,3;489;8,0;18;nao;sim   <- o marcador
```

**Duas pendências da seção 7 morreram aqui**, e por motivos diferentes:

* a lista de exames **já** está paginada ("1-32 de 43") — o teto de 6 sem
  rolagem tinha sido resolvido e a pendência ficou para trás;
* o **"% do predito" calcula** (102%). A pendência do Harris-Benedict era
  condicional, não um defeito: falta idade só quando a data de nascimento não
  é preenchida. Preenchida, sai o número. **Cuidado ao ler isto:** vale no
  simulador. No alvo, `patientAgeYears()` quebra por outro motivo — o
  `localtime(−1)` do item 5 em "6-quater" —, e é isso que o `civilTime.c`
  está resolvendo. São dois problemas distintos com o mesmo sintoma na tela.

### Como injetar toque no simulador (importa para quem for automatizar)

O toque precisa **durar mais que um tick do LVGL (~16 ms)**. O
`touchpad_read_cb` amostra o estado do botão em vez de enfileirar evento,
então um clique instantâneo cai entre duas leituras e desaparece — a tela nem
pisca. Dedo humano nunca esbarra nisso; automação esbarra sempre.

E o oposto também morde: press longo demais entra na repetição do
`lv_buttonmatrix` e digita o caractere duas vezes. **~120 ms é o alvo** — foi
com essa duração que o percurso inteiro correu sem uma tecla repetida.

### Overlay de FPS: saiu da tela do aparelho

O `LV_USE_PERF_MONITOR` desenha dentro dos 800×480, e a tela não tem canto
livre: inferior esquerdo cobre o **Abortar**, inferior direito o **Salvar**,
superior esquerdo o **nome do paciente**. Cada canto já tinha sido tentado;
escolher posição era escolher qual elemento esconder — e escondia justamente
durante o teste por uso, que é quando a interface precisa ser vista inteira.

Agora `LV_USE_PERF_MONITOR 0` e a medida foi para a **barra de título da janela
do Qt** (`LvglSimulator::updateTitleStats`):

```
Metabolix M1  —  18 fps | CPU 1% | laco 3.0 ms (max 12.0 ms) | entrega 1.0 ms
```

Sem custo de pixel, visível o tempo todo, e a janela deixou de se chamar
"MainWindow".

> ⚠️ **Esse fps é quadro ENTREGUE**, contado em `update_frame()` (uma vez por
> flush), e não período de atualização como o overlay do LVGL. Com a tela
> parada ele cai para ~15 porque não há o que redesenhar. **Isso é esperado,
> não é queda de desempenho.**
>
> ⚠️ **E o campo do tempo mudou de nome em 21/08/2026, porque o nome mentia.**
> Ele se chamava `render` e media o tick inteiro — entrega do quadro ao Qt
> inclusive —, e a entrega custa uma ordem de grandeza mais que o desenho.
> Agora são dois campos: **`laço`** (o `lv_timer_handler()` inteiro, com o
> máximo acumulado desde o arranque) e **`entrega`** (cópia + redimensionamento
> + pixmap, que **não existe no aparelho**). Custo de interface é a diferença.
> Ver a seção de 21/08 sobre o pico de 138 ms.

No MCU, quando for preciso medir, religar em `lv_conf.h` e escolher o canto que
atrapalhar menos a tela sob análise.

### Teclado da data: dígitos e barra, nada mais

A data de nascimento abria no teclado alfabético, e digitar `01/01/1980` exigia
começar por um toque no `1#` para achar os números — atrito puro num campo que
só aceita dígito e barra, ainda mais com luva.

Agora tem mapa próprio (`LV_KEYBOARD_MODE_USER_1`, em `testFlow.c`). A
disposição das três colunas de dígitos **copia a do teclado numérico** de
Peso/Altura de propósito, para o operador não reaprender posição ao pular de
campo. O que muda é a quarta coluna: sem `+/-` e sem `.` (não existem em data),
com a barra, e sem a tecla de voltar às letras, que só serviria para errar.

Verificado por uso: data inteira digitada, dez toques e dez caracteres; `⌫`
apaga exatamente um; `✓` fecha o teclado.

### Achados menores

**Corrigidos no mesmo dia:**

* **"0 min" para exame curto.** A duração truncava para minuto, então 40 s
  viravam "0 min" — que lê como se nada tivesse sido gravado, logo depois de o
  operador gravar. Agora abaixo de um minuto mostra segundos ("10 s"). Entrou
  `STR_SEC_SHORT` no `i18n`, nos três idiomas.
* **Instrução vencida na calibração.** "O teste só pode começar com os três
  sensores aprovados" ficava na tela embaixo de "Calibração aprovada". A nota
  existe para explicar por que o botão está travado, então agora só aparece
  enquanto o desfecho é desconhecido: some ao aprovar **e** ao reprovar — no
  caso reprovado a linha de status já diz o que fazer, de forma acionável.
* **"Text" na tela de Serviço.** A linha da versão do LVGL passava `NULL` como
  ponteiro do rótulo em `calService.c`, então a legenda nunca era escrita e
  ficava com o texto padrão do LVGL: o painel de Identificação exibia
  literalmente "Text  9.5.0". Agora diz "LVGL". **Não entrou no `i18n`** — nome
  de produto não traduz, mesma convenção dos fatores técnicos ("O2 Gain", ver
  `calibration.h`), e por isso o rótulo é local e não estático: não precisa
  sobreviver à troca de idioma, ao contrário dos vizinhos `lb_rFw`/`lb_rUp`/
  `lb_rCal`. Conferido na captura em pt e es.
* 🔴 **Dois bytes NUL crus dentro de `lvglsimulator.cpp`** — e o estrago era de
  ferramenta, não de execução. Nas linhas 913 e 1610 o literal era `'<NUL>'`
  (byte 0x00 entre aspas) onde se queria `'\0'`. O GCC aceita, então **compilava
  e o navtest passava** — os dois casos afetados (`data invalida nao vai para o
  modelo` e `e o nome foi preenchido`) sempre estiveram verdes. O preço estava
  na busca: `grep` e `ripgrep` classificam como **binário** todo arquivo com
  NUL, e na varredura de diretório o `ripgrep` o pula **em silêncio**. Ou seja:
  procurar `MDCAP_NAVTEST` ou `qgetenv` no maior fonte do simulador devolvia
  "nenhum resultado" — resposta vazia com cara de resposta. Corrigido para
  `'\0'`; os 253 fontes do projeto foram varridos e **nenhum outro tem NUL**.

  > ⚠️ **Como detectar, porque o jeito óbvio mente.** Em bash, `$'\x00'` vira
  > string **vazia** — `grep -q $'\x00' arquivo` casa com tudo e "acha" NUL em
  > todo lugar. E `grep -qP '\x00'` (GNU grep 3.0) não acha nem quando existe.
  > As duas coisas me levaram à conclusão errada nesta sessão. O que vale é ler
  > os bytes: `[System.IO.File]::ReadAllBytes($p)` no PowerShell, ou
  > `file arquivo.c` — que agora diz `C source, Unicode text, UTF-8 text`.

  > ⚠️ **O commit vai parecer que reescreveu o arquivo inteiro, e está certo.**
  > Com `core.autocrlf=true`, o git também tratava o blob como binário e o
  > guardava com CRLF sem normalizar. Virando texto, ele passa a normalizar
  > CRLF→LF e o `git diff` acusa **2389 linhas** em vez de 2. É custo único da
  > transição binário→texto; a árvore de trabalho continua CRLF e o compilador
  > não vê diferença. Daqui em diante o arquivo passa a diferenciar linha a
  > linha, que é o ponto.

**Registrados e não corrigidos:**

* ✅ **Intervalo entre amostras: implementado em 14/08/2026.** O dropdown
  10/30/60 s vale de ponta a ponta — gravação, cabeçalho, tendência da tela,
  janela do gráfico e painel de Info. O intervalo é **congelado no início do
  exame**: mexer no dropdown durante a gravação vale para o próximo, não para o
  que está correndo. Verificado por uso a 30 s; ver "O QUE FOI IMPLEMENTADO" na
  seção 6-quinquies. **O exame completo só foi percorrido a dedo a 30 s**; a
  60 s foi verificada a janela do gráfico, não um exame inteiro.
* 🔴 **`averageIntervalMin` (1/5/10 min) é uma segunda configuração
  morta**, na mesma tela: gravada pelo dropdown e lida por ninguém — a janela
  está fixa em `examResultsBestWindow(5)` nos três pontos de chamada.
  **Pendência separada por decisão de 14/08/2026**, e deliberadamente: não deve
  ser consertada de carona na implementação do intervalo, porque são
  consumidores diferentes e misturá-las esconde qual mudança causou o quê.
* 🔴 **A legenda do ajuste de intervalo está errada por 2×**: diz que
  uma hora a 10 s ocupa 8 KB, e são 15,6 KB — 8 KB é meia hora. Conferido
  contra arquivo em disco. **A decisão de 14/08/2026 determina corrigir**; é
  pequena e independente do resto, mas não deve ficar para trás, porque é a
  informação em que o operador se apoia para escolher.
* 🟢 **O alarme fisiológico só é avaliado com paciente**, desde 14/08/2026.
  Antes disso um limite habilitado disparava em repouso, e durante a calibração
  — que lê ar ambiente. Guarda em `measuringPatient()`, `alarms.c`. Alarme
  técnico continua valendo sempre.
* 🟢 **As três frentes de configuração persistem desde 14/08/2026** — conforto
  (`settingsStore.c`), calibração (`calStore.c`) e limites de alarme
  (`alarmStore.c`), as três verificadas fechando e reabrindo o simulador, e as
  três com o bloco corrompido à mão para ver a recusa. Ver seção 6-sexies.
  **A planilha de ERU não bloqueava isto**: o que falta dela são os números
  validados clinicamente, que entram como valor de partida em `alarms.c` — o
  mecanismo de guardar o que o serviço clínico ajustou não depende deles.
* **A calibração persiste, mas ninguém a escreve ainda.** O `calStore.c` guarda
  os 12 fatores, a data e as referências do cilindro; hoje só as referências
  mudam pela interface. Quem preenche os fatores e chama `calFactorsMarkDone()`
  é o driver do MAG4, que depende do protocolo (FW06). Até lá o aparelho grava,
  restaura e diz "nunca calibrado" — corretamente.
* ✅ **As duas pastas de exames órfãs, resolvidas em 17/08/2026.**
  `QStandardPaths::AppLocalDataLocation` deriva a pasta do `applicationName`, e
  ninguém o definia — o Qt caía no **nome do arquivo `.exe`**. O binário de
  desenvolvimento é `QtLvgl.exe` e o pacote entregue é `MetabolixM1.exe`, então
  os dois gravavam em lugares diferentes.
  `main.cpp` agora fixa `setApplicationName("MetabolixM1")`, e a pasta é a mesma
  em qualquer build. Verificado copiando o exe com outro nome: continua gravando
  em `MetabolixM1`.
  > **Custou mais que duas pastas.** O LEIA-ME entregue nas versões 1.0.2 e
  > 1.0.3 apontava `%LOCALAPPDATA%\QtLvgl\...` para o CSV — uma pasta que na
  > máquina de quem recebeu o zip **nunca chegou a existir**. Quem procurou o
  > arquivo exportado não achou. Corrigido na 1.0.4, com o caminho verdadeiro e
  > o aviso de onde estão os exames da 1.0.2.
  > A pergunta veio do Thiago: "o CSV que a outra pessoa que tiver o zip vai
  > para onde". Eu tinha escrito o caminho de memória, do binário de
  > desenvolvimento.

### Tradução: a varredura foi concluída

Os 18 arquivos de `App/gui/`, mais `app.cpp` e `predicted.c`. Fora da biblioteca
LVGL não sobrou tela sem olhar. **Oito arquivos não tinham literal de texto
nenhum:** `calCalib`, `calPatients`, `calService`, `general`, `guiNav`,
`lucide`, `power`, `screenTemplate`.

O que entrou no `i18n` nesta sessão: os títulos e sensores da calibração, as
duas linhas de status dela, a barra de status, o painel de Info inteiro, as
legendas "kcal/dia", o formato de data, os avisos de cadastro incompleto, o
desligamento, o subtítulo do splash e a introdução da tela de licenças.

> **O padrão que se repetiu sete vezes: a string já existia.** `STR_CAL_PASSED`,
> `STR_CAL_FAILED`, `STR_PATIENT_TITLE`, `STR_CALIB_TITLE`, `STR_SENSOR_*`, o
> bloco inteiro do painel de Info, `STR_DOB_INVALID` e `STR_INCOMPLETE` estavam
> na tabela, traduzidos nos três idiomas, e o código usava literal ao lado.
> **Antes de escrever tradução neste projeto, procure na tabela** — na maioria
> das vezes o trabalho é ligar, não traduzir.

**O que aparece e NÃO é defeito**, para a próxima varredura não reabrir o mesmo
caminho: símbolos de parâmetro (VO2, VCO2, REE, FiO2, FeO2, FeCO2), unidades
(kcal/d, kcal, mL/min, L/min, irpm, min), o nome do produto ("Metabolix M1"), o
padrão de nome de arquivo `/exame-%06u.csv`, e os nomes das equações em
`predicted.c` (Harris-Benedict, Mifflin-St Jeor, Owen, Schofield, WHO/FAO/UNU).
Nome de equação publicada é eponímia: não traduz.

**Duas decisões, registradas na seção 4 e no próprio código:** os cabeçalhos do
CSV ficam em português fixo (o CSV é formato de arquivo, não tela), e o texto
das licenças fica na forma original (as próprias licenças exigem *reproduzir* o
aviso). As duas têm comentário no ponto onde a dúvida vai reaparecer —
`examStore.c` e `calLicenses.c` — porque documentação sozinha não protege quem
está com o arquivo aberto. A confirmação regulatória das licenças é o item 10
da lista da qualidade.

### O alvo ganhou projeto, e o repositório ganhou dois (21/08/2026)

O dia começou com "vou precisar mandar o código para tentarem gravar no dev kit
do U5" e terminou com um projeto que **compila, linka e tem botão de Build**.
Esta seção é o arco inteiro, porque ele tem partes que só fazem sentido juntas.

#### O kit é o STM32U5G9J-DK2, e ele serve

Conferido no *data brief* DB5075 e no BSP oficial da ST
(`STMicroelectronics/stm32u5g9j-dk2-bsp`), não de memória:

| | O produto espera | O kit tem | |
|---|---|---|---|
| Resolução | **800 × 480** | **800 × 480** (5", `RK050HR18`) | ✅ igual |
| Interface | RGB paralelo | RGB paralelo 24 bits | ✅ |
| Toque | `FT5xx6` | **`GT911`** | ⚠️ outro chip |
| RAM p/ 2 *framebuffers* | 1,5 MB | **3 MB internos** | ✅ cabe **dentro** |
| Núcleo | — | Cortex-**M33** | ⚠️ não é M7 |
| Memória externa | a decidir (5-bis) | **1 Gbit Octo-SPI soldada** | ✅ dá para prototipar |
| Gravador | — | STLINK-V3EC embarcado | ✅ sem sonda |

**A resolução bater exatamente é o que torna este kit adequado** — o `800`
aparece 34 vezes escrito à mão na aplicação. E os **3 MB internos eliminam o FMC
e a SDRAM externa** do H7, levando junto ordem de inicialização, temporização e
coerência de cache.

#### O projeto: `MDCAP_U5/`, e por que ele NÃO fica dentro do `MDCAP_FW`

`make` produz `.elf`, `.bin` e `.hex`; `make flash` grava pelo STLINK do kit.

| | Ocupado | Disponível | |
|---|---|---|---|
| Flash | **433 KB** | 4 MB | 11% |
| RAM | **2.078 KB** | 3.008 KB | 69% |

> Números de 21/08, do firmware sem NeoChrom e sem modo de demonstração. O de
> hoje está em 471 KB e 2.415 KB — ver a tabela no topo.

A RAM é quase toda de duas coisas conhecidas: dois *framebuffers* de 768 KB e o
pool do LVGL de 512 KB.

O binário é coerente — conferido, não suposto: *entry* em flash, primeira palavra
do `.bin` igual ao topo da RAM (`0x202F0000`, exatamente `ORIGIN+LENGTH` do
*linker script*) e a segunda igual ao `Reset_Handler`. **Desde 28/08/2026 isso
deixou de ser só argumento: o binário foi gravado e a placa ligou.**

> ⚠️ **O `MDCAP_U5` é IRMÃO do `MDCAP_FW`, não filho.** Nasceu como
> `MDCAP_FW/U5` e o Eclipse o mostrava como *subpasta* — **ele não lida com
> projeto aninhado dentro de outro**, então não havia como importá-lo, e o
> `.project` que eu tinha escrito não resolvia nada. Quem "arrumar" isso movendo
> de volta reintroduz o problema.

O projeto da raiz passou a se chamar **`MDCAP_FW_H743_LEGADO`**, com comentário
dizendo *não use* — **e isso não teve efeito no workspace que já existia.**
Conferido em 26/08/2026, na captura do operador: o Project Explorer continua
mostrando `MDCAP_FW`. O Eclipse fixa o nome **na importação** e guarda em
`.metadata/.plugins/org.eclipse.core.resources/.projects/`; mudar o `<name>` do
`.project` depois não renomeia nada, e ele **não avisa da divergência**. O nome
novo só vale para quem importar dali em diante; num workspace antigo, é *Rename*
na própria IDE.

> Mais um caso da mesma família das armadilhas 5-*: **eu escrevi no arquivo e
> considerei feito**, sem checar se a ferramenta lê aquele arquivo depois de já
> ter decidido. Foi o mesmo erro do `.project` aninhado — e de novo quem viu foi
> a captura de tela, não eu.

Por isso a regra de bolso **não é o nome**, é o log: **se aparecer `stm32h7xx`,
`cortex-m7` ou `STM32H743xx`, é o projeto errado.** Ela funciona mesmo com o
nome desatualizado.

**A aplicação não é copiada.** O `Makefile` a compila de
`../MDCAP_FW/Core/Application`, a mesma árvore que o simulador usa — duas cópias
divergiriam na primeira correção.

#### Aceleração: Chrom-ART ligado, NeoChrom a um passo

| Acelerador | Estado | |
|---|---|---|
| **Chrom-ART (DMA2D)** | ✅ **ligado** | 1.862 bytes de código no binário. O driver do LVGL só precisava saber qual header de HAL incluir — o padrão dele é `stm32h7xx_hal.h` **cravado**. |
| **NeoChrom VG (NemaGFX)** | ⬜ preparado | Falta a **biblioteca**, não o interruptor. |

**Medido**, não estimado: ligando `LV_USE_NEMA_GFX 1` sem a biblioteca falham
exatamente **8 arquivos, todos pelo mesmo include, e nenhum por código nosso**. O
`hgpu2d`, a chamada de init, as duas linhas de configuração e o gancho de `-l` já
estão escritos.

**Onde a NemaGFX NÃO está** — procurado em 21/08, para ninguém repetir: GitHub da
ST ❌, **X-CUBE-DISPLAY 3.0.0** ❌, **STM32CubeU5 1.9.0 completo** ❌. E nenhum dos
~40 exemplos do DK2 no próprio 1.9.0 usa GPU2D: no ecossistema da ST, quem fala
com o NeoChrom é o **TouchGFX**. Candidato restante: **X-CUBE-TOUCHGFX**.

> ⚠️ Os headers têm de ser **copiados** para
> `Core/Application/Library/lvgl/libs/nema_gfx/`, porque o LVGL os inclui por
> caminho **relativo**. `-I` não resolve. (Descoberto ligando o define e lendo o
> erro, depois de eu ter escrito `-I` no Makefile achando que bastava.)

> ✅ A HAL vendorizada é **idêntica** à do CubeU5 1.9.0, arquivo a arquivo, tirando
> fim de linha. Não há o que alinhar.

#### Duas armadilhas do DMA2D, conferidas — nenhuma daria erro de compilação

* **O clock.** O LVGL o liga com `#if defined(STM32U5)` e nosso build define
  `STM32U5G9xx`. Parecia que cairia no `#else`, que só emite `#warning` e **não
  liga clock nenhum** — registrador sem clock é falha de barramento. Conferido
  compilando: o próprio header da ST define `STM32U5`. Estava certo **por
  nomenclatura**, e agora está escrito em vez de depender de sorte.
* **A interrupção.** `lv_draw_dma2d_init()` chama `NVIC_EnableIRQ(DMA2D_IRQn)`
  **incondicionalmente**, mas só arma o `TCIE` se `LV_USE_DRAW_DMA2D_INTERRUPT`
  for 1 (padrão 0). No dia em que alguém ligar aquele define, sem tratador o
  vetor cairia no `Default_Handler` — um `while(1)`. Entrou um `DMA2D_IRQHandler`.

#### Codificação fixada em UTF-8 nos dois projetos

O Eclipse avisava "no explicit encoding set". Na maioria dos projetos isso é
ruído; **aqui não**: os textos têm acento e **os ícones são caracteres Unicode
dentro do fonte**. Salvar pelo editor com a codificação da máquina
(Windows-1252) corrompe **sem erro nenhum** — não quebra compilação, quebra a
tela. É o mesmo estrago que o `Set-Content` do PowerShell fez em 19/08, por outro
caminho.

`.settings/org.eclipse.core.resources.prefs` entrou nos **dois** projetos e saiu
do `.gitignore`: preferência que protege fonte tem de viajar com o repositório.
Vale para o `MDCAP_FW` também, legado ou não — **a aplicação compartilhada mora
dentro dele**.

#### O que já se sabe que não vai funcionar no kit

* **Alarme sonoro não soa** — o kit não tem buzzer. O visual funciona. Num teste
  de alarme isso parece defeito e não é.
* **Brilho não responde** — no produto é PWM por TIM15; no kit é o BSP.
* **Sem bateria e sem carga** — não há BQ24295 nem BQ27441.
* **Gases simulados** — o protocolo do MAG4 não chegou; a tela desenha curvas
  plausíveis **sem sensor nenhum ligado**.
* **Exames não persistem** — falta o `examBackend_t` para a Octo-SPI.

⚠️ Ver `Core/Src/board_shim.c` antes de qualquer teste: cada símbolo ali é uma
**dívida anotada**, não uma implementação.

#### Verificação

`make` em `MDCAP_U5` linka (444.964 de *text*); `check-arm-u5.sh` sem erros;
`check-arm.sh` do H7 sem erros; simulador **534/534** e **35/35** telas em pt, en
e es — as três mudanças na camada compartilhada (`perf_measure.h`, `lv_conf.h`,
`power.c`) foram verificadas contra ele.

### Terceira revisão: a tolerância a falha de toque era mentira (28/08/2026)

Revisão noturna, com alvo estreito: *"a correção da semeadura funciona mesmo?"*.
Ela confirmou que sim — e achou **três outras coisas**, uma delas capaz de
reproduzir exatamente o mesmo sintoma que acabáramos de corrigir.

#### 🔴 Falha de toque derrubava o firmware

`BSP_TS_GetState` faz `Ts_Drv->GetState(...)` **sem guarda de nulo**, e o
`Ts_Drv` só é atribuído se o GT911 responder no I²C (`stm32u5g9j_discovery_ts.c`:
`static TS_Drv_t * Ts_Drv = NULL;` e a atribuição só depois do `ReadID`).

O nosso `main.c` **tolerava** a falha do toque — acendia o LED verde e seguia,
com o comentário *"sem toque a tela ainda aparece, e ver a tela já é o primeiro
marco"*. **A tolerância era mentira:** o primeiro `lv_timer_handler()` chamaria o
*callback* do toque, desreferenciaria nulo e cairia em HardFault.

> Sintoma: **tela preta com o retroiluminador aceso** — idêntico ao defeito da
> semeadura, corrigido horas antes. E agora mais provável, porque o laço de
> espera que eu acrescentei chama `lv_timer_handler()` mais cedo e em sequência
> apertada.

Corrigido com uma bandeira `s_toqueOk` e três linhas no *callback*. Agora a
tolerância é real: sem toque, o aparelho mostra a tela e não responde ao dedo.

#### 🟠 O aparelho ligaria na tela errada

**`guiEnterRoot()` não navega.** Ele só zera a profundidade e anota qual é a
raiz. Todo o resto do código o usa **em par** com uma chamada de carregamento —
`guiEnterRoot(loadCalHomeScreen); loadCalHomeScreen();`. A minha semeadura usava
só a primeira metade, e o comentário afirmava que ela voltava para a tela
inicial.

O efeito: o aparelho ligaria direto na **monitoração** — para onde o
`examFlowEnterMonitoring` navegou — com o exame abortado, e o botão "Iniciar
gravação" recusaria com *"falha ao gravar"*. Uma linha.

#### 🟡 E uma razão escrita que era falsa

`sensorsInit()` **nunca era chamada** no firmware: só o simulador a chamava, e no
ELF o símbolo nem existia. Benigno hoje — o que ela zera já está zerado no
`.bss` —, mas é ela quem chama `be->init()`, e no dia do MAG4 é ali que a porta
serial seria aberta. Passou a ser chamada.

O comentário dos cinco tiques de aquecimento dizia que *"o `sensorsInit` já
declarou `ALARM_TECH_SENSOR_LINK`"*. A conclusão (os tiques são necessários)
continua valendo; a razão escrita, não.

#### O que a revisão confirmou

A correção do laço **está certa e está no binário**: `wd_splashPage` só volta a
`NULL` depois de `initDone`, que só vira verdadeiro depois das quinze `*Init()`
— incluindo a que cria o `calTimer`. E ela **refez a conta da piscina de
exames** (48.168 de 81.920), a mesma que eu tinha errado por 16 KB. Percorreu os
demais ramos da semeadura sem achar outro ponteiro nulo.

#### Duas ressalvas deixadas em aberto DE PROPÓSITO

* O teto de 15 s protege contra lentidão, **não** contra um `LV_ASSERT` dentro de
  uma das telas — nesse caso o laço trava dentro do `lv_timer_handler()` e a
  condição nunca é reavaliada.
* Se o teto estourar, não há rastro distinguível: o `g_bootStep` vai para 8 nos
  dois casos, e "lista vazia" ficaria indistinguível de "o `examStore` quebrou".

São melhorias reais. **Não foram feitas** porque mexer no marcador na véspera da
gravação troca um risco conhecido por um desconhecido — e amanhã é uma tentativa.
Ficam anotadas para depois que a tela acender.

> ⚠️ **O endereço do `g_bootStep` mudou** com a bandeira do toque: de
> `0x201C77A0` para `0x201C77A4`. Isso invalida qualquer instrução antiga, e é o
> tipo de detalhe que queima a manhã de quem está com a placa. **Cada binário tem
> o seu endereço, e eles estão no `LEIA.md` que vai junto.**
>
> **E mudou de novo na madrugada de 28/08**, com o `g_falta` entrando no `.bss`.
> Os dois valores acima são história; os que valem estão no `LEIA.md`. Isto já
> aconteceu duas vezes: **nunca copie endereço de mensagem antiga.**

### O TIM3 não era a causa, e a segunda revisão provou (27/08/2026, noite)

Uma segunda revisão independente — outro modelo, sessão nova, com o alvo estreito
*"o que MAIS pode deixar a tela apagada?"* — **derrubou o meu diagnóstico do
TIM3 e achou o defeito de verdade.** As duas coisas importam.

#### 🔴 O que eu afirmei, e por que estava errado

Eu escrevi, em três arquivos, que o `HAL_TIM_PWM_Stop` chama
`__HAL_TIM_DISABLE()` **incondicionalmente** e que por isso parar o buzzer
parava o contador e apagava a luz do painel.

**A chamada é incondicional. A macro não é.**

```c
#define __HAL_TIM_DISABLE(__HANDLE__)   do { if ((...->Instance->CCER & TIM_CCER_CCxE_MASK) == 0UL) {          if ((...->CCER & TIM_CCER_CCxNE_MASK) == 0UL) {            (...)->Instance->CR1 &= ~(TIM_CR1_CEN); } } } while(0)
```

Ela testa o `CCER` e só limpa o `CEN` se **todos** os canais estiverem
desligados — e o canal 4, que o BSP inicia para o retroiluminador, fica ligado. A
própria ST comenta isso ao lado da máscara.

> **Eu li a chamada e não li a macro.** Verifiquei o local da chamada e tratei o
> que ela chama como sabido. É a mesma forma dos outros erros do dia — conferir
> uma metade e dar a outra por consequência —, agora aplicada a uma linha de
> código em vez de a um documento.

#### 🔴 O defeito real, provado até o opcode

`main.c` chamava `demoSeedExams()` **antes** do primeiro `lv_timer_handler()`. E:

1. `main_app()` **não monta as telas**. Ele cria o *splash* e um timer; as quinze
   telas são construídas **uma por tique** desse timer — ou seja, só dentro do
   `lv_timer_handler()`, que ainda não rodou.
2. A semeadura chama `examFlowEnterMonitoring()`, que **navega** para o
   calorímetro, que faz `lv_timer_resume(calTimer)`.
3. `calTimer` só nasce em `calorimeterInit()`, chamada pelo *splash*. **Nulo.**
4. `LV_USE_ASSERT_NULL` é 1 e o `LV_ASSERT_HANDLER` deste projeto é `while(1);`.

No binário que estava para ser gravado:

```
0803eb9c <lv_timer_resume>:
  cbnz r0, +4          ; ponteiro nulo?
  b.n  803eb9e         ; salta para si mesmo -- LACO INFINITO
```

**Trava sem falta, sem log e sem piscar o LED.** O LTDC está ligado, o
retroiluminador aceso, e o *framebuffer* zerado nunca recebe um pixel: tela
**preta e iluminada**, indistinguível de "não arrancou". O `g_bootStep` teria
dito **7**.

E o argumento que fecha: no binário entregue, **o `beep()` nunca chega a ser
chamado** — ele só roda de dentro do `SplashTask`, que só roda do
`lv_timer_handler()`, que o firmware nunca alcança. A minha hipótese exigia um
caminho que o binário não percorre.

#### A correção

A semeadura passou a esperar o *splash* sumir — e ele só some quando as telas
estão todas construídas — com teto de 15 s. Estourando, segue sem semear: o
aparelho fica usável com a lista vazia, **melhor entregar menos do que não
entregar**.

O guarda do TIM3 **fica**, mas com o comentário corrigido e com o motivo certo:
não é correção de defeito, é precaução. Compartilhar o TIM3 entre buzzer e luz do
painel continua ruim — mudar período ou prescaler para gerar um tom mexeria no
PWM do retroiluminador — e o kit não tem buzzer, então não há nada a perder.

#### Por que isto passou por tudo, de novo

`main.c` e `demo_backends.c` são **código só do alvo**. O simulador tem a sua
própria inicialização e nunca executa essa ordem; as verificações do simulador não a
tocam. É a terceira vez no porte que o defeito mora exatamente na costura entre a
aplicação compartilhada e o arranque do aparelho — o lugar que nenhum dos dois
lados testa.

> **E o que isso diz sobre o método:** duas revisões independentes, dois defeitos
> fatais, **nenhum dos dois achado por mim**. Não é falta de ferramenta nem de
> cuidado: é que quem escreve o código não consegue ver o que assumiu ao
> escrevê-lo. Revisão independente antes de cada gravação deixou de ser
> recomendação e passou a ser parte do procedimento.

### ~~A tela apagada era o BUZZER desligando o retroiluminador~~ — REFUTADO (27/08/2026)

Achado por leitura, depois que o Ricardo estabeleceu o fato decisivo: **o firmware
de teste dele rodou, o nosso gravou até o fim e a tela ficou apagada.** Isso
eliminou a placa inteira — boot, jumpers, alimentação, gravação — e cercou o
defeito no nosso código.

#### O mecanismo

| | |
|---|---|
| No **kit**, o BSP da ST usa **TIM3, canal 4, pino PE6** para o **PWM do retroiluminador** (`LCD_TIMx`) |
| No **produto**, o mesmo **TIM3, canal 2** é o **buzzer** |
| E o `HAL_TIM_PWM_Stop` da HAL do U5 chama **`__HAL_TIM_DISABLE(htim)` incondicionalmente** — não verifica se há outro canal ativo |

A sequência no aparelho:

1. o LCD inicializa e o retroiluminador **acende**;
2. `main_app()` cria o *splash*;
3. primeiro tique do *splash* → `beep(true)`;
4. tique seguinte → `beep(false)` → `HAL_TIM_PWM_Stop(&htim3, CH2)` → **para o
   contador inteiro** → o canal 4 morre junto → **retroiluminador desliga**.

Em milissegundos. Ninguém chegou a ver a tela acender.

> **O firmware estava vivo o tempo todo, desenhando no escuro.** O `g_bootStep`
> teria dito **8** — "chegou ao laço principal" —, e é por isso que aquele
> marcador valia mais que qualquer hipótese minha: ele teria apontado para o
> painel em vez de para o arranque, que é onde eu estava procurando.

#### Por que passou por tudo

* **Não aparece em compilação nem em link** — são dois usos legítimos do mesmo
  periférico, em canais diferentes.
* **O simulador não vê**: `beep()` inteiro está sob `#ifndef QT_SIM`. As 547
  verificações não tocam em timer nenhum.
* **E o `board_shim.c` chamava o `htim3` de "dívida anotada"** — o comentário
  dizia *"o alarme não soa no kit"*, tratando o handle como inofensivo. Não era:
  mexer nele **apagava a tela**.

> A forma geral, e é a lição mais dura do porte: **"este periférico não existe
> aqui" e "este periférico é livre aqui" são afirmações diferentes**, e eu tratei
> a primeira como se fosse a segunda. O kit não tem buzzer — mas o TIM3 não está
> ocioso: está segurando a luz do painel. Um símbolo de dívida não é um símbolo
> inerte.

#### A correção, e por que o guarda é por PLACA

`beep()` não toca mais no TIM3 quando `MDCAP_BOARD_DK2` está definido. O kit não
tem buzzer, então não há o que emitir — não mexer é a resposta certa, não um
remendo.

⚠️ **O guarda é por placa, não por microcontrolador.** A placa do produto também
será STM32U5, e nela o TIM3 **é** o buzzer: guardar por `STM32U5G9xx` calaria o
alarme do produto. Quem criar o projeto da placa definitiva **não define**
`MDCAP_BOARD_DK2`. Está escrito nos três lugares — no `beep()`, no `Makefile` e
ao lado da declaração do `htim3`.

#### Os outros seis periféricos do shim, conferidos

Depois deste, varri o resto pela mesma pergunta — *o kit usa isto para outra
coisa?*

| | |
|---|---|
| `TIM15` | ✅ livre no kit |
| `hi2c1`, `hi2c4` | ✅ o toque do kit usa **I2C2** — instâncias diferentes |
| `huart4`, `huart7` | ✅ o `COM1` do BSP é UART4, mas a função de console está desligada; os handles ficam zerados e a HAL recusa cedo |
| `hrtc` | ✅ real, e é nosso |
| `hgpu2d` | ✅ nosso |

**TIM3 era o único que estava ligado e em uso pelos dois lados.**

### O UM3223 chegou, e desmentiu uma leitura (27/08/2026)

O manual da placa era, desde ontem, **o documento que ninguém tinha lido** — e a
seção anterior o registrava como o buraco conhecido. Quem o mandou foi o próprio
Ricardo, que está com o kit na mão. Ele fechou quatro pendências de uma vez.

#### 🔴 O LED que ele viu piscando não era o nosso

Perguntado se o LED vermelho piscava, o retorno foi *"led6 sim"*. Eu já tinha
marcado a resposta como ambígua e pedido confirmação; o manual resolve:

| LED | O que é | Nosso? |
|---|---|---|
| **`LD2`** | vermelho, no **`PD2`** | ✅ |
| **`LD3`** | verde, no **`PD4`** | ✅ |
| `LD6` | **energia do ST-LINK** | ❌ |
| `LD7` | **comunicação do ST-LINK** | ❌ pisca ao gravar |

**`LD6` é o LED de energia do ST-LINK.** A observação não dizia nada sobre o
firmware. Se eu tivesse aceitado, teria concluído "o firmware arrancou e chegou
ao `Error_Handler`" e ido investigar o LCD — a partir de um dado que não
existia.

> A forma, e ela já apareceu hoje: **a resposta certa para a pergunta errada.**
> "O LED vermelho pisca?" pressupõe que quem responde e quem pergunta olham o
> mesmo LED. Numa placa com seis, dois deles do gravador e um deles piscando
> justamente durante a gravação, essa premissa não se sustenta sozinha.

#### 🔴 E existe uma chave física que ninguém checou

`SW1` seleciona o BOOT0 (§7.8):

* **posição 0 `[2-1]`** — roda a flash interna, padrão de fábrica;
* **posição 1 `[1-3]`** — roda o **bootloader**, e o nosso código nunca executa.

Na posição 1 o sintoma é **exatamente** o que está acontecendo: grava certo, tela
apagada. Nem a demonstração da ST rodaria. Entrou na seção 0 do roteiro.

`JP3` é o header do `STLK_NRST`: aberto, o ST-LINK não consegue dar reset no
alvo — candidato ao "agora dá erro" que apareceu depois.

#### ✅ E a pergunta do PD0/PD1, aberta desde ontem, tem resposta — e era ruim

A revisão independente tinha marcado como suspeita e o UM3223 confirma:

```
PD0 = LCD_B4        PD1 = LCD_B5
```

**Bits 4 e 5 do canal azul do painel.** O `main.h` os chamava de "pinos livres do
kit" e o `board_shim.c` os configurava como saída para o `PRH_EN` e o `LTDC_EN`,
que são sinais do **produto**, não do kit.

Só não deu problema por **acidente de ordem**: o shim roda antes do
`BSP_LCD_InitEx`, que reconfigura os dois como função alternativa do LTDC. Quem
invertesse a ordem — coisa que ninguém suspeitaria ser perigosa — roubaria dois
bits de azul, e o sintoma seria **cor errada na tela inteira**, sem nenhuma pista
apontando para "habilitar a bomba de perfusão".

Corrigido: o shim não configura mais esses pinos. As escritas da aplicação
continuam existindo e caem no vazio, que é o que se quer de um sinal que **esta
placa não tem**.

> Quem levantou isso foi o **Ricardo**, perguntando se eu tinha "roteado os pinos
> certinho no CubeIDE ou pegado um demo e jogado a UI dentro". A resposta honesta
> é que não há `.ioc`: a pinagem vem do **BSP oficial da ST para o DK2**, o que é
> defensável — e os **dois únicos pinos que eu configurava por fora eram
> justamente os errados.** A desconfiança dele estava calibrada.

### A revisão independente achou o sexto caso, e ele era fatal (26/08/2026)

O operador perguntou se outro modelo garantiria o que eu não posso. **Não
garante** — a lacuna é de hardware, e nenhum modelo grava numa placa que não
está conectada. Mas ele mandou mesmo assim uma revisão **independente**
(Fable 5, sessão nova, sem memória do meu raciocínio), com o pedido explícito de
tratar os meus `.md` e comentários como **afirmações a conferir** e de procurar
o *sexto* caso do padrão "conferi metade e dei por completo".

**Achou.** E era o único que impediria a primeira gravação de funcionar.

#### 🔴 O HSE nunca era ligado — e o clock de pixel do LCD nasce dele

O `SystemClock_Config` configurava **só o MSI**. O `SystemInit` zera `HSEON` no
arranque, e ninguém mais o ligava. Só que quem gera o clock do painel é o
`MX_LTDC_ClockConfig` do BSP, que monta o PLL3 com
`PLL3Source = RCC_PLLSOURCE_HSE` — e é `__weak`, e **nós não o sobrepomos**.

Conferido por mim, não aceito de palavra: o binário linkou a `weak` do BSP
(`W MX_LTDC_ClockConfig` em `0x080059fe`). Com o HSE desligado, o
`RCCEx_PLL3_Config` espera `PLL3RDY` por 2 ms, estoura, `BSP_LCD_InitEx` devolve
`BSP_ERROR_PERIPH_FAILURE` e o arranque morre no `Error_Handler`.

**Como entrou:** copiei o `SystemClock_Config` do exemplo da ST, que usa HSE como
fonte de tudo. Ao trocar a fonte do SYSCLK para o MSI, saiu junto **a única linha
que ligava o HSE** — que o BSP consome para outra coisa. O SYSCLK a 160 MHz
continuava certo, e foi essa metade certa que escondeu a outra. **Exatamente o
padrão dos cinco anteriores.**

E o roteiro de gravação mandava olhar, no passo 1, "clock a 160 MHz e
`PWR_SMPS_SUPPLY`" — **os dois estavam certos**. A causa não estava na lista.

#### 🔴 E toda falha precoce era invisível

O `Error_Handler` acendia o `LED_RED` **sem que ele jamais tivesse sido
inicializado**: o pino ficava no modo de reset e o LED não acendia. Somado ao
achado acima, a primeira gravação falharia **sem nenhum sinal** — indistinguível
de placa defeituosa, que é justamente a ambiguidade que a seção 0.1 do roteiro
existe para evitar.

Agora os dois LEDs são inicializados antes de qualquer coisa que possa falhar, e
o `Error_Handler` **pisca** em vez de acender: LED fixo se confunde com pino
preso, piscar só o processador vivo faz.

#### Os exames semeados nasciam vazios

A semeadura rodava **antes** do primeiro `sensorsTick`. Naquele instante o
`sensorsInit` já declarara o enlace caído e o `mdcap.sensorData` estava zerado:
as 870 amostras iam gravadas com VO2 = 0 e VE = 0, **todas marcadas como
suspeitas**. A lista teria as duas linhas — *passando no roteiro* — e o resultado
e os gráficos abririam vazios. Quem avaliasse reportaria "exame corrompido".

O simulador não mostra isso porque os cenários anteriores da esteira já bombearam
os sensores. **É defeito de integração, e nenhum dos 547 casos o vê.**

#### A conta da piscina estava errada por 16 KB

Eu tinha escrito, com convicção, "104 de cabeçalho mais 720 amostras de 44 =
31.784, um KB abaixo de 32 KB". Faltava a metade que importa: na **versão 2 do
formato** as notas ficam numa **área fixa antes das amostras** —
`EXAM_NOTE_MAX` (256) × `sizeof(examNote_t)` (64) = **16.384 bytes**.

| | |
|---|---|
| Início real das amostras | 104 + 16.384 = **16.488** |
| Exame de 720 amostras | **48.168 bytes** |

Contra os 32 KB da primeira versão não havia 1 KB de folga: havia **15 KB de
estouro**, e o exame teria sido truncado em ~370 amostras. Os 48 KB que eu pus
por precaução salvaram **por acidente**, deixando 22 amostras de folga. Agora são
80 KB, com a conta escrita ao lado.

#### O rasgo que mandava procurar em cache

O `flush_cb` chamava `BSP_LCD_SetLayerAddress` com o `ReloadEnable` do BSP em 1
— o padrão — e o BSP, nesse estado, usa `HAL_LTDC_SetAddress`, que recarrega
**imediatamente**. Ou seja: fazia exatamente o recarregamento no meio da
varredura que o meu próprio comentário dizia evitar, e o `Reload(VBR)` seguinte
já não tinha o que recarregar.

Conferido no BSP, linha por linha. A correção precisa dos **três** passos por
quadro, porque `Reload(VBR)` re-arma o `ReloadEnable` em 1.

> Eu raciocinei sobre o que a API **deveria** fazer, e não sobre o que ela faz. O
> BSP foi tratado como caixa confiável para pinos e toque — corretamente — mas
> também para **semântica**, e aí ele mordeu duas vezes: este e o PLL3 do HSE.

#### Outras afirmações que não se sustentaram

* O número da errata do LSE/PC13 é **§2.2.1**, não §2.2.3.
* A lista de "periféricos que este firmware não usa" incluía o **I²C**, que **é
  usado** (o toque). As duas erratas de I²C são inócuas aqui — mas a conclusão
  certa vinha de premissa errada.
* `make DEMO=0` **sem `make clean` grava o binário anterior**: a flag só vive em
  `CFLAGS` e não é pré-requisito de nada.
* "As fontes são 4 bpp" descreve a fonte errada: o motor principal é o
  stb_truetype, que emite **A8**. Continua acelerado, mas a frase estava errada.

#### O que a revisão confirmou

Mapa de RAM, ausência de erratas no caminho gráfico, a ABI da NemaGFX, os vetores
do GPU2D, o contorno do RTC e a troca DMA2D→NeoChrom **sobreviveram**.

#### E o que ela também não pôde ver

O **UM3223 continua não lido** — agora por dois. É ele que diz para onde vão
PD0/PD1 nos conectores de expansão (o BSP os usa como **dados do LTDC**, e o
`main.h` os chama de "pinos livres"), e resolve uma contradição sobre a fiação do
console. E os *option bytes* que o roteiro manda conferir são dois; `nSWBOOT0`,
`nBOOT0` e `BOOT_LOCK` saem no mesmo comando e dão o mesmo sintoma de "gravou,
verificou, não roda".

> **A lição de forma.** Cinco erros meus hoje tiveram a mesma assinatura, e o
> sexto também: **verificar bem uma metade e dar a outra por consequência**. Não
> foi falta de ferramenta — foi falta de alguém sem investimento na minha
> conclusão. Revisão independente não é cerimônia; é o único instrumento que
> pega esse padrão, porque quem o comete não o enxerga por definição.

### A errata trouxe um defeito real e uma mina enterrada (26/08/2026)

Eu **não tinha visto** a errata — só o datasheet e o *data brief*. O operador
achou a **ES0595 rev 4** e mandou. Foi conferida item a item contra o que este
firmware realmente usa.

#### O caminho gráfico está limpo, e isso fecha uma dúvida

**Zero erratas** para `LTDC`, `GPU2D`, `DMA2D`, `GFXMMU`, `ICACHE` e `DCACHE`.
Isso também mata de vez a hipótese que eu tinha levantado sobre a `ICACHE` em
1 via ser errata: **não é** — é a configuração de caracterização da ST, como o
datasheet já indicava.

#### 🔴 Um defeito de verdade: a leitura do calendário do RTC

*"RTC calendar read may return transient incorrect value when BYPSHAD = 0"* — os
registradores de calendário podem ser copiados para os registradores sombra bem
no meio de uma transição, e a leitura sai errada por um ciclo do relógio do RTC.

O nosso RTC rodava com **`BYPSHAD = 0`**, exatamente a condição, e o
`Rtc.hpp::get_time()` lia **uma vez só**. O contorno da ST tem **duas metades**,
e ele é explícito que precisa das duas:

1. ligar o `BYPSHAD` — entrou no `board_shim.c` do U5;
2. **ler duas vezes e comparar** até duas leituras seguidas baterem — entrou no
   `Rtc.hpp`, com teto de três tentativas para um RTC parado não travar a tela
   dentro de um *getter*.

> **A probabilidade é baixa; o estrago não é.** Esse calendário carimba a data
> do **exame** e o relógio da barra de status. Uma hora errada num exame **não
> tem como ser detectada depois** — o número é plausível.

#### 🔴 E uma mina: o botão de usuário do kit fica no PC13

*"On LQFP packages, the LSE crystal oscillator clock frequency can be incorrect
when PC13 is toggling in input or output"* (§2.2.3). **Contorno: nenhum.** A
errata só manda evitar.

O kit é **LQFP144**. Nós usamos **LSE** como fonte do RTC. E o `BUTTON_USER_PIN`
do BSP é `GPIO_PIN_13` no `GPIOC` — **é o mesmo pino**.

Hoje estamos salvos por acidente feliz: nunca chamamos `BSP_PB_Init`, e o
`RTC_OUT` está desabilitado (`RTC_OUT1` também sai no PC13). Mas isso é
exatamente o tipo de coisa que a próxima pessoa desfaz sem saber — **usar o
botão para navegar é a primeira ideia de qualquer um num kit de
desenvolvimento**, e o sintoma seria **hora de exame errada**, que ninguém liga
ao botão.

Por isso o aviso ficou **dentro do `board_shim.c`, ao lado da inicialização do
LSE**, e não só aqui.

#### As outras, verificadas e descartadas com motivo

| | |
|---|---|
| *Full JTAG without NJTRST* | não se aplica — gravamos por **SWD** |
| *HardFault on wake-up from Stop in debug* | não se aplica — usamos **Standby**, não Stop |
| *Spurious MSI PLL unlock* | não se aplica — não usamos o MSI em **modo PLL** |
| *Too low MSI after Standby/Stop 3* | aplica-se de leve: 25 % por até 200 µs, só precisão |
| *Parasitic tamper com depurador* | precisa de queda para VBAT; na bancada, não ocorre |

O resto da folha é de periféricos que este firmware não usa: OCTOSPI, HSPI, ADC,
DSI, SPI, LPTIM, UCPD, FMC, VREFBUF e SAES.

#### A forma geral

Eu tinha lido **datasheet e data brief** e dado o levantamento por completo. A
errata é um terceiro documento, e é onde mora o que não está em nenhum dos dois
— **por definição**: ela lista o que o silício faz de diferente do que está
escrito. Ler os dois primeiros e parar é o mesmo erro de forma que procurar a
NemaGFX no fornecedor errado: **cobrir bem uma fonte não é cobrir o assunto.**

**Verificação:** simulador **547/547** e código 0 — o `Rtc.hpp` é compartilhado e
o simulador o compila; `MDCAP_U5` linka (470.396 de *text*).

### As folhas de dados confirmaram uma coisa e revelaram duas (26/08/2026)

Lidos o datasheet do MCU (**DS14102 rev 5**) e o *data brief* do kit
(**DB5075**), para revisar o que a primeira gravação precisa.

#### Confirmado — e isso vale por si

O *linker script* declara **3.008 KB contíguos**, e agora isso tem **duas fontes
independentes**: o §3.5.2 do datasheet (SRAM1 768 + SRAM2 64 + SRAM3 832 +
SRAM5 832 + SRAM6 512) e o *linker* do projeto oficial da LVGL para este mesmo
kit, que divide em duas regiões mas termina no **mesmo** `0x202F0000`. A SRAM4
(16 KB) fica de fora corretamente: é a memória do LPBAM, separada.

Também conferidos: **Range 1 vale para 110 < f ≤ 160 MHz** — a nossa
`SCALE1` a 160 MHz está certa — e o boot com `TZEN=0` e BOOT0 baixo cai em
`0x08000000`, o padrão da ST.

#### 🔴 Dois *option bytes* podem impedir o arranque, e ninguém tinha olhado

| | |
|---|---|
| **`TZEN=1`** | *"When the TrustZone security is enabled, all SRAMs are secure after reset"* (§3.5.2). O nosso firmware é **não-seguro**: não roda. Pode ter ficado assim se alguém gravou um exemplo de TrustZone na placa antes |
| **ECC da SRAM3 ligada** | A SRAM3 cai de **832 para 768 KB** — o datasheet dá *"3026-Kbyte RAM"* com ECC off contra *"2962-Kbyte"* com ECC on. O nosso mapa assume os 832, e o `.bss` de 2,3 MB **passa da SRAM3**: parte dos dados cairia num buraco inacessível |

Os dois se verificam em trinta segundos, **antes de gravar**:

```
STM32_Programmer_CLI -c port=SWD -ob displ
```

Sem essa checagem, qualquer um dos dois daria uma falha que pareceria defeito do
nosso código — e o tempo iria todo para o lugar errado.

#### E três coisas do kit que não são sobre firmware

* **A placa sai de fábrica com a demonstração da ST gravada** (DB5075 §2.3).
  Ligar e ver essa demonstração rodar **antes** de gravar é um teste de placa
  grátis — e é **porta de mão única**, porque o nosso `.elf` a apaga. Depois
  disso não há como distinguir "placa boa" de "firmware ruim" sem uma segunda
  placa.
* **São duas placas**: `MB1918` (principal) e `MB1860` (**filha, do LCD**).
  Filha solta = tela apagada, indistinguível de firmware que não arranca.
* **São dois conectores USB Type-C**, ST-LINK e *User*. No errado, o gravador
  nem aparece.

#### A dúvida da ICACHE em 1 via, respondida

Eu tinha anotado como "talvez errata". Não é: as tabelas de consumo da ST
(tabela 38 e seguintes) são medidas com *"ICACHE ON in 1-way, prefetch ON"* — é
a **configuração de caracterização** da ST, que é o que o CubeMX gera. O padrão
do silício é `ICACHE_2WAYS`, que é onde ficamos, e costuma ter melhor taxa de
acerto. **Escolha de desempenho, sem medida dos dois lados** — e medir depende do
kit. Nenhum dos dois projetos liga o *prefetch*.

### Um .elf que dá para gravar e avaliar (26/08/2026)

O pedido foi direto: *"quero gerar um `.elf` que grave, a tela apareça, dê para
tocar nela, ver todas as telas e rode algum dado aleatório igual fazemos no
simulador"*. Faltava a última parte, e ela não é detalhe.

#### Por que sem isso a gravação não valeria a viagem

O simulador fornece **cinco peças** que o U5 não tem — `examStore_sim`,
`settingsStore_sim`, `calStore_sim`, `alarmStore_sim` e o `sim_stubs` dos
sensores. No U5 **nenhum backend era registrado**. Todo acesso é guardado
(`if(be && be->...)`), então **não travava — degradava**, e o resultado era:

* lista de exames **vazia**, tela de resultado que **não abre**, gráficos **sem
  ponto** — três telas impossíveis de avaliar;
* **alarme técnico de enlace caído** em poucos segundos, porque não chega dado
  de sensor nenhum.

Tudo isso é comportamento **correto** diante da ausência. E inútil para julgar a
interface no painel.

#### O que entrou

`HM_BL/Core/Src/demo_backends.c`, inteiro dentro de `#if MDCAP_DEMO`, com
`make DEMO=0` para desligar:

| | |
|---|---|
| Sensores sintéticos | **A mesma conta do simulador**, byte a byte |
| Ajustes, calibração, alarmes | Persistência em RAM — sobrevive à navegação, some no reinício |
| Exames | Piscina em RAM: 4 × 48 KB (~3 h cada) |
| Semeadura | 2 exames no arranque: um contínuo de 2 h e um pontual de 25 min |

**A conta dos sensores é copiada de propósito.** Se a curva no painel não
parecer a do simulador, a diferença está no desenho ou no painel — não no dado.
Duas cenografias diferentes tirariam essa conclusão.

**A semeadura passa pelo `examFlow`**, o mesmo caminho do operador, e não
escrevendo no `examStore` por baixo. Semear por baixo mostraria uma tela que o
aparelho não produz.

#### Três coisas que quase passaram

* **A piscina estava a 1 KB de estourar.** O exame semeado tem 720 amostras de
  44 bytes = 31.680, mais 104 de cabeçalho, contra 32 KB. Uma nota de evento a
  mais e o exame seria recusado pela metade — e o sintoma seria **um gráfico que
  termina antes da hora**, que ninguém associaria a tamanho de buffer. Passou
  para 48 KB.
* **`examFlowEnterMonitoring()` NAVEGA.** Ele chama `loadCalorimeterScreen()` lá
  dentro. Sem corrigir, o aparelho ligaria **já dentro da monitoração**, com um
  exame recém-abortado, e quem ligasse pela primeira vez veria a tela errada sem
  nenhuma pista. Entrou um `guiEnterRoot(loadCalHomeScreen)` no fim — `Root` e
  não `Enter`, porque a semeadura empilhou navegação e o Voltar da tela inicial
  levaria de volta ao calorímetro.
* **Exportar CSV devolve `false`.** Não há pendrive nem porta USB A. Recusar faz
  a tela mostrar *"Falha ao exportar — verifique o pendrive"*, que é a mensagem
  certa. Fingir sucesso seria pior: o operador acharia que exportou.

#### E a página que faltava

`MDCAP_U5/PRIMEIRA-GRAVACAO.md`: o que olhar **em que ordem** (uma falha no passo
2 parece falha no passo 5), o que já se sabe que não funciona — buzzer, bateria,
brilho, gás, persistência, exportação —, e o que reportar. **A foto do último
passo que deu certo e a do passo seguinte** valem mais que qualquer descrição.

> A comparação com o projeto oficial da LVGL para o mesmo kit rendeu duas
> coisas: o nosso *linker script* está **certo** (a contiguidade dos 3.008 KB
> confirmada por fonte independente), e eles chamam
> `HAL_SYSCFG_DisableSRAMCached()`, que nós não chamamos. Ninguém liga a DCACHE2
> aqui, então não deve morder — mas é o **suspeito nº 1** se a imagem vier com
> lixo, e está escrito na página.

**Verificação:** linka com 470 KB de flash (11,5%) e 2.410 KB de RAM (80,1%);
símbolos do demo presentes no binário; tabela de vetores coerente. **Nada foi
gravado** — o kit não chegou.

### O NeoChrom ligou, e a biblioteca estava debaixo do nariz (26/08/2026)

Em 21/08 eu escrevi, em três documentos, que a NemaGFX **não estava disponível**:
procurei no GitHub da ST, no X-CUBE-DISPLAY 3.0.0 e no STM32CubeU5 1.9.0
completo, não achei, e concluí que faltava. **Estava dentro do próprio LVGL**, em
`libs/nema_gfx` — e está lá na tag `v9.5.0`, exatamente a versão que usamos.

A nossa cópia do LVGL é que tinha sido trazida **sem o diretório `libs/`**: só
`src/` e a raiz. Quem vendorizou provavelmente olhou para `libs/` e viu artefato
de build — são 1,2 MB de binário. Então o diretório não existia aqui, e a minha
busca, que foi toda no ecossistema da ST, nunca ia encontrá-lo.

> A forma geral: **procurei no lugar onde a peça deveria estar, não no lugar de
> onde ela veio.** O LVGL é quem consome a biblioteca e é quem a distribui. Vale
> a pena escrever isso porque o erro não foi de busca ruim — foi de **modelo
> errado de quem é o fornecedor**, e nenhuma busca melhor dentro do modelo
> errado teria resolvido.

Quem apontou o caminho foi o operador, com um material de fora. Está certo, e o
material também tinha erros — dizia que o arquivo se chamava
`cortex_m33_NemaPVG.a`, que é o nome do **diretório**, não do arquivo, e sugeria
clonar o `lv_port_stm32u5g9j-dk2` da LVGL, que **também não traz o `.a`**
(conferido: 169 entradas, nenhum `nema`; ele o recebe pelo submódulo `lvgl`).

#### O que entrou

Só o que serve ao M33 — as variantes M55 e M7 seriam megabytes inúteis:

| | |
|---|---|
| `libs/nema_gfx/lib/core/cortex_m33_NemaPVG/gcc/libnemagfx-float-abi-hard.a` | 298.818 bytes |
| `libs/nema_gfx/include/cortex_m33/` | 27 cabeçalhos, 184 KB |

**O sufixo do arquivo não é enfeite.** Conferido com `readelf`: os objetos são
`Cortex-M33`, `FPv5/FP-D16` e `VFP registers` — exatamente os nossos `-mcpu`,
`-mfpu` e `-mfloat-abi`. Linkar a variante de *float* por software daria erro de
ABI incompatível, que fala de ponto flutuante e não de biblioteca trocada.

#### Três alçapões, e nenhum aparecia na compilação

* **A interrupção.** A cola do LVGL espera o fim da lista de comandos por
  `HAL_GPU2D_CommandListCpltCallback`, que só é chamada de dentro de
  `HAL_GPU2D_IRQHandler`. Sem o tratador e sem o NVIC armado, os vetores 132 e
  133 apontam para o `Default_Handler` — um `while(1)` — e a tela **congela na
  primeira operação acelerada**, calada. É o mesmo alçapão do DMA2D, que já
  tinha custado um comentário. Entraram os dois tratadores e o `HAL_NVIC_*`.
* **`LIBS +=` antes de `LIBS =`.** O bloco do NeoChrom ficava acima da linha que
  define `LIBS`, e aquele `=` apagava o acréscimo. O build compilava tudo e
  morria em `undefined reference to nema_cl_submit` — que **parece biblioteca
  faltando** e era ordem de atribuição no Makefile. Virou variável própria.
* **O interruptor sem guarda de `QT_SIM`.** O `lv_conf.h` é compartilhado com o
  simulador, que desenha por software num PC. Sem o `#ifdef QT_SIM`, o simulador
  tentaria compilar a unidade do NeoChrom e linkar um `.a` de Cortex-M33.

#### Custo medido, não estimado

| | Chrom-ART | NeoChrom | |
|---|---|---|---|
| *text* | 445.436 | **466.876** | +21.440 (+4,8%) |
| `.bss` | 2.128.624 | **2.139.360** | +10.736 |

Os +10.736 de RAM **batem com o previsto**: a cola da ST reserva
`NEMAGFX_MEM_POOL_SIZE`, que sem vetorial é 10.240 bytes, mais o *ring buffer* e
o handle. Flash em 11,1%, RAM em 69,4%.

Conferido no binário: **96 símbolos `nema_`**, `GPU2D_IRQHandler` agora é código
real (`T`) e não mais alias fraco do `Default_Handler`, e **zero** símbolos
`lv_draw_dma2d` — a troca aconteceu de verdade, os dois não convivem.

#### Por que vale a pena aqui, e o que continua sem resposta

A unidade do DMA2D aceita **dois** tipos de tarefa (preencher e imagem); a do
NeoChrom aceita **nove**, entre elas **texto, borda e linha**. E esta interface
tem **139 rótulos, 100 bordas e 80 cantos arredondados** — o grosso do desenho
era exatamente o que o Chrom-ART deixava para o Cortex-M33. As fontes são 4 bpp,
que cai direto no caminho acelerado (`NEMA_A4`): nenhuma fonte precisou ser
regerada.

> 🔴 **Nada disto foi medido no alvo, porque nada foi gravado.** O ganho é
> estruturalmente provável e **pode ser invisível**: se o tempo de quadro já
> estiver folgado, acelerar não muda o que alguém percebe. Para comparar quando
> houver kit: `make LV_NEMA=0` e o `0` no `lv_conf.h` — são os dois lados.

**Vetorial continua desligado, e é outra decisão.** `LV_USE_NEMA_VG` cobra um
pool de `RESX*RESY+10K` — **385 KB** a 800×480 — para estêncil, e a RAM já está
em 69%. Armadilha para quem for ligar: o padrão de `LV_NEMA_GFX_MAX_RESY` é
**600**, não 480, então esquecer de fixá-lo desperdiça ~94 KB.

#### Uma obrigação nova, e ela é do mesmo tipo do item 11

A NemaGFX é **binário proprietário da Think Silicon** linkado no firmware. O
cabeçalho pede que o aviso acompanhe *"all copies or substantial portions"* — e
firmware gravado é cópia, exatamente como vale para MIT e BSD-3. Entrou como
quinto bloco da tela de Licenças, com dois casos de verificação.

> ⚠️ **O que fica em aberto:** o texto que reproduzimos é o dos **cabeçalhos**.
> O `.a` não vem acompanhado de arquivo de licença no repositório do LVGL, e
> redistribuir binário fechado dentro de equipamento médico é pergunta para a
> qualidade, não para mim. Mesma família do item 11 — obrigação de licença que
> não quebra build nenhum e por isso passa despercebida.

### A lista de exames dizia a mesma coisa sobre quatro dias e quarenta minutos (26/08/2026)

Item 10, fechado. O tipo do exame era gravado no cabeçalho desde 19/08 e **não
chegava à tela**: o `examHeader_t` tinha `examType`, o `examInfo_t` — o resumo
que a listagem lê — não. Faltava uma linha em `examStoreList`, e por causa dela
um exame contínuo de quatro dias e um pontual de quarenta minutos apareciam com
a mesma cara.

#### Eram DOIS defeitos, não um

O segundo só apareceu quando o primeiro foi olhado de perto: **a duração saía
sempre em minutos**. Um exame de quatro dias dizia `5760 min`. É um número
certo, e ninguém o lê — o operador teria de dividir de cabeça para saber o que
está olhando. Agora a unidade acompanha a escala:

| | |
|---|---|
| `45 s` | abaixo de um minuto |
| `40 min` | abaixo de uma hora |
| `3 h 20 min` | abaixo de um dia |
| `4 d 2 h` | o exame de quatro dias do item 10 |

Hora e dia exatos **não** imprimem o resto: `1 h`, e não `1 h 0 min`.

#### E um terceiro, que ninguém tinha reportado

Mexer no formato da linha revelou que **o nome do paciente já empurrava a
duração para fora**. Ele vai a 49 caracteres, a linha tem 740 px, e o botão
**corta o que passa da borda sem reticência nenhuma**. Quem tinha nome curto via
a linha inteira; quem tinha nome longo via uma linha que parecia terminar ali —
sem sinal de que faltava algo.

A linha passou a ter duas etiquetas: à esquerda o que varia (data, hora, nome),
com reticência; à direita o que é sempre curto e sempre importante (tipo, modo,
duração), ancorado na borda. **Nome comprido encurta a si mesmo, e não ao
resto.**

#### A geometria falhou por dois pixels, e foi bom

O caso "data/nome não invadem o bloco da direita" reprovou na primeira execução.
A conta parecia certa: 740 − 2×12 − 370 = 346 de folga para a esquerda. O que
faltava na conta era a **borda do botão** — 1 px de cada lado, e **2 px quando a
linha está selecionada**. Área útil variável, não fixa.

Descobrir isso custou duas compilações, porque a mensagem de falha não trazia
número nenhum. Agora traz — **só quando falha**, para o log continuar comparável
entre execuções quando passa:

```
FALHA data/nome nao invadem o bloco da direita [btn 24..763  main 37..382  meta 381..750]
```

E entrou um caso a mais, com a linha **selecionada**: é o estado em que a borda
engrossa. Sem ele, a geometria ficaria garantida só no mais folgado dos dois
estados — que é uma forma de [[teste-que-olha-o-modelo-nao-a-tela]] pelo avesso:
verificar o caso fácil e chamar de cobertura.

#### E a captura mostrava só "Pontual"

O roteiro abria a lista com o que houvesse gravado, e o que havia era só exame
pontual. **A única evidência que alguém revisa depois não mostrava a distinção
que o item 10 existe para dar.** O roteiro passou a gravar um contínuo de 2 h
antes de abrir a tela.

Isso, por sua vez, quebrou um caso — e o defeito era meu: gravei o exame setando
**o nome do paciente sem o nascimento**, e o arquivo de pacientes agrupa por
nome MAIS nascimento. A captura `23-buscar-paciente` saiu com "Leito 3 -
continuo" **repetido**, um com data e outro com `--`. O caso geométrico do toque
foi quem reprovou, não o de paciente.

> Duas coisas ficam daqui. **Preencher o modelo pela metade cria dado que parece
> certo** — e num arquivo de pacientes isso é um paciente fantasma. E **a
> verificação pegou pelo caminho torto**: quem acusou foi a geometria do toque,
> não um caso sobre pacientes. Guarda que pega defeito que não é dela é sorte,
> não cobertura.

#### Verificação

**545/545 e código 0.** Sete casos novos, e os sete foram vistos **falhando**
antes de valerem: três mutações simultâneas — o tipo sempre "Pontual", a duração
sempre em minutos, a borda não descontada — reprovaram **exatamente sete casos,
e só eles**. Os que não deviam cair não caíram: "a linha do pontual diz que é
pontual" continuou passando com o tipo travado em pontual, que é o correto.

> Armadilha de ambiente, custou três execuções: **o PowerShell não espera um
> programa GUI terminar**. `& .\QtLvgl.exe` volta na hora, e eu lia o
> `navtest.log` da execução ANTERIOR — coordenadas que não mudavam por mais que
> eu corrigisse o código. A cura é `Start-Process -Wait -NoNewWindow`. Junto
> vieram dois primos já conhecidos: `QtLvgl.exe` preso segurando o binário faz o
> `ld` falhar mudo, e sem o Qt no `PATH` o processo morre com `-1073741515`
> (`STATUS_DLL_NOT_FOUND`), que não diz nada sobre DLL.

### O gráfico afastado vazio tinha DUAS causas, não uma (21/08/2026)

Corrigida a primeira — calibração vencida marcando todas as amostras —, as fotos
voltaram com o mesmo sintoma: 1 h, 6 h, 24 h e "tudo" em branco, e os 10 min
mostrando a curva. Desta vez **sem alarme nenhum** na barra de status, o que
descartava a explicação anterior.

#### A segunda causa

Monitorando **sem gravar** não existe exame em disco: `viewExamId` é zero. E
`usingFile()` é verdadeiro sempre que se afasta a lente — então o afastamento
lia do arquivo de qualquer jeito, e o arquivo não existia. `viewTotal()` zero,
`n` zero, nenhum ponto desenhado.

Os 10 min continuavam certos porque aquele ramo espelha o buffer ao vivo e não
passa pelo arquivo. **Dado na tela, e a tela ao lado dizendo que não há dado.**

#### Mesmo sintoma, causas independentes

Isto importa mais que a correção em si:

| | Primeira causa | Segunda causa |
|---|---|---|
| Situação | gravando, calibração vencida | monitorando **sem** gravar |
| O que falha | todas as amostras são inválidas | não há amostra em disco |
| Sintoma | idêntico | idêntico |

Corrigir a primeira **não tocava** na segunda, e a verificação da primeira
passou verde com a segunda intacta — os casos usavam exame gravado, que é o
único caminho em que existe arquivo. Foi por isso que a correção pareceu
completa e não era.

> É a armadilha 3 numa forma nova: o caso não estava errado, e a correção não
> estava errada. O que estava errado era **concluir do sintoma para a causa** e
> parar no primeiro achado, em vez de perguntar se havia outro caminho para o
> mesmo pixel vazio.

#### A correção

`fillFromLive()`: quando não há exame em disco, a janela afastada se monta a
partir do buffer ao vivo, com a **mesma** agregação por grupo e o mesmo
alinhamento à direita de `fillFromFile()`. Os dez minutos de medida ocupam um
sexto de uma janela de uma hora, encostados no agora, e o resto fica vazio — que
é a verdade: a janela promete uma hora e só existem dez minutos.

As séries ao vivo já vêm na escala do gráfico, como `copySeries()` as copia,
então a média sai na mesma unidade sem conversão.

#### Verificação

Dez casos novos, e dois deles guardam o eixo, não só a existência do ponto:

* **`e ocupa so a fracao da janela que viveu`** — a curva de 1 h tem de mostrar
  MENOS pontos que a de 10 min. Se ocupasse a largura toda, o eixo estaria
  mentindo, que foi exatamente o defeito de 19/08. O caso guarda os dois lados.
* **`encostados na borda direita`** — o último ponto tem de ser o último índice.

**Conferido por mutação**: voltando a ler sempre do arquivo, falham três casos —
`uma hora sem arquivo ainda mostra o que existe`, `encostados na borda direita`
e `vinte e quatro horas tambem nao fica em branco`.

E o tour ganhou **`35-afastado-sem-arquivo`**. Dois defeitos seguidos moraram em
estados que nenhuma captura cobria; este é o segundo a virar tela.

Verificado: **534/534** e código 0; **35/35** telas em pt, en e es;
`check-arm.sh` sem erros.

### Dois defeitos que só aparecem juntos, vistos por foto (21/08/2026)

Reportados por uso, com duas fotos: o texto do alarme escrevendo por cima do
nome do paciente, e os gráficos de 1 h, 6 h, 24 h e "tudo" **sem curva nenhuma**.

Os dois exigem a **mesma combinação** para aparecer — calibração vencida **e**
exame gravando ao mesmo tempo — e é por isso que 33 telas de captura e 514
verificações passaram por cima deles. Nenhum aparece numa tela isolada.

#### 1. O alarme escrevia por cima do paciente

`lb_patient_data` começa em `x=12` e crescia com o texto; a faixa de alarme
começa em `x=200` e cresce para a direita. Com "Demo Ventilador - gravando" de um
lado e "Calibração vencida - recalibre antes do exame" do outro, os dois textos
ficaram sobrepostos e **nenhum dos dois se lia**.

O código já cedia espaço ao alarme — escondendo o relógio do centro, com o
comentário explicando por quê. **Só que o relógio não era quem estava no
caminho.**

A correção tem duas partes, e a segunda vale mesmo sem alarme algum:

* **Durante alarme, sobra só o essencial**: que *há* exame correndo (`gravando`).
  O nome sai porque o alarme é informação de segurança e o nome não é — a
  IEC 60601-1-8 pede o sinalizador visível independentemente do que o operador
  esteja olhando.
* **Largura fixa com reticências, sempre.** Sem isso, um nome de paciente longo
  atravessa o relógio do centro **mesmo sem alarme nenhum** — defeito latente que
  ninguém tinha visto porque os testes usavam nomes curtos.

#### 2. Os gráficos afastados ficavam em branco

Este é mais interessante, porque o código estava fazendo exatamente o que tinha
sido escrito para fazer.

Calibração vencida marca **todas** as amostras do exame como inválidas
(`EXAM_WHY_CALIB`). E `fillFromFile()` exclui as inválidas da média do grupo —
com boa razão, registrada em 19/08: uma aspiração dentro do grupo puxaria o
ponto. Quando o trecho inteiro é inválido, "excluir todas" vira **grupo sem
nenhuma amostra**, e o ponto não é desenhado.

Resultado: os 10 min mostravam a curva (leem o buffer ao vivo, que não filtra) e
todos os afastamentos mostravam tela vazia. **A mesma medida, duas telas
contando histórias diferentes.**

##### A correção não é "voltar a desenhar tudo"

O primeiro remendo que escrevi — desenhar a média das inválidas sempre que o
grupo não tivesse válidas — **derrubou um caso que já existia**:
`grupo sem amostra valida fica sem ponto`, escrito em 19/08 para o cenário de
**desconexão**. E o caso estava certo: desconexão não produz um VO2 ruim, produz
um VO2 que não quer dizer nada. Desenhá-lo seria afirmar o que não foi medido.

A distinção que faltava não é *inválida ou não* — é **por quê**:

| Motivo | A medida existe? | No gráfico |
|---|---|---|
| `CALIB` — calibração vencida | sim, a exatidão é que está em dúvida | **desenha** |
| `FIO2_HIGH` — FiO2 acima do limite | sim, idem | **desenha** |
| `NO_FLOW` — desconexão, aspiração | não há medida de que falar | buraco |
| `SENSOR` — sensor mudo ou em falha | idem | buraco |
| `IMPLAUSIBLE` — fora da faixa fisiológica | idem | buraco |
| desconhecido (`0`, exames antigos) | não dá para saber | buraco |

A faixa cinza continua marcando o trecho nos dois casos — o operador vê a forma
da curva **e** que aquilo não vale para cálculo. Perder a forma é pior: quem abre
o afastamento vai justamente olhar a forma.

> O `invalidWhy` gravado por amostra, criado em 19/08 para o CSV dizer *por que*
> um trecho não valia, acabou sendo o que permitiu esta distinção. Não foi para
> isso que ele existiu.

#### Verificação

Dez casos novos, e a **geometria é medida em pixel**: `fim do rótulo <= início da
faixa`. Defeito de posição não existe em variável nenhuma — verificar do lado da
tela é a armadilha 4, e aqui ela seria fácil de cair.

**Conferidos por mutação, um de cada vez:**

* largura do rótulo voltando a ignorar o alarme → falha **só**
  `o nome do paciente nao invade a faixa de alarme`;
* inválida nunca entrando na curva → falham **só** `e mesmo assim a curva aparece`
  e `em uma hora tambem aparece`.

E o tour ganhou **`34-alarme-gravando`**: alarme durante gravação, com nome de
paciente longo de propósito. Era o estado que nenhuma captura cobria — e é onde
os dois defeitos moravam.

Verificado: **524/524** e código 0; **34/34** telas em pt, en e es;
`check-arm.sh` sem erros.

### O pico de 138 ms era do simulador, não da interface (21/08/2026)

Ficava na lista como número sem dono: a barra de título mostrava
`render 3.0 ms (max 138.0 ms)`, ninguém sabia quando aquilo acontecia, e a
resposta que eu vinha dando — "provavelmente é a construção das telas no
arranque" — era palpite. Agora é medida, e o palpite estava errado.

#### Como foi achado

O máximo é acumulado desde o arranque e **nunca se reduz**, então o número não
dizia *quando*. Foi acrescentado um diagnóstico ligado por `MDCAP_PERF=1`, que
imprime no `stderr` **cada novo máximo** com o instante, o quadro e a tela:

```bash
MDCAP_PERF=1 MDCAP_SHOTS=/tmp/shots ./debug/QtLvgl.exe 2> perf.log
```

A suíte de captura serve bem para isso: percorre as 32 telas sempre na mesma
ordem e sai sozinha, então o resultado se repete entre rodadas — e repetiu, em
três rodadas seguidas, sempre nas telas do calorímetro.

#### A repartição, que é a resposta

Com a medida separada entre o que o LVGL desenha e o que custa **entregar o
quadro ao Qt**:

```
perf: novo maximo 71.0 ms (entrega 67.0 = copia 4.0 + escala 44.0 + pixmap 19.0, 1.98x)
```

| Parte | Custo | Existe no aparelho? |
|---|---|---|
| `QImage::scaled` (suavizado, 1,98×) | **44 ms** | **não** |
| `QPixmap::fromImage` + `setPixmap` | 19 ms | **não** |
| `memcpy` do framebuffer | 4 ms | não (lá o LTDC lê direto) |
| **Desenho do LVGL** | **~4 ms** | sim |

Ou seja: **94% do pico era o simulador se desenhando na tela do PC.** O aparelho
não redimensiona nada — o LTDC recebe o framebuffer 800×480 direto. Os 138 ms
que apareceram numa máquina com monitor maior (escala 2,25×) são o mesmo efeito,
maior porque a imagem de destino é maior.

> O comentário que estava no código dizia, sobre esse redimensionamento: *"O
> custo cabe: a 16 fps são 16 redimensionamentos por segundo"*. Era suposição
> escrita com cara de conclusão. O custo é **dez vezes** o do desenho.

#### O que mudou por causa disso

**1. A barra de título parou de chamar tudo de "render".** São dois campos
agora: `laço` (o `lv_timer_handler()` inteiro, com o máximo) e `entrega` (a
parte que não existe no aparelho). Custo de interface é a diferença entre os
dois — antes não dava para separar, e o número era lido como se fosse da
interface.

**2. As suítes automáticas pararam de redimensionar à toa.** O PNG da captura
sai de `m_screenBuffer`, que é o buffer **sem** escala, e o teste de navegação
não olha a tela: o redimensionamento ali era trabalho inteiramente jogado fora —
e era o mais caro do quadro. Pulando-o, o máximo da suíte caiu de **71 ms para
12 ms**. Não encurta o relógio da suíte (a espera de 1500 ms por tela é fixa),
mas tira trabalho inútil e, principalmente, tira o confundidor de quem for medir
ali.

**Na tela do operador nada mudou**: em uso interativo o redimensionamento
suavizado continua, porque é ele que deixa o texto de 16 px legível a 1080p.

#### O que isto NÃO diz

Não diz que a interface é rápida no aparelho. Diz que **este número nunca falou
do aparelho** — os ~4 ms de desenho são de um PC, com renderizador de software,
sem DMA2D e sem NeoChrom. A preocupação que estava registrada aqui ("o alarme
sonoro depende de o laço não travar") **não se sustenta neste número**; se ela
vale, vale por medida feita no alvo, que não existe.

#### Verificação

* **511/511** no teste de navegação, código 0.
* **32/32** telas em pt, en e es, código 0.
* `check-arm.sh` sem erros.
* As capturas foram comparadas **antes × depois**, ignorando a barra de status
  (que tem o relógio). Nove telas diferiram — e o controle mostra por quê:
  **rodando o mesmo binário duas vezes, quatorze diferem.** Toda tela que muda
  entre antes e depois já muda entre duas rodadas iguais; **nenhuma** muda só
  por causa da alteração. Sem esse controle, as nove diferenças pareceriam
  regressão.

### A fonte do aparelho é a Ubuntu, e a licença dela não está na tela (21/08/2026)

A tela de Licenças declara três coisas: LVGL 9.5.0 (MIT), stb_truetype
(Unlicense/MIT) e STM32Cube HAL/CMSIS (BSD-3). Falta a quarta — que é
justamente a que mais viaja dentro do binário: **a fonte**.

#### O que foi conferido, não suposto

* `Core/Application/Fonts/gl_system_font.c` carrega um **TTF inteiro** num vetor
  `System_Font[]` — 48.880 bytes, começando em `00 01 00 00`, que é cabeçalho de
  arquivo de fonte. Não é bitmap gerado: é o arquivo cru embutido.
* `Docs/Font/SystemFont_extraido.ttf` e `Docs/Font/Ubuntu-Regular.ttf` têm o
  **mesmo MD5** (`fa6a95facf00f0648e0404e6ea7e9526`). São o mesmo arquivo.
* A tabela `name` do próprio TTF diz, em texto:
  `Copyright 2011 Canonical Ltd. Licensed under the Ubuntu Font Licence 1.0`,
  `Ubuntu Regular`, `0.83;DAMA;Ubuntu-Regular`, e ainda
  `Ubuntu and Canonical are registered trademarks of Canonical Ltd.`
* `Core/Application/Fonts/Monitor_val.c` foi gerado com `--font
  Ubuntu-Regular.ttf` — a linha de comando está no cabeçalho do arquivo.
* `tt_font.c` aponta **todos** os tamanhos (`dsc_tt`, `dsc_tt_12` … `dsc_ubuntu_60`)
  para `default_font`, que o `tt_font_init()` inicializa a partir de
  `System_Font`. Ou seja: é essa fonte que desenha praticamente todo texto da
  interface.

#### O que a UFL 1.0 pede, e o que aqui falta

A UFL não é MIT. Ela exige que **a licença acompanhe a fonte em qualquer
redistribuição**, embutida ou não — e o aparelho redistribui a fonte inteira.

##### ⚠️ Correção: a fonte **não** é a Ubuntu original

Escrevi aqui, mais cedo no mesmo dia, que "a cópia é idêntica ao original, o MD5
prova". **Estava errado, e o erro foi de raciocínio, não de medida:** o que o MD5
comparou foram os *nossos dois arquivos* — `SystemFont_extraido.ttf` e
`Docs/Font/Ubuntu-Regular.ttf` — um contra o outro. Eles são iguais entre si e
não dizem nada sobre a Ubuntu de verdade. (O `tools/LEIA-ME.md` já avisava disso,
em nota, e eu não li antes de afirmar.)

Baixando a `ubuntu-font-family-0.83` oficial da Canonical e comparando de
verdade, com `fontTools`:

| | Embutida no firmware | Ubuntu Regular 0.83 oficial |
|---|---|---|
| Tamanho | 48.880 B | 353.824 B |
| Codepoints | 240 | 1.194 |
| Letras e dígitos comuns | **idênticos** (17 de 17 conferidos) | — |
| Latin Extended-A (51 codepoints) | **50 com desenho trocado** | acentuadas normais |
| Nome (família / completo / PostScript) | `Ubuntu` / `Ubuntu Regular` / `Ubuntu-Regular` | igual |

Ou seja: é a Ubuntu **recortada** (só o que a interface usa) e com **os ícones
desenhados por cima das letras acentuadas do Latin Extended-A** — é por isso que
`ICON_CLOCK` é `U+0105`, que na Ubuntu de verdade é o `ą`. O tipo em si não foi
redesenhado: A, a, M, m, 0-9 saem idênticos ao original.

##### O que isso muda na licença

A licença na tela **continua sendo exigida** — a cláusula 1 vale para o Font
Software modificado ou não, e essa parte está feita.

Mas entra a **cláusula 2, que antes eu disse que não entrava**. Esta é uma
*Modified Version*, e a UFL trata o nome em qualquer dos dois casos:

* **2(b)**, se for "Substantially Changed": tem de ser renomeada evitando o nome
  original inteiramente.
* **2(c)**, se não for: tem de manter o nome **e acrescentar** elemento que a
  distinga — a licença dá a forma `"Ubuntu derivative X"`.

Hoje a fonte embutida se identifica como `Ubuntu Regular`, sem qualquer
acréscimo — **nenhum dos dois casos é atendido**. Qual dos dois se aplica depende
de julgar se trocar 50 glifos por ícones deixa a fonte "facilmente identificável
como dissimilar"; o texto corrido fica igual, os acentuados não. **Nos dois
caminhos, porém, o nome tem de mudar** — só muda o quanto.

##### Por que não fiz a renomeação junto

Mexer no nome é regravar a tabela `name` do TTF e regerar `gl_system_font.c`, o
vetor de onde sai **todo** glifo da interface. É mecânico, mas **o nome novo é
decisão de produto** — passa a ser a identidade da fonte do aparelho — e a
escolha entre 2(b) e 2(c) é leitura jurídica, não de engenharia. Ficou como item
aberto, com as duas opções escritas.

#### Corrigido no mesmo dia

O texto veio do **arquivo oficial** — `assets.ubuntu.com/v1/81e5605d-ubuntu-font-licence-1.0.txt`,
que é o link "plain text" da própria página da Canonical — e não de memória, que
é exatamente o que não se faz com aviso legal. Entrou como quarto bloco em
`calLicenses.c`, na mesma forma dos outros, em inglês pelo motivo já registrado
na seção 4.

**Reproduzido verbatim, e isso foi conferido, não suposto.** Um verificador
desmonta os literais em C do arquivo, remonta o texto e compara com o arquivo
baixado:

```
oficial:  4672 bytes  md5 6a1cbdbb5594d3908a00d88378c328d7
na tela:  4672 bytes  md5 6a1cbdbb5594d3908a00d88378c328d7
IGUAL, caractere a caractere
```

O script fica em `tools/` e pode ser rodado de novo se alguém mexer no texto.

##### A cláusula pede que dê para LER, e isso é outra coisa

A cláusula 1 exige que cada cópia contenha o aviso e a licença, *"as long as
those fields can be easily viewed by the user"*. Que a string contenha o texto
prova que ele existe; **não** prova que alguém consegue lê-lo — é a armadilha 4
outra vez, olhar o modelo em vez da tela.

Por isso o tour ganhou uma tela: **`33-licencas-fim`** abre as Licenças e rola
até o fim, e a captura mostra o DISCLAIMER e a cláusula de rescisão da UFL
legíveis na tela do aparelho. Entrou no fim da lista, e não numerada no meio,
para não renomear os 32 PNGs anteriores.

##### Três casos novos, vistos falhar

`o aviso da fonte Ubuntu esta presente`, `o texto da UFL esta presente` e
`a condicao que obriga a incluir a licenca esta presente`. **Conferidos por
mutação**: com o bloco removido e o binário recompilado, o teste sai com código
1 e falham exatamente três — nem mais, nem menos.

##### Custo

`lv_label_set_text_static`, então o texto **não é copiado para o heap**: são
+4,7 KB de `.rodata` e nada de RAM. O monitor de heap na tela de licenças
continua em **69% do pool**, igual ao de antes.

### Auditoria de memória e ponteiros (19/08/2026)

Varredura de todos os alocadores e das operações de ponteiro da camada de
aplicação — 117 arquivos.

#### O que está limpo, e vale afirmar

* **Zero alocação dinâmica na aplicação.** Os únicos `malloc`/`free` do projeto
  estão no simulador, para os dois *framebuffers*, uma vez no arranque. Sem
  heap na aplicação não há fragmentação nem falha de alocação a tratar — o que
  para um equipamento que fica dias ligado é a propriedade mais valiosa da lista.
* **Nenhum `strcpy`, `strcat`, `gets` ou `vsprintf`.**
* **Os seis `strncpy` terminam.** Cada um ou vem depois de um `memset` da struct
  inteira, ou é seguido de `buf[len-1] = 0` explícito. Conferido site a site.
* **Nenhum vetor é indexado por campo lido de arquivo.** `testMode` e `gender`
  do cabeçalho aparecem só em comparação.
* **Ajuste persistido que indexa vetor é validado na carga** — `settingsStore`
  recusa o bloco quando `dateFormat`, `idiom` ou `hourFormat` saem da faixa do
  enum, e cai para os valores de fábrica.

#### Quatro achados, todos latentes

**1. `dateFormat[]` e o enum podiam divergir sem ninguém notar.** A validação
aceita qualquer valor `< __NUM_DATA_F__`, e a tabela em `app.cpp` tem três
entradas escritas à mão. Bastava alguém acrescentar um quarto formato ao enum
para o ajuste 3 ser aceito e lido **fora do vetor** — um `const char *` de lixo
entregue ao `strftime`. Virou `static_assert`.

**2. `TREND_POINTS` contra o `64` escrito à mão em `calCharts.c`.** O desenho das
barras percorre `TREND_POINTS` pontos sobre vetores de 64; concordavam por folga.
E o próprio documento **convida a aumentar** `TREND_POINTS` agora que a memória do
U5 sobra — passar de 64 faria a tela ler além do fim, calada. Os vetores passaram
a sair de `CAL_TREND_POINTS_MAX`, com `_Static_assert` casando os dois.

**3. O `2` do ícone do relógio era o comprimento dele em bytes, escrito à mão.**
`ICON_CLOCK` é `U+0105`, que em UTF-8 ocupa dois bytes — o número batia por
coincidência. Trocar por um ícone de outra faixa Unicode faria o `strftime`
começar no meio da sequência e escrever por cima: glifo quebrado na barra
superior, sem erro de compilação. Agora o deslocamento vem do retorno do
`snprintf`.

**4. `line[320]` do CSV ficou pequeno quando entraram as colunas `Nota` e
`Motivo`.** O pior caso somado dá 348 bytes. **Não era estouro** — o `snprintf` é
limitado e apenas trunca —, mas linha truncada no meio de um campo, sem o CRLF do
fim, desloca tudo o que vier depois na planilha de quem abrir, e some calada
porque ninguém lê o retorno. Passou para 512, com a aritmética no comentário.

> **As duas guardas novas foram conferidas por mutação**: com `TREND_POINTS` em
> 100 e com um quarto formato no enum, a compilação para com a mensagem escrita.
> Guarda que nunca reprovou não é guarda.

#### Sobre velocidade, o que é honesto dizer

O único ponto quente **medido** foi a leitura de exame longo, corrigida hoje
mesmo (3228 ms → 56 ms). O resto da aplicação não aloca e roda laços limitados —
sem perfilar, não há como apontar outro gargalo, e apontar sem medir seria
adivinhação.

> ⚠️ **Fica um número não explicado**: a barra de título do simulador mostra
> `render 3.0 ms (max 138.0 ms)`. Os 3 ms são o regime; o pico de 138 ms não foi
> investigado. Provavelmente é a construção das telas no arranque, mas
> **provavelmente não é medida** — e com o alarme sonoro dependendo de o laço não
> travar, esse pico merece ser localizado antes de ir para o alvo.

#### Uma armadilha de ferramenta, que me pegou aqui

Editar fonte com `Get-Content -Raw | Set-Content -Encoding utf8` no PowerShell
**re-codifica o arquivo**: os ícones viraram mojibake (`ą` → `Ã…`) e o `app.h`
apareceu com 136 linhas alteradas quando a intenção era não mudar nada. Foi
revertido por `git checkout` e refeito com ferramenta que preserva a codificação.

**Neste projeto isso é grave**, porque os ícones da interface são caracteres
Unicode dentro do fonte e os textos têm acento desde 17/08 — corrupção de
codificação não quebra a compilação, quebra a tela. `git diff --stat` denuncia:
mudança de codificação aparece como o arquivo inteiro reescrito.

Verificado: **511/511** e código 0; **32/32** telas; `check-arm.sh` sem erros; e
o ícone do relógio conferido na captura, que era o risco real da mudança 3.

### Ler um exame longo: 3,2 s viraram 56 ms (19/08/2026)

**Medido antes de mexer**, porque a estimativa não serve para decidir: varrer
3000 amostras custava **3228 ms** — ~1,08 ms por amostra. Um exame de quatro dias
tem 34.560, então **37 segundos** só para abrir a tela de resultado.

E era eu que tinha criado o problema: no dia anterior fiz o exame **contínuo
abrir com o exame inteiro selecionado**. A função travava exatamente o caso para
o qual foi feita.

Pior em `examResultsBestWindow`, que é **O(n × janela)**: com 34.560 amostras e
janela de 30, um milhão de leituras — **dezoito minutos**. O comentário dela
dizia "no PC é instantâneo", e valia: foi escrito quando um exame tinha 360
amostras.

**A causa era uma abertura de arquivo por amostra** — duas, na verdade, porque
`examStoreReadSample` lê o cabeçalho junto para saber a versão do formato.

**Um cache de um bloco de 64 amostras** em `sampleAt`, que é o **único**
acessador, conserta os dois caminhos de uma vez. Funciona porque todos os
varredores andam para a frente: a busca da melhor janela avança de uma amostra
por vez sobre janelas que se sobrepõem quase inteiras, então a taxa de acerto é
altíssima.

| | Antes | Depois |
|---|---|---|
| Varrer 3000 amostras | 3228 ms | **56 ms** |
| Extrapolado para 4 dias (34.560) | ~37 s | **~0,65 s** |

### O caso instável que isso desencaixou

A mudança de tempo fez aparecer um caso que falhava **uma vez a cada duas**:
"alarme surgido com a tela aberta atualiza o cartão". Ele fazia
`alarmsSetCondition(SENSOR_FAIL, true)` — e `SENSOR_FAIL` é **derivado**:
`sensors.c` o reescreve a cada quadro lido. O laço de espera chama
`lv_timer_handler()`, que roda a tarefa dos sensores, que apagava a condição
posta à mão. Se o cartão se redesenhasse antes disso, passava; senão, falhava.

Passou a **silenciar os sensores**, que produz a causa de verdade: sem quadros o
enlace cai, o alarme sobe pelo caminho que o aparelho percorre, e fica em pé
enquanto a causa durar. É o mesmo caminho da captura "não pronto".

> **É a mesma lição da calibração vencida**, que virou condição derivada horas
> antes e obrigou os casos dela a produzirem a causa. Teste que fabrica o efeito
> em vez de criar a causa mede a si mesmo — e, quando o efeito passa a ter dono,
> ele quebra ou, pior, fica instável.
>
> Conferido com **quatro rodadas seguidas**, todas verdes. Uma rodada não
> distingue "consertado" de "deu sorte".

Verificado: **511/511** e código 0; **32/32** telas em pt, en e es;
`check-arm.sh` sem erros.

### A escala da janela estava errada, e quem viu foi o uso (19/08/2026)

Reportado com foto: **"tinha 20 min de teste e já estava na metade, então
provavelmente a escala está errada"**. Estava.

O grupo de amostras por ponto saía do número de amostras **existentes** e não da
largura da **janela**:

```c
uint32_t grupo = (n + pts - 1u) / pts;      /* errado */
uint32_t grupo = (span + pts - 1u) / pts;   /* certo  */
```

A consequência: um exame mais curto que a janela era **esticado para ocupar a
largura inteira**. Vinte minutos de exame preenchiam a tela com o rótulo dizendo
"1 h", e o eixo do tempo deixava de valer o que prometia. Com a correção, o eixo
representa sempre a duração anunciada e o exame ocupa a fração dela que de fato
viveu.

> **Nenhum caso pegava, e vale saber por quê.** Os do afastamento conferiam a
> ciclagem dos níveis, a marcação dos grupos inválidos e o buraco onde não há
> dado válido — tudo verdadeiro com a escala errada. Faltava o único que
> distingue: **um exame curto numa janela larga ocupa a fração certa dela**.
> Conferir "a curva aparece" passa verde com ela esticada.
>
> O caso novo foi conferido por **mutação**: com o defeito devolvido ao código
> ele reprova, e só ele. Caso que passa dos dois jeitos não prova nada.

Verificado: **511/511** e código 0; **32/32** telas em pt, en e es;
`check-arm.sh` sem erros.

### O passo do mais/menos, e o simulador em 1080p (19/08/2026)

#### O `+`/`-` do resultado deixou de andar uma amostra

Era **sempre uma**. Num exame de bancada, uma amostra são dez segundos e é o
ajuste fino que se quer. Numa internação de quatro dias são 34.560: o toque
movia um trigésimo-milésimo do exame, e atravessá-lo pediria trinta e quatro mil
toques. O botão existia e não levava a lugar nenhum.

O passo virou um **tempo redondo** escolhido pelo tamanho do exame — o menor da
lista (1 min, 5 min, 15 min, 1 h) que atravesse o exame em até ~200 toques.
Tempo redondo e não "1 % do exame" porque o operador raciocina em minutos: mover
"cinco minutos" é uma decisão, mover "347 amostras" não é.

**E o rótulo diz o passo:** "Início (5 min)". Sem isso, dois exames de durações
diferentes têm o mesmo par de botões andando quantidades diferentes e nada na
tela conta qual — o operador descobriria por tentativa, e num exame de dias a
tentativa custa oito toques até perceber que anda de hora em hora.

> **Uma versão foi escrita, testada e descartada, e vale registrar por quê.** O
> primeiro desenho limitava o passo a **um quarto da janela selecionada**, para
> um toque nunca colapsá-la. Parecia melhor e era pior: a janela muda a cada
> toque, então o passo mudava junto — **apertar menos depois do mais não voltava
> ao lugar**. Controle que não desfaz o próprio efeito é pior que controle
> grosseiro. O passo passou a sair do **exame**, que não muda enquanto se aperta,
> e quem impede o colapso virou um **piso de duas amostras** na janela.
>
> Quem reprovou aquela versão foi o caso "o menos e o mais se desfazem". Ele
> tinha sido escrito como verificação de rotina.

#### O simulador abre em 1080p

Para mostrar a interface numa tela grande — o congresso — sem redesenhar as 32
telas, que são posicionadas em pixels absolutos de 800×480.

**O que escala é a exibição, não o desenho.** O framebuffer, as capturas em PNG e
toda a geometria de toque continuam em 800×480; a ampliação acontece na hora de
mostrar. É por isso que as capturas seguem sendo "os pixels exatos que o LVGL
desenhou" — conferido: continuam saindo **800×480**.

* **2,25×** leva os 480 px do aparelho a 1080, dando 1800×1080.
* **Não amplia além do que a tela comporta.** Num monitor menor a janela ficaria
  maior que a área útil e o rodapé — onde ficam "Continuar", "Iniciar gravação" e
  o teclado — sairia por baixo, inalcançável. Cai para o maior fator que cabe.
* **`MDCAP_SCALE`** sobrescreve, para 1× no desenvolvimento ou 3× numa tela 4K.
* **Ctrl+F** alterna tela cheia. F1–F15 e PageUp/PageDown já são das telas do
  tour, então não sobrou tecla de função — e sem tela cheia a barra de título
  rouba altura justamente onde ela é escassa, num projetor.
* O toque **desfaz a ampliação** antes de chegar ao LVGL. Sem isso, um toque no
  canto direito chegaria como x=1800 — fora da tela, e toda a metade direita
  seria engolida.

Verificado: **509/509** e código 0; **32/32** telas em pt, en e es, **em 800×480**;
`check-arm.sh` sem erros.

### O tipo de exame virou escolha, e o canopy saiu do texto (19/08/2026)

Duas decisões do Thiago, uma fechando a pendência aberta em 18/08 e outra
abrindo trabalho novo.

**O modo espontâneo FICA — o que sai é o canopy.** A frase dizia "respiração
espontânea (canopy ou máscara)" nos três idiomas, prometendo um acessório que o
produto não terá. Agora diz **com máscara**. Isso resolve a pendência sem mexer
na máquina de estados nem no `testMode` do cabeçalho, que era o risco da outra
leitura possível.

**"Pontual" ou "Contínuo" passou a ser selecionável**, no cadastro, ao lado dos
demais dados do exame.

> **Seletor próprio e não uma terceira opção no de cima.** Modo e tipo são
> perguntas **ortogonais**: uma é por onde o paciente respira, a outra é por
> quanto tempo se mede. Juntá-las obrigaria a inventar combinações que não
> existem.

**Não é enfeite — a escolha faz três coisas:**

1. **Vai para o cabeçalho do exame**, ocupando os **dois bytes de preenchimento**
   que sempre existiram entre `noteCount` e `crc` (o `crc` precisa de alinhamento
   de 4). Eram zerados pelo `memset` do início e já entravam no CRC, então
   tamanho, layout e validação não mudam, e exame gravado antes lê 0 = pontual,
   que é a verdade sobre ele. **O formato não precisou mudar de número.**
2. **Muda o que a tela de resultado faz.** Pontual procura os melhores cinco
   minutos; contínuo abre com o exame inteiro. Num exame de quatro dias, cinco
   minutos não resumem nada — e a busca ainda varreria 34.560 amostras para
   chegar lá. O tipo vem do **cabeçalho** e não do ajuste corrente: quem abre um
   exame de ontem tem de ver o que ele era, não o que o aparelho está
   configurado para fazer agora.
3. **Sai no CSV**, ao lado do modo. Sem isso, um CSV de quatro dias e um de meia
   hora chegam idênticos a quem for analisar.

**A coluna esquerda do cadastro foi compactada** de 84 para 74 px de passo, para
o seletor caber como quinta linha sem sair da página. A página rola desde 18/08,
mas controle que nasce fora da tela não é encontrado por quem não sabe que ele
existe.

> **E um problema de toque que só a captura mostrou:** com 160 px de largura, o
> botão "Contínuo" terminava a **vinte pixels** do "Voltar". Os quatro se liam
> como uma fileira só, e a vinte pixels o dedo com luva erra de grupo — um toque
> em "Voltar" pensando em trocar o tipo perde o cadastro inteiro. Estreitados
> para 140, sobram 64 px e as duas fileiras voltam a ser duas coisas.

Verificado: **499/499** e código 0; **32/32** telas em pt, en e es;
`check-arm.sh` sem erros. Os casos cobram que a escolha **chegue ao arquivo** e
**mude o que a tela faz** — um seletor que só pintasse um botão passaria por
qualquer caso que olhasse apenas o modelo.

### Passo 5, feito: a janela de dias

A janela era sempre 60 amostras — dez minutos a 10 s. Numa internação de quatro
dias isso é **0,17 % do exame**: para ver a forma dos dias era preciso arrastar
cem vezes.

Cinco níveis de afastamento, num botão que **cicla e diz onde está**: 10 min,
1 h, 6 h, 24 h, e o exame inteiro. Um botão só e não mais/menos, porque são cinco
níveis e quase sempre se quer o próximo, não um ponto arbitrário da escala.

Os níveis são em **minutos e não em amostras**, porque é o que o operador pensa —
"quero ver as últimas seis horas", não "quero ver 2160 amostras" — e porque o
intervalo de amostragem é configurável, então um número de amostras significaria
durações diferentes conforme o ajuste.

**Cada ponto vira a média de um grupo, e média não é amostragem.** Pegar uma
amostra a cada N esconde justamente o que se quer ver ao afastar a lente: numa
janela de quatro dias cada ponto vale ~576 amostras, e uma desconexão de vinte
minutos cabe **inteira** entre duas amostras escolhidas — sumiria da tela
enquanto o CSV a registra.

Enquanto a janela cabe em 60 amostras, o grupo tem uma só e o ponto continua
sendo o **instante** — igual ao modo ao vivo e igual ao que o arquivo guarda. A
agregação só entra quando não há como um ponto ser uma amostra.

**As inválidas não entram na média do grupo, mas o grupo fica marcado.** A média
dos minutos bons está certa, e a faixa cinza continua dizendo que ali dentro
houve interrupção — as duas coisas são necessárias. E grupo **sem nenhuma**
amostra válida não desenha ponto: média de nada é zero, e um zero no gráfico de
VO2 é uma afirmação clínica falsa; buraco diz "aqui não há medida", que é a
verdade.

**O enquadramento inicial depende de o exame estar correndo.** Em gravação a
pergunta é "o que está acontecendo" — o detalhe de dez minutos. Num exame
encerrado a pergunta é "o que aconteceu" — a internação inteira. Abrir um exame
de quatro dias mostrando os últimos dez minutos dele, que são o momento em que o
aparelho foi desligado, não responde nada.

#### Dois defeitos que os casos acharam

**1. `calChartsSetSource(0)` abria em "tudo" e parava os gráficos.** Zero
significa "o exame em gravação", não "exame nenhum"; tratá-lo como encerrado
desligava o espelho do buffer ao vivo. Pegou nos casos antigos do espelho, que
falharam.

**2. Com a janela larga no agora, as marcas vinham do buffer ao vivo** enquanto a
curva vinha do arquivo — barras e faixas em cima de dado que não era aquele. A
condição que escolhe a fonte estava escrita **duas vezes**, e só uma delas
aprendeu sobre o afastamento. Virou uma função só, `usingFile()`.

> E uma incoerência que a captura expôs: a legenda do tile continuava dizendo
> "10 min" com o botão dizendo "tudo" — duas afirmações contraditórias sobre o
> mesmo eixo, na mesma tela. A legenda era calculada por fora, a partir de "60
> pontos vezes o intervalo", conta que deixou de valer. Os três rótulos saem da
> mesma função agora.

Verificado: **486/486** e código 0; **32/32** telas em pt, en e es, com a captura
`32-exame-inteiro`, onde se vê a lacuna da desconexão e os dois marcadores
sobrevivendo à agregação; `check-arm.sh` sem erros.

### Passo 4, feito: períodos inválidos saem da média

O defeito era de conta, não de tela: amostras com sinal comprometido eram
**contadas** e **somadas assim mesmo**. Num exame de bancada passava — o trecho
ruim era curto e o operador escolhia a janela olhando a curva. Numa internação de
dias não passa: uma aspiração de vinte minutos, uma desconexão para transporte,
um período de FiO2 alta entram no total de 24 h e o puxam. E esse total vira
prescrição.

**O bit ganhou motivo.** `EXAM_FLAG_SUSPECT` era um sinalizador sem causa
declarada; agora ele é **derivado** de `invalidWhy`, um campo de bits que diz o
porquê. Manter os dois independentes deixaria existir "suspeita sem motivo" e
"com motivo mas boa", e ninguém saberia qual acreditar.

| Motivo | O que é |
|---|---|
| `IMPLAUSIBLE` | valor fora da faixa fisiologicamente possível (já existia, sem nome) |
| `SENSOR` | sensor mudo ou em falha: não há medida, há o último valor |
| `FIO2_HIGH` | acima de 60 %, a transformação de Haldane amplifica o erro |
| `CALIB` | calibração vencida: a medida existe, a validade dela não |
| `NO_FLOW` | sem ventilação — é assim que aspiração, desconexão e transporte aparecem nos gases |

> **Só entrou o que o aparelho detecta sozinho.** Nebulização e mudança de
> decúbito não produzem assinatura própria nos gases; para essas o caminho é o
> marcador de evento com nota, que o operador insere. Inventar detecção que o
> hardware não sustenta poria no arquivo uma causa que ninguém mediu — pior que
> não ter.

O `FIO2_HIGH` fecha uma incoerência antiga: o aparelho **já desenhava** a linha
dos 60 % no gráfico de FiO2, chamando-a de limite de confiabilidade. O que
faltava era o arquivo concordar com ela.

**Dois motivos ao mesmo tempo somam, e não se escolhem.** Uma desconexão durante
FiO2 alta é as duas coisas, e guardar só uma esconderia a outra de quem for
auditar o exame. O CSV escreve `sem ventilacao + FiO2 alta`.

**O CSV mudou em duas frentes:** ganhou a coluna `Motivo` em cada linha, e o
resumo passou de "Amostras suspeitas na média" para **"Amostras descartadas da
média"** — porque agora elas de fato saem, e o rótulo antigo faria pensar que o
número acima ainda as contém. `samples` passou a ser as **válidas**, e
`samples + suspect` é que fecha a janela.

**Na tela, uma faixa neutra** cobre o trecho. Cinza e não vermelha nem âmbar: as
duas são cores de alarme pela IEC 60601-1-8, e trecho inválido não é alarme — é
um pedaço da curva que o cálculo ignorou. Desenhada **atrás** da curva
(`DRAW_MAIN_END`), porque por cima lavaria justamente o dado que se quer
inspecionar; e cobrindo o **trecho inteiro**, porque vinte marquinhas soltas não
somam a ideia de período.

> A faixa é a única coisa na tela que distingue **"o metabolismo caiu"** de
> **"o ar parou de passar"** — e as duas desenham o mesmo vale na curva. Por isso
> entrou a captura `31-trecho-invalido`: sem ela, o recurso só seria conferido
> por quem tivesse a paciência de desconectar o circuito na hora certa.

O caso central compara a média **com e sem** o trecho inválido. Conferir só o
contador de descartadas passaria verde com a soma ainda incluindo tudo — que era
exatamente o defeito.

Verificado: **471/471** e código 0; **31/31** telas em pt, en e es;
`check-arm.sh` sem erros.

### Passo 2, feito: a calibração passa a vencer

`ALARM_TECH_CALIB_EXPIRED` existia na tabela desde sempre, tinha texto nos três
idiomas, aparecia numa captura — e **ninguém o levantava**. Só o simulador o
acionava, nas telas de demonstração. Num exame de bancada era lacuna; no modo
contínuo é o problema central, porque a deriva do sensor ao longo de dias é
certa e ninguém seria avisado.

A condição virou **derivada**, avaliada a cada tick de alarme: compara o relógio
com `calFactorsLastEpoch()`. Fica em `alarms.c` e não num driver porque não há
evento algum a comunicar — a condição é "o relógio andou". O que depende de
alguém lembrar de avisar volta a não avisar.

> ⚠️ **`CAL_VALIDITY_H = 24 h` é número provisório.** Ele **não** saiu de
> especificação de sensor nenhuma — saiu da necessidade de o modo contínuo ter
> alguma validade em vez de nenhuma. O valor definitivo é a deriva declarada dos
> analisadores do MAG4, e a pergunta vai para a `ESPEC_INTERFACE_MAG4.md`, com o
> fornecedor. 24 h é a escolha conservadora enquanto não volta: cobre um turno
> com folga e obriga reverificação diária numa internação de quatro dias. Errar
> para menos custa uma recalibração a mais; errar para mais custa dados de
> validade desconhecida indo para o prontuário.

**Dois estados em que ela NÃO pode disparar**, e ambos têm caso próprio:

* **Nunca calibrado** não é "vencida". A frase afirma que houve calibração e que
  ela expirou; para quem nunca calibrou é falsa. Quem segura o exame nesse caso
  é o cartão da tela inicial, não este alarme — alarme com texto errado ensina a
  desconfiar do painel.
* **Sem relógio válido** não permite julgar idade. Sem a guarda, um RTC não
  acertado faria toda calibração parecer vencida por décadas, e o aparelho
  acusaria algo que não aconteceu.

> **Um caso antigo teve de mudar, e a mudança é o ponto.** "Alarme baixo tira o
> visto verde" **fabricava** a condição com `alarmsSetCondition(...)`. Virando
> derivada, a marcação manual é apagada no mesmo tick — o caso falhou. Ele passou
> a **produzir a causa**: carimbar uma calibração de 25 h atrás. É mais honesto,
> porque exercita o caminho que o aparelho percorre de verdade; o mesmo valeu
> para a captura `24-inicial-com-aviso`, que agora mostra um aviso que o próprio
> sistema levantou.

### E o relógio do exame passou a contar dias

Era sempre `mm:ss`, e `elapsedSec` conta meios-segundos: em quatro dias o rótulo
viraria **`5760:00`** — quatro dígitos onde cabiam dois, sem noção de hora nem de
dia. Agora cresce de formato: `mm:ss` até uma hora, `h:mm:ss` até um dia,
`4d 14:35` além disso.

Os casos cobram as **fronteiras** — um segundo antes e um segundo depois de cada
troca — porque erro de faixa mora exatamente ali, e um caso no meio de cada faixa
passaria verde com os limites trocados.

> Escrevê-los expôs algo do produto que vale saber: este rótulo é **o mesmo** em
> que a confirmação do marcador aparece, e ela tem prioridade por 2,5 s. As três
> primeiras leituras do caso liam a mensagem em vez do relógio. Era preparo de
> teste, não defeito — mas só se distingue um do outro reparando que as três
> primeiras falharam e as três últimas passaram.

Verificado: **456/456** e código 0; **30/30** telas em pt, en e es;
`check-arm.sh` sem erros.

### Passo 3, feito: arrastar o gráfico para ver o passado

Pedido do Thiago: poder arrastar o gráfico para voltar e ver pontos e marcações
anteriores.

**O histórico vem do arquivo do exame, não de um buffer maior.** O buffer da tela
guarda 60 pontos e não volta; o arquivo cobre a internação inteira. Ler de lá
resolve duas coisas de graça: os **marcadores** aparecem no passado porque o bit
`EXAM_FLAG_MARKER` está em cada amostra gravada — não foi preciso guardar nada
—, e a janela alcança os quatro dias em vez dos dez minutos.

Ao vivo (janela no agora, exame gravando) continua espelhando o buffer, e não
lendo o arquivo: a amostra mais recente só vai ao disco no tick seguinte, e ler
dali atrasaria a tela em até um intervalo inteiro.

> **Os quatro gráficos passaram para a vertical.** Eles eram trocados arrastando
> na horizontal, que é o mesmo gesto que agora anda no tempo — dois significados
> no mesmo eixo não convivem. A horizontal ficou com o tempo porque é onde o
> tempo está (o eixo X do gráfico); trocar de grandeza subiu para a vertical, e
> os pontinhos foram do rodapé para a lateral, acompanhando o gesto. Indicador
> apontando para o eixo errado ensina o gesto errado.

**A energia acumulada não arrasta**, de propósito: ela não é grandeza gravada por
amostra e sim o acumulado desde o início, e o tile dela já mostra a internação
inteira por decimação. Arrastar "para trás" num gráfico que já cobre tudo não
significaria nada.

**O botão de voltar ao agora diz onde se está** ("-14 min") e só existe quando há
passado sendo olhado. Botão que some quando não serve é melhor que botão apagado,
que ocupa o mesmo espaço e ainda pede para ser tocado.

**Vale também para exame já encerrado**, pela tela de resultado → "Tendências". O
gráfico do resultado mostra o exame inteiro reamostrado em 60 pontos: numa
internação de quatro dias cada ponto vale 576 amostras, então dá para ver a forma
e não o instante. Quem precisa do instante vai para as tendências e arrasta até
ele — e, com exame de dias, rever depois é o uso principal, não o acessório.

Duas coisas que a implementação exigiu e que valem registro:

* **Leitura em bloco** (`examStoreReadSamples`). `examStoreReadSample` abre o
  arquivo **uma vez por amostra** — tolerável para ler uma, ruinoso para encher
  60 pontos a cada quadro enquanto o dedo desliza. Agora o trecho sai numa
  leitura só.
* **A fonte das marcas virou função, não ponteiro.** O desenho da barra recebia
  o vetor na criação do gráfico; com a janela podendo estar no passado, a fonte
  muda com a tela aberta, e ponteiro amarrado na criação não acompanha.

Verificado: **444/444** e código 0; **30/30** telas em pt, en e es, com a captura
`30-grafico-no-passado`, que é a única em que o passado aparece. Os casos do
arrasto **comparam o que o gráfico está desenhando com o que o arquivo diz** —
conferir só o contador de deslocamento passaria verde com a curva parada.

## Modo contínuo: o alvo mudou (18/08/2026)

Decisão do Thiago, e ela reordena o projeto. O aparelho deixa de ser medidor
pontual de 40 minutos e passa a ficar **lendo até o paciente sair do leito —
3 a 4 dias ou mais**. Duas definições vieram junto:

* **Não haverá canopy.** Contínuo só existe em linha no ventilador.
* **O entregável é a tendência completa de todos os dias**, não a média de
  5 minutos em estado estacionário.
* **Um exame = um arquivo**, cobrindo a internação inteira.

> ✅ **Resolvido em 19/08/2026:** o modo espontâneo **fica**, com máscara. A
> frase deixou de citar canopy nos três idiomas.

### O levantamento do que quebra em 4 dias

| Frente | O que acontece |
|---|---|
| **Arquivo** | ✅ resolvido — ver abaixo |
| **Calibração** | ✅ mecanismo resolvido (passo 2); falta o **número** da validade, que é do fornecedor do sensor |
| **Tendência** | ✅ resolvido — arrasto (passo 3) e afastamento até o exame inteiro (passo 5) |
| **Resultado** | ✅ resolvido — passo em tempo redondo, escalado pelo exame |
| **Leitura** | parcial: `examStoreReadSamples` lê em bloco; quem varre amostra a amostra (melhor janela, exportação) ainda paga uma abertura por amostra |
| **Períodos inválidos** | ✅ resolvido (passo 4) para o que o aparelho detecta; o resto fica com o marcador do operador |
| **Alarme** | Limites fisiológicos por dias levantam fadiga de alarme, tratada na IEC 60601-1-8 |

**Uma coisa já escalava** e vale registrar: o gráfico de energia acumulada decima
e dobra o passo, cobrindo 4 dias sozinho com ~2,8 h por ponto. Foi desenhado
antes desta conversa e sobreviveu a ela — é o molde a generalizar para as demais
séries.

### Passo 1, feito: o arquivo sobrevive aos dias e à queda de energia

**O formato subiu para a versão 2.** O layout mudou de
`[cabeçalho][amostras][notas]` para `[cabeçalho][área de notas fixa][amostras]`.

Três problemas, uma mudança:

1. **A contagem de amostras só ia para o disco no fechamento.** Um exame
   interrompido ficava com `sampleCount = 0` e **ilegível**, com todas as
   amostras dentro dele. Em 40 minutos era azar; em 4 dias é o caso esperado.
   Agora o cabeçalho é reescrito a cada 60 amostras, e — o que de fato resolve —
   a contagem é **deduzida do tamanho do arquivo** na leitura, porque as
   amostras passaram a começar num deslocamento conhecido. Divisão inteira
   descarta o registro pela metade que a queda deixa para trás.
2. **As notas ficavam em RAM até o fim.** Numa internação, a falta de energia
   levava junto anotações escritas 90 horas antes. Com a área na frente do
   arquivo, cada nota vai para o disco no instante em que é escrita, e o
   cabeçalho é gravado logo atrás — nunca existe nota gravada que o cabeçalho
   negue. O buffer de RAM sumiu junto.
3. **O teto de 32 notas** acabaria no primeiro dia. Subiu para **256**, que são
   16 KB reservados por exame — 1 % dos 1,45 MB de quatro dias a 10 s.

> **Exames da versão 1 continuam sendo lidos**, e isso tem caso próprio: o teste
> **forja um arquivo v1 byte a byte**, porque nenhum código do projeto grava
> mais naquele layout e ler um v2 chamando de teste de compatibilidade não
> provaria nada. O caso que mais importa ali é o da **guarda**: no layout antigo
> o tamanho do arquivo inclui as notas, então deduzir a contagem dali daria 4
> onde há 3 — a recuperação vale só para a v2, e é isso que o caso cobra.
>
> O que **não** tem conserto é um arquivo v1 interrompido: naquele layout o
> início das notas depende da contagem que se perdeu. Fica dito em vez de
> tentado.

Verificado: **431/431** e código 0; **29/29** telas em pt, en e es;
`check-arm.sh` sem erros. Os casos novos leem o cabeçalho **do disco com a
gravação correndo**, que é o que o firmware seguinte encontraria depois de
faltar energia — conferir a contagem em RAM passaria verde com o defeito
inteiro no lugar.

### O teclado passou a deslizar (18/08/2026)

Pedido do Thiago, e ele **desfaz uma decisão minha de horas antes**. Quando a
rolagem do cadastro entrou, deixei-a instantânea com este argumento: o teclado
aparece de uma vez, e se a tela subisse em 200 ms o campo estaria fugindo do dedo
atrás de um teclado que já está lá. O argumento valia **dado que o teclado não
animava**. Animando os dois, ele se inverte — e a rolagem voltou a ser animada,
com a mesma duração.

O teclado ocupa metade da tela. Aparecendo de uma vez, metade da tela troca de
conteúdo sem dizer de onde aquilo veio, e o operador perde a referência do campo
que estava editando. Deslizando de baixo, o movimento diz a origem **e** diz que
é algo sobreposto, não uma tela nova.

`guiSlideIn`/`guiSlideOut` em `guiNav.c`, que já era o módulo das transições e já
tinha o fade de página. **180 ms**: abaixo de ~120 o movimento não chega a ser
lido como movimento, acima de ~250 quem já sabe o que vai digitar espera pela
tela. A rolagem usa a mesma constante — com tempos diferentes o campo e o teclado
chegam separados, e o olho segue o que se mexe por último, que seria o teclado e
não o campo que se quer ver.

Detalhes que não são óbvios:

* **Anima `translate_y`, não a posição.** O teclado está alinhado ao rodapé, e
  mexer em `y` brigaria com o alinhamento a cada *reflow*.
* **Entra por `ease_out`, sai por `ease_in`.** Entrada freando no fim lê como
  "chegou"; o contrário parece que a tela travou antes de completar.
* **Desliza só quando estava escondido.** Pular de Peso para Altura com o teclado
  já em cima o faria descer e subir a cada campo — o movimento deixaria de dizer
  "chegou algo" e viraria tique.
* **Ao esconder, o deslocamento volta a zero.** Sem isso a próxima abertura
  nasceria fora do lugar por um quadro, e o teste geométrico o encontraria
  deslocado.
* **Cancela o deslize em curso antes de começar outro**, senão duas animações
  sobre o mesmo estilo disputam a posição final.

O painel da nota **não** desliza — só o teclado dele. São papéis diferentes: o
painel é o que se lê, e texto que desliza para dentro se lê pior; o teclado é o
que ocupa metade da tela e precisa dizer de onde veio.

#### O que os casos novos precisaram aprender

Os casos de rolagem liam a posição no mesmo instante do toque — com animação,
isso mede o **começo** do movimento. Entrou `settleAnims()`, que bombeia o laço
até `lv_anim_count_running()` zerar. Espera com `sleep` de verdade, porque o
*tick* do simulador vem de `QElapsedTimer` e rajada de `lv_timer_handler()` não
faz o tempo andar.

> **E entraram seis casos para a animação em si.** Sem eles, animação é a
> primeira coisa que some numa limpeza e a última que alguém percebe. O que
> medem é o **estado intermediário** — logo após o foco o teclado está deslocado
> para baixo e ainda visível; ao fechar, continua na tela descendo antes de
> sumir. É o único estado que distingue "desliza" de "aparece de uma vez";
> conferir só o fim passaria verde com a animação removida.

A captura não precisou mudar: ela já espera 1500 ms por tela, e o deslize dura
180.

Verificado: **413/413** e código 0; **29/29** telas em pt, en e es;
`check-arm.sh` sem erros.

### Três acertos nos gráficos, reportados por foto do uso (18/08/2026)

#### 1. A barra do marcador estava no lugar errado na energia acumulada

Defeito introduzido no mesmo dia, e do pior tipo: **a barra aparecia, então
parecia funcionar** — só que num instante que a curva ao lado não viveu. Na foto,
as duas barras à direita e a curva parando no primeiro terço.

A série de energia **não rola** como as demais: ela acumula do índice 0 para a
frente e, ao encher, **decima** — fica com um ponto sim outro não e dobra o
passo, para continuar cobrindo o exame inteiro. Logo o ponto 20 da energia e o
ponto 20 da tendência são instantes diferentes, e reusar o mesmo vetor de marcas
nos dois põe a barra em qualquer lugar menos no certo.

A energia ganhou vetor próprio, que decima junto — e **por OU, não por cópia**:
o ponto descartado pode ser justamente o marcado, e uma marca que some na
decimação apagaria da tela um evento que o operador registrou. Vale aceitar o
erro de meio passo em vez de perder a marca.

A instalação das barras saiu de dentro do `buildBig()` e passou a ser feita por
gráfico, para cada um **declarar qual é o seu eixo** em vez de herdar o do
vizinho. Foi a herança silenciosa que criou o defeito.

> Nenhuma captura pegava isto: a tela 19 do roteiro abre a energia sem marcador
> nenhum. Entrou a captura `29-marcador-na-energia`, que grava e marca antes de
> abrir o tile — o único estado em que o defeito é visível.

#### 2. FiO2: o texto sobreposto, e um rótulo que mentia

Dois defeitos na mesma linha, e o segundo é mais grave que o que se via.

O visível: `60% - limite de confiabilidade` e a janela estavam ambos em `x`
fixo, e o primeiro é mais longo que o vão — os dois textos se cruzavam. A janela
passou a ficar **encostada à direita**, o que resolve sem depender de medir a
frase, que muda de tamanho em cada idioma.

O que apareceu ao olhar: aquele **`10 min` era literal escrito à mão**. O tile de
gases calcula o mesmo número desde 14/08 (pontos × passo do exame) e este ficou
para trás — com o intervalo em 30 s a janela é de 30 min e o rótulo continuaria
dizendo 10. **É a terceira ocorrência da mesma família** (já pegou "Melhores
5 min" e a legenda da tendência): número embutido em texto sobre cadência que
varia. Os dois rótulos agora saem da mesma conta, no mesmo lugar.

#### 3. Mover a janela no resultado não se via

O destaque existia — segunda série em cor de acento sobre a curva cinza — e não
bastava: com 32 amostras e janela de 30, um toque no `+` muda um trigésimo do
traço. Quem aperta não vê nada acontecer e conclui que o botão está morto, que é
o mesmo desfecho de um toque engolido em silêncio.

Duas **linhas verticais** nas bordas da janela. Elas saltam um passo inteiro do
gráfico a cada toque, num contraste que não depende de comparar dois tons de uma
curva fina, e dizem o que o destaque não dizia: **onde** a janela começa e
termina, mesmo quando ela cobre quase tudo.

> Em cor de acento e **não** verde, de propósito. Verde passou a significar
> "instante que o operador marcou"; estas linhas são "seleção que ele está
> ajustando agora". Duas coisas diferentes não podem dividir a mesma cor numa
> tela que também tem vermelho e âmbar reservados por norma.

Verificado: **407/407** e código 0; **29/29** telas em pt, en e es;
`check-arm.sh` sem erros. As três correções foram conferidas **na captura**, que
é o único instrumento que as enxerga — nenhuma delas quebra caso de teste algum.

### Cadastro: barra automática na data, e a tela sobe para o teclado (18/08/2026)

Reportado por uso, com foto: o operador digitou `07022000` e o campo mostrou
isso mesmo; e Peso e Altura ficavam **atrás do teclado**.

**A barra entra sozinha**, junto com o dígito que a sucede: `07` continua `07` e
vira `07/0` quando o terceiro dígito entra. **Sem barra solta no fim**, de
propósito — se `07` virasse `07/`, apagar entraria em círculo: o retrocesso tira
a barra, a máscara devolve, e o campo nunca mais anda para trás. Pelo mesmo
motivo, apagar de `07/02/2` chega a `07/02` num toque só, levando o separador
junto: parar em `07/02/` obrigaria a apertar apagar duas vezes para passar de um
caractere que o operador nunca digitou.

O cursor é reposto **contando dígitos e não caracteres**, para quem corrigir o
meio da data não ser jogado para o fim a cada tecla. A barra digitada à mão
continua valendo e não duplica.

**A tela sobe o quanto falta** quando o campo focado ficaria sob o teclado, e
volta ao fechar. Campo que já aparece inteiro não mexe a tela — rolar sempre
faria o nome, que está no alto e nunca foi coberto, saltar por nada.

> **Por que rolar, e não trocar Peso/Altura de lugar com o Modo de teste.** Foi
> a alternativa levantada junto com o pedido, e ela não fecha: **o teclado ocupa
> os 800 px de largura**, então nenhum campo escapa dele mudando de coluna — só
> mudando de altura. E não há altura que sirva para todos: a coluna esquerda tem
> quatro linhas (Nome 64, Nascimento 148, Peso/Altura 232, Sexo 316) e o teclado
> come de 208 para baixo. Mesmo levando Peso e Altura para o alto da coluna
> direita, **a data continuaria encostando no teclado** — a caixa dela vai de
> 172 a 216. Trocar as colunas ainda obrigaria a reconferir a largura de cada
> rótulo nos três idiomas, incluindo a explicação dos modos, que tem três
> linhas. A rolagem resolve os quatro campos e não mexe num layout já
> verificado.

Sem animação, e isso é decisão: o teclado aparece de uma vez, sem deslizar. Se a
tela subisse em 200 ms, nesses 200 ms o campo continuaria atrás de um teclado
que já está lá, e o operador veria o próprio campo fugindo do dedo.

Detalhes de implementação que não são óbvios: o teclado é filho da página, então
**rolaria junto com ela** e sairia da tela justamente quando está em uso —
`LV_OBJ_FLAG_FLOATING` o desliga da rolagem. E a faixa de rolagem precisou de um
espaçador ao pé da página, porque `pad_bottom` entra na área de conteúdo e
"Voltar"/"Continuar" estão alinhados ao **fundo** dela: desceriam 232 px junto.

#### O defeito que apareceu no caminho

**O teclado ficava aberto ao sair da tela e voltar.** Mesma família do painel da
nota, corrigido horas antes, e com a mesma consequência: enquanto ele estava lá,
**"Continuar", "Buscar paciente" e o seletor de sexo ficavam sob ele** e não
recebiam toque — a tela parecia travada. Quem achou foi a varredura de alvos de
toque, que acusou **12 comandos inalcançáveis em duas telas** depois que um caso
novo deixou o teclado aberto. `loadPatientSetupScreen()` passou a fechá-lo.

> Vale a pena reparar em como isso apareceu: não foi um caso escrito para
> procurar esse defeito. Foi um caso **mal terminado** — deixei o teclado aberto
> ao sair — e a varredura geométrica transformou o descuido em achado. É o
> argumento para ela existir.

Verificado: **407/407** e código 0; **28/28** telas em pt, en e es, com a captura
`28-cadastro-com-teclado` mostrando a tela levantada e a data já com as barras;
`check-arm.sh` sem erros.

### Marcador de evento: barra no gráfico e nota no CSV (18/08/2026)

Pedido do Thiago. O marcador existia como **um bit por amostra** e só aparecia
como um número no painel de Info e um "sim" numa coluna do CSV — para achar os
três instantes marcados num exame de uma hora era preciso rolar 360 linhas.

**Barra vertical verde** em cada ponto da tendência que caiu sobre um marcador,
nos dois gráficos pequenos da monitoração e nos quatro grandes.

> **Verde e não amarelo, e isto foi decisão, não gosto.** A IEC 60601-1-8
> reserva o amarelo para alarme de prioridade **média**, e esta interface já usa
> âmbar (`COL_WARN`) em aviso técnico. Uma barra amarela atravessando o gráfico
> seria lida como alarme por quem foi treinado na norma — e marcador não é
> alarme, é anotação do operador. O pedido original dizia "amarelo ou verde"; a
> escolha do verde foi apresentada com este motivo e confirmada.

Desenhada em `LV_EVENT_DRAW_POST_END`, translúcida a 60%, e **não** como uma
segunda série presa a um valor — o truque que esta tela usa para a linha dos 60%
de FiO2. Aquele resolve linha **horizontal**, que é função do eixo Y; uma barra
vertical é função do índice do ponto, e série nenhuma expressa isso.

A barra é posicionada por **diferença de `examFlowMarkerCount()`** entre dois
pontos da tendência, e não por uma marca que a tela levantasse sozinha: o
marcador entra no `examFlow`, cujo relógio de amostragem é outro *timer* — mesmo
período, fase própria. Comparar a contagem prende a barra à amostra realmente
marcada, sem acumular deslocamento ao longo de um exame de uma hora.

**Nota de texto** por marcador, até 59 caracteres, até 32 por exame. O painel
abre **depois** de o marcador já estar registrado: marcar e digitar são coisas
diferentes, e obrigar a digitar primeiro atrasaria justamente o que se quer
datar. Por isso o botão de sair diz "Sem nota" e não "Cancelar" — fechar sem
escrever não desfaz nada.

**O CSV ganhou duas coisas**, porque uma não substitui a outra: uma coluna
`Nota` em cada linha de amostra, e um bloco `EVENTOS MARCADOS` no topo, com
número, tempo em segundos, tempo em h:mm:ss e a nota. O bloco sai **mesmo sem
marcador nenhum**, dizendo isso — bloco ausente não distingue "ninguém marcou"
de "a versão que gravou não tinha esta lista".

```
EVENTOS MARCADOS
Numero;Tempo (s);Tempo (h:mm:ss);Nota
1;10;0:00:10;extubacao, paciente agitado
2;20;0:00:20;aspiracao
3;30;0:00:30;
```

**O formato NÃO mudou de número.** O bloco de notas fica depois das amostras e a
contagem ocupa o antigo `reserved` do cabeçalho, que `examStoreBegin` sempre
zerou com `memset` — exame gravado antes desta versão lê `noteCount = 0`, que é
a verdade sobre ele, e um leitor que não conheça o bloco para na contagem de
amostras e ignora o resto. A nota é presa à amostra **pelo tempo** e não pelo
índice: uma gravação que falha no meio (que este projeto já trata) desloca todos
os índices seguintes, e o `t_s` não.

#### Três defeitos que os casos novos acharam

**1. O texto de cada evento saía com a nota do evento SEGUINTE.** No laço do
CSV, `texto` apontava para dentro do registro lido, e o cursor avançava —
sobrescrevendo esse registro — **antes** do `snprintf`. O arquivo saiu com a
mesma nota repetida em dois eventos, e o último com o texto do penúltimo. Não é
visível em revisão de código rápida porque as duas linhas parecem independentes.
O que expôs foi um caso que compara o **texto**, não a contagem: `noteCount`
estava certo o tempo todo.

**2. `markerCount` nunca era zerado** — anterior a esta sessão. Só era
incrementado, e o painel de Info diz "Marcadores gravados" do exame **corrente**:
a partir do segundo exame da sessão ele somava os marcadores dos anteriores. O
caso "contador zera no exame novo" existia e **passava**, porque nenhum teste
gravava marcador em dois exames seguidos. Zerado agora em
`examFlowStartRecording()`.

**3. O painel da nota ficava aberto ao reentrar na tela.** O painel de Info já
fechava em `loadCalorimeterScreen()`, com caso próprio; o da nota nasceu sem
isso, e vem acompanhado de um teclado de 232 px. Sair e voltar deixava metade da
monitoração coberta por um pedido de texto que ninguém lembrava ter começado.

> **A varredura de toque não distingue "coberto por modal" de "coberto por
> defeito".** Ela sonda **um ponto**, no centro, para achar a camada da frente e
> varrer só ela. O painel da nota termina em y=228 e o teclado começa em 248 — a
> sonda cai na folga entre os dois, conclui que não há modal, varre a página
> inteira e acusa como inalcançável exatamente o que o modal cobre de propósito.
> A tela 27 passou a ser marcada como estado modal e é pulada; **mover a sonda
> seria pior**, porque faria a varredura mirar um sub-container nas outras telas
> e perder cobertura sem dizer nada. O que importa naquela tela — os controles do
> próprio painel serem alcançáveis — tem caso próprio.

Verificado: **396/396** e código 0; **27/27** telas em pt, en e es; duas capturas
novas (`26-marcador-no-grafico`, `27-nota-do-marcador`); `check-arm.sh` sem
erros. O painel começa em y=52 e a barra de alarme ocupa 0–40, então o anúncio
continua visível com o teclado aberto — conferido na captura e cobrado por caso.

### Acentuação: a tabela foi acentuada em 17/08/2026

A tabela do `i18n.c` nasceu sem acento nenhum, herança de quando a fonte
embarcada era duvidosa. **180 frases** passaram a ter acento — 97 em português,
83 em espanhol. A coluna inglesa saiu **byte a byte idêntica** ao commit
anterior, conferida por comparação literal a literal, não a olho —
`tools/i18n-coluna.py en HEAD~1`, que sai com código 1 se a coluna
mudou. Isso não é zelo: vazamento para a coluna vizinha não quebra
compilação, não derruba o navtest e não aparece na captura. A tela em inglês
continuaria bonita e errada.

**O acento é por idioma, não por arquivo.** Um `replace` na árvore erra três
vezes: `media` vira `média` em português e **continua** `media` em espanhol;
`tres` leva acento em português e não em espanhol; `dia` e `Energia` levam
acento em **espanhol** e não em português; `estacionário` leva em português e
`estacionario` não leva em espanhol. Por isso a troca foi feita coluna a coluna,
com um analisador que marca a que idioma cada literal pertence.

**As palavras cujo acento muda o sentido ficaram fora do mapa** e foram
resolvidas frase a frase: `e`/`é`, `esta`/`está`, `so`/`só`, `ha`/`há`,
`si`/`sí`. Um mapa de palavras não sabe qual é qual, e um mapa que "quase"
acerta escreve texto errado com aparência de revisado.

Espanhol pediu o que os outros dois não pedem: `ñ` (`Año`, `tamaño`, `Señal`,
`Español`), e o **ponto de interrogação invertido** — as duas perguntas da
interface abrem com `¿`. As duas, não uma: a primeira passada só pegou
`STR_HEARD_THREE` e deixou `STR_DELETE_ASK` pela metade.

> **O mapa por palavra só acerta o que está no mapa.** A primeira passada
> deixou onze palavras para trás — `Manutencao`, `estavel`, `instavel`,
> `referencia` em português; `Dia`, `Energia`, `limites`, `evalue` em espanhol.
> Nenhuma delas apareceu no navtest nem nas capturas: `Manutencao` sem cedilha
> ocupa a mesma largura, cabe no cartão e passa despercebido. O que as achou foi
> **listar o vocabulário de cada coluna** e ler a lista — as palavras ainda em
> ASCII puro ficam visíveis lado a lado. A ferramenta está versionada em
> `tools/i18n-vocab.py` — use `--ascii pt|en|es`, que já filtra
> só as palavras sem acento.

**Largura não mudou; altura, sim.** Na Ubuntu o avanço de `á` é o mesmo de `a`,
então nenhum rótulo ficou mais largo. O risco real era vertical: `Á`, `Í`, `Ó`
sobem acima da altura de caixa alta. Conferido nas 25 telas em pt e es —
`GASTO ENERGÉTICO`, `Límites de alarma`, `Calibración vencida` na barra
superior, nenhum acento cortado.

**Os 30 codepoints acentuados existem na fonte embarcada**, conferido lendo o
`cmap` do `SystemFont_extraido.ttf` — 240 codepoints, e `¿` e `¡` entre eles.
Isto vale a pena repetir antes de qualquer troca de tipografia: glifo ausente
não vira erro de compilação, vira caixa vazia na tela.
Virou ferramenta: `tools/font-cmap.py`, que aceita uma fonte
candidata e `--compara` para dizer o que ela **perde** em relação à atual.

> ⚠️ **`Docs/Font/Ubuntu-Regular.ttf` não é a Ubuntu original.** Os dois
> arquivos de `Docs/Font/` são **byte a byte idênticos** (mesmo MD5,
> 48.880 bytes): as duas cópias são o subconjunto **já com os ícones
> fundidos** em Latin Extended-A — 51 dos 128 codepoints daquela faixa estão
> ocupados por ícone, não por letra. Quem for comparar tipografias na reunião
> precisa saber disso: baixar a Ubuntu de verdade e comparar com este arquivo
> dá diferença, e a diferença **somos nós**, não a fonte. Descoberto em
> 17/08/2026, conferindo o `cmap` das duas.

> ⚠️ **Achado que não foi mexido, por ser do inglês.** Em
> `15-cadastro-incompleto` o `STR_MODE_HINT` inglês quebra deixando o ponto
> final sozinho na terceira linha (`...canopy or mask)` / `.`). É anterior a
> esta sessão e não tem relação com acento — o inglês não foi tocado. Some
> encurtando o texto em um caractere. Fica registrado porque o comentário do
> `STR_INCOMPLETE` já avisa: **conferir na tela em inglês, que é o mais longo.**

### Botões cortados, e a ferramenta que faltava

Rótulo cortado por tradução mais longa **não aparece em compilação nem no
navtest** — só olhando. Até esta sessão, cada um foi descoberto por acaso,
enquanto se conferia outra coisa.

`MDCAP_LANG=pt|en|es` passou a escolher o idioma na linha de comando, então
capturar as 23 telas em cada idioma virou um comando por idioma (ver seção 2).
Com isso na mão: **só a tela de serviço tinha botão cortado**, e em espanhol.
Ajustes, lista de exames, confirmação de apagar, limites de alarme, fatores de
calibração e busca de paciente passaram limpos.

Duas correções ali, e a segunda importa como princípio: o botão de licenças
usava `STR_LICENSES`, **a mesma string do título da tela**. Uma string não serve
a um título largo e a um botão de 196 px ao mesmo tempo, em todo idioma.
Separar em `STR_LIC_BTN` (curto, no botão) e `STR_LICENSES` (completo, no
título) é a correção; alargar o botão não era possível, porque o painel já
estava cheio.

### Quatro lições de método, que custaram retrabalho no mesmo dia

**1. Cheque a tabela antes de escrever tradução.** As 18 strings do painel de
Info já existiam, completas e melhor escritas que as que eu ia criar. Escrevi um
bloco duplicado inteiro antes de perceber.

**2. Não use `| head` numa varredura.** O segundo `"kcal/dia"`
(`calorimeter.c:772`) ficou de fora do relatório porque o `grep` foi truncado em
10 linhas e o resultado foi tratado como completo.

**3. Extraia os literais, não faça grep neles.** O que funcionou está em
`litsweep.py` (scratchpad, ou refaça em 40 linhas): varre o fonte ignorando
comentários e lista os literais. Resolve as duas falhas acima de uma vez —
comentário em português não entra, e não importa qual função exibe o texto.
Texto montado em buffer ou passado por helper escapa de qualquer busca pela
chamada.

**4. Quebra de linha manual na tradução é armadilha de layout.** O
`STR_INCOMPLETE` tinha `\n` fixo, medido no português. Em inglês virava quatro
linhas depois do wrap e a última saía cortada atrás dos botões — o aviso pela
metade, no idioma que ninguém revisa. O rótulo tem largura fixa e
`LV_LABEL_LONG_WRAP`: quem quebra é o LVGL. **Traduções de texto corrido não
levam `\n`, e as três versões devem ter tamanho parecido.**

> E o corolário dos itens 2 e 4: **confira em espanhol E em inglês.** Qual é o
> mais longo muda com a frase. No aviso de cadastro o inglês estourava; nos
> botões da tela de serviço o inglês cabia e o espanhol não.

### Contratos que não se veem no código

**A ordem das opções em `STR_GEN_DATEFMT_OPTS`** é contrato, não gosto. O índice
escolhido indexa `dateFormat[]` em `app.cpp` (`%d-%m-%Y`, `%Y-%m-%d`,
`%Y-%d-%m`, nessa ordem). Trocar a ordem em qualquer idioma faz o relógio exibir
a data errada, e acrescentar opção exige mexer nos dois lugares. Por isso a
reaplicação guarda e restaura o índice ao trocar de idioma.

### Os ajustes deixaram de morrer no reboot

Duas frentes fechadas no mesmo dia, na ordem em que uma puxou a outra.

**Primeiro o intervalo de amostra**, que tinha ajuste na tela e não chegava ao
gravador: 10, 30 ou 60 s eram escolhidos e o `examFlow.c` gravava a 10 s de
qualquer jeito. Corrigido, e o intervalo é **congelado no início da gravação** —
mudar o ajuste no meio de um exame não muda o exame em andamento. O gráfico
passou a andar no passo do exame e a legenda da janela virou conta
(`TREND_POINTS × passo`) em vez de "10 min" escrito à mão. Detalhe na seção
6-quinquies.

**Aí ficou evidente o problema maior**: o ajuste corrigido morria no reboot
junto com todo o resto. `settingsStore.c` resolveu isso para os cinco ajustes de
conforto — idioma, brilho, volume, intervalo e formato de data. Detalhe na
seção 6-sexies.

> **A investigação achou coisa pior que o alvo dela.** Fatores de calibração e o
> registro de que houve calibração também voltam de fábrica a cada boot, e isso
> é mais grave: brilho errado o operador vê, fator de calibração perdido ele não
> vê. Ficou **fora deste escopo por decisão**, e não por esquecimento — depende
> de responder antes se a calibração é regravável pelo operador ou só por
> serviço. Está no topo da seção 7 e na pergunta 2 da 6-sexies.

O que se aprendeu de método aqui cabe em uma linha: **compilar não prova
persistência**. A verificação que valeu foi mudar dois ajustes, **fechar o
processo**, reabrir e ver os dois de volta — e depois corromper um byte do
arquivo à mão para ver o bloco ser recusado e a tela voltar de fábrica.

### A calibração também parou de morrer no reboot

Fechada logo depois dos ajustes de conforto, e **não é o mesmo store com outro
nome**. Três diferenças de comportamento, todas do mesmo ponto: brilho errado o
operador vê na hora, fator de calibração errado ele não vê nunca.

**1. Fator fora da faixa é dado válido, não corrupção.** O `settingsStore`
recusa o bloco quando um campo sai das opções da interface. Aqui isso seria o
contrário de seguro: uma calibração **reprovada** é exatamente um conjunto de
fatores fora da faixa, e descartar isso na leitura apagaria o defeito que o
aparelho acabou de registrar. A validação só recusa o que não pode ser medida
nenhuma — NaN, infinito, magnitude absurda. A faixa fica com quem exibe.

**2. Recusar não pode ser silencioso.** Perder brilho custa um ajuste. Voltar
aos fatores de fábrica sem avisar faria o aparelho medir com valores que
ninguém conferiu. `calStoreLoad()` devolve o motivo, e "aparelho novo" e
"aparelho que tinha calibração e perdeu" — que caem no **mesmo estado** — viram
textos diferentes na tela de Serviço: "sem registro" contra "perdido -
recalibre", em âmbar.

**3. Grava no evento, não ao sair da tela.** O conforto grava na saída porque o
slider de brilho dispara a cada passo do arraste. Aqui cada evento é o registro
de um fato — calibrou, restaurou padrões, rodou a verificação pré-exame — e
gravar no instante é o que faz o registro sobreviver a uma queda de energia
logo depois da calibração. Restaurar padrões grava **antes** de redesenhar,
pelo mesmo motivo.

#### Um defeito achado de raspão, que a gravação teria multiplicado

`refreshCalibration()` carimbava a data do desfecho **a cada chamada**, e ela
também roda na troca de idioma e ao redesenhar a tela. O registro passava a
dizer "calibrado agora" sobre um resultado de meia hora antes. Já estava
errado; com persistência, cada redesenho viraria uma escrita em flash. Agora é
uma vez por corrida, com a trava zerada ao entrar na tela.

#### O que ficou de fora, e por quê

**A restauração de fábrica da tela de Serviço não apaga a calibração.** O aviso
dela fala em ajustes e limiares de alarme; quem confirma ali não está pedindo
para descalibrar o aparelho, e apagar junto destruiria, sem dizer, a única
coisa que só um técnico com cilindro de gás refaz. Quem quiser descalibrar tem
o botão próprio, na tela de fatores.

**Quem pode calibrar continua em aberto** — operador ou só serviço. A resposta
muda a **tela**, não este arquivo: o meio de gravação é o mesmo nos dois casos.

**Ninguém escreve os fatores ainda.** Quem os preenche e chama
`calFactorsMarkDone()` é o driver do MAG4, que depende do protocolo (FW06). Por
isso `lastEpoch` sai zero no arquivo gravado hoje, e a tela diz "nunca
calibrado" — que é verdade. `ALARM_TECH_CALIB_EXPIRED` existe em `alarms.h` e
continua sem ninguém para levantá-lo.

#### Verificado por uso

Referências do cilindro alteradas para 16,03% e 4,98%, tela fechada, **processo
encerrado**, reaberto: os dois valores voltaram, e o arquivo de 80 B decodifica
campo a campo (`MDCC`, versão 1, tamanho 80, `factorCount` 12). A calibração
pré-exame foi rodada e gravou no instante em que terminou — a tela de Serviço
mostrou "14/08 18:08 OK" antes e depois do reinício.

Depois **um byte corrompido à mão**, sem recalcular o CRC: bloco recusado, tela
de fatores de volta a 16,00 / 5,00 e a de Serviço em "perdido - recalibre".

navtest 323/323 código 0; 23/23 telas em pt, en e es; nenhum `calibration.bin`
criado pelos modos automáticos.

> **A string nova nasceu cortada e só apareceu olhando.** "registro perdido -
> recalibre" encostava no rótulo em espanhol, onde "Ultima calibracion" é um
> caractere mais longa que em português. Como ela só aparece com bloco
> recusado, **nenhum modo automático a renderiza** — foi preciso trocar o
> idioma pela interface, corromper o arquivo e reabrir. Encurtada para "perdido
> - recalibre", que o rótulo ao lado já contextualiza.

### O alarme fisiológico parou de disparar sem paciente

Achado por uma sessão paralela enquanto analisava outra coisa, e **conferido
aqui no código antes de agir**: `evaluate()` avaliava as regras fisiológicas
**sem nenhuma trava de estado de exame**. Comparava `mdcap.sensorData` contra os
limites a cada tick, com ou sem exame.

Em repouso, sem ninguém respirando no equipamento, um limite habilitado dispara
para sempre. Já era defeito antes; **a persistência dos limites o tornou
duradouro**, porque o interruptor passou a sobreviver ao reinício — o aparelho
onde o serviço clínico ligou o mínimo de VO2 passaria a arrancar alarmando.

A guarda é `measuringPatient()`: fisiológico só vale em **READY, RECORDING e
FINISHED**. Fora deles não há paciente — e **CALIBRATING é o caso mais claro**,
porque ali os analisadores leem ar ambiente ou gás de referência, e julgar isso
contra limite de paciente é a definição de alarme falso. Técnicos continuam
valendo sempre: sensor mudo é sensor mudo com ou sem exame.

Não há risco de calar alarme com dado ao vivo na tela: `examFlowEnterMonitoring()`
move o estado para READY ao abrir a tela de monitoração, então dado ao vivo e
estado IDLE não coexistem.

**Puxado e não empurrado.** Empurrar por um `alarmsSetPhysiologicalEnabled()` em
cada transição seria mais coerente com o resto do arquivo — e bastaria esquecer
uma das seis transições do `examFlow` para o aparelho ficar sem alarme
fisiológico sem que nada acusasse. Perguntar não se esquece.

#### O navtest pegou, e é assim que tinha de ser

O caso "valor abaixo do minimo dispara" **falhou na primeira compilação**: ele
ligava o limite e esperava o disparo sem pôr o aparelho em estado de medição.
Corrigido com um `examFlowEnterMonitoring()`, ele volta a testar o disparo em
vez de testar o silêncio.

Três casos novos, 323 → **326**, e cobrem os **dois sentidos**:

| Caso | Falha se |
|---|---|
| fora do exame o limite fisiológico não dispara | a guarda sumir |
| voltando a medir, o mesmo limite volta a disparar | a guarda calar demais |
| alarme técnico dispara mesmo fora do exame | alguém gatilhar os técnicos junto |

Conferido desfazendo a guarda e recompilando: **só o primeiro falha**, os
outros dois continuam verdes — que é exatamente o esperado, cada um guarda uma
direção.

> **Um caso adiante quebrou por minha causa, e a lição fica.** Eu tinha zerado
> `mdcap.sensorData.VO2` "para limpar" ao fim do bloco. O teste de estado
> estacionário, muito mais abaixo, enche a janela de variância com o que
> estiver ali — e o CV é desvio sobre **média**. Com média zero nunca chega a
> estável. Estado global no navtest é compartilhado entre blocos distantes;
> limpar sem olhar quem depende é tão arriscado quanto não limpar.

#### O simulador não vê este defeito

Liguei o mínimo de VO2, fui à tela inicial e **nenhum alarme apareceu**: o
`sim_stubs.cpp` sintetiza VO2 em torno de 250 mL/min o tempo todo, então o
simulador nunca fica em repouso de verdade.

Para provar por uso, foi preciso um limite que a **própria data simulada**
viole: RQ mínimo em 0,95, contra o RQ simulado de 0,85. Aí os dois sentidos
aparecem na tela — em repouso a barra mostra o relógio; entrando na monitoração,
"RQ baixo - avalie jejum ou vazamento" em âmbar.

Mais um item para a lista do que o simulador não vê, e um dos mais traiçoeiros:
ele não mascara um erro de cálculo, mascara uma **condição de repouso** que no
equipamento é o estado mais comum do dia.

### E os limites de alarme fecharam as três frentes

A última, e a que tinha a trava mais frágil: estava registrada como dependente
da planilha de ERU. **Não era.** O que falta da planilha são os números
validados clinicamente, que entram como valor de partida em `alarms.c`; guardar
o que o serviço clínico ajustou não depende deles. Quando a planilha chegar,
muda a tabela de sugestões e o `alarmStore.c` continua igual.

**Escopo:** as seis variáveis que a tela edita — FiO2, VO2, VCO2, REE, RQ e FR
— com os dois limiares e os dois interruptores de cada. As outras cinco
entradas de `Alarms[]` são sobra do capnógrafo, ninguém as edita e o motor não
vigia nenhuma delas; persistir valor que não muda seria gravar o padrão de
fábrica todo boot.

#### A diferença que define este store: a recusa alarma

Perder brilho custa um ajuste. Perder a calibração o técnico vê na tela de
Serviço. **Limite que voltou ao padrão de fábrica só apareceria no dia em que o
alarme deixasse de tocar** — e aí a informação chega tarde. Por isso o bloco
recusado levanta `ALARM_TECH_LIMITS_LOST`, prioridade **baixa**: o equipamento
continua medindo e continua alarmando, só que pelos números errados. Nada a
fazer em segundos, há o que conferir antes do próximo exame. É a mesma classe
da calibração vencida.

**Bloco ausente não alarma.** Aparelho novo com limites de fábrica é o estado
normal de fábrica, e alarme que nasce ligado ensina a ignorar alarme — a regra
que este projeto já aplica na tela de fatores. Só o bloco **recusado** alarma.

O aviso se desliga ao sair da tela de limites, incondicionalmente: quem abriu a
tela depois do aviso e saiu conferiu os limites, e manter o alarme depois disso
o transformaria em ruído permanente. Quem desliga é a tela e não o store —
o store só sabe que houve escrita, a tela sabe que o operador terminou.

#### Duas decisões de formato

**`var` vai gravado em cada entrada**, não implícito pela posição. `sensor_t` é
um enum que já mudou uma vez e vai mudar de novo quando as sobras do capnógrafo
saírem; posição implícita faria os limites de VO2 reaparecerem como limites de
outra coisa, com CRC válido.

**A faixa conferida na leitura é a mesma tabela que a tela oferece**, exposta
por `calAlarmsEditableAt()`. Duas listas de faixa divergem no dia em que alguém
corrige uma, e a divergência só apareceria como limite que a tela não consegue
exibir.

#### Verificado por uso

FiO2 ligado nos dois limiares, mínimo 22 e máximo 55, tela fechada, **processo
encerrado**, reaberto: voltaram os dois valores e os dois interruptores. O
arquivo de 64 B decodifica campo a campo — `MDCA`, `count` 6, `var` 8 = FiO2,
`flags` 0x03.

Um byte corrompido à mão: limites de volta a 18/60 desligados **e o alarme na
barra**, em português e em espanhol. Sair da tela de limites desligou o aviso e
regravou o arquivo.

navtest 323/323 código 0; 23/23 telas em pt, en e es; nenhum `alarms.bin`
criado pelos modos automáticos.

> 🔴 **Achado de raspão, e continua aberto:** com o alarme ativo, a tela
> inicial mostra **"Equipamento pronto" com visto verde** logo abaixo da faixa
> de alarme. O cartão de estado do `calHome.c` lê só `examFlowState()` e nunca
> consulta o sistema de alarmes — vale para **todas** as condições técnicas,
> não só esta. É anterior a este trabalho; ficou visível agora porque
> `ALARM_TECH_LIMITS_LOST` é a primeira condição que já pode estar ativa quando
> a tela inicial aparece pela primeira vez.
>
> **Não foi corrigido de propósito**: tem decisão de produto dentro. Alarme de
> prioridade baixa não impede exame, e dizer "não pronto" por causa dele pode
> ensinar a ignorar o cartão; alarme alto (sem comunicação com os sensores)
> provavelmente sim. E o cartão hoje só é lido na entrada da tela — passar a
> refletir alarme exige temporizador ou evento.

### 17/08: paciente escolhido no arquivo não chegava ao cadastro

**Achado pelo operador**, usando. A busca de paciente carregava o escolhido e a
tela de cadastro abria **em branco** — e o primeiro toque em "Continuar"
apagava do modelo o paciente recém-escolhido.

#### Duas fontes da verdade, e nenhuma ponte entre elas

| | Escreve | Lê |
|---|---|---|
| `patientArchiveSelect()` | o **modelo** (`mdcap.patient`) | — |
| `loadPatientSetupScreen()` | — | nada |
| `commitPatientForm()` (no "Continuar") | o **modelo** | os **widgets** |

A tela trabalha com os widgets como fonte da verdade — o próprio autor
escreveu isso, no comentário do `patientSetFieldsForTest`: *"escreve no dropdown
e não em mdcap.patient: commitPatientForm relê o widget, então escrever no
modelo seria sobrescrito no próximo toque"*.

A busca escrevia no outro lado. Faltava o sentido **modelo → campos**, e ele
não existia em lugar nenhum do código de produção: existia só dentro do
`patientSetFieldsForTest`, para o teste digitar valores.

Corrigido com `fillFormFromModel()`, chamado ao abrir a tela.

#### Por que peso e altura foram ZERADOS junto

`patientArchiveSelect()` não trazia peso e altura de propósito — mudam entre
internações. Mas também não os limpava, e isso deixou de ser inofensivo no
momento em que a tela passou a mostrar o modelo: o campo exibiria **o peso do
paciente anterior** no cadastro do recém-escolhido. Pior que trazer o dele
próprio de meses atrás, que era o que se queria evitar.

Zero significa "não informado", e a tela mostra em branco.

#### O teste passava verde com a tela em branco

O caso existia e o comentário dele dizia *"escolher uma linha leva ao cadastro
com o nome preenchido"*. A asserção conferia `mdcap.patient.name` — **o
modelo**, que estava certo o tempo todo.

É a mesma lição do botão coberto, por outro caminho: **o que importa é o que
chega ao operador, não o que a variável diz.** Reescrito para ler o widget, e
com um caso a mais para o sintoma que o operador viu — "Continuar preserva o
paciente escolhido".

Desfazendo a correção, **três casos caem**. Antes, zero.

> **Um caso antigo mudou de resposta, e não é regressão.** "O peso NÃO vem do
> arquivo" conferia que `select()` deixava o peso intacto — o que codificava o
> comportamento anterior. Virou "peso é zerado para ser reconferido". A
> intenção original está preservada; o que mudou foi o que ela exige na
> prática, depois de a tela passar a exibir o modelo.

### 17/08: alvo mínimo de toque, e um defeito real nos sliders

Terceiro item da limitação 6.2. `TOUCH_MIN` são 44 px — 8,4 mm na tela de 7",
com a razão escrita no `mdiTheme.h`: abaixo disso não se acerta com luva. Era
**convenção aplicada à mão em 35 lugares**, e nada impedia o 36º sair menor.

Agora é cobrado nas 25 telas, com a mesma caminhada da varredura de cobertura.
Mede a **área de clique** e não as coordenadas: `lv_obj_get_click_area()` já
soma o `ext_click_area`, usado no sino da barra e nos interruptores dos limites
— medir o retângulo do widget acusaria os dois sem haver defeito.

#### O critério certo não era "é clicável"

A primeira rodada acusou **doze**, e nove não eram comandos: no LVGL 9 todo
objeto de `lv_obj_create()` nasce clicável, então escala de eixo dos gráficos e
linha da lista de fatores entravam na conta sem fazer nada ao serem tocadas.

Trocado para **"tem callback registrado?"**. Se nada acontece ao tocar, o
tamanho do alvo não importa. De doze para dois — e os dois eram o mesmo defeito.

#### Os sliders de brilho e volume

Faixa de toque de **26 px**, contra os 44 do mínimo. Cinco milímetros: com luva,
metade dos toques cai fora.

O autor já tinha pensado em metade do problema — o comentário no código diz
"o alvo de arraste é o knob, não o trilho", e o knob tem 12 px de padding. Mas
o LVGL **também deixa tocar em qualquer ponto do trilho** para saltar o valor, e
essa faixa continuava com a altura do trilho.

Corrigido com `ext_click_area`, o mesmo recurso que o projeto já usa nos outros
dois lugares: o alvo cresce até 44 px e **não muda um pixel do que se vê** —
conferido por captura, antes e depois.

#### Vista falhar

Desfazendo a correção, a varredura acusa os dois sliders com posição e medida:
"07-configuracoes: 254x26 px em (539,139), minimo 44".

Com isso a limitação 6.2 fica com **um item só**: teclado sobrepondo botão. Esse
depende de decidir quais comandos precisam continuar alcançáveis com o teclado
aberto, o que é julgamento de projeto e não varredura.

### 15/08: a verificação de toque passa a valer para as 25 telas

A limitação 6.2 do relatório dizia que a verificação **geométrica** cobria três
botões de uma tela. A ferramenta já era genérica; faltava aplicá-la.

Agora todo clicável visível de cada tela é cobrado: **quem recebe um toque no
centro dele tem de ser ele mesmo**. `lv_obj_send_event()` não substitui isso —
o evento chega ao widget coberto, o dedo não. A classe já ocorreu duas vezes
aqui: um botão sobre o de data e hora deixou aquela tela **inalcançável**, e
depois um botão cobriu um texto de instrução.

#### O que a varredura NÃO cobra, e por quê

Passou de 79 acusações para **zero** em duas correções, e nenhuma foi
"silenciar o teste":

**Perder para um descendente é normal.** Container clicável com botão dentro:
tocar o centro da lista acerta o item que está ali. Só conta perder para alguém
**de fora da própria subárvore**.

**Widget recortado por ancestral não está lá.** Item de lista rolado para fora
tem coordenada lógica onde não é desenhado. Cobrá-lo daria falha justamente
onde o operador rola a lista e o alcança.

**E varre-se a camada de cima, não a página inteira.** Painel de informações,
confirmação de apagar e teclado cobrem o que está atrás **de propósito** —
enquanto um deles está aberto, o que ficou embaixo não deve mesmo receber
toque. Cobrar isso seria acusar o desenho correto.

#### Vista falhar

Reproduzi o defeito histórico — botão de serviço posto sobre o de calibração —
e a varredura acusou, **dizendo onde**: "07-configuracoes, clicável 299x43 em
(569,351) perde para o que ocupa (420,330)-(719,373)".

Hoje ela passa limpa. Isso não é "nada a corrigir": é regressão armada para as
telas que vierem.

### 15/08: a guarda de byte NUL, e a ironia de escrevê-la

Nada verificava os `.md`. O `check-arm.sh` ganhou uma guarda que varre `.c`,
`.cpp`, `.h`, `.hpp`, `.md` e `.sh` procurando byte NUL — o que faz `grep` e
`ripgrep` pularem o arquivo **em silêncio**.

> **A primeira versão da guarda nasceu inerte, pelo bug que ela detecta.**
> Escrita por heredoc, a barra da sequência de escape foi comida e o próprio
> script ficou com **quatro NULs crus**: o `tr -d` virou `tr -d ''` e nunca
> acusou nada. O conserto foi parar de escrever aquele bloco pelo shell.
>
> Depois disso ainda houve uma **lógica invertida** — o `perl` listava os
> arquivos SEM NUL — que só não passou porque eu plantei um byte de propósito
> para ver a guarda morder. Ver o teste falhar não é formalidade: era a terceira
> vez no mesmo dia que aquele mecanismo me enganava.

O script agora **se confere a si mesmo** — está na lista varrida. Verificado
plantando NUL num `.c` e num `.md`: acusa os dois, e some ao remover.

### 15/08: o terceiro ajuste morto, e a família fecha

`hourFormat` era o último. O dropdown "Formato de hora" oferecia **12 h / 24 h**,
gravava, persistia desde 14/08 — e os quatro lugares que mostram hora de
relógio escreviam `%H` fixo.

**Varredura feita antes de consertar**, para não achar um por vez: dos sete
ajustes de `settings.general`, `idiom`, `dateFormat`, `volume`, `backLigth`,
`sampleIntervalS` e `averageIntervalMin` têm leitores reais. **Não há um
quarto.**

#### Dois defeitos, não um

**O ajuste não chegava ao relógio.** Resolvido com `appFormatClock()`, fonte
única dos quatro pontos — barra de status, lista de exames, tela de serviço e
fatores de calibração. Deixar um deles em 24 h enquanto os outros mudassem
seria pior que a falha original.

**E a tela abria discordando do modelo.** `generalTranslateWidgets()` preservava
a seleção *do widget*, nunca a do modelo. Com `HH_24` de padrão (índice 1), a
tela de ajustes gerais dizia **"12 horas"** desde o arranque, com o aparelho em
24 h. `syncDropdownsToModel()` corrige os três dropdowns, na abertura **e** na
retradução: a retradução cobre a troca de idioma, a abertura cobre o modelo ter
mudado por fora — carga da persistência, restauração de fábrica.

> Este segundo defeito **nasceu inofensivo e ficou sério em 14/08**: enquanto
> nada persistia, só o `hourFormat` discordava. Desde que os ajustes voltam do
> disco, qualquer um dos três pode vir diferente de zero.

#### `%p` não entra

O `strftime` do newlib depende de locale para `%p`, e o firmware linka com
`"C"`: a hora sairia **"5:19" sem AM nem PM**, que é pior que 24 h porque é
ambíguo. O sufixo é montado à mão.

Meia-noite e meio-dia são os dois casos que `h % 12` erra sem tratar o zero —
viram **12 AM** e **12 PM**, e têm caso próprio.

> **Reintroduzi o byte NUL cru.** Escrevendo `'\0'` por heredoc, a barra foi
> comida e o `app.cpp` ficou com um NUL literal — o mesmo defeito que a outra
> sessão consertou ontem. Quem pegou foi o `check-arm.sh`, que passou de 2 para
> **3 arquivos com aviso**: "null character(s) preserved in literal". Sem
> conferir aquele número eu teria commitado. Corrigido e varrido: nenhum fonte
> tem NUL.
>
> A varredura foi por bytes em Python, e não por `grep`: `$'\x00'` no bash vira
> string **vazia** e casa com tudo — listou a árvore inteira como se todo
> arquivo tivesse NUL.
>
> **E aconteceu de novo, neste arquivo.** Ao escrever o paragrafo acima, o mesmo
> heredoc pos dois NULs literais dentro da frase que descreve o problema — e o
> `grep` passou a tratar **este documento** como binario. O arquivo que toda
> sessao le primeiro ficou invisivel para busca, calado, por uma frase sobre
> bytes invisiveis.
>
> **A regra que fica:** ao escrever barra-zero, barra-x-zero-zero ou qualquer
> barra invertida por heredoc, confira o resultado EM BYTES depois. Vale para
> codigo e para documentacao — o `check-arm.sh` cobre o `.c`, e **nada cobre o
> `.md`**.

#### Verificado

Nove casos novos, 348 → **357**: os dois formatos, meia-noite, meio-dia, 23 h,
11 h, com e sem segundos, e o dropdown refletindo o modelo nos dois sentidos.
A mutação — ignorar o ajuste — derruba **cinco**.

Pela tela: 24 h abre dizendo "24 horas"; escolhendo 12 h, a barra passa de
"18:18:58" para **"6:19:13 PM"** e a lista de exames para **"6:16 PM"**.

### 15/08: o segundo ajuste morto era o que vira prescrição

O `averageIntervalMin` — dropdown de **1, 5 ou 10 min** em "Intervalo de média"
— era gravado, era persistido desde 14/08, e **ninguém lia**. As três chamadas
de `examResultsBestWindow()` passavam `5` fixo.

Mesmo defeito do intervalo de amostra, num lugar pior: a média dos melhores N
minutos é **o número que vira prescrição**. O operador escolhia 10 e o aparelho
calculava 5, sem mentir em lugar nenhum — a tela dizia "Melhores 5 minutos" e o
CSV registrava a faixa real. Só a escolha era ignorada, em silêncio.

**O mecanismo já era genérico:** `examResultsBestWindow(uint32_t minutes)`
sempre recebeu a janela por parâmetro. Faltava ligar o ajuste nele — três
chamadas e uma fonte única, `examResultsWindowMinutes()`.

#### A diferença para o intervalo de amostra, que decide o desenho

| | Intervalo de amostra | Intervalo de média |
|---|---|---|
| O que é | propriedade da **gravação** | recorte de **visualização** |
| Vai para o arquivo | sim, no cabeçalho | **não** |
| Congela ao iniciar | sim | **não** — mudar e reabrir recalcula |

Por isso aqui não houve versão de formato nem nada a congelar: é uma vista
sobre dado já gravado.

#### O número saiu das strings

`STR_BEST_5MIN` = "Melhores 5 minutos" e `STR_EXAM_TOO_SHORT` = "Exame curto
demais para 5 minutos" tinham o **5 embutido no texto, nos três idiomas** —
exatamente o que a legenda da tendência fazia antes de virar conta.

Agora o número é concatenado por quem desenha, com `STR_MIN_SHORT`. O
especificador de formato fica no **código e não na tabela**: `%u` errado numa
tradução seria falha em tempo de execução, e tradutor não quebra o que não vê.

`STR_BEST_5MIN` virou `STR_BEST_WINDOW` de propósito — assim o compilador
aponta qualquer lugar que tenha ficado com o 5 embutido.

> **Um defeito meu, achado pelo próprio caso de teste:** escrevi o rótulo do
> botão só na retradução, então ele continuava dizendo 5 depois de o ajuste
> virar 10. O caso "o rótulo do botão diz 1" falhou na primeira rodada. Virou
> `refreshBestLabel()`, com dois gatilhos — troca de idioma e entrada na tela.

#### E um caso instável, que é pior que caso ausente

"alarme surgido com a tela aberta atualiza o cartão" falhou uma vez, com a
máquina compilando em paralelo: o teto de espera era 3 s para um temporizador
de 500 ms. Subiu para 8 s. O laço sai assim que a condição vale, então a folga
não custa tempo quando está tudo bem — e caso que falha por carga ensina a
repetir a rodada em vez de olhar.

#### Verificado

Sete casos novos, 341 → **348**, cobrindo a cadeia inteira: o ajuste, a janela
escolhida, o rótulo do botão, o aviso de exame curto com o número pedido, e
valor fora das opções caindo no padrão. A mutação — voltar a ignorar o ajuste —
derruba **cinco** de uma vez.

Pela tela: ajuste em 1 min, exame de 6 min aberto pela lista, botão dizendo
**"Melhores 1 min"** e janela de **6 amostras** (00:00–00:50). A 5 min, 30.

> **Nota de método:** a tabela do topo estava em 332 porque uma atualização
> minha falhou dentro de um bloco e eu não reconferi a saída. Número de
> verificação que ninguém confere é a mesma armadilha do `grep -c` que mentiu
> em 14/08. Conferido agora contra a execução real.

### O cartão da tela inicial parou de afirmar aptidão que ninguém conferiu

O último item da lista que dava para fazer daqui. Com alarme técnico ativo, a
tela inicial mostrava **"Equipamento pronto" com visto verde** logo abaixo da
faixa de alarme — o cartão lia só `examFlowState()` e nunca consultava o
sistema de alarmes.

Separar as duas afirmações que ele fazia é o que resolve: "nenhum exame em
andamento" é sobre **estado de exame** e sempre foi verdade; o visto verde é
sobre **aptidão para medir** e nunca havia sido conferido.

**Graduado por prioridade**, e não binário:

| Alarme técnico | Cartão | Por quê |
|---|---|---|
| nenhum | visto verde, "Equipamento pronto" | inalterado |
| **baixo ou médio** | âmbar, "Pronto - confira o aviso" | calibração vencida ou limites perdidos **não impedem** o exame; dizer "não pronto" seria mentira, e mentira que ensina a ignorar o cartão |
| **alto** | vermelho, "Equipamento não pronto" | sem comunicação não há o que medir. Reservar o vermelho para este caso é o que o mantém significativo |

As faixas de **exame vivo não mudaram**: são o único caminho de volta para um
exame em andamento, e alarme não pode sobrescrever isso.

O cartão passou a ser desenhado por **temporizador de 500 ms** com retorno
antecipado enquanto a tela está oculta — e não pausa na saída, o padrão da casa,
porque o `calHome` tem quatro saídas e a quinta que alguém acrescentar seria
esquecida.

#### `alarmsHighestTech()`, e a mutação que sobreviveu

O cartão consulta só as condições técnicas. Fisiológico diz que o **paciente**
saiu da faixa, não que o aparelho parou de servir.

**Trocar `alarmsHighestTech()` por `alarmsHighest()` no cartão não quebra teste
nenhum**, e isso está registrado em vez de escondido: a guarda de
`measuringPatient()` já suprime fisiológico no ramo em repouso, então hoje as
duas devolvem o mesmo ali. A substituição é literalmente não observável pela
tela.

O acessor fica assim mesmo, e o contrato dele foi fixado onde **é** observável
— medindo, onde as duas divergem: `alarmsHighest()` vê o limite de VO2 violado
e `alarmsHighestTech()` não. Essa mutação morre.

O valor do acessor é impedir que a corretude da tela dependa de uma regra que
mora noutro arquivo: se alguém mexer na guarda, o cartão continua certo.

#### Uma foto que estava vazia há tempo

Para fotografar o estado "não pronto" foi preciso descobrir por que ele não
aparecia — e o mesmo motivo já estragava outra captura: **"11-alarme-ativo" não
mostrava alarme nenhum.**

`alarmsSetCondition(SENSOR_LINK, true)` posto por fora era desfeito pelo
`sensors.c` no primeiro quadro que chegava, dentro dos 1500 ms que a captura
espera assentar. A foto existia, tinha o nome certo e mostrava uma tela
tranquila. **Pior que foto ausente: parece cobertura.**

Corrigido calando o **backend** em vez de forçar a condição — `simSensorsSetMute()`
—, mais um `sensorsTick(SENSOR_TIMEOUT_MS)` que cobre o silêncio de uma vez.
O alarme passa a nascer pelo caminho de verdade, o mesmo que o aparelho
percorre em 3 s sem quadro. O tour restaura o sensor antes de cada tela.

Duas capturas novas, 23 → **25**: `24-inicial-com-aviso` e
`25-inicial-nao-pronto`. Entram no tour pela regra que já estava escrita ali —
texto que nenhuma captura mostra é texto que ninguém revisa.

#### Nove casos novos, 332 → 341

Os textos são lidos do rótulo de verdade, não de um enum interno: o que se quer
provar é que a **tela** parou de mentir. Verificado com a correção desfeita —
zerar a prioridade derruba três casos de uma vez.

### O Smart App Control não bloqueou

O `.exe` recém-compilado rodou normalmente em 14/08. A armadilha registrada em
09/08 não se repetiu nesta sessão.

---

## Registro de 10/08/2026

### O número escolhido não saía do aparelho

Buraco aberto pela própria tela de resultado, no mesmo dia. Ela calcula a média
dos melhores 5 minutos — **o número que vira prescrição** — e o CSV exportava
só as amostras cruas. Quem abrisse a planilha teria de refazer a média na mão,
sem saber qual trecho o operador escolheu.

O CSV ganhou um bloco entre os dados do paciente e a tabela: intervalo, número
de amostras, REE/RQ/VO2/VCO2 médios, **os dois coeficientes de variação** e a
contagem de amostras suspeitas. Média sem dispersão não diz se o trecho era
estável.

**Qual janela vai no arquivo, e por que a distinção não é detalhe:** se o exame
exportado é o que está aberto na tela, vai a janela **escolhida** pelo operador;
se é outro, o módulo carrega aquele exame e usa os melhores 5 minutos dele.
Carimbar num exame a janela de outro seria um número errado com cara de
escolhido, e ninguém que abrisse a planilha teria como perceber. Exportar
também **não troca** o exame aberto na tela.

O teste lê o arquivo gerado e confere o valor, não só o rótulo — rótulo presente
com número errado é pior que rótulo ausente.

A exportação de demonstração do arranque passou a usar o mesmo caminho: com
`NULL` ela saía sem o resumo, e quem inspecionasse aquele CSV veria um export
que não é o de verdade.

### Botão por cima de texto: o que o teste de toque NÃO pega

O "Buscar paciente" foi posto em `y=200` e caiu **por cima da explicação dos
modos**. Achado por você, na captura.

**O teste geométrico de toque não pega isso, e a razão vale guardar.**
`whoGetsTouchAt()` responde *quem recebe o toque* — e rótulo não é clicável,
então o botão continua recebendo o próprio toque e o teste passa. O que quebra
ali não é o toque: é a leitura. O texto some debaixo do botão.

Entrou `overlaps()`, que compara os retângulos de dois widgets. **Sobreposição
nem sempre é defeito** — teclado e painel de confirmação cobrem o que está
atrás de propósito — então é ferramenta para afirmar pares específicos que não
podem se cruzar, e não varredura automática. Com o botão de volta em `y=200`,
falha.

São agora três instrumentos com alcances diferentes, e nenhum substitui o outro:

| | Pega | Não pega |
|---|---|---|
| `lv_obj_send_event` | callback ligado, destino certo | botão inalcançável |
| `whoGetsTouchAt` | botão coberto por outro **botão** | botão sobre texto |
| `overlaps` | sobreposição declarada como proibida | tudo que não foi declarado |

E acima dos três continua a captura, que foi quem pegou este.

### Quatro telas do Q-nRG que faltavam (feitas em 10/08, à noite)

Comparação do manual do COSMED Q-nRG com as nossas telas. **Nada disto estava
no orçamento contratado** — SW01–SW06 e FW01–FW07 continuam fechados; isto é
escopo novo, e vale registrar como tal na hora de conversar sobre valor.

**1. Resultado do exame, com "melhores 5 minutos".** O de maior valor clínico.
O REE que vai para a prescrição não é o do instante em que se apertou
"Finalizar": o aparelho ia da monitoração direto para a listagem, e um paciente
que tossiu no último minuto levava a tosse para o laudo. `examResults.c` acha o
trecho mais estável de N minutos pelo **mesmo critério do resto do aparelho** —
menor soma dos CVs de VO2 e VCO2 — e amostra marcada como suspeita pesa contra.
A tela abre já nos melhores 5 min e deixa mover início e fim. **Exame curto
demais não recebe um trecho menor com o nome errado**; a tela diz que é curto.

**2. Equação de predito selecionável.** Harris-Benedict estava fixa dentro do
`calorimeter.c` — uma decisão clínica escondida no firmware. Agora são seis, a
lista do Q-nRG. **Os coeficientes precisam de conferência clínica**: o manual
cita as referências mas não publica os números, e os que estão em
`predicted.c` vieram das equações publicadas sem revisão por profissional da
área. Mesma natureza dos limiares de alarme.

**3. Licenças de código aberto.** Não é cortesia: MIT e BSD-3-Clause **exigem**
que o aviso acompanhe o software distribuído, e um firmware num equipamento é
uma cópia. Sem isto a distribuição estava em desacordo com as licenças do LVGL,
do stb_truetype e da HAL da ST. O texto não traduz — o aviso só vale na forma
em que foi concedido.

**4. Arquivo de pacientes.** Derivado dos cabeçalhos dos exames, agrupando por
nome **e** nascimento. Não exigiu migrar formato nem manter dois arquivos em
sincronia. **Preço conhecido: paciente sem exame não existe** — não dá para
pré-cadastrar hoje e medir amanhã. Peso e altura não vêm do arquivo, de
propósito: mudam entre internações e são o que o operador tem de conferir.

**Duas expectativas antigas do teste mudaram e foram atualizadas, não
contornadas.** "Finalizar" levava a `exames` e agora leva a `resultado` — a
expectativa é que estava velha, porque ir direto para a listagem era justamente
o defeito. E voltar da listagem passa pelo resultado antes da inicial, porque
ele, ao contrário da monitoração de um exame encerrado, tem saída.

Do mais recente para o mais antigo. Onze frentes, e várias se encadeiam — o
botão coberto foi causado pela tela de calibração, e a tela de calibração só
foi possível depois que apagar exame e paginação fecharam o ciclo do
armazenamento.

| Frente | O que era |
|---|---|
| Tradução fechada | oito rótulos literais e uma segunda tabela |
| Relógio | ajustar data e hora não tinha efeito nenhum |
| Botão coberto | tela de data/hora inalcançável |
| Fatores de calibração | tela nova, com a tabela do Q-NRG |
| Falha de armazenamento | quatro retornos de erro descartados |
| Apagar exame | `examStoreDelete()` nunca era chamado |
| Paginação | os 44 exames mais antigos eram inalcançáveis |
| Voltar no cadastro | a tela não tinha saída |
| Gráficos de FiO2 e energia | dois parâmetros sem curva |
| Cadência das tendências | legenda dizia 10 min sobre 30 s |
| Anel do `lv_chart` | telas ampliadas desenhavam a série rotacionada |


### Tradução fechada: os oito rótulos e a tabela do general

**Os oito rótulos de `testFlow.c`** ("Modo de teste", "Ventilador",
"Espontaneo", a explicação dos modos, "Continuar", os dois "Voltar", "Iniciar
teste" e a nota dos três sensores) passaram para a tabela central.

**Três deles já existiam traduzidos e ninguém os chamava** — `STR_TEST_MODE`,
`STR_MODE_HINT` e `STR_START_TEST`. Exatamente o padrão da faixa de alarme:
string na tabela, tela com literal ao lado. Descobri porque o compilador
recusou os ids duplicados que eu ia acrescentar.

**A tabela própria de `general.c` acabou.** Sumiram o `enum LangKeys`, o array
`langGeneral[]` e o `TR()`. A tela entrou em `i18nRetranslateAll()` e deixou de
se retraduzir sozinha — era a única que fazia isso, e por isso a única que
podia ficar para trás quando outra tela nova aparecesse.

Dois defeitos corrigidos de passagem, ambos da mesma família do dropdown de
sexo: **reescrever as opções de um `roller` ou `dropdown` zera a seleção.** Ao
trocar de idioma, o mês voltava para Janeiro e os dois dropdowns para a
primeira opção. Agora a seleção é guardada e reposta.

Sete casos novos verificam a troca de idioma **nas duas telas** e que o mês
sobrevive à troca. Os três pontos foram vistos falhar desfeitos.

**Restam literais só dentro de comentários.** A varredura por
`"Voltar"|"Continuar"|"Ventilador"|...` nos dois arquivos devolve cinco
ocorrências, todas em texto explicativo.

### Ajustar o relógio passou a ajustar o relógio

Quatro defeitos somados na tela de ajustes gerais, achados depois que o acesso
a ela voltou. **Nenhum aparecia isolado** — cada um escondia o seguinte.

**1. `updateDateTime()` era um corpo vazio com `// TODO`.** A tela montava um
`struct tm`, escrevia em `mdcap.time` — que ninguém lê — e chamava essa função.
**Ajustar data e hora não tinha efeito nenhum**, e a barra de status seguia
mostrando o RTC. Agora chama `rtc.set_time()`. O stub de RTC do simulador já
tinha `set_time()` com offset sobre o relógio do host, então funciona nos dois
lados sem nada novo.

**2. Os seletores nunca eram postos na hora corrente.** A tela abria em
00:00:00 de 01/janeiro/2024 com a barra mostrando a hora certa. `loadGeneral`
agora sincroniza com `appGetDateTime()`, e ano fora da lista fica no extremo
mais próximo em vez de estourar o índice.

**3. Mexer em um seletor grava os seis.** Isolado seria aceitável; somado ao 2,
corrigir só o minuto arrastava o relógio para 2024. Sincronizar ao abrir é o
que torna esse comportamento correto.

**4. Duas conversões erradas e uma struct não inicializada.** `tm_mon` é
0-based e o roller também — somar 1 fazia janeiro virar fevereiro. `tm_year`
conta desde 1900, e o código somava 2024, produzindo o ano 3924. **O driver do
RTC já faz as conversões dele** (`tm_mon+1`, `tm_year-100`); fazer duas vezes
era a causa. E `struct tm new_time;` sem inicializar deixava `tm_isdst` com
lixo de pilha, o que desloca a hora em até uma hora de forma intermitente.

Oito casos novos cobrem o ciclo inteiro: abrir com a hora certa, ajustar, e
conferir que **chegou ao relógio sem arrastar o resto**. Os quatro defeitos
foram vistos falhar, um por vez.

### Botão coberto por botão: a tela de data/hora ficou inalcançável

O botão de Calibração foi posto em `(420, 274)`, que era **exatamente** a
posição do de "Data, hora e idioma". Criado depois, ficou por cima e engoliu o
toque. **A tela sumiu do aparelho sem que nada acusasse:** compila, aparece na
captura (o tour a abre por atalho, não pelo caminho de toque), e o teste de
navegação não tinha caso nenhum para os botões dos Ajustes.

Achado pelo operador, como os defeitos de integração de sempre.

Os três botões agora saem de `SET_BTN_Y0` com passo de 50 px, com as posições
juntas no mesmo lugar do arquivo.

**O teste que faltava tem uma lição maior que o defeito.** A primeira versão
disparava o evento nos três botões e conferia o destino — e **passou com o
defeito reposto**. `lv_obj_send_event()` entrega o evento direto ao widget e
ignora quem está por cima: um botão totalmente coberto continua "funcionando"
para o teste enquanto o dedo nunca o alcança.

Entrou `whoGetsTouchAt()`: pega o centro do widget, percorre os irmãos do fim
para o começo (o LVGL desenha na ordem de criação, então o último criado recebe)
e devolve quem de fato pegaria o toque. Com o defeito reposto, falha.

**É o primeiro instrumento do projeto que testa geometria de toque**, e cobre
uma classe inteira que até agora só o operador encontrava.

### Tela de fatores de calibração (entra pelos Ajustes)

`App/calibration.c` + `gui/calCalib.c`. **A tabela de fatores, as faixas e os
valores de referência vêm do manual do COSMED Q-NRG 4.2, "Calibration Results
and References values", pág. 54-55** — é o equipamento de referência do
projeto, e faixa inventada não teria com que ser comparada em campo.

Doze fatores: `Warm-up`, pressão ambiente e dos analisadores, `O2 Trimmer`,
`O2 Gain`, duas linhas de base de O2 (uma por modo, faixas diferentes),
`CO2 Trimmer`, `CO2 Gain`, `CO2 Baseline`, `Cal. FiO2` e `Cal. FiCO2`. Cada um
com valor, faixa aceitável e cor de situação; o cabeçalho diz **quantos** estão
fora, não só que reprovou.

**O que ficou de fora do Q-NRG, de propósito:** pneumotacógrafo, soprador e
turbina — são três calibrações de **fluxo**, e o hardware de fluxo do M1 não
está definido. Trazer ganho de um flumetro que não existe seria inventar faixa
para conferir. O MAG4 lê gases, e é isso que temos como preencher.

Decisões que valem lembrar:

- **Padrão de fábrica nasce dentro da faixa.** Onde o manual não dá padrão, o
  valor é o **meio** da faixa e não zero: aparelho ainda não calibrado abrindo
  todo vermelho ensina a ignorar o vermelho. Quem distingue "nunca calibrado"
  de "calibrado e reprovado" é a data, não os valores.
- **Restaurar padrões apaga a data.** Restaurar não calibra; manter a data
  faria a tela afirmar que o aparelho foi calibrado com valores que ninguém
  mediu.
- **Fator sem faixa não reprova.** Pressão ambiente é registro, não critério.
- **As referências do cilindro são editáveis** com `-`/`+` de 0,01 e repetição
  no toque longo, limitadas pela faixa admissível. Sem isso a tela mostraria um
  valor que ninguém consegue pôr — e é justamente o que muda a cada cilindro.
  O certificado do lote difere do nominal 16%/5%, e calibrar contra o nominal
  joga esse erro dentro de toda medida seguinte.
- **Não há botão "Calibrar".** Calibrar exige gás de referência e circuito
  pneumático; entra com o driver do MAG4. Botão que não faz nada já custou caro
  neste projeto.

**Colisão de nome que virou regra:** o `testFlow.c` já tinha
`calibrationLastEpoch()` para a verificação pré-exame, e o módulo novo colidiu
no link. Tudo aqui passou a ser `calFactors*`. Dois conceitos com o mesmo nome
não são problema de compilação, são alguém chamando o errado.

**O pool subiu para 512 KB.** Vinte telas levaram o pico a 265 KB e o uso a
76% — perto demais dos 88% que travaram a interface. Com 512 KB: 56% de uso,
3% de fragmentação, 4 de 4 capturas. **Tela nova mexe no orçamento de heap:
conferir o `heap.csv` da captura faz parte de acrescentar tela.**


### Falha de armazenamento deixou de ser silenciosa (4 pontos)

| Onde | Era | Virou |
|---|---|---|
| `examFlow.c` `examStoreAppend` | retorno descartado; amostra sumia calada | alarme técnico `ALARM_TECH_STORAGE_FAIL` |
| `calorimeter.c` `examFlowFinish` | navegava para a lista mesmo falhando | avisa e fica na tela, dá para repetir |
| `calorimeter.c` `examFlowStartRecording` | botão mudo | mensagem `STR_REC_FAIL` |
| `examStore.c` `examStoreEnd` | zerava `recording` mesmo falhando, repetir era impossível | só encerra se gravou |

Prioridade **média** para a condição nova, não alta: a prioridade da norma mede
a consequência do atraso em responder, e quem corre risco aqui é o dado, não o
paciente. **A atribuição definitiva pertence à análise de risco.**

Para testar isso foi preciso poder falhar sob comando —
`examStoreSimFailWrites()` e `examStoreSimFailRemove()` no backend do simulador.

Achado de passagem: **a faixa de alarme nunca traduziu.** As frases estavam
duplicadas — literais em português dentro de `alarms.c` e as mesmas já
traduzidas em `i18n.c`, sem ninguém usar. As tabelas passaram a guardar
`strId_t`. Nenhuma captura pegaria: captura não troca de idioma.

### Apagar exame, com confirmação que nomeia o exame

`examStoreDelete()` estava declarado e nunca era chamado. Botão "Apagar" na
lista — só contorno, nunca a cor de ação principal, porque o botão mais
chamativo da tela não pode ser o destrutivo.

- **Véu por cima da página.** Sem ele o painel *parecia* modal: as linhas
  continuavam clicáveis nas faixas ao lado, dava para abrir a confirmação num
  exame, tocar noutro por trás e apagar o errado. **A captura mostrou isso.**
  Além do véu, o id é capturado na hora de perguntar, e é esse que se apaga.
- **`examStoreDelete()` recusa o exame em gravação**, que arrancaria o arquivo
  por baixo das escritas seguintes. A tela distingue as duas recusas: em
  gravação resolve-se finalizando, falha de memória não.

### Paginação da lista de exames

A listagem saturava em 32 e `examStoreList` em 64: com 76 exames guardados, os
44 mais antigos eram invisíveis — e, desde que existe o botão de apagar,
**memória que não havia como liberar.**

`skip` entrou no backend (`list(ids, max, skip)`), mais um `count()`. `MAX_ROWS`
passou a ser o tamanho da **página**, não o teto do que existe; o custo em RAM
não muda. Setas e faixa no cabeçalho — o rodapé já tem três botões e mais dois
dariam alvos abaixo de `TOUCH_MIN`. O rótulo diz **"1-32 de 64"**, não "página 1
de 2": quem procura pensa em posição, e o total é a única pista de que há mais
guardado do que se vê.

Três coisas que o teste cobrou:

- **Apagar chama `fillPage()`, não `loadExamListScreen()`** — senão joga de
  volta na primeira página quem limpava as antigas na terceira.
- **Página que deixou de existir volta para uma que existe.** Esvaziar a última
  deixava a lista vazia com as duas setas mortas, sem saída.
- **A seleção morre ao trocar de página**, senão o índice aponta para outro
  exame.

### Botão "Voltar" no cadastro de paciente

A tela não tinha saída: entrando pelo "Novo exame", só se saía continuando.
Fica à esquerda do "Continuar" e não no canto inferior esquerdo como nas outras
telas, porque o dropdown de Sexo ocupa 24..364 em y=340..384.

Solta o estado `EXAM_SETUP` junto com a tela. **A guarda por `EXAM_SETUP` não é
decorativa:** `examFlowAbort()` com gravação em curso descarta o exame, e voltar
de uma tela nunca pode jogar fora dado de paciente.

### Dois gráficos novos: FiO2 e energia acumulada

3º e 4º tiles das telas ampliadas, alcançados por arraste. Total de quatro.

**FiO2 com a linha dos 60%.** A linha é uma **segunda série presa em 60**, não
um desenho por cima: assim é escalada, recortada e redesenhada pelo próprio
gráfico. Os 60% não são limite de alarme — é a fronteira acima da qual a
calorimetria indireta perde confiabilidade, porque Haldane amplifica o erro com
fração de O2 alta.

**Energia acumulada (kcal do exame).** Só corre com `EXAM_RECORDING`; fora
disso seria tempo de tela, não energia de exame. Zera quando uma gravação nova
começa.

A série **decima** em vez de rolar: acumulado só faz sentido cobrindo o exame
**inteiro** — rolando, o começo sai da tela e sobra uma reta subindo sem origem.
Enchendo os 60 pontos, fica com um sim outro não e dobra o passo. O eixo Y sobe
em degraus (25, 50, 100, 250...) e **nunca desce**: eixo que se reajusta a cada
ponto faz a curva parecer parada.

Há **trava dura de índice** antes de escrever no array, além da decimação:
limite de array não pode depender de outra parte do código estar certa.

### Cadência das tendências: 10 minutos

Era um ponto por tick de 500 ms — 30 s de janela — com a legenda dizendo
"10 min", errando o eixo do tempo por vinte vezes. Foi a **cadência** que mudou
para casar com o rótulo: 30 s não comportam os 5 min do critério de estado
estacionário.

`TREND_STEP_MS` é **10 s, o mesmo `SAMPLE_INTERVAL_MS`** com que `examFlowTick`
grava no arquivo — a curva na tela e as linhas do CSV falam do mesmo instante.
Empilha o **instantâneo**, não a média dos 20 ticks: média na tela com
instantâneo no arquivo faria os dois discordarem. **Para mudar para média, tem
de ser nos dois lugares junto.** Todas as séries avançam no mesmo passo, senão
pontos de instantes diferentes cairiam na mesma coluna.

### O anel do `lv_chart`, e o defeito que ele escondia

**Em `LV_CHART_UPDATE_MODE_SHIFT` o LVGL não desloca nada.** A série é um
**anel**: escreve em `start_point`, avança, e o desenho lê
`(start_point + i) % n`.

`copySeries()` copiava o array cru para um gráfico cujo `start_point` é zero —
então **as telas ampliadas vinham desenhando a série rotacionada** desde que
foram feitas. Dado certo, ordem errada, com um degrau onde as pontas se
encontram.

Nunca apareceu numa captura porque o gerador do simulador é suave: curva
rotacionada de dado suave ainda parece plausível. **Só apareceu quando um teste
foi ler "o último ponto" e não o encontrou no fim do array.**

`calorimeterTrendStart()` expõe o índice do mais antigo e a cópia sai em ordem
cronológica.

---

## 1. Onde o projeto está

O firmware nasceu como capnógrafo (MDCAP) e está sendo convertido em
**calorímetro indireto de beira de leito**. O alvo de hardware mudou de
**STM32H743** para **STM32U5G9** (Cortex-M33 a 160 MHz, GPU NeoChrom).

**A DK2 do U5 ainda não chegou.** Todo o trabalho atual acontece no simulador
Qt, que roda em PC e é a única forma de ver e validar as telas hoje.

O H743 **não é mais alvo de gravação**, mas continua sendo compilado como rede
de segurança: `arm-none-eabi-gcc -fsyntax-only` já pegou pelo menos um erro que
o simulador aceitou como aviso.

### Prazo

Entrega de **tudo até 30/09/2026** (bônus de R$ 3.000 atrelado). O cronograma
original ia até dezembro; foi comprimido.

---

## 2. Como rodar

### Simulador

Abra `Capnografo/Simulador/QtLvgl.pro` no Qt Creator (Qt 6.11.1, MinGW).

**Navegação no simulador:**

- **F1–F12** abrem tela direto; da 13 em diante use PageDown. O número da tecla é o mesmo do prefixo do
  PNG que a captura gera.
- **PageDown / PageUp** percorrem em ciclo. Deixou de ser obrigatório agora que
  são 7 telas, mas continua sendo o caminho que sempre funciona.

O nome da tela aparece no console do Qt Creator a cada troca.

> ⚠️ **Desde 14/08/2026 o simulador guarda estado entre execuções.** São dois
> arquivos, em `%LOCALAPPDATA%/QtLvgl/mdcap-exames/` (ou em `MDCAP_EXAMS`):
> `settings.bin` (24 B — idioma, brilho, volume, intervalo, formato de data) e
> `calibration.bin` (80 B — fatores, data, referências do cilindro e o registro
> pré-exame) e `alarms.bin` (64 B — limites e interruptores das seis variáveis
> ajustáveis).
> Se o simulador abrir num idioma que você não escolheu, foi a sessão anterior:
> **apague o arquivo correspondente** e ele volta de fábrica. Os modos
> automáticos (`MDCAP_NAVTEST`, `MDCAP_SHOTS`, `MDCAP_LANG`) não leem nem
> escrevem nenhum dos dois — de propósito, para continuarem reproduzíveis, e no
> caso da calibração também porque o navtest passa pela tela de calibração e
> gravaria uma a cada rodada.

| | | | |
|---|---|---|---|
| 1 inicial | 2 calorímetro Ventilador | 3 calorímetro Espontâneo | 4 paciente e modo |
| 5 calibração | 6 exames salvos | 7 configurações | 8 gerais (data/hora/idioma) |
| 9 gráfico VO2/VCO2 | 10 gráfico RQ/EE | 11 alarme ativo | 12 serviço |
| 13 limites de alarme | 14 painel de informações | 15 cadastro incompleto | 16 abertura |

As telas 11, 14 e 15 não são telas novas: são **estados** que só aparecem por
interação. Entraram no tour porque estado que ninguém fotografa é estado que
ninguém revisa — foi assim que a tela de ajustes gerais ficou para trás com o
estilo do capnógrafo.

**As telas do capnógrafo foram removidas em 08/08/2026.** Todas as 7 restantes
são do calorímetro e cabem nas teclas F, então PageDown deixou de ser
obrigatório — mas continua funcionando.

### Percorrer o aparelho inteiro

Com **F4** (paciente e modo) — ou pelo cartão **Novo exame** da tela inicial —
dá para fazer o fluxo completo:

1. Preencher os campos — **toque num campo e o teclado sobe**
2. Escolher o modo → **Continuar**
3. A calibração roda sozinha; em ~5 s os três sensores passam
4. **Iniciar teste** → monitoramento
5. **Iniciar gravação** → o estado muda para "Coletando dados"
6. **Marcador de evento** marca a próxima amostra
7. **Salvar / Finalizar teste** → tela de **Resultado do exame** (escolha do
   intervalo, "Melhores 5 minutos", CV) → **Ir para exames**
8. Selecionar o exame → **Exportar CSV**

> ✅ **Repercorrido em 14/08/2026**, com toque e teclado virtual reais, e o CSV
> conferido campo a campo contra o que foi digitado. Ver "Registro de
> 14/08/2026" — inclusive a duração de toque que a automação precisa respeitar
> (~120 ms) para o clique não sumir entre dois ticks do LVGL.

> ✅ **Percorrido de ponta a ponta em 08/08/2026** — cadastro, calibração,
> gravação, marcador, finalização, listagem e CSV aberto no editor com
> formatação pt-BR correta.
>
> Chegar aqui custou **quatro rodadas de correção**, todas de integração e
> nenhuma de lógica: backend de armazenamento não instalado, três callbacks de
> rodapé nunca registrados, `loadCalorimeterScreen()` sem chamar
> `calorimeterTranslateWidgets()`, e o caminho `/exame-000001.csv` caindo na
> raiz do `C:`.
>
> **Nenhuma delas aparece em compilação, captura de tela ou verificação ARM.**
> Todas foram achadas pelo operador usando o aparelho.
>
> **Mudou em parte desde então:** o teste de navegação passou a injetar eventos
> nos widgets (`lv_obj_send_event`), e é assim que os defeitos de gravar/apagar
> exame foram pegos antes de chegarem a você. Isso cobre a decisão de para onde
> ir e o que o botão faz — **não** cobre alvo de toque, ordem de foco nem
> teclado sobrepondo botão. Esses continuam só aparecendo no uso.

### Captura de telas (suíte de regressão visual)

```bash
MDCAP_SHOTS=C:/dev/shots ./QtLvgl.exe
```

Percorre as **35 telas**, salva cada framebuffer em PNG 800×480 e encerra com
código 0. **Se travar, para antes da última e morre por timeout** — é um teste
binário rápido.

Continua em 800×480 mesmo com o simulador ampliado: a ampliação é de exibição e a
captura é anterior a ela. Ver `MDCAP_SCALE` mais abaixo.

Desde 10/08/2026 grava também `heap.csv` no mesmo diretório, com
`lv_mem_monitor()` tela a tela. Foi esse arquivo que mostrou que o pool de
256 KB estava a 88% com 83% de fragmentação.

**Ampliar a janela** (desde 19/08/2026): o simulador abre em 1080p — 2,25x sobre
os 800×480 do aparelho —, caindo para o maior fator que couber na tela da
máquina. `MDCAP_SCALE=1` volta ao tamanho original; **Ctrl+F** alterna tela
cheia, que é o que serve para projetor.

**Capturar noutro idioma** (desde 14/08/2026):

```bash
MDCAP_LANG=es MDCAP_SHOTS=C:/dev/shots-es ./QtLvgl.exe
```

`pt`, `en` ou `es`; sem a variável, nada muda. É o jeito de achar rótulo
cortado por tradução mais longa — defeito que **não aparece em compilação nem
no navtest**, só olhando. Até existir, cada um foi descoberto por acaso,
enquanto se conferia outra coisa. Rodar nos três e comparar leva um minuto.

> Detalhe de implementação que custou duas tentativas: o idioma tem de ser
> posto **depois** de `main_app()` — que carrega as configurações e sobrescreve
> — e **sem** chamar `i18nRetranslateAll()`, porque as telas só nascem adiante,
> uma por tick no `SplashTask`. Retraduzir ali pega ponteiro nulo e o processo
> morre calado, com código 3.

Uma tela fora do tour não é revisada. A de ajustes gerais ficou de fora e
continuou com o estilo do capnógrafo enquanto todas as outras mudaram —
ninguém a viu. **Tela nova entra no tour no mesmo commit.**

Foi assim que a migração LVGL 9.2.2 → 9.5.0 foi validada em minutos: capturar
antes, migrar, capturar depois, comparar pixel a pixel.

### Gráficos ampliados

Tocar num dos gráficos da monitoração abre a versão grande dele; **arrastar
para o lado** alterna entre eles, como no capnógrafo. Os pontinhos no rodapé
dizem em qual você está.

São **quatro** desde 10/08/2026:

| # | Gráfico | Como se chega |
|---|---|---|
| 1 | VO2 / VCO2 | toque no gráfico de cima |
| 2 | RQ / EE | toque no gráfico de baixo |
| 3 | FiO2, com a linha dos 60% | arraste |
| 4 | Energia acumulada (kcal) | arraste |

Os dois últimos não têm gráfico pequeno correspondente na monitoração — só se
chega neles arrastando.

Eles **espelham** a série da tela de monitoração em vez de acumular a própria.
Duas fontes contando em paralelo divergiriam assim que uma das telas ficasse
escondida e a outra não, e o operador veria duas histórias do mesmo exame.
Quem gera continua sendo `calorimeterTask()`.

Usa `lv_tileview` e não `lv_tabview` (que era o do capnógrafo): a barra de abas
tiraria altura útil para repetir o que dois pontinhos já dizem.

### Estado da verificação

Ver a tabela em "Leia isto primeiro" — é a mesma, mantida num lugar só para não
divergir. Em 10/08/2026: navtest 286/286, captura 23/23, `check-arm` limpo.

### Idiomas

`App/i18n.c` — tabela central indexada por identificador e idioma. Cada tela
chama `TXT(ID)`; nenhuma guarda literal, então acrescentar um idioma é
preencher uma coluna.

O seletor **mudava só a própria tela de ajustes gerais**: a cascata de tradução
era uma lista escrita à mão e nenhuma tela criada depois foi acrescentada a
ela. Agora é uma chamada só, `i18nRetranslateAll()`.

> ⚠️ **Inglês e espanhol precisam de revisão.** As frases clínicas foram
> traduzidas por quem escreveu o código, não por falante nativo nem por
> profissional da área. Antes de qualquer uso fora de bancada, precisam passar
> por alguém que domine o idioma **e** o domínio.

Não entram na tabela nomes de parâmetro e unidades — VO2, RQ, kcal/d, mL/min.
São internacionais, e traduzi-los criaria divergência entre a tela e o CSV.

**Armadilha que já custou uma sessão:** `calorimeterTranslateWidgets()` é
chamada de dentro de `calorimeterSetMode()`, que roda no meio do `Init`. Um
rótulo retraduzido ali precisa ter sido criado **antes** desse ponto — se for
`NULL`, `lv_label_set_text` dispara `LV_ASSERT`, cujo handler é `while(1)`, e o
programa trava no arranque **sem crash e sem log**.

Foi assim que travou na primeira tentativa: um `.replace()` de script não
encontrou a linha, não substituiu nada, e o ponteiro estático ficou nulo
enquanto o local continuava existindo. **Substituição de código sem asserção
não é edição, é aposta.**

### Vetorial, NeoChrom e memória — decisão pendente

**Medido em 09/08/2026** (`-Os`, Cortex-M, soma de objetos antes do
`--gc-sections`):

| | Flash | SRAM estática |
|---|---|---|
| Aplicação + fontes | 181 KB | 35 KB |
| LVGL (462 `.c`) | 352 KB | 1.024 KB (o pool, antes de 09/08) |
| ThorVG (67 `.cpp`) | 182 KB | — |

Orçamento no U5G9: heap 1.024 + estáticos 35 + framebuffers 1.500 = **2.559 KB
de 3.008**, sobrando 449 KB.

**Feito em 09/08/2026: o vetorial foi desligado.** `LV_USE_VECTOR_GRAPHIC`,
`LV_USE_THORVG_INTERNAL` e `LV_USE_SVG` foram para 0 e o pool caiu de 1 MB para
384 KB. Nada desenhava vetor desde que os ícones viraram A8; o heap grande
existia só pelo canvas ARGB8888 de tela inteira (1,46 MB) do
`lv_draw_sw_vector()`.

Medido depois:

| | Antes | Depois |
|---|---|---|
| LVGL flash | 352 KB | 322 KB |
| ThorVG flash | 182 KB | **0** |
| Pool na SRAM | 1.024 KB | 384 KB |
| **Orçamento no U5G9** | 2.559 KB / 3.008 | **1.919 KB / 3.008** |
| **Sobra** | 449 KB | **1.089 KB** |

**212 KB de flash e 640 KB de SRAM**, medido na ocasião. Verificado: captura,
navtest e `check-arm`, e os ícones A8 continuam desenhando.

> ⚠️ **Os números desta tabela são de 09/08 e o pool mudou duas vezes depois.**
> Valor corrente: **512 KB** — ver "O pool tem tamanho medido", logo abaixo. A
> tabela fica como está porque o que ela mede é o efeito de desligar o vetorial,
> e esse efeito não mudou.

### O pool tem tamanho medido, não escolhido

**Os 256 KB da primeira tentativa estavam errados** e quase passaram, porque
compilavam e quase sempre rodavam. O sintoma era a captura parar numa tela
diferente a cada execução — às vezes na 1, às vezes na 10, às vezes nenhuma —
com um núcleo a 100%.

**CPU a 100% é o que separa os dois travamentos possíveis**, e vale guardar:
despertar perdido de temporizador deixa a CPU em zero; laço infinito a queima. O
único laço infinito do projeto é o `LV_ASSERT_HANDLER`, e ele dispara quando
`lv_malloc` devolve NULL.

A captura passou a gravar `lv_mem_monitor()` tela a tela em `heap.csv`, e o
número apareceu:

| Pool | Uso | Fragmentação | Livre |
|---|---|---|---|
| 256 KB | 88% | **83%** | 29 KB |
| 384 KB | 57–62% | 15% | 137–159 KB |
| 768 KB | 27% | 5% | 553 KB |

Uso estável de ~212 KB nas 16 telas e pico de 219 KB, sem crescimento — não há
vazamento. O problema dos 256 KB não era o total e sim a fragmentação que o
aperto provoca: com 29 KB livres em pedaços pequenos, qualquer bloco contíguo um
pouco maior falha. Com 384 KB: **8 de 8 capturas completas**.

**Segunda medida, 10/08/2026: o pool foi para 512 KB.** Quatro telas novas
(confirmação de apagar, os dois gráficos e os fatores de calibração) levaram o
pico de 224 KB para **265 KB** e o uso a **76%** — perto demais dos 88% que
travaram a interface. Com 512 KB o uso cai para 52% e a fragmentação para 3%,
com 4 de 4 capturas completas.

**Daqui sai uma regra:** *tela nova mexe no orçamento de heap*. Conferir o
`heap.csv` da captura faz parte de acrescentar tela, não é passo extra.

### Tamanho do código: medido em 10/08/2026, para otimização futura

`./size-arm.sh` compila cada arquivo para cortex-m7 com as flags de seção do
CubeIDE e passa o `arm-none-eabi-size`. **Não é o binário final** — sem ligar, o
que o `--gc-sections` removeria ainda está contado. Serve para comparar
arquivos e acompanhar o que cresce.

| | Flash | SRAM estática |
|---|---|---|
| Aplicação (20 telas + lógica) | 123 KB | 10 KB |
| Fontes | 68 KB | 27 KB |
| LVGL (medido em 09/08) | ~322 KB | — |
| **Total** | **~513 KB de 4 MB (12,5 %)** | 37 KB |

**Nada disso é apertado hoje.** Flash a 12,5 %; SRAM com ~960 KB livres. Esta
seção existe para quando houver pressão, não para agir agora — otimizar sem
necessidade é risco novo em código que já funciona.

**Cada tela custa 2 a 5 KB de flash.** A de calibração, a mais recente, custou
3.539 B. As vinte somam ~60 KB. Cresce, mas nesse ritmo caberiam mais cem.

**Micro-otimização de código não move nada aqui.** O peso está em *dados*:
fontes (68 KB), tabela de strings dos três idiomas (16 KB) e o LVGL. Trocar
tipos ou fazer *casting* muda seleção de instrução, não o tamanho de um array
de glifos.

#### Candidatos, em ordem de valor por risco

**1. Três recursos declarados e nunca usados — 63 KB de flash.**

| | Tamanho | Situação |
|---|---|---|
| `App/gui/Resouces/Logo.c` | 37,0 KB | só um `LV_IMAGE_DECLARE` no splash, que usa texto |
| `App/gui/Resouces/battery.c` | 16,0 KB | `battery_img`: zero referências |
| `Fonts/Monitor_val.c` | 10,4 KB | declarada em `app.h`, nenhuma tela usa |

Com `-fdata-sections` + `--gc-sections` o linker **provavelmente já os
descarta**, porque nada referencia os símbolos. Não dá para provar sem ligar, e
o link do H7 não fecha. Tirar do build torna certo o que hoje é provável.

> ⚠️ **`Fonts/gl_system_font.c` (48,8 KB) parece morto pelo mesmo critério e
> NÃO É.** Nenhuma referência ao nome do arquivo, mas `tt_font.c` faz
> `stbtt_InitFont(&default_font, System_Font, 0)`: é a fonte TrueType de onde
> todos os `lv_font_tt_*` são rasterizados. **Julgar recurso pelo nome do
> arquivo apagaria as fontes do aparelho.** Confira o símbolo, não o arquivo.

**2. 27,6 KB de SRAM em buffers do rasterizador**, o item mais caro de RAM no
nosso código:

```
MemEdge            10.240 B     Mempoint            4.096 B
MemVertex           7.168 B     scanline_data       2.048 B
Memwinding_lengths  2.048 B     Memhheap_chunk      2.048 B
```

São scratch do stb_truetype, alocados **permanentemente** para trabalho que só
acontece ao rasterizar glifo. Mexer neles é mexer em SOUP: só com pressão real
de SRAM.

**3. 4,8 KB** em `varHistVO2` + `varHistVCO2` (`calorimeter.c`) — a janela de
5 min do estado estacionário, 600 `float` cada. Como `int16_t` em décimos
cairia para 2,4 KB.

**Quando voltar a isto:** quando o projeto do U5 existir e o link fechar. Aí os
números deixam de ser estimativa por arquivo e passam a ser o binário.

**No simulador o handler de assert agora fala.** `while(1)` continua certo no
MCU, onde o depurador mostra a pilha; no simulador só produzia uma janela
congelada. Sob `QT_SIM` ele grava `lv_assert.txt` com arquivo e linha e aborta.
Verificado forçando o pool a 64 KB: em vez de travar, saiu em segundos com
`lv_obj_pos.c:301`.

**ThorVG não é o NeoChrom, e confundir os dois custa memória à toa.** ThorVG é
rasterizador de **software** empacotado no LVGL. O NeoChrom é a GPU, e no LVGL
ela é `LV_USE_NEMA_GFX` — hoje **desligado**. Ou seja: paga-se por vetor em
software e não se usa nem o vetor nem a GPU.

O que dá aparência "premium" — transições, fades, deslizes, escala, cantos
arredondados, gradientes, curvas de aceleração — é **composição, não geometria
vetorial**, e o NeoChrom acelera tudo isso sem ThorVG. O brilho da abertura é
exemplo: opacidade pura, roda em software hoje e o NemaGFX acelera sem mudar
uma linha.

Vetor só é necessário para **arte SVG escalável, Lottie e desfoque**. E se
esses vierem a ser pedidos, o caminho no U5 **não é o ThorVG**: é o **NemaVG**,
a unidade de path da própria NeoChrom (`LV_NEMA_LIB_M33_NEMAPVG`), que
rasteriza por hardware sem o canvas gigante.

**Ordem quando a DK2 chegar:** ligar `LV_USE_NEMA_GFX` primeiro; só depois, e
só se pedirem SVG ou Lottie, trocar para a variante NemaPVG.

### Barra de status

`app.cpp`. Era herança do capnógrafo — cinza `0x202020` fora da paleta e a
metade esquerda vazia. Agora:

| | |
|---|---|
| Esquerda | paciente, e **"gravando"** em teal quando há exame correndo |
| Centro | data e hora, cedendo lugar à mensagem de alarme |
| Direita | sino, percentual da bateria, ícone da bateria |

A identificação subiu para cá porque a barra é o **único elemento visível em
todas as telas**: consultando uma configuração no meio de um exame, é aqui que
se lembra que a gravação continua. O cabeçalho da monitoração deixou de repetir
o nome — mostrava o mesmo texto duas linhas abaixo — e passou a mostrar o modo,
que decide quais parâmetros a tela exibe.

O percentual entrou ao lado do ícone porque quatro níveis não dizem se há
quinze minutos ou duas horas pela frente, e um exame dura de trinta minutos a
uma hora.

**O monitor de FPS não é parte do produto.** Fica ligado só em build de debug
(`QT_NO_DEBUG`/`NDEBUG` o desligam) e desceu para o canto inferior esquerdo.
No superior ele cobria o nome do paciente; em release não aparece, então quem
recebe o simulador não vê "62 FPS, 1% CPU" e supõe defeito. Em debug ele cobre
o botão "Início" — é o preço, e nenhum canto está livre.

### Abertura com brilho

`gui/splash.c`. A marca aparece parada por 300 ms e um reflexo a atravessa em
1,4 s.

**Não usa `transform_rotation` nem mistura aditiva**, que é a receita comum. O
motivo é técnico e vale ficar registrado, porque a receita comum reaparece toda
vez que alguém pesquisa o assunto:

- `transform_rotation` obriga o objeto a renderizar numa camada intermediária —
  a mesma armadilha do `lv_draw_sw_vector`, que já travou este projeto sem log.
- Um retângulo não se limita aos glifos: o brilho apareceria no vazio entre as
  letras.
- Mistura aditiva de branco sobre fundo escuro acende o **fundo**, e o
  retângulo do brilho fica visível como retângulo.

O que mascara texto perfeitamente é o próprio texto. O brilho é a mesma string
desenhada de novo em branco, recortada em 24 faixas verticais, com a opacidade
de cada uma seguindo uma envoltória que atravessa a marca. Roda em software —
o simulador mostra o efeito real — e o NemaGFX acelera depois sem alteração.

**Sobre o backend gráfico:** a receita que circula manda ligar
`LV_USE_DRAW_VG_LITE`. Isso está errado para este chip. VG-Lite é Vivante; o
NeoChrom do U5G9 é Think Silicon NEMA, e o backend correspondente é
`LV_USE_NEMA_GFX` com `LV_NEMA_HAL_STM32` — como já está documentado no
`lv_conf.h`.

**Tempo de arranque:** a inicialização das telas termina em ~220 ms e a
animação leva 1,7 s, então o splash espera as duas coisas. Isso **não** adia a
capacidade de alarmar: `alarmsInit()` roda em `main_app()` antes de
`SplashInit()`.

### Smart App Control (resolvido em 09/08/2026)

Por algumas horas o Smart App Control bloqueou o `QtLvgl.exe` recém-linkado
(evento CodeIntegrity 3118 + 3077, "did not meet the Enterprise signing level
requirements"). Todo build é um binário novo sem assinatura, então nenhum
executava — nem pelo Qt Creator.

Foi resolvido desligando o recurso, o que é **irreversível sem reinstalar o
Windows**. Se esta máquina for trocada ou reinstalada, o problema volta: o
Smart App Control liga sozinho depois de um período em modo Avaliação.

**Armadilha ao diagnosticar isto de novo:** `126` é bloqueio de política
("Permission denied"); `127` é DLL faltando — quase sempre o Qt fora do PATH.
São causas diferentes e foram confundidas na primeira vez. Sempre rodar com

```bash
export PATH="/c/Qt/Tools/mingw1310_64/bin:/c/Qt/6.11.1/mingw_64/bin:$PATH"
```

antes de concluir qualquer coisa sobre bloqueio.

**O mesmo PATH também decide se o build LINKA** — descoberto em 17/08/2026. Com
o msys64 na frente, o `mingw32-make` compila com o `gcc` do Qt e **linka com o
`g++` do msys64** (GCC 16.1.0, `C:/msys64/ucrt64/bin`), que não casa com as
bibliotecas do Qt. O sintoma:

```
ld.exe: libQt6EntryPoint.a(qtentrypoint_win.cpp.obj): undefined reference to `__imp___argc'
```

Não é código faltando, é toolchain trocado. Pior: rodando a partir do shell
POSIX o `ld` às vezes devolve **1 sem imprimir mensagem nenhuma** — só
`collect2.exe: error`. Aí o erro parece "o arquivo está aberto em outro
programa", e se perde tempo procurando processo travado. Rodar pelo PowerShell
mostra a linha do `ld` que o shell tinha engolido. A cura é a mesma linha de
PATH acima, com o MinGW do Qt **na frente**, também para compilar.

### Compila para o U5?

**Hoje não, e não por causa do nosso código: o projeto U5 não existe.** O que
está no repositório é o projeto do H743 — `.ioc` STM32H743ZIT6, linker
`STM32H743ZITX_FLASH.ld`, `Drivers/STM32H7xx_HAL_Driver`, `-mcpu=cortex-m7`.

Falta, e nada disso é da camada de aplicação:

1. Projeto CubeMX para o STM32U5G9 (Cortex-M33, `-mcpu=cortex-m33`).
2. `Drivers/STM32U5xx_HAL_Driver` — não está no repositório.
3. Linker script e startup do U5.
4. `MCU=stm32u5xx` nas definições, porque `commons.hpp` monta o include da HAL
   com `HAL_PATH(TARGET(MCU))`.
5. Bring-up do display: o caminho gráfico do U5G9 não é o do H7.

**O que porta sem alteração.** Dos arquivos de `Core/Application/App`, apenas
três referenciam HAL:

| Arquivo | Refs | O que usa |
|---|---|---|
| `app.cpp` | 9 | TIM3 (beep) e RTC |
| `gui/power.c` | 24 | GPIO de energia |
| `powerManager.cpp` | 7 | I2C dos CIs de bateria |

As 12 telas, `alarms.c`, `audio.c`, `sensors.c`, `examStore.c`, `examFlow.c` e
`appDefaults.c` **não chamam HAL** — falam com LVGL e com o modelo. Recompilam
para Cortex-M33 sem edição.

E os três que tocam hardware já estão isolados por design: o `beep()` do
`app.cpp` foi substituído pelo `audioBackend_t` justamente porque o U5 aciona
um DAC, e `powerManager` fica atrás de FW02, que espera os CIs da placa nova.

**Orçamento de memória no U5G9**, com os 3.008 KB de SRAM contígua:

| | |
|---|---|
| Heap do LVGL (`LV_MEM_SIZE`) | **512 KB** (1.024 até 09/08; 384 entre 09 e 10/08) |
| Dois framebuffers 800×480 RGB565 | 1.500 KB |
| **Sobra** | **~996 KB** para pilha, estáticos da aplicação e internos do LVGL |

O pico medido de uso do *pool* é 265 KB nas vinte telas, então os 512 KB têm
folga de quase o dobro. O número não é escolhido: sai do `heap.csv` que a
captura grava.

Cabe, mas sem folga confortável. Se apertar, a saída natural é pôr os
framebuffers na HyperRAM externa da DK2 via OctoSPI — o `LV_MEM_ADR` aceita
endereço fixo — em vez de encolher o heap.

### Compila no STM32CubeIDE (alvo H7 atual)?

```bash
./check-arm.sh        # so erros
./check-arm.sh -v     # avisos tambem
```

Checa sintaxe de todo `Core/Application` e `Core/Src` com o `arm-none-eabi` do
próprio CubeIDE. Responde em segundos, antes de commitar.

**Existe porque o simulador não prova nada sobre o firmware**: MinGW não vê os
headers da HAL, usa outra libc, e já aceitou como aviso o que o `arm-none-eabi`
trata como erro.

**Não substitui o build do CubeIDE**: `-fsyntax-only` não linka, então símbolo
que falta só aparece lá.

Ele também barra **nomes de arquivo duplicados**. O `.pro` globa a árvore e o
qmake nomeia o objeto pelo basename: dois fontes com o mesmo nome em pastas
diferentes colidem num só `.o`, o make avisa `overriding recipe` e **compila só
um** — o outro some do binário sem erro.

Hoje o único par é `vg_lite_matrix.c` na árvore do LVGL, e é inofensivo porque
`LV_USE_DRAW_VG_LITE` e `LV_USE_VG_LITE_THORVG` estão em 0 e os dois compilam
vazios. A guarda existe para o nosso código, e foi verificada duplicando um
arquivo de propósito: sai com código 1.

Três armadilhas que custaram tempo e estão resolvidas dentro do script:

- `-DMCU=stm32h7xx` não é enfeite. `commons.hpp` monta o include da HAL com
  `HAL_PATH(TARGET(MCU))`; sem valor, `-DMCU` vira `1` e ele procura `1_hal.h`.
- O caminho do toolchain tem a versão embutida e **muda a cada atualização do
  CubeIDE**. Se o script disser que não achou, é só esse caminho.

Estado em 09/08/2026: **sem erros de sintaxe**. Restam dois avisos de variável
não usada (`rtc.c`, `BQ27441.cpp`), anteriores a este trabalho.

> ⚠️ **O build completo do H7 não linka**, e isso é conhecido e aceito.
> `LV_MEM_SIZE` era 1 MB quando isto foi medido; com `LV_MEM_ADR = 0` o pool é
> um array estático em `.bss`, e no H743 o `.bss` cai em RAM_D1, que tem 512 KB.
> Medido na época: o objeto de `lv_mem_core_builtin.c` tinha 1.048.576 bytes de
> `.bss`,
> o dobro da região.
>
> Não vale corrigir dimensionando pelo H7 — ele deixou de ser alvo de gravação.
> O `check-arm.sh` continua útil como rede de sintaxe; o link só volta a fazer
> sentido quando existir o projeto U5.
>
> Os `subdir.mk` em `Debug/` também estão defasados (são do LVGL 9.2.2). O
> CubeIDE os regenera ao atualizar o projeto.

O projeto no CubeIDE descobre fontes por pasta (`Core`, `Drivers`), sem
exclusões por arquivo — então arquivo novo entra sozinho e arquivo apagado não
deixa referência pendurada. Foi conferido no `.cproject` depois da remoção das
telas do capnógrafo.

### Avisos do build do simulador

O build do Qt Creator sai com **muitos avisos e nenhum erro**. Quase todos são
`-Wunused-parameter` do **ThorVG e do `lv_tlsf`** — código de terceiro (SOUP),
não se mexe.

Do nosso código restam três, todos cosméticos e anteriores a este trabalho:
`power.c` e `screenTemplate.c` com `timer` não usado, e `beep(bool en)` em
`app.cpp`, cujo corpo é vazio fora do MCU.

O que **não** é ruído nesse log é o `overriding recipe` — ver acima.

### Mandar o simulador para alguém

```bash
# build Release (1,6 MB, sem o overlay de FPS)
qmake QtLvgl.pro -spec win32-g++ "CONFIG+=release" && mingw32-make -j8
# empacotar com o runtime do Qt
windeployqt --release --compiler-runtime --no-translations \
            --no-system-d3d-compiler --no-opengl-sw MetabolixM1.exe
```

Dá ~38 MB descompactado, 15,8 MB em ZIP. **O teste que importa é rodar com o
Qt fora do PATH, a partir de uma extração limpa** — só assim se prova que está
autocontido. Rodar da pasta de build não prova nada: ela acha as DLLs pelo PATH
do desenvolvedor.

Cuidado com uma armadilha ao verificar: rodar o `.exe` por baixo do `timeout` e
do `env` do MSYS com o PATH mutilado dá código 1 e zero telas, e **isso não é
defeito do programa** — são as ferramentas do MSYS que faltam. Chame o `.exe`
direto e passe caminhos no formato do Windows (`C:/dev/...`), que ele não
entende `/tmp`.

~~**Versão atual: `C:\dev\MetabolixM1_simulador_v1.0.2.zip`** — 15,8 MB,
38 MB descompactado. Verificado da cópia extraída, com o Qt fora do PATH:
navtest **286/286**, três capturas 23/23, nenhum `lv_assert.txt`.~~

**Versão atual: `C:\dev\MetabolixM1_simulador_v1.0.3.zip` (10/09/2026)** —
15,9 MB, 38 MB descompactado, `LEIA-ME.txt` em `Simulador/pacote/`. Verificado
da cópia extraída pelo Explorer, com o Qt fora do PATH: bateria **731/0** e
toque real do Windows 6 de 6 em todos os modos. Ver a seção do topo.

A 1.0.0 e a 1.0.1 continuam em `C:\dev\` e são anteriores ao trabalho de
10/08.

**Verifique com `MDCAP_EXAMS` apontando para um diretório vazio.** Foi assim
que apareceu que o teste de paginação dependia de exames que não criava: ele
falhava numa máquina sem histórico e — pior — o **número de verificações
mudava conforme o ambiente**, o que torna "206 ok" um número sem significado.
Agora o teste cria os 35 exames de que precisa e dá 206 nos dois casos.

O `LEIA-ME.txt` que acompanha o ZIP explica a navegação, o percurso completo, o
que olhar com atenção, e avisa sobre o SmartScreen. Recomenda **pedir capturas
em vez de desligar o Smart App Control**, que é irreversível.

### Teste de navegação

```bash
MDCAP_NAVTEST=C:/dev/nav.txt ./QtLvgl.exe
```

Percorre os caminhos de ida e volta entre as telas e escreve o resultado no
arquivo indicado; **sai com código 0 se tudo passou**, 1 se algo falhou.

Existe porque a captura não exercita navegação — ela abre cada tela por atalho
e fotografa. Os "Voltar" que caíam na tela errada passaram limpos por
compilação, captura e verificação ARM.

Na maior parte dos casos chama os mesmos loaders que os botões chamam. No caso
de finalizar exame ele **dispara o evento no botão real** (`lv_obj_send_event`),
o que também cobre o callback estar registrado — falha que já aconteceu neste
rodapé e que nada mais detecta.

**Não cobre** o widget estar no lugar certo nem receber o toque de fato. Cobre
a decisão de para onde ir, que é onde os erros estavam.

**Todo caso novo é verificado desfazendo a correção** e conferindo que o teste
sai com código 1. Um teste que nunca se viu falhar não é evidência de nada —
e isso já pegou um caso vazio aqui: a primeira versão do teste de calibração
chamava `lv_timer_handler()` quarenta vezes em rajada, o que leva microssegundos.
O timer da calibração tem período de 900 ms, nunca disparava, e o contador ficava
em zero pelo motivo errado. Passava com e sem a correção. Agora o teste dorme de
verdade entre as chamadas.

Ele roda depois do splash, dentro do `tick()`. No construtor não funciona: as
telas só passam a existir quando `SplashTask()` as inicializa, uma por tick, e
rodar antes disso trava sem dizer nada.

### Exercitar armazenamento e CSV

```bash
MDCAP_EXAMS=C:/dev/exames MDCAP_EXAM_CSV=C:/dev/out/exame.csv ./QtLvgl.exe
```

Grava um exame de 180 amostras, lista e exporta o CSV.

### Armadilha recorrente

Se o link falhar com "Permission denied" ou erro de `collect2`, **há uma
instância do simulador rodando** travando o `.exe`. Feche antes de recompilar.

---

## 3. Estado contra o escopo contratado

Itens conforme a proposta (`Orçamento Calorímetro Hospitalar (IHM).pdf`).
**Faltam 51 dias** para 30/09/2026 (contados de 10/08).

| Item | Estado | Falta |
|---|---|---|
| SW01 simulador LVGL + Qt | ✅ | — |
| SW02 telas de cadastro de paciente | ✅ | — |
| SW03 telas de calibração de sensores | ✅ duas telas | ligar no sensor real (depende de FW06) |
| SW04 telas de monitoramento | ✅ | — |
| SW05 telas de configurações | ✅ | — |
| SW06 telas de serviço | ✅ | — |
| FW01 integrar telas | ✅ | — |
| FW02 sistema de energia | 🟡 herdado | **bloqueado**: depende dos CIs da placa nova |
| FW03 alarmes normatizados | ✅ | só faltam os **valores** da planilha de ERU |
| FW04 armazenamento de exames | ✅ | — |
| FW05 exportação CSV via USB | ✅ | validar em pendrive real (FatFS) |
| FW06 comunicação com sensores | 🟡 camada pronta | falta só o parser RS-232 (depende do protocolo do MAG4) |
| FW07 aplicação principal | ✅ | — |

**SW03 são duas telas e vale não confundi-las.** A do `testFlow.c` é a
verificação dos três sensores antes de cada exame; a do `calCalib.c` guarda os
fatores da calibração periódica com gás de referência, que valem por semanas.
No código, `calibration*` é a primeira e `calFactors*` é a segunda — os nomes
já colidiram uma vez no link.

### O que dá para entregar sem depender de ninguém

**1. FW03 — alarmes. O motor está pronto** (`App/alarms.c`), escrito antes da
planilha de ERU porque o mecanismo que a IEC 60601-1-8 exige independe dos
limiares:

- Três prioridades, com pisca e rajada sonora distintos por nível.
- Alarme técnico (sensor mudo, sinal ruim, calibração vencida) separado do
  fisiológico, porque técnico invalida a leitura.
- Pausa de áudio de 120 s com **retorno automático**, e subida de prioridade
  **rearma** o áudio — silenciar um médio não pode calar o alto que vier depois.
- Sinalizador na StatusBar, o único elemento que o `guiShowPage` nunca esconde.
- Silenciar sem alarme não arma nada.

O som sai por `App/audio.c`, atrás de um backend trocável como o do
armazenamento. O `beep(bool)` do capnógrafo (PWM no TIM3) não servia: **o
STM32 aciona um DAC**, e a norma pede pulso com frequência definida — além de
que o ajuste de volume que já existe na tela é impossível de honrar com onda
quadrada liga/desliga. Falta o backend do dispositivo (DAC + DMA).

Os limites se ajustam em `gui/calAlarms.c` — mínimo e máximo por variável, com
liga/desliga independente, e um botão que carrega valores de partida.

**Os sugeridos não são limiares clínicos validados**, e a tela diz isso em
âmbar. Derivam das faixas de plausibilidade fisiológica que o código já usa;
existem para o sistema poder ser exercitado antes da planilha. Quem define os
valores de verdade é a equipe clínica — **é só isso que falta no FW03**.

Duas armadilhas resolvidas por baixo:

- **`resetSettings()` dava 0 e 120 a todas as variáveis**, incluindo as de
  calorimetria. Em mL/min isso é absurdo: um máximo de 120 para VO2 dispararia
  alarme com qualquer paciente vivo. Agora a fábrica já grava valores
  plausíveis, ainda desabilitados.
- **Mínimo e máximo não podem se cruzar.** Cruzados, toda leitura fica fora de
  faixa e o alarme não para — e o operador desligaria o alarme para calar, que
  é exatamente o que a norma quer evitar.

A tabela de sugestões mora em `App/alarms.c` e não na tela, para que o padrão
de fábrica e o botão "Carregar sugeridos" não possam discordar. Há um caso de
teste que confere isso.

**3. Relatório de SW e FW.** É entregável e ainda não foi começado. Boa parte
do conteúdo já está escrita nos comentários do código e neste arquivo, mas
precisa virar documento.

### O cronograma contra o prazo do bônus

Taxa da proposta: R$ 27.440 / 196 HH = **R$ 140/hora**.

O seu escopo vai de "Revisão de telas a ser implementadas" até "Relatório de
testes de HW e FW" — **158 HH, R$ 22.120**. Três dessas linhas são de hardware
(Montagem 16, Testes de HW 8, Revisão/Ajustes de HW 16 = 40 HH); se forem do
Ricardo, sobram **118 HH, R$ 16.520**.

| Linha do cronograma | HH | Quando | Estado |
|---|---|---|---|
| Revisão de telas a ser implementadas | 20 | set S1–S2 | ✅ feito |
| Dev. de telas em simulador (Qt) | 20 | set S3–S4 | ✅ feito e ultrapassado (10 telas) |
| Montagem de hardware (2 placas) | 16 | out S1–S2 | ⬜ sem placa |
| Testes de hardware | 8 | out S2 | ⬜ sem placa |
| Comunicação com periféricos da placa | 12 | out S3 | ⬜ sem placa |
| Integração com placa de sensores | 12 | out S4 | ⬜ sem MAG4 |
| Desenvolvimento da aplicação | 24 | nov S1–S2 | 🟡 FW04/05/07 feitos; **falta FW03** |
| Testes de integração / ajustes de FW | 24 | nov S3–S4 | ⬜ precisa de hardware |
| Revisão / ajustes de hardware | 16 | nov S4–dez S1 | ⬜ sem placa |
| Relatório de testes de HW e FW | 6 | dez S2 | ⬜ precisa dos testes |

**O conflito, dito com todas as letras:** pelo cronograma, só **40 das suas
158 HH** caem antes de 30/09 — e essas 40 estão feitas. As outras 118 estão
alocadas em outubro, novembro e dezembro, e dependem de placa fabricada e do
MAG4. Entregar "tudo até 30/09" não é questão de ritmo: é impossível enquanto
não houver hardware.

Duas leituras possíveis, e vale confirmar qual vale antes de setembro:

1. **O bônus se refere ao que estava previsto para setembro** — nesse caso já
   está cumprido, e convém registrar isso por escrito agora.
2. **O bônus se refere ao escopo inteiro** — nesse caso ele depende de terceiros
   entregarem a placa em agosto, o que não está no cronograma. Precisa
   renegociar prazo ou destravar a fabricação.

### O que dá para adiantar de outubro/novembro sem hardware

Das 118 HH travadas, estas **não** precisam de placa:

- **FW03 alarmes** (parte de "Desenvolvimento da aplicação", 24 HH) — o
  mecanismo normativo independe dos limiares.
- **SW06 telas de serviço** — versão, horas de uso, histórico, diagnóstico.
- **Boa parte do relatório** (6 HH) — o que é de projeto de SW/FW se escreve
  agora; só os resultados de teste esperam o hardware.

### Arquitetura de hardware (confirmada pelo Thiago em 09/08/2026)

- **O MAG4 faz só a leitura da parte de gases.** Comunicação por **RS-232**.
- **O STM32 controla o DAC** que aciona o alto-falante. O alarme sonoro é
  gerado pelo MCU, não por um buzzer com PWM — o que torna possível cumprir o
  perfil sonoro da IEC 60601-1-8 e honrar o ajuste de volume.

Costuras de hardware no código, hoje:

| Costura | Estado |
|---|---|
| Armazenamento (`examBackend_t`) | ✅ pronta — backend FatFS entra sem tocar acima |
| Áudio (`audioBackend_t`) | ✅ pronta — falta o backend DAC + DMA |
| Alarme técnico do driver (`alarmsSetCondition`) | ✅ pronta — é por aqui que o MAG4 reporta link caído |
| Sensores (`sensorBackend_t`) | ✅ pronta — falta o parser do quadro RS-232 |

Todas as quatro costuras estão prontas. Quando a placa chegar, cada uma é um
arquivo novo — nada acima delas muda.

A camada de sensores (`App/sensors.c`) faz mais que repassar valores:

- **Deriva RQ e REE** a partir de VO2/VCO2 (Weir abreviada). Ficam aqui e não
  na tela para que exista uma resposta só — tela, arquivo do exame e CSV
  precisam concordar sobre qual REE foi medido em cada instante.
- **Vigia o enlace**: silêncio acima de 3 s derruba e vira alarme de alta
  prioridade; abaixo disso, não. Alarme que dispara à toa é alarme que se
  aprende a ignorar.
- **Conta quadro perdido** pelo sequencial, sem derrubar o enlace — perder um
  entre dezenas é normal em serial. A contagem é o que a tela de serviço vai
  mostrar para flagrar cabo ruim antes de ele parar de vez.
- **Separa três coisas que pareciam uma**: enlace mudo, sensor acusando falha
  própria, e valor implausível.

### O que está travado em terceiros

- **FW02** depende dos CIs de carga/chaveamento da placa nova.
- **FW06** depende do Ricardo definir o protocolo do MAG4. **É o de maior
  risco**: se o MAG4 entregar dado bruto em vez de valor calculado, alguém
  precisa fazer detecção de ciclo, integração de fluxo, correção de Haldane e
  equação de Weir — e isso não cabe nas horas de "Desenvolvimento da aplicação".
  Ver seção 6.

**O aparelho pode ser percorrido inteiro no simulador**: cadastra → calibra →
monitora → grava → finaliza → lista → exporta CSV. Sem hardware.

---

## 4. Decisões tomadas e por quê

### LVGL, não TouchGFX

A proposta (SW01) especifica "simulador com LVGL e Qt" e o cronograma nomeia
"Dev. de telas em simulador (Qt)". Trocar descaracterizaria o contratado.

Fica em aberto experimentar TouchGFX **depois de setembro**, para comparação.

### LVGL 9.5.0

Migrado de 9.2.2 porque só a partir da 9.3 existe o backend NemaGFX para a GPU
do U5. Compilou de primeira; o contrato dos callbacks de fonte não mudou, então
o motor TrueType próprio sobreviveu.

`LV_NEMA_HAL_STM32` é opção de primeira classe — o HAL da ST já vem pronto. Para
ligar no U5, são três linhas comentadas no `lv_conf.h`.

### Ícones em bitmap A8, não vetor em execução

`lv_draw_sw_vector()` aloca um canvas ARGB8888 de **tela inteira** (1,46 MB)
para desenhar qualquer vetor, mesmo um ícone de 18 px. No U5G9 isso não cabe
junto com dois framebuffers.

Os SVGs Lucide de origem estão em `C:/dev/icons/` com o script de conversão.
Em A8 cada ícone custa 324 bytes, e a cor vem do estilo (recolorível).

### Cor comunica estado, nunca identidade

A tela antiga dava uma cor por parâmetro — VCO2 sempre vermelho. Isso queima o
sinal de alarme. Agora todos os valores são texto primário; vermelho e âmbar
ficam reservados a fora-de-faixa e falha.

### Binário para guardar, CSV para exportar

CSV em pt-BR: separador `;` e vírgula decimal, porque é num Excel em português
que o médico vai abrir.

**Os rótulos do CSV ficam em português fixo, e não seguem o idioma do
aparelho** (decidido em 14/08/2026, quando a varredura de tradução os
encontrou). O CSV não é tela: é formato de arquivo. Se os cabeçalhos mudassem
com o idioma, a mesma planilha ou script que lê `Paciente` pararia de funcionar
quando alguém trocasse o idioma no menu, e dois exames do mesmo serviço sairiam
com esquemas diferentes — sem nada no arquivo explicando por quê.

O comentário em `examStore.c`, sobre o bloco de metadados, diz o mesmo e aponta
para cá. **Não é esquecimento de tradução; é escolha.**

### Licenças de terceiros ficam na forma original

Decidido em 14/08/2026. O texto BSD/MIT/Unlicense em `calLicenses.c` **não é
traduzido**, e a decisão não vem de norma de equipamento: vem da licença.

O BSD-3 exige *reproduzir* o aviso, a lista de condições e o disclaimer; o MIT
exige que o aviso *seja incluído* em todas as cópias. O verbo é reproduzir — um
texto traduzido já não é aquele aviso. E os blocos de isenção estão em caixa
alta de propósito: a conspicuidade faz parte do que foi concedido.

Do lado normativo, nada empurra na direção contrária. A **IEC 62304** trata
software de terceiros como SOUP e cobra identificação — nome, versão,
fabricante — no dossiê, que é o que o cabeçalho do arquivo já amarra; não trata
do idioma do aviso na tela. Exigência de idioma, nas normas de uso e rotulagem,
recai sobre instrução de operação e informação de segurança, e aviso de
copyright não é nem uma coisa nem outra.

> ⚠️ **Isto é leitura de engenharia, não parecer regulatório.** Está na lista
> da qualidade (seção 6) para confirmação de quem responde por ela. Se vier
> exigência em contrário, o caminho é **acrescentar** tradução de cortesia ao
> lado do original — nunca substituir.

**Sobra um item pequeno, e é nosso, não das licenças:** a linha de introdução
(`calLicenses.c:30`) é bilíngue à mão — português e inglês na mesma string — e
não tem espanhol. Diferente do corpo das licenças, essa frase é texto do
produto e poderia entrar no `i18n`. Ficou como está por ora.

### Intervalo entre amostras é configuração do exame, congelada no início

**Decisão provisória de produto, 14/08/2026.** O dropdown 10/30/60 s deve
funcionar de ponta a ponta, e o intervalo é lido uma vez no início da gravação
e mantido até o fim — mudar o ajuste durante um exame não altera o exame em
andamento.

Ficaram **fora deste escopo**, como pendências próprias: a persistência das
configurações após reboot (**feita depois, em 14/08** — seção 6-sexies) e a
investigação do `averageIntervalMin` (**segue aberta**). A legenda
de armazenamento, que hoje erra o espaço por 2×, deve ser corrigida.

O detalhamento — cadeia de dependências, impacto ponto a ponto, compatibilidade
e matriz de testes — está na **seção 6-quinquies**, e a decisão está transcrita
lá na íntegra. **A implementação ainda não começou.**

---

## 5. Memória do U5G9 (verificado no datasheet)

**3.008 KB de SRAM contígua**, de `0x2000_0000` a `0x202F_0000`, sem lacuna:

| Banco | Base | Tamanho |
|---|---|---|
| SRAM1 | `0x2000_0000` | 768 KB |
| SRAM2 | `0x200C_0000` | 64 KB |
| SRAM3 | `0x200D_0000` | 832 KB |
| SRAM5 | `0x201A_0000` | 832 KB |
| SRAM6 | `0x2027_0000` | 512 KB |

O SRAM4 (16 KB) é do domínio SmartRun, fora dessa faixa.

**Orçamento:** dois framebuffers 800×480 RGB565 = 1.500 KB. Sobram ~1.500 KB
para heap do LVGL, pilha e aplicação. `LV_MEM_SIZE` está em **512 KB**, medido
pelo pico real de **265 KB** nas vinte telas (ver a análise de memória mais
acima).

Isso também significa que o `TREND_POINTS 60` do `calorimeter.c` **pode crescer**
— foi dimensionado sob a pressão de memória do H7, restrição que não existe mais.

---

## 5-bis. Armazenamento para o exame contínuo (levantado em 18/08/2026)

Pergunta do Thiago: com exame de dias, a flash externa por OctoSPI passa a ser
necessária? **Sim** — e os números dizem mais que isso.

### Quanto ocupa um exame contínuo

Calculado com os tamanhos reais do formato v2 (`examSample_t` 44 B, cabeçalho
104 B, área de notas 256 × 64 B = 16,1 KB fixos por exame):

| Intervalo | Por dia | 4 dias | 7 dias | 14 dias |
|---|---|---|---|---|
| 10 s | 371 KB | **1,47 MB** | 2,55 MB | 5,09 MB |
| 30 s | 124 KB | 0,50 MB | 0,86 MB | 1,71 MB |
| 60 s | 62 KB | 0,26 MB | 0,44 MB | 0,86 MB |
| 5 min | 12 KB | 0,06 MB | 0,10 MB | 0,18 MB |

**Um único exame de 4 dias a 10 s ocupa 1,47 MB.** A flash interna do U5G9
também precisa caber o firmware com LVGL, fontes e aplicação — não sobra espaço
para histórico nenhum. A memória externa deixa de ser otimização e vira
requisito.

> A capacidade exata da flash interna do U5G9 **ainda não foi conferida no
> datasheet** como a SRAM foi (seção 5). Antes de fechar a conta, fazer a mesma
> verificação — o número de cabeça não vale aqui.

### A decisão mais barata não é de eletrônica

| Capacidade | Exames de 4 dias a 10 s | a 60 s |
|---|---|---|
| 8 MB | 5 | 31 |
| 16 MB | 10 | 62 |
| 32 MB | 21 | 124 |
| 64 MB | 43 | 248 |

**Ir de 10 s para 60 s corta o armazenamento por seis** e muda a resposta por
uma ordem de grandeza. E é decisão clínica, não de hardware: para *tendência de
dias*, resolução de 10 segundos é quase certamente mais fina que a pergunta que
se quer responder. **Essa decisão vem antes da escolha da memória**, porque
decide se o problema é de 8 MB ou de 64 MB.

### O que a gravação de hoje impõe à peça escolhida

O cabeçalho é reescrito a cada 60 amostras, no deslocamento 0. Numa **NOR** isso
significa apagar o setor que contém o começo do arquivo: a 10 s, uma vez a cada
10 minutos, ou ~576 apagamentos do mesmo setor por exame de 4 dias. Com ~100 mil
ciclos por setor, é da ordem de **170 exames até aquele setor específico se
gastar** — com o resto do chip praticamente novo.

> **Isto é um botão, não um redesenho.** A recuperação pelo tamanho do arquivo
> já torna o flush periódico *opcional*: numa NOR crua basta subir muito o
> `EXAM_FLUSH_SAMPLES`, ou desligá-lo, que o exame continua legível depois de
> uma queda. O flush é o caminho normal; quem garante a leitura é o tamanho.

Em **eMMC ou SD** o problema não existe: o nivelamento de desgaste e o ECC são
internos à peça.

### As duas famílias, e o que decide entre elas

| | NOR por OctoSPI | eMMC / SD por SDMMC |
|---|---|---|
| Capacidade típica | 8–32 MB | GB, folga sobrando |
| Desgaste | do projeto (ver acima), ou LittleFS | interno à peça |
| Sistema de arquivos | LittleFS, ou uso estritamente sequencial | FatFS — **já é o previsto** em `examBackend_t` |
| Conector | nenhum, soldado | eMMC solda; SD tem conector |
| Saída do dado | continua pelo pendrive | cartão removível resolve sozinho |
| Contra | precisa pensar desgaste | cartão removível com dado de paciente é questão de privacidade e de regulatório; conector é item de confiabilidade |

**A arquitetura já absorve a escolha:** `examBackend_t` é tabela de funções, e a
porta é um arquivo só. Isso foi desenhado antes e continua valendo — nada acima
dessa struct sabe se há FatFS, LittleFS ou pendrive.

**Uma cautela de barramento:** o OctoSPI é também por onde entraria PSRAM
externa, se um dia os framebuffers saírem do chip. Se flash e PSRAM forem as
duas para OctoSPI, confirmar que há duas instâncias disponíveis (OCTOSPI1/2) ou
que a multiplexação é aceitável — o display é o outro grande consumidor.

### O que falta decidir para fechar

1. **Retenção**: quantos exames precisam ficar no aparelho? É o que dimensiona a
   peça, e é decisão de produto, não de firmware.
2. **Intervalo de amostragem do modo contínuo** — ver acima, muda tudo por 6×.
3. **Por onde o dado sai**: pendrive, cartão, rede.

---

## 6. Perguntas em aberto (dependem de terceiros)

### Para o Ricardo (hardware)

1. **O MAG4 entrega valores calculados ou dados brutos?** Se bruto, alguém
   precisa fazer detecção de ciclo respiratório, integração de fluxo, correção
   de Haldane e equação de Weir — **isso não existe no código e não cabe nas
   24 HH de "Desenvolvimento da aplicação"**. Argumento: deveria ficar no
   Nordic, que está junto dos sensores.
   > ✍️ **Desde 17/08/2026 esta pergunta virou documento para preencher:
   > `ESPEC_INTERFACE_MAG4.md`.** Estava formulada como uma linha e não voltava;
   > virou nove seções com campos, incluindo unidade de cada grandeza, cadência,
   > sequencial, indicação de falha e os casos ruins. Pergunta aberta espera;
   > especificação com campos volta preenchida. **As seções 1 e 2 são as que
   > bloqueiam** — o resto pode vir depois.
2. **RS-232 direto entre Nordic e U5, sem FTDI.** O FTDI era para falar com PC;
   entre dois MCUs seria UART→USB→UART. E o driver host de FTDI não existe na
   biblioteca da ST, seria trabalho de risco. Também libera o único controlador
   USB OTG para o pendrive.
3. **Memória externa: escolha por robustez, não capacidade.** SD/eMMC permite
   reusar o mesmo FatFS do pendrive.
   > ⚠️ **NÚMEROS CORRIGIDOS EM 14/08/2026 — a versão anterior desta pergunta
   > estava errada e pode já ter sido enviada.** Dizia "um exame de 60 min ocupa
   > 8 KB; 2 Mbit guardam mais de 200 exames". O correto: **15,6 KiB** por hora a
   > 10 s (360 amostras de 44 B + 104 de cabeçalho), e **2 Mbit são 256 KiB, que
   > comportam 16 exames de uma hora**, não 200. Os 200 só fecham com 2 MB*yte*
   > (132 exames) — provável troca de bit por byte, somada ao erro de 2× no
   > tamanho do exame.
   >
   > **E a conta mudou de novo em 14/08:** com o intervalo de amostragem agora
   > configurável, uma hora ocupa 15,6 KiB a 10 s, **5,3 KiB a 30 s e 2,7 KiB a
   > 60 s**. O requisito depende do intervalo que a clínica adotar — ver a
   > pergunta 6 desta seção. Dimensionar pelo pior caso (10 s) é o seguro.
4. **Persistência de configuração e calibração — onde mora?** Hoje nada
   sobrevive ao reinício (ver seção 6-sexies). Os fatores de calibração
   precisam de meio durável que resista à troca da bateria de célula; os
   ajustes de conforto cabem nos registradores de backup do RTC, que já existem
   porque o RTC tem VBAT. **Há FRAM/EEPROM previsto na placa, ou a calibração
   vai para a mesma memória dos exames?**
5. **Isolamento galvânico** na linha serial entre os módulos (IEC 60601-1).

### Para a equipe clínica

5. **As colunas do CSV servem?** Há um arquivo real gerado para mostrar.
6. **Taxa de amostragem de 10 s está boa?**
7. **Faixas de alarme** — a planilha `ERU_Minimas_Calorimetro_UTI.xlsx` nunca
   chegou. Sem ela não dá para definir limiares clínicos.

### Para a qualidade

8. **Norma de alarmes** (IEC 60601-1-8?) — prioridades e sinalização.
9. **LVGL como SOUP** sob IEC 62304 — justificativa e versão congelada.
10. **Idioma dos avisos de licença de terceiros.** A engenharia decidiu manter
    BSD/MIT/Unlicense na forma original, em inglês, porque as próprias licenças
    exigem *reproduzir* o aviso e o disclaimer (ver seção 4). Confirmar que
    nenhuma exigência de rotulagem aplicável obriga tradução do aviso — a
    leitura da engenharia é que a exigência de idioma alcança instrução de
    operação e informação de segurança, não aviso de copyright. **Se obrigar,
    acrescentar tradução ao lado do original, nunca substituir.**
11. **Licença da fonte Ubuntu (UFL 1.0)** — *engenharia feita, confirmar a
    forma*. A fonte embutida no firmware é a Ubuntu Regular 0.83, da
    Canonical. Em 21/08/2026 o texto oficial da UFL 1.0 passou a ser exibido
    na tela de Licenças, íntegro e verbatim (conferido por MD5 contra o
    arquivo da Canonical). Falta só a confirmação regulatória de que exibir
    na tela satisfaz a cláusula 1 — a leitura da engenharia é que sim, porque
    a cláusula aceita cabeçalho legível desde que o usuário consiga ver, e a
    captura `33-licencas-fim.png` mostra o texto lido até o fim.
12. 🔴 **Nome da fonte modificada (UFL, cláusula 2).** A fonte embutida é uma
    *Modified Version* da Ubuntu — recortada e com 50 glifos do Latin
    Extended-A substituídos por ícones — e ainda se identifica como
    `Ubuntu Regular`. A cláusula 2 exige renomear nos dois cenários que
    prevê. Decidir se o caso é 2(b) (renomear evitando o nome original) ou
    2(c) (manter e acrescentar, na forma `Ubuntu derivative X`), e qual nome
    usar. Conferido em 21/08/2026 contra a `ubuntu-font-family-0.83` oficial.
13. **Numeração de versão do firmware.** Continua `1.0.0` desde o início.
    Definir de quem é o controle da numeração de release — qualidade
    (registro de projeto) ou engenharia — antes da primeira emissão formal.

---

## 6-bis. Revisão de firmware (11/08/2026) — LEIA ANTES DE IR PARA O HARDWARE

Revisão de leitura do caminho crítico `main → HAL → LVGL → flush → LTDC`.
**Nada aqui foi executado**: o H7 não linka e o simulador não tem nenhuma
dessas peças. São achados de código com arquivo e linha.

### 🔴 Corrupção de memória: LVGL chamado de dentro de interrupção

`Core/Src/main.c:346` e `:358`, dentro de `HAL_GPIO_EXTI_Callback()`:

```c
case BT_SILENT_Pin: silent(); break;   /* -> App/app.cpp:265 */
...
powerOff();                            /* -> App/gui/power.c:47 */
```

`silent()` chama `lv_label_set_text()` — que aloca no pool TLSF.
`powerOff()` chama `lv_obj_add_flag`, `lv_obj_remove_flag`, `lv_timer_reset` e
`lv_timer_resume` — que mexem na **lista de timers que `lv_timer_handler()`
está percorrendo** no laço principal.

**LVGL não é reentrante.** Apertar silenciar ou energia enquanto o laço
desenha corrompe o alocador ou a lista. O sintoma no MCU é travar sem crash,
porque `LV_ASSERT_HANDLER` é `while(1)` lá.

**O simulador não pode ver isto: ele não tem ISR.**

Correção: a ISR marca uma flag `volatile`; o laço principal age.

### 🔴 `keypad` compartilhado com ISR sem `volatile`

`Core/Src/main.c:69` — `uint8_t keypad = 0;` é escrito na EXTI e lido em
`keypad_read()`. Sem `volatile`, com otimização o compilador pode manter o
valor em registrador. **O projeto compila em `-O0`, o que esconde o defeito** —
ele aparece quando alguém ligar `-O2`.

### 🟠 Não existe `MPU_Config()` no projeto

Confirmado por varredura: nenhum `HAL_MPU_ConfigRegion` em `Core/`.

Sem MPU, `0xC0000000` (os framebuffers) cai na região que o ARMv7-M mapeia por
padrão como **Device memory**: sem cache, sem write-combining, e **acesso não
alinhado gera UsageFault**.

**Isto é provavelmente o gargalo real da IHM**, e não o que o
`PERFORMANCE_REPORT_IHM.md` supõe. Também é o que bloqueia as duas saídas: sem
MPU, ligar cache corrompe e não ligar é lento.

### 🟠 Caches desligadas num Cortex-M7

`Core/Src/main.c:96-99`. O comentário atribui as falhas pretas ao underrun da
FIFO do LTDC. **Explicação alternativa mais provável:** ligar cache sem MPU
deixa o framebuffer cacheável e o LTDC lê dados velhos. O experimento certo é
MPU primeiro, cache depois.

### 🟠 `MX_LTDC_Init()` antes de `MX_FMC_Init()`

`Core/Src/main.c:124` vs `:128`. O LTDC é configurado com
`FBStartAdress = 0xC0000000` (`Core/Src/ltdc.c:71`) e habilitado **antes** de a
SDRAM existir. Varre memória sem controlador por alguns ms.

### 🟠 Troca de framebuffer com reload imediato

`Core/Src/main.c:281-282`:

```c
HAL_LTDC_SetAddress(&hltdc, (uint32_t)px_map, 0);
__HAL_LTDC_RELOAD_CONFIG(&hltdc);   /* SRCR |= IMR — IMEDIATO */
lv_display_flush_ready(disp);       /* libera o LVGL na hora */
```

`IMR` troca o endereço **no meio da varredura** → tearing. O correto é
`__HAL_LTDC_VERTICAL_BLANKING_RELOAD_CONFIG` e chamar `flush_ready` na IRQ de
fim de reload. Como está, o LVGL pode desenhar num buffer que o LTDC ainda lê.

### 🟠 Sem watchdog, e `Error_Handler` trava com IRQ desabilitada

`Core/Src/main.c:384-392`. Não há IWDG/WWDG no `.ioc`. Num equipamento médico,
qualquer erro de HAL deixa o aparelho morto sem recuperação. `assert_failed()`
(`:403`) está vazio.

### 🟠 Memória: 480 KB de RAM interna ociosa enquanto o link falha

`STM32H743ZITX_FLASH.ld:44-52`: RAM_D1 512 K, **DTCM 128 K, RAM_D2 288 K e
RAM_D3 64 K sem uso**. Tudo (pool do LVGL, `.bss`, pilha) está em RAM_D1, e por
isso `LV_MEM_SIZE` de 512 KB não cabe. `_Min_Stack_Size` é **1 KB**.

### 🟡 Menores, com evidência

| Onde | Problema |
|---|---|
| `FT5xx6.c:47` | `dev_touch_init()` (com `HAL_Delay(10)`) chamado de dentro do callback do LVGL |
| `FT5xx6.c:38` | `HAL_TIMEOUT` não tratado; só `HAL_ERROR` |
| `main.c:348-372` | Botão de energia compara `HAL_GetTick()` com prazo somado — inverte no rollover de 49,7 dias |
| `main.c:190` | `idle_ms` limitado a 5 mantém o laço a ≥200 Hz |
| `App/sensors.c:9` | Camada de aquisição inclui `gui/calorimeter.h` — inversão de camada |
| `App/examFlow.c:9-10` | Máquina de estados inclui dois cabeçalhos de GUI |

### O que NÃO foi possível confirmar

Exige hardware ou o link do H7 funcionando:

- se o caminho DMA2D do LVGL é de fato exercitado (`LV_USE_DRAW_DMA2D=1`, mas
  nenhum código próprio chama `HAL_DMA2D_*`);
- se há acesso não alinhado ao framebuffer (viraria UsageFault em Device
  memory);
- se a sincronia dos dois buffers em `LV_DISPLAY_RENDER_MODE_DIRECT` está
  correta (sintoma seria fantasma ao trocar de tela);
- o nível de otimização real do build do CubeIDE.

### Ordem sugerida, antes de tocar no U5

1. Tirar LVGL das ISRs — único achado de corrupção.
2. `volatile` em `keypad`.
3. `MX_FMC_Init()` antes de `MX_LTDC_Init()`.
4. Escrever `MPU_Config()` — destrava desempenho **e** a possibilidade de cache.
5. Reload em VBLANK + `flush_ready` na IRQ.
6. Watchdog e `Error_Handler` que reinicia.
7. Distribuir memória entre RAM_D1/D2/DTCM — resolve o link.

**Os defeitos 1 a 6 migram junto para o U5 se não forem corrigidos antes**: são
erros de concorrência e de configuração, independentes do chip.

> ⚠️ **Correção de 11/08/2026.** Esta seção afirmava que "o acoplamento ao H743
> está concentrado em `Core/Src/*` e em seis linhas do `flush_cb`". **Isso é
> falso** — a varredura da camada de aplicação encontrou três arquivos de
> aplicação chamando HAL direto. Ver "6-ter. Preparação para o U5G9".

---

## 6-ter. Preparação para o U5G9 (11/08/2026)

O H743 saiu de cena: não há mais placa para gravar. **Nada de fazer o H7 linkar,
medir FPS nele ou implementar MPU/cache nele.** O objetivo passou a ser chegar
ao U5 com a aplicação intacta e o hardware isolado.

### O vazamento de plataforma que a análise anterior não viu

Três arquivos **de aplicação** chamam HAL diretamente:

| Arquivo | Camada | O que chama |
|---|---|---|
| **`App/gui/power.c`** | **GUI** | `HAL_PWR_EnterSTANDBYMode`, `HAL_SDRAM_MspDeInit`, `HAL_LTDC_MspDeInit`, `HAL_PWREx_EnableWakeUpPin`, `HAL_SuspendTick`, MspDeInit de UART/TIM/I2C |
| `App/app.cpp` | Aplicação | `HAL_GPIO_WritePin`, `HAL_TIM_PWM_Start/Stop`, `__HAL_TIM_MOE_ENABLE`; instancia `Rtc(&hrtc)`, `SensorSpo2(&huart4)`, `SensorEtCO2(&huart7)` |
| `App/powerManager.cpp` | Aplicação | `HAL_Delay`, `HAL_GPIO_WritePin`, `hi2c4` |

**`gui/power.c` é o pior caso do repositório:** um arquivo de TELA desliga o
SoC, desconfigura LTDC e SDRAM e arma o pino de wakeup. **É a única tela que não
vai para o U5.** Enquanto ele estiver assim, dizer "as telas são portáveis" é
falso.

Achado junto: `app.cpp` ainda instancia `SensorSpo2` e `SensorEtCO2` presos a
`huart4`/`huart7` — **sensores do capnógrafo**, que o calorímetro não usa.
Dependências mortas arrastando periféricos do H7.

### O costado de troca de plataforma já existe

`Core/Application/Drivers/Drivers.hpp` usa `__has_include`, e
`QtLvgl/Drivers/Rtc/Rtc.hpp` sombreia o driver real pela ordem do include-path.
**É esse o mecanismo em que o backend do U5 entra, e ele já está provado pelo
simulador.** Não precisa inventar arquitetura nova.

Também já existem vtables para sensores (`sensorBackend_t`), armazenamento
(`examBackend_t`) e áudio (`audioBackend_t`). **Faltam para display, energia e
toque.**

### Classificação

| Grupo | Portabilidade | Ação |
|---|---|---|
| `examFlow`, `examStore`, `examResults`, `sensors`, `alarms`, `audio`, `calibration`, `predicted`, `patientArchive`, `i18n`, 22 telas, fontes, `QtLvgl/` | **A — direto** | preservar |
| `lv_conf.h`, `Devices/FT5xx6`, `Devices/BQ*`, `commons.hpp`, `Drivers.hpp` | **B — pequenas alterações** | adaptar |
| `Core/Src/*`, `.ld`, `.ioc`, startup, `flush_cb` + indev (~40 linhas de `main.c`), `Devices/EtCO2`, `Devices/Spo2` | **C — substituir** | regerar / remover |
| **`gui/power.c`**, trecho de backlight de `app.cpp`, `powerManager.cpp` | **D — abstrair ANTES** | criar backend |

### O que corrigir agora (independe do H743)

1. **LVGL fora de ISR** — `EXTI → flag volatile → laço → LVGL`. A correção é a
   mesma em qualquer MCU. **Antes da migração**, senão o defeito é depurado no
   meio do bring-up, quando tudo é suspeito.
2. **`volatile`** nos dados compartilhados com ISR.
3. **`sensors.c` → `gui/calorimeter.h`**: depende de UMA função,
   `calorimeterSignalOk()`. Meia hora, e tira a aquisição de dentro do LVGL.
4. **`gui/power.c`**: extrair para um backend de energia.
5. **Remover `EtCO2` e `Spo2`**, mortos desde o capnógrafo.

**Não vale inverter `examFlow.c` → GUI agora.** Ele chama `loadXScreen()`, que é
navegação e não hardware; a máquina de estados legitimamente decide para onde
ir. O ganho é estético e o risco é mexer no arquivo que mais defeitos teve.

### Dívida do H743: o que reaparece no U5

Sete dos nove itens **não são problemas do H7 — são decisões de arquitetura
ainda não tomadas**, e voltam iguais:

| Item | Volta no U5? |
|---|---|
| MPU | **sim** — CPU e NeoChrom compartilham o framebuffer |
| Cache | **sim** — o M33 tem cache; coerência com GPU2D é o mesmo problema |
| Dimensionar `LV_MEM_SIZE` vs RAM | **sim** — a conta é outra, o método é o mesmo |
| LTDC com reload em VBLANK | **sim** — o U5G9 também tem LTDC |
| Release `-O2` | **sim** — criar no primeiro commit do U5 |
| Watchdog e `Error_Handler` | **sim** — equipamento médico |
| SDRAM externa, DMA2D | não — SRAM interna e NeoChrom |

### Abstração mínima de display (proposta, NÃO implementada)

```c
typedef struct {
    void   (*init)(void);
    void * (*framebuffer)(uint8_t index);
    uint8_t(*buffer_count)(void);
    void   (*present)(void * fb);      /* troca em VBLANK */
    bool   (*present_done)(void);
} displayBackend_t;
```

**Sem `wait_vblank()` bloqueante:** no U5 o `flush_ready` deve vir da
interrupção. Espera ocupada no laço desperdiça exatamente o que o acelerador
economiza.

### Memória gráfica no U5G9

1.536 KB de framebuffers + ~300 KB de pool + ~40 KB de estáticos ≈ **1,9 MB de
3,0 MB**. Cabe, com folga para um terceiro buffer se o tearing exigir.

**A confirmar no datasheet antes de decidir:** se o NeoChrom tem restrição de
banco de SRAM, e se o GFXMMU é obrigatório para layout linear.

### NeoChrom / NemaGFX — o que muda

Liga-se por `lv_conf.h` (`LV_USE_NEMA_GFX` + `LV_NEMA_HAL_STM32`), **sem mexer
em código de tela**. Acelera preenchimento, blit, blend, escala e rotação — o
conjunto do DMA2D mais transformações. Continuam na CPU: layout, medida de
texto, áreas sujas e a rasterização de glifos.

**O ponto novo, que não tem equivalente hoje:** esperar o fim da fila do GPU
antes de apresentar o buffer.

Manter **RGB565** e o modo `DIRECT` com dois buffers: muda o driver, não o
modelo.

### Contrato entre aplicação e plataforma

1. Aplicação e GUI nunca chamam HAL. *(violada: `app.cpp`, `gui/power.c`, `powerManager.cpp`)*
2. Aplicação nunca conhece endereço físico. *(respeitada)*
3. Aplicação nunca conhece LTDC/DMA2D/NeoChrom. *(violada: `gui/power.c`)*
4. **ISR não chama LVGL.** *(violada)*
5. Todo periférico entra por backend com vtable. *(falta display, energia, toque)*

### Ordem do bring-up, quando o U5 chegar

`.ioc` novo → clock → GPIO → **watchdog e Release `-O2` desde o primeiro
commit** → SRAM → LTDC (fundo sólido) → framebuffer (gradiente pela CPU) →
backlight → **primeiro pixel** → LVGL → primeiro widget → touch → NeoChrom →
aplicação → só então performance.

**Sem pular etapa.** Otimizar antes de o pipeline básico funcionar é depurar
duas coisas ao mesmo tempo.

Falhas prováveis por etapa: LTDC = timing do painel; primeiro pixel = ordem de
bytes RGB565; LVGL = pool mal dimensionado (`LV_ASSERT` mudo — **levar o handler
que grava arquivo e linha, que o simulador já tem**); touch = eixos invertidos;
NeoChrom = coerência de cache.

---

## 6-quater. `time(NULL)` devolve −1 no firmware — **CONFIRMADO** (11/08/2026)

Auditoria adversarial dedicada. **Nada foi executado no alvo** — o veredito é
por construção, com todos os elos verificáveis no repositório ou na
documentação do toolchain.

### A cadeia

| Elo | Onde se verifica | Tipo |
|---|---|---|
| O link usa `--specs=nano.specs` **e `--specs=nosys.specs`** | `MDCAP_FW/Debug/makefile` | **fato no repo** |
| `nosys.specs` traz `-lnosys`, cujo `_gettimeofday` faz `errno = ENOSYS; return -1` | biblioteca do toolchain | documentação |
| `Core/Src/syscalls.c` implementa 15 syscalls e **não implementa `_gettimeofday`** | leitura do arquivo | **fato no repo** |
| `_gettimeofday` não existe em nenhum lugar de `Core/` nem `Drivers/` | grep repo-wide: **zero ocorrências** | **fato no repo** |
| `time()` da newlib devolve `(time_t)-1` quando `_gettimeofday` falha | `libc/time/time.c` | inferência de alta confiança |

**Quatro tentativas de refutação, todas falharam:** não há `__wrap_time`; a
especificação é `nosys` e não `rdimon` (que teria semihosting); `nano.specs` só
troca o tamanho da libc e não os syscalls; e não existe implementação
alternativa em nenhum objeto do projeto.

> **Veredito: CONFIRMADO.** No firmware ARM, `time(NULL)` devolve `(time_t)-1`.
> Não foi provado por execução — o H7 não linka e o usuário determinou que não
> se tente fazê-lo linkar. Foi provado pela ausência do único símbolo que
> poderia fazer a função funcionar.

### O que **não** está quebrado — a distinção que importa

`time()` e `rtc.get_time()` são **fontes diferentes**. Só a primeira está
quebrada. Isso explica por que ninguém percebeu:

| Caminho | Usa `time()`? | Situação |
|---|---|---|
| Relógio da barra de status (`app.cpp:114`) | **não** — `strftime` sobre `rtc.get_time()` | ✅ hora certa na tela |
| Ajustar data/hora (`general.c:401`) | **não** — `mktime` só usa os campos da struct | ✅ funciona |
| `localtime_r` em `examList.c:543`, `calPatients.c:55`, `calCalib.c:166`, `calService.c:268` | **não** — convertem um epoch já gravado | ✅ corretos *se* o epoch for correto |

**Consequência perversa: o relógio da tela mostra a hora certa enquanto o exame
é gravado com data errada.** Não há sintoma que aponte para o defeito.

### Os cinco pontos efetivamente afetados

| # | Local | Efeito com `time_t == −1` |
|---|---|---|
| 1 | `examFlow.c:107` — `examStoreBegin((uint32_t)time(NULL), …)` | **`startEpoch` = `0xFFFFFFFF`** |
| 2 | `testFlow.c:623` — `calLastEpoch = (uint32_t)time(NULL)` | "última calibração" com a mesma data falsa |
| 3 | `calService.c:286` — `bootEpoch = (uint32_t)time(NULL)` | `0xFFFFFFFF` |
| 4 | `calService.c:255` — uptime `(uint32_t)(time(NULL) − (time_t)bootEpoch)` | **0 sempre** — parece "acabou de ligar", não parece defeito |
| 5 | `predicted.c:67` — `patientAgeYears()` | `localtime(−1)` → 1969 → idade negativa → a guarda `if(age < 0 …) return 0` pega → **"predito indisponível"** em Harris-Benedict, Mifflin, Schofield e WHO. ESPEN e Owen continuam (não usam idade) |

Só o item 5 falha de forma **visível e honesta**, e por acidente: a guarda
escrita contra data de nascimento inválida protege também contra isto.

### O risco específico: `0xFFFFFFFF` não parece defeito, parece 2106

`(uint32_t)(−1)` = **4 294 967 295** → epoch de **07/02/2106**.

Este é o ponto mais grave do achado. O cast para `uint32_t` transforma um valor
de erro reconhecível (`−1`) numa **data plausível**. A lista de exames não
mostra "inválido" nem "1970": mostra **07/02/2106**, um carimbo com dia, mês e
ano bem formados, que atravessa o CRC do cabeçalho e vai para o CSV exportado.

Num equipamento médico, **um exame é um registro**. Data errada em registro de
paciente não é defeito cosmético.

### Por que o simulador mascara o problema

`QtLvgl/Drivers/Rtc/Rtc.hpp` é um stub que usa o relógio do PC. No simulador o
`time(NULL)` do host funciona normalmente, então **as 286 verificações passam e
as 23 capturas saem com datas corretas**. O instrumento não pode ver este
defeito — ele existe apenas do lado do link do ARM.

Mais um caso do padrão já registrado em "O que esses números NÃO cobrem".

### Decisão: **não** implementar `_gettimeofday`

A correção mais barata seria escrever `_gettimeofday()` em `syscalls.c` lendo o
RTC — `time()` voltaria a funcionar sem tocar em nenhum dos cinco pontos.
**Descartada**, por dois motivos:

1. Mantém a aplicação dependendo da libc para uma informação que o aparelho tem
   em hardware.
2. Esconde a dependência num arquivo **gerado pelo CubeMX, que é regravado a
   cada regeneração do `.ioc`** — exatamente o que vai acontecer na migração
   para o U5. Trocaria um defeito silencioso por outro, com prazo marcado.

### Direção adotada: centralizar o epoch na camada de aplicação

`app.cpp` já é o dono do objeto `Rtc` e já expõe `appGetDateTime(struct tm *)`.
A intenção é acrescentar ali **uma única função** que devolva o epoch, e
substituir os cinco `time(NULL)` por ela — sem espalhar dependência de RTC pela
aplicação e sem criar abstração nova.

A escolha entre obter esse epoch via `mktime()` ou por conversão explícita está
analisada logo abaixo.

**Estado: analisado, não implementado.** Nenhum código alterado.

### Prioridade

Sobe para **fazer agora, no simulador**, junto com "LVGL fora de ISR". Motivo:
se o U5 chegar com este defeito, os primeiros exames de bring-up nascem datados
de 2106, ninguém percebe porque o relógio da tela está certo, e a suspeita vai
recair sobre o RTC novo — que estará funcionando.

Isso **remove** do plano a etapa "implementar `_gettimeofday`".

**Ordem decidida pelo Thiago em 11/08/2026, agora no simulador:**
1. **time/epoch** ← este achado
2. LVGL fora de ISR
3. `volatile` nas variáveis compartilhadas com ISR
4. `sensors` → GUI (inversão de camada)
5. abstração de energia/backlight
6. seguir com telas e testes

Nada mais no H743. MPU/cache/NeoChrom **não** se resolvem agora — o que vale
fazer é separar as dependências arquiteturais que contaminariam o U5.

Este achado é especialmente bom porque é **defeito real, corrigível e validável
100% no simulador**, sem H7 e sem U5.

### `appNowEpoch()`: `mktime()` (A) × conversão explícita (B)

**A** — `struct tm t = rtc.get_time(); return (uint32_t)mktime(&t);`
**B** — converter os campos do RTC direto para epoch, sem libc.

Formato devolvido por `rtc.get_time()` (`Drivers/Rtc/Rtc.hpp:45`), campo a
campo: `tm_sec/min/hour` direto do BIN; `tm_mday = Date`; `tm_mon = Month−1`;
`tm_year = Year+100` (⇒ **2000–2099**); `tm_wday` convertido 7→0; **`tm_yday`
não preenchido**; **`tm_isdst` fixo em 0**. `mktime` ignora `tm_wday` e
`tm_yday` na entrada e os recalcula ⇒ **A é mecanicamente válida, não falta
campo nenhum.**

| Critério | A (`mktime`) | B (explícita) |
|---|---|---|
| Timezone | interpreta a struct como **hora local** | não tem conceito de fuso |
| `TZ` | chama `tzset()` → `getenv("TZ")`. `environ` existe (`syscalls.c:39`), então **linka**; sem `TZ` a newlib assume UTC0 | não toca |
| Simulador | host tem fuso ⇒ epoch **UTC verdadeiro**, igual ao `time(NULL)` de hoje. **As 286 verificações passam sem alteração** | trata campos locais como UTC ⇒ epoch deslocado; o `localtime_r` da volta desloca de novo ⇒ **exame das 14:00 exibido 11:00** |
| Firmware | `TZ` ausente ⇒ mesma conta de B | idêntico |
| Bissexto | correto | correto se usar *days-from-civil*; regra do século nunca é exercitada (RTC só chega a 2099) |
| Virada de ano | correto | correto (o algoritmo inicia o ano em março de propósito) |
| Hora local | o aparelho **não tem conceito de fuso**: sem NTP, sem campo de seleção, o RTC guarda o que o operador digitou. O epoch "UTC verdadeiro" do simulador é acidente do host | modela o aparelho como ele é |
| Consistência com os `localtime_r` | ✅ **consistente como está, nas duas plataformas, sem tocar nos 6 pontos de leitura** | ❌ exige converter também os 6 `localtime_*` |
| `uint32_t` | `mktime` devolve `time_t`. **Se `time_t` for 32 bits, qualquer data após 19/01/2038 → `mktime` = −1 → `0xFFFFFFFF` → 07/02/2106.** O mesmo defeito, com estopim | calcula direto em inteiro; sem `time_t` no caminho |
| 2038 / 2106 | risco real de 2038 **dentro** de A | sem 2038; `uint32_t` satura em 2106 e o RTC para em 2099 |

**O que decide.** A largura de `time_t` neste toolchain **não é verificável sem
linkar** — e a migração para o U5 troca o toolchain. Ou seja: a correção A fica
apoiada exatamente no tipo de detalhe silencioso que produziu o defeito
original. B não tem essa dependência.

**Custo honesto de B:** não é uma função, são **duas** (ida e volta) e **11
pontos de chamada** (5 de escrita + 6 de leitura), contra 1 função e 5 pontos em
A. B só é correta se feita nos dois sentidos.

**B não economiza flash:** `general.c:401` continua usando `mktime` para
normalizar `tm_wday` antes de `set_time()` gravar o registrador WeekDay — e ali
`mktime` está sendo usada para o que ela serve. `tzset` fica no binário de
qualquer jeito.

> **RECOMENDADA: B.** Ela é a única que satisfaz os critérios 2, 3 e 5
> (independência de `TZ`, portabilidade e testabilidade) e a única imune ao
> retorno do defeito por `time_t` de 32 bits. A convenção passa a ser explícita
> e documentável: **"epoch = segundos desde 1970-01-01 00:00:00 na referência do
> próprio RTC"**, idêntica em H7, U5 e simulador, e testável como função pura
> contra tabela de valores conhecidos — sem depender do fuso da máquina que roda
> o teste.
>
> **A é defensável** se a prioridade for a menor mudança possível hoje, aceitando
> revisitar na migração. Não é errada; é frágil por motivo invisível.

### ⚠️ Achado secundário, vale para A **e** para B

`Rtc::get_time()` **descarta o retorno** de `HAL_RTC_GetTime` e
`HAL_RTC_GetDate`. Com o domínio de backup perdido (bateria de célula gasta), a
struct fica zerada ⇒ `tm_year = 0` ⇒ **ano 1900**. Em A isso vira `mktime` = −1
→ `0xFFFFFFFF` → **07/02/2106 de novo**; em B vira número negativo convertido
para `uint32_t` → data igualmente absurda.

⇒ **`appNowEpoch()` tem de validar `tm_year >= 100` e devolver 0 em falha**,
para o chamador poder distinguir "sem hora válida". Sem essa guarda, a correção
reproduz o defeito que veio eliminar, por outra porta.

*(A ordem de leitura `GetTime` → `GetDate` está correta: o STM32 trava os
registradores-sombra na leitura de TR e destrava na de DR, então não há rasgo na
virada de meia-noite.)*

### Passo 5 feito em 14/08/2026 — e os passos 3 e 4 foram CANCELADOS

`time(NULL)` **não existe mais no projeto**. Os cinco pontos foram convertidos,
e com eles as cinco leituras de exibição.

#### Por que 3 e 4 não eram necessários

Os passos foram numerados **antes** da decisão do fuso explícito, quando o plano
B era "epoch na referência do próprio RTC" — que deslocaria os arquivos
gravados em 3 h e exigiria subir a versão do formato e descartar os antigos.

**A opção 2 desfez isso.** Com `appNowEpoch() = civilToEpoch(RTC) − offset*60`,
o valor gravado continua sendo **UTC verdadeiro** — o mesmo que `time(NULL)`
produzia. A própria análise de 11/08 já dizia "preserva exatamente a semântica
dos 55 arquivos atuais"; os passos é que não foram renumerados depois.

Conferido de três formas antes de decidir não apagar nada:

1. **Cabeçalho contra `mtime`**: `startEpoch` lido como UTC bate com o `mtime`
   de cada arquivo, delta 0 s, nos mais novos e nos de 09/08.
2. **Caso de navtest** comparando `appLocalTimeFromEpoch` contra o `localtime_r`
   do host — oráculo independente — no mesmo instante fixo.
3. **Pela tela**, que é o que vale: os 13 arquivos órfãos de 09-10/08, escritos
   com `time(NULL)` antes de tudo isto, exibem **10/08/2026 20:48** na lista de
   exames rodando o código novo. Exatamente o que o cabeçalho diz.

> **Apagar teria sido destruir dado por um motivo que deixou de existir.** A
> aprovação para descartar os 55 arquivos foi dada com base num resumo meu que
> repetia os passos antigos sem reconferir a premissa.

#### A conversão de exibição, que não estava no plano original

Trocar só as escritas deixaria o **alvo** errado: `localtime_r` no firmware não
converte fuso nenhum — não há `TZ` nem base de fusos no `nosys` — então a tela
mostraria UTC cru, três horas antes do relógio que o operador acertou, enquanto
o simulador mostraria certo pelo fuso do PC. Divergência entre os dois é
justamente o que faz o simulador deixar de servir.

`appLocalTimeFromEpoch()` é o par de volta do `appNowEpoch()`: o que um
desconta, o outro soma. Substituiu os cinco blocos `localtime_s`/`localtime_r`.

#### Os cinco pontos, e o que cada um virou

| Local | Era | Virou | Por quê |
|---|---|---|---|
| `examFlow.c` cabeçalho do exame | `time(NULL)` | `appNowEpoch()` | carimbo de calendário, vai para o disco |
| `testFlow.c` registro pré-exame | `time(NULL)` | `appNowEpoch()` | idem — **e desde 14/08 também vai para o disco**, pelo `calStore.c` |
| `calService.c` `bootEpoch` | `time(NULL)` | `appNowEpoch()` | marco de duração |
| `calService.c` tempo ligado | `time(NULL) - bootEpoch` | idem, com guarda | 0 menos `bootEpoch` em unsigned viraria "1193046h" |
| `predicted.c` idade | `time(NULL)` + `localtime` | **`appGetDateTime()`** | não consome epoch: quer o dia de hoje. Ler o RTC direto é imune a fuso por construção |

#### Seis casos novos, 326 → 332

O que decide a compatibilidade é **"exame ja gravado exibe a MESMA hora de
antes"**, comparado contra `localtime_r` do host. Verificado invertendo o sinal
do deslocamento e recompilando: ele **e** o de ida e volta caem, os demais
seguem verdes.

Também entraram: epoch 0 recusado em vez de virar 1970, saída zerada sem lixo do
chamador, e a recusa da exibição com o RTC em falha.

### Passo 2 feito em 11/08/2026: `civilTime.c` + `appNowEpoch()`

Só a matemática e a fonte de tempo. **Os 10 call sites, o
`EXAM_FORMAT_VERSION` e os 55 arquivos continuam intocados** — o contrato
persistido muda depois, junto com os call sites.

Novos: `App/civilTime.c/.h` (aritmética pura — sem RTC, sem fuso, sem `time()`,
sem `mktime`, sem `TZ`). Em `app.cpp`: `appNowEpoch()`, `appUtcOffsetMin()`,
`appSetUtcOffsetMin()`.

**Convenção de sinal:** hora local = UTC + offset, então UTC−3 é **−180**.
`utcOffsetMin` nasce fixo em −180 num único `#define` em `app.cpp`
(**temporário** — vira ajuste de tela depois, e o formato do exame não muda
quando isso acontecer, que foi o motivo de separar os dois).

`appNowEpoch()` devolve **0** quando o RTC não tem hora válida. Zero é "sem
hora", não uma data — é o que impede o `0xFFFFFFFF`/2106 de voltar.

**Resultado: 323 ok, 0 falhas** (eram 286; +37 casos). `check-arm.sh` sem erros.

#### As 9 mutações, todas vistas derrubando o teste

| Mutação | Casos derrubados |
|---|---|
| tirar o deslocamento do ano para março | 8 |
| tirar a regra do século (`− yoe/100`) | 4 |
| tirar a regra dos 4 anos (`+ yoe/4`) | 11 |
| deslocar a época em um dia (`719468`→`719469`) | 11 |
| fevereiro sempre com 28 dias | 3 |
| afrouxar o teto da faixa (2099→2100) | 1 |
| não validar dia mínimo | 2 |
| inverter o sinal do fuso | 4 |
| voltar ao `0xFFFFFFFF` quando o RTC falha | 1 |

**Duas sobreviveram na primeira rodada** — "não validar dia mínimo" e "voltar ao
`0xFFFFFFFF`". Eram buracos reais:

- faltavam os casos de **dia 0 e dia negativo**;
- **o RTC do simulador não tem como falhar**, então a guarda mais importante da
  mudança não era alcançável. Foi preciso dar ao stub
  `QtLvgl/Drivers/Rtc/Rtc.hpp` uma chave `Rtc::failing()` que devolve a struct
  zerada, que é exatamente o que o driver real produz quando
  `HAL_RTC_GetTime/GetDate` falham e o retorno é descartado. **O driver real não
  tem esse método.**

*(E o próprio script de mutação mentiu na primeira rodada: `grep -c` sai com
código 1 quando conta zero, e o `|| echo "?"` transformou "passou" em "?". Mesma
família do `grep | head` de 10/08. **Ver o teste falhar não basta se o arredor
que reporta a falha não for verificado também.**)*

### Mapa dos pontos de epoch — unidade, convenção e persistência

Levantado antes de escrever qualquer código, para não trocar a convenção global
sem saber o que já está gravado.

**Correção de contagem: são 10 pontos, não 11** — 5 chamadas a `time(NULL)` e
**5 blocos** `localtime_*` (cada um com par `_WIN32`/POSIX, que eu havia contado
duas vezes).

#### Escrita

| # | Local | O que o valor é | Persistido? | Risco |
|---|---|---|---|---|
| 1 | `examFlow.c:107` → `examHeader_t.startEpoch` | **carimbo de calendário**, em arquivo, **coberto pelo CRC** | ✅ **sim, em disco** | ⚠️ **único ponto com risco de compatibilidade** |
| 2 | `testFlow.c:623` → `calLastEpoch` | carimbo de calendário | ❌ `static uint32_t` em RAM (`testFlow.c:532`); morre no reset | nenhum |
| 3 | `calService.c:286` → `bootEpoch` | **marco de duração**, não calendário | ❌ RAM | nenhum |
| 4 | `calService.c:255` | **diferença** `agora − bootEpoch`; só vira "%uh %02um" | ❌ nunca armazenado | nenhum |
| 5 | `predicted.c:67` | **não é epoch.** Só extrai `tm_year/tm_mon/tm_mday` de hoje para comparar com `dateOfBirth`, que é **string `"DD/MM/AAAA"`** | ❌ | nenhum |

#### Leitura / formatação

| # | Local | Fonte do epoch | Persistido? |
|---|---|---|---|
| 6 | `examList.c:543` | `rows[i].startEpoch` — do arquivo | ✅ **sim** |
| 7 | `calPatients.c:55` | `e->lastEpoch` — **derivado em tempo de execução** de `h.startEpoch` (`patientArchive.c:73,86`) | herda de #1; sem armazenamento próprio |
| 8 | `calCalib.c:166` | `calFactorsLastEpoch()` — `static uint32_t` (`calibration.c:68`) | ❌ RAM |
| 9 | `calService.c:268` | `calibrationLastEpoch()` — RAM do `testFlow` | ❌ RAM |
| 10 | `predicted.c:70` | o `−1` do próprio `time()` | ❌ |

#### Três consequências

**a) `predicted.c` sai da conta.** Ele não consome epoch: precisa dos campos
`ano/mês/dia` de hoje. Deve usar **`appGetDateTime(&tmv)` direto**, não
`appNowEpoch()`. Isso elimina os pontos 5 e 10 — livres de fuso por construção.

**b) `calService` é duração, não calendário.** Os pontos 3 e 4 formam um par
`bootEpoch`/diferença que só vira "1h 20m". Qualquer fonte monotônica serve; não
carregam convenção nenhuma.

**c) Eram 2 dos 10; passaram a ser 3.**

> ⚠️ **Corrigido em 14/08/2026.** Este parágrafo dizia "só 2 dos 10 tocam dado
> persistido", e deixou de ser verdade por causa do `calStore.c`: ele grava
> `checkEpoch`, que vem de `calibrationLastEpoch()`, preenchido com `time(NULL)`
> em `testFlow.c:719`. O **ponto #2 do mapa**, classificado aqui como "static em
> RAM, morre no reset", **passou a ir para o disco**.
>
> No alvo esse registro nasceria em 2106 e agora **sobreviveria ao reinício** —
> o oposto do que a persistência deveria fazer por ele. O passo 5 tem duas
> superfícies persistidas para converter, não uma.

A escrita #1 e a leitura #6. Os outros
oito vivem em RAM e morrem no reset. **O trabalho real é menor do que "11 call
sites" sugeria.**

### ⚠️ Incompatibilidade com os exames já gravados — **medida, não suposta**

Existem **55 arquivos `exame-*.bin` em disco** (13 em
`%LOCALAPPDATA%/MetabolixM1/mdcap-exames`, 42 em `.../QtLvgl/...`), gravados
pelo simulador.

Lendo o `startEpoch` de amostras e comparando com o `mtime` do arquivo:

```
exame-000504.bin  startEpoch = 1786470924
  lido como UTC   : 2026-08-11 17:55:24
  lido como LOCAL : 2026-08-11 14:55:24
  mtime do arquivo: 2026-08-11 14:55:24  (local)
  delta epoch - mtime = -1 s
```

⇒ **A convenção atual dos arquivos é epoch UTC verdadeiro.** O `localtime_r` da
exibição desconta as 3 h e mostra a hora certa. Tudo coerente hoje.

**Sob B, com escrita e leitura convertidas, esses 55 arquivos passam a exibir
+3 h** (17:55 em vez de 14:55).

**Nuance que decide a ordem dos passos:**

| Plataforma | Só a escrita convertida (passo 4), leituras intactas |
|---|---|
| **Firmware** | ✅ **já fica correto** — `TZ` ausente ⇒ `localtime_r` == UTC ⇒ casa com B |
| **Simulador** | ❌ exames **novos** saem 3 h adiantados — o simulador deixa de espelhar o alvo |

Ou seja: o passo 5 ("só depois corrigir as leituras") é necessário **por causa
do simulador**, não do firmware.

**O mecanismo de migração já existe:** `EXAM_FORMAT_VERSION` = 1
(`examStore.h:51`), gravado no cabeçalho e conferido em `examStore.c:137`.

**O CSV exportado é imune:** não escreve data de parede, só deslocamentos em
segundos desde o início do exame.

**Encaminhamento sugerido:** subir `EXAM_FORMAT_VERSION` para **2** como marca
da nova convenção e **apagar os 55 arquivos**, que são dados de teste que nós
mesmos geramos — não há paciente, nem placa, nem exame clínico. Escrever código
de compatibilidade para v1 seria manter para sempre um ramo que nunca vai rodar
em campo.

---

## 6-quinquies. Intervalo entre amostras: o ajuste não chega ao gravador (14/08/2026)

> **Análise feita antes de qualquer implementação, a pedido.** Nenhum código
> foi alterado por ela. A conclusão é que o dropdown **deveria funcionar**, e o
> custo é bem menor do que parecia.
>
> ✅ **Decidido E IMPLEMENTADO em 14/08/2026.** O intervalo é configuração
> válida do exame, congelado no início; a tendência da tela segue o mesmo passo
> e a janela do gráfico passou a ser calculada. Persistência e
> `averageIntervalMin` saíram do escopo e são pendências próprias — ver "DECISÃO
> PROVISÓRIA DE PRODUTO" e "O QUE FOI IMPLEMENTADO", abaixo.

### O que acontece hoje

O operador escolhe 10, 30 ou 60 s em Ajustes. O valor vai para
`mdcap.settings.general.sampleIntervalS` e **para em nenhum lugar**:
`examFlow.c` grava com `SAMPLE_INTERVAL_MS` fixo em 10000 nos três pontos que
importam — o cabeçalho do exame, a primeira amostra e o laço de amostragem.

O único ponto do sistema que **lê** o ajuste é o painel de Info, que o
**exibe**. Escolher 30 s faz o painel dizer "Intervalo 30 s" enquanto o
aparelho grava a cada 10.

> Não é ajuste morto — é **mostrador discordando do arquivo**. Num equipamento
> de medida, os dois estados são diferentes: o primeiro frustra, o segundo
> induz a erro de leitura do exame.

### A boa notícia: o lado da leitura já está pronto

Este é o achado que muda a estimativa. **Tudo que lê exame já é agnóstico ao
intervalo**, e por decisão explícita, não por acaso:

| Consumidor | Como resolve o tempo |
|---|---|
| CSV, linhas | `s.t_s` — **timestamp real gravado em cada amostra** |
| CSV, metadado | `h.sampleIntervalMs / 1000` |
| `examResults` (média, CV) | `intervalSec = h.sampleIntervalMs / 1000`, com fallback 10 |
| "Melhores N minutos" | `need = minutes * 60 / intervalSec` |
| Rótulo de tempo do resultado | `idx * examResultsIntervalSec()` |
| Gráfico do resultado | reamostra por índice, sem supor cadência |
| Duração na lista | `sampleCount × sampleIntervalMs` (desde `43b7f74`) |

O comentário em `examResults.c:40` diz a intenção com todas as letras: *"Intervalo
vem do cabeçalho e não de uma constante: exames gravados com outro ajuste de
amostragem continuam legíveis."* Ou seja: **alguém já projetou para o intervalo
variar.** Só a gravação e a tendência da tela ficaram para trás.

### As quatro cadências, que não são a mesma coisa

Confundi-las é o erro fácil aqui.

| Cadência | Valor | Governada por | Muda com o ajuste? |
|---|---|---|---|
| **Aquisição** física | assíncrona, por quadro serial do MAG4 | `sensorsTick()` | não |
| **Processamento** | 500 ms | `CAL_TASK_MS` | não |
| **Persistência** | 10 s | `SAMPLE_INTERVAL_MS` | **deveria** |
| **Visualização** | 500 ms valores · 10 s tendência · adaptativo energia | `CAL_TASK_MS`, `TREND_STEP_MS`, `ENERGY_STEP_MS0` | tendência sim |

**O estado estacionário NÃO é afetado.** `VAR_WINDOW` são 600 amostras a 500 ms
= 5 minutos, na cadência de *processamento*. Alarmes, CV, médias exibidas e
cálculos fisiológicos rodam ali e não sabem do intervalo de gravação.

> **Nota de arquitetura, para registro:** `examFlowTick()` é chamado de dentro
> do `calorimeterTask` (`calorimeter.c:1342`). A **persistência é dirigida pelo
> timer da GUI**. É deliberado — a gravação precisa continuar com a tela
> escondida — mas amarra o destino do arquivo ao de um timer de interface.

### Todas as dependências de 10 s

São cinco no código e quatro no teste. Nada mais.

| Local | Classe |
|---|---|
| `examFlow.c:107` — cabeçalho | persistência |
| `examFlow.c:117` — primeira amostra | persistência |
| `examFlow.c:170-171` — laço | persistência |
| `calorimeter.c:71` — `TREND_STEP_MS` | visualização |
| Legenda "10 min" — `calorimeter.c:749`, `calCharts.c:299` | visualização |
| navtest: "tendência anda dentro de 10 s (20 ticks)" | teste |
| navtest: "tendência não anda antes de 10 s" | teste |
| navtest: "FiO2 não anda antes de 10 s" | teste |
| navtest: "a janela tem 30 amostras" (5 min ÷ 10 s) | teste |

### Impacto de tornar configurável

| # | Ponto | Sev. | Risco de mexer só nele |
|---|---|---|---|
| 1 | `examFlow` lê o ajuste e **congela** no início do exame | CRÍTICO | Tendência continua a 10 s → tela e CSV discordam |
| 2 | `TREND_STEP_MS` segue o intervalo do exame | CRÍTICO | A tela muda e o arquivo não |
| 3 | Legenda da janela calculada (`TREND_POINTS × passo`) | ALTO | A 30 s a janela vira 30 min e "10 min" mente por 3× |
| 4 | Quatro asserções do navtest | ALTO | Suíte verde mascarando regressão |
| 5 | Legenda de espaço (**já errada hoje**, ver abaixo) | MÉDIO | Escolha informada por número 2× menor que o real |
| 6 | Painel de Info ler o exame, não o ajuste | MÉDIO | Continua discordando entre a escolha e o próximo exame |
| 7 | Persistência do ajuste | MÉDIO | ~~Ajuste morre no reboot~~ — **resolvido em 14/08**, frente própria |
| 8 | `ENERGY_STEP_MS0` inicial | BAIXO | Decima sozinho; só a resolução inicial muda |
| 9 | Documentação (seções 2, 4, 7) | BAIXO | — |

**Não precisam mudar:** CSV, `examResults`, `calResults`, `examList`, estado
estacionário, alarmes, e o **formato do arquivo**.

### Compatibilidade — confirmada

* `EXAM_FORMAT_VERSION 1`; cabeçalho 104 B e amostra 44 B, ambos travados por
  `EXAM_STATIC_ASSERT`.
* **`sampleIntervalMs` já existe no cabeçalho desde a v1.** Gravar 30 ou 60 s
  **não exige mudança de formato**.
* CRC cobre o cabeçalho; `readHeader` rejeita corrompido e recusa versão futura.
* Exames antigos têm `sampleIntervalMs = 10000` e são lidos igual antes e
  depois de `43b7f74` — a correção trocou uma suposição por uma leitura que
  devolve o mesmo valor.
* `t_s` é `uint32` (136 anos) e **não há teto de amostras** no código.

### Três achados colaterais, todos verificados

1. 🔴 **`averageIntervalMin` (1/5/10 min) é uma segunda configuração morta.**
   Gravada pelo dropdown, lida por ninguém: a janela está fixa em
   `examResultsBestWindow(5)` nos três pontos de chamada
   (`examResults.c:164`, `calResults.c:218` e `:412`). Mesma forma do defeito
   do intervalo, na mesma tela.
2. 🔴 **A legenda do ajuste está errada por 2×.** Diz "A 10 s, uma hora ocupa
   cerca de 8 KB"; o real é **15,6 KB**. Conferido contra arquivo em disco:
   180 amostras = 8024 B = 104 + 44×180, e 180 amostras a 10 s são **meia**
   hora. Numa legenda cuja razão de existir, segundo o commit que a criou, é
   "para a escolha ser informada".
3. 🔴 **Nenhuma configuração persiste.** Não há `settingsSave`, NVM ou
   equivalente em parte alguma: idioma, brilho, volume, intervalo e formato de
   data voltam ao padrão a cada reinício. É lacuna maior que este item e
   provavelmente merece frente própria.
   → **Virou frente própria e foi feita em 14/08/2026**, primeiro para estes
   cinco ajustes e depois para a calibração; ver seção 6-sexies. Só os limites
   de alarme continuam abertos.

### Recomendação: **A** — deveria funcionar, a implementação é que está incompleta

A evidência é documental. O commit `07bee5b`, que criou o dropdown, o coloca
sob o título **"O QUE MUDA O EXAME"**, separado de "O QUE MUDA O APARELHO"
(brilho e volume), e justifica clinicamente: *"Os calorímetros de referência
usam 30 s; 10 s dá mais resolução e ainda cabe folgado."*

O parágrafo final do mesmo commit descreve a falha que o autor evitava:

> *"A tela reflete o estado atual ao abrir, em vez de assumir o primeiro item
> de cada lista: abrir mostrando '10 s' quando a configuração é 30 faria o
> operador acreditar numa coisa e o exame fazer outra."*

É exatamente o que o aparelho faz hoje, por outro caminho: cuidou-se para que o
dropdown refletisse o ajuste, e o ajuste nunca chegou ao gravador.

**A cronologia fecha.** `examFlow.c` com a constante é de 07/08; a tela de
ajustes é de 08/08. A constante veio primeiro e ninguém religou no dia
seguinte — e `sampleIntervalS` **nunca apareceu em `examFlow.c` em nenhum
commit da história do repositório**.

Interpretação B (dropdown obsoleto) está descartada: elemento obsoleto não teria
legenda explicando consequência em espaço, justificativa clínica no commit, nem
teste de fábrica ("reset repõe o intervalo de amostragem").

### DECISÃO PROVISÓRIA DE PRODUTO — 14/08/2026

Tomada pelo Thiago após esta análise. **Provisória**: vale para orientar a
implementação, e pode ser revista se a qualidade ou a clínica apontarem outra
coisa. Registrada aqui porque é o que responde às perguntas que a engenharia
não tinha como decidir.

1. **`sampleIntervalS` é configuração válida do exame.** O dropdown 10/30/60 s
   deve funcionar de ponta a ponta. Confirma a interpretação **A** — a
   implementação é que está incompleta, não a interface que é obsoleta.
2. **O intervalo é congelado no início de cada exame.** `examFlow` lê o ajuste
   uma vez, ao começar a gravar, e usa esse valor até o fim. É o que mantém
   coerentes o cabeçalho, a indexação do arquivo por multiplicação e a
   cadência da tendência.
3. **Alterar o dropdown durante um exame não altera o exame em andamento.**
   Consequência direta do item 2, e é o comportamento a testar explicitamente
   (caso 12 da matriz): mudar o ajuste no meio da gravação não pode mexer no
   arquivo nem na cadência corrente.
4. **Persistência da configuração após reboot fica FORA deste escopo.** Vira
   pendência separada — ver seção 7. Consequência a aceitar de olhos abertos:
   enquanto não existir, o intervalo escolhido vale para a sessão e volta ao
   padrão no próximo boot.
5. **`averageIntervalMin` fica fora deste escopo.** É outra configuração morta,
   com a mesma forma e na mesma tela, e será investigada separadamente. **Não
   aproveitar a implementação do intervalo para "consertar de carona"** — são
   dois consumidores diferentes, e misturá-los esconde qual mudança causou o
   quê.
6. **A legenda de armazenamento está incorreta e deve ser corrigida.** Diz 8 KB
   por hora a 10 s; são 15,6 KB. Correção pequena e independente do resto — pode
   ir antes, junto ou depois, mas não deve ficar para trás, porque é a
   informação em que o operador se apoia para escolher.

> **O que isto NÃO decide:** se 10 s continua sendo o padrão de fábrica (hoje é
> `DEFAULT_SAMPLE_INTERVAL_S`), e se 30 s deveria passar a ser, dado que o
> commit que criou o dropdown registra que "os calorímetros de referência usam
> 30 s". É escolha clínica, não de engenharia.

### O QUE FOI IMPLEMENTADO — 14/08/2026

Os cinco pontos de 10 s que a análise listou, mais a legenda de espaço.

| Onde | O que mudou |
|---|---|
| `examFlow.c` | `SAMPLE_INTERVAL_MS` virou `SAMPLE_INTERVAL_FALLBACK_MS` (só piso de segurança). O intervalo é lido do ajuste e **congelado** em `examFlowStartRecording`, e usado no cabeçalho, na primeira amostra e no laço |
| `examFlow.h/.c` | `examFlowSampleIntervalMs()` — gravando devolve o congelado, fora da gravação devolve o ajuste corrente |
| `calorimeter.c` | A tendência anda pelo passo do exame, não por constante. Se o passo muda, a janela é **limpa** antes de andar — sem isso a curva misturaria pontos de 10 s com pontos de 30 s no mesmo eixo |
| `calorimeter.c` | Legenda da janela calculada (`TREND_POINTS × passo`), em vez do literal "10 min" |
| `calCharts.c` | Mesma legenda calculada na tela de gráficos ampliados |
| `calorimeter.c` | Painel de Info passa a mostrar o intervalo **do exame**, não o do ajuste |
| `i18n.c` | Legenda de espaço corrigida: 16 KB por hora a 10 s, não 8 |
| `lvglsimulator.cpp` | As quatro asserções do navtest passaram a **derivar** do intervalo em vez de fixar 20 ticks e 30 amostras |

**Não foi tocado**, como a análise previa: CSV, `examResults`, `calResults`,
`examList`, estado estacionário, alarmes e o formato do arquivo.

### Verificado por uso, a 30 s

Não só compilação. Com o ajuste em 30 s, no simulador:

* a janela do gráfico passou sozinha para **"30 min"** (60 pontos × 30 s);
* o painel de Info mostrou **"Intervalo 30 s"**;
* a tela de resultado mostrou **"00:00 - 01:30 (4 amostras)"** — a 10 s, quatro
  amostras dariam 00:00-00:30;
* a lista mostrou **"2 min"** (4 × 30 s), e não "40 s";
* o CSV exportado traz `Intervalo (s);30` e a coluna Tempo em **0, 30, 60, 90**.

navtest 323/323 código 0; 23/23 telas nos três idiomas, código 0 em cada.

**A 60 s**, conferi a janela do gráfico: **"60 min"** (60 pontos × 60 s). As
três faixas do dropdown, portanto, foram vistas na tela.

> **O que isto ainda não prova:** o exame completo — gravar, finalizar,
> exportar — só foi percorrido a dedo **a 30 s**. A 60 s verifiquei o rótulo da
> janela, não um exame inteiro. E nada disto é hardware.

### Matriz de testes proposta

| # | Caso | Verifica |
|---|---|---|
| 1-3 | Exame a 10 / 30 / 60 s | cabeçalho, cadência real, `t_s` |
| 4 | Exame gravado antes de `43b7f74` | duração idêntica |
| 5-6 | Antigos de 6 min e 10 min | sem regressão na lista |
| 7 | Mínimo (1 amostra) | duração "10 s", sem divisão por zero |
| 8 | Mais curto que a janela de média | `BestWindow` recusa em vez de mentir |
| 9 | Longo (≥1 h a 10 s) | produto em 64 bits, tamanho do arquivo |
| 10 | CSV a 30 s | `t_s` = 0,30,60… e metadado "Intervalo (s);30" |
| 11 | Gráfico a 30 s | tendência anda a 30 s; janela e legenda coerentes |
| 12 | Trocar o ajuste **durante** a gravação | intervalo congelado, cabeçalho intacto |
| 13 | Painel de Info | mostra o do exame, não o do ajuste |
| 14 | Resultado / melhores 5 min | `need = 300 / intervalo` amostras |
| 15 | Abortar e reiniciar | `sinceSampleMs` reinicializado |
| 16 | Falha de gravação | `ALARM_TECH_STORAGE_FAIL`, estado não avança |
| 17 | Reboot após ajustar | ~~falha hoje~~ → **passa desde 14/08** — verificado fechando e reabrindo |
| 18 | Legenda de espaço | número bate com o arquivo |

---

## 6-sexies. Persistência: configuração e calibração (14/08/2026)

> **Investigação, não implementação.** Nenhum código foi alterado por ela. O
> escopo é maior do que "o intervalo volta a 10 s", e a parte mais grave não é
> configuração: é **calibração**.

### O caminho de boot, em duas linhas

| Onde | Chama | Efeito |
|---|---|---|
| `splash.c:277` | `resetSettings()` | idioma, formatos, brilho, volume, intervalo, média **e limites de alarme** → fábrica |
| `splash.c:337` | `calFactorsInit()` → `calFactorsRestoreDefaults()` | os **12 fatores de calibração** → fábrica, e `lastEpoch = 0` |

`calFactorsInit()` não tenta carregar nada: o corpo inteiro dela é uma chamada
a `calFactorsRestoreDefaults()`. Não é que a carga falhe — ela não existe.

**Não há driver de armazenamento no projeto.** Os únicos em
`Core/Application/Drivers` são `Rtc` e `Uart`. O `examBackend_t` existe e é bem
desenhado, mas serve a exames e só tem backend de simulador.

### Três camadas, em ordem de gravidade

**1. 🔴 Fatores de calibração.** O2 trimmer, O2 gain, linhas de base de
espontâneo e ventilador, pressões ambiente e do analisador, e as referências do
cilindro voltam ao nominal a cada boot. Num calorímetro isso não é
inconveniência: **invalida a medida seguinte**, e o operador não tem como
perceber, porque a tela continua mostrando valores plausíveis.

**2. 🔴 O registro de que houve calibração.** `lastEpoch` zera junto, então a
tela de Serviço volta a dizer **"nunca calibrado"** depois de qualquer
reinício, independentemente do histórico. Esse campo é evidência de aptidão de
uso, não enfeite.

> ✅ **1 e 2 resolvidos em 14/08/2026 pelo `calStore.c`** — os fatores, a data,
> as referências do cilindro e o registro pré-exame passaram a sobreviver ao
> reinício, e um bloco recusado vira aviso na tela em vez de silêncio. O que
> continua verdadeiro acima: **quem escreve os fatores é o driver do MAG4**,
> que não existe, então hoje o que muda pela interface são só as referências do
> cilindro.

**3. 🟠 Limites de alarme.** `mdcap.settings.Alarms[11]` está dentro do
`resetSettings()`. Limiar ajustado pelo serviço clínico se perde no boot.

> ✅ **Resolvido em 14/08/2026 pelo `alarmStore.c`**, e a dependência anotada
> logo abaixo era falsa: a planilha traz os NÚMEROS, não o mecanismo de
> guardá-los.

Hoje o efeito é atenuado porque os limiares definitivos dependem da planilha de ERU
que nunca chegou — **quando ela chegar, o problema fica ativo**.

O intervalo de amostragem, que motivou esta investigação, é o **menos** grave
dos quatro itens.

### Orçamento de persistência

| Bloco | Bytes |
|---|---|
| `Alarms[11]` (2 bool + 2 int16 cada) | 66 |
| `general` (idioma, formatos, brilho, volume, intervalo, média) | 10 |
| `sensorSpO2` + `sensorCO2` — legado das telas removidas | 16 |
| Fatores de calibração (12 floats + epoch + refO2 + refCO2) | 60 |
| **Total** | **152** |

Os **registradores de backup do RTC** dão 128 B (32 × 32 bits) e já existem,
porque o RTC guarda hora com VBAT. **Não cabe tudo**, mas cabem `general` +
alarmes (76 B) com folga.

> **E a calibração não deveria ir para lá de qualquer forma.** Registrador de
> backup morre com a bateria de célula, e dado de calibração precisa sobreviver
> à troca dela. Calibração pede flash ou FRAM; configuração de conforto aceita
> backup.

O bloco legado `sensorSpO2`/`sensorCO2` (16 B) é de telas já removidas e
provavelmente deve sair do modelo antes de qualquer um persistir isso.

### Recomendação de arquitetura

Espelhar o padrão que já deu certo neste projeto: um **`settingsBackend_t` como
o `examBackend_t`** — backend de arquivo no simulador agora, flash/FRAM no MCU
depois, sem a camada de cima saber a diferença. Foi assim que FW04/FW05 puderam
ser desenvolvidos e validados por inteiro antes de existir placa.

E tratar como **três frentes separadas, não uma**, porque têm donos, meios e
riscos diferentes:

| Frente | Dono | Meio | Trava |
|---|---|---|---|
| Calibração | regulatório / serviço | flash ou FRAM | precisa resistir à troca de bateria |
| Limites de alarme | clínico | flash ou backup | depende da planilha de ERU |
| Conforto (idioma, brilho, intervalo) | produto | backup do RTC serve | nenhuma |

### Duas perguntas que não são de engenharia

1. 🔴 **AINDA ABERTA — a calibração é regravável pelo operador ou só por
   serviço autorizado?** Muda onde o dado mora e se precisa de proteção contra
   escrita. **Não bloqueou a implementação**: a resposta muda a tela e o meio
   físico, não o formato nem o `calStore.c`. Continua precisando de resposta
   antes do hardware.
2. ✅ **RESPONDIDA em 14/08/2026, e diferente para cada camada.** Conforto:
   fábrica em silêncio — o que se perde é brilho e idioma. Calibração: fábrica
   **e aviso na tela** ("perdido - recalibre"), porque voltar ao nominal sem
   avisar é indistinguível de estar calibrado. Foi esta pergunta que separou os
   dois stores; a resposta está no código dos dois.

### O QUE FOI IMPLEMENTADO — 14/08/2026: conforto primeiro, calibração depois

**As três.** Nenhuma ficou para trás.

#### Primeira: a camada de conforto

| Arquivo | Papel |
|---|---|
| `App/settingsStore.h/.c` | O store. Bloco versionado de 24 B com magia, tamanho e CRC |
| `App/crc32.h/.c` | O CRC saiu de `static` dentro do `examStore.c` — duas implementações do mesmo cálculo divergem no dia em que alguém corrige uma |
| `QtLvgl/settingsStore_sim.cpp` | Backend de arquivo, ao lado dos exames |
| `splash.c` | `settingsStoreLoad()` logo após `resetSettings()` |
| `calSettings.c`, `general.c` | `settingsStoreSaveIfChanged()` **ao sair** da tela |
| `calService.c` | Grava depois do reset de fábrica |

**Sem backend instalado — o caso do MCU hoje — nada disso faz nada.** O
`settingsStoreLoad()` devolve false e o firmware fica como estava.

#### Três decisões de implementação que não são óbvias

**Grava ao SAIR, não a cada alteração.** O slider de brilho dispara a cada
passo do arraste; gravar por evento castigaria a flash do MCU à toa.

**Campos explícitos, não `memcpy` da struct.** Gravar struct crua é a forma
clássica de corromper em silêncio: basta o compilador mudar o padding, ou
alguém inserir um campo no meio, e o bloco de uma versão vira lixo bem formado
na seguinte. O formato é explícito e travado por static assert, como o
cabeçalho do exame.

**CRC válido não basta — cada campo é validado contra as opções da interface.**
Um bloco gravado por outra versão passa no CRC e traz, por exemplo, intervalo
de 20 s, que não existe no dropdown. E o **volume tem mínimo de 10**: aceitar
zero do disco reintroduziria pela porta dos fundos o silenciamento por
configuração que a IEC 60601-1-8 proíbe e que a tela impede pela frente. Bloco
recusado → tudo fica de fábrica.

#### Persistência é desligada nos modos automáticos

`MDCAP_NAVTEST`, `MDCAP_SHOTS` e `MDCAP_LANG` não instalam o backend: navtest e
captura precisam partir sempre do mesmo estado, e carregar o que ficou da
sessão anterior os tornaria irreproduzíveis. Verificado — depois de rodar os
três modos, o `settings.bin` sequer é criado.

#### Verificado por uso, não só compilado

Ciclo completo no simulador: mudei intervalo para 30 s e brilho para 28%, saí
da tela, **fechei o processo**, reabri — e os dois voltaram. O arquivo tem 24 B
e decodifica certo (magia `MDCS`, versão 1, `0x1c` = 28, `0x1e` = 30).

Depois **corrompi um byte à mão**, sem recalcular o CRC, e reabri: o bloco foi
recusado e a tela voltou a 10 s e 70% — os padrões de fábrica.

navtest 323/323 código 0; 23/23 telas em pt, en e es.

> **O que isto não resolve:** aqui, para conforto, a resposta adotada ao item 2
> foi "bloco inválido → fábrica, **em silêncio**" — defensável quando o que se
> perde é brilho e idioma, e **não** transportável para calibração. Foi
> justamente esse ponto que separou os dois stores.

#### Segunda: a calibração

| Arquivo | Papel |
|---|---|
| `App/calStore.h/.c` | Bloco versionado de 80 B: 12 fatores, data, referências do cilindro e o registro pré-exame |
| `QtLvgl/calStore_sim.cpp` | Backend de arquivo — `calibration.bin`, **separado** do `settings.bin` |
| `splash.c` | `calStoreLoad()` entre `calFactorsInit()` e `calCalibInit()` |
| `calCalib.c` | Grava ao sair (referências) e **na hora** ao restaurar padrões |
| `testFlow.c` | Grava no instante em que a verificação pré-exame termina |

**Não é o `settingsStore` com outro nome.** As três diferenças — fator fora da
faixa é dado válido e não corrupção; recusar não pode ser silencioso; grava no
evento e não ao sair — estão no cabeçalho do `calStore.h` e no registro do dia,
com o porquê de cada uma.

Um guarda que os outros formatos não têm: **`factorCount` vai gravado**.
`CAL_F_COUNT` cresce quando o hardware de fluxo entrar, e um bloco de 12
fatores lido por um firmware de 15 teria CRC válido e significado trocado.

> **A resposta ao item 2, para calibração, ficou registrada no código:** bloco
> inválido → fábrica **e aviso na tela**, "perdido - recalibre". O estado de
> fábrica já é a defesa — `calFactorsRestoreDefaults()` zera a data junto, e a
> tela passa a dizer "nunca calibrado", que é verdade.
>
> **O item 1 continua aberto** — quem pode calibrar. Ele muda a **tela**, não
> este arquivo: o meio de gravação é o mesmo nos dois casos, e foi por isso que
> não bloqueou a implementação.

### Efeito colateral que já saiu do projeto

O "8 KB por hora" que estava errado na legenda da interface **também estava na
pergunta 3 da seção 6, enviada ao Ricardo para dimensionar a memória externa**.
Corrigido lá, com o aviso de que a versão errada pode já ter sido enviada. Ver
aquela pergunta: são 15,6 KiB por hora a 10 s, e 2 Mbit comportam 16 exames de
uma hora, não 200.

---

## 7. Pendências técnicas conhecidas

Conferidas uma a uma em 10/08/2026. O que estava resolvido saiu da lista; o que
não deu para confirmar está marcado.

### Interface

- **A cobertura de idioma está fechada** — mas só desde **14/08/2026**, e não
  desde 10/08 como esta linha afirmava. O mecanismo estava pronto naquela data
  (tabela única em `i18n.c`, `i18nRetranslateAll()`, caso de teste que troca o
  idioma), e foi isso que se confundiu com cobertura. **A varredura de 14/08
  achou cerca de trinta strings fora da tabela**, várias com a entrada já
  escrita e sem uso, incluindo o painel de Info inteiro e os dois avisos de
  cadastro incompleto. Ver "Registro de 14/08/2026".
  - **Lição que fica:** mecanismo pronto não é cobertura. A verificação que
    vale é `MDCAP_LANG` + `MDCAP_SHOTS` nos três idiomas, olhando as telas.
  - **O aviso de sempre continua valendo:** inglês e espanhol foram escritos
    por quem escreveu o código, não por falante nativo nem por profissional da
    área. E agora há mais texto traduzido para revisar do que antes.
- **A validação de paciente é por campo isolado.** 180 kg passa e 80 cm passa,
  então a combinação implausível não é barrada. Um CSV de teste saiu assim por
  erro de digitação, sem aviso. Vale um aviso não-bloqueante por IMC fora de
  faixa fisiológica.
- **"Março" pode perder a cedilha** — suspeita de recorte pelo `base_line = 3`
  do `lv_font_tt_14`. **Não confirmado**: a captura da tela de ajustes mostra o
  seletor em "Janeiro"/"Fevereiro". Para verificar, abra a tela 8 e role o mês
  até Março.

### Dados e execução

- **`calorimeterTask` redesenha widgets de página escondida a cada 500 ms.** O
  `calTimer` é retomado ao abrir a monitoração e nunca mais é pausado — o que é
  **certo** para a gravação continuar fora da tela, mas o trabalho de desenho
  vai junto à toa. No U5 é CPU e bateria; separar a parte visual da parte de
  dados resolve.
- **`TREND_POINTS 60`** foi dimensionado sob a memória do H7 e pode crescer. Com
  `TREND_STEP_MS` em 10 s, 60 pontos são 10 min de janela.
- **Tendência empilha o instantâneo, não a média do intervalo.** É deliberado,
  para a tela e o CSV concordarem. Média seria melhor dado; se um dia for feita,
  **tem de mudar na tela e no arquivo junto**.
- **Recuperação de queda de energia**: faltando energia durante um exame, o
  cabeçalho fica com `sampleCount = 0`. Deduzir a contagem pelo tamanho do
  arquivo é trabalho pendente.

### Integração com o MAG4 (antes do primeiro teste com hardware)

- **O contador de quadros perdidos vai mentir.** `sensorsTick()` chama `poll()`
  uma vez por tick; se o MAG4 publicar mais rápido, o backend entrega o mais
  recente, o `seq` pula, e `sensors.c` conta isso como perda. **Não se perdeu
  nada no cabo — nós é que descartamos**, e a tela de serviço existe para o
  técnico confiar nesse número. Ou o backend enfileira e entrega um a um, ou
  `sensors.c` separa "descartado por nós" de "perdido no caminho".
- **Nada valida integridade de quadro.** `sensorReading_t` tem `seq` e `fault`,
  mas quadro corrompido é aceito se o backend devolver `true`. O CRC tem de ser
  conferido no backend, antes de devolver.

### Do Q-nRG, o que continua faltando

Levantado do manual em 10/08/2026. **Nada disto é do escopo contratado.**

- **Settings/Advanced** — a regra clínica configurável: descarte de valores não
  fisiológicos com min/max de VT, VO2, RF e RQ, correção **BTPS**, início e fim
  automáticos da média, limites de diluição do canopy, e a unidade dos
  substratos (%, kcal/dia, g/dia — fixamos em %).
- **Settings/Maintenance** — data e lote do cartucho pneumático, data e série
  do sensor de O2. Rastreabilidade de consumível.
- **QC** — painel único de aptidão: bateria, memória, calibrações, manutenção.
- **Utility** — importar base e apagar tudo (temos exportar e apagar um).
- **Control Panel** — diagnóstico avançado com comando de válvulas e bombas e
  sinais crus. Depende de hardware que não existe.
- **Remove Artifacts** na tela de resultado — descartar pontos fora da faixa
  fisiológica. O nosso resultado marca as amostras suspeitas mas não as remove.
- **Exportar PDF** — temos CSV.
- **Pré-cadastro de paciente** — ver a limitação do arquivo derivado.

Fora do nosso escopo por decisão: OMNIA no PC, Bluetooth, IntelliBridge,
impressão em papel e o terceiro modo de teste.

### Documentação desatualizada (achado em 11/08/2026)

- **`PERFORMANCE_REPORT_IHM.md` fala em LVGL 9.2.2**; o projeto está em 9.5.0.
- Ele planeja "Fase 9: I-Cache e D-Cache com região de MPU" — **não foi
  feita**, e o comentário em `main.c:96` sugere que a tentativa foi abandonada
  **sem** o MPU, que era o pré-requisito.
- Ele reporta FPS medido no H7, e este `.md` diz que o H7 não linka. **Os dois
  não podem estar simultaneamente atuais**: o relatório é anterior ao pool de
  512 KB.
- `main.c:96-99` registra como contexto uma conjectura ("as caches podem ter
  sido desligadas de propósito").

### Otimização de tamanho (registrado, não feito)

- **63 KB de flash em recursos declarados e não usados** (`Logo.c`,
  `battery.c`, `Monitor_val.c`) e **27,6 KB de SRAM** em buffers estáticos do
  rasterizador de fontes. Medido em 10/08/2026 com `./size-arm.sh`; ver
  "Tamanho do código" na seção de memória, **inclusive o aviso sobre
  `gl_system_font.c`, que parece morto e não é.**
- **Não há pressão hoje**: flash a 12,5 % e ~960 KB de SRAM livres. Registrado
  para quando o projeto do U5 existir e o link fechar.

### Verificação

- **O percurso principal foi testado por uso em 14/08/2026** — toque e teclado
  virtual reais, do cadastro ao CSV, com o arquivo exportado conferido campo a
  campo. Ver "Registro de 14/08/2026".
- **As demais telas continuam sem teste por uso.** Gráficos, ajustes, serviço,
  limites de alarme, busca de paciente e apagar exame seguem verificados só por
  compilação, captura e injeção de evento (`lv_obj_send_event`). Isso cobre a
  decisão de para onde ir, **não** cobre alvo de toque, ordem de foco, teclado
  sobrepondo botão, nem dedo com luva.
- **Nada disso é hardware.** O teste por uso rodou no simulador, com mouse. Não
  diz nada sobre touchscreen resistivo, luva, ou o tempo de resposta do painel
  real.

---

## 8. Mapa dos arquivos novos

```
Core/Application/App/
  civilTime.c/h      aritmética de calendário; base do appNowEpoch()
  crc32.c/h          CRC-32 compartilhado pelos tres formatos gravados
  settingsStore.c/h  bloco de 24 B dos ajustes de conforto (14/08/2026)
  calStore.c/h       bloco de 80 B da calibracao (14/08/2026)
  alarmStore.c/h     bloco de 64 B dos limites de alarme (14/08/2026)
  examStore.c/h      formato binário do exame + geração de CSV
  examFlow.c/h       máquina de estados (IDLE→SETUP→...→FINISHED)
  gui/
    mdiTheme.h       paleta e medidas (valores exatos em RGB565)
    guiNav.c/h       navegação central com transição de 180 ms
    lucide.c/h       ícones A8 gerados dos SVGs Lucide
    calorimeter.c/h  monitoramento, dois modos
    testFlow.c/h     paciente/modo e calibração
    examList.c/h     exames salvos e exportação

QtLvgl/
  examStore_sim.cpp     backend de armazenamento no disco do PC
  settingsStore_sim.cpp backend dos ajustes: settings.bin ao lado dos exames
  calStore_sim.cpp      backend da calibracao: calibration.bin, arquivo separado
  alarmStore_sim.cpp    backend dos limites: alarms.bin, tambem separado
  sim_stubs.cpp         substitui powerManager e gera dados de demonstração
```

Trocar `examBackend_t`, `settingsBackend_t`, `calBackend_t` e `alarmBackend_t`
é tudo que separa o simulador do equipamento. Os quatro seguem a mesma forma —
dois ponteiros de função, instalados pelo `main` — e, **sem backend instalado,
simplesmente não fazem nada** em vez de falhar. É por isso que o firmware do
MCU compila e roda hoje sem ter armazenamento nenhum.

Três blocos de configuração em três arquivos, e não um só: cada um tem dono e
consequência diferentes, e a regra de recusa é "recusa tudo em vez de aplicar
metade". Num arquivo único, um brilho inválido derrubaria a calibração e os
limites de alarme junto.

| | Conforto | Calibração | Limites de alarme |
|---|---|---|---|
| Quando grava | ao sair da tela | no evento | ao sair da tela |
| Bloco recusado | fábrica, em silêncio | fábrica + aviso na tela de Serviço | fábrica + **alarme técnico** |
| Quem precisa saber | ninguém | o técnico | quem está no leito |

---

## 9. Remoção das telas do capnógrafo (feita em 08/08/2026)

> **Histórico.** A remoção está concluída — `monitor.c/h` e os demais já não
> existem no repositório. O que segue é o registro de como foi feita e por quê,
> útil se alguma decisão precisar ser revista. **Não é um plano pendente.**

Executada nesta ordem, com build e captura verdes entre cada passo. Ficou
registrado o plano original abaixo porque as armadilhas continuam valendo para
o que ainda não saiu (a struct `sensor_t` e o enum de alarmes).

**Removidos:** `monitor.c/h`, `EtCO2.c/h`, `SpO2.c/h`, `setAlarms.c/h`,
`newPatient.c/h`, `settings.c/h`, `menu.c/h`, `home.c/h`.
**Criado:** `calHome.c/h` — tela inicial com três cartões e faixa de estado.
**Movido:** `resetSettings()` para `App/appDefaults.c`.

Dois achados durante a execução:

1. **`monitor.c` e `sim_stubs.cpp` tinham cada um seu gerador de dados, e os
   dois escreviam em `mdcap.sensorData`.** Era uma corrida: quem escrevesse por
   último ganhava. Explica dois CSVs de teste seguidos saírem com FiO2 40,0 e
   21,0 sem nada ter mudado. Com `monitor.c` fora, `sim_stubs.cpp` é a única
   fonte.
2. **O tema do LVGL tinge `LV_STATE_DISABLED`** com um cinza quente que estilo
   local não venceu. Onde o desabilitado é a aparência normal — a faixa de
   estado passa a maior parte do tempo sem exame para retomar — vale usar
   `lv_obj` com `LV_OBJ_FLAG_CLICKABLE` em vez de `lv_button`, e guardar a ação
   no callback.

### Plano original (o que ainda vale)

Escrito para ser executado por uma sessão nova. **Faça numa branch** e valide a
cada passo com a captura (`MDCAP_SHOTS`), que é o teste binário mais rápido.

### O que sai e o que fica

| Arquivo | Destino |
|---|---|
| `monitor.c/h` | **sai** — 12 abas do capnógrafo; TAB_11/12 são a versão anterior da monitoração |
| `EtCO2.c/h`, `SpO2.c/h` | **sai** — propriedades de sensores que este produto não tem |
| `setAlarms.c/h` | **sai** — alarmes de EtCO2/FR/SpO2/PR; o do calorímetro é FW03, ainda por fazer |
| `newPatient.c/h` | **sai** — substituída por `testFlow.c` (paciente e modo) |
| `settings.c/h` | **sai** — substituída por `calSettings.c`; **atenção**: leva junto `resetSettings()`, que inicializa os defaults |
| `menu.c/h` | **sai** — o menu novo nasce na tela inicial |
| `home.c/h` | **sai**, mas serve de molde para a tela inicial nova |
| `general.c/h` | **fica** — data, hora e idioma são ajustes de sistema e a tela funciona |
| `power.c`, `screenTemplate.c` | **fica** — não são do capnógrafo |

### Ordem que eu seguiria

1. **Antes de apagar, mova `resetSettings()`** de `settings.c` para um lugar que
   sobreviva — provavelmente `app.cpp`. Ela preenche todos os defaults, inclusive
   os novos `sampleIntervalS` e `averageIntervalMin`. Se sair junto, o firmware
   arranca com configuração zerada e o intervalo de amostragem vira 0.
2. **Crie a tela inicial nova** (`calHome.c/h`) nos moldes da `home.c`: título com
   o nome da instituição, botões grandes empilhados, cartão de estado no canto.
   Os três destinos: **Novo exame** (`examFlowStartSetup`), **Exames salvos**
   (`loadExamListScreen`), **Configurações** (`loadCalSettingsScreen`).
   Use `guiShowPage()` — não repita o erro da `general.c`, que só remove o
   próprio flag e aparece atrás das outras.
3. **Só então remova**, um arquivo por vez, compilando entre cada um. O `.pro`
   usa glob em `App/gui/*.c`, então apagar o arquivo basta — mas os `#include`
   e as chamadas em `splash.c` e `lvglsimulator.cpp` precisam sair junto.
4. **Ajuste `splash.c`**: o enum de inicialização e o `switch` referenciam cada
   `xInit()`. Remova as entradas e conserte o limite do `if(initScreen > ...)`.
5. **Ajuste o tour** em `lvglsimulator.cpp`: renumere os PNGs para não deixar
   buracos, e lembre que **o índice do tour é o número da tecla F** — o prefixo
   do arquivo tem de acompanhar.
6. **Verifique `app.h`**: `sensor_t` ainda tem EtCO2, SpO2, FR, PR. FR é usado
   pelo calorímetro (frequência respiratória); os outros três provavelmente
   saem, mas eles indexam `Alarms[_VAR_NUM_]` — mexer no enum mexe no tamanho
   do array de alarmes. Deixe por último e avalie se compensa.

### Armadilhas conhecidas

- **`monitor.c` é o maior arquivo do projeto** e contém o gerador
  `SIMULATE_CALORIMETRY`, que alimenta `mdcap.sensorData`. No simulador quem faz
  isso é `sim_stubs.cpp`, então não há perda — mas confirme antes de apagar.
- **`app.cpp` chama `SplashInit()` e `PowerInit()`**, não as telas diretamente.
  O acoplamento real está em `splash.c`.
- Depois de cada remoção, rode a captura: **exit 0 e o número esperado de PNGs**
  é a evidência de que nada quebrou.

### Por que assim

Remover primeiro e criar depois deixa o aparelho sem tela inicial no meio do
caminho, e sem como navegar não há como validar nada. Criar a nova antes
mantém o simulador utilizável em todos os passos.

---

## 10. Inventário item a item (para o relatório)

Estado de cada entregável da proposta, com os arquivos que o implementam e
como foi verificado. Escrito para virar base do **Relatório de SW e FW**.

Verificação disponível hoje: **49 casos** no `MDCAP_NAVTEST` e **11 telas** no
`MDCAP_SHOTS`, ambos com saída 0. Nenhum dos dois injeta toque — cobrem
decisão de navegação, lógica de estado e desenho, não o alvo do dedo.

### Software

**SW01 — Simulador com LVGL e Qt.** ✅
`QtLvgl/` (1.071 linhas). Roda as telas em PC com Qt 6.11.1/MinGW, a 60 FPS,
com o agendamento dirigido pelo `lv_timer_handler()`. Passou de ferramenta a
banco de ensaio: `MDCAP_SHOTS` grava o framebuffer das 11 telas e `MDCAP_NAVTEST`
percorre navegação, máquina de estados, alarmes e enlace de sensores.
Backends de simulação: `examStore_sim.cpp` (disco) e `sim_stubs.cpp` (gerador
de dados, bateria).

**SW02 — Cadastro de paciente.** ✅
`gui/testFlow.c`. Nome, nascimento, sexo, peso, altura e modo de teste, com
teclado virtual.

Data fora do formato `dd/mm/aaaa` não entra no modelo — texto inválido no CSV é
pior que campo vazio, porque parece informação. Antropometria ausente é
apontada com o que se perde, mas **não bloqueia**: peso desconhecido é comum à
beira do leito e a medida de VO2/VCO2 não depende dele.

*Débito conhecido*: a validação não olha a combinação — 180 kg com 80 cm passa.

**SW03 — Calibração de sensores.** ✅ tela
`gui/testFlow.c`. Três sensores (O2, CO2, fluxo) com estados aguardando /
em andamento / OK / falha, e "Iniciar teste" liberado só com os três aprovados.
Hoje é cenografia temporizada; quando o MAG4 existir, quem chama
`calibrationSetStatus()` é o driver e o timer sai.

**SW04 — Monitoramento.** ✅
`gui/calorimeter.c` (1.084 linhas) e `gui/calCharts.c` (290). Dois modos
(ventilador/espontâneo), duas tendências com eixos independentes, oito células
de valor, arcos de variabilidade (coeficiente de variação, limite de 10% para
estado estacionário) e barra de substratos por RQ não-proteico. Mais duas telas
de gráfico ampliado com arraste lateral.

**SW05 — Configurações.** ✅
`gui/calSettings.c`. Intervalo de amostra e de média, brilho, volume — com
mínimo de 10%, porque silenciar alarme por configuração contraria a
IEC 60601-1-8. Data, hora e idioma em `gui/general.c`.

**SW06 — Telas de serviço.** ✅
`gui/examList.c` (listagem e exportação) e `gui/calService.c` (serviço e
diagnóstico, entrada pelos ajustes).

A tela de serviço mostra o enlace com os sensores em tempo real (estado,
quadros recebidos, perdidos, silêncio desde o último), identificação (firmware,
LVGL, tempo ligado, última calibração com resultado), teste do alto-falante e
restauração de fábrica com confirmação.

Duas decisões que valem registro:

- **Só aparecem campos com valor real.** Número de série e versão de hardware
  ficariam bonitos e seriam mentira enquanto a placa não existe — e campo de
  identificação errado numa tela de serviço é pior que campo ausente, porque
  alguém anota num laudo. Entram quando a placa entrar.
- **O teste do alto-falante existe porque alarme inaudível é falha silenciosa.**
  O equipamento parece bem, a tela pisca, e ninguém no corredor escuta. É o
  único modo de falha do sistema de alarmes que nenhuma verificação automática
  pega: precisa de um humano confirmando que ouviu.

*Débito*: o diálogo de confirmação do reset não está no tour de captura — ele
só aparece ao tocar, e o tour chama loaders. Foi revisado por leitura, não por
imagem.

### Firmware

**FW01 — Integrar telas.** ✅
`gui/guiNav.c`. Troca central de página com transição de 180 ms e pilha de
retorno de 6 níveis. A pilha guarda o *loader* e não o objeto: reabrir a lista
de exames tem de reler o disco e reabrir a inicial tem de reavaliar o estado.

**FW02 — Energia.** 🟡 herdado
`gui/power.c` e o `powerManager.cpp` do MDCAP (BQ24295 + BQ27441 por I2C), fora
da build do simulador. **Bloqueado** até os CIs da placa nova serem definidos.

**FW03 — Alarmes normatizados.** 🟡 motor pronto
`App/alarms.c` (295) e `App/audio.c` (53). Três prioridades com pisca e rajada
distintos, alarme técnico separado do fisiológico, pausa de 120 s com retorno
automático, subida de prioridade rearmando o áudio, sinalizador na StatusBar.
Som atrás de `audioBackend_t` porque o STM32 aciona um DAC — o `beep(bool)` do
capnógrafo não atendia nem o perfil sonoro da norma nem o ajuste de volume.
**Falta**: limiares (planilha de ERU) e tela para ajustá-los.

**FW04 — Armazenamento de exames.** ✅
`App/examStore.c` (249). Formato binário versionado com `EXAM_MAGIC`,
`EXAM_FORMAT_VERSION` e travas de layout em tempo de compilação
(cabeçalho 104 B, amostra 44 B). Backend trocável; falta o de FatFS.

**FW05 — Exportação CSV via USB.** ✅
`App/examStore.c`. pt-BR: separador `;`, vírgula decimal, CRLF, oito linhas de
metadados. Testado ponta a ponta e conferido em editor.

**FW06 — Comunicação com sensores.** 🟡 camada pronta
`App/sensors.c` (123). Dono único da leitura: deriva RQ e REE por Weir, vigia o
enlace com tolerância de 3 s, conta quadro perdido pelo sequencial e separa
enlace mudo de falha do sensor e de valor implausível. **Falta** o parser do
quadro RS-232 — depende do protocolo do MAG4.

**FW07 — Aplicação principal.** ✅
`App/examFlow.c` (177). Máquina de seis estados (IDLE, SETUP, CALIBRATING,
READY, RECORDING, FINISHED), amostragem a cada 10 s, marcador de evento e as
flags de estado estacionário e amostra suspeita gravadas junto.

---

## 11. Arquitetura de execução: sem RTOS

**O projeto é bare-metal.** Verificável em três lugares independentes:

- `MDCAP_FW.ioc` lista sistema 16 periféricos e **nenhum middleware**; não há
  pasta `Middlewares/`.
- `lv_conf.h` tem `LV_USE_OS = LV_OS_NONE`.
- `Core/Src/main.c` é superloop: `lv_timer_handler()` e `HAL_Delay()` do tempo
  que ele devolver, limitado a 5 ms.

Toda a concorrência é **cooperativa via `lv_timer`**: alarmes a 100 ms,
monitoramento, espelho dos gráficos ampliados, relógio e bateria a 1 s. Cada
callback roda até o fim e devolve o controle.

### Por que isso é adequado aqui

O aparelho tem uma tarefa dominante — desenhar a 60 FPS — e um punhado de
atividades periódicas curtas. RTOS resolve preempção entre tarefas que
competem de verdade; a única candidata é a serial do MAG4, e isso se resolve
com **interrupção + buffer circular**, com o `sensorsTick()` consumindo no
laço. A camada de sensores foi desenhada com essa forma justamente por isso.

Sob **IEC 62304** há um argumento a mais: um RTOS entraria como SOUP, a
qualificar e documentar. Não vale o preço sem necessidade demonstrada.

### O risco que isso cria, e a resposta

Com superloop, **o alarme sonoro depende de o laço não travar**. Um redesenho
que estoure o orçamento de tempo atrasa o pulso. Hoje o quadro custa ~2–7 ms
com folga larga, mas isso precisa aparecer no relatório de FW, e no U5 pede
**watchdog** — que é a resposta bare-metal para o que um RTOS daria por
prioridade de tarefa.

Se o watchdog não bastar quando a serial do MAG4 entrar, a saída natural é
`LV_USE_OS = LV_OS_FREERTOS` (opção de primeira classe no LVGL 9) e não uma
reescrita.
