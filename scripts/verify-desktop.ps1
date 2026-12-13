[CmdletBinding()]
param([switch]$Capture,[switch]$AllowFailure,[switch]$DesktopAlreadyVisible,[switch]$WinD)
$ErrorActionPreference='Stop'
$projectRoot=Split-Path -Parent $PSScriptRoot
$process=Get-Process -Name Tiko -ErrorAction Stop | Select-Object -First 1
Add-Type @'
using System;
using System.Text;
using System.Collections.Generic;
using System.Runtime.InteropServices;
public static class TikoDesktopProbe {
 public delegate bool Callback(IntPtr h,IntPtr p);
 [StructLayout(LayoutKind.Sequential)]public struct Rect {public int Left,Top,Right,Bottom;}
 public class Window {public IntPtr Handle;public string ParentClass;public IntPtr Parent;public Rect Bounds;public bool Visible;public long Style,ExStyle,PresentationStatus;public int Cloaked;}
 [DllImport("user32.dll")]static extern bool EnumWindows(Callback c,IntPtr p);
 [DllImport("user32.dll")]static extern bool EnumChildWindows(IntPtr h,Callback c,IntPtr p);
 [DllImport("user32.dll")]static extern uint GetWindowThreadProcessId(IntPtr h,out uint p);
 [DllImport("user32.dll",EntryPoint="GetClassNameW",CharSet=CharSet.Unicode)]static extern int GetClassName(IntPtr h,StringBuilder s,int n);
 [DllImport("user32.dll")]public static extern IntPtr GetParent(IntPtr h);
 [DllImport("user32.dll")]public static extern bool IsWindowVisible(IntPtr h);
 [DllImport("user32.dll")]public static extern bool GetWindowRect(IntPtr h,out Rect r);
 [DllImport("user32.dll",EntryPoint="GetWindowLongPtrW")]static extern IntPtr GetStyle(IntPtr h,int index);
 [DllImport("user32.dll",EntryPoint="GetPropW",CharSet=CharSet.Unicode)]static extern IntPtr GetProp(IntPtr h,string key);
 [DllImport("user32.dll")]public static extern bool ShowWindow(IntPtr h,int command);
 [DllImport("user32.dll")]public static extern IntPtr SetThreadDpiAwarenessContext(IntPtr context);
 [DllImport("dwmapi.dll")]static extern int DwmGetWindowAttribute(IntPtr h,int a,out int value,int size);
 [DllImport("dwmapi.dll")]public static extern int DwmFlush();
 [DllImport("user32.dll")]static extern IntPtr GetDC(IntPtr h);
 [DllImport("user32.dll")]static extern int ReleaseDC(IntPtr h,IntPtr dc);
 [DllImport("gdi32.dll",SetLastError=true)]static extern bool BitBlt(IntPtr target,int x,int y,int width,int height,IntPtr source,int sx,int sy,uint operation);
 public static bool Capture(IntPtr target,int x,int y,int width,int height){var source=GetDC(IntPtr.Zero);try{return BitBlt(target,0,0,width,height,source,x,y,0x40CC0020);}finally{ReleaseDC(IntPtr.Zero,source);}}
 public static string Class(IntPtr h){var s=new StringBuilder(256);GetClassName(h,s,256);return s.ToString();}
 public static Window[] Widgets(uint pid){
  var found=new Dictionary<IntPtr,Window>();
  Callback add=(h,p)=>{uint owner;GetWindowThreadProcessId(h,out owner);
   if(owner==pid && Class(h)=="Tiko.Widget" && !found.ContainsKey(h)){
    Rect r;GetWindowRect(h,out r);var parent=GetParent(h);int cloaked=0;DwmGetWindowAttribute(h,14,out cloaked,4);
    found[h]=new Window{Handle=h,Parent=parent,ParentClass=Class(parent),Bounds=r,Visible=IsWindowVisible(h),Style=GetStyle(h,-16).ToInt64(),ExStyle=GetStyle(h,-20).ToInt64(),Cloaked=cloaked,PresentationStatus=GetProp(h,"Tiko.PresentationStatus").ToInt64()};
   }return true;};
  EnumWindows((h,p)=>{add(h,p);EnumChildWindows(h,add,IntPtr.Zero);return true;},IntPtr.Zero);
  var result=new Window[found.Count];found.Values.CopyTo(result,0);return result;
 }
}
'@
[TikoDesktopProbe]::SetThreadDpiAwarenessContext([IntPtr](-4)) | Out-Null
Add-Type -AssemblyName System.Drawing
Add-Type -AssemblyName System.Windows.Forms
$desktop=[Windows.Forms.SystemInformation]::VirtualScreen
$widgets=@([TikoDesktopProbe]::Widgets([uint32]$process.Id))
if(-not $widgets.Count){throw 'No Tiko widget HWND exists.'}
$shell=New-Object -ComObject Shell.Application
$baseline=$null;$results=@();$desktopShown=$false
function Snapshot {
 $bitmap=New-Object Drawing.Bitmap $desktop.Width,$desktop.Height
 $g=[Drawing.Graphics]::FromImage($bitmap)
 $dc=$g.GetHdc()
 try{if(-not [TikoDesktopProbe]::Capture($dc,$desktop.Left,$desktop.Top,$desktop.Width,$desktop.Height)){throw 'Desktop capture failed'}}finally{$g.ReleaseHdc($dc);$g.Dispose()}
 return $bitmap
}
try {
 foreach($widget in $widgets){[TikoDesktopProbe]::ShowWindow($widget.Handle,0)|Out-Null}
 if(-not $DesktopAlreadyVisible){if($WinD){$shell.ToggleDesktop()}else{$shell.MinimizeAll()};$desktopShown=$true}
 Start-Sleep -Milliseconds 350
 [TikoDesktopProbe]::DwmFlush() | Out-Null
 $baseline=Snapshot
 if($Capture){$baseline.Save((Join-Path $projectRoot 'build\desktop-without-widgets.png'))}
 foreach($widget in $widgets){
  [TikoDesktopProbe]::ShowWindow($widget.Handle,4)|Out-Null
  [TikoDesktopProbe]::DwmFlush() | Out-Null;Start-Sleep -Milliseconds 100
  $picture=Snapshot
  try{
   $r=$widget.Bounds;$changed=0;$samples=0
   $left=[Math]::Max($r.Left+12,$desktop.Left);$right=[Math]::Min($r.Right-12,$desktop.Right)
   $top=[Math]::Max($r.Top+12,$desktop.Top);$bottom=[Math]::Min($r.Bottom-12,$desktop.Bottom)
   for($y=$top;$y -lt $bottom;$y+=7){for($x=$left;$x -lt $right;$x+=7){
    $a=$baseline.GetPixel($x-$desktop.Left,$y-$desktop.Top);$b=$picture.GetPixel($x-$desktop.Left,$y-$desktop.Top)
    if(([Math]::Abs($a.R-$b.R)+[Math]::Abs($a.G-$b.G)+[Math]::Abs($a.B-$b.B)) -gt 40){$changed++};$samples++
   }}
   $isChild=($widget.Style -band 0x40000000) -ne 0
   $pass=$widget.Visible -and $widget.Cloaked -eq 0 -and -not $isChild -and $widget.PresentationStatus -eq 1 -and $samples -gt 0 -and $changed -ge 30
   $results += [PSCustomObject]@{Handle=$widget.Handle.ToInt64();Parent=$widget.ParentClass;X=$r.Left;Y=$r.Top;Width=$r.Right-$r.Left;Height=$r.Bottom-$r.Top;Visible=$widget.Visible;Cloaked=$widget.Cloaked;ChildWindow=$isChild;PresentationStatus=$widget.PresentationStatus;ComparedPixels=$samples;ChangedPixels=$changed;Pass=$pass}
   if($Capture){
    $picture.Save((Join-Path $projectRoot ('build\desktop-widget-'+$widget.Handle.ToInt64()+'.png')))
    if($r.Left -ge $desktop.Left -and $r.Top -ge $desktop.Top -and $r.Right -le $desktop.Right -and $r.Bottom -le $desktop.Bottom){
     $region=New-Object Drawing.Rectangle ($r.Left-$desktop.Left),($r.Top-$desktop.Top),($r.Right-$r.Left),($r.Bottom-$r.Top)
     $crop=$picture.Clone($region,$picture.PixelFormat)
     try{$crop.Save((Join-Path $projectRoot ('build\desktop-crop-'+$widget.Handle.ToInt64()+'.png')))}finally{$crop.Dispose()}
    }
   }
  }finally{$picture.Dispose();[TikoDesktopProbe]::ShowWindow($widget.Handle,0)|Out-Null}
 }
 if($Capture){
  foreach($widget in $widgets){if($widget.Visible){[TikoDesktopProbe]::ShowWindow($widget.Handle,4)|Out-Null}}
  [TikoDesktopProbe]::DwmFlush()|Out-Null;Start-Sleep -Milliseconds 100
  $composite=Snapshot
  try{$composite.Save((Join-Path $projectRoot 'build\desktop-verified.png'))}finally{$composite.Dispose()}
 }
} finally {
 if($baseline){$baseline.Dispose()}
 foreach($widget in $widgets){[TikoDesktopProbe]::ShowWindow($widget.Handle,($(if($widget.Visible){4}else{0})))|Out-Null}
 if($desktopShown){if($WinD){$shell.ToggleDesktop()}else{$shell.UndoMinimizeALL()}}
}
$results | Format-Table Handle,Parent,X,Y,ChangedPixels,PresentationStatus,Pass -AutoSize
$results | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $projectRoot 'build\desktop-visibility.json') -Encoding UTF8
if(@($results | Where-Object {-not $_.Pass}).Count -and -not $AllowFailure){throw 'Desktop visibility failed: widget windows do not contribute visible pixels over the actual wallpaper.'}
