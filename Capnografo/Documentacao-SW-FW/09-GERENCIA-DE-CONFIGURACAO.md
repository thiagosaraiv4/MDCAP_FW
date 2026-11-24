# 09 — Gerência de configuração

| | |
|---|---|
| **Documento** | DOC-SW-09, Gerência de configuração de software |
| **Cláusula** | IEC 62304 §8 (identificação, controle de mudança, registro de estado), §5.1.9 |
| **Situação** | descreve o que é feito hoje |

## 1. Repositório

| Item | Valor |
|---|---|
| Servidor | GitHub, `thiagosaraiv4/MDCAP_FW`, **privado** |
| Branch de trabalho | `main` |
| Clone de trabalho | `C:\dev\Capnografo` |
| Histórico | desde 03/08/2026 (`bcd9de4`, "Baseline: LVGL 8.4.1 funcional") |
| Autoria | commits do RT; os feitos com assistência trazem a linha `Co-Authored-By` |

**Itens de configuração** (o que entra no controle):

| Pasta | Conteúdo |
|---|---|
| `Capnografo/HM_BL/` | firmware: `Core/`, `Application/` (aplicação e SOUP), `Drivers/`, `Middlewares/`, `Makefile`, `.cproject`, `STM32U5G9ZJTXQ_FLASH.ld`, `Docs/` |
| `Capnografo/Simulador/` | simulador Qt, bateria de testes, dados do exame em loop, pacote de apresentação |
| `Capnografo/tools/` | ferramentas de verificação |
| `Capnografo/Documentacao-SW-FW/` | este conjunto de documentos |
| `Capnografo/*.md`, `HISTORICO_ALTERACOES.txt` | relatório, estado, auditorias, especificação do MAG |
| `Capnografo/MDI IHM/` | projeto Altium de uma placa da MDI; **não é item de software** |

Fora do controle, de propósito: pastas de build (`HM_BL/build/`, no
`.gitignore`), dados de teste, pacotes ZIP gerados.

## 2. Identificação de versões

| O quê | Como se identifica |
|---|---|
| Firmware | commit do git; a constante `HM_BL_VERSION` (`app.h:564`) **ainda é `"1.0.0"` e nunca foi mudada**. Até existir uma liberação de firmware, o commit é a identificação |
| Simulador de apresentação | versão no pacote (`MetabolixM1_simulador_v1.0.x.zip`), tag git, SHA-1 do ZIP e do executável |

**Tags existentes:**

| Tag | Marco |
|---|---|
| `v1.0.13` | simulador 1.0.13, aprovado e congelado para a apresentação na Advantech (`1807cff`) |
| `v1.0.5` | estado completo em 18/08/2026 |
| `v0.1-produto-tela-viva` | ponto mais avançado rumo ao produto, 29/08/2026 |
| `esteira-sdd-ok`, `bancada-pronta`, `dois-pacotes` | pontos de controle de 04, 06 e 08/09/2026 |
| `passo-2-ok`, `passo-3-ok`, `passo-3-revisado`, `uma-configuracao` | migração para o `HM_BL` |
| `tres-temas` | três temas de cor (auditado em `AUDITORIA_TEMAS.md`) |

**Pacotes entregues** (ficam em `C:\dev\`, fora do repositório):

| Pacote | SHA-1 | Commit |
|---|---|---|
| `MetabolixM1_simulador_v1.0.13.zip` | `795c239b8b06d060a31c17d78cdf98773d2c27dd` | `1807cff` |

## 3. Como reproduzir o build

**Build oficial (decisão do responsável técnico, 25/09/2026).** O binário de
produção é o do **build gerenciado do STM32CubeIDE** (`HM_BL/.cproject`) para o
STM32U5G9. A versão clínica final será compilada com `DEMO=0`. O binário Qt é
ferramenta de verificação, e não produto.

| Build | O que é | Situação em 25/09 |
|---|---|---|
| **CubeIDE** (`.cproject`) | **oficial** | uma configuração só, **"Debug", com `HM_BL_DEMO=1` e `HM_BL_BOARD_DK2`**. **A configuração de produção (`DEMO=0`) não existe ainda** |
| `Makefile` | conferência independente | é dele que saem os tamanhos citados na documentação (530.964 B de código no `a039fdc`, `DEMO=1`, 24/11/2026) |

⚠️ **Que os dois geram o mesmo binário não foi provado.** Até ser, um resultado
medido no binário do Makefile vale para o Makefile.

**Pelo Makefile:**
```bash
cd Capnografo/HM_BL
make            # com o make e o arm-none-eabi-gcc dos plugins do STM32CubeIDE 2.2.0
```

| Variável | Padrão | Efeito |
|---|---|---|
| `DEMO` | 1 | backends de demonstração: sensores sintéticos e armazenamento em RAM |
| `LV_NEMA` | 1 | GPU NeoChrom. `LV_NEMA=0` desliga os dois lados (gera `-DHM_BL_NO_NEMA=1`, que o `lv_conf.h` respeita, e tira a biblioteca do link) |
| `DIAG` | 0 | diagnóstico do LCD |
| `OPT` | `-Os -g3` | otimização |

`make NEMA=0` **para com erro** ("a variável é LV_NEMA, não NEMA",
`Makefile:291-293`), desde o `9a577fc` (02/09/2026). Em 31/08 o make aceitava
esse nome calado e gerava um binário com GPU; foi daí que veio a guarda.

O `make` e o compilador **não estão no PATH** do Bash desta máquina: ficam em
`C:\ST\STM32CubeIDE_2.2.0\STM32CubeIDE\plugins\` (`*make*` e
`*gnu-tools-for-stm32*`).

**Simulador:** Qt 6.11.1 com MinGW 13.1, projeto `Simulador/QtLvgl.pro`. Arquivo
novo em `App/` pede entrada no `.pro` e um `qmake`. No build de depuração, o
`ld` às vezes sai com erro calado e deixa um `.exe` do tamanho certo cheio de
zeros: ligar com outro nome e copiar.

**Versões de ferramenta:** DOC-SW-06 §3.

## 4. Controle de mudança

1. Toda mudança nasce de um pedido do RT, de um achado de revisão ou de um
   defeito observado, e fica registrada no `ESTADO_DO_PROJETO.md`.
2. Mudança que afeta alarme, cálculo ou formato gravado passa pelo DOC-SW-07 §3
   (regra vigente desde 25/09/2026).
3. Commit na `main` só com a bateria verde e, para correção, com o controle
   negativo feito.
4. **Arquivos protegidos: não há mais.** `mag_uart.*` e `demo_backends.*`
   eram protegidos até 13/11/2026, quando o RT liberou ("pode anotar que não
   tem mais arquivos protegidos"). Mudam como qualquer outro arquivo, pelas
   regras acima.
5. Conferir a branch antes de cada commit: sessões paralelas já trocaram a branch
   da árvore compartilhada sem avisar.
6. Pacote para terceiros sai de build com a árvore limpa, é auditado a partir da
   cópia extraída, e ganha tag e SHA-1.

## 5. Registro de estado

| Onde | O quê |
|---|---|
| `ESTADO_DO_PROJETO.md`, seção "ONDE ESTAMOS" | estado atual, decisões, backlog |
| `HISTORICO_ALTERACOES.txt` | uma linha por marco |
| `RELATORIO_SW_FW.md` | o entregável, por emissão |
| git | cada mudança, com mensagem que diz o porquê |
