# 14 — Verificações da auditoria de 30/10/2026

| | |
|---|---|
| **Documento** | DOC-SW-14, Verificações da auditoria de `Core` e `Application/App` |
| **Apoio a** | DOC-SW-08 (verificação) e DOC-SW-13 (interface com o hardware) |
| **Base** | commit `c856017`, o da auditoria. Os resultados valem para esse código |
| **Situação** | registro das conferências feitas. Nada aqui é ensaio em placa, nem declaração de conformidade |

## 1. Para que serve

A auditoria (`HM_BL/Docs/AUDITORIA-CORE-APP-2026-10-30.md`) diz o que está errado. Este documento guarda **como foi conferido**: contra quais documentos da ST, com que números, e o que foi executado. É o lugar para voltar quando alguém perguntar de onde saiu um valor, ou quando a ST publicar revisão nova.

Os IDs `AUD-CORE-APP-NNN` são os da auditoria.

## 2. Documentos de referência

Fornecidos pelo Thiago em 30/10/2026. **Não ficam no repositório:** são da ST, e o RM0456 tem 74 MB. O SHA-1 identifica exatamente a versão consultada.

| Documento | Versão | O que é | Páginas | SHA-1 do PDF |
|---|---|---|---:|---|
| DS14102 | rev 5, maio/2026 | datasheet do STM32U5G5/G7/G9 | 347 | `6bbb5a07cb2ba3ea68ca967235f81bacbdfa0915` |
| UM3223 | rev 2, novembro/2025 | manual do kit STM32U5G9J-DK2 | 39 | `b21670165f5eaed5f98d51db2a707bb38aff3cfc` |
| ES0595 | rev 4, julho/2026 | errata do STM32U5Fxxx e U5Gxxx, silício rev. Z | 36 | `45d7f2ee239c4a2b352fffd7d17eb4114a7cce8b` |
| RM0456 | rev 7, março/2026 | manual de referência da série STM32U5 | 3651 | `7bea35e83146366476055eb149955c884f40f6e3` |

Além deles, o resumo do kit (`stm32u5g9j-dk2.pdf`), sem dado que mudasse alguma conclusão.

**Como foram lidos:** por extração de texto e busca, nas partes que tocam o firmware, e não linha a linha. A extração pode desalinhar tabela: na tabela 3 da errata, a numeração saiu deslocada, e a que vale é a do índice do PDF (2.2.1 é o PC13, 2.2.12 é o MSI em modo PLL). O texto extraído está guardado (§8).

## 3. Conferência item a item

| Item | Documento | Resultado |
|---|---|---|
| UART do MAG no CN1 | UM3223 tabela 12 | **Confirmado:** PC10 no pino 16, PC11 no pino 18 |
| Limites do PLL | DS14102 tabela 87 | **Confirmado:** entrada de 4 a 16 MHz, VCO de 128 a 544 MHz, saída até 160 MHz em Range 1. PLL1: 4 MHz e VCO 320. PLL3: 4 MHz e VCO 500. A entrada de 4 MHz é exatamente o piso |
| 160 MHz, tensão e alimentação | DS14102 §3.9, código de pedido | **Confirmado:** Range 1 até 160 MHz; `Q` é pinagem com SMPS, e `main.c:612-613` pede os dois. Falta conferir os retornos (R16-32) |
| Mapa de SRAM | DS14102 §3.5.2 | **Confirmado:** 768 + 64 + 832 + 832 + 512 = 3008 KB. Com ECC, 256 KB da SRAM3 têm ECC e 512 KB ficam sem |
| SRAM4 no linker script | DS14102 §3.5.2 | **Divergência resolvida:** é a memória do LPBAM; `.ld:38` está certo e `.ld:18` ("domínio de backup") errado. Quem fica em VBAT é a BKPSRAM |
| Relógio do LTDC | DS14102 §5.3 | **Confirmado:** até 100 MHz; usamos 25 MHz |
| Encapsulamento do kit | DS14102 código de pedido | `T` = LQFP: o kit está sujeito à errata do PC13. UFBGA não está |
| Cristais | UM3223 §7.6 | **Confirmado:** HSE 16 MHz (X2), LSE 32,768 kHz (X1) |
| Display | UM3223 tabela 10 | **Confirmado:** DISP em PE4, BL em PE6 (`TIM3_CH4`, DS14102 tabela 27), `PD0` e `PD1` são LCD_B4 e LCD_B5. "Pinos livres" (AUD-CORE-APP-048) está errado |
| Toque | UM3223 §8.5 | **Confirmado:** I2C2 em PF0/PF1, endereço 0x5D (0xBA em 8 bits, como no BSP), interrupção em PE5 |
| LEDs | UM3223 §8.4 | **Confirmado:** vermelho em PD2, verde em PD4 |
| Botão do usuário | UM3223 §8.4 | **Pressionado = ALTO.** `PWR_WAKEUP_PIN2_LOW_1` (`power.c:109`) acorda com o botão solto: AUD-CORE-APP-025 passa de suspeita a confirmado por documento |
| Wait states da flash | RM0456 tabela 54 | **Confirmado:** 4 WS até 160 MHz em Range 1 (`FLASH_LATENCY_4`) |
| Wait states da SRAM | RM0456 tabela 47 | **Confirmado:** 0 WS até 160 MHz em Range 1; o firmware não mexe em `WSC` |
| Booster (EPOD) | RM0456 §10.5 | **Confirmado:** a HAL desliga, configura e espera o `BOOSTRDY` (`stm32u5xx_hal_rcc.c:1441`) |
| Ordem VOS e SMPS | RM0456 §10.5 | **Sem problema:** o aviso de reduzir a frequência antes de trocar de regulador só vale de 85 a 125 °C, e a troca é feita a 4 MHz |
| Buraco da ECC da SRAM3 | RM0456 figura 22 | **Confirmado:** `0x19 0000` a `0x19 FFFF`, ou seja `0x20190000` a `0x2019FFFF` no mapa da RAM. **Conferido em 03/12/2026** nos `.map` da bancada 12 (`hse-nmi\D1-U0` e `D0-U0`): nas duas configurações o buraco cai inteiro dentro de `.bss.FB1` (`main.o`, `0x2010C1C0` a `0x201C79C0`, 0xBB800 B), e não no pool. O `escMem` (`0x201CC820`) e o pool da LVGL (`work_mem_int`, `0x20246A90` em `DEMO=1`) ficam acima. A frase anterior ("e do pool em `DEMO=0`") não se confirma nos mapas atuais: o `demoExams` (`demo_backends.o`, 0x50020 B em `0x200003C0`) está nos dois, antes do FB2, e o FB1 sai no mesmo endereço. O texto do RM cita `0xB0000`, que é o desenho do U575 |
| Faixa do PLL3 (R16-33) | RM0456 §11.8.11 | **Defeito confirmado:** 00, 01 e 10 = 4 a 8 MHz; 11 = 8 a 16 MHz. `RCC_PLLVCIRANGE_1` vale 11, e a entrada é de 4 MHz. O erro é do BSP da ST (`lcd.c:412`), e o PLL1 está certo. Corrige-se sem mexer no BSP: `MX_LTDC_ClockConfig` é fraca (`lcd.c:391`). O efeito elétrico continua por medir, e o painel rodou assim |
| Tolerância de baud da UART4 | RM0456 tabela 680 | **3,33 %** no total dos erros dos dois lados: BRR 1389 tem nibble baixo diferente de zero, 8N1, `OVER8 = 0`, `ONEBIT = 0`. Ver §4 |
| Sombra do LTDC | RM0456 §43.4 | **Regra não respeitada:** AUD-CORE-APP-058 |

## 4. O MSI em números (R16-17)

> **Resolvido em 03/12/2026:** o PLL1 passou a sair do cristal HSE de 16 MHz (M=4, N=80, R=2), com o CSS ligado (R16-34). No kit, bancada 12: +0,001 % em 605 s, contra +0,91 % com o MSI. O baud da UART4 passa a vir de cristal, mas não foi medido com o MAG real. O texto abaixo é a análise que levou à troca.

O PLL1 saía do MSI em 4 MHz, sem modo PLL. Limites do DS14102 tabela 83:

| Parcela | Limite |
|---|---|
| Calibração de fábrica, 30 °C e 3 V | 3,98 a 4,06 MHz (−0,5 a +1,5 %) |
| Deriva com a temperatura, TJ de −40 a 130 °C | −4 a +2 % |
| Deriva com VDD de 2,4 a 3,6 V | −1 a +1 % |
| **Soma, pior caso dos limites** | **cerca de −5,5 a +4,5 %** |

Os 0,34 % do DOC-SW-13 são uma medida de uma placa, na bancada: não são garantia. **A faixa inteira de TJ é maior do que o uso à beira do leito, e a tabela não dá valor intermediário.** Dá a ordem de grandeza do que entra em `t_s`, energia acumulada, janela de 5 min e teto de 24 h (até cerca de 1 h em 24 h), enquanto o início do exame vem do RTC, a cristal.

**E entra no baud da UART4,** que sai do PCLK1. O RM0456 §66.5.9 dá **3,33 %** para a soma do transmissor, da quantização, do receptor e da linha. A quantização é desprezível (115.191 bps), mas o limite de pior caso do MSI (−5,5 a +4,5 %) passa do orçamento, e a deriva de temperatura sozinha chega a −4 %, antes de contar o relógio do MAG. Isso não quer dizer que a UART vai falhar a 25 °C: quer dizer que o projeto não tem margem garantida, e que falha por temperatura apareceria como quadro ruim esporádico, difícil de atribuir. **Pesa a favor de resolver o R16-17 antes do R-7.** O caminho já existe: o port de referência roda o PLL1 do HSE. **Não trocar por modo PLL do MSI sem tratar a §2.2.12 abaixo.**

**Conta da UART4:** 160.000.000 / 1389 = 115.191 bps, 0,008 % abaixo de 115.200. BRR 1389 é `0x56D`, com nibble baixo diferente de zero, e por isso vale a tabela 680, e não a 679.

## 5. Errata ES0595 × firmware

**A errata não lista nenhuma limitação de LTDC, GPU2D, ICACHE, DCACHE, GPDMA, OTG_HS nem do PLL do RCC.** Logo, R16-05 e o rasgo no `flush_cb` não têm explicação conhecida no silício: o defeito, se houver, é de software. Não é prova de ausência.

| Seção | Limitação | Situação no firmware |
|---|---|---|
| 2.2.1 | LSE perturbado por transições no PC13, em LQFP, sem contorno | **Aplica-se ao kit.** O código não usa o pino, mas o botão azul é físico: apertá-lo gera a transição, com ou sem `BSP_PB_Init`. Não apertar durante medida de RTC. Na placa do produto: não usar PC13, ou UFBGA |
| 2.2.5 | MSI até 25 % baixo por 200 µs ao sair de Standby | Só se o caminho de Standby voltar (AUD-CORE-APP-025). Dura no máximo 200 µs depois de acordar |
| 2.2.8 | Programação de flash travada em erro de sequência | Só se a persistência usar a flash interna (RS-ARM-07) |
| 2.2.10 | Flags de ECC da SRAM só com a interrupção habilitada | Só com a ECC da SRAM3 ligada |
| 2.2.11 | Backup domain sem reset quando VBAT passa por 100 a 700 mV | **Entra no fio do VBAT (R16-11).** A falha só ocorre com `MONEN = 0`, que é o valor de reset (RM0456 §30.9), e o firmware não liga esse bit. Os registradores ficam imprevisíveis, e o RTC pode parecer válido: D-15 depende de ler o relógio. Decidir `MONEN = 1` ou a rotina de CRC da errata |
| 2.2.12 | MSI em modo PLL perde a trava sem causa, mais em frio e VCORE baixa (nova na rev 4) | Não se aplica hoje: nenhum `MSIPLL` no código. **Armadilha** para quem quiser resolver R16-17 travando o MSI no LSE |
| 2.5 | HSPI: deadlocks, leitura corrompida, escrita indireta até 256 MB | **Entra no backend da MX66UW1G45G** (RS-ARM-07): ler a seção inteira antes de projetar |
| 2.12.1 | IWDG para enquanto `BDRST` estiver ligado | **Entra no R-1**, e a rotina da 2.2.11 usa `BDRST` |
| 2.13.4 | Leitura do calendário com `BYPSHAD = 0` | **Contorno aplicado:** `BYPSHAD` em `board_shim.c:367` e dupla leitura. A errata manda repetir até coincidir; o código tem teto de 3, escolha do projeto |
| 2.14.1 | Amostragem errada com setup menor que um período do relógio do I2C | Não se aplica: 160 MHz, contra os 10 MHz exigidos em Fast mode |
| 2.14.2 | Bus error espúrio em modo controlador | **Achado novo: AUD-CORE-APP-057** |
| 2.15.2 | Dado corrompido ao limpar `ABREN` | Não se aplica: auto-baud não usado |
| 2.15.3 | `NE` com `ONEBIT` | Não se aplica: `mag_uart.c:284` desliga |
| 2.2.6, 2.13.5 | Falhas em depuração (Stop, tamper) | Atenção na bancada; sem efeito no produto |

## 6. Reproduções em execução

Simulador compilado de uma cópia do commit, com casos temporários acrescentados só na cópia. Plataforma `offscreen`, sem tela. Nada disso voltou ao repositório. Registros em `D:\arquivo-capnografo\trabalho\aud-2026-10-30\guardado\`: `repro-boot.txt`, `repro-casos.txt`, `repro-r201.txt`, com os scripts `repro.py` e `repro2.py`.

| Achado | Resultado medido | Controle |
|---|---|---|
| AUD-CORE-APP-001 | `interruptedId` 1 logo depois do `main_app()`, 0 depois do splash; tela "Equipamento pronto"; lista com `interrompido` = 1 | chamar a checagem de novo acende o aviso |
| AUD-CORE-APP-002 | exame B com VO2 300 mostra 200, de A | `calChartsSetSource(0)` antes: 300 |
| AUD-CORE-APP-003 | exame salvo 200; um toque: rótulo "10 min", 300 | antes do toque: 200 |
| AUD-CORE-APP-005 | N zerado no modelo, painel com "12,0"; Salvar: 120 dg no cabeçalho de outro paciente | antes de salvar: modelo com 0 |
| AUD-CORE-APP-006 | `examFlowMarkerNote` verdadeiro; nota fora do CSV; 0 marcadores | — |
| AUD-CORE-APP-007 | exame Z sem amostras mostra "Paciente A", REE 1390 | — |
| AUD-CORE-APP-019 | meio período de 300 ms com tique de 100 ms | 250 ms com tique de 10 ms |

Primeira rodada do AUD-CORE-APP-002 saiu sem valor de prova: as duas aberturas deram 250, de um exame de casos anteriores, porque a fonte vinha suja. Foi refeita com a fonte zerada.

O Revisor 2 mediu AUD-CORE-APP-014, AUD-CORE-APP-015, AUD-CORE-APP-013 (parte do CSV) e AUD-CORE-APP-030 em arnês com cópias de `examStore.c` e `crc32.c`, gcc do PC, backend em RAM e `app.h` de mentira: isso não é o simulador nem a placa.

**Em 31/10 estes casos viraram bateria:** "AUD-001: …" a "AUD-043: …", em `runArranqueRealTests`, `runAuditoriaP1Tests`, `runAuditoriaMediosTests` e `runAuditoriaBaixosTests` (`Simulador/lvglsimulator.cpp`). Foram vistos falhar antes da correção; o registro está em `D:\arquivo-capnografo\referencias\navtest-p1-vermelho.log`.

**Como refazer, para cada um** (a sequência que deu origem aos casos):

| Achado | Sequência |
|---|---|
| AUD-CORE-APP-001 | backend instalado antes do `main_app()`, como em `main.c`; um exame aberto no disco; arrancar pelo `SplashTask` até `wd_splashPage == NULL`; ler `examFlowInterruptedId()` e o rótulo da tela inicial |
| AUD-CORE-APP-002 | `calChartsSetSource(0)`; grava A com VO2 200 por 12 min; `loadCalChartsScreen`; toca na janela; encerra; cadastro novo; grava B com VO2 300 por 12 min; `loadCalChartsScreen`, **sem** `calChartsSetSource`; último ponto de `calChartsGasesArray()` |
| AUD-CORE-APP-003 | A encerrado e B ao vivo; `calChartsSetSource(A)`; abre; um toque em `calChartsSpanButton()`; último ponto |
| AUD-CORE-APP-005 | exame encerrado com N; abre o painel pelo arco; toca em `calorimeterHomeButton()`; `examFlowStartSetup()`; chega a Pronto; `nitroPanelIsOpen()`; Salvar; lê o cabeçalho do exame seguinte |
| AUD-CORE-APP-006 | gravando: `examFlowMarker()`, `examFlowMarkerNote("x")`, `examFlowFinish()` sem tique no meio; procura a nota no CSV |
| AUD-CORE-APP-007 | abre o exame A; grava um exame sem amostras; `loadCalResultsScreenFor` nele; lê `calResultsWhoLabel()` |
| AUD-CORE-APP-019 | mede o meio período com `alarmsTick(100)`, e não com 10 |

## 7. Análise mecânica

| Ferramenta | Alcance | Resultado |
|---|---|---|
| `arm-none-eabi-gcc -fanalyzer` | 51 fontes C próprios | nenhum aviso. Ferramenta limitada: isto prova pouco |
| Avisos rigorosos (`-Wconversion`, `-Wshadow`, `-Wformat-truncation=2`, `-Wstringop-overflow=4`, `-Wnull-dereference`, `-Wswitch-enum` e outros) | 53 fontes próprios | 424 avisos, quase todos `-Wundef`, `-Wswitch-enum` e `-Wsign-conversion`; lidos os dos fontes próprios, nenhum virou achado por si |
| `-fsanitize=undefined` e `float-cast-overflow`, em armadilha | 42 fontes de `App`, no simulador x86-64, nos caminhos da bateria | **1310 ok / 0 falhas, 0 deteções**. Instrumentação conferida (7 a 522 armadilhas por objeto, 0 no LVGL) e controle positivo feito: deslocamento inválido plantado foi detectado com arquivo, linha e pilha |
| `-fstack-usage` | 53 fontes próprios | §8.2 da auditoria |

`cppcheck` e `clang-tidy` não estavam instalados. AddressSanitizer não existe no MinGW do Qt: **memória não teve verificação dinâmica**, só leitura.

**Controle positivo da verificação de comportamento indefinido:** um deslocamento inválido plantado na cópia de `substrates.c` foi detectado com arquivo, linha e pilha. Sem isso, zero deteção não provaria nada.

## 8. Evidência guardada

Em `D:\arquivo-capnografo\trabalho\aud-2026-10-30\guardado\`, fora do repositório:

| Pasta ou arquivo | O que é |
|---|---|
| `revisor-1.md` a `revisor-5.md` | relatórios originais dos revisores, com as tabelas completas |
| `repro.py`, `repro2.py`, `repro-*.txt` | casos temporários e resultados das reproduções |
| `ubsan.py`, `ubsan_controle.py`, `gdb.log` | verificação de comportamento indefinido |
| `elf-demo1\`, `elf-demo0\`, `build-*.log` | ELF, mapas e lista do `--print-gc-sections` dos dois builds |
| `analise\` | avisos e `-fstack-usage` por fonte |
| `pdf-txt\` | texto extraído dos PDFs da ST |
| `r2h\`, `r5\` | arnês do Revisor 2 e cruzamento de símbolos do Revisor 5 |
| `gera_relatorio.py`, `textos.py`, `achados_cfg.py`, `fecha.py`, `confere.py` | gerador do relatório e suas conferências |

## 9. O que continua por medir

Documento não substitui bancada. Só a placa responde: o efeito elétrico da faixa errada do PLL3, a deriva real do MSI e o baud em temperatura, a frequência do bus error espúrio e o que acontece com o barramento depois dele, e o efeito de escrever no registrador sombra do LTDC com recarga pendente. Lista completa no `HM_BL/Docs/ROTEIRO-BANCADA-1-DEVKIT.md` e na §13 da auditoria.

## 10. Como manter

- **Revisão nova da errata:** a rev 4 trouxe a §2.2.12, que muda o que se pode fazer pelo R16-17. Conferir o que entrou contra a §5 deste documento.
- **Correção de um achado:** repetir o caso da §6, que tem de ter falhado antes, e anotar o commit.
- **Troca de placa ou de encapsulamento:** refazer a §3. O UFBGA não tem a limitação do PC13.
