@echo off
setlocal
rem =======================================================================
rem  Metabolix M1 - simulador de interface
rem  INSTALAR A INICIALIZACAO AUTOMATICA (um clique, uma vez so)
rem
rem  Cria o atalho "Metabolix M1 - simulador" na pasta Inicializar do
rem  USUARIO que esta usando o Windows agora. Dai em diante, cada vez que
rem  esse usuario entrar no Windows, o simulador abre sozinho em tela cheia.
rem
rem  O atalho aponta para o iniciar_quiosque.bat DESTA pasta. Se a pasta for
rem  movida ou apagada depois, rode este arquivo de novo do novo lugar (ou
rem  o desinstalar_inicializacao_automatica.bat).
rem
rem  Nao precisa de administrador. Nao mexe em nada fora da pasta
rem  Inicializar deste usuario.
rem
rem  O atalho e criado pelo PowerShell (WScript.Shell), com os caminhos
rem  passados por variavel de ambiente: assim uma pasta com acento, como
rem  "Area de Trabalho", chega inteira.
rem
rem  /silencioso ... nao para no fim esperando uma tecla (para instalar por
rem                 script).
rem =======================================================================

cd /d "%~dp0"

if exist "%~dp0iniciar_quiosque.bat" goto :tem_bat
echo.
echo  iniciar_quiosque.bat nao esta ao lado deste arquivo.
echo  Extraia a pasta INTEIRA do .zip e rode este arquivo de dentro dela.
echo.
if /I not "%~1"=="/silencioso" pause
exit /b 1

:tem_bat
set "MM1_ALVO=%~dp0iniciar_quiosque.bat"
set "MM1_ICONE=%~dp0MetabolixM1.exe"

"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -Command "$ErrorActionPreference='Stop'; $pasta=[Environment]::GetFolderPath('Startup'); $lnk=Join-Path $pasta 'Metabolix M1 - simulador.lnk'; $s=(New-Object -ComObject WScript.Shell).CreateShortcut($lnk); $s.TargetPath=$env:MM1_ALVO; $s.Arguments='/inicializacao'; $s.WorkingDirectory=(Split-Path -Parent $env:MM1_ALVO); $s.WindowStyle=7; $s.IconLocation=($env:MM1_ICONE+',0'); $s.Description='Abre o simulador Metabolix M1 em tela cheia ao entrar no Windows'; $s.Save(); if(-not (Test-Path -LiteralPath $lnk)){ exit 2 }; Write-Host ''; Write-Host (' Atalho criado em: '+$lnk)"
if errorlevel 1 goto :falhou

echo.
echo  Pronto. O simulador vai abrir sozinho, em tela cheia, toda vez que
echo  este usuario entrar no Windows.
echo.
echo  Para sair da tela cheia sem teclado: segure o dedo 3 segundos sobre a
echo  bateria, no canto superior direito, e solte.
echo  Para desfazer: desinstalar_inicializacao_automatica.bat
echo.
if /I not "%~1"=="/silencioso" pause
exit /b 0

:falhou
echo.
echo  NAO foi possivel criar o atalho na pasta Inicializar.
echo  Alternativa manual: Win+R, digite  shell:startup  e Enter, e coloque
echo  ali um atalho para o iniciar_quiosque.bat desta pasta.
echo.
if /I not "%~1"=="/silencioso" pause
exit /b 1
