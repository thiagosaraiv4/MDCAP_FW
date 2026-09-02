# Gera os GRAVAR-*.bat que vao no pacote de gravacao.
#
# POR QUE EXISTEM: quem grava a placa nem sempre e quem escreve o firmware. Em
# 28/08/2026 o roteiro mandava abrir o Prompt e colar um caminho de 150
# caracteres -- e quem ia gravar nao programa. Com o .bat e duplo clique.
#
# O QUE ELES RESOLVEM SOZINHOS:
#   - acham o STM32_Programmer_CLI.exe, que vem DENTRO do CubeIDE e cujo
#     caminho carrega a versao do plugin no nome (muda a cada instalacao);
#   - com duas versoes instaladas, `sort` garante a mais nova -- sem ele o
#     laco fica com a que o dir listar por ultimo, que e ordem de disco;
#   - imprimem a VERSAO do gravador antes de gravar: CubeIDE antigo traz
#     gravador antigo, que pode nao conhecer o STM32U5G9. Assim a foto da
#     janela ja diz se foi isso;
#   - se nada for achado, ensinam a criar um CAMINHO-DO-GRAVADOR.txt ao lado.
#
# ⚠ AO MEXER, TESTE RODANDO, nao lendo. Os dois defeitos que este arquivo ja
# teve -- um circunflexo a mais em `2^^>nul` e parenteses dentro do bloco
# if/else -- passariam por qualquer revisao de leitura e quebravam o .bat.
#
# Os .bat saem na pasta de entrega (fora do repositorio), ao lado dos .hex.

import io, os

# A pasta chama-se binarios-prontos porque e assim que os oito documentos de
# entrega a chamam. Ate 02/09/2026 o gerador escrevia um nivel acima e a
# pasta citada nao existia em lugar nenhum, inclusive na PRIMEIRA instrucao
# que o cliente le. Os .hex tem de ser copiados para CA junto: os .bat
# procuram o .hex ao lado deles.
D = ('C:/Users/thiag/OneDrive/\u00c1rea de Trabalho/Capnografo/u5-amanha'
     '/binarios-prontos')

# A quarta coluna diz se o binario sobe a porta serial da CN2. O binario de
# DIAGNOSTICO nao sobe -- ele e de proposito o menor firmware possivel --, e
# anunciar uma porta que nao vai existir mandaria a pessoa procurar defeito
# onde nao ha.
ALVOS = [
    ('GRAVAR-1-PRIMEIRO.bat',  '1-COMECE-AQUI-app-completo-sem-gpu',
     'O APARELHO COMPLETO  (grave este primeiro)', True),
    ('GRAVAR-0-DIAGNOSTICO.bat', '0-DIAGNOSTICO-LCD-puro',
     'DIAGNOSTICO DA TELA  (so se o 1 nao acender)', False),
    ('GRAVAR-2-SEM-DADOS.bat', '2-VIDEO-PURO-sem-app-sem-gpu',
     'SEM DADOS, SEM GPU  (so se pedirem)', True),
    ('GRAVAR-3-COM-GPU.bat',   '3-EXPERIMENTO-app-completo-com-gpu',
     'COM A GPU  (so depois que o 1 funcionar)', True),
]

RAIZES = [
    r'C:\ST',
    r'%ProgramFiles%\STMicroelectronics',
    r'%ProgramFiles(x86)%\STMicroelectronics',
    r'%LOCALAPPDATA%\Programs',
    r'%USERPROFILE%\ST',
    r'D:\ST',
    r'E:\ST',
]

BUSCA = ('if not defined PROG for /f "delims=" %%i in '
         '(\'dir /s /b "{raiz}\\STM32_Programmer_CLI.exe" 2^>nul ^| sort\') '
         'do set "PROG=%%i"\n')

MODELO = r"""@echo off
setlocal enabledelayedexpansion
cd /d "%~dp0"
title Gravar - TITULO

echo ================================================================
echo   TITULO
echo ================================================================
echo.
echo   Arquivo: ALVO.hex
echo.
echo   Antes de continuar, confira:
echo     - cabo USB-C no conector STLINK - CN8 -, nao no outro
echo     - chavinha SW1 em "Internal Flash", nao em "Bootloader"
echo.
pause
echo.

echo Procurando o gravador da ST...
set "PROG="

rem Escotilha de saida: se a busca automatica falhar, basta criar aqui do lado
rem um arquivo CAMINHO-DO-GRAVADOR.txt com o caminho completo do .exe dentro.
if exist "CAMINHO-DO-GRAVADOR.txt" (
  set /p PROG=<"CAMINHO-DO-GRAVADOR.txt"
  echo Usando o caminho do arquivo CAMINHO-DO-GRAVADOR.txt
)

rem O `sort` importa: com DUAS versoes do CubeIDE instaladas, sem ele o laco
rem fica com a ultima que o dir listar - ordem de disco, nao de versao. Com
rem sort, fica com a maior, que na pratica e a mais nova.
BUSCAS
if not defined PROG (
  echo.
  echo   NAO ACHEI O GRAVADOR.
  echo.
  echo   Ele vem dentro do STM32CubeIDE, mas nao estava em nenhum
  echo   dos lugares onde procurei.
  echo.
  echo   PARA RESOLVER: procure no Windows por
  echo       STM32_Programmer_CLI.exe
  echo   clique com o botao direito, "Copiar como caminho", e cole
  echo   num arquivo novo chamado
  echo       CAMINHO-DO-GRAVADOR.txt
  echo   aqui nesta mesma pasta. Depois rode este .bat de novo.
  echo.
  pause
  exit /b 1
)
echo Achei: !PROG!

rem A versao aparece de proposito: CubeIDE antigo traz gravador antigo, que
rem pode nao conhecer o STM32U5G9 - o chip e recente. Se der "unknown device",
rem e isso, e a foto da janela ja mostra qual versao rodou.
"!PROG!" --version | findstr /i "version:"
echo.

if not exist "ALVO.hex" (
  echo.
  echo   NAO ACHEI O ARQUIVO ALVO.hex
  echo   Este .bat tem de ficar na MESMA PASTA dos arquivos .hex.
  echo.
  pause
  exit /b 1
)

echo Gravando...
echo.
"!PROG!" -c port=SWD -w "ALVO.hex" -v -rst
set ERRO=%ERRORLEVEL%
echo.
echo ================================================================
if "%ERRO%"=="0" (
  echo   GRAVOU. Agora CONTE ATE DEZ olhando a tela.
  echo.
  echo   A placa pode ficar ate 10 segundos aparentemente morta
  echo   antes de a tela acender. Isso e normal.
  echo.
  echo   Depois, mande UMA FOTO da tela -- acendendo ou nao -- e
  echo   diga se ela esta PRETA MAS ILUMINADA ou APAGADA DE VERDADE.BLOCOUSB
) else (
  echo   NAO GRAVOU. Codigo de erro: %ERRO%
  echo.
  echo   Confira o cabo - tem de ser no CN8, o do STLINK - e a
  echo   chavinha SW1 em "Internal Flash".
  echo   Se continuar, mande uma foto DESTA JANELA inteira: ela
  echo   mostra a versao do gravador, que tambem pode ser a causa.
)
echo ================================================================
echo.
pause
"""

buscas = ''.join(BUSCA.format(raiz=r) for r in RAIZES)

# A mensagem mudou em 31/08. A porta da CN2 DEIXOU de ser promessa -- foi vista
# funcionando em 29/08 no RealTerm --, e a calibracao passou a levar 40 s. Esta
# segunda parte e a que mais importa avisar: sem aviso, quarenta segundos de
# tela parada leem-se como travamento, e a pessoa desliga a placa no meio.
USB = '''
  echo.
  echo   ATENCAO, MUDOU: a CALIBRACAO agora leva 40 SEGUNDOS.
  echo.
  echo   Antes levava 5. Nao travou: e o tempo que o analisador de
  echo   gas de verdade leva para aquecer, e a tela agora espera
  echo   por ele. Conte 40 segundos antes de achar que parou.
  echo.
  echo   A porta serial da CN2 continua: ligue um segundo cabo
  echo   USB-C ali - o de gravar e o CN8 - e aparece uma porta COM.
  echo   Nela saem os comandos: C1 ao calibrar, CB ao iniciar o
  echo   exame, CF ao encerrar. Isso ja foi visto funcionando.
  echo.
  echo   E ela agora tambem MOSTRA o que o analisador responder,
  echo   quando houver um ligado nos pinos 16 e 18 do CN1.'''

os.makedirs(D, exist_ok=True)

for nome, alvo, titulo, temUsb in ALVOS:
    txt = (MODELO.replace('BUSCAS', buscas)
                 .replace('BLOCOUSB', USB if temUsb else '')
                 .replace('TITULO', titulo)
                 .replace('ALVO', alvo))
    io.open(os.path.join(D, nome), 'w', encoding='cp850', newline='\r\n').write(txt)
    print('gerado:', nome)
