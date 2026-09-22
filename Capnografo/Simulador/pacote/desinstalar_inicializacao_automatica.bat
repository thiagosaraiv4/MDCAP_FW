@echo off
setlocal
rem =======================================================================
rem  Metabolix M1 - simulador de interface
rem  DESINSTALAR A INICIALIZACAO AUTOMATICA
rem
rem  Apaga o atalho "Metabolix M1 - simulador" da pasta Inicializar do
rem  usuario corrente. O simulador continua na pasta e abre normalmente com
rem  dois cliques; so deixa de abrir sozinho ao ligar.
rem
rem  Nao fecha o simulador se ele estiver aberto, e nao apaga exame nenhum.
rem
rem  /silencioso ... nao para no fim esperando uma tecla.
rem =======================================================================

"%SystemRoot%\System32\WindowsPowerShell\v1.0\powershell.exe" -NoProfile -ExecutionPolicy Bypass -Command "$ErrorActionPreference='Stop'; $lnk=Join-Path ([Environment]::GetFolderPath('Startup')) 'Metabolix M1 - simulador.lnk'; if(Test-Path -LiteralPath $lnk){ Remove-Item -LiteralPath $lnk -Force; if(Test-Path -LiteralPath $lnk){ exit 2 }; Write-Host ''; Write-Host (' Atalho removido: '+$lnk) } else { Write-Host ''; Write-Host ' Nao havia atalho de inicializacao do simulador. Nada a fazer.' }"
if errorlevel 1 goto :falhou

echo.
echo  O simulador nao abre mais sozinho ao entrar no Windows.
echo.
if /I not "%~1"=="/silencioso" pause
exit /b 0

:falhou
echo.
echo  NAO foi possivel apagar o atalho. Apague manualmente: Win+R, digite
echo  shell:startup  e Enter, e apague "Metabolix M1 - simulador".
echo.
if /I not "%~1"=="/silencioso" pause
exit /b 1
