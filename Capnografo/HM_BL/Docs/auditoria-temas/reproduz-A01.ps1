# Reproduz o achado A-01 pelo caminho de PRODUCAO e fotografa a tela.
#
# Uso:  powershell -File reproduz-A01.ps1 <caminho do QtLvgl.exe> <pasta de saida>
#
# Para cada tema gravado (claro e o controle ardosia): forja o settings.bin numa
# pasta propria, abre o simulador em modo NORMAL com HM_BL_EXAMS apontando para
# ela, espera o arranque, aperta F7 (tela de configuracoes no tour) e tira uma
# foto da tela inteira. A janela abre em tela cheia por uns 10 s.
#
# Esperado no e3f2190 (o defeito):   botoes em contraste 1,00:1 no "claro"
# Esperado com o patch-A01.diff:     botoes acima de 13:1, barra de status clara
# O controle "ardosia" nao pode mudar em nenhum dos dois casos.
param([Parameter(Mandatory)] [string] $Exe, [Parameter(Mandatory)] [string] $Saida)

Add-Type -AssemblyName System.Windows.Forms, System.Drawing
$aqui = Split-Path -Parent $MyInvocation.MyCommand.Path
New-Item -ItemType Directory -Force $Saida | Out-Null
$env:PATH = "C:\Qt\6.11.1\mingw_64\bin;C:\Qt\Tools\mingw1310_64\bin;$env:PATH"

# Qualquer uma destas DESLIGA a persistencia, e ai nao ha o que reproduzir.
foreach ($v in "HM_BL_NAVTEST","HM_BL_SHOTS","HM_BL_LANG","HM_BL_THEME") {
    Remove-Item "Env:\$v" -ErrorAction SilentlyContinue
}

function Foto($arq) {
    $b = [System.Windows.Forms.Screen]::PrimaryScreen.Bounds
    $bmp = New-Object System.Drawing.Bitmap $b.Width, $b.Height
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.CopyFromScreen($b.Location, [System.Drawing.Point]::Empty, $b.Size)
    $bmp.Save($arq, [System.Drawing.Imaging.ImageFormat]::Png)
    $g.Dispose(); $bmp.Dispose()
}

# TRAZER A JANELA PARA A FRENTE, E CONFERIR QUE VEIO.
#
# O AppActivate sozinho nao vence a trava de foco do Windows: em 11/09/2026
# este script fotografou o FIREFOX quatro vezes achando que era o simulador, e
# o F7 que ele manda abriu a "Navegacao com cursor do teclado" do navegador.
# Sem a conferencia, o resultado e uma foto da janela errada -- e o teclado vai
# para o programa de outra pessoa.
Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class Frente {
    [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll")] public static extern void keybd_event(byte k, byte s, uint f, UIntPtr e);
}
'@

function TrazParaFrente($proc) {
    $proc.WaitForInputIdle(5000) | Out-Null
    for ($i = 0; $i -lt 20 -and $proc.MainWindowHandle -eq 0; $i++) { Start-Sleep -Milliseconds 250; $proc.Refresh() }
    [Frente]::keybd_event(0x12, 0, 0, [UIntPtr]::Zero)          # Alt: libera a trava de foco
    [Frente]::SetForegroundWindow($proc.MainWindowHandle) | Out-Null
    [Frente]::keybd_event(0x12, 0, 2, [UIntPtr]::Zero)
    Start-Sleep -Milliseconds 600
    $pid2 = 0; [void][Frente]::GetWindowThreadProcessId([Frente]::GetForegroundWindow(), [ref]$pid2)
    return $pid2 -eq $proc.Id
}

foreach ($par in @(@("claro", 1), @("ardosia", 0))) {
    $nome, $id = $par
    $pasta = Join-Path $Saida "persist-$nome"
    python (Join-Path $aqui "forja-settings.py") $pasta $id
    $env:HM_BL_EXAMS = $pasta
    $p = Start-Process -FilePath $Exe -WorkingDirectory (Split-Path $Exe) -PassThru
    try {
        Start-Sleep -Seconds 8
        if (-not (TrazParaFrente $p)) {
            Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
            throw "ABORTADO: o simulador nao esta na frente. Sem isto o F7 iria para outro programa e a foto seria da janela errada."
        }
        [System.Windows.Forms.SendKeys]::SendWait("{F7}"); Start-Sleep -Milliseconds 1800
        Foto (Join-Path $Saida "config-$nome.png")
        "$nome : $(Join-Path $Saida "config-$nome.png")"
    } finally {
        Stop-Process -Id $p.Id -Force -ErrorAction SilentlyContinue
    }
}
Remove-Item Env:\HM_BL_EXAMS
