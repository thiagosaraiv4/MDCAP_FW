# 10 — Resolução de problemas e backlog

| | |
|---|---|
| **Documento** | DOC-SW-10, Resolução de problemas de software |
| **Cláusula** | IEC 62304 §9 (relatório, investigação, aviso, uso do processo de mudança, registro, tendência, verificação da correção) |
| **Base** | estado em 25/09/2026, código no commit `c556901` |
| **Situação** | o processo existe e é seguido; o registro é o `ESTADO_DO_PROJETO.md`. Em 02/12/2026 as linhas já resolvidas foram conferidas no código e postas em dia, e as perguntas que estavam só no cofre vieram para o fim da §3 |

## 1. Processo

| Etapa (§9) | Como é feito |
|---|---|
| Relatar | o achado entra no `ESTADO_DO_PROJETO.md` com data, sintoma e como foi visto |
| Investigar | reproduzir antes de corrigir; achar a causa, e não só o defeito visível. O projeto registra os casos em que o defeito achado não era a causa |
| Avisar | problema que afeta quem usa o simulador ou o kit vai na mensagem de entrega (ex.: as condições da auditoria externa da 1.0.13) |
| Mudar | pelo controle de mudança (DOC-SW-09 §4) |
| Registrar | seção própria no `ESTADO`; defeitos corrigidos também no `RELATORIO_SW_FW.md` §5 |
| Tendência | as famílias de defeito do `RELATORIO_SW_FW.md` §5 ("ajuste que a interface oferece e o sistema ignora", "retorno de falha descartado", "estado que não sobrevive ao reinício") e as famílias de erro de processo da seção 5 abaixo |
| Verificar a correção | caso de teste visto falhar sem a correção, e a bateria inteira verde |

Os **defeitos já corrigidos**, com causa e verificação, estão no
`RELATORIO_SW_FW.md` §5. Aqui ficam os **abertos**.

## 2. Backlog do firmware, por fase

Fonte: revisões independentes de 23/09 e 24/09 (`HM_BL/Docs/REVISAO-*.md`).
Ordem decidida pelo RT.

### Fase 1 — ciclo de vida e operação do exame

| ID | Problema | Situação |
|---|---|---|
| R-2 | "Exame ativo" decidido em 12 lugares | **corrigido em 25/09**: `examFlowContext()`, com D-1 e D-2 |
| R-3 | Histórico da monitoração não zera entre exames | **corrigido em 25/09**: a história zera ao começar a gravar (D-3) |
| R-4 | Relógio do exame preso ao timer da tela | **corrigido em 06/10** no simulador (D-4): `examTimerTick(deltaMs)`; no alvo falta medir |
| R-8 | Abortar apaga a gravação com um toque | **corrigido em 07/10** no simulador (D-5): confirmação de dois toques; o destino continua apagar |
| R2-01 | Em FINISHED, fisiológico sem o técnico de contexto | **corrigido em 25/09** (D-1) |
| R2-02 | FR julgada no modo Espontâneo | **corrigido em 25/09** (D-2) |
| R3-01 | Flag "estável" com a janela do exame anterior | **corrigido em 25/09** (D-3) |
| R3-02 | Marcador fantasma na tendência | **corrigido em 25/09** |
| R3-03 | Curvas do exame anterior no seguinte | **corrigido em 25/09** |
| R3-04 | Info com o resumo de outro exame | **corrigido em 24/09** (`c556901`) |
| R3-05 | Cronômetro não era o tempo do exame | **corrigido em 24/09** |
| R4-01 | Tempo por contagem de tiques | **corrigido em 06/10** no simulador; no alvo falta medir |
| R4-02 | Entrar na tela andava o exame | **corrigido em 24/09** |
| R4-03 | Energia em float32 | **corrigido em 24/09** |
| R4-04 | `elapsedMs` volta a zero em 49,7 dias | **resolvido em 06/10** pelo teto de 24 h (D-4) |
| R8-01 | Um toque apaga a gravação | **corrigido em 07/10** no simulador |
| R8-02 | Teclas do tour do simulador apagavam a gravação | **corrigido em 24/09** |
| — | A energia só zera se a tarefa vir um estado fora da gravação | **resolvido**: a energia zera em `examFlowStartRecording()` (R-3), e a detecção por mudança de estado saiu em 06/10 |

### Fase 2 — integridade numérica e memória

| ID | Problema | Situação |
|---|---|---|
| R-5 | RQ infinito com VO2 minúsculo; sinal não conferido; CV "0 %" verde sem dado | **corrigido em 08/10** no simulador; a recusa do sinal negativo na entrada ficou para o contrato do MAG4 |
| R-9 | Corrupção latente no alocador do rasterizador de fontes | **corrigido em 08/10** no simulador; no alvo falta ler o contador de recusas |

### Fase 3 — só com a placa no depurador e o MAG na bancada

| ID | Problema | Situação |
|---|---|---|
| R-1 | Sem watchdog. Desde 17/11 as paradas que passam pelo `HmblPainelDeFalta` (falta do núcleo, `LV_ASSERT`, GPU presa) dão tela vermelha; a IRQ sem tratador (`Default_Handler`) e o laço vivo ainda congelam com a tela normal, confirmado no kit na bancada 9 (25/11, K8a) | aberto; vetado sem bancada (decisão do Thiago) |
| R-7 | Recepção da UART sem parser; byte com erro entra como bom (mexe em `mag_uart.c`; protegido até 13/11/2026, hoje não mais, mas só com a placa no depurador e o MAG) | parcial em 26/11/2026, com o protocolo B01.40: fila com leitor próprio e marca de corte, byte com erro descartado, leitor do quadro, backend do MAG no `DEMO=0` (simulador; nunca com o MAG). Falta: sequência 0xC0/0xC1/0xF1, batimento por 0xA0, reação às recusas, e a bancada |
| R-6 | Sem conferência de Haldane | aberto; depende de D-7 |

## 3. Outros problemas abertos

**Débitos técnicos para as etapas pré-clínicas** (decididos pelo RT em 25/09):

| ID | Débito |
|---|---|
| DT-1 | configuração de produção (`DEMO=0`) no build do CubeIDE, e a prova de que ele e o Makefile geram o mesmo binário |
| DT-2 | anomalias conhecidas e CVEs dos SOUP; avaliação do software legado |
| DT-3 | conformidade da LGPL ligada estaticamente |
| DT-4 | lacunas de processo da IEC 62304 (aprovação de documentos, quem executou cada teste, plano de integração, unidades, classe) |

| Origem | Problema | Situação |
|---|---|---|
| revisão de 23/09 | Dados sintéticos sem aviso na tela no build padrão (mexe em `demo_backends.*`) | aberto |
| revisão de 23/09 | `CALIB_EXPIRED` nunca dispara no firmware | aberto. Conferido no código em 02/12/2026: a regra existe (`evaluateCalibrationAge()` em `alarms.c`, vencida depois de `CAL_VALIDITY_H`), mas ela olha `calFactorsLastEpoch()`, e o único chamador de `calFactorsMarkDone()` no firmware é `calStore.c:189`, que só devolve a data já gravada. Calibrar não grava a data nova, então ela fica em 0 e a regra nunca acende no aparelho. No simulador o alarme acende porque os casos chamam `calFactorsMarkDone()` direto |
| revisão de 23/09 | Sem backend de áudio no firmware | aberto; depende da placa |
| preparação da bancada 2, 11/11 | Leitura do código atrás do desempenho que falta (item (a) da linha de cima): (a) os gráficos ampliados eram mandados redesenhar inteiros a cada 500 ms sem dado novo; (b) as telas com tarefa periódica regravavam o mesmo texto e a mesma cor, e o LVGL invalida mesmo sem mudança (tela inicial parada: 23 pedidos de desenho por disparo); (c) a busca dos melhores minutos relia e ressomava a janela inteira a cada posição, em `double` por software, no toque (AUD-CORE-APP-020); (d) cada letra TrueType faz uma ida e volta à GPU com a CPU esperando (`lv_draw_nema_gfx_label.c`); (e) na leitura do arquivo, o espelho dos gráficos relê a janela a cada 500 ms mesmo sem amostra nova; (f) a tarefa da monitoração segue rodando com outra tela na frente; (g) os timers das telas escorregam de fase em relação ao sensor | (a), (b) e (c) corrigidos em 11/11, com a tela idêntica; **medido no kit em 11/11** (`e9c1a38`, A1 → A2): tela inicial parada 12,8 → 2,0 quadros/s e pior quadro 28,9 → 8,0 ms; monitoração parada 12,6 → 2,1 e 46 → 27,5 ms; gráfico de uma curva parado 12,8 → 0,1 quadro/s; busca dos melhores minutos 173 → 87 ms, com o laço parado 247 → 160 ms (ainda fora); a troca entre monitoração, gráfico e tendências segue com pior quadro de 96 ms, dos quais 41,5 de leiaute e 53,7 de desenho, e é o próximo alvo; (d) medido em 11/11: 24 a 26 % do tempo só no quadro cheio artificial, e 2 a 6 % nos cenários reais com movimento; **decidido pelo Thiago em 11/11: o LVGL fica como está**, sem a mudança da espera por letra; (e) e (f) abertos (em (e) o desenho deixou de ser pedido, a leitura não); (g) é decisão clínica: muda o atraso entre a medida e a tela |
| perfil no kit, 11/11 | **Troca de página fora do critério de 55 quadros/s e 33 ms, e sem defeito único por trás** (perfil por função em `D:\arquivo-capnografo\bancada-2\perfil-*.txt`): a página de monitoração custa 59 ms para ser desenhada inteira (texto 15,6; arcos por software 9,3; preenchimentos 8,8; eventos de depois do desenho 5,0; o resto por objeto), e o esmaecimento a redesenha 3 a 4 vezes; a troca de vista para o laço 126 ms (toque 24,5, leiaute 42,5, desenho 58); o tique com leitura nova custa 14,3 ms. Medido e descartado: cache de estilo e `-O2` (11 % juntos), cache de instrução (6 %), kerning (a fonte não tem) | aberto; espera decisão do Thiago entre trocar a transição, baratear a página sem mudar a aparência, e rever o critério |
| análise da arquitetura gráfica, 12/11 | **Tela escura ao trocar de página, dois mecanismos:** (1) `guiShowPage()` esconde a página antiga e esmaece a nova a partir do transparente, e o primeiro quadro da troca é a página vazia, que no kit fica 50 a 100 ms na tela (visto no simulador, quadro a quadro); (2) o `flush_cb` libera o LVGL antes de o LTDC trocar de buffer, e o quadro seguinte pode ser desenhado no buffer que está na tela por até 16 ms (visto no código, contra o driver de referência do LVGL e o RM0456 §43; não medido). Caches, MPU, DMA2D e errata conferidos e fora de causa. Registro no cofre, `Arquitetura gráfica.md` | (2) **confirmado e corrigido em 12/11** (`2a3e333`): no kit, 55 % dos quadros de uma troca de tela começavam no buffer da tela, e o Thiago via rasgo; com a espera, 0 % e o rasgo sumiu. (1) medido no painel com o `E2`/`E3`: o Thiago não percebeu diferença; o esmaecimento fica, por decisão dele |
| auditoria do código, 12/11 | **Cada invalidação percorre as páginas escondidas:** no LVGL 9.5, `obj_invalidate_area_internal` chama `lv_obj_tree_walk(blur_walk_cb)` na tela inteira, sem pular objeto escondido; 817 dos 865 objetos estão escondidos. Simulador: cerca de 470 visitas por invalidação na troca de vista, cerca de 50 pulando os escondidos, quadro idêntico, bateria 1448/0 | **corrigido em 12/11** (uma linha em `lv_obj_pos.c`, DOC-SW-06 S-01), medido no kit: troca de vista com a pior volta de 125,8 para 77,5 ms; alternando telas, pior quadro de 95,7 para 64,6 ms |
| auditoria do código, 12/11 | **A GPU não é esperada antes da entrega do quadro** com `LV_OS_NONE`: a cópia de sincronia pode ler conteúdo incompleto | **corrigido em 12/11** (`9686731`): raro no kit (a maior espera foi 1,9 ms, numa entrega); a espera custa 1 µs com a GPU livre |
| auditoria do código, 12/11 | **Carregador BQ24295: `getRegister()` escreve 1 no registrador antes de ler** (`Devices/BQ24295/BQ24295.cpp`); na placa do produto corromperia a configuração do carregador | ~~aberto, por decisão do Thiago em 12/11: documentado e não corrigido agora; não afeta o kit~~ **corrigido em 25/11/2026** (`8d16c2b`): `getRegister()` só lê, com `HAL_I2C_Mem_Read`. Conferido no código em 02/12/2026. Sem placa do produto, não foi exercitado em hardware |
| bancada de 13/11 | **Tela de licenças travando ao arrastar:** o estado "rolando" do container refazia o estilo de todos os filhos (LVGL 9.5, `update_obj_state` com `LV_STYLE_PROP_ANY`), e o rótulo de 14,7 mil caracteres era remedido; 6 quadros/s | **corrigido em 13/11** (`98a2936` e `af8189f`, texto em blocos): pior volta de 531 para 70,5 ms, 6 para 19,1 quadros/s; o que sobra é desenhar ~970 letras por quadro |
| bancada de 13/11 | **Marcadores dos gráficos ampliados triangulados na CPU** (`nema_fill_rounded_rect_aa`): 120 por gráfico com a tendência cheia | **corrigido em 13/11** (`11e9f39`, círculo de hardware): tela do gráfico de 28,5 para 23,0 ms. Esconder os marcadores no arraste (31 quadros/s estáveis) também aplicado em 13/11, a pedido do Thiago, e conferido por ele no painel |
| bateria, 14/11 | **Caso "heap: com todas as telas criadas, sobra folga (32 KB livres, 12 KB contíguos)" falha às vezes** por fragmentação: maior bloco livre de 11,7 KB numa de 9 rodadas (nas outras ~20,6 KB; antes de 13/11, de 15 a 24 KB). O pool do simulador (ponteiros de 8 bytes) tem só ~13 KB de folga no pico | aberto: o piso é "de regressão, não especificação"; mudar o piso ou o pool do simulador é decisão do Thiago. O "sete ciclos" foi corrigido em 14/11 (esperava animação em curso) |
| kit, 14/11 | **O slider de brilho não mudava o painel:** só guardava o número; o kit ficava em 100 % e a placa do produto em 80 % fixos | **corrigido em 14/11** (`backlightApply()`, no arranque, no slider e ao restaurar a fábrica; piso de 10 %). Visto no kit pelo Thiago; na placa do produto (TIM15), a conferir quando ela existir |
| bancada 4, 13/11 | **As escalas dos gráficos ampliados prendiam a troca de gráficos em 31 quadros/s:** cada `lv_scale` se redesenhava inteira a cada quadro do deslize, e o tile do RQ/EE tem duas. Medido no kit com o contador de ritmo (R1): os pares com o RQ ficavam 76 a 90 % dos quadros em 2 varreduras do painel; FiO2/Energia, 75 % em 1 | **corrigido em 13/11:** as quatro escalas fixas são desenhadas uma vez numa imagem (`calCharts.c`, vetor fixo de 177 KB, fora do pool) e o temporizador do display passou a 8 ms (`main.c`). Deslizando pelos quatro: 34 para 83 % dos quadros a 62,6 q/s; 48,9 quadros/s e pior quadro de 26,3 ms no `main`. Tela igual pixel a pixel, conferida no kit (baixada por SWD) e na bateria; o Thiago: "está bem melhor, com certeza é um bom avanço para a meta". A escala da energia continua desenhada (muda de faixa) |
| bancada de 13/11 | **Qualquer mudança visual de estado refaz o estilo de todos os filhos** (LVGL 9.5); vale para todo container rolável com muitos rótulos | aberto; medido só nas licenças |
| bancada de 13/11 | **Terceiro framebuffer para passar de 31 quadros/s:** pico do pool do LVGL 237 KB de 512; cabe no build de produto | **desistido em 13/11**, por decisão do Thiago (o modo DIRECT com três buffers do LVGL 9.5 exigiria mudar o `lv_refr.c` para render) |
| revisão de 23/09 | Corrida no `DIEPEMPMSK` da USB (só a bancada) | aberto |
| revisão de 23/09 | Possível rasgo de imagem no `flush_cb` (inferência) | **confirmado e corrigido em 12/11** (`2a3e333` e `9686731`; ver a linha da análise da arquitetura gráfica, acima). Fechado em 14/11, a partir da revisão independente de 13/11 |
| bancada de 10/11 | No kit: (a) desempenho fora do critério de 55 quadros/s mesmo com o cache de glifo, na monitoração com gráficos (pior quadro 91 a 93 ms) e na abertura de exame (laço parado 246 ms, AUD-CORE-APP-020); (b) R16-05 medido, a numeração da GPU volta entre 1 e 6,4 h de uso; (c) símbolos do teclado como retângulos pretos | (a) aberto; (b) corrigido em 18/11/2026 (`4e0fca8`, junto em `9c4291e`): comparação circular em 24 bits e marca na lista 0, provado no kit forçando o contador a 0x00FFFFF0 (`g_clVoltas` 1, tela idêntica), DOC-SW-06 S-04; (c) corrigido em 10/11, DOC-SW-06 S-01 |
| revisão de 16/10 | 36 achados de quatro revisores independentes, cinco altos (R16-01 a R16-05), em `HM_BL/Docs/REVISAO-2026-10-16.md` | R16-01 a R16-04, R16-06 a R16-13 (o R16-11, a regra), R16-15, R16-18 a R16-30 e R16-36 corrigidos no simulador em 16 e 17/10, com as decisões D-10 a D-19 (§7 do documento); o R16-05 corrigido e provado no kit em 18/11/2026 (DOC-SW-06 S-04); o R16-17 corrigido e medido no kit em 03/12/2026, e o R16-34 em parte (CSS ligado); ficam R16-14, R16-16, R16-31 a R16-33 e o resto do R16-34, que pedem a bancada (com o fio do VBAT do R16-11), e o R16-35, no `mag_uart.c` (protegido até 13/11/2026; hoje espera a bancada com o MAG, como o R-7). Em 02/12/2026, conferido no código: a parte dos comentários envelhecidos do R16-35 já foi feita em 26/11/2026 (`b440bbf`, protocolo B01.40: o `mag_uart.c` descreve o RX lido, o ORE e o resistor externo); fica a parte de hardware, RX e TX sem resistor de puxada, que pede o resistor externo de 10k na placa |
| DOC-SW-06, 14/10 | LVGL 9.5.0 sem sistema operacional: a NemaGFX dá a tarefa de desenho por pronta antes de a GPU terminar (corrigido na 9.6.0, commit `40a64b3`). Outro mecanismo que o do `flush_cb` | aberto; aplicar e medir na bancada |
| DOC-SW-06, 23/10 | NemaGFX: imagem fora do alinhamento de 4 bytes sai com cores erradas (lvgl#9975, relatado no nosso kit); o `lv_conf.h` não pede alinhamento | aberto; ligar `LV_ATTRIBUTE_MEM_ALIGN` em 4 e olhar os ícones na bancada |
| DOC-SW-06, 23/10 | NemaGFX: com o substituto de glifo ligado, um caractere que falta deixa o resto do rótulo em retângulos brancos (lvgl#9966, corrigido na 9.6.0, `672e8f5`). O simulador não mostra | aberto; aplicar a correção ou desligar o substituto, e conferir na bancada |
| DOC-SW-06, 23/10 | NemaGFX: retângulo arredondado semitransparente com um triângulo mais escuro (lvgl#7337); aqui, só as barras de rolagem | aberto; olhar na bancada |
| DOC-SW-06, 23/10 | BQ24295: `getRegister()` grava 0x01 no registrador antes de ler (defeito da porta para a HAL); nos registradores 00 a 07 desligaria a carga ou o temporizador de segurança dela | ~~aberto, latente: hoje só se leem 0x08 e 0x0A, que são só de leitura. Corrigir antes de ligar qualquer getter ou setter~~ **corrigido em 25/11/2026** (`8d16c2b`; a mesma linha de 12/11, acima). Conferido no código em 02/12/2026; não exercitado em hardware |
| DOC-SW-06, 23/10 | BQ27441: sem os 66 µs de barramento livre que a TI exige entre pacotes; leitura que falha vira "0 %" na barra, porque só a tensão é conferida. E a `String` do carregador, montada a cada segundo sem ser lida | aberto; com o módulo de energia, na placa do produto. A `String` do carregador **saiu em 25/11/2026** (`987d0ec`, `powerManager.cpp`; conferido em 02/12/2026); seguem abertos os 66 µs e a leitura que falha virar "0 %" (AUD-CORE-APP-044) |
| revisão de 23/09 | Drivers `SensorSpo2`/`EtCO2` no binário | **fechado em 14/10**: apagados do repositório; nenhum símbolo deles no ELF (P-21) |
| revisão de 23/09 | Pilha sem guarda, `_sbrk` sem limite, ECC da SRAM3 não conferida | aberto; o `_sbrk` foi resolvido em 26/11/2026 (recusa e para com `g_falta` 8) |
| revisão de 23/09 | Compila só com `-Wall` | **fechado em 14/10, no Makefile**: `-Wall -Wextra -Wno-unused-parameter`, sem aviso novo. Uma passada com `-Wshadow`, `-Wformat=2`, `-Wduplicated-cond`/`-branches`, `-Wlogical-op`, `-Wnull-dereference` e `-Wdouble-promotion` não achou defeito no código próprio. O build do CubeIDE segue só com `-Wall` |
| `AUDITORIA_TEMAS.md` | A-02 (tema se perde no reinício no MCU), A-05 a A-13 | **A-07, A-09, A-10, A-11 e A-13 feitos em 14/10.** Abertos: A-02 (mexe em `demo_backends.*`, protegido até 13/11/2026), A-05 (mensagem de alarme em 3,74 no ardósia) e A-08 (curvas só por matiz), que são decisões de desenho; A-06 (pacote B, fora do repositório) e A-12 (duas ST-LINK, só na bancada) |
| auditoria externa de 22/09 | Duas cópias do simulador no quiosque; texto de alarme por baixo do "i" e do sino; curva de EE perto do vermelho de alarme em daltonismo; teclas do tour no quiosque (corrigido em 24/09); o app não reabre se cair | aberto, exceto o indicado |
| interface | Faixa âmbar escura perto do vermelho de "Apagar" em deuteranopia (ΔE 2,3) | aberto; decisão de manter na 1.0.13 |
| `scripts` | `check-arm*.sh` apontam para caminhos antigos | **fechado em 14/10**: os scripts não existem mais no repositório (saíram com o `MDCAP_FW`); o build pelo Makefile, que liga, e o `tools/verifica-nul.sh` os substituem |
| capturas de 06/10 | O roteiro de captura gravava o **ar** no lugar do paciente desde o R-2 (25/09): curvas no piso do eixo nas telas com exame, e a tela 34 com os gráficos vazios. Defeito do instrumento, e não do produto | **corrigido em 06/10**, com as telas 09, 10, 19 e 22, que saíam vazias ou com "Falha ao gravar"; a bateria passou a percorrer o roteiro (`runRoteiroTests`) |
| R-4, 06/10 | O teto de 24 h encerra o exame sem aviso próprio, e convive mal com o exame contínuo de vários dias (P-23) | aviso feito em 13/10 (texto e cor próprios, na monitoração e na tela inicial); **aberto** o recomeço do exame contínuo, decisão clínica |
| capturas de 13/10 | Com RQ zero (sem medida, exame encerrado e máscara fora) os arcos de substrato mostram "GORD 100 %" e "CARB 0 %": é o mesmo "sem dado mostrado como valor" que o R-5 tirou do CV | **fechado em 14/10**: `--` em cor neutra nos dois arcos e no RQ (cartão e pílula); RQ medido fora de 0,70-1,00 segue em âmbar (P-12) |
| capturas de 14/10 | "1 exames", "1 exams", "1 exámenes": a contagem de exames da busca de paciente e do cartão da tela inicial saía sempre no plural | **fechado em 14/10**: `txtExams()`, casos "plural: …" |
| capturas de 14/10 | As telas 09, 29 e 40 do roteiro mudam de uma rodada para outra sem mudança de código (último ponto da curva, energia de 19 ou 21 kcal, CV de 10 ou 11 %): as demonstrações partem do laço de sensores simulado, que anda pelo relógio real | **fechado em 14/10**: na captura o relógio do LVGL anda em tiques fixos (`s_tickVirtual`), e três rodadas da mesma árvore deram as mesmas 41 fotos; `tools/compara-capturas.py` |
| capturas de 06/10 | `examFlowEnterSetup` e `examFlowEnterCalibration` trocam o estado **mesmo gravando**, sem fechar a gravação: ela fica aberta no armazenamento e toda gravação seguinte é recusada até reiniciar. A navegação não chega lá gravando; o roteiro de captura chegava, e as telas 19 e 22 saíam com "Falha ao gravar" pelo menos desde 22/09 (P-24) | **corrigido em 07/10**: as duas funções não entram gravando (RS-FLX-15) |
| capturas de 06/10 | Em "Pronto", antes de gravar, a tela mostra as curvas do exame anterior, inclusive de outro paciente: o histórico só zera ao começar a gravar (P-25) | **corrigido em 12/10** no simulador (D-9): a história zera ao começar um exame novo, e a preparação não a alimenta |
| R-5, 08/10 | VO2, VCO2 ou fluxo **negativos** não são recusados na entrada. Fora do exame são aplicados (RQ e REE valem zero); durante o exame a plausibilidade os acusa. Recusar na entrada, em qualquer estado, acenderia alarme técnico na tela inicial se o analisador entregar ruído em torno de zero ao ler o ar | aberto; depende do contrato do MAG4 (R-6) |
| R-5, 08/10 | O CV da monitoração usa desvio populacional e o do resultado, amostral: os dois números não são o mesmo para o mesmo trecho (revisão de 23/09, M-3) | aberto; decisão do RT |
| R-9, 08/10 | A guarda de `MemVertex` do rasterizador de fontes não tem caso na bateria: só se alcança com um arquivo de fonte de glifo com mais de 511 vértices | fechado em 14/10 (`cb28e87`): caso em `runFase2R9Tests()` com o vetor posto quase cheio à mão; a guarda do glifo composto segue sem caso (PEN-132, 03/12) |
| toque real de 07/10 | Os modos `--nota` e `--arrasto` do toque real **deixaram de chegar ao que testam**. Andavam pelo roteiro de captura com PageDown; a tela 14 do roteiro deixa um exame gravando, e desde o R8-02 (24/09) as teclas do roteiro são recusadas gravando. Em 07/10 o `--nota` saiu inválido (código 3), parado na tela 14. O `--arrasto` tinha um segundo defeito atrás desse: depois da tela 30 apertava F9, que desde 06/10 aborta o exame e monitora sem gravar. Nas emissões de 24/09 e de 06/10 os dois constaram como "não refeito", e ninguém viu que não rodavam mais. Defeito do instrumento, e não do produto | **corrigido em 08/10**: o `--nota` chega pelo fluxo real (F2 e dois cliques de mouse); o `--arrasto`, por um gancho de teste do simulador (`HM_BL_TOUR=30`), que passa pela mesma guarda das teclas e só vale no arranque. Os dois saem com código 0, e nove sabotagens, uma por build, foram pegas (DOC-SW-08 §3) |
| D-20, 27/10 | O PROT pelo nitrogênio urinário digitado pede conferência clínica: as constantes (5,92 e 4,75 L por grama de N), a faixa de 0,5 a 60 g/24 h, o RQ não proteico fora de 0,707 a 1,00 (hoje limitado como o RQ, sem aviso) e o REE, que segue pela Weir abreviada com o nitrogênio conhecido | aberto; equipe clínica |
| auditoria de 30/10 | 58 achados em `HM_BL/Docs/AUDITORIA-CORE-APP-2026-10-30.md`, quatro altos: aviso da D-14 sem efeito no arranque real (001), gráficos de outro exame (002 e 003), sem configuração de produção (004). Prioridades na §16 dela | em 31/10: corrigidos 001, 002, 003, 005, 006, 007, 012, 013, 017 e 018, e 019 em parte; à noite, 030 a 034, 037 a 041, 043, 046, 048, 049, 051, 052 e 055; 027 só no roteiro da bancada e 056 só em comentário. Os outros abertos. As decisões pedidas estão no DOC-SW-15: os itens 1 a 7 foram decididos pelo RT e implementados em 18/11 (`87bc6e0`); os 8 a 15 da §14 seguem abertos |
| N-7, 23/09 | Sem `sensorsTick` periódico não há alarme de enlace; em `DEMO=0` ele não roda. Estava fora deste registro | o tique roda nos dois builds desde 26/11/2026 (`sensoresBomba`); falta a cadência do MAG real (P-44). Desde 31/10 o enlace ao menos nasce caído no alvo (AUD-CORE-APP-043) |
| N-3, 23/09 | `examFlowStartSetup` descarta a gravação sem encerrar o MAG | **corrigido em 31/10**, com o AUD-CORE-APP-017: o arquivo abre antes de falar com o MAG, e cadastro novo encerra o analisador |
| controle P8, 31/10 | Folga curta no heap do LVGL. Com todas as telas criadas sobram 43 KB de 465, maior bloco de 15 KB, pico de 448 KB, em ponteiro de 8 bytes. Ao esgotar, o que acontece depende de onde: criar um teclado para no assert do LVGL, e o `update_obj_state` escreve no NULL do `lv_malloc_zeroed`. Não há vazamento em 20 ciclos. Depois do painel de confirmação da calibração, na rodada oficial: 40.832 B livres, maior bloco de 24.552 B | aberto. Medir na placa por SWD, e então decidir entre aumentar `LV_MEM_SIZE` e criar telas sob demanda. Os casos "heap: …" guardam a regressão. Medido no kit na bancada 9 (25/11, K7), com ponteiro de 4 bytes: marca d'água de ~264 de 512 KiB depois de abrir todas as telas |
| R16-17, 16/10 | MSI como relógio do sistema, sem margem garantida para a UART4: DOC-SW-14 §4 | **corrigido em 03/12/2026**: PLL1 do HSE (M=4, N=80, R=2, como no port de referência). No kit, bancada 12: +0,001 % em 605 s, contra +0,954 % (bancada 9) e +0,91 % (bancada 12) com o MSI. Falta medir o baud da UART4 com o MAG real (P-45) |
| R16-34, 16/10 | Sem supervisão do HSE (CSS) | **CSS ligado em 03/12/2026** (`HAL_RCC_EnableCSS`), conferido no `RCC_CR` pelo SWD. A falha do HSE leva ao NMI e à `FALTA_NMI` (g_falta 6, LED); a tela vermelha pode não sair, porque o clock de pixel também vem do HSE. O `NMI_Handler` relê o clock (`SystemCoreClockUpdate`) para o LED piscar no ritmo certo depois que o hardware passa o SYSCLK para o MSI. A reação não foi provocada no kit. O erro do LTDC segue sem supervisão |
| R16-33, 16/10 | Faixa do PLL3 errada: **confirmado no RM0456**. Corrige-se sobrescrevendo `MX_LTDC_ClockConfig`, sem mexer no BSP | aberto; aplicar e medir na bancada |

### 3.1 Perguntas abertas que estavam só no cofre (revisão de 24/11, D-12)

Trazidas em 02/12/2026 do cofre do projeto
(`D:\arquivo-capnografo\MDI\Capnografo\Decisões pendentes.md`), uma linha por
pergunta, como estavam lá. **Nada aqui foi decidido.** As já respondidas ou
feitas (riscadas no cofre) não entram; as que já tinham linha própria acima
(troca de página, timers em fase com o sensor, folga do heap, aviso de
demonstração, relógio do MSI, IRQ sem tratador no R-1) também não. Quando o RT
decidir, a resposta vai para o cofre e para esta tabela.

| Origem | Pergunta | Situação |
|---|---|---|
| revisão ampla de 01/12 | Calibrar com o MAG zerando: a recusa do 0xC1 é ignorada e a tela aprova. Bloquear a calibração enquanto o MAG zera? | aberta; decisão do RT |
| revisão ampla de 01/12 | Toque perdido (AUD-CORE-APP-021) não tem perigo registrado no DOC-SW-07. Registrar? | aberta; decisão do RT |
| revisão ampla de 01/12 | Bateria baixa: o produto precisa de alarme? Hoje só o ícone muda | aberta; decisão do RT |
| auditoria de 30/10, fora da folha do DOC-SW-15 | Alarme de toque perdido (021), desligar gravando (025), DAC ou buzzer (024), curvas do exame encerrado na D-9 (035), "1.850" ou "1850" (045), padrão de alarme contra a IEC 60601-1-8 (019) | abertas; decisão do RT |
| verificação de 02/11 | Exame encerrado pelo teto e apagado: o que a tela inicial deve dizer, e o nitrogênio que fica nos arcos? | aberta; decisão do RT |
| verificação de 02/11 | Marca retida por falha de gravação: vai com o instante do toque ou com o da amostra que entrou? | aberta; decisão do RT |
| bancada de 10/11 | Monitoração atualiza 2 vezes por segundo (`CAL_TASK_MS` 500): manter, ou curvas mais frequentes? | aberta; decisão do RT |
| auditoria do código, 12/11 | Depois do `F1`, o que mais atacar sem mudar a tela: rótulos do tique com tamanho fixo, pausar o timer da monitoração fora da tela, tirar "rolável" de rótulos, a métrica da fonte? | aberta; decisão do RT |
| auditoria do código, 12/11 | O que muda a tela, para decidir: pontas retas nos arcos, transições do tema, borda mais larga ao pressionar | aberta; decisão do RT |
| LVGL 9.6, 11/11 | Juntar o ramo `lvgl-9.6` ao `main`? Verificado só no simulador; falta gravar no kit e medir | aberta; decisão do RT, depois da bancada |
| sessão autônoma de 13/11 | Linha de 60 % da FiO2: desenhar como um traço só, no lugar dos 60 marcadores? | aberta; decisão clínica e visual |
| sessão autônoma de 13/11 | Fonte TrueType no `nema_gfx_evaluate`: pôr a mesma guarda do `label.c`, como quinto ponto de SOUP? Gravidade baixa | aberta |
| sessão autônoma de 13/11 | ~~O `licRam` ocupa 14,7 KB de `.bss`, e nenhum documento o diz~~; e o S5 das licenças (o `tools/controles/licencas.py` espera só o prefixo `RS-IHM-10:`) | `licRam` **documentado em 03/12/2026** (DOC-SW-04 §2.2: 14.733 B nos `.map` de `DEMO=1` e `DEMO=0`); o S5 segue aberto; sem decisão clínica |
| auditorias de 16 e 17/11 | Energia acumulada soma também os trechos inválidos, e a média os descarta. O que o acumulado deve fazer? | aberta; decisão clínica |
| auditorias de 16 e 17/11 | Amostra gravada: valor do instante (hoje) ou média do intervalo? | aberta; decisão clínica |
| auditorias de 16 e 17/11 | "Sem ventilação" no modo Espontâneo: depende do que o MAG manda nesse modo | aberta; depende do MAG |
| auditorias de 16 e 17/11 | Pausa do som cala condição nova de mesma prioridade por até 120 s; e, sem histerese, alarme oscilando não pode ser pausado. Conferir com a IEC 60601-1-8 | aberta; decisão do RT |
| auditorias de 16 e 17/11 | Calibração com data adiante do relógio nunca vence: dar por vencida quando a data passa de agora mais uma margem? A margem é clínica | aberta; decisão clínica |
| revisão de 18/11 | RS-ALM-10 (A-M3): a falha de gravação se apaga também quando o exame sai de cena. Aprovar a regra nova e reescrever o requisito, ou voltar ao comportamento antigo? | aberta; decisão do RT |
| revisão de 18/11 | Parada só visual (B-8): no produto, a parada deve forçar um tom contínuo no buzzer? | aberta; decisão do RT |
| revisão de 18/11 | "Toda parada" (B-1): tratador em C para a IRQ sem tratador e teto na espera `nema_wait_irq_brk`, provados no kit. Fazer? | aberta; decisão do RT, com bancada |
| revisão de 18/11 | Rajada do alarme (A-M1): recomeça a cada troca de prioridade, inclusive na descida. Confirmar contra a IEC 60601-1-8, ou recomeçar só na subida? | aberta; decisão do RT |
| revisão de 18/11 | Pergunta do "Repetir" com nome longo (E-M2): cortar com reticências numa linha (hoje) ou usar duas linhas? | aberta; escolha visual |
| revisões de 24/11 | Alarmes de calorimetria desligados (C-A1): FiO2, VO2, VCO2, REE e RQ devem nascer ligados? Com que limites? | aberta; decisão clínica |
| revisões de 24/11 | Histerese e atraso (C-M2): um passo do limite, ou N leituras seguidas fora; atraso curto para a FiO2? | aberta; decisão clínica |
| revisões de 24/11 | Cor da baixa prioridade (C-M3): azul nos três temas, e a média do tema claro marrom-alaranjada | aberta; decisão do RT |
| revisões de 24/11 | FiO2 mínima ajustável até 15 %, abaixo dos 18 % da ISO 80601-2-55, se ela se aplicar | aberta; decisão do RT |
| revisões de 24/11 | Log de alarmes: não existe. É preciso? | aberta; decisão de produto |
| revisões de 24/11 | Quadro repetido: 10 min de quadro idêntico passam como medida de agora. Detectar? | aberta; depende do MAG |
| revisões de 24/11 | Armazenamento cheio (B-5): o exame mais antigo é descartado sem aviso; nenhum requisito trata disso nem do desgaste da flash | aberta; decisão do RT |
| revisões de 24/11 | Cabeçalho duplo do exame (B-1): mudar o formato do arquivo antes de existir backend real? | aberta; decisão do RT |
| revisões de 24/11 | Liberação dos pacotes (D-09): confirmar quem recebeu cada ZIP, e criar as tags `v1.0.14`, `v1.0.15` e `v1.0.16`? | aberta; só com o OK do RT |
| revisões de 24/11 | MAG reiniciado com o estado PRONTO (A3): revogar o PRONTO quando o enlace cai? E com o exame em curso? | aberta; pergunta ao fabricante e ao RT |
| revisões de 24/11 | Bloco de limites ausente depois de já gravado (B-4): deve alarmar `LIMITS_LOST`? | aberta; decisão do RT |
| revisões de 24/11 | Condição nova de mesma prioridade durante a pausa (C-M4) não rearma o som; ficou sem caso de propósito | aberta; decisão do RT |
| bancada 9 | Versão "1.0.0" na tela de Serviço (o2): amarrar à versão dos pacotes ou ao commit? | aberta; decisão do RT |
| bancada 9 | "Tempo ligado" depende do relógio (o3): contar pelo `HAL_GetTick`? | aberta; decisão do RT |
| bancada 9 | Pisca da alta 300/200 ms (o7, AUD-CORE-APP-019): aceitar ou acertar para 250/250? | aberta; decisão do RT |
| bancada 9 | Bloco de limites de firmware anterior (B-7): aceitar o bloco menor e aplicar as entradas presentes? | aberta; decisão do RT |
| manual do usuário, 25/11 | Como se desliga: qual é a tecla do produto? Haverá "Desligar" na tela, com pergunta se houver exame gravando? | aberta; decisão do RT |
| grupo 1 sem bancada, 25/11 | Padrão de codificação: adotar MISRA C:2012 com desvios documentados? Linha de base de 02/12: 3.909 apontamentos em 57 regras, só em `DEMO=1` | **decidida em 08/12/2026: MISRA C:2025** (DOC-SW-16). Abertos os desvios D-1 a D-5 e a compra do texto normativo |
| grupo 1 sem bancada, 25/11 | Caso que toca no sino da barra de status (a bateria nunca dispara o `silenceEvent`) | aberta; não pede decisão, falta escrever |
| protocolo do MAG B01.40, 26/11 | FiO2: o quadro do MAG não traz; hoje 20,93 % fixos, provisório. Assumir ar ambiente, mostrar "--" ou pedir o campo ao fornecedor? | aberta; decisão do RT |
| protocolo do MAG B01.40, 26/11 | Tela inicial e monitoração antes de gravar: mostrar o estado do MAG (aquecendo, calibrando, pronto) no lugar dos números? | aberta; decisão do RT |
| protocolo do MAG B01.40, 26/11 | Faixa de VE (0xC4 alta, 0xC5 baixa): qual usar e quando? | aberta; decisão do RT |
| protocolo do MAG B01.40, 26/11 | Fluxo pela resposta do MAG (0xC0 e 0xC1 até o 0xF1, no lugar dos 40 s): aprovar o desenho do §2 de `HM_BL/Docs/PROPOSTA-FLUXO-MAG-B0140.md` | aberta; decisão do RT |
| protocolo do MAG B01.40, 26/11 | Perguntas ao fornecedor (duração do zeramento, STPD/ATPS, FiO2, três casas, recusas, Autocal, desligamento por inatividade, VE inspirado ou expirado, validade da calibração), lista no `ESPEC_INTERFACE_MAG4.md` | aberta; quem envia é o Thiago |
| protocolo do MAG B01.40, 26/11 | Eletrônica do produto: resistor de puxada no TX e no RX do MAG (R16-35) | aberta; placa do produto |

## 4. Decisões pendentes

D-6 a D-8, no DOC-SW-03 §8, e as perguntas da auditoria de 30/10 (§14 dela) que seguem abertas: as 1 a 7 já foram decididas (DOC-SW-15, 18/11).

As perguntas abertas das revisões de 18/11 e 24/11 e da bancada 9 estão no cofre do projeto (`Decisões pendentes.md`). ~~Trazê-las uma a uma para a §3 deste documento ficou pendente (revisão de 24/11, D-12).~~ Trazidas em 02/12/2026 para a §3.1, uma linha por pergunta; o cofre continua sendo onde o RT anota a resposta.

## 5. Registro de tendência: famílias de erro de processo

Trazido para o repositório em 25/09/2026. Até ali, esta parte vivia só nas notas
de trabalho do assistente, fora da gerência de configuração (achado DOC-17 da
auditoria da documentação). Cada família já se repetiu pelo menos duas vezes.

| Família | Ocorrências registradas | O que o processo faz hoje contra ela |
|---|---|---|
| **Teste que passa sem testar** | caso que lê o modelo com a tela errada; caso que passa conforme a data do dia; dado sintético que cabe nos critérios de quem o escreveu; caso condicional que deixou de rodar sem falhar (24/09); requisitos "verificados" por casos que não verificam (auditoria de 25/09) | controle negativo, uma sabotagem por build; comparação da lista de nomes; data forçada nos testes de calendário |
| **Ferramenta que falha calada** | ripgrep que pula arquivo com byte NUL; `find` do DOS no lugar do Unix; `ld` que deixa `.exe` zerado; `Get-ChildItem` que pula caminho longo; heredoc que come a barra invertida | conferir código de saída e tamanho; busca confirmada com `git grep`; scripts pela ferramenta de escrita |
| **Afirmação velha que fica** | documento que continuou dizendo que a GPU nunca rodou; texto de entrega que dizia que a tela não acende; nota de memória sobre o `NEMA=0` que ficou velha (25/09) | procurar o valor antigo em todos os documentos antes de dizer "resolvido"; conferir no código antes de citar |
| **Estado que atravessa fronteira** | pasta nova que não é estado limpo (o simulador guarda em AppData); histórico da monitoração entre exames (R3-01); bateria sem persistência que esconde estado gravado; tela do roteiro de captura que deixa um exame gravando para a seguinte (P-24, e as teclas trancadas na tela 14, de 07/10) | `HM_BL_EXAMS` numa pasta vazia; casos que cruzam a fronteira de exame; cada modo do toque real monta o próprio ponto de partida, num simulador novo |
| **Teste verde em caminho que o produto não percorre** | `HM_BL_THEME` que aplicava o tema antes do `main_app()`; `itReinicia()` com a ordem de arranque invertida, que deu a D-14 por pronta sem funcionar (30/10); `calChartsSetSource(0)` à mão na preparação; a bateria que começava por relógio, com o splash em pé; alarme medido com tique de 10 ms, e o produto usa 100; exame que começa de IDLE, caminho que a tela bloqueia | caso que atravessa o arranque real; preparação de teste não chama o que o produto não chama |
| **Integração que o build não pega** | toque sintético que não é o toque do Windows; plataforma `offscreen` que não é a normal; defeitos de integração da §5 do relatório | toque real (`InjectTouchInput`); rodar na plataforma normal; revisão independente |
