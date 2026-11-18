# DOC-SW-15: decisões do RT pedidas pela auditoria de 30/10/2026

**Situação:** **decidido em 18/11/2026: o RT aceitou as sete propostas** ("1 a 7 aceito"). Implementadas no mesmo dia, cada uma com caso de bateria e controle negativo (`tools/controles/decisoes-rt.py`); ver a coluna "Feito" abaixo e os requisitos RS-FLX-18, RS-FLX-19, RS-ALM-17 a 19, RS-MED-13 e 14 do DOC-SW-03. A versão anterior desta linha dizia: aberto, para o RT decidir.

Esta folha é a prioridade 2 da §16 do `HM_BL/Docs/AUDITORIA-CORE-APP-2026-10-30.md`: os itens 1 a 7 da §14. São decisões de produto ou clínicas, baratas agora e caras depois que houver exames reais. A coluna "Proposta" é a sugestão de engenharia, para ser aceita ou trocada; não é decisão.

| # | Pergunta | Hoje | Proposta | O que muda se aceita |
|---|---|---|---|---|
| 1 | "Novo exame" abre vazio, ou com o paciente anterior e conferência? (AUD-CORE-APP-008) | Abre com nome, nascimento, sexo, peso e altura do anterior; trocar só o nome passa sem aviso | Abrir vazio. Repetir o mesmo paciente é fácil pela busca, que já traz o cadastro com conferência (RS-ARM-06) | `examFlowStartSetup` zera os campos; escrever a regra em RS-FLX-11 |
| 2 | Os limites de alarme voltam ao padrão no paciente novo? São do paciente ou do serviço? (AUD-CORE-APP-011) | Persistem e passam ao paciente seguinte, mesmo depois de reiniciar, sem aviso | Voltar ao padrão do serviço a cada cadastro novo, e o ajuste vale só para aquele paciente | Reset ao entrar em cadastro novo; corrigir comentários; revisar RS-ALM-04 |
| 3 | O "Novo exame" da monitoração muda de nome, pede confirmação de paciente? (AUD-CORE-APP-009) | Um toque começa a gravar em nome do paciente anterior, sem calibrar | Trocar o rótulo para "Repetir exame" e pedir confirmação mostrando o nome do paciente | Texto novo em `i18n.c` e uma pergunta; mantém a D-12 |
| 4 | Ajustes e limites ficam inalcançáveis com exame gravando? (AUD-CORE-APP-010) | Inalcançáveis: mudar um limite exige finalizar ou descartar | Abrir só a tela de limites durante a gravação, sem Service e sem apagar exame | Novo acesso pela monitoração; se a restrição ficar, corrigir comentários e ramos mortos |
| 5 | A equação do predito vai no cabeçalho do exame? O resultado diz qual usou? (AUD-CORE-APP-012) | A escolha não fica no exame, e o resultado não diz a equação | Mostrar o nome da equação no resultado agora, e levar ao cabeçalho na próxima mudança de formato do arquivo | Texto na tela de resultado; depois, versão nova do cabeçalho |
| 6 | Quadro com `fault` conta como medida? (AUD-CORE-APP-016) | Conta: números em cor normal, energia somando, "Estável" no arquivo junto com o motivo "sensor" | Não contar: mesma regra de quadro recusado. Confirmar com o contrato do MAG | `sensorsReadingCurrent()` e RS-MED-11 |
| 7 | Fisiológico é inibido sem medida de agora, ou a técnica sobe de prioridade? (AUD-CORE-APP-029) | A faixa diz "FiO2 ..." de um valor que não existe mais, e o alarme de sinal fica atrás | Decidir na análise de risco. Sugestão: manter o fisiológico ligado e subir a técnica para a frente da faixa, para nenhum alarme sumir | `evaluate()` em `alarms.c` e P-05 |

## Como responder

Basta o número e "aceito", ou a alternativa. Cada item aceito entra pelo fluxo de sempre: caso de bateria falhando antes, correção, controle negativo.

## O que não está nesta folha

Os itens 8 a 15 da §14 continuam abertos na auditoria. O item 11 (marco que apaga o aviso da D-14) foi implementado pelo texto da decisão: o aviso some ao começar a gravar, e não ao tocar em "Novo exame". Se o RT preferir o outro marco, é uma linha.

## Feito em 18/11/2026

| # | Decisão | O que mudou | Requisito |
|---|---|---|---|
| 1 | aceita | `examFlowStartSetup` zera `hmbl.patient`; reabrir o cadastro do mesmo exame (`examFlowEnterSetup`) não zera | RS-FLX-18 |
| 2 | aceita | o cadastro novo chama `resetAlarmLimits()` (separada de `resetSettings()`) e grava; o aviso de limites perdidos sai se a gravação não falhar | RS-ALM-17 |
| 3 | aceita | o botão diz "Repetir exame"; o primeiro toque abre o painel do abortar com a pergunta "Repetir o exame de <nome>?", faixa âmbar de conferência e botão de acento | RS-FLX-19 |
| 4 | aceita | botão "Limites" no rodapé da monitoração, em qualquer estado; abre só a tela de limites | RS-ALM-18 |
| 5 | aceita | "% do predito (sigla)" no resultado; o cabeçalho do exame fica para a próxima mudança de formato | RS-MED-14 |
| 6 | aceita | `sensorsReadingCurrent()` exige quadro sem `fault`; a confirmar com o contrato do MAG4 | RS-MED-13 |
| 7 | aceita | sem medida de agora, a faixa mostra a técnica (enlace, falha do sensor, sinal ruim) com a prioridade mais alta das ativas | RS-ALM-19 |

**Não verificado:** nada disto foi visto no kit (desconectado nesta rodada). A largura do botão "Limites" foi conferida só nas capturas do simulador. A da linha do predito é medida pela bateria; o caso achou o texto inglês e o espanhol invadindo a composição do RQ, e eles foram encurtados só nessa linha ("of pred.", "del pred."). O português ficou como estava.
