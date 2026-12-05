# Abre un snapshot (.sna) en WinAPE, espera unos segundos, guarda una captura SOLO de su ventana (PrintWindow) y cierra WinAPE.
# Uso: powershell -File tools\capture_winape.ps1 -Sna ref\out\profa2_en.sna -Out captura.png -Wait 6
# Basado en OPA_SMS\tools\capture_blastem.ps1. WinAPE es Delphi: MainWindowHandle es una ventana oculta de 0x0,
# así que se busca la ventana visible más grande del proceso.
param([string]$Sna, [string]$Out, [int]$Wait = 6,
      [string]$WinApe = "E:\Amstrad\Emuladores\WinAPE20B2\WinApe.exe")
Add-Type -AssemblyName System.Drawing
Add-Type @"
using System; using System.Runtime.InteropServices;
public class WA {
  public struct RECT { public int L, T, R, B; }
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr hdc, uint f);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] static extern bool IsWindowVisible(IntPtr h);
  delegate bool EP(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] static extern bool EnumWindows(EP f, IntPtr l);
  [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
  public static IntPtr Biggest(uint pid) {
    IntPtr best = IntPtr.Zero; long area = 0;
    EnumWindows((h, l) => { uint id; GetWindowThreadProcessId(h, out id);
      if (id == pid && IsWindowVisible(h)) { RECT r; GetWindowRect(h, out r);
        long a = (long)(r.R - r.L) * (r.B - r.T); if (a > area) { area = a; best = h; } }
      return true; }, IntPtr.Zero);
    return best; }
}
"@
# sin -Sna arranca el CPC sin más (para comprobar que carga el firmware)
if ($Sna) { $Sna = (Resolve-Path $Sna).Path
  $p = Start-Process -FilePath $WinApe -ArgumentList "`"$Sna`"" -WorkingDirectory (Split-Path $WinApe) -PassThru }
else { $p = Start-Process -FilePath $WinApe -WorkingDirectory (Split-Path $WinApe) -PassThru }
$h = [IntPtr]::Zero
for ($i = 0; $i -lt 40 -and $h -eq [IntPtr]::Zero; $i++) { Start-Sleep -Milliseconds 250; $h = [WA]::Biggest([uint32]$p.Id) }
Start-Sleep -Seconds $Wait
$h = [WA]::Biggest([uint32]$p.Id)
$r = New-Object WA+RECT
[WA]::GetWindowRect($h, [ref]$r) | Out-Null
$w = $r.R - $r.L; $ht = $r.B - $r.T
if ($w -le 0 -or $ht -le 0) { "sin ventana: h=$h exited=$($p.HasExited)"; if (-not $p.HasExited) { Stop-Process -Id $p.Id }; exit 1 }
$bmp = New-Object System.Drawing.Bitmap $w, $ht
$g = [System.Drawing.Graphics]::FromImage($bmp)
$dc = $g.GetHdc(); [WA]::PrintWindow($h, $dc, 2) | Out-Null; $g.ReleaseHdc($dc)
$bmp.Save($Out, [System.Drawing.Imaging.ImageFormat]::Png)
$g.Dispose(); $bmp.Dispose()
Stop-Process -Id $p.Id
"saved $w x $ht"
