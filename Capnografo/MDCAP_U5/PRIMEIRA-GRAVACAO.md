# Primeira gravação no STM32U5G9J-DK2

Página única para quem for gravar. **Leia antes de ligar** — metade do que parece
defeito aqui é ausência conhecida, e está listada.

> ## O objetivo desta gravação é **ver a tela e tocar nela**.
>
> Não é ver o equipamento funcionar. Não há sensor de gás e não há memória
> permanente. O que está gravado é um **firmware de demonstração**, com dados
> sintéticos — a mesma cenografia do simulador.

---

## 1. Gravar

Precisa do cabo USB-C no conector **STLINK** do kit (não o outro). O gravador
está embarcado na placa; não é preciso sonda.

```bash
cd MDCAP_U5
make -j8
make flash
```

Ou pelo **STM32CubeIDE**: *File → Import → General → Existing Projects into
Workspace*, apontar para `MDCAP_U5`, e o botão **Build**. Se o Build reclamar,
veja a tabela no [LEIA-ME.md](LEIA-ME.md).

O arquivo sai em `build/MDCAP_U5.elf` (e `.bin`, `.hex`).

| | |
|---|---|
| Flash | 470 KB de 4 MB (**11,5 %**) |
| RAM | 2.282 KB de 3.008 KB (**75,9 %**) |

---

## 2. O que olhar, **nesta ordem**

Isto importa. Olhando tudo de uma vez, uma falha no passo 2 parece falha no
passo 5, e se perde o dia procurando no lugar errado.

| # | O que deve acontecer | Se não acontecer, olhe primeiro |
|---|---|---|
| 1 | **A tela acende** (mesmo que preta) | `BSP_LCD_InitEx`; clock a 160 MHz; `PWR_SMPS_SUPPLY` |
| 2 | **Aparece a tela inicial**, com o cartão de estado | `.bss` de 2,3 MB, os dois *framebuffers*, `_estack` |
| 3 | **A imagem é estável** — sem lixo, sem faixas, sem rasgo | ⚠️ ver a seção 4 |
| 4 | **O LED verde está APAGADO** | LED aceso = `BSP_TS_Init` falhou → é o **toque**, não a tela |
| 5 | **O toque responde** e a navegação anda | GT911, pelo I²C do BSP |
| 6 | **Os números se mexem sozinhos** na monitoração | os sensores sintéticos; ver seção 3 |
| 7 | **A lista de exames tem 2 linhas**, um Contínuo e um Pontual | a semeadura do demo |

Vale **fotografar cada passo**, mesmo os que derem certo. Uma foto do passo 2 é
o que permite dizer depois se um defeito do passo 5 já estava ali.

---

## 3. O que o firmware de demonstração faz

Está em [`Core/Src/demo_backends.c`](Core/Src/demo_backends.c), inteiro dentro de
`#if MDCAP_DEMO`. Para gravar sem ele: `make DEMO=0`.

| | O que instala |
|---|---|
| **Sensores** | Valores plausíveis de adulto ventilado, com deriva lenta. **A mesma conta do simulador**, de propósito: se a curva no painel não parecer a do simulador, a diferença está no desenho, não no dado |
| **Ajustes, calibração, alarmes** | Persistência **em RAM** — sobrevive à navegação, **some no reinício** |
| **Exames** | Piscina em RAM: 4 exames de até 48 KB (~3 h cada). Somem no reinício |
| **Semeadura** | Dois exames gravados no arranque — um contínuo de 2 h e um pontual de 25 min — para a lista, o resultado e os gráficos terem o que mostrar |

A semeadura passa pelo **mesmo caminho que o operador percorre** (`examFlow`), e
não escrevendo por baixo: o que aparecer na tela é o que apareceria de verdade.

> ⚠️ **Isto não é o produto.** Quando existir o driver do MAG4 e o meio de
> armazenamento, o padrão vira `DEMO=0` e este arquivo sai.

---

## 4. Se a imagem vier corrompida

**Suspeito nº 1: cache.** O projeto oficial da LVGL para este mesmo kit chama
`HAL_SYSCFG_DisableSRAMCached()`, que tira a SRAM interna da **DCACHE2** — e o
nosso *framebuffer* é SRAM interna, escrita pela GPU e lida pelo LTDC.

Conferido: **ninguém liga a DCACHE2 no nosso build**, nem o nosso código nem o
BSP, então em princípio não morde. Mas se aparecer **lixo, faixas ou imagem
congelada**, é o primeiro lugar a olhar. O segundo é a `ICACHE`: eles configuram
`ICACHE_1WAY` antes de ligar, e nós ligamos direto.

---

## 5. O que já se sabe que **não** funciona — não reportar como defeito

| | Por quê |
|---|---|
| **Alarme não emite som** | O kit **não tem buzzer**. O alarme visual funciona. Num teste de alarme isto parece defeito e não é |
| **Brilho não responde** como no produto | No produto é PWM por TIM15; no kit é o BSP |
| **Sem bateria e sem carga** | Não há BQ24295 nem BQ27441 na placa |
| **Nenhum gás real** | O protocolo do MAG4 não chegou. Os números são cenografia |
| **Nada sobrevive ao reinício** | A persistência é em RAM |
| **Exportar CSV falha** | Não há porta USB A nem pendrive. A tela mostra a mensagem certa |
| **A aparência difere do simulador** | O NeoChrom desenha bordas e texto com antisserrilhado próprio; ver [LEIA-ME.md](LEIA-ME.md) |

O [`Core/Src/board_shim.c`](Core/Src/board_shim.c) tem **onze símbolos de placa
que são dívidas anotadas**, não implementações. Vale ler antes de qualquer
ensaio.

---

## 6. O que reportar, e como

Para um relato ser útil, precisa dizer **em que passo da seção 2 parou**. Um
"não funcionou" não distingue tela morta de toque morto, e são caminhos de
investigação completamente diferentes.

O melhor relato é: **a foto do último passo que deu certo, e a foto do que
apareceu no passo seguinte.**
