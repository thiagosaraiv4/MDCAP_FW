# Performance Report – IHM (MDCAP_FW)

> **Plano de Otimização e Registro de Métricas de Desempenho**  
> *Projeto Calorímetro Hospitalar (Metabolix M1) — 800x480 RGB565*  
> *Corpo de 03/08/2026; cabeçalho e avisos revisados em 14/08/2026*

---

## 0. LEIA ANTES: a que hardware cada número se refere

Este arquivo guarda medições, e **medição não se apaga por ficar velha** — se
apaga o contexto que a torna interpretável. Duas coisas mudaram depois de a
maior parte dele ser escrita:

| O documento supõe | Vale hoje |
|---|---|
| Alvo **STM32H743ZI**, 480 MHz | **O H743 saiu do projeto em 11/08/2026.** O alvo é o STM32U5G9 |
| **LVGL 9.2.2** | **9.5.0** desde 07/08/2026, com o *backend* NemaGFX/NeoChrom |

Os números do H743 continuam válidos **como história**: foram medidos naquele
hardware e explicam por que cada otimização foi feita. O que eles **não** são é
previsão do U5G9 — que tem cerca de um quarto do CoreMark do H743 e compensa
com GPU. A comparação está na "Atualização 07/08/2026", mais abaixo.

> 🔴 **Nenhum número deste arquivo foi medido no alvo atual.** Não existe placa
> do calorímetro nem kit do U5G9. As medições posteriores a 07/08 são do
> **simulador Qt em x86**, e estão marcadas como tal.
>
> Estado corrente do projeto: `ESTADO_DO_PROJETO.md`. Estado dos entregáveis da
> proposta: `RELATORIO_SW_FW.md`.

---

## 1. Metodologia de Engenharia

O processo de otimização da interface gráfica do firmware MDCAP é regido pelo ciclo **Medir ➔ Diagnosticar ➔ Otimizar ➔ Validar ➔ Documentar**. Nenhuma alteração de código ou configuração de hardware deve ser mantida sem validação empírica de ganho.

---

## 2. Histórico e Tabela de Otimizações

| Alteração / Experimento | FPS Médio | FPS Mín. | CPU (%) | Render (ms) | Flush (ms) | Observações e Decisão |
| :--- | :---: | :---: | :---: | :---: | :---: | :--- |
| **Baseline (v9.1 / Software / -O0)** | 42 | 3 | 84% | 17.3 | 5.2 | Estado inicial; queda na animação de abas (3 FPS, 99% CPU). |
| **Migração LVGL 9.2.2 + DMA2D Enabled** | 45 | 4 | 78% | 15.1 | 5.0 | Habilitado `LV_USE_DRAW_DMA2D` no `lv_conf.h`. |
| **Otimização do Loop Principal** | 48 | 5 | 70% | 14.5 | 5.0 | Removido `HAL_Delay(0)` compulsório quando `idle_ms == 0` em `main.c`. |
| **Remoção de Inércia no TabView** | 55 | 35 | 45% | 10.2 | 4.8 | Removidas flags `SCROLL_MOMENTUM/ELASTIC`, mantido arrasto suave por toque. |
| **Redução de Pontos dos Charts** | 58 | 40 | 38% | 8.5 | 4.8 | `TREND_POINT_COUNT` de 1440 ➔ 360 durante testes de pool de memória. |
| **Reimplementação Eixos `lv_scale`** | 58 | 40 | 40% | 8.8 | 4.8 | Ticks e escalas Y nativos do LVGL 9 integrados sem colisão de labels. |

---

## 3. Roteiro Sequencial de Otimização (Fases 0 a 16)

```mermaid
flowchart TD
    F0[Fase 0: Baseline & Métricas] --> F1[Fase 1: Instrumentação Interna]
    F1 --> F2[Fase 2: Atualização de Telas & Invalidações]
    F2 --> F3[Fase 3: Otimização de Objetos & Arvore DOM]
    F3 --> F4[Fase 4: Estilos, Bordas & Sombras]
    F4 --> F5[Fase 5: Fontes & Rasterizador TTF]
    F5 --> F6[Fase 6: Amostragem dos Charts]
    F6 --> F7[Fase 7: Formatos de Imagem & Decodificadores]
    F7 --> F8[Fase 8: Aceleração DMA2D Completa]
    F8 --> F9[Fase 9: LTDC & VSYNC]
    F9 --> F10[Fase 10: Estratégias de Framebuffer]
    F10 --> F11[Fase 11: Mapeamento da Memória SRAM/SDRAM]
    F11 --> F12[Fase 12: Caches I-Cache / D-Cache / MPU]
    F12 --> F13[Fase 13: Período do Tick & Scheduling]
    F13 --> F14[Fase 14: Prioridade de Tarefas & RTOS/Loop]
    F14 --> F15[Fase 15: Atualizações de Biblioteca]
    F15 --> F16[Fase 16: Renderizadores de Próxima Geração]
```

### Fase 0 – Baseline (Medições Iniciais)
- FPS médio e mínimo
- Tempo de `lv_timer_handler()`
- Tempo de `flush_cb()`
- Carga de CPU e ocupação de RAM interna (`RAM_D1`) vs SDRAM

### Fase 1 – Instrumentação de Alta Precisão (IMPLEMENTADO ✅)
- **Mecanismo**: Contador de ciclos de hardware do Cortex-M7 (**DWT Cycle Counter `DWT->CYCCNT`**) operando na frequência nativa de **480 MHz**.
- **Resolução**: Sub-microssegundo ($\le 0.002 \mu s$).
- **Estrutura global**: `g_perf` (declarada em `perf_measure.h` / `perf_measure.c`).
- **Métricas Instrumentadas**:
  - `g_perf.render_us`: Tempo de execução da função `lv_timer_handler()`.
  - `g_perf.max_render_us`: Maior pico de tempo de renderização em um quadro.
  - `g_perf.flush_us`: Tempo gasto na transferência de framebuffer (`flush_cb`).
  - `g_perf.charts_us`: Tempo gasto alimentando novos pontos em gráficos de tempo real.
  - `g_perf.font_us`: Tempo no rasterizador TrueType `stbtt` (`TT_get_bitmap_fmt_txt`).
  - `g_perf.frame_count`: Contador acumulado de quadros processados.

### Fase 2 – Atualização de Telas
- Garantir invalidação seletiva (`lv_obj_invalidate` pontual) apenas dos widgets modificados (ex: rótulo numérico do VO2), evitando redesenho do painel/card completo.

### Fase 3 – Estrutura de Objetos
- Auditagem da hierarquia de widgets para eliminar contêineres e painéis redundantes na árvore do LVGL.

### Fase 4 – Estilos
- Simplificação de estilos ativos (`border_width`, `shadow_width`, `outline`, `bg_opa`), eliminando blends desnecessários em áreas opacas.

### Fase 5 – Fontes
- Avaliação do custo do rasterizador TrueType `stbtt` vs fontes pré-renderizadas bitmap (`lv_font_conv`) para mitigar custo por caractere.

### Fase 6 – Otimização de Charts
- Ajuste do número de pontos visíveis nas curvas de tempo real e tendência sem perda visual.

### Fase 7 – Imagens
- Conversão de ativos bitmap para formatos nativos RGB565 / ARGB8888 com alinhamento de memória de 32 bits.

### Fase 8 – Cobertura DMA2D
- Garantir que operações de preenchimento (`fill`), cópia (`blit`) e blend de opacidade estejam efetivamente delegadas ao hardware DMA2D do STM32H7.

### Fase 9 – Sincronismo LTDC
- Alinhamento do descarte/troca de buffers no evento de `Reload` / VSYNC do LTDC para eliminar tearing e engasgos.

### Fase 10 – Configuração de Framebuffer
- Avaliação de `LV_DISPLAY_RENDER_MODE_DIRECT` com buffers duplos na SDRAM vs Buffers parciais na SRAM interna de alta velocidade (`RAM_D1`/`RAM_D2`).

### Fase 11 – Latência da Memória
- Reorganização do alocador de heap e estruturas críticas na SRAM interna (0 ns de wait-state) preservando a SDRAM apenas para framebuffers.

### Fase 12 – Caches e MPU
- Habilitação orientada da I-Cache e D-Cache com região de MPU `Write-Through` / `Non-Cacheable` nos framebuffers para evitar corrupção por DMA2D/LTDC.

### Fase 13 – Ajustes do Tick Engine
- Harmonização de `lv_tick_inc()` e `LV_DEF_REFR_PERIOD` com a taxa nativa de atualização do painel LCD (60 Hz).

### Fase 14 – Prioridade do Laço Principal
- Equilíbrio entre a aquisição de sensores (EtCO2, SpO2, Calorimetria) e o despachante de timers da interface gráfica.

### Fase 15 & 16 – Evolução da Biblioteca e NeoChrom
- Avaliação contínua de novas releases do LVGL e soluções vetoriais dedicadas.

---

## Atualização 07/08/2026 — alvo migrado para STM32U5G9

> As medições abaixo desta linha são do **simulador Qt em x86**, não do MCU. Não
> são comparáveis com os números do H743 acima. Estão registradas porque
> orientam decisões de arquitetura, não porque prevejam o desempenho embarcado.

### Simulador: de 22 para 60 FPS

| Configuração | FPS | Diagnóstico |
|---|---:|---|
| QTimer periódico 16 ms | 22 | Batimento contra `LV_DEF_REFR_PERIOD` (também 16 ms) |
| QTimer preciso 4 ms | 50–56 | Melhora, mas ainda desalinhado |
| QTimer preciso 1 ms | 39 | **Piora**: 1000 eventos/s inundam o laço de eventos |
| Reagendamento pelo `lv_timer_handler()` | **61** | Acorda na hora exata |

**Teto real medido** com a tela inteira invalidada a cada ciclo: **61 FPS**, com
2,2 ms de render e 0,35 ms de apresentação — cerca de 6× de folga.

Lição que vale para o U5: **medir FPS numa tela parada não mede nada.** O LVGL
só redesenha o que foi invalidado, então o contador marca a taxa de invalidação,
não a capacidade. Para medir o teto no hardware, forçar
`lv_obj_invalidate(lv_screen_active())` a cada ciclo.

E **medir o mínimo, não a média** — o baseline do H743 era 42 FPS médio com
3 FPS mínimo durante a animação de abas. A média escondia o modo de falha.

### Custo dos elementos novos

| Elemento | Render |
|---|---|
| Tela de calorimetria sem ícones | ~1 ms |
| Com quatro ícones Lucide em A8 | 3–4 ms |
| ThorVG habilitado (binário) | +8,5 MB no executável de debug |

### Orçamento de memória no U5G9

3.008 KB de SRAM contígua (verificado no datasheet, sem lacuna entre bancos).

| Uso | Tamanho |
|---|---|
| Dois framebuffers 800×480 RGB565 | 1.500 KB |
| `LV_MEM_SIZE` | 1.024 KB |
| Sobra para pilha e aplicação | ~480 KB |

**Canvas vetorial em execução não cabe**: `lv_draw_sw_vector()` aloca ARGB8888
de tela inteira (1.460 KB) independente do tamanho do desenho. Foi por isso que
os ícones travavam com o pool em 256 KB — `LV_ASSERT_HANDLER` num `while(1)`,
sem crash e sem log. Por isso os ícones são bitmaps A8 gerados dos SVGs.

### Reavaliar quando a DK2 chegar

- O U5 tem **655 CoreMark a 160 MHz** contra ~2.400 do H743 a 480 MHz. Os
  8,5 ms de render do H743 virariam ~30 ms em software puro: **a GPU NeoChrom
  não é bônus, é obrigatória.**
- `TREND_POINTS` (60) e as tendências de 24 h do `monitor.c` (cortadas de 1440
  para 360) foram reduzidas por pressão de memória no H7. Com ~1,5 MB livres,
  essa restrição não existe mais.
