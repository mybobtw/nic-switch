# Render network-tree.svg shapes to res\app.ico (16/32/48/256, PNG-compressed)
Add-Type -AssemblyName System.Drawing
$out = Join-Path $PSScriptRoot '..\res\app.ico'
$blue = [Drawing.Color]::FromArgb(0x2F,0x88,0xFF); $dark = [Drawing.Color]::FromArgb(0x33,0x33,0x33)
function Render($n) {
  $b = New-Object Drawing.Bitmap $n,$n,([Drawing.Imaging.PixelFormat]::Format32bppArgb)
  $g = [Drawing.Graphics]::FromImage($b); $g.SmoothingMode='AntiAlias'; $g.Clear([Drawing.Color]::Transparent)
  $g.ScaleTransform($n/48.0,$n/48.0)
  $pen = New-Object Drawing.Pen $dark,4; $pen.LineJoin='Round'
  $br = New-Object Drawing.SolidBrush $blue
  foreach($r in @(@(4,34,8,8),@(8,6,32,12),@(36,34,8,8),@(20,34,8,8))){ $g.FillRectangle($br,$r[0],$r[1],$r[2],$r[3]) }
  $g.DrawLine($pen,24,34,24,18)
  $g.DrawLines($pen,[Drawing.PointF[]]@([Drawing.PointF]::new(8,34),[Drawing.PointF]::new(8,26),[Drawing.PointF]::new(40,26),[Drawing.PointF]::new(40,34)))
  foreach($r in @(@(4,34,8,8),@(8,6,32,12),@(36,34,8,8),@(20,34,8,8))){ $g.DrawRectangle($pen,$r[0],$r[1],$r[2],$r[3]) }
  $wp = New-Object Drawing.Pen ([Drawing.Color]::White),4; $g.DrawLine($wp,14,12,16,12)
  $ms = New-Object IO.MemoryStream; $b.Save($ms,[Drawing.Imaging.ImageFormat]::Png); $g.Dispose(); $b.Dispose(); ,$ms.ToArray()
}
$sizes = 16,32,48,256; $imgs = $sizes | % { ,(Render $_) }
$fs = [IO.File]::Create($out); $w = New-Object IO.BinaryWriter $fs
$w.Write([uint16]0); $w.Write([uint16]1); $w.Write([uint16]$sizes.Count)
$off = 6 + 16*$sizes.Count
for($i=0;$i -lt $sizes.Count;$i++){ $s=$sizes[$i]; $d=if($s -ge 256){0}else{$s}
  $w.Write([byte]$d);$w.Write([byte]$d);$w.Write([byte]0);$w.Write([byte]0);$w.Write([uint16]1);$w.Write([uint16]32)
  $w.Write([uint32]$imgs[$i].Length);$w.Write([uint32]$off);$off+=$imgs[$i].Length }
foreach($im in $imgs){ $w.Write($im) }
$w.Close(); $fs.Close()
