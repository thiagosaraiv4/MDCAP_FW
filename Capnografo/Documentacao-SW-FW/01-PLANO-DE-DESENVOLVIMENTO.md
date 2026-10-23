# 01 — Plano de desenvolvimento de software

| | |
|---|---|
| **Documento** | DOC-SW-01, Plano de desenvolvimento de software |
| **Cláusula** | IEC 62304 §5.1 (plano), §4.1 (sistema de gestão da qualidade), §4.2 (gerenciamento de risco) |
| **Situação** | descreve **como o trabalho foi e é feito**, para ser revisado e aprovado pela qualidade. Onde o processo ainda não atende à norma, está dito |

## 1. Escopo

Software e firmware da IHM do Metabolix M1:
- o **firmware HM_BL** para o STM32U5G9 (hoje no kit STM32U5G9J-DK2);
- o **simulador Qt**, que compila a mesma aplicação e é o banco de ensaio.

Fora do escopo: o firmware do módulo analisador (MAG4), que é do fornecedor; o
hardware da placa; o software do PC.

## 2. Papéis

| Papel | Quem | Responsabilidade |
|---|---|---|
| Responsável técnico (RT) | Thiago Braga Saraiva | decide requisitos técnicos, aprova mudanças, libera versões |
| Revisão clínica e de produto | a preencher com nome e registro (hoje, o pai do RT) | revisa telas e regras clínicas; fornece exames de referência |
| Design de interface | William; aprovação de Paulo | desenhos das telas |
| Bancada e gravação | Ricardo; instalação por Vítor | grava e observa o firmware no kit; instala o simulador no painel de apresentação |
| Desenvolvimento assistido | Claude (Anthropic), sob direção do RT | escreve código, testes e documentos; toda entrega passa pelo RT |
| Revisão independente | agentes de IA **sem o contexto** do projeto, pedidos pelo RT | revisão adversária de código e de pacotes |

> **Para o auditor:** as "revisões independentes" das quais há registro de
> autoria (26/08, 22/09, 23/09 e 24/09) foram feitas por **agentes de IA em
> sessões sem memória do trabalho revisado**, e não por pessoas. As auditorias
> de 06/09 e de 10/09, e as revisões citadas no código e no relatório (11/08,
> 27/08 e 28/08), não têm autoria registrada. Elas acharam defeitos reais, e cada
> achado usado foi conferido no código à parte. Mas **não substituem a revisão
> por pessoa qualificada** que o sistema de qualidade da empresa exigir.

## 3. Modelo de ciclo de vida

Incremental. Cada incremento é: pedido ou achado → mudança pequena → caso de
teste visto falhar sem a correção → bateria completa → registro. As versões do
simulador (1.0.0 a 1.0.13) marcam os incrementos entregues para apresentação. O
firmware ainda não teve versão liberada (`HM_BL_VERSION` continua `"1.0.0"`).

## 4. Normas de referência

| Norma | Uso |
|---|---|
| IEC 62304 | ciclo de vida do software (este conjunto de documentos) |
| ISO 14971 | gerenciamento de risco (entrada técnica no DOC-SW-07) |
| IEC 60601-1-8 | sistema de alarmes (requisitos RS-ALM) |
| IEC 62366-1 | usabilidade (citada nos achados de uso, como o abortar de um toque) |
| IEC 60601-1 | segurança elétrica: é da placa, e não deste conjunto |

## 5. Entregáveis de software

| Documento | Onde |
|---|---|
| DOC-SW-00 a DOC-SW-13 | `Capnografo/Documentacao-SW-FW/` |
| Relatório de SW e FW (entregável da proposta) | `Capnografo/RELATORIO_SW_FW.md` |
| Estado do projeto, histórico e decisões | `Capnografo/ESTADO_DO_PROJETO.md` |
| Revisões independentes, na íntegra | `Capnografo/HM_BL/Docs/REVISAO-*.md` |
| Especificação da interface com o MAG4 | `Capnografo/ESPEC_INTERFACE_MAG4.md` |
| Auditoria de cores e temas | `Capnografo/AUDITORIA_TEMAS.md` |
| Código, testes e ferramentas | `Capnografo/HM_BL`, `Capnografo/Simulador`, `Capnografo/tools` |

## 6. Estratégia de verificação

Descrita no DOC-SW-08. Em resumo:
- **toda correção ganha um caso de teste**, e o caso só é aceito se **falhar**
  com a correção desfeita (controle negativo, uma sabotagem por build);
- **depois de mexer na bateria**, a lista de nomes dos casos é comparada com a
  da rodada anterior, e não só o total;
- **toque real do Windows** e ferramentas de medida (cor, geometria, quiosque),
  cada uma com controle negativo próprio;
- **revisão independente** antes de cada marco.

**Limite:** tudo isso roda no simulador. O comportamento no alvo (vídeo, GPU,
interrupções, falhas) só se prova na placa, e quase nada foi provado lá
(DOC-SW-08 §4).

## 7. Gerência de configuração

Descrita no DOC-SW-09. Git, branch `main`, tags nos marcos, pacotes com SHA-1.

## 8. Resolução de problemas

Descrita no DOC-SW-10. Cada achado ganha registro no `ESTADO_DO_PROJETO.md`,
com data, causa, correção e como foi verificado; os abertos formam o backlog em
fases.

## 9. Integração com o gerenciamento de risco

- **A partir de 25/09/2026**, toda mudança que mexe em **alarme, cálculo ou
  formato gravado** é registrada no DOC-SW-07 §3 antes de ser liberada. Antes
  disso não era: as mudanças de 22/09 entraram no pacote 1.0.13 sem registro
  formal, e o registro das anteriores foi reconstituído (DOC-SW-07 §3.2).
- **Decisão clínica não é tomada no código.** Onde o código precisou de um
  número (faixas, limiares, validade), ele está marcado como provisório e listado
  como decisão pendente (DOC-SW-03 §8).

## 10. Regras de trabalho em vigor

- `mag_uart.*` e `demo_backends.*` só mudam com autorização expressa do RT.
- Mudanças que podem reiniciar ou travar o arranque (watchdog, relógio, MPU,
  interrupção) só com a placa ligada ao depurador e a bancada ativa.
- Conferir a branch antes de cada commit.
- Nada de pasta de teste na raiz do `C:\`; testes em pasta temporária ou no
  `D:\`, apagada ao terminar.

## 11. Onde o processo ainda não atende à IEC 62304

| Ponto | Situação |
|---|---|
| Aprovação formal de documentos | não há assinaturas nem controle de revisão de documento além do git |
| Revisão de código por pessoa | as revisões registradas são de agentes de IA (§2) |
| Teste de unidade isolado | a bateria é de integração no simulador |
| Verificação no alvo | quase nenhuma |
| Classe de segurança | não atribuída (DOC-SW-02) |
| Registro de mudança com efeito sobre risco | vigente só desde 25/09/2026; o anterior foi reconstituído |
| Build de produção | o oficial é o do CubeIDE, mas ele só tem a configuração Debug com `DEMO=1`; a de produção não existe (DOC-SW-09 §3) |
| Justificativa do simulador como ambiente de teste | escrita em 25/09 (DOC-SW-08 §2.1), sem aprovação |
| Anomalias de SOUP | avaliadas em 14/10 para LVGL, stb_truetype, ST e newlib, e em 23/10 para a NemaGFX, pelo rastreador do LVGL, e as três bibliotecas Arduino (DOC-SW-06 §1.3) |
| Requisitos de origem | a proposta e a "Sugestão de telas" não estão no repositório; a planilha clínica nunca chegou |
