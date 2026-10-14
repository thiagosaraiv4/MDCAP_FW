# Rascunho: cobrança do formato de dados do MAG4

Para o Thiago revisar e enviar (WhatsApp ou e-mail) a quem responde pelo MAG4.
Escrito em 14/10/2026. Vai junto o `ESPEC_INTERFACE_MAG4.md`, atualizado no mesmo
dia (seção "ATUALIZAÇÃO DE 14/10/2026" no topo). Depois de enviado, anotar a data
no `ESTADO_DO_PROJETO.md`, grupo 1 da lista do que falta.

---

Olá, ______. Tudo bem?

Sobre o MAG4: o formato dos quadros de dados, que tinha ficado para 01/09, ainda
não chegou, e é ele que trava a integração do lado da tela. Hoje o firmware já
manda os três comandos (`0xC1`, `0xCB`, `0xCF`) e recebe os bytes do MAG, mas não
consegue interpretá-los. Por isso tudo o que a tela mostra ainda é dado de
demonstração.

Para destravar, o mínimo são duas respostas:

1. O MAG4 entrega VO2 e VCO2 **já calculados**, ou **sinal cru** (fluxo e frações)
   para a tela calcular?
2. O **formato do quadro de dados**: campos, ordem, tamanho, unidades, e como o
   quadro começa e termina.

Se der para responder junto, ajuda muito:

3. De quanto em quanto tempo o MAG publica, e se manda sozinho ou só quando
   pedimos.
4. O quadro tem contador sequencial e CRC ou checksum?
5. Os volumes vêm em STPD, ATPS ou BTPS?
6. Por quanto tempo uma calibração vale?
7. Com a máscara fora (lendo ar), o MAG manda zero, negativo, ou não manda nada?
   E, se ele não puder cumprir um comando, responde o quê?

Mando em anexo o documento com todas as perguntas. Resposta parcial, ou "ainda
não sei", já ajuda: com as duas primeiras, a tradução do quadro é trabalho de
dias.

Obrigado!
