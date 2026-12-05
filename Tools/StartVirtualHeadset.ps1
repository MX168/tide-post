param([switch]$Verify)
$ErrorActionPreference='Stop'
$project=Split-Path $PSScriptRoot -Parent
$game=Join-Path $project 'Windows/TidePost/Binaries/Win64/TidePost-Win64-Shipping.exe'
if(!(Test-Path -LiteralPath $game)){throw 'Windows packaged game is missing.'}
# A process-local runtime keeps the system OpenXR setting available for a physical headset.
$registered=Join-Path $env:LOCALAPPDATA 'MetaXR/MetaXrSimulator'
$meta=if($env:TIDEPOST_SIMULATOR_JSON -and (Test-Path -LiteralPath $env:TIDEPOST_SIMULATOR_JSON)){$env:TIDEPOST_SIMULATOR_JSON}
elseif(Test-Path -LiteralPath $registered){Get-ChildItem -LiteralPath $registered -Filter meta_openxr_simulator.json -Recurse | Sort-Object LastWriteTime -Descending | Select-Object -First 1 -ExpandProperty FullName}
if($meta){
 $env:XR_RUNTIME_JSON=$meta
 $opts=@('-vr','-d3d11','-TideVirtualHMD','-windowed','-ResX=1440','-ResY=810')
 if($Verify){$out=Join-Path $env:LOCALAPPDATA ('TidePost/VirtualXR/Checks/Meta_'+(Get-Date -Format yyyyMMdd_HHmmss));$opts+=@('-TideXRVerify',('-UserDir="'+$out+'"'))}
 $proc=Start-Process -FilePath $game -ArgumentList $opts -PassThru
 $proc.WaitForExit()
 if($Verify){$report=Join-Path $out 'Saved/OpticsChecks/Headset.json';if(!(Test-Path $report) -or !(Get-Content -Raw $report|ConvertFrom-Json).passed){throw 'OpenXR simulator input or stereo test failed.'};Write-Host $report}
 exit $proc.ExitCode
}
$registry=Join-Path $env:LOCALAPPDATA 'openvr/openvrpaths.vrpath'
$runtime=@()
if(Test-Path -LiteralPath $registry){$runtime+=@((Get-Content -LiteralPath $registry -Raw | ConvertFrom-Json).runtime)}
$manifest=(Get-ItemProperty 'HKLM:/SOFTWARE/Khronos/OpenXR/1' -ErrorAction SilentlyContinue).ActiveRuntime
if($manifest){$runtime+=(Split-Path $manifest)}
$vr=$runtime | Where-Object {Test-Path -LiteralPath (Join-Path $_ 'drivers/null/bin/win64/driver_null.dll')} | Select-Object -First 1
if(!$vr){throw 'This virtual mode needs SteamVR and its null driver. The physical headset launcher uses the system OpenXR runtime.'}
$profile=Join-Path $env:LOCALAPPDATA 'TidePost/VirtualXR'
$config=Join-Path $profile 'config'
$logs=Join-Path $profile 'logs'
[IO.Directory]::CreateDirectory($config)|Out-Null
[IO.Directory]::CreateDirectory($logs)|Out-Null
$utf8=[Text.UTF8Encoding]::new($false)
$running=Get-Process vrserver -ErrorAction SilentlyContinue
if($running){throw 'A SteamVR session is active. Close it before starting the isolated virtual headset.'}
$settings=@{steamvr=@{forcedDriver='null';requireHmd=$true;activateMultipleDrivers=$false;enableHomeApp=$false;startMonitorFromAppLaunch=$false;pauseCompositorOnStandby=$false;supersampleManualOverride=$true;supersampleScale=1.0};driver_null=@{enable=$true;serialNumber='TidePost-VirtualHMD';modelNumber='Tide Post virtual HMD';windowX=10;windowY=10;windowWidth=1600;windowHeight=800;renderWidth=864;renderHeight=864;displayFrequency=90};dashboard=@{enableDashboard=$false};jsonid='vrsettings';version=1}
[IO.File]::WriteAllText((Join-Path $config 'steamvr.vrsettings'),($settings|ConvertTo-Json -Depth 6),$utf8)
$env:VR_PATHREG_OVERRIDE=Join-Path $profile 'openvrpaths.vrpath'
$routes=@{config=@($config);log=@($logs);runtime=@($vr);external_drivers=@();jsonid='vrpathreg';version=1}
[IO.File]::WriteAllText($env:VR_PATHREG_OVERRIDE,($routes|ConvertTo-Json -Depth 3),$utf8)
$env:VR_CONFIG_PATH=$config;$env:VR_LOG_PATH=$logs;$env:VR_OVERRIDE=$vr;$env:XR_RUNTIME_JSON=Join-Path $vr 'steamxr_win64.json'
# A virtual HMD has its own two-metre calibration and does not need the room setup application.
$room='{"jsonid":"chaperone_info","version":5,"universes":[{"universeID":"2","time":"2026-01-01T00:00:00Z","play_area":[2,2],"standing":{"translation":[0,0,0],"yaw":0},"seated":{"translation":[0,0,0],"yaw":0},"collision_bounds":[[[-1,0,-1],[-1,2,-1],[1,2,-1],[1,0,-1]],[[1,0,-1],[1,2,-1],[1,2,1],[1,0,1]],[[1,0,1],[1,2,1],[-1,2,1],[-1,0,1]],[[-1,0,1],[-1,2,1],[-1,2,-1],[-1,0,-1]]]}]}'
[IO.File]::WriteAllText((Join-Path $config 'chaperone_info.vrchap'),$room,$utf8)
$ownedServer=Start-Process -FilePath (Join-Path $vr 'bin/win64/vrserver.exe') -WindowStyle Hidden -PassThru
$ready=$false
$sessionServer=$ownedServer
$sessionStarted=$ownedServer.StartTime.AddSeconds(-1)
try{
    for($attempt=0;$attempt -lt 20;$attempt++){
        Start-Sleep -Seconds 1
        if(Get-Process vrserver -ErrorAction SilentlyContinue){
            $deviceText=& (Join-Path $vr 'bin/win64/vrcmd.exe') --info 2>&1 | Out-String
            if($deviceText -match 'TidePost-VirtualHMD'){$ready=$true;$sessionServer=Get-Process vrserver;break}
        }
    }
    if(!$ready){throw 'SteamVR did not enumerate the project virtual HMD.'}
    $argsList=@('-vr','-d3d11','-TideVirtualHMD','-windowed','-ResX=1440','-ResY=810')
    $helper=Join-Path $PSScriptRoot 'OpenXRAdapter.exe'
    $loader=Join-Path $project 'Windows/Engine/Binaries/ThirdParty/OpenXR/win64/openxr_loader.dll'
    if((Test-Path -LiteralPath $helper) -and (Test-Path -LiteralPath $loader)){
        $adapter=& $helper $loader
        if($LASTEXITCODE -eq 0 -and "$adapter" -match '^\d+$'){$argsList+=@('-gpupreference=2',("-graphicsadapter="+$adapter))}
    }
    if($Verify){
        $out=Join-Path $profile ('Checks/'+(Get-Date -Format yyyyMMdd_HHmmss))
        $argsList+=@('-TideXRVerify',('-UserDir="'+$out+'"'))
    }
    $gameProcess=Start-Process -FilePath $game -ArgumentList $argsList -PassThru
    if($Verify){
        $infoPath=Join-Path $out 'runtime-device.txt'
        [IO.Directory]::CreateDirectory($out) | Out-Null
        [IO.File]::WriteAllText($infoPath,($deviceText+[Environment]::NewLine+"OpenXR DXGI adapter: "+$adapter),$utf8)
        for($i=0;$i -lt 12 -and !$gameProcess.HasExited;$i++){
            Start-Sleep -Seconds 2
            $statsText=& (Join-Path $vr 'bin/win64/vrcmd.exe') --stats --background --exitafterone 2>&1 | Out-String
            try{
                $appStats=@($statsText | ConvertFrom-Json | Where-Object { $_.key -like '*openxr.tidepost*' -and $_.frame_submits -gt 0 })
                if($appStats.Count -gt 0){[IO.File]::WriteAllText((Join-Path $out 'compositor.json'),($appStats | ConvertTo-Json -Depth 4),$utf8)}
            }catch{}
        }
    }
    $gameProcess.WaitForExit()
    if($Verify){
        $reportPath=Join-Path $out 'Saved/OpticsChecks/Headset.json'
        if(!(Test-Path -LiteralPath $reportPath) -or !(Get-Content -Raw -LiteralPath $reportPath | ConvertFrom-Json).passed){throw 'The running game did not pass the XR connection and input checks.'}
        Write-Host $reportPath
    }
    $status=$gameProcess.ExitCode
}finally{
    if($sessionServer){
        $sameServer=Get-Process -Id $sessionServer.Id -ErrorAction SilentlyContinue
        if($sameServer -and $sameServer.StartTime -eq $sessionServer.StartTime){
            $owned=Get-Process vrmonitor,vrcompositor,vrserver,vrdashboard,vrwebhelper -ErrorAction SilentlyContinue | Where-Object { $_.StartTime -ge $sessionStarted -and $_.Path -and $_.Path.StartsWith($vr.TrimEnd('\')+'\',[StringComparison]::OrdinalIgnoreCase) }
            $owned | Where-Object ProcessName -eq 'vrmonitor' | ForEach-Object { $null=$_.CloseMainWindow() }
            $null=$sameServer.WaitForExit(1500)
            foreach($proc in $owned){if(!$proc.HasExited){Stop-Process -InputObject $proc -ErrorAction SilentlyContinue}}
        }
    }
}
if($status){exit $status}



