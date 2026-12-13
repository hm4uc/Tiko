[CmdletBinding()]
param([string]$Executable='')
$ErrorActionPreference='Stop'
$projectRoot=Split-Path -Parent $PSScriptRoot
if(-not $Executable){$Executable=Join-Path $projectRoot 'build\x64\Tiko.exe'}
if(Get-Process -Name Tiko -ErrorAction SilentlyContinue){throw 'Close Tiko before recovery verification.'}
Add-Type @'
using System;using System.Runtime.InteropServices;
public static class TikoRecovery {
 [DllImport("user32.dll",EntryPoint="FindWindowW",CharSet=CharSet.Unicode)] static extern IntPtr Find(string c,string t);
 public static IntPtr Controller(){return Find("Tiko.Controller",null);}
 public static IntPtr Warning(){return Find("#32770","Tiko");}
 [DllImport("user32.dll",EntryPoint="SendMessageW")] public static extern IntPtr Send(IntPtr h,uint m,IntPtr w,IntPtr l);
 [DllImport("user32.dll")]public static extern IntPtr GetDlgItem(IntPtr h,int id);
}
'@
$path=Join-Path $projectRoot ('build\invalid config '+[Guid]::NewGuid().ToString('N')+'.ini')
$original="[Tiko]`r`nVersion=999`r`nMarker=preserve-my-future-configuration`r`n"
[IO.File]::WriteAllText($path,$original,[Text.Encoding]::Unicode)
$process=Start-Process -FilePath $Executable -ArgumentList @('--background','--config',('"'+$path+'"')) -PassThru -WindowStyle Hidden
try {
    $dialog=[IntPtr]::Zero
    for($n=0;$n -lt 100;$n++){$dialog=[TikoRecovery]::Warning();if($dialog -ne [IntPtr]::Zero -and ([TikoRecovery]::GetDlgItem($dialog,1) -ne [IntPtr]::Zero -or [TikoRecovery]::GetDlgItem($dialog,2) -ne [IntPtr]::Zero)){break};Start-Sleep -Milliseconds 100}
    if($dialog -eq [IntPtr]::Zero){throw 'Missing invalid-schema warning.'}
    [TikoRecovery]::Send($dialog,0x10,[IntPtr]::Zero,[IntPtr]::Zero) | Out-Null
    $controller=[IntPtr]::Zero
    for($n=0;$n -lt 100;$n++){$controller=[TikoRecovery]::Controller();if($controller -ne [IntPtr]::Zero){break};Start-Sleep -Milliseconds 100}
    if($controller -eq [IntPtr]::Zero){throw 'Controller failed to start after warning.'}
    [TikoRecovery]::Send($controller,0x312,[IntPtr]2,[IntPtr]::Zero) | Out-Null
    [TikoRecovery]::Send($controller,0x7E,[IntPtr]::Zero,[IntPtr]::Zero) | Out-Null
    [TikoRecovery]::Send($controller,0x10,[IntPtr]::Zero,[IntPtr]::Zero) | Out-Null
    if(-not $process.WaitForExit(10000)){throw 'Recovery test did not exit cleanly.'}
    if([IO.File]::ReadAllText($path) -ne $original){throw 'Unsupported configuration was overwritten during recovery.'}
    Write-Host 'PASS: unsupported configuration survives startup, recovery, display change and shutdown.'
} finally {
    $warning=[TikoRecovery]::Warning()
    if($warning -ne [IntPtr]::Zero){[TikoRecovery]::Send($warning,0x10,[IntPtr]::Zero,[IntPtr]::Zero) | Out-Null;Start-Sleep -Milliseconds 300}
    $controller=[TikoRecovery]::Controller()
    if($controller -ne [IntPtr]::Zero){[TikoRecovery]::Send($controller,0x10,[IntPtr]::Zero,[IntPtr]::Zero) | Out-Null}
    if(-not $process.HasExited){$process.WaitForExit(10000) | Out-Null}
}
