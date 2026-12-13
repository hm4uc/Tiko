[CmdletBinding()]
param(
    [ValidateRange(5,600)][int]$Seconds=60,
    [ValidateRange(1,32)][int]$Widgets=1,
    [switch]$ShowSeconds,
    [string]$Executable=''
)
$ErrorActionPreference='Stop'
$projectRoot=Split-Path -Parent $PSScriptRoot
if(-not $Executable){$Executable=Join-Path $projectRoot 'build\x64\Tiko.exe'}
if(Get-Process -Name Tiko -ErrorAction SilentlyContinue){throw 'Close the running Tiko before benchmarking.'}
$configuration=Join-Path $projectRoot ('build\benchmark-'+[Guid]::NewGuid().ToString('N')+'.ini')
$text="[Tiko]`r`nVersion=1`r`nVietnamese=1`r`nWidgets=$Widgets`r`nAlarms=0`r`n"
$faces=@('flip-noir','alpine','minimal','word','nixie','cyber')
for($index=0;$index -lt $Widgets;$index++){
    $text += "[Widget$index]`r`nTheme=$($faces[$index % 6])`r`nWidth=360`r`nHeight=220`r`nX=$([int](60+($index%5)*100))`r`nY=$([int](60+($index%5)*80))`r`nSeconds=$([int][bool]$ShowSeconds)`r`n"
}
$text | Set-Content -LiteralPath $configuration -Encoding Unicode
$process=Start-Process -FilePath $Executable -ArgumentList @('--background','--config',('"'+$configuration+'"')) -PassThru -WindowStyle Hidden
try {
    Start-Sleep -Seconds 2
    $process.Refresh();if($process.HasExited){throw 'Tiko exited during startup.'}
    $baselineCpu=$process.TotalProcessorTime.TotalSeconds
    $watch=[Diagnostics.Stopwatch]::StartNew();$samples=@()
    Write-Host "Sampling $Widgets widget(s), seconds=$([bool]$ShowSeconds), for $Seconds seconds..."
    for($sample=0;$sample -lt $Seconds;$sample++){
        Start-Sleep -Seconds 1;$process.Refresh()
        if($process.HasExited){throw 'Tiko exited during the benchmark.'}
        $samples += [PSCustomObject]@{WorkingSet=$process.WorkingSet64;PrivateBytes=$process.PrivateMemorySize64;Handles=$process.HandleCount}
    }
    $watch.Stop();$process.Refresh()
    $cpuSeconds=$process.TotalProcessorTime.TotalSeconds-$baselineCpu
    $result=[PSCustomObject]@{
        Timestamp=(Get-Date).ToString('o');OS=[Environment]::OSVersion.VersionString;LogicalProcessors=[Environment]::ProcessorCount
        Executable=$Executable;ExecutableBytes=(Get-Item -LiteralPath $Executable).Length;ExecutableSha256=(Get-FileHash -LiteralPath $Executable -Algorithm SHA256).Hash.ToLower();Widgets=$Widgets;ShowSeconds=[bool]$ShowSeconds
        ElapsedSeconds=[Math]::Round($watch.Elapsed.TotalSeconds,3);CpuSeconds=[Math]::Round($cpuSeconds,6)
        CpuPercentOneCore=[Math]::Round(100*$cpuSeconds/$watch.Elapsed.TotalSeconds,4)
        CpuPercentMachine=[Math]::Round(100*$cpuSeconds/$watch.Elapsed.TotalSeconds/[Environment]::ProcessorCount,4)
        AverageWorkingSetMiB=[Math]::Round(($samples | Measure-Object WorkingSet -Average).Average/1MB,3)
        PeakWorkingSetMiB=[Math]::Round(($samples | Measure-Object WorkingSet -Maximum).Maximum/1MB,3)
        AveragePrivateMiB=[Math]::Round(($samples | Measure-Object PrivateBytes -Average).Average/1MB,3)
        HandlesStart=$samples[0].Handles;HandlesEnd=$samples[-1].Handles
    }
    $output=Join-Path $projectRoot ('build\benchmark-'+$Widgets+'-'+[int][bool]$ShowSeconds+'.json')
    $result | ConvertTo-Json | Set-Content -LiteralPath $output -Encoding UTF8
    $result | Format-List
} finally {
    & $Executable --quit
    if(-not $process.WaitForExit(10000)){throw 'Tiko did not exit cleanly after benchmarking.'}
}
