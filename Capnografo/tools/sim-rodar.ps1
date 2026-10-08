# Roda a bateria e/ou as capturas do tour no build de depuracao do simulador.
#
#   powershell tools\sim-rodar.ps1 -bateria
#   powershell tools\sim-rodar.ps1 -tiros [-tema claro|contraste]
#   powershell tools\sim-rodar.ps1 -bateria -referencia <navtest.log anterior>
#
# Usa a COPIA QtLvglW.exe e dados isolados (HM_BL_EXAMS numa pasta propria): o
# dono do PC pode estar com o QtLvgl.exe aberto, e o simulador guarda exames,
# ajustes e calibracao na mesma pasta de AppData em que a bateria mexe.
#
# -referencia compara a LISTA DE NOMES dos casos com a de uma rodada anterior.
# O total nao basta: em 24/09/2026 um caso condicional deixou de rodar sem falhar
# e a bateria deu 931 verdes onde deviam ser 932.
#
# Esta no repositorio porque a pasta temporaria da sessao e apagada pelo Windows
# (ver tools/sim-construir.sh).
param([switch]$tiros, [switch]$bateria, [string]$tema = "", [string]$referencia = "", [string]$dados = "")
$ErrorActionPreference = "Continue"
$env:PATH = "C:\Qt\6.11.1\mingw_64\bin;$env:PATH"
$raiz = Split-Path -Parent $PSScriptRoot
$wd = Join-Path $raiz "Simulador\build\Desktop_Qt_6_11_1_MinGW_64_bit_Debug\debug"
$exe = Join-Path $wd "QtLvglW.exe"
if ($dados -eq "") { $dados = Join-Path $env:TEMP "hmbl-bateria-dados" }
if (Test-Path $dados) { Remove-Item -Recurse -Force $dados }
New-Item -ItemType Directory -Force $dados | Out-Null
$env:HM_BL_EXAMS = $dados
$env:HM_BL_THEME = $tema
if ($tiros) {
    $dest = Join-Path $env:TEMP "hmbl-tiros"
    if ($tema -ne "") { $dest = "$dest-$tema" }
    New-Item -ItemType Directory -Force $dest | Out-Null
    # O simulador ACRESCENTA ao heap.csv e ao estado.csv: sem limpar, a rodada
    # de hoje fica misturada com a de ontem, e foto antiga passa por nova.
    Get-ChildItem $dest -File | Where-Object { $_.Extension -in ".png", ".csv", ".jpg" } | Remove-Item -Force
    $env:HM_BL_NAVTEST = ""
    $env:HM_BL_SHOTS = $dest
    $c = (Start-Process $exe -WorkingDirectory $wd -PassThru -Wait).ExitCode
    "tiros ($tema): saida $c, " + (Get-ChildItem "$dest\*.png").Count + " png em $dest"
    $env:HM_BL_SHOTS = ""
}
if ($bateria) {
    $env:HM_BL_SHOTS = ""
    $env:HM_BL_NAVTEST = "1"
    $log = Join-Path $wd "navtest.log"
    $c = (Start-Process $exe -WorkingDirectory $wd -PassThru -Wait).ExitCode
    $ok = (Select-String -Path $log -Pattern "^  ok" -AllMatches).Count
    $fa = (Select-String -Path $log -Pattern "^FALHA" -AllMatches).Count
    "bateria: saida $c, $ok ok / $fa falhas"
    Select-String -Path $log -Pattern "^FALHA" | ForEach-Object { $_.Line }
    if ($referencia -ne "") {
        $nome = { param($f) Select-String -Path $f -Pattern "^(  ok |FALHA)" | ForEach-Object { ($_.Line -replace "^(  ok +|FALHA +)", "") } | Sort-Object }
        $a = & $nome $referencia
        $b = & $nome $log
        $sumiram = @(Compare-Object $a $b | Where-Object SideIndicator -eq "<=")
        $novos = @(Compare-Object $a $b | Where-Object SideIndicator -eq "=>")
        "nomes: " + $sumiram.Count + " sumiram, " + $novos.Count + " novos"
        $sumiram | ForEach-Object { "  SUMIU: " + $_.InputObject }
    }
    $env:HM_BL_NAVTEST = ""
}
$env:HM_BL_THEME = ""
