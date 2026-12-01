# Proposta: o fluxo do aparelho com o MAG real (protocolo B01.40)

26/11/2026. Escrita depois da revisão independente da integração do B01.40
(três revisores e um verificador por achado; registros em
`D:\arquivo-capnografo\mag4\`). **Daqui estão implementadas, por decisão do
Thiago, a validade do valor (§3, 30/11/2026) e a espera do zeramento com a recusa
do início (§2, só ENCERRANDO e a recusa do 0xCB, 01/12/2026; teto de 60 s).** O que já
está no `main` é a recepção: fila, leitor, backend e a contagem das respostas.
Esta proposta é o passo seguinte, e várias partes mudam o que o operador vê ou
quando um alarme dispara, por isso esperam o Thiago.

Protocolo: `ESPEC_INTERFACE_MAG4.md`, seção de 26/11/2026. PDF em
`D:\arquivo-capnografo\mag4\Protocolo_MAG_EVOG1_B0140.pdf`.

## 1. Os achados confirmados que esta proposta resolve

| # | Achado | Efeito com o MAG ligado (build `DEMO=0`) |
|---|---|---|
| R2/R7 | Um quadro por respiração contra o `SENSOR_TIMEOUT_MS` de 3 s | Com FR 12, o enlace cai ~2 s a cada respiração: alarme ALTO de comunicação piscando, "--" na tela, ~40 % das amostras inválidas (~70 % com FR 6) |
| R8 | Fora do exame o MAG não manda nada | Tela inicial e monitoração antes de "Iniciar registro" com "Sem comunicação" e alarme permanente; o operador não vê valor ao vivo antes de gravar |
| R3/R9 | `magEncerraExame` volta a PRONTO na hora; o MAG fica no zeramento até o 0xF1 | "Novo exame" logo depois de finalizar: o MAG recusa o 0xCB (0xDB "1"), e nós gravamos um exame vazio, com alarme de enlace (visto no kit em 01/12/2026, MAG emulado com zeramento de 60 s; **corrigido em 01/12/2026**) |
| R4 | Autocal medido pelos 40 s e sem o aquecimento 0xC0 antes | Se o Autocal real passar de 40 s, o 0xCB é recusado; com o sensor de CO2 frio, todos os quadros saem com CO2 0,00 e viram falha de sensor |
| R5 | Recalibrar durante a calibração reinicia o relógio local | O MAG recusa o segundo 0xC1, e o "pronto" sai ~30 s depois do real |
| R10 | Piscina de exames em RAM no `DEMO=0` | Exame contínuo para de gravar em ~4,1 h; o 5º exame apaga o mais antigo sem perguntar |

## 2. A máquina de estados proposta para o `mag.c`

Hoje: OCIOSO → CALIBRANDO (40 s) → PRONTO → EM_EXAME → PRONTO, andando pela
nossa intenção, sem olhar o MAG.

Proposta: andar pela **resposta do MAG**, com teto de tempo do nosso lado (o
MAG não tem timeout, documento §11).

```
DESCONHECIDO --0xA0 responde--> OCIOSO
OCIOSO      --0xC0, 0xD0 "0"--> AQUECENDO --0xF1 "0"--> AQUECIDO
AQUECIDO    --0xC1, 0xD1 "0"--> CALIBRANDO --0xF1 "0"--> PRONTO
PRONTO      --0xC4/0xC5, 0xCB--> EM_EXAME (1º quadro 0x03 confirma)
EM_EXAME    --0xCF--> ENCERRANDO --0xF1 "0"--> PRONTO
qualquer    --recusa "1"--> volta ao anterior e avisa
qualquer    --teto sem resposta--> FALHA_MAG (alarme técnico)
```

- **No arranque:** consultar 0xA0. Se o MAG estiver em exame (5, 6 ou 8), um
  reinício nosso deixou o exame dele correndo: mandar 0xCF e esperar o 0xF1.
- **Recalibrar** só em OCIOSO, AQUECIDO ou PRONTO (corrige R5).
- **"Novo exame"** só em PRONTO; durante ENCERRANDO, o botão espera o
  zeramento (corrige R3/R9).
- **Tetos propostos:** aquecimento 40 s (o documento diz ~20 s), Autocal 120 s,
  zeramento 60 s. Precisam da resposta do fornecedor (pergunta 5 do ESPEC).

**O que muda na tela:** a calibração passa a durar o que o MAG levar, e não 40 s
fixos; aparece o aquecimento antes; o "Novo exame" pode esperar alguns segundos
depois de finalizar.

## 3. O enlace: duas perguntas diferentes

Hoje uma só regra ("chegou quadro nos últimos 3 s") responde a duas perguntas:

1. **O MAG está vivo e ligado?** É a do alarme de comunicação.
2. **O valor na tela é de agora?** É a da validade da amostra.

Proposta:

- **Batimento:** mandar 0xA0 a cada 1 s em qualquer estado. O documento permite
  consulta a qualquer momento, inclusive em exame (§4), e o byte recebido ainda
  mantém o MAG longe do desligamento por inatividade (§3). **Enlace vivo = alguma
  resposta nos últimos 3 s.** Isso responde à pergunta 1 dentro e fora do
  exame, e resolve o R8.
- **Validade do valor:** o último quadro vale até **2,5 respirações** (calculado
  pela FR do próprio quadro), com teto de 15 s. Com FR 12 são 12,5 s; com FR 6,
  15 s. Isso resolve o R2/R7 sem esconder um MAG que parou de medir.
- **Fora do exame**, a tela inicial mostra o estado do MAG (aquecendo,
  calibrando, pronto) no lugar dos números, porque ele não mede fora do exame.

**Decisões do Thiago:**

- [x] **Validade do valor (30/11/2026: aprovada e feita, R2/R7 resolvidos).** Como
  não há batimento, a mesma validade governa o valor e o alarme de comunicação.
  2,5 respirações com teto de 15 s é a proposta. É
  uma decisão clínica: o tempo até o alarme de "sem dado" passa a depender da
  FR.
- [ ] **Tela inicial e monitoração em PRONTO** sem números. A outra saída seria
  mandar 0xCB já na monitoração, mas isso abriria um exame no MAG antes de o
  operador gravar.
- [ ] **Faixa de VE** (0xC4 alta, 0xC5 baixa): qual usar e quando. O documento
  diz que a baixa está "em avaliação".
- [ ] **FiO2:** hoje está fixa em 20,93 % (`MAG_FIO2_SUPOSTA_PCT`).

## 4. Armazenamento (R10)

A piscina em RAM foi dimensionada para a demonstração. Para a bancada com o MAG,
basta como está, e o comentário em `demo_backends.c` diz os limites. O produto
precisa do armazenamento não volátil, que segue em aberto (DOC-SW-10).

## 5. Como verificar, quando for feito

- No simulador: um **MAG simulado** em C, que responde ao que mandamos com os
  tempos do documento (0xD1 "0", texto de calibração, 0xF1 "0", quadros a cada
  respiração). Ele faz os casos de fluxo rodarem sem placa e serve de
  controle negativo para cada transição.
- Na bancada sem o MAG: um **emulador no PC** por adaptador USB-serial no CN1,
  com o mesmo comportamento, para ver a tela inteira com o fluxo real.
- Na bancada com o MAG: o roteiro do bloco 3 (bancada 9) e a captura pela CN2.

## 6. Ordem sugerida

1. O MAG simulado no simulador (sem mudar comportamento, só para testar).
2. A máquina de estados do §2, com os casos.
3. O batimento e a separação do §3, depois da decisão da validade.
4. A tela de estado do MAG fora do exame.
