param([Parameter(ValueFromRemainingArguments=$true)][string[]]$GameArgs)
$ErrorActionPreference='Stop'
$root=Split-Path $PSScriptRoot -Parent
$exe=Join-Path $root 'Windows/TidePost.exe'
$loader=Join-Path $root 'Windows/Engine/Binaries/ThirdParty/OpenXR/win64/openxr_loader.dll'
$index=& (Join-Path $PSScriptRoot 'OpenXRAdapter.exe') $loader
$opts=@('-vr','-d3d11','-windowed')
if($LASTEXITCODE -eq 0 -and "$index" -match '^\d+$'){$opts+=@('-gpupreference=2',("-graphicsadapter="+$index))}
& $exe @opts @GameArgs
