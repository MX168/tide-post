param([Parameter(ValueFromRemainingArguments=$true)][string[]]$GameArgs)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Windows.Forms
Add-Type 'using System.Runtime.InteropServices; public static class TideScreen { [DllImport("user32.dll")] public static extern bool SetProcessDPIAware(); }'
[void][TideScreen]::SetProcessDPIAware()
$area=[Windows.Forms.Screen]::PrimaryScreen.WorkingArea
$height=[int](2*[Math]::Floor([Math]::Min(1440,[Math]::Min($area.Height*.84,$area.Width*.84*9/16))/2))
$width=[int](2*[Math]::Floor($height*16/9/2))
$game=Join-Path (Split-Path $PSScriptRoot -Parent) 'Windows/TidePost.exe'
if(!(Test-Path -LiteralPath $game)){throw 'Extract the whole player ZIP before starting the game.'}
$arguments=@('-nohmd','-d3d11','-windowed',"-ResX=$width","-ResY=$height")+$GameArgs
& $game @arguments
