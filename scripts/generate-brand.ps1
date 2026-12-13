[CmdletBinding()]
param()
$ErrorActionPreference='Stop'
$projectRoot=Split-Path -Parent $PSScriptRoot
Add-Type -AssemblyName System.Drawing
$culture=[Globalization.CultureInfo]::InvariantCulture
$source=Join-Path $projectRoot 'resources/brand/tiko.svg'
[xml]$svg=[IO.File]::ReadAllText($source)
$nodes=@($svg.DocumentElement.ChildNodes|Where-Object {$_.NodeType -eq 'Element'})
function Number($node,[string]$name){return [float]::Parse($node.GetAttribute($name),$culture)}
function Color([string]$value){return [Drawing.ColorTranslator]::FromHtml($value)}
function Render([int]$size){
 $large=New-Object Drawing.Bitmap ($size*4),($size*4),([Drawing.Imaging.PixelFormat]::Format32bppArgb)
 $g=[Drawing.Graphics]::FromImage($large)
 try{
  $g.Clear([Drawing.Color]::Transparent);$g.SmoothingMode='AntiAlias';$g.ScaleTransform($size/16.0,$size/16.0)
  foreach($node in $nodes){
   switch($node.LocalName){
    'rect'{
     $x=Number $node x;$y=Number $node y;$w=Number $node width;$h=Number $node height;$r=Number $node rx
     $path=New-Object Drawing.Drawing2D.GraphicsPath
     $path.AddArc($x,$y,$r*2,$r*2,180,90);$path.AddArc($x+$w-$r*2,$y,$r*2,$r*2,270,90)
     $path.AddArc($x+$w-$r*2,$y+$h-$r*2,$r*2,$r*2,0,90);$path.AddArc($x,$y+$h-$r*2,$r*2,$r*2,90,90);$path.CloseFigure()
     $brush=New-Object Drawing.SolidBrush (Color $node.fill)
     try{$g.FillPath($brush,$path)}finally{$brush.Dispose();$path.Dispose()}
    }
    'circle'{
     $r=Number $node r;$x=(Number $node cx)-$r;$y=(Number $node cy)-$r
     $pen=New-Object Drawing.Pen (Color $node.stroke),(Number $node 'stroke-width')
     try{$g.DrawEllipse($pen,$x,$y,$r*2,$r*2)}finally{$pen.Dispose()}
    }
    'polyline'{
     $points=@($node.points.Split(' ')|ForEach-Object {$xy=$_.Split(',');New-Object Drawing.PointF ([float]::Parse($xy[0],$culture)),([float]::Parse($xy[1],$culture))})
     $pen=New-Object Drawing.Pen (Color $node.stroke),(Number $node 'stroke-width')
     $pen.StartCap='Round';$pen.EndCap='Round';$pen.LineJoin='Round'
     try{$g.DrawLines($pen,[Drawing.PointF[]]$points)}finally{$pen.Dispose()}
    }
    default{throw ('Unsupported brand SVG element: '+$node.LocalName)}
   }
  }
 }finally{$g.Dispose()}
 $result=New-Object Drawing.Bitmap $size,$size,([Drawing.Imaging.PixelFormat]::Format32bppArgb)
 $g=[Drawing.Graphics]::FromImage($result)
 try{$g.CompositingMode='SourceCopy';$g.InterpolationMode='HighQualityBicubic';$g.PixelOffsetMode='HighQuality';$g.DrawImage($large,0,0,$size,$size)}finally{$g.Dispose();$large.Dispose()}
 return $result
}
$sizes=@(16,20,24,28,32,40,48,64,96,128,192,256)
$images=@()
foreach($size in $sizes){
 $bitmap=Render $size
 $stream=New-Object IO.MemoryStream;$writer=New-Object IO.BinaryWriter $stream
 try{
  if($size -ge 64){$bitmap.Save($stream,[Drawing.Imaging.ImageFormat]::Png)}
  else{
   # Small entries use BGRA DIB plus an AND mask; 64px+ use PNG (Windows 10+).
   $maskStride=[int]([Math]::Floor(($size+31)/32)*4)
   $writer.Write([uint32]40);$writer.Write([int]$size);$writer.Write([int]($size*2));$writer.Write([uint16]1);$writer.Write([uint16]32)
   $writer.Write([uint32]0);$writer.Write([uint32]($size*$size*4+$maskStride*$size))
   1..4|ForEach-Object {$writer.Write([uint32]0)}
   for($y=$size-1;$y -ge 0;$y--){for($x=0;$x -lt $size;$x++){$pixel=$bitmap.GetPixel($x,$y);$writer.Write([byte]$pixel.B);$writer.Write([byte]$pixel.G);$writer.Write([byte]$pixel.R);$writer.Write([byte]$pixel.A)}}
   for($y=$size-1;$y -ge 0;$y--){
    $mask=New-Object byte[] $maskStride
    for($x=0;$x -lt $size;$x++){if($bitmap.GetPixel($x,$y).A -eq 0){$mask[[int][Math]::Floor($x/8)]=$mask[[int][Math]::Floor($x/8)] -bor (128 -shr ($x%8))}}
    $writer.Write($mask)
   }
  }
  $writer.Flush();$images+=,[byte[]]$stream.ToArray()
 }finally{$writer.Dispose();$stream.Dispose();$bitmap.Dispose()}
}
$ico=New-Object IO.MemoryStream;$writer=New-Object IO.BinaryWriter $ico
try{
 $writer.Write([uint16]0);$writer.Write([uint16]1);$writer.Write([uint16]$sizes.Count)
 $offset=6+16*$sizes.Count
 for($i=0;$i -lt $sizes.Count;$i++){
  $dimension=if($sizes[$i] -eq 256){0}else{$sizes[$i]}
  $writer.Write([byte]$dimension);$writer.Write([byte]$dimension);$writer.Write([uint16]0);$writer.Write([uint16]1);$writer.Write([uint16]32)
  $writer.Write([uint32]$images[$i].Length);$writer.Write([uint32]$offset);$offset+=$images[$i].Length
 }
 foreach($bytes in $images){$writer.Write([byte[]]$bytes)}
 $writer.Flush();[IO.File]::WriteAllBytes((Join-Path $projectRoot 'resources/tiko.ico'),$ico.ToArray())
}finally{$writer.Dispose();$ico.Dispose()}
New-Item -ItemType Directory -Path (Join-Path $projectRoot 'docs/assets') -Force|Out-Null
$logo=Render 512
try{$logo.Save((Join-Path $projectRoot 'docs/assets/tiko.png'),[Drawing.Imaging.ImageFormat]::Png)}finally{$logo.Dispose()}
# Generate the Studio vector mark from the same SVG, without an SVG runtime.
$code=New-Object 'Collections.Generic.List[string]'
$code.Add('// Generated from resources/brand/tiko.svg by scripts/generate-brand.ps1. Do not edit.')
$code.Add('#pragma once');$code.Add('#include "drawing.h"');$code.Add('namespace tiko {');$code.Add('inline void drawBrand(Canvas &canvas, Rect rect) {')
$code.Add('    D2D1_MATRIX_3X2_F original; canvas.target->GetTransform(&original);')
$code.Add('    canvas.target->SetTransform(D2D1::Matrix3x2F::Scale(rect.w / 64, rect.h / 64) * D2D1::Matrix3x2F::Translation(rect.x, rect.y) * original);')
foreach($node in $nodes){
 switch($node.LocalName){
  'rect'{$code.Add(('    canvas.fill({'+$node.x+', '+$node.y+', '+$node.width+', '+$node.height+'}, 0x'+$node.fill.TrimStart('#')+', '+$node.rx+');'))}
  'circle'{$code.Add(('    canvas.circle('+$node.cx+', '+$node.cy+', '+$node.r+', 0x'+$node.stroke.TrimStart('#')+', false, '+$node.'stroke-width'+'f);'))}
  'polyline'{
   $points=$node.points.Split(' ')
   for($i=1;$i -lt $points.Length;$i++){$a=$points[$i-1].Replace(',',', ');$b=$points[$i].Replace(',',', ');$code.Add(('    canvas.line('+$a+', '+$b+', 0x'+$node.stroke.TrimStart('#')+', '+$node.'stroke-width'+'f);'))}
   foreach($point in $points){$code.Add(('    canvas.circle('+$point.Replace(',',', ')+', '+((Number $node 'stroke-width')/2).ToString($culture)+'f, 0x'+$node.stroke.TrimStart('#')+');'))}
  }
 }
}
$code.Add('    canvas.target->SetTransform(original);');$code.Add('}');$code.Add('} // namespace tiko')
[IO.File]::WriteAllText((Join-Path $projectRoot 'src/presentation/brand.h'),($code -join "`n")+"`n",(New-Object Text.UTF8Encoding($false)))
Write-Host ('Generated SVG-based Studio mark, logo PNG and '+$sizes.Count+' icon sizes: '+($sizes -join ', '))
