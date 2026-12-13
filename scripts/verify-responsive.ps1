[CmdletBinding()]
param([string]$Executable='', [switch]$Capture)
$ErrorActionPreference='Stop'
$projectRoot=Split-Path -Parent $PSScriptRoot
if(-not $Executable){$Executable=Join-Path $projectRoot 'build\x64\Tiko.exe'}
$previous=Get-Process -Name Tiko -ErrorAction SilentlyContinue | Select-Object -First 1
$previousPath=if($previous){$previous.Path}else{''}
$previousArguments=@('--background')
if($previous){
 $previousCommand=(Get-CimInstance Win32_Process -Filter ('ProcessId='+$previous.Id)).CommandLine
 $configuration=[regex]::Match($previousCommand,'--config\s+(?:"([^"]+)"|(\S+))')
 if($configuration.Success){$configurationPath=if($configuration.Groups[1].Success){$configuration.Groups[1].Value}else{$configuration.Groups[2].Value};$previousArguments+=@('--config',('"'+$configurationPath+'"'))}
 elseif($previousCommand -match '(?:^|\s)--portable(?:\s|$)'){$previousArguments+='--portable'}
}
if($previous){& $previousPath --quit;if(-not $previous.WaitForExit(10000)){throw 'Could not pause Tiko for isolated UI verification'}}
Add-Type @'
using System;using System.Runtime.InteropServices;
public static class TikoResponsive {
 [StructLayout(LayoutKind.Sequential)] public struct Rect{public int Left,Top,Right,Bottom;}
 [DllImport("user32.dll",EntryPoint="FindWindowW",CharSet=CharSet.Unicode)]static extern IntPtr Find(string c,string t);
 public static IntPtr Studio(){return Find("Tiko.Studio",null);}
 public static IntPtr Controller(){return Find("Tiko.Controller",null);}
 [StructLayout(LayoutKind.Sequential)]public struct Point{public int X,Y;}
 public delegate bool Callback(IntPtr h,IntPtr p);
 [DllImport("user32.dll")]static extern bool EnumChildWindows(IntPtr h,Callback c,IntPtr p);
 [DllImport("user32.dll")]public static extern IntPtr GetDlgItem(IntPtr h,int id);
 [DllImport("user32.dll")]static extern bool GetWindowRect(IntPtr h,out Rect r);
 [DllImport("user32.dll")]static extern bool ScreenToClient(IntPtr h,ref Point p);
 [DllImport("user32.dll")]public static extern bool IsWindowVisible(IntPtr h);
 [DllImport("user32.dll")]static extern int GetDlgCtrlID(IntPtr h);
 [DllImport("user32.dll",EntryPoint="SendMessageW",CharSet=CharSet.Unicode)]static extern IntPtr SendText(IntPtr h,uint m,IntPtr w,string text);
 [DllImport("user32.dll",EntryPoint="SendMessageW",CharSet=CharSet.Unicode)]static extern IntPtr ReadText(IntPtr h,uint m,IntPtr w,System.Text.StringBuilder text);
 public static void SetText(IntPtr h,string text){SendText(h,12,IntPtr.Zero,text);}
 public static string Text(IntPtr h){var text=new System.Text.StringBuilder(1024);ReadText(h,13,(IntPtr)1024,text);return text.ToString();}
 public static string Overflow(IntPtr parent){
  Rect client;GetClientRect(parent,out client);string failure=null;
  EnumChildWindows(parent,(h,p)=>{
   if(!IsWindowVisible(h))return true;Rect rect;GetWindowRect(h,out rect);var a=new Point{X=rect.Left,Y=rect.Top};var b=new Point{X=rect.Right,Y=rect.Bottom};
   ScreenToClient(parent,ref a);ScreenToClient(parent,ref b);
   if(a.X<0 || b.X>client.Right+1 || a.Y<0 || b.Y>client.Bottom+1){failure="Native control "+GetDlgCtrlID(h)+" exceeds client bounds";return false;}return true;
  },IntPtr.Zero);return failure;
 }
 [DllImport("user32.dll",EntryPoint="SendMessageW")]public static extern IntPtr Send(IntPtr h,uint m,IntPtr w,IntPtr l);
 [DllImport("user32.dll")]public static extern bool GetClientRect(IntPtr h,out Rect r);
 [DllImport("user32.dll")]public static extern uint GetDpiForWindow(IntPtr h);
 [DllImport("user32.dll")]public static extern bool SetWindowPos(IntPtr h,IntPtr after,int x,int y,int w,int height,uint flags);
 [DllImport("user32.dll")]public static extern IntPtr SetThreadDpiAwarenessContext(IntPtr c);
 [DllImport("user32.dll")]public static extern bool PrintWindow(IntPtr h,IntPtr dc,uint flags);
 [DllImport("user32.dll")]static extern bool ClientToScreen(IntPtr h,ref Point p);
 [DllImport("user32.dll")]static extern IntPtr GetDC(IntPtr h);
 [DllImport("user32.dll")]static extern int ReleaseDC(IntPtr h,IntPtr dc);
 [DllImport("user32.dll")]static extern bool SetForegroundWindow(IntPtr h);
 [DllImport("user32.dll")]static extern IntPtr GetForegroundWindow();
 [DllImport("user32.dll")]static extern bool ShowWindow(IntPtr h,int command);
 [DllImport("user32.dll")]static extern bool GetCursorPos(out Point point);
 [DllImport("user32.dll")]static extern bool SetCursorPos(int x,int y);
 [DllImport("user32.dll")]static extern void mouse_event(uint flags,uint x,uint y,uint data,UIntPtr extra);
 [DllImport("gdi32.dll")]static extern bool BitBlt(IntPtr d,int x,int y,int w,int h,IntPtr s,int sx,int sy,uint operation);
 [DllImport("dwmapi.dll")]static extern int DwmFlush();
 public static bool CaptureClient(IntPtr h,IntPtr target,int width,int height){
  SetForegroundWindow(h);DwmFlush();var p=new Point();ClientToScreen(h,ref p);var source=GetDC(IntPtr.Zero);
  try{return BitBlt(target,0,0,width,height,source,p.X,p.Y,0x40CC0020);}finally{ReleaseDC(IntPtr.Zero,source);}
 }
 public static bool FocusForInteraction(IntPtr h){
  ShowWindow(h,9);SetForegroundWindow(h);
  if(GetForegroundWindow()!=h){
   SetWindowPos(h,(IntPtr)(-1),0,0,0,0,0x13);SetWindowPos(h,(IntPtr)(-2),0,0,0,0,0x13);
   Rect r;GetWindowRect(h,out r);Point old;GetCursorPos(out old);
   try{SetCursorPos((r.Left+r.Right)/2,r.Top+15);mouse_event(2,0,0,0,UIntPtr.Zero);mouse_event(4,0,0,0,UIntPtr.Zero);}
   finally{SetCursorPos(old.X,old.Y);}
  }
  DwmFlush();return GetForegroundWindow()==h;
 }
}
'@
[TikoResponsive]::SetThreadDpiAwarenessContext([IntPtr](-4)) | Out-Null
$profile=Join-Path $projectRoot ('build\responsive-'+[Guid]::NewGuid().ToString('N')+'.ini')
$process=$null;$viewCommandUsed=$false;$shell=New-Object -ComObject Shell.Application
function Click([IntPtr]$handle,[double]$scale,[double]$x,[double]$y){[TikoResponsive]::Send($handle,0x202,[IntPtr]::Zero,[IntPtr](([int]($y*$scale)-shl 16)-bor[int]($x*$scale)))|Out-Null;Start-Sleep -Milliseconds 120}
function CountWidgets{$content=[IO.File]::ReadAllText($profile);$match=[regex]::Match($content,'(?m)^Widgets=(\d+)');if(-not $match.Success){throw 'Missing widget count'};return [int]$match.Groups[1].Value}
function RevealControl([IntPtr]$studio,[int]$id){
 for($step=0;$step -lt 80;$step++){
  $control=[TikoResponsive]::GetDlgItem($studio,$id)
  if($control -ne [IntPtr]::Zero -and [TikoResponsive]::IsWindowVisible($control)){return $control}
  [TikoResponsive]::Send($studio,0x115,[IntPtr]1,[IntPtr]::Zero)|Out-Null;Start-Sleep -Milliseconds 20
 }
 throw "Control $id is not reachable by scrolling"
}
function Dump([IntPtr]$studio,[string]$name){
 if(-not $Capture){return};Add-Type -AssemblyName System.Drawing
 $rect=New-Object TikoResponsive+Rect;[TikoResponsive]::GetClientRect($studio,[ref]$rect)|Out-Null
 $bitmap=New-Object Drawing.Bitmap $rect.Right,$rect.Bottom;$g=[Drawing.Graphics]::FromImage($bitmap);$dc=$g.GetHdc()
 try{if(-not [TikoResponsive]::CaptureClient($studio,$dc,$rect.Right,$rect.Bottom)){throw 'Could not capture actual Studio viewport'}}finally{$g.ReleaseHdc($dc)}
 $bitmap.Save((Join-Path $projectRoot ('build\'+$name+'.png')));$g.Dispose();$bitmap.Dispose()
}
try{
 $process=Start-Process -FilePath $Executable -ArgumentList @('--config',('"'+$profile+'"')) -WindowStyle Hidden -PassThru
 $studio=[IntPtr]::Zero
 for($n=0;$n -lt 100;$n++){$studio=[TikoResponsive]::Studio();if($studio -ne [IntPtr]::Zero){break};Start-Sleep -Milliseconds 100}
 if($studio -eq [IntPtr]::Zero){throw 'Studio did not start'}
 Start-Sleep -Milliseconds 300
 $scale=[TikoResponsive]::GetDpiForWindow($studio)/96.0
 foreach($size in @(@(600,480),@(720,540),@(900,640),@(1280,820))){
  [TikoResponsive]::SetWindowPos($studio,[IntPtr]::Zero,0,0,[int]($size[0]*$scale),[int]($size[1]*$scale),6)|Out-Null
  Start-Sleep -Milliseconds 150
  $r=New-Object TikoResponsive+Rect;[TikoResponsive]::GetClientRect($studio,[ref]$r)|Out-Null
  $width=$r.Right/$scale;$height=$r.Bottom/$scale;$sidebar=if($width -lt 1000){76}else{194}
  Click $studio $scale 36 132
  $before=CountWidgets
  # Compact gallery uses the fixed footer action; wide/tall layouts use inspector.
  if($width -ge 1150 -and $height -ge 700){Click $studio $scale ($width-160) 560}
  else{Click $studio $scale (($sidebar+$width)/2) ($height-49)}
  $after=CountWidgets
  if($after -ne $before+1){throw "Add-to-desktop click is intercepted at $($size[0])x$($size[1]): before=$before after=$after"}
  Write-Host "PASS: Add to desktop works at $($size[0])x$($size[1])."
  Dump $studio ('responsive-'+$size[0]+'x'+$size[1])
  foreach($page in @(1,2,3,4)){
   Click $studio $scale 36 (132+$page*49)
   $overflow=[TikoResponsive]::Overflow($studio);if($overflow){throw "$overflow at $($size[0])x$($size[1]), page $page"}
   if($page -eq 1){
    $edit=RevealControl $studio 103;$draft='responsive-'+$size[0]
    [TikoResponsive]::SetText($edit,$draft)
    $entered=[TikoResponsive]::Text([TikoResponsive]::GetDlgItem($studio,103))
    if($entered -ne $draft){throw "Could not enter editor draft: expected=$draft actual=$entered"}
    [TikoResponsive]::SetWindowPos($studio,[IntPtr]::Zero,0,0,[int](($size[0]+35)*$scale),[int]($size[1]*$scale),6)|Out-Null
    Start-Sleep -Milliseconds 150
    [TikoResponsive]::SetWindowPos($studio,[IntPtr]::Zero,0,0,[int]($size[0]*$scale),[int]($size[1]*$scale),6)|Out-Null
    Start-Sleep -Milliseconds 150
    $retained=[TikoResponsive]::Text([TikoResponsive]::GetDlgItem($studio,103))
    if($retained -ne $draft){throw "Resizing discarded the editor draft: expected=$draft actual=$retained"}
    Click $studio $scale (($sidebar+$width)/2) ($height-49)
    if(-not [IO.File]::ReadAllText($profile).Contains('Label='+$draft)){throw 'Fixed Save button did not save the editor draft'}
    RevealControl $studio 142 | Out-Null
   }
   if($page -eq 2){RevealControl $studio 105|Out-Null;RevealControl $studio 109|Out-Null}
   $overflow=[TikoResponsive]::Overflow($studio);if($overflow){throw "$overflow after scrolling, page $page"}
   Dump $studio ('responsive-'+$size[0]+'-page-'+$page)
   Write-Host "PASS: page $page fits and remains usable at $($size[0])x$($size[1])."
  }
 }
 Click $studio $scale 36 132
 $r=New-Object TikoResponsive+Rect;[TikoResponsive]::GetClientRect($studio,[ref]$r)|Out-Null
 $width=$r.Right/$scale;$height=$r.Bottom/$scale
 if(-not [TikoResponsive]::FocusForInteraction($studio)){throw 'Could not activate Studio for a real View desktop interaction'}
 if($width -ge 1150 -and $height -ge 700){Click $studio $scale ($width-160) 607}
 else{Click $studio $scale ($width-100) ($height-49)}
 $viewCommandUsed=$true
 if([TikoResponsive]::IsWindowVisible($studio)){throw 'View desktop did not reveal the desktop'}
 & (Join-Path $PSScriptRoot 'verify-desktop.ps1') -DesktopAlreadyVisible -Capture:$Capture
 Write-Host 'PASS: View desktop reveals actual rendered widgets over the existing wallpaper.'
 $shell.UndoMinimizeALL();$viewCommandUsed=$false
 [TikoResponsive]::Send([TikoResponsive]::Controller(),0x8002,[IntPtr]::Zero,[IntPtr]::Zero)|Out-Null
 Start-Sleep -Milliseconds 150
 if(-not [TikoResponsive]::FocusForInteraction($studio)){throw 'Could not activate Studio before toggling Show Desktop'}
 & (Join-Path $PSScriptRoot 'verify-desktop.ps1') -WinD -Capture:$Capture
 Write-Host 'PASS: widgets remain visible through the shell Show Desktop command.'
}finally{
 if($viewCommandUsed){$shell.UndoMinimizeALL()}
 $controller=[TikoResponsive]::Controller();if($controller -ne [IntPtr]::Zero){[TikoResponsive]::Send($controller,0x10,[IntPtr]::Zero,[IntPtr]::Zero)|Out-Null}
 if($process){$process.WaitForExit(10000)|Out-Null}
 if($previousPath){Start-Process -FilePath $previousPath -ArgumentList $previousArguments -WindowStyle Hidden}
}
