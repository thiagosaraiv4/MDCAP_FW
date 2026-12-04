> **O que é este arquivo.** O relatório, na íntegra, de uma revisão independente
> do firmware pedida pelo Thiago em 23/09/2026: um agente Opus **sem o contexto
> da sessão**, com o prompt de revisão de firmware do Thiago (máquina de estados,
> contas fisiológicas, UART4, ISRs, heap, `volatile`, watchdog). Só leitura:
> compilou uma cópia em `D:\`, apagou ao terminar, e não gravou nada na placa.
>
> **Nada do "CÓDIGO REFATORADO" foi aplicado.** O código do firmware ficou
> congelado no `3a36955` por decisão do Thiago. A ordem de ataque decidida, a
> classificação por norma e o que foi conferido à parte estão em
> `ESTADO_DO_PROJETO.md`, seção "REVISÃO INDEPENDENTE DO FIRMWARE".
>
> Os números de linha valem para o `3a36955`.

# Revisão do firmware HM_BL (Metabolix M1): HEAD `3a36955` da `main`

**Como verifiquei.** Li o código do HEAD, com a árvore limpa. Exportei a pasta `HM_BL` para `D:\auditoria-fw-20260923` e compilei com o make e o GCC 14.3.1 do CubeIDE 2.2.0. O resultado foi 499.988 B de código, 676 B de `.data` e 2.474.928 B de `.bss`, igual ao número do ESTADO. Rodei uma segunda compilação com `-fstack-usage` e conferi símbolos e a ISR com `nm` e `objdump`. A deriva do acumulador de energia foi simulada em float32 no PC. A cópia em `D:` já foi apagada, o `git status` continua vazio e nada foi gravado na placa.

Em cada achado, **VERIFICADO** quer dizer lido no código, compilado ou medido; **INFERÊNCIA** quer dizer raciocínio ainda não medido.

## Resumo executivo

1. **[CRÍTICO] Nenhum dado real chega do analisador à tela, e o firmware padrão mostra valores fisiológicos inventados sem nenhum aviso.**
   - `HM_BL_DEMO=1` é o padrão no `Makefile:230` e no `.cproject`. `demo_backends.c:70-94` gera VO2 ≈ 250 e FiO2 ≈ 40 %, instalado em `main.c:318` e bombeado em `main.c:395`.
   - A UART4 só **transmite** três comandos. O que chega é guardado num anel e espelhado na USB, mas ninguém interpreta (`mag_uart.c:92-98`, `205-221`).
   - A calibração da tela sempre aprova e grava "aprovada" (`testFlow.c:994-1003`, `1154-1159`).
   - "MAG pronto" é só um relógio de 40 s, sem resposta do aparelho (`mag.c:120-134`). A recusa do MAG é descartada em `examFlow.c:159`.
   - VERIFICADO.
2. **[CRÍTICO] Não há watchdog, e toda falha termina em laço infinito com a última imagem congelada na tela, inclusive os números e a faixa de alarme.**
   - Os caminhos: `Error_Handler` (`main.c:599-639`), `FaltaFatal` (`stm32u5xx_it.c:43-63`), `LV_ASSERT_HANDLER while(1);` (`lv_conf.h:344`), `assert()` da newlib → `_exit`, e a espera sem teto por GPU em `lv_draw_nema_gfx_stm32_hal.c:142-148`, já que a interrupção de erro é desligada em `board_shim.c:149-154`.
   - O LTDC continua varrendo o framebuffer, então nada avisa que o aparelho travou.
   - VERIFICADO: não há nenhum `HAL_IWDG_*` no ELF.
3. **[CRÍTICO] O código tem várias definições diferentes de "exame ativo", e isso abre janelas sem alarme e cria alarmes sem contexto** (tabela na seção 1).
   - Em SETUP e CALIBRATING não há nenhum alarme fisiológico, nem o de FiO2, que é de prioridade alta.
   - Em FINISHED os alarmes fisiológicos valem, mas o "sinal implausível" não.
   - A FR é julgada no modo Espontâneo, que nem mostra FR.
   - O alarme de FR alta já vem ligado de fábrica, só por causa da ordem do enum (`appDefaults.c:22`).
   - VERIFICADO.
4. **[CRÍTICO] O histórico da monitoração não é zerado no firmware, então dados de um paciente aparecem no exame do seguinte.**
   - `calorimeterRestartHistory()` só é chamada pelo simulador e nem chega ao ELF.
   - As tendências, a janela de 5 min (que decide a flag ESTÁVEL gravada no CSV) e as marcas de evento passam de um exame para o outro.
   - VERIFICADO.
5. **[CRÍTICO/ARQ] O relógio do exame é o timer da interface.**
   - `examFlowTick(500)` roda com intervalo fixo dentro de `calorimeterTask` (`calorimeter.c:2538`).
   - Cada vez que a tela de monitoração é aberta, entra um tique extra (`:2936`).
   - O atraso do timer do LVGL nunca é recuperado (`lv_timer.c:348`).
   - O cronômetro da tela nunca é zerado (`:2540`).
   - A energia acumula em float32. Medido em simulação: de −1,3 % a +0,7 % em 4 a 10 dias, só pela precisão.

**Apto a continuar em bancada?** Sim, **como demonstrador de interface** e para exercitar o envio dos comandos ao MAG, sem paciente e sem tratar nenhum número da tela como medida. **Não está apto para medir ninguém.** Para continuar na bancada: mostrar na tela que os dados são sintéticos, observar LEDs e `g_falta` (o travamento é mudo) e não tirar conclusões da recepção do MAG, porque sem a CN2 aberta o anel guarda só os primeiros 1.023 bytes.

## Premissas do pedido

| Premissa | Situação |
|---|---|
| U5G9 a 160 MHz, sem RTOS, LVGL 9.5 | **Confirma** (`main.c:561-586`, `LV_OS_NONE`, `lv_version.h` 9.5.0) |
| O MAG4 "fala" pela UART4 a 115200 | **Metade falsa**: só transmite três comandos; a recepção não é interpretada; na tela o dado é sintético |
| VO2/VCO2/RQ/REE no firmware ou no sensor | VO2 e VCO2 são **supostos** vindos do sensor (`sensors.h:38-56`); RQ e REE são calculados no firmware (`sensors.c:60-72`); **não há Haldane, STPD nem BTPS** |
| `calorimeterRestartHistory()` zera o histórico | **Falsa no firmware**: só o simulador chama (`Simulador/exames_usb.cpp:423`); ausente do ELF |
| Quadros de ~33 ms na interface | **Não se aplica ainda**: o formato do quadro está em branco (`ESPEC_INTERFACE_MAG4.md` §2 e §3.1). Usei a hipótese de ≈380 B |
| Existe watchdog | **Falsa**: o módulo da HAL está ligado em `stm32u5xx_hal_conf.h:63/93`, mas ninguém usa |
| MPU e cache | **Não há MPU configurada**; só a ICACHE está ligada; a SRAM fica fora da DCACHE (`main.c:228-229`), o que é coerente com a GPU |
| Dois modos de operação | Existem **só na apresentação**: não mudam cálculo, alarme nem o que é enviado ao MAG |
| Calibração em `testFlow.c` | É **cenografia também no aparelho**; `calibration.c` é só uma tabela de fatores que nenhum cálculo lê |
| Pilha de 8 KB | É **apenas uma reserva conferida no link** (`.ld:27`). A pilha real tem ~598 KiB livres e não tem guarda |
| LVGL fora do laço, `printf` em ISR | **Não há** nenhum dos dois. A única chamada de ISR ao LVGL é `lv_thread_sync_signal_isr`, que não faz nada com `LV_OS_NONE` |

## 1. Máquina de estados: onde o código decide que há "exame ativo"

Abreviações: I = IDLE, S = SETUP, C = CALIBRATING, R = READY, G = RECORDING, F = FINISHED.

| # | Onde | "Ativo" = | O que controla |
|---|---|---|---|
| A | `alarms.c:266-276` `measuringPatient` | R, G, F | alarmes fisiológicos (`:345`) |
| B | `calorimeter.c:2364` `semExame` | S, C, R, G, F (tudo menos I) | alimenta a janela de variabilidade (`:2366-2371`) e as tendências (`:2517`) |
| C | `calorimeter.c:2386-2388` `aoVivo` | R, G | plausibilidade → `signalOk` → alarme técnico SIGNAL_BAD (`sensors.c:152-153`), motivo "implausível" (`examFlow.c:297`), "estável" (`:2668`), "SINAL RUIM" (`:2112`) |
| D | `calorimeter.c:2446-2454` | G | energia acumulada |
| E | `calorimeter.c:657-658` | G, ou dia sem gravação | painel Info "ao vivo" |
| F | `calHome.c:176`, `:492` | R, G, F | "Retomar" e cartão de estado |
| G | `app.cpp:157` | G | "gravando" na barra |
| H | `examFlow.c:146` | R, F | de onde se pode começar a gravar |
| I | `examFlow.c:120` | qualquer estado ≠ G vira R | `EnterMonitoring` pode pular SETUP e CALIBRATING (hoje o único chamador tem guarda) |
| J | `mag.c:85-112` | estado próprio do MAG | recusas descartadas em `examFlow.c:159/249/262` |
| K | `examStore.c:17` | flag `recording` próprio | diverge se `examFlowEnterSetup` (`examFlow.c:102-108`) for chamado gravando |
| L | `sensors.c:132/139` | todos os estados | SENSOR_LINK e SENSOR_FAIL |

**Efeito clínico** (tudo VERIFICADO no código):
- **A contra C, em FINISHED:** se o paciente é desconectado depois de "Finalizar", VO2 vai a 0. Disparam VO2, REE e RQ baixos (se ligados), e a tela diz "Teste finalizado" em verde, sem o alarme técnico que daria o contexto. É alarme falso, e alarme falso ensina a ignorar alarme.
- **A contra B, em SETUP e CALIBRATING:** durante uma recalibração com o paciente ligado, **nenhum** alarme fisiológico é avaliado, nem o de FiO2 (alta prioridade). Ao mesmo tempo, o gás de calibração ou o ar ambiente entram na janela de 5 min e nas curvas do exame seguinte.
- **J:** se o MAG recusa o "iniciar exame" (não está pronto, ou ficou preso em exame), a tela mostra "Coletando" do mesmo jeito. `examFlowFinish` manda "encerrar" antes de confirmar a gravação (`examFlow.c:262`). `examFlowStartSetup` descarta a gravação sem encerrar o MAG (`:91`).
- **Sem estado:** a FR é julgada em qualquer modo (`alarms.c:45`). O alarme de FR alta nasce ligado em 35 irpm, porque `isCalorimetry = (i > PR)` (`appDefaults.c:22`) e no enum a FR vem antes de PR (`app.h:94-106`). Isso contraria o "todos os limites desligados" citado nas condições da auditoria externa. A FiO2 acima de 60 % só marca a amostra (`examFlow.c:309`); o REE grande da tela não avisa nada.

**Limpeza do histórico entre exames** (VERIFICADO):
- **Não são zerados:** `varHistVO2`/`varHistVCO2`/`varIdx`/`varCount`, as séries de VO2/VCO2/RQ/REE/FiO2, `trendMark`, `trendBad` e `trendMarkSeen`. Resultado:
  - as curvas do paciente anterior aparecem por até 10 min no exame do próximo;
  - a janela já cheia dá a flag **ESTÁVEL** às primeiras amostras do exame novo, com dado do exame anterior misturado (`examFlow.c:352` usa `calorimeterIsSteady`);
  - aparece uma **barra de marcador fantasma**, porque `markerCount` volta a 0 em `examFlow.c:194` e `trendMarkSeen` guarda o número antigo (`calorimeter.c:2529-2532`).
- **São zerados:** energia (ao entrar em G, `:2450`), marcadores e resumo diário (em `StartRecording`) e o cache de `examResults`.
- **Nunca é zerado:** `hmbl.monitor.elapsedSec`, que alimenta o cronômetro da tela.

## 2. Cálculos fisiológicos e ponto flutuante

- **Quem faz a conta.** O firmware só aplica Weir abreviado, `REE = (3,941·VO2 + 1,106·VCO2)·1,44` (fórmula correta para mL/min → kcal/dia), e `RQ = VCO2/VO2`. Haldane, STPD e BTPS ficam por conta do MAG, mas o contrato (`sensors.h:38-46`) não diz em que condição o gás é reportado. O fator `CAL_F_AMB_PRESS` existe e nenhum cálculo o lê.
  - Risco (INFERÊNCIA): se vier em ATPS e for tratado como STPD, o erro é de ~11 % a 22 °C e 760 mmHg, e de ~23 % a 25 °C e 700 mmHg.
  - O firmware recebe FiO2, FeO2, FeCO2 e VE e **não confere o VO2 contra eles** (proposta R-6).
  - Sensibilidade da conta de Haldane: com VE de 8 L/min, um erro de 0,1 ponto percentual na FiO2 muda o VO2 em ~4 % com FiO2 de 21 %, ~5 % a 40 %, ~8 % a 60 % e ~16 % a 80 %. É isso que justifica o teto de 60 %.
- **FiO2 perto de 100 %:** o firmware não divide por (1 − FiO2), então não explode. A plausibilidade aceita até 100 % (`calorimeter.c:177`).
- **VO2 = 0:** RQ vai a 0 (tem guarda), mas o **REE continua diferente de zero** (1,59·VCO2). Com a média ≤ 0, `coefVariation` devolve 0 (`calorimeter.c:2273`), e o arco mostra **"0 %" em verde**, que se lê como estável. Em S, C e F, onde `signalOk` é forçado verdadeiro, `calorimeterIsSteady()` chega a devolver verdadeiro com uma janela de zeros. VERIFICADO.
- **VO2 positivo e minúsculo** (ex.: 1e-38) passa pela guarda `> 0` e RQ vira +Inf (`sensors.c:62-63`). Depois disso vêm conversões float → inteiro fora da faixa, que são comportamento indefinido em C (`calorimeter.c:2220`, `:2523`, `examStore.c:380`); no ARM elas saturam. VERIFICADO.
- **NaN:** barrado na entrada (`sensors.c:85-93`), com a guarda contra `-ffast-math` (`calibration.c:31`). Falta checar o **sinal**: VO2, VCO2 ou VE negativos passam.
- **FR = 0:** não há divisão por FR; o efeito é só o alarme. VERIFICADO.
- **Perda de precisão:** `energyKcal` é float32 somado com dt fixo (`calorimeter.c:2456`).

  | REE | 1 dia | 4 dias | 10 dias |
  |---|---|---|---|
  | 1.200 kcal/d | +0,15 % | −0,83 % | −1,27 % |
  | 2.500 kcal/d | +0,08 % | +0,69 % | −1,34 % |

  MEDIDO em simulação IEEE float32 no PC, não no alvo. O CV da tela usa o desvio populacional e o dos resultados usa o amostral; a diferença é pequena.

## 3. Tempo real e periféricos

**Como a UART4 recebe hoje** (VERIFICADO):
- Uma interrupção por byte (RXNEIE), FIFO de hardware desligada, sem DMA.
- Anel SPSC de 1.024 B (1.023 úteis), índices `volatile uint16_t`; quando enche, **o byte novo é descartado**.
- O único consumidor é `magUartDrena`, que leva no máximo 64 B por volta do laço (`mag_uart.c:207`) e **só com a CN2 aberta**. Não há parser.
- A ISR copia como dado válido até byte com erro de quadro ou de ruído (`:168-186`).

**Margem de perda de bytes:**

| Grandeza | Valor |
|---|---|
| Taxa a 115200 8N1 | 11.520 B/s; 86,8 µs por byte, que é o prazo para ler o RDR antes do overrun |
| Custo da ISR | ≈35 instruções no caminho do byte (disassembly do HEAD) ≈ 0,5 µs a 160 MHz, **0,6 % de CPU** em linha cheia |
| Quem pode atrasar a ISR | só GPU2D e GPU2D_ER (prioridade 5); não há `__disable_irq` no caminho normal nem escrita em flash hoje. **Margem > 100×** |
| Quadro de 33 ms | ≈380 B = 37 % do anel. O anel segura 88,8 ms de fluxo contínuo (≈2,7 quadros seguidos). A 1 quadro/s, o consumidor pode ficar parado ~2 s |
| Dreno pela USB hoje | 64 B por volta ≈ 2,1 kB/s com laço de ~30 ms (INFERÊNCIA): não acompanha fluxo contínuo, mas acompanha 380 B/s |

**Conclusão:** a margem fecha, então **não recomendo DMA circular com IDLE**. Condições:
- o parser tem de consumir o anel a cada volta, sem depender da USB;
- nenhuma trava longa no laço principal. Candidatas: `examResultsBestWindow`, que é O(n·janela) (`examResults.c:283-298`); a leitura do toque, com timeout de 1.000 ms dentro do indev (`stm32u5g9j_discovery_bus.c:865`); e, no produto, 7 leituras I2C de 100 ms por segundo (`powerManager.cpp:36-58`). Tudo INFERÊNCIA;
- quando existir apagamento de flash, colocar vetores e ISR em RAM ou apagar o outro banco.

**ISRs** (VERIFICADO):
- UART: curta e determinística.
- USB: `HAL_PCD_IRQHandler` roda HAL pesada na ISR, o que é o normal para USB. Há uma **disputa de leitura-modificação-escrita** em `DIEPEMPMSK`: o laço escreve (`stm32u5xx_ll_usb.c:851`) e a ISR também (`stm32u5xx_hal_pcd.c:1154/2307`), sem trava, via `usbCdcEnvia` (`usbd_cdc_if.c:60-76`). ARQUITETURA; só afeta o andaime da bancada.
- GPU2D: o callback de erro conta e desliga a interrupção, mas **não recupera** a GPU (ver achado 2).

**Framebuffer e LTDC:** `flush_cb` libera o quadro na hora, sem esperar o recarregamento no apagamento vertical (`main.c:474-478`). O painel tem 812×492 pontos a 25 MHz, ou seja 62,6 Hz (16,0 ms por quadro), e o LVGL redesenha a cada 16 ms. Então o LVGL pode começar a desenhar no buffer que ainda está sendo varrido. Resultado: rasgo de imagem, só visual. INFERÊNCIA; o próprio `lvgl_port.h` já registra o problema.

**Cache e MPU:** coerência correta (SRAMCACHED = 0, DCACHE2 desligada). MPU sem nenhuma região, portanto sem proteção de NULL e sem guarda de pilha.

## 4. Segurança e padrões C/C++

**Heap:**
- LVGL usa TLSF de 512 KiB estático (`lv_conf.h:116`; `work_mem_int` com 0x80000 B no ELF).
- Aloca em tempo de execução a cada `lv_label_set_text`: ~20 vezes a cada 500 ms só no `calorimeterTask`.
- Se o pool acabar, `LV_ASSERT_MALLOC` cai em `while(1)`.
- A newlib também fica ligada: `malloc`/`free` vêm da classe `String` (`BQ24295::getStatus`, chamada a cada 1 s no produto; no kit não roda porque a tensão lida é 0) e de `__assert_func`. O `_sbrk` do nosys não tem limite.
- VERIFICADO (tabela de referências cruzadas do map).

**`volatile`:**
- Anel da UART, indicadores da USB e `last_cl_id` da GPU estão corretos.
- Há **código antigo latente**: `Spo2Sensor(&huart4)` e `EtCO2Sensor(&huart7)` são iniciados no arranque (`app.cpp:38-39`, `588-589`) sobre handles zerados. Hoje são inertes: `RxState` = RESET faz a HAL devolver HAL_BUSY (`stm32u5xx_hal_uart_ex.c:893`).
- Se algum desses handles for iniciado:
  - leitura fora do vetor: `buffer[count+14]` num vetor de 32 B (`Spo2.cpp:48-51`), e `numByte` até 255 (`EtCO2.cpp:68-70`);
  - escrita de `hmbl.sensorData.FR` a partir de ISR, não `volatile` (segundo escritor);
  - **dois handles para a mesma UART4** (`board_shim.c:61` e `mag_uart.c:85`).
- VERIFICADO.

**Watchdog e handlers:** não há IWDG nem WWDG. Todos os handlers de falha fazem laço infinito. As **22 chamadas `assert()`** em `gl_true_type.c` também levam a laço mudo via `_exit` do nosys.

**Pilha:** reserva de 8 KiB só no link. A RAM livre de verdade vai de 0x2025A250 a 0x202F0000, ≈598 KiB, sem MSPLIM e sem MPU. Maiores quadros medidos com `-fstack-usage`: `fillFromFile` 2.904 B, `patientArchiveScan` 2.456 B, `examStoreExportCsv` 1.136 B, mais a recursão do LVGL. Não há risco real de estouro, mas também não há garantia medida.

## Achados por arquivo

**`Core/Src/main.c`**
- [CRÍTICO] Sem watchdog. `Error_Handler` trava para sempre (`:599-639`), com a tela congelada e mostrando dado velho. VERIFICADO.
- [ARQ] `flush_cb` libera sem esperar o recarregamento (`:474-478`); possível rasgo. INFERÊNCIA.
- [NORMATIVO] A semeadura dos exames de demonstração roda antes do laço, por até 15 s (`:379-386`). Com watchdog, esse trecho precisa alimentá-lo.

**`Core/Src/mag_uart.c` e `mag.c`**
- [CRÍTICO] Não há parser. O byte com erro de quadro/ruído é guardado como bom (`mag_uart.c:168-186`). Sem a CN2 aberta, o anel fica cheio para sempre (`:205-221`).
- [CRÍTICO] "Pronto" depende só do tempo (`mag.c:120-134`). O resultado do envio é ignorado de propósito (`:46-48`), então uma serial desconectada passa despercebida. VERIFICADO.

**`Core/Src/stm32u5xx_it.c` e `board_shim.c`**
- [CRÍTICO] `FaltaFatal` (`it.c:43-63`) desliga as interrupções e fica em laço; o erro da GPU2D não é recuperado (`board_shim.c:149-154`). VERIFICADO.

**`Application/Library/lvgl/.../lv_draw_nema_gfx_stm32_hal.c` (SOUP modificável)**
- [CRÍTICO] `nema_wait_irq_cl` gira sem teto (`:142-148`); `lv_thread_sync_wait` não faz nada com `LV_OS_NONE` (`lv_os_private.h:245`). VERIFICADO.

**`Application/App/sensors.c`**
- [NORMATIVO] Falta checar o sinal dos valores e há o RQ infinito descrito na seção 2 (`:62-71`, `:85-93`). VERIFICADO.
- [ARQ] O tempo sem quadro só conta se `sensorsTick` for chamada periodicamente. `demo_backends.c:328` avisa que no produto ela seria chamada "pela chegada de quadro"; se for assim, **o alarme de enlace caído nunca dispara**. Também não se detecta sequencial repetido, isto é, sensor vivo mas congelado (`:117`), embora o comentário do `sensors.h` prometa. INFERÊNCIA sobre a intenção de projeto. *(Depois, em 03/12/2026, fora desta revisão: o sequencial repetido passou a ser detectado e contado, sem renovar o enlace; PEN-109.)*

**`Application/App/examFlow.c`**
- [CRÍTICO] O relógio do exame vem da interface (seção 5 do resumo). Há inconsistências com o MAG (`:91`, `:159`, `:262`), e `EnterMonitoring` pode pular a calibração (`:120`). VERIFICADO.

**`Application/App/alarms.c` e `appDefaults.c`**
- [CRÍTICO] Os predicados de estado divergem (seção 1); FR é julgada em qualquer modo (`:45`); os padrões de fábrica dependem da ordem do enum (`appDefaults.c:22`).
- [NORMATIVO] Sem histerese e sem retenção, com risco de alarme que liga e desliga (`:345-361`). Os alarmes são avaliados sobre valores congelados quando o enlace cai. O relógio de silêncio de 2 min usa dt fixo (`app.cpp:65`).
- [NORMATIVO] Não existe backend de áudio em nenhum lugar (`audioSetBackend` ausente do ELF): o alarme é só visual.
- [NORMATIVO] `ALARM_TECH_CALIB_EXPIRED` nunca dispara: `calFactorsMarkDone` só roda ao carregar do armazenamento (`calStore.c:188`), e `lastEpoch` fica sempre 0 (`alarms.c:316`). VERIFICADO.

**`Application/App/gui/calorimeter.c`**
- [CRÍTICO] Histórico não zerado (`:2364-2371`, `:2509-2536`, `:2695`).
- [CRÍTICO] Tique extra a cada carregamento da tela (`:2936`, via `guiBack` em `guiNav.c:157-159`).
- [CRÍTICO] O cronômetro nunca zera (`:2540`, `:2565`); deveria usar `examFlowElapsedSec()`.
- [NORMATIVO] Energia em float32 (`:2456`); CV de 0 % em verde com dado nulo (`:2273`).
- [NORMATIVO] O retorno de `lv_snprintf` é usado como deslocamento sem teto (`:701-711`; também `predicted.c:43`). É estouro latente se um texto traduzido crescer. INFERÊNCIA quanto ao alcance.
- [NORMATIVO] **Um toque só**, no botão de 36×30 px da barra, **apaga o exame em gravação**, sem confirmação (`:1365-1371`, `:2011`; `examStore.c:223-229`). Numa internação de dias, é perda do exame por erro de uso (IEC 62366-1). VERIFICADO.

**`Application/App/gui/testFlow.c`**
- [CRÍTICO] A calibração sempre aprova e grava o registro (`:994-1003`, `:1154-1159`). VERIFICADO.

**`Application/Fonts/gl_true_type.c` (derivado do stb_truetype)**
- [CRÍTICO, latente] Corrupção de memória por conta errada no alocador: `Memhheap_chunk + Memhheap_chunkHead` soma em unidades de 4 B, mas o incremento é em bytes (`:483-485`).
  - O segundo bloco cairia a 7.184 B do início de um vetor de 2.048 B, dentro de `MemVertex` (endereços do map: 0x201d464c → 0x201d625c).
  - Não há limite em `MemVertex`, `MemEdge`, `Mempoint` e `scanline_data`.
  - Só acontece com mais de 64 arestas ativas ao mesmo tempo num glifo. Defeito VERIFICADO; alcance INFERÊNCIA.

**`STM32U5G9ZJTXQ_FLASH.ld`**
- [NORMATIVO] Pilha sem limite nem guarda (`:24-27`).
- [NORMATIVO] O mapa de RAM contínuo depende da ECC da SRAM3 estar desligada, e nada confere o bit `FLASH_OPTR_SRAM3_ECC` no arranque (a polaridade está no RM0456).

**Build**
- [NORMATIVO] Compila só com `-Wall`, sem `-Wextra`, `-Wconversion` nem análise estática.
- [NORMATIVO] A NemaGFX é um binário fechado e o stb foi modificado. Ambos precisam entrar na lista de SOUP (IEC 62304).
- [NORMATIVO] Diferenças por `QT_SIM` que a bateria do simulador não enxerga: o assert **aborta** no simulador e **trava** no aparelho; a calibração dura 500 ms contra 6.667 ms por passo; o modo padrão é Espontâneo no simulador e Ventilador no aparelho (`calorimeter.c:2054-2058`).

## CÓDIGO REFATORADO (propostas; nada foi aplicado)

**R-1. Watchdog e caminho único de falha**

```c
/* hmbl_safety.c -- PROPOSTA. IWDG ~4 s (LSI 32 kHz /128 = 250 Hz; 1000 contagens).
 * 4 s e nao 2 s: examResultsBestWindow e O(n*janela) e passaria de 2 s num exame
 * longo -- ou ele vira janela deslizante O(n), ou o prazo cresce. */
#include "main.h"
static IWDG_HandleTypeDef s_iwdg;
static volatile uint32_t  s_hb;               /* batimentos do periodo */
#define HB_LACO   (1u << 0)
#define HB_ALARME (1u << 1)                   /* alarmTask (100 ms) rodou */

void hmblWdgInit(void)                        /* depois do RTC e do LCD */
{
    s_iwdg.Instance       = IWDG;
    s_iwdg.Init.Prescaler = IWDG_PRESCALER_128;
    s_iwdg.Init.Reload    = 999u;
    s_iwdg.Init.Window    = IWDG_WINDOW_DISABLE;
    s_iwdg.Init.EWI       = 0u;
    if (HAL_IWDG_Init(&s_iwdg) != HAL_OK) { Error_Handler(); }
}
void hmblWdgBeat(uint32_t bit) { s_hb |= bit; }   /* laco e tarefas; nunca ISR */

void hmblWdgService(void)                     /* chamado no fim de cada volta */
{
    const uint32_t need = HB_LACO | HB_ALARME;
    if ((s_hb & need) == need) { (void)HAL_IWDG_Refresh(&s_iwdg); s_hb = 0u; }
}

/* Toda falha passa por aqui: registra no dominio de backup e reinicia.
 * No arranque, RCC_FLAG_IWDGRST ou o registro acendem um alarme tecnico de
 * "reinicio inesperado" (id novo). Reiniciar ou parar e decisao da ISO 14971. */
_Noreturn void hmblFatal(uint32_t codigo, uint32_t info)
{
    __disable_irq();
    g_falta = codigo;
    if (hrtc.Instance != NULL) {              /* DBP ja liberado em BoardShim_RtcInit */
        TAMP->BKP0R = 0xFA170000u | (codigo & 0xFFFFu);
        TAMP->BKP1R = info;
    }
    NVIC_SystemReset();
}
/* assert() da newlib e LVGL caem no mesmo caminho: */
void __assert_func(const char *f, int l, const char *fn, const char *e)
{ (void)f; (void)fn; (void)e; hmblFatal(8u /*FALTA_ASSERT_C*/, (uint32_t)l); }
/* lv_conf.h (alvo):  #define LV_ASSERT_HANDLER_INCLUDE "hmbl_safety.h"
 *                    #define LV_ASSERT_HANDLER hmblFatal(7u, (uint32_t)__LINE__); */

/* lv_draw_nema_gfx_stm32_hal.c: espera COM teto. */
int nema_wait_irq_cl(int cl_id)
{
    const uint32_t t0 = HAL_GetTick();
    while (last_cl_id < cl_id) {
        if ((uint32_t)(HAL_GetTick() - t0) > 200u) { hmblFatal(9u /*GPU2D*/, (uint32_t)cl_id); }
    }
    return 0;
}
```

No depurador, congelar o IWDG com `DBGMCU->APB1FZR1 |= DBGMCU_APB1FZR1_DBG_IWDG_STOP`.

**R-2 e R-3. Um predicado só e histórico zerado**

```c
/* examFlow.h -- PROPOSTA */
typedef enum { EXAM_CTX_NONE = 0, EXAM_CTX_PREP, EXAM_CTX_LIVE } examCtx_t;
examCtx_t examFlowContext(void);

/* examFlow.c */
examCtx_t examFlowContext(void)
{
    switch (state) {
    case EXAM_READY: case EXAM_RECORDING: case EXAM_FINISHED:
        return EXAM_CTX_LIVE;   /* F entra: a desconexao depois de finalizar tem de
                                   dar alarme TECNICO, e nao so fisiologico */
    case EXAM_SETUP: case EXAM_CALIBRATING:
        return EXAM_CTX_PREP;
    default:
        return EXAM_CTX_NONE;
    }
}
/* Usos: alarms.c:266  -> return examFlowContext() == EXAM_CTX_LIVE;
 *       calorimeter.c:2364 e :2387 -> o MESMO predicado (historico so com LIVE)
 *       calHome.c:176/:492 -> idem.
 * Em examFlowStartRecording(), depois de markerCount = 0:
 *       calorimeterRestartHistory();   -- zera janela, series, marcas, energia e,
 *                                         por calorimeterResetTrends, trendMarkSeen
 * Em examFlowStartSetup(): (void)magEncerraExame(); calorimeterRestartHistory();
 * alarms.c evaluate(): if (r->var == FR && hmbl.monitor.testMode != MODE_VENTILATOR) continue;
 * appDefaults.c: lista explicita das variaveis de calorimetria, sem depender da ordem do enum. */
```

**R-4. Relógio do modelo no laço principal, com tempo real**

```c
/* Chamado no laco principal, ao lado de magTick. Nada do exame roda em timer de GUI. */
#define MODEL_STEP_MS 500u
void appModelService(uint32_t agoraMs)
{
    static uint32_t antesMs;
    static bool     armado;
    if (!armado) { antesMs = agoraMs; armado = true; return; }

    const uint32_t dt = agoraMs - antesMs;    /* sem sinal: atravessa 49 dias */
    if (dt < MODEL_STEP_MS) { return; }
    antesMs = agoraMs;

    calorimeterModelStep(dt);   /* historico, plausibilidade; energia em double: REE*dt/86.400.000 */
    examFlowTick(dt);           /* elapsedMs anda o tempo REAL; se dt > intervalo, amostra de
                                   recuperacao sai com um bit de motivo novo (fora da media) */
}
/* loadCalorimeterScreen() passa a chamar so calorimeterRefresh() (rotulos),
 * sem tique. O cronometro mostra examFlowElapsedSec(), nao hmbl.monitor.elapsedSec. */
```

**R-5. `derive()` e janela sem dado**

```c
#define DERIVE_VO2_MIN 1.0f   /* mL/min: abaixo disso VCO2/VO2 nao tem significado */
static void derive(void)
{
    const float vo2 = hmbl.sensorData.VO2, vco2 = hmbl.sensorData.VCO2;
    if ((vo2 >= DERIVE_VO2_MIN) && (vco2 >= 0.0f)) {  /* |v| <= 1e6: resultado finito */
        hmbl.sensorData.RQ  = vco2 / vo2;
        hmbl.sensorData.REE = (3.941f * vo2 + 1.106f * vco2) * 1.44f;
    } else {
        hmbl.sensorData.RQ  = 0.0f;
        hmbl.sensorData.REE = 0.0f;   /* sem consumo medido nao ha gasto a mostrar */
    }
}
/* leituraFinita(): acrescentar VO2, VCO2, VE >= 0 e frações em [0,100].
 * coefVariation(): media <= 0 devolve -1.0f (sentinela "sem dado"): o arco mostra "--"
 * e calorimeterIsSteady() recusa cv < 0. */
```

**R-6. Conferência de Haldane (segunda barreira, não substitui o MAG)**

```c
/* Supoe VE e VO2 na MESMA condicao (STPD) -- fechar no contrato do MAG4. */
#define HALDANE_FIO2_MAX 0.95f   /* 1-FiO2 >= 0,05: evita a divisao explosiva */
#define HALDANE_TOL_REL  0.15f   /* a calibrar com dados reais */
bool sensorsHaldaneConsistent(const sensorReading_t * r)
{
    const float fi = r->FiO2 / 100.0f, fe = r->FeO2 / 100.0f, fc = r->FeCO2 / 100.0f;
    const float ve = r->VE * 1000.0f;                          /* L/min -> mL/min */
    if (!((fi > 0.0f) && (fi <= HALDANE_FIO2_MAX))) { return false; }  /* recusa NaN */
    if (!((fe >= 0.0f) && (fc >= 0.0f) && ((fe + fc) < 1.0f))) { return false; }
    if (!((ve > 0.0f) && (r->VO2 > 0.0f))) { return false; }
    const float vo2h = ve * ((((1.0f - fe - fc) * fi) / (1.0f - fi)) - fe);
    if (!(vo2h > 0.0f)) { return false; }
    return (fabsf(vo2h - r->VO2) / r->VO2) <= HALDANE_TOL_REL;
}
```

**R-7. ISR da UART4: continua uma interrupção por byte, mas byte com erro não entra como dado**

```c
static volatile uint32_t s_rxCortes;  /* muda a cada perda de integridade: o parser
                                         descarta o quadro em curso ao ver mudar */
void UART4_IRQHandler(void)
{
    const uint32_t isr   = UART4->ISR;
    const uint32_t erros = isr & (USART_ISR_ORE | USART_ISR_FE | USART_ISR_NE | USART_ISR_PE);
    if (erros != 0u) {
        UART4->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NECF | USART_ICR_PECF;
        INCR_SAT(s_rxErros);
        s_rxCortes++;
    }
    if ((isr & USART_ISR_RXNE_RXFNE) != 0u) {
        const uint8_t  b    = (uint8_t)UART4->RDR;     /* ler sempre: limpa o RXNE */
        const uint16_t prox = (uint16_t)((s_escreve + 1u) & (MAG_RX_TAM - 1u));
        if ((erros & (USART_ISR_FE | USART_ISR_NE | USART_ISR_PE)) != 0u) {
            /* byte corrompido: nao vira dado */
        } else if (prox == s_le) {
            INCR_SAT(s_rxPerdidos);
            s_rxCortes++;
        } else {
            s_anel[s_escreve] = b;
            s_escreve = prox;
        }
        INCR_SAT(s_rxTotal);
    }
}
/* + magUartLe(dst, max, &cortes): consumidor do parser, independente da USB. */
```

**R-8. Abortar exige gesto deliberado e não apaga**

```c
static void abortEvent(lv_event_t * e)
{
    const lv_event_code_t code = lv_event_get_code(e);
    if (examFlowState() == EXAM_RECORDING) {
        if (code != LV_EVENT_LONG_PRESSED) {       /* toque curto so avisa */
            headerMsg(STR_ABORT_HOLD /*novo*/, COL_WARN, MARKER_MSG_MS);
            return;
        }
        examFlowAbort();   /* examStoreAbort passa a MARCAR "interrompido" no cabecalho
                              (formato v3), em vez de be->remove() */
    } else if (code != LV_EVENT_SHORT_CLICKED) {
        return;
    }
    guiEnterRoot(loadCalHomeScreen);
    loadCalHomeScreen();
}
/* init: add_event_cb(..., LV_EVENT_SHORT_CLICKED) e (..., LV_EVENT_LONG_PRESSED) */
```

**R-9. Alocador do rasterizador de fontes, com a conta em bytes e com limite**

```c
static void *stbtt__hheap_alloc(stbtt__hheap *hh, size_t size)
{
    if (hh->first_free != NULL) {
        void *p = hh->first_free; hh->first_free = *(void **)p; return p;
    }
    if (hh->num_remaining_in_head_chunk == 0) {
        const size_t need = sizeof(stbtt__hheap_chunk) + size * (size_t)hheapCount;  /* BYTES */
        if (((size_t)Memhheap_chunkHead + need) > sizeof(Memhheap_chunk)) { return NULL; }
        stbtt__hheap_chunk *c =
            (stbtt__hheap_chunk *)((uint8_t *)Memhheap_chunk + Memhheap_chunkHead);
        Memhheap_chunkHead += (uint32_t)need;
        c->next = hh->head; hh->head = c; hh->num_remaining_in_head_chunk = hheapCount;
    }
    --hh->num_remaining_in_head_chunk;
    return (char *)hh->head + sizeof(stbtt__hheap_chunk)
         + size * (size_t)hh->num_remaining_in_head_chunk;
}
/* Mesma guarda para MemVertex/MemEdge/Mempoint e para 2*w+1 <= 512 do scanline_data. */
```

**Sem código, só a direção:**
- `flush_cb` deveria liberar o quadro no callback de recarregamento do LTDC, com o tratador existindo **antes** de habilitar a interrupção (ver `lvgl_port.h`).
- `Spo2`/`EtCO2`: sair do build ou ganhar limites de índice.
- `usbCdcEnvia`: chamar a transmissão dentro de uma seção que mascare a interrupção da USB.
- Conferir no arranque o bit de ECC da SRAM3 e ligar o `MSPLIM`.