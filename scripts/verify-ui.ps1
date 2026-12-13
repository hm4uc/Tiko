[CmdletBinding()]
param([string]$Executable='', [switch]$Screenshots)
$ErrorActionPreference='Stop'
$projectRoot=Split-Path -Parent $PSScriptRoot
if (-not $Executable) {$Executable=Join-Path $projectRoot 'build\x64\Tiko.exe'}
if (Get-Process -Name Tiko -ErrorAction SilentlyContinue) {throw 'Close the running Tiko instance before UI verification.'}
Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class TikoUi {
 [StructLayout(LayoutKind.Sequential)] public struct Rect { public int Left,Top,Right,Bottom; }
 [DllImport("user32.dll",EntryPoint="FindWindowW",CharSet=CharSet.Unicode)] private static extern IntPtr FindNativeWindow(string cls,string title);
 public static IntPtr FindWindow(string cls) { return FindNativeWindow(cls,null); }
 [DllImport("user32.dll")] public static extern IntPtr GetDlgItem(IntPtr h,int id);
 [DllImport("user32.dll",EntryPoint="SendMessageW")] public static extern IntPtr Send(IntPtr h,uint msg,IntPtr w,IntPtr l);
 [DllImport("user32.dll",EntryPoint="SendMessageW",CharSet=CharSet.Unicode)] private static extern IntPtr SendText(IntPtr h,uint message,IntPtr w,string value);
 public static bool SetText(IntPtr h,string value) { return SendText(h,0x000C,IntPtr.Zero,value)!=IntPtr.Zero; }
 [DllImport("user32.dll")] public static extern uint GetDpiForWindow(IntPtr h);
 [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
 [DllImport("user32.dll")] public static extern bool GetClientRect(IntPtr h,out Rect r);
 [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h,out Rect r);
 [DllImport("user32.dll")] public static extern bool SetWindowPos(IntPtr h,IntPtr after,int x,int y,int w,int height,uint flags);
 [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
 [DllImport("user32.dll")] public static extern IntPtr SetThreadDpiAwarenessContext(IntPtr value);
 [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h,IntPtr dc,uint flags);
 [DllImport("user32.dll")] public static extern int GetGuiResources(IntPtr process,uint flag);
}
'@
[TikoUi]::SetThreadDpiAwarenessContext([IntPtr](-4)) | Out-Null
$config=Join-Path $projectRoot ('build\ui-test-'+[Guid]::NewGuid().ToString('N')+'.ini')
$process=Start-Process -FilePath $Executable -ArgumentList @('--config',('"'+$config+'"')) -WindowStyle Hidden -PassThru
$count=0
function Check([bool]$condition,[string]$message) {if(-not $condition){throw $message};$script:count++;Write-Host "PASS: $message"}
function Send([IntPtr]$handle,[uint32]$message,[int64]$w=0,[int64]$l=0) {[TikoUi]::Send($handle,$message,[IntPtr]$w,[IntPtr]$l) | Out-Null}
function Click([float]$x,[float]$y) {Send $script:studio 0x202 0 (([int]($y*$script:dpi) -shl 16) -bor [int]($x*$script:dpi));Start-Sleep -Milliseconds 100}
function Combo([int]$id,[int]$index) {Send ([TikoUi]::GetDlgItem($script:studio,$id)) 0x14E $index;Send $script:studio 0x111 (($id) -bor (1 -shl 16))}
function Capture([string]$name) {
 if(-not $Screenshots){return}
 Add-Type -AssemblyName System.Drawing
 $r=New-Object TikoUi+Rect;[TikoUi]::GetClientRect($script:studio,[ref]$r) | Out-Null
 $bitmap=New-Object System.Drawing.Bitmap $r.Right,$r.Bottom
 $g=[System.Drawing.Graphics]::FromImage($bitmap);$dc=$g.GetHdc()
 [TikoUi]::PrintWindow($script:studio,$dc,3) | Out-Null
 $g.ReleaseHdc($dc);$bitmap.Save((Join-Path $projectRoot ('build\'+$name+'.png')));$g.Dispose();$bitmap.Dispose()
}
try {
 $script:studio=[IntPtr]::Zero
 for($attempt=0;$attempt -lt 100;$attempt++) {
  $script:studio=[TikoUi]::FindWindow('Tiko.Studio')
  if($script:studio -ne [IntPtr]::Zero -and [TikoUi]::IsWindowVisible($script:studio)){break}
  if($process.HasExited){throw "Tiko exited during startup: $($process.ExitCode)"}
  Start-Sleep -Milliseconds 100
 }
 Check ($script:studio -ne [IntPtr]::Zero) 'Studio starts'
 $script:dpi=[TikoUi]::GetDpiForWindow($script:studio)/96.0
 Start-Sleep -Milliseconds 400
 Capture 'qa-library'
 Check ((Get-Content -LiteralPath $config -Raw -Encoding Unicode) -match 'Widgets=1') 'First launch creates one widget'
 Click 85 182
 Check ([TikoUi]::GetDlgItem($script:studio,101) -ne [IntPtr]::Zero) 'Widget editor opens'
 [TikoUi]::SetText([TikoUi]::GetDlgItem($script:studio,103),([string][char]0x110+'ong ho Viet Nam')) | Out-Null
 [TikoUi]::SetText([TikoUi]::GetDlgItem($script:studio,120),'220') | Out-Null
 # Ctrl+S uses the same action as the visible Save button.
 $saveResult=[TikoUi]::Send($script:studio,0x8005,[IntPtr]::Zero,[IntPtr]::Zero)
 Check ($saveResult -eq [IntPtr]1) 'Editor accepts valid settings'
 # The action is also reachable by clicking the actual save button in this viewport.
 $client=New-Object TikoUi+Rect;[TikoUi]::GetClientRect($script:studio,[ref]$client) | Out-Null
 $logicalWidth=$client.Right/$script:dpi;$sidebar=if($logicalWidth -lt 1000){76}else{194}
 $left=$sidebar+30;$content=$logicalWidth-$left-30;$preview=[Math]::Min(380,[Math]::Max(230,$content*.43));$right=$left+$preview+25
 # Scroll the save action into view on smaller displays.
 Send $script:studio 0x115 3
 Start-Sleep -Milliseconds 100
 # WM_APP+5 is the keyboard/automation save command, implemented by Studio.
 Send $script:studio 0x8005
 Capture 'qa-widget'
 Check ((Get-Content -LiteralPath $config -Raw -Encoding Unicode).Contains('Label='+[char]0x110+'ong ho Viet Nam')) 'Unicode widget label saves'
 Send ([TikoUi]::GetDlgItem($script:studio,115)) 0xF1 1
 Send $script:studio 0x8005
 Check ((Get-Content -LiteralPath $config -Raw -Encoding Unicode) -match 'ClickThrough=1') 'Click-through setting applies'
 Send ([TikoUi]::FindWindow('Tiko.Controller')) 0x312 2
 Check (-not ((Get-Content -LiteralPath $config -Raw -Encoding Unicode) -match 'ClickThrough=1')) 'Recovery disables click-through'
 Capture 'qa-widget'
 # Recover from scroll, then add and start a dedicated Pomodoro widget.
 Click 85 232
 Send ([TikoUi]::GetDlgItem($script:studio,150)) 0xF5
 Check ((Get-Content -LiteralPath $config -Raw -Encoding Unicode) -match 'Widgets=2') 'Multiple widgets are created'
 Combo 105 2
 Send $script:studio 0x8006
 Check ((Get-Content -LiteralPath $config -Raw -Encoding Unicode) -match 'Running=1') 'Pomodoro starts'
 Send $script:studio 0x8006
 Check (-not ((Get-Content -LiteralPath $config -Raw -Encoding Unicode) -match 'Running=1')) 'Pomodoro pauses'
 Combo 105 3
 Send $script:studio 0x8005
 Check (-not ((Get-Content -LiteralPath $config -Raw -Encoding Unicode) -match 'Mode=3')) 'Timer converts back to desktop clock'
 Capture 'qa-focus'
 Click 85 282
 Check ([TikoUi]::GetDlgItem($script:studio,200) -ne [IntPtr]::Zero) 'Alarm form opens'
 [TikoUi]::SetText([TikoUi]::GetDlgItem($script:studio,200),'23:59') | Out-Null
 Send $script:studio 0x8007
 Check ((Get-Content -LiteralPath $config -Raw -Encoding Unicode) -match 'Alarms=1') 'Alarm persists'
 Click ($left+65) 380
 [TikoUi]::SetText([TikoUi]::GetDlgItem($script:studio,200),'22:58') | Out-Null
 Send $script:studio 0x8007
 Check (((Get-Content -LiteralPath $config -Raw -Encoding Unicode) -match 'Alarms=1') -and ((Get-Content -LiteralPath $config -Raw -Encoding Unicode) -match 'Hour=22')) 'Existing alarm can be edited'
 Send ([TikoUi]::FindWindow('Tiko.Controller')) 0x800A 1
 Check ((Get-Content -LiteralPath $config -Raw -Encoding Unicode) -match 'Widgets=3') 'Widget duplication creates an independent instance'
 Send ([TikoUi]::FindWindow('Tiko.Controller')) 0x800B 4
 Check ((Get-Content -LiteralPath $config -Raw -Encoding Unicode) -match 'Widgets=2') 'Widget removal preserves other instances'
 Capture 'qa-alarms'
 Click 85 331
 Combo 300 0
 Check ((Get-Content -LiteralPath $config -Raw -Encoding Unicode) -match 'Vietnamese=1') 'Vietnamese language switch persists'
 Capture 'qa-settings-vi'
 Send ([TikoUi]::GetDlgItem($script:studio,301)) 0xF5
 Check ((Get-Content -LiteralPath $config -Raw -Encoding Unicode) -match 'Dark=0') 'Light appearance persists'
 Capture 'qa-settings-light'
 # Exercise responsive layout and native control recreation at minimum width.
 [TikoUi]::SetWindowPos($script:studio,[IntPtr]::Zero,0,0,[int](760*$script:dpi),[int](580*$script:dpi),6) | Out-Null
 Click 38 134
 Check ($process.Responding) 'Studio responds after narrow resize'
 Capture 'qa-responsive'
 # Close hides Studio, while controller and widgets continue running.
 Send $script:studio 0x10
 Check (-not [TikoUi]::IsWindowVisible($script:studio) -and -not $process.HasExited) 'Closing Studio keeps tray app alive'
 Send ([TikoUi]::FindWindow('Tiko.Controller')) 0x312 2
 Check ([TikoUi]::IsWindowVisible($script:studio)) 'Recovery shortcut reopens Studio'
 Write-Host "UI verification passed: $count checks."
} finally {
 $controller=[TikoUi]::FindWindow('Tiko.Controller')
 if($controller -ne [IntPtr]::Zero) {Send $controller 0x10}
 if(-not $process.WaitForExit(10000)) {throw 'Tiko did not exit cleanly after UI verification.'}
}
