# Visual regression contact sheet from local, offscreen Unreal motion frames.
param([Parameter(Mandatory)][string]$Study,
      [ValidateSet('Reload','Sprint','Aim','Landing','Crouch','Feed','Recovery')][string]$Clip='Reload',
      [ValidateRange(240,960)][int]$Width=375)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$dir=(Resolve-Path -LiteralPath $Study).Path
$frames = switch ($Clip) {
  'Reload' { 0..23 | ForEach-Object {112+5*$_} }
  'Feed' { 0..23 | ForEach-Object {138+2*$_} }
  'Recovery' { 0..23 | ForEach-Object {175+2*$_} }
  'Sprint' { 0..23 | ForEach-Object {273+4*$_} }
  'Aim' { 0..19 | ForEach-Object {58+3*$_} }
  'Landing' { 0..19 | ForEach-Object {369+4*$_} }
  'Crouch' { 0..11 | ForEach-Object {453+5*$_} }
}
$h = [int]($Width * 9 / 16)
$sheet = [Drawing.Bitmap]::new($Width*4, $h*($frames.Count/4))
$graphics = [Drawing.Graphics]::FromImage($sheet)
$font=[Drawing.Font]::new('Consolas',10)
try {
    $graphics.InterpolationMode=[Drawing.Drawing2D.InterpolationMode]::HighQualityBilinear
    for ($i=0; $i -lt $frames.Count; $i++) {
        $inputName=Join-Path $dir ('Poses\Pose{0:000}.png' -f $frames[$i])
        $img = [Drawing.Image]::FromFile($inputName)
        try {
            $x = ($i%4)*$Width
            $y = [int][Math]::Floor($i/4)*$h
            $graphics.DrawImage($img,$x,$y,$Width,$h)
            $graphics.FillRectangle([Drawing.Brushes]::Black,$x,$y,32,17)
            $graphics.DrawString([string]$frames[$i],$font,[Drawing.Brushes]::White,$x,$y)
        } finally { $img.Dispose() }
    }
    $outputName = Join-Path $dir "$Clip.png"
    $sheet.Save($outputName,[Drawing.Imaging.ImageFormat]::Png)
    Write-Output $outputName
} finally { $font.Dispose();$graphics.Dispose();$sheet.Dispose() }
