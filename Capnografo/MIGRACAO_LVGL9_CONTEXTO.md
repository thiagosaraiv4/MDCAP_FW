# Documentação de Contexto Técnico: Migração para LVGL 9 (MDCAP_FW)

> **Data**: 03 de Agosto de 2026  
> **Projeto**: Capnógrafo MDCAP_FW  
> **Hardware**: STM32H743ZITx (ARM Cortex-M7 com FPU de dupla precisão, LTDC 800x480 RGB565, SDRAM FMC em 0xC0000000)  
> **Versão Inicial do LVGL**: 8.x  
> **Versão Alvo do LVGL**: 9.1.0  
> **Status Atual**: Compilação sem erros, tela LCD alimentada e acesa, relógio de tick do LVGL 9 configurado via `HAL_GetTick()`.

---

## 1. Visão Geral da Arquitetura

O firmware do Capnógrafo roda em um **STM32H743** gerenciando display LCD 800x480 via periférico **LTDC** e **FMC SDRAM** com Framebuffers em `0xC0000000` (FB1) e `0xC00BB800` (FB2).

- **Controlador Gráfico**: LVGL 9.1.0 (`Core/Application/Library/lvgl/`).
- **Fontes**:
  - `Monitor_val.c`: Fonte bitmap monoespaçada para valores numéricos grandes de sinais vitais (EtCO2, SpO2, FR, PR).
  - `tt_font.c`: Motor customizado baseado em TrueType/stb_truetype para fontes escaláveis (`ubuntu_16`, `ubuntu_60`, `lv_font_tt`, `lv_font_tt_12`, `lv_font_tt_16`).
- **Telas da Aplicação GUI (`Core/Application/App/gui/`)**:
  1. `splash.c`: Tela de boot/carregamento (Handmet Hospital + barra de progresso + splash tasks).
  2. `home.c`: Tela inicial de boas-vindas e seleção.
  3. `menu.c`: Menu principal da aplicação.
  4. `monitor.c`: Tela principal de monitoramento continuo (curvas de ondas de capnograma, pletismografia e calorimetria).
  5. `EtCO2.c`: Configurações de exibição do sinal de EtCO2.
  6. `SpO2.c`: Configurações de exibição do sinal de SpO2.
  7. `newPatient.c`: Cadastro e dados do paciente.
  8. `settings.c`: Ajustes gerais do sistema.
  9. `setAlarms.c`: Configuração de limites de alarmes de parâmetros.
  10. `general.c`: Configurações de data/hora/idioma/brilho.
  11. `power.c`: Gerenciador de desenergização e standby.
  12. `screenTemplate.c`: Template de criação de telas.

---

## 2. Principais Alterações de API Realizadas (LVGL 8 ➔ LVGL 9)

### 2.1 Display e Instanciação (`main.c`)
- **LVGL 8**: `lv_disp_drv_t` + `lv_disp_draw_buf_t` + `lv_disp_drv_register(&lv_display_driver)`.
- **LVGL 9**:
  ```c
  lv_init();
  lv_tick_set_cb(HAL_GetTick); // ESSENCIAL para os timers do LVGL funcionarem no STM32
  lv_display_driver = lv_display_create(MY_DISP_HOR_RES, MY_DISP_VER_RES);
  lv_display_set_buffers(lv_display_driver, FB1, FB2, (MY_DISP_HOR_RES * MY_DISP_VER_RES * sizeof(lv_color_t)), LV_DISPLAY_RENDER_MODE_DIRECT);
  lv_display_set_flush_cb(lv_display_driver, flush_cb);
  ```

### 2.2 Callback de Flush e Recarga do LTDC (`main.c`)
```c
void flush_cb(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
    HAL_LTDC_SetAddress(&hltdc, (uint32_t)px_map, 0);
    __HAL_LTDC_RELOAD_CONFIG(&hltdc); // OBRIGATÓRIO no STM32H7 para o LTDC atualizar o registrador ativo
    lv_display_flush_ready(disp);
}
```

### 2.3 Ativação de Pinos de Hardware e Backlight (`main.c` / `app.cpp`)
Para acender a tela e manter a alimentação dos barramentos físicos ativada:
```c
// Ativação dos barramentos de alimentação física no main.c (USER CODE BEGIN 2)
HAL_GPIO_WritePin(PRH_EN_GPIO_Port, PRH_EN_Pin, GPIO_PIN_SET); // Power Rail High Enable
HAL_GPIO_WritePin(LTDC_EN_GPIO_Port, LTDC_EN_Pin, GPIO_PIN_SET); // LTDC Enable
HAL_TIM_PWM_Start(&htim15, TIM_CHANNEL_1);
__HAL_TIM_MOE_ENABLE(&htim15); // OBRIGATÓRIO para Advanced Timers (TIM15) no STM32H7
TIM15->CCR1 = 800; // Brilho em 80%
```

### 2.4 Motor de Fontes TrueType (`tt_font.c`)
- Adaptado para a estrutura do LVGL 9:
  - `dsc_out->format = LV_FONT_GLYPH_FORMAT_A8` (substituindo `.bpp = 8`).
  - `g_dsc->resolved_font` para resolução da instância da fonte.
  - Protótipo de bitmap: `TT_get_bitmap_fmt_txt(lv_font_glyph_dsc_t * g_dsc, uint32_t letter, lv_draw_buf_t * draw_buf)`.
  - Estrutura auxiliar `tt_font_dsc_t` associada ao ponteiro `font->dsc`.

### 2.5 Objetos da GUI Refatorados para LVGL 9
1. **Atribuição de Telas Ativas**: Trocado `lv_scr_act()` por `lv_screen_active()`.
2. **Flags de Objetos**:
   - `lv_obj_clear_flag(obj, flag)` ➔ `lv_obj_remove_flag(obj, flag)`.
3. **Eventos**:
   - `lv_event_send(obj, code, param)` ➔ `lv_obj_send_event(obj, code, param)`.
   - `lv_indev_get_act()` ➔ `lv_indev_active()`.
   - `lv_indev_get_key(dev)` usado para leitura de teclas do encoder.
   - Definido `#define LV_EVENT_USER (lv_event_code_t)100`.
4. **Widgets**:
   - **TabView**: `lv_tabview_create(lv_screen_active())` (1 argumento em LVGL 9).
     - Usadas APIs `lv_tabview_get_tab_count()`, `lv_tabview_get_tab_active()`, `lv_tabview_set_active()`, `lv_tabview_set_tab_bar_position()`.
   - **MsgBox**: `lv_msgbox_create(lv_screen_active())` (1 argumento em LVGL 9).
     - Botões e título criados via `lv_msgbox_add_title()`, `lv_msgbox_add_text()`, `lv_msgbox_add_footer_button()`.
   - **Buttons**: `lv_btn_add_text` substituído por rótulos `lv_label_create(btn)` filhos do botão.
   - **Recolor em Labels**: `lv_label_set_recolor` removido.
   - **Imagens**: `Logo.c` e `battery.c` migrados para `lv_image_dsc_t` e `LV_COLOR_FORMAT_RGB565A8`.
   - **Labels Customizados**: Removidas chamadas de `lv_label_set_size`.

---

## 3. Matriz Anti-Regressão (Pontos Críticos)

Qualquer alteração futura deve preservar os 6 requisitos invioláveis do sistema:

1. **Escala dos Capnogramas**: EtCO2 em 0–60 mmHg e SpO2 em 0–127.
2. **Rótulos dos Eixos**: REE até 3000 Kcal/d sem truncamento de bordas.
3. **Eixo do RQ**: Exibição correta com 2 casas decimais (ex: `0.80`).
4. **Valores dos Cards**: Numerais inteiros visíveis sem cortes.
5. **Estado Inicial dos Alarmes**: Alarme de calorimetria desativado por padrão no boot.
6. **Decimais e Glifos**: Sinais vitais com 1 casa decimal e sem glifos corrompidos ("tofu").

---

## 4. Histórico de Commits do Git

O repositório local contém todo o histórico incremental da migração:
- `7ccaaa0`: Porta `tt_font.c` para API de fontes do LVGL 9 e remove chamadas restantes de `lv_label_set_size`.
- `6211f30`: Migra chamadas de `tabview`, `msgbox`, `event_send` e `chart` para LVGL 9 em `monitor.c`, `newPatient.c` e `setAlarms.c`.
- `0f6ac99`: Corrige chave de fechamento extra e guarda `lv_chart_set_axis_tick` em `monitor.c`.
- `90293c6`: Adiciona `__HAL_LTDC_RELOAD_CONFIG` no `flush_cb` para ativar troca de buffers no LTDC.
- `6d20d45`: Ativa `MOE` em `htim15` para ligar o PWM do Backlight no STM32H7.
- `7ef66ff`: Energiza os pinos de hardware `PRH_EN` e `LTDC_EN` em `main_app()`.
- `78bce4e`: Liga o barramento de alimentação do display e ativa o PWM do Backlight no início do `main.c`.
- `46f02b1`: Configura `lv_tick_set_cb(HAL_GetTick)` no LVGL 9 para sincronizar timers do LVGL com o SysTick do STM32.
- `6622574`: Deleta o contêiner `wd_splashPage` e invoca `lv_obj_move_foreground(wd_homePage)` para transição garantida do Splash para a Tela Inicial (Home).
