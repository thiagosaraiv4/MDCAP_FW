# Cobertura da bateria do simulador — 25/11/2026

Pedida pela IEC 62304 (DOC-SW-01 §11.1: "teste de unidade com cobertura").
**Isto não é teste de unidade:** é a cobertura que a bateria de integração do
simulador (1542 verificações) alcança no código do aparelho,
`HM_BL/Application/App`. Medida sobre o `main` em `ea2a38d`.

```
sh tools/sim-cobertura.sh          # compila com --coverage, roda a bateria, mede
sh tools/sim-cobertura.sh medir    # so mede de novo
```

O build com cobertura é próprio (`Simulador/build/cobertura`, fora do git), e a
bateria nele deu **1542 ok / 0 falhas**, sem janela.

## Resultado

| | Executado | |
|---|---|---|
| Linhas | **96,9 %** | 7.726 de 7.976 |
| Desvios tomados ao menos uma vez | **79,2 %** | 2.945 de 3.718 |

Os arquivos que controlam perigo (DOC-SW-01 §11.1):

| Arquivo | Linhas | Desvios |
|---|---|---|
| `sensors.c` | 100 % | 88,5 % |
| `alarms.c` | 98,3 % | 91,3 % |
| `examFlow.c` | 100 % | 90,0 % |
| `gui/calorimeter.c` (janela de 5 min, estado estacionário) | 98,8 % | 86,4 % |
| `examStore.c` | 99,8 % | 74,0 % |
| `settingsStore.c` | 96,0 % | 66,7 % |

Os menos cobertos:

| Arquivo | Linhas | Desvios | Por quê |
|---|---|---|---|
| `gui/screenTemplate.c` | 0 % | — | código morto: `screenTemplateTask` é um dos 7 avisos de "definida e não usada" do firmware |
| `gui/power.c` | 43,5 % | 0 % | desligar e dormir: o `powerOff()` não tem chamador (manual do usuário, 25/11) |
| `audio.c` | 90,0 % | 25,0 % | `audioSetBackend` não tem chamador: não há backend de áudio |
| `gui/calService.c` | 85,8 % | 50,0 % | tela de serviço, ramos de diagnóstico |
| `app.cpp` | 94,8 % | 58,8 % | o ícone da bateria só em um nível (o simulador fixa 76 %) e sem medidor; o `PowerDown()` sem chamador; e o `silenceEvent`, o evento do sino da barra de status, **nunca é disparado**: a bateria pausa o som chamando `alarmsSilence()` direto. **Caso faltando:** o toque no sino |

Fora da medida: `powerManager.cpp` (o simulador não compila o driver do
carregador) e os dois vetores de imagem em `gui/resouces/`.

## Como ler

- **Linha executada não é linha verificada.** Um caso pode passar por ela sem
  conferir o efeito. O número mostra o que a bateria **não alcança**; o que ela
  alcança ainda depende de o caso afirmar a coisa certa, que é o papel dos
  controles negativos (`tools/controles/`).
- **Desvio é o número mais útil.** Os 773 desvios nunca tomados são a lista de
  onde procurar caso faltando. O `gcov` com `-b` gera o detalhe por linha
  (rodar sem `-n` dentro de `Simulador/build/cobertura/debug`).
- **O simulador não é o alvo.** O que só o firmware compila (`#ifndef QT_SIM`)
  não entra; o que só o simulador compila (`*_sim.cpp`) fica fora da pasta
  medida.
- **Ferramenta não qualificada.** `gcov` da MinGW 13.1 do Qt, sem validação
  formal (ISO 13485, 4.1.6), como o resto das ferramentas do projeto.

## O que falta para o item da norma

Teste de unidade **isolado** (Unity, CMock e Ceedling, ou equivalente) nos
arquivos acima, com meta de cobertura escolhida pelo fabricante. A medida desta
página serve de linha de base: mostra que a bateria já passa por quase todo o
código, e que o trabalho que falta está nos desvios.
