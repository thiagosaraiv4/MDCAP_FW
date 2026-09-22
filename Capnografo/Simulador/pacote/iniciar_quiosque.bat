@echo off
setlocal
rem =======================================================================
rem  Metabolix M1 - simulador de interface
rem  INICIAR EM MODO QUIOSQUE (tela cheia)
rem
rem  - A pasta de trabalho e SEMPRE a pasta deste arquivo (cd /d "%~dp0"):
rem    o simulador acha as DLLs, os plugins do Qt e a pasta
rem    exemplo-pendrive ao lado dele, venha de onde vier a chamada
rem    (atalho da Inicializacao, outro diretorio, linha de comando).
rem  - Nao abre uma SEGUNDA copia se o simulador ja estiver aberto: duas
rem    copias disputariam a mesma pasta de exames.
rem  - O simulador ja abre em tela cheia sozinho. Para sair SEM TECLADO:
rem    segure o dedo 3 segundos sobre a bateria (canto superior direito)
rem    e solte. O mesmo gesto volta para a tela cheia.
rem
rem  Com o argumento /inicializacao (e assim que o atalho da pasta
rem  Inicializar chama), espera alguns segundos antes de abrir, para a area
rem  de trabalho do Windows terminar de montar. E precaucao: nao foi medido
rem  no painel se e necessario.
rem
rem  Este arquivo e so ASCII de proposito: acento em .bat depende da pagina
rem  de codigo do Windows do painel.
rem =======================================================================

cd /d "%~dp0"

if exist "%~dp0MetabolixM1.exe" goto :tem_exe
echo.
echo  MetabolixM1.exe nao foi encontrado ao lado deste arquivo.
echo  Extraia a pasta INTEIRA do .zip e rode este arquivo de dentro dela.
echo.
if /I not "%~1"=="/silencioso" pause
exit /b 1

:tem_exe
"%SystemRoot%\System32\tasklist.exe" /FI "IMAGENAME eq MetabolixM1.exe" /NH 2>nul | "%SystemRoot%\System32\find.exe" /I "MetabolixM1.exe" >nul
if errorlevel 1 goto :nao_aberto
echo  O simulador ja esta aberto.
exit /b 0

:nao_aberto
if /I not "%~1"=="/inicializacao" goto :abrir
rem PING como pausa: funciona tambem sem console (o TIMEOUT recusa).
"%SystemRoot%\System32\PING.EXE" -n 9 127.0.0.1 >nul

:abrir
start "" "%~dp0MetabolixM1.exe"
exit /b 0
