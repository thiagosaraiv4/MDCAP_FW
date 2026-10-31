# DOC-SW-15: decisões do RT pedidas pela auditoria de 30/10/2026

**Situação:** aberto, para o RT decidir. Nada aqui foi implementado.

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
