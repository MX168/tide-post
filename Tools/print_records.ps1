Add-Type -AssemblyName System.Drawing
$base=Split-Path $PSScriptRoot -Parent
$dir=Join-Path $base 'Art/Records'
[IO.Directory]::CreateDirectory($dir) | Out-Null
$stories=Get-Content (Join-Path $base 'Art/Stories.json') -Raw -Encoding utf8 | ConvertFrom-Json
$palette=@('#c7c2a5','#bfccbc','#c6b299','#b6c6c8','#c1b9a7')
for($n=0;$n -lt $stories.Count;$n++){
    $rng=[Random]::new(107+$n);$rec=$stories[$n]
    $bmp=[Drawing.Bitmap]::new(512,320);$g=[Drawing.Graphics]::FromImage($bmp)
    $g.Clear([Drawing.ColorTranslator]::FromHtml($palette[$n%5]))
    $g.SmoothingMode='AntiAlias';$g.TextRenderingHint='AntiAliasGridFit'
    $ink=[Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(208,34,50,49))
    $red=[Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(188,125,65,47))
    $rule=[Drawing.Pen]::new([Drawing.Color]::FromArgb(114,75,85,74),2)
    $header=[Drawing.Font]::new('Consolas',13)
    $title=[Drawing.Font]::new('Microsoft YaHei UI',28,[Drawing.FontStyle]::Bold)
    $copy=[Drawing.Font]::new('Microsoft YaHei UI',14)
    $patina=[Drawing.SolidBrush]::new([Drawing.Color]::FromArgb(4,72,58,38))
    for($k=0;$k -lt 190;$k++){ $x=$rng.Next(-25,510);$y=$rng.Next(-10,320);$g.FillEllipse($patina,$x,$y,$rng.Next(5,70),$rng.Next(2,17)) }
    for($k=0;$k -lt 2600;$k++){ $x=$rng.Next(512);$y=$rng.Next(320);$g.DrawLine($rule,$x,$y,$x+1,$y) }
    $id='{0:D2}' -f ($n+1)
    $g.DrawString('TIDE POST    /    MEMORY RECORD',$header,$ink,24,17)
    $g.DrawString($id,$header,$red,451,17);$g.DrawLine($rule,24,49,488,49)
    $g.DrawString($rec.Title,$title,$ink,23,65)
    $g.DrawString($rec.Record.Substring(0,[Math]::Min(14,$rec.Record.Length)),$copy,$ink,26,152)
    $g.DrawString($rec.Record.Substring([Math]::Min(14,$rec.Record.Length),[Math]::Min(14,[Math]::Max(0,$rec.Record.Length-14))),$copy,$ink,26,185)
    $g.DrawLine($rule,25,244,487,244);$g.DrawString(('ARCHIVE  /  107-{0}' -f $id),$header,$ink,25,265)
    $g.DrawEllipse($rule,416,250,65,55);$g.DrawString('潮',$copy,$red,437,260)
    $bmp.Save((Join-Path $dir "T_Record_$id.png"),[Drawing.Imaging.ImageFormat]::Png)
    $g.Dispose();$bmp.Dispose();$ink.Dispose();$red.Dispose();$rule.Dispose();$header.Dispose();$title.Dispose();$copy.Dispose();$patina.Dispose()
}

