@echo off
setlocal enabledelayedexpansion
rem ===================================================================
rem  Acha o make do STM32CubeIDE e repassa os argumentos para ele.
rem
rem  POR QUE ISTO EXISTE
rem  -------------------
rem  O .cproject precisa do CAMINHO COMPLETO do make: o PATH que a IDE
rem  oferece ao build nao tem make (tentado em 26/08/2026, a mensagem
rem  foi "Program 'make' not found in PATH"). Mas o caminho completo
rem  traz a VERSAO DO PLUGIN dentro --
rem      ...externaltools.make.win32_2.2.200.202604021615\...
rem  -- e noutra versao do CubeIDE essa pasta nao existe. Foi assim que
rem  o build falhou na maquina do Ricardo em 01/09/2026.
rem
rem  Variavel do Eclipse nao aceita curinga, entao a busca nao cabe no
rem  .cproject. Cabe aqui: este .bat procura, e o .cproject chama ele.
rem
rem  Se algum dia isto atrapalhar, o caminho de volta e uma linha: em
rem  Properties > C/C++ Build > Builder Settings, trocar o Build command
rem  pelo caminho direto do make.exe.
rem ===================================================================

rem ANCORA NA PROPRIA PASTA, e nao no diretorio de quem chamou.
rem Sem isto o make roda onde o chamador estiver e responde "No rule to
rem make target 'all'" -- que parece Makefile quebrado, e e Makefile
rem ERRADO ou nenhum. Pego em 01/09/2026 testando fora da pasta do
rem projeto. A IDE provavelmente ja entra no diretorio certo; depender
rem disso e que nao vale.
cd /d "%~dp0"

set "MAKE_EXE="

rem Escotilha de saida, e vem primeiro: quem tiver instalacao em lugar
rem incomum cria um MAKE.txt aqui do lado com o caminho do make.exe.
if exist "%~dp0MAKE.txt" (
  set /p MAKE_EXE=<"%~dp0MAKE.txt"
)

rem A ordem importa: `sort` faz a versao MAIOR vencer quando ha duas
rem instalacoes. Sem ele fica a ultima que o dir listar, que e ordem de
rem disco e nao de versao.
if not defined MAKE_EXE (
  for %%R in ("C:\ST" "D:\ST" "E:\ST" "%LOCALAPPDATA%\Programs" "%USERPROFILE%\ST" "%ProgramFiles%\STMicroelectronics" "%ProgramFiles(x86)%\STMicroelectronics") do (
    if not defined MAKE_EXE (
      if exist "%%~R" (
        for /f "delims=" %%i in ('dir /s /b "%%~R\make.exe" 2^>nul ^| findstr /i "externaltools.make" ^| sort') do set "MAKE_EXE=%%i"
      )
    )
  )
)

if not defined MAKE_EXE (
  echo.
  echo   NAO ACHEI O make.exe DO STM32CubeIDE.
  echo.
  echo   Procurei em C:\ST, D:\ST, E:\ST, %%LOCALAPPDATA%%\Programs,
  echo   %%USERPROFILE%%\ST e Program Files.
  echo.
  echo   PARA RESOLVER, um dos dois:
  echo     - crie um arquivo MAKE.txt nesta pasta com o caminho
  echo       completo do seu make.exe dentro; ou
  echo     - Properties ^> C/C++ Build ^> Builder Settings e ponha
  echo       o caminho direto no campo "Build command".
  echo.
  echo   O make do CubeIDE fica em
  echo     ^<instalacao^>\plugins\com.st.stm32cube.ide.mcu.externaltools.make.win32_^<versao^>\tools\bin\make.exe
  echo.
  exit /b 1
)

rem A versao aparece de proposito: se der erro estranho depois, a
rem primeira pergunta e "qual make rodou", e a resposta ja esta na tela.
echo [build-cubeide] make: !MAKE_EXE!

rem %* repassa TUDO -- o alvo que a IDE manda (all, clean) e qualquer
rem flag que o usuario tenha posto no campo Build command.
"!MAKE_EXE!" %*
exit /b %ERRORLEVEL%
