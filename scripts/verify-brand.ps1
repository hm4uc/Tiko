[CmdletBinding()]
param([string]$Executable='', [switch]$CaptureStudio)
$ErrorActionPreference='Stop'
$projectRoot=Split-Path -Parent $PSScriptRoot
if(-not $Executable){$Executable=Join-Path $projectRoot 'build/x64/Tiko.exe'}
$Executable=(Resolve-Path -LiteralPath $Executable).Path
$iconFile=Join-Path $projectRoot 'resources/tiko.ico'
Add-Type -ReferencedAssemblies System.Drawing @'
using System;using System.Drawing;using System.Drawing.Imaging;using System.IO;using System.Runtime.InteropServices;using System.Security.Cryptography;
public static class TikoBrandProbe {
 [StructLayout(LayoutKind.Sequential)]public struct Rect{public int Left,Top,Right,Bottom;}
 [StructLayout(LayoutKind.Sequential)]public struct Point{public int X,Y;}
 [StructLayout(LayoutKind.Sequential)]struct IconInfo{public bool Icon;public uint X,Y;public IntPtr Mask,Color;}
 [StructLayout(LayoutKind.Sequential)]struct NativeBitmap{public int Type,Width,Height,WidthBytes;public ushort Planes,BitsPixel;public IntPtr Bits;}
 [DllImport("user32.dll",EntryPoint="FindWindowW",CharSet=CharSet.Unicode)]static extern IntPtr FindNative(string cls,string title);
 public static IntPtr Find(string cls){return FindNative(cls,null);}
 [DllImport("user32.dll",EntryPoint="SendMessageW")]public static extern IntPtr Send(IntPtr h,uint m,IntPtr w,IntPtr l);
 [DllImport("user32.dll",EntryPoint="GetClassLongPtrW")]static extern IntPtr ClassIcon(IntPtr h,int n);
 [DllImport("user32.dll")]static extern bool GetIconInfo(IntPtr icon,out IconInfo info);
 [DllImport("gdi32.dll",EntryPoint="GetObjectW")]static extern int GetObject(IntPtr h,int size,out NativeBitmap b);
 [DllImport("gdi32.dll")]static extern bool DeleteObject(IntPtr h);
 [DllImport("user32.dll")]static extern bool DestroyIcon(IntPtr h);
 [DllImport("user32.dll",EntryPoint="LoadImageW",CharSet=CharSet.Unicode)]static extern IntPtr FileIcon(IntPtr instance,string name,uint type,int x,int y,uint flags);
 [DllImport("user32.dll",EntryPoint="LoadImageW")]static extern IntPtr ResourceIcon(IntPtr instance,IntPtr name,uint type,int x,int y,uint flags);
 [DllImport("kernel32.dll",EntryPoint="LoadLibraryExW",CharSet=CharSet.Unicode)]static extern IntPtr Module(string path,IntPtr file,uint flags);
 [DllImport("kernel32.dll")]static extern bool FreeLibrary(IntPtr h);
 [DllImport("shell32.dll",EntryPoint="ExtractIconExW",CharSet=CharSet.Unicode)]static extern uint Extract(string path,int index,out IntPtr large,out IntPtr small,uint count);
 [DllImport("user32.dll")]public static extern uint GetDpiForWindow(IntPtr h);
 [DllImport("user32.dll")]public static extern IntPtr SetThreadDpiAwarenessContext(IntPtr c);
 [DllImport("user32.dll")]static extern bool GetClientRect(IntPtr h,out Rect r);
 [DllImport("user32.dll")]static extern bool ClientToScreen(IntPtr h,ref Point p);
 [DllImport("user32.dll")]static extern IntPtr GetDC(IntPtr h);
 [DllImport("user32.dll")]static extern int ReleaseDC(IntPtr h,IntPtr dc);
 [DllImport("user32.dll")]public static extern bool SetWindowPos(IntPtr h,IntPtr after,int x,int y,int w,int height,uint flags);
 [DllImport("gdi32.dll")]static extern bool BitBlt(IntPtr d,int x,int y,int w,int h,IntPtr s,int sx,int sy,uint operation);
 [DllImport("dwmapi.dll")]static extern int DwmFlush();
 static int Size(IntPtr h){
  IconInfo info;if(h==IntPtr.Zero||!GetIconInfo(h,out info))throw new Exception("Missing icon handle");
  try{NativeBitmap b;GetObject(info.Color,Marshal.SizeOf(typeof(NativeBitmap)),out b);if(b.Width!=b.Height||b.Width<1)throw new Exception("Invalid icon dimensions");return b.Width;}
  finally{DeleteObject(info.Mask);DeleteObject(info.Color);}
 }
 static string Hash(IntPtr h){
  using(var icon=(Icon)Icon.FromHandle(h).Clone())using(var bitmap=icon.ToBitmap()){
   var data=bitmap.LockBits(new Rectangle(0,0,bitmap.Width,bitmap.Height),ImageLockMode.ReadOnly,PixelFormat.Format32bppArgb);
   try{var bytes=new byte[Math.Abs(data.Stride)*bitmap.Height];Marshal.Copy(data.Scan0,bytes,0,bytes.Length);using(var sha=SHA256.Create())return Convert.ToBase64String(sha.ComputeHash(bytes));}
   finally{bitmap.UnlockBits(data);}
  }
 }
 static void Matches(IntPtr actual,string file,int size){
  if(Size(actual)!=size)throw new Exception("Wrong icon size: expected "+size+", actual "+Size(actual));
  var reference=FileIcon(IntPtr.Zero,file,1,size,size,0x10);
  try{if(reference==IntPtr.Zero||Hash(actual)!=Hash(reference))throw new Exception("Icon differs from the canonical ICO at "+size+"px");}finally{if(reference!=IntPtr.Zero)DestroyIcon(reference);}
 }
 public static int CheckResource(string exe,string file){
  int[] sizes={16,20,24,28,32,40,48,64,96,128,192,256};
  using(var reader=new BinaryReader(File.OpenRead(file))){if(reader.ReadUInt16()!=0||reader.ReadUInt16()!=1||reader.ReadUInt16()!=sizes.Length)throw new Exception("ICO directory is incomplete");}
  var module=Module(exe,IntPtr.Zero,0x22);if(module==IntPtr.Zero)throw new Exception("Could not inspect EXE resources");
  try{foreach(int size in sizes){var icon=ResourceIcon(module,(IntPtr)1,1,size,size,0);try{Matches(icon,file,size);}finally{if(icon!=IntPtr.Zero)DestroyIcon(icon);}}}finally{FreeLibrary(module);}
  IntPtr large,small;if(Extract(exe,0,out large,out small,1)<1||large==IntPtr.Zero||small==IntPtr.Zero)throw new Exception("EXE icon extraction failed");
  try{Matches(large,file,Size(large));Matches(small,file,Size(small));}finally{DestroyIcon(large);DestroyIcon(small);}
  return sizes.Length;
 }
 public static void CheckWindow(IntPtr studio,string file){
  uint dpi=GetDpiForWindow(studio);
  Matches(Send(studio,0x7F,IntPtr.Zero,IntPtr.Zero),file,(int)Math.Round(16*dpi/96.0,MidpointRounding.AwayFromZero));
  Matches(Send(studio,0x7F,(IntPtr)1,IntPtr.Zero),file,(int)Math.Round(32*dpi/96.0,MidpointRounding.AwayFromZero));
  var controller=Find("Tiko.Controller");
  var small=ClassIcon(controller,-34);Matches(small,file,Size(small));
  var large=ClassIcon(controller,-14);Matches(large,file,Size(large));
 }
 public static void Capture(IntPtr h,string path){
  SetWindowPos(h,(IntPtr)(-1),0,0,0,0,0x13);
  try{System.Threading.Thread.Sleep(150);DwmFlush();Rect r;GetClientRect(h,out r);var p=new Point();ClientToScreen(h,ref p);
   using(var bitmap=new Bitmap(r.Right,r.Bottom))using(var g=Graphics.FromImage(bitmap)){
    var target=g.GetHdc();var source=GetDC(IntPtr.Zero);
    try{if(!BitBlt(target,0,0,r.Right,r.Bottom,source,p.X,p.Y,0x40CC0020))throw new Exception("Studio capture failed");}finally{ReleaseDC(IntPtr.Zero,source);g.ReleaseHdc(target);}
    bitmap.Save(path,ImageFormat.Png);
   }
  }finally{SetWindowPos(h,(IntPtr)(-2),0,0,0,0,0x13);}
 }
}
'@
[TikoBrandProbe]::SetThreadDpiAwarenessContext([IntPtr](-4))|Out-Null
$count=[TikoBrandProbe]::CheckResource($Executable,$iconFile)
Write-Host "PASS: $count embedded icon sizes and EXE extraction match the canonical ICO."
$previous=Get-Process -Name Tiko -ErrorAction SilentlyContinue|Select-Object -First 1
$previousPath=if($previous){$previous.Path}else{''};$previousArguments=@('--background')
if($previous){
 $command=(Get-CimInstance Win32_Process -Filter ('ProcessId='+$previous.Id)).CommandLine
 $match=[regex]::Match($command,'--config\s+(?:"([^"]+)"|(\S+))')
 if($match.Success){$path=if($match.Groups[1].Success){$match.Groups[1].Value}else{$match.Groups[2].Value};$previousArguments+=@('--config',('"'+$path+'"'))}
 elseif($command -match '(?:^|\s)--portable(?:\s|$)'){$previousArguments+='--portable'}
 & $previousPath --quit
 if(-not $previous.WaitForExit(10000)){throw 'Could not pause Tiko'}
}
$testProfile=Join-Path $projectRoot ('build/brand-'+[Guid]::NewGuid().ToString('N')+'.ini')
@'
[Tiko]
Version=1
Vietnamese=0
Dark=1
Widgets=1
Alarms=0
[Widget0]
Theme=flip-noir
Seconds=1
X=60
Y=60
'@|Set-Content -LiteralPath $testProfile -Encoding Unicode
try{
 $process=Start-Process -FilePath $Executable -ArgumentList @('--config',('"'+$testProfile+'"')) -WindowStyle Hidden -PassThru
 $studio=[IntPtr]::Zero
 for($n=0;$n -lt 100;$n++){$studio=[TikoBrandProbe]::Find('Tiko.Studio');if($studio -ne [IntPtr]::Zero){break};Start-Sleep -Milliseconds 100}
 if($studio -eq [IntPtr]::Zero){throw 'Studio did not start'}
 Start-Sleep -Milliseconds 250
 [TikoBrandProbe]::CheckWindow($studio,$iconFile)
 Write-Host ('PASS: Studio small/large and controller/tray-source icons match at '+[TikoBrandProbe]::GetDpiForWindow($studio)+' DPI.')
 if($CaptureStudio){
  Add-Type -AssemblyName System.Windows.Forms
  $scale=[TikoBrandProbe]::GetDpiForWindow($studio)/96.0
  $work=[Windows.Forms.Screen]::FromHandle($studio).WorkingArea
  $w=[Math]::Min([int](1280*$scale),$work.Width-40)
  $h=[Math]::Min([int](820*$scale),$work.Height-40)
  $x=$work.Left+[int](($work.Width-$w)/2)
  $y=$work.Top+[int](($work.Height-$h)/2)
  [TikoBrandProbe]::SetWindowPos($studio,[IntPtr]::Zero,$x,$y,$w,$h,4)|Out-Null
  Start-Sleep -Milliseconds 300
  [TikoBrandProbe]::Capture($studio,(Join-Path $projectRoot 'docs/assets/studio.png'))
  Write-Host 'Captured Studio with an isolated demo profile.'
 }
}finally{
 if($process){& $Executable --quit;if(-not $process.WaitForExit(10000)){throw 'Test Tiko did not quit'}}
 Remove-Item -LiteralPath $testProfile -Force -ErrorAction SilentlyContinue
 if($previousPath){Start-Process -FilePath $previousPath -ArgumentList $previousArguments -WindowStyle Hidden}
}
