[CmdletBinding()]
param([string]$Executable='', [switch]$Capture, [ValidateRange(5,120)][int]$Seconds=5)
$ErrorActionPreference='Stop'
$projectRoot=Split-Path -Parent $PSScriptRoot
if(-not $Executable){$Executable=Join-Path $projectRoot 'build\x64\Tiko.exe'}
Add-Type -ReferencedAssemblies System.Drawing @'
using System;using System.Text;using System.Drawing;using System.Drawing.Imaging;using System.Runtime.InteropServices;
public static class TikoFlipProbe {
 [StructLayout(LayoutKind.Sequential)]public struct Rect{public int Left,Top,Right,Bottom;}
 public delegate bool Callback(IntPtr h,IntPtr p);
 [DllImport("user32.dll")]static extern bool EnumWindows(Callback c,IntPtr p);
 [DllImport("user32.dll",EntryPoint="GetClassNameW",CharSet=CharSet.Unicode)]static extern int GetClassName(IntPtr h,StringBuilder s,int n);
 [DllImport("user32.dll")]static extern uint GetWindowThreadProcessId(IntPtr h,out uint p);
 [DllImport("user32.dll")]static extern bool GetWindowRect(IntPtr h,out Rect r);
 [DllImport("user32.dll")]static extern IntPtr GetDC(IntPtr h);
 [DllImport("user32.dll")]static extern int ReleaseDC(IntPtr h,IntPtr dc);
 [DllImport("gdi32.dll")]static extern bool BitBlt(IntPtr d,int x,int y,int w,int h,IntPtr s,int sx,int sy,uint operation);
 [DllImport("user32.dll")]public static extern IntPtr SetThreadDpiAwarenessContext(IntPtr context);
 [DllImport("user32.dll",EntryPoint="GetPropW",CharSet=CharSet.Unicode)]public static extern IntPtr GetProp(IntPtr h,string name);
 [DllImport("user32.dll",EntryPoint="SystemParametersInfoW")]static extern bool Parameters(uint action,uint p,out bool enabled,uint flags);
 public static bool Motion(){bool enabled;return !Parameters(0x1042,0,out enabled,0)||enabled;}
 public static IntPtr Widget(uint pid){IntPtr result=IntPtr.Zero;EnumWindows((h,p)=>{uint owner;GetWindowThreadProcessId(h,out owner);var s=new StringBuilder(128);GetClassName(h,s,128);if(owner==pid&&s.ToString()=="Tiko.Widget"){result=h;return false;}return true;},IntPtr.Zero);return result;}
 public static string Sample(IntPtr h,string path){
  Rect r;GetWindowRect(h,out r);
  using(var bitmap=new Bitmap(r.Right-r.Left,r.Bottom-r.Top,PixelFormat.Format32bppArgb)){
   using(var g=Graphics.FromImage(bitmap)){var target=g.GetHdc();var source=GetDC(IntPtr.Zero);
    try{if(!BitBlt(target,0,0,bitmap.Width,bitmap.Height,source,r.Left,r.Top,0x40CC0020))throw new Exception("Desktop capture failed");}
    finally{ReleaseDC(IntPtr.Zero,source);g.ReleaseHdc(target);}
   }
   if(!String.IsNullOrEmpty(path))bitmap.Save(path,ImageFormat.Png);
   // Sample the seconds card interior; exclude wallpaper, cursor and date.
   ulong hash=14695981039346656037UL;
   for(int y=(int)(bitmap.Height*.17);y<bitmap.Height*.77;y+=3)
    for(int x=(int)(bitmap.Width*.70);x<bitmap.Width*.94;x+=3)
     hash=unchecked((hash^(uint)bitmap.GetPixel(x,y).ToArgb())*1099511628211UL);
   return hash.ToString("x16");
  }
 }
}
'@
[TikoFlipProbe]::SetThreadDpiAwarenessContext([IntPtr](-4))|Out-Null
$previous=Get-Process -Name Tiko -ErrorAction SilentlyContinue|Select-Object -First 1
$previousPath=if($previous){$previous.Path}else{''}
$previousArguments=@('--background')
if($previous){
 $command=(Get-CimInstance Win32_Process -Filter ('ProcessId='+$previous.Id)).CommandLine
 $match=[regex]::Match($command,'--config\s+(?:"([^"]+)"|(\S+))')
 if($match.Success){$path=if($match.Groups[1].Success){$match.Groups[1].Value}else{$match.Groups[2].Value};$previousArguments+=@('--config',('"'+$path+'"'))}
 elseif($command -match '(?:^|\s)--portable(?:\s|$)'){$previousArguments+='--portable'}
 & $previousPath --quit
 if(-not $previous.WaitForExit(10000)){throw 'Could not pause Tiko'}
}
$testProfile=Join-Path $projectRoot ('build\flip-'+[Guid]::NewGuid().ToString('N')+'.ini')
@'
[Tiko]
Version=1
Widgets=1
Alarms=0
[Widget0]
Theme=flip-noir
Width=540
Height=330
X=60
Y=60
Seconds=1
Topmost=0
'@|Set-Content -LiteralPath $testProfile -Encoding Unicode
$shell=New-Object -ComObject Shell.Application
$revealed=$false
try{
 $process=Start-Process -FilePath $Executable -ArgumentList @('--background','--config',('"'+$testProfile+'"')) -WindowStyle Hidden -PassThru
 Start-Sleep -Milliseconds 500
 $widget=[TikoFlipProbe]::Widget($process.Id)
 if($widget -eq [IntPtr]::Zero){throw 'Flip widget did not start'}
 $shell.MinimizeAll();$revealed=$true;Start-Sleep -Milliseconds 300
 $samples=@();$watch=[Diagnostics.Stopwatch]::StartNew();$captures=0
 while($watch.Elapsed.TotalSeconds -lt $Seconds){
  $time=[DateTime]::Now
  $path=$null
  if($Capture -and $time.Millisecond -ge 20 -and $time.Millisecond -le 460 -and $captures -lt 18){$path=Join-Path $projectRoot ('build\flip-desktop-'+$captures.ToString('00')+'.png');$captures++}
  $hash=[TikoFlipProbe]::Sample($widget,$path)
  $samples += [PSCustomObject]@{Second=[long][Math]::Floor($time.Ticks/10000000);ClockSecond=$time.Second;Millisecond=$time.Millisecond;Hash=$hash;Progress=[TikoFlipProbe]::GetProp($widget,'Tiko.FlipProgress').ToInt64();DisplayedSecond=([TikoFlipProbe]::GetProp($widget,'Tiko.ClockSecond').ToInt64()-1);DrawStatus=[TikoFlipProbe]::GetProp($widget,'Tiko.DrawStatus').ToInt64()}
  Start-Sleep -Milliseconds 18
 }
 $samples|ConvertTo-Json|Set-Content -LiteralPath (Join-Path $projectRoot 'build\flip-live-samples.json') -Encoding UTF8
 $motion=[TikoFlipProbe]::Motion();$checked=0
 foreach($group in ($samples|Group-Object Second)){
  $early=@($group.Group|Where-Object {$_.Millisecond -ge 80 -and $_.Millisecond -le 380})
  $late=@($group.Group|Where-Object {$_.Millisecond -ge 650 -and $_.Millisecond -le 900})
  if($early.Count -lt 5 -or $late.Count -lt 4){continue}
  $moving=@($early.Hash|Sort-Object -Unique).Count;$settled=@($late.Hash|Sort-Object -Unique).Count
  if($motion -and $moving -lt 4){throw "Flip has no moving leaf on the real desktop: $moving unique frames"}
  if($settled -ne 1){throw "Flip did not settle after 420ms: $settled late states"}
  if($late|Where-Object {$_.ClockSecond -ne $_.DisplayedSecond -or $_.DrawStatus -ne 1}){throw 'Displayed second skipped a boundary or Direct2D draw failed'}
  if(-not $motion -and $moving -ne 1){throw 'Windows disabled animation was not respected'}
  Write-Host "PASS: real desktop second $($group.Name): $moving moving states, $settled settled state; Windows motion=$motion."
  $checked++
 }
 if($checked -lt 2){throw 'Not enough complete clock seconds captured'}
}finally{
 if($revealed){$shell.UndoMinimizeALL()}
 if($process){& $Executable --quit;if(-not $process.WaitForExit(10000)){throw 'Test Tiko did not quit'}}
 if($previousPath){Start-Process -FilePath $previousPath -ArgumentList $previousArguments -WindowStyle Hidden}
}
