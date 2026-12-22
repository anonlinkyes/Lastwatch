# Generate one 6x6 detail sheet per species from an offscreen -WatchGaitFilm run.
# Frame suffixes are 60 Hz tick numbers for both 30 and 60 Hz captures.
# With -AllGaits, pass -StartTick and optionally -Rate 60 to study 36
# consecutive frames, for example -StartTick 84 to inspect injury onset.
param([Parameter(Mandatory)][string]$Study,
      [ValidateRange(150,480)][int]$Width=255,
      [ValidateRange(-1,384)][int]$StartTick=-1,
      [ValidateSet(30,60)][int]$Rate=30)
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$dir=(Resolve-Path -LiteralPath $Study).Path
$frames=Join-Path $dir 'Gaits'
if (!(Test-Path -LiteralPath $frames -PathType Container)) { $frames=$dir }
$ticks=18,24,30,36,42,48,54,60,66,72,78,84,88,92,100,120,152,184,208,220,232,244,256,276,282,292,300,306,310,322,330,336,344,356,372,400
$names='Runner','Drowned','Warden'
$rows='Profile I','Profile II','Injury','Approach','Strike','Fall'
$label='GAIT STUDY'
$suffix=''
if ($StartTick -ge 0) {
    $step=[int](60/$Rate)
    if ($StartTick%$step -ne 0 -or $StartTick+35*$step -ge 420) {
        throw "Select a start frame divisible by $step that leaves 36 frames in the seven-second clip."
    }
    $ticks=0..35 | ForEach-Object { $StartTick+$step*$_ }
    $rows=0..5 | ForEach-Object { 'Frame '+[int]($ticks[6*$_]/$step) }
    $label="CONTINUOUS   /   $Rate HZ"
    $suffix="-$StartTick-$Rate"
}
$header=46
$margin=95
$font=[Drawing.Font]::new('Consolas',10)
$title=[Drawing.Font]::new('Consolas',15,[Drawing.FontStyle]::Bold)
$amber=[Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(242,194,114))
$paper=[Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(226,231,225))
$ink=[Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(17,28,34))
try {
    for ($k=0; $k -lt 3; $k++) {
        $sheet=[Drawing.Bitmap]::new($Width*6+$margin,$Width*6+$header)
        $g=[Drawing.Graphics]::FromImage($sheet)
        try {
            $g.InterpolationMode=[Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
            $g.Clear($ink.Color)
            $g.DrawString(('LASTWATCH   /   '+$names[$k].ToUpperInvariant()+'   /   '+$label),$title,$amber,12,11)
            for ($i=0; $i -lt $ticks.Count; $i++) {
                $name=Join-Path $frames ('Gait{0}-{1:000}.png' -f $k,$ticks[$i])
                $image=[Drawing.Image]::FromFile($name)
                try {
                    $row=[int][Math]::Floor($i/6)
                    $x=$margin+($i%6)*$Width
                    $y=$header+$row*$Width
                    if ($i%6 -eq 0) { $g.DrawString($rows[$row],$font,$amber,8,$y+12) }
                    $size=[Math]::Min($image.Width,$image.Height)
                    $source=[Drawing.Rectangle]::new([int](($image.Width-$size)/2),[int](($image.Height-$size)/2),$size,$size)
                    $cell=[Drawing.Rectangle]::new($x,$y,($Width-2),($Width-2))
                    $g.DrawImage($image,$cell,$source,[Drawing.GraphicsUnit]::Pixel)
                    $g.FillRectangle($ink,$x,$y,56,19)
                    $g.DrawString(('{0:0.00}s' -f ($ticks[$i]/60.0)),$font,$paper,$x+2,$y)
                } finally { $image.Dispose() }
            }
            $outputName=Join-Path $dir ('Gait-'+$names[$k]+$suffix+'.png')
            $sheet.Save($outputName,[Drawing.Imaging.ImageFormat]::Png)
            Write-Output $outputName
        } finally { $g.Dispose(); $sheet.Dispose() }
    }
} finally {
    $ink.Dispose()
    $paper.Dispose()
    $amber.Dispose()
    $font.Dispose()
    $title.Dispose()
}
