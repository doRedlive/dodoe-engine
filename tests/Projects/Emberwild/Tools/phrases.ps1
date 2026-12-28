# Lay out Chinese HUD phrases at twice the design size. No font file is distributed.
$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Drawing
$root=Split-Path $PSScriptRoot
$labels=@('0','1','2','3','4','5','6','7','8','9','-')
foreach($name in 'Camp','Game','Hud'){
    $source=Get-Content -Raw -Encoding UTF8 -LiteralPath "$root/Assets/Scripts/Emberwild/$name.lua"
    foreach($match in [regex]::Matches($source,'"([^"\r\n]*[\u4e00-\u9fff][^"\r\n]*)"')){
        $line=$match.Groups[1].Value
        if($line -notin $labels){$labels+=$line}
    }
}
$bitmap=[Drawing.Bitmap]::new(2048,2048)
$g=[Drawing.Graphics]::FromImage($bitmap)
$g.TextRenderingHint=[Drawing.Text.TextRenderingHint]::AntiAliasGridFit
$font=[Drawing.Font]::new('Microsoft YaHei UI',36,[Drawing.FontStyle]::Bold,[Drawing.GraphicsUnit]::Pixel)
$fmt=[Drawing.StringFormat]::GenericTypographic.Clone()
$fmt.Alignment=[Drawing.StringAlignment]::Center
$fmt.LineAlignment=[Drawing.StringAlignment]::Center
$x=0
$y=0
$rects=foreach($label in $labels){
    $w=[int][Math]::Ceiling($g.MeasureString($label,$font,2048,$fmt).Width)+12
    if($x+$w -gt 2048){$x=0;$y+=72}
    if($y -gt 1980 -or $w -gt 2048){throw 'HUD sheet overflow'}
    $box=[Drawing.RectangleF]::new($x,$y,$w,64)
    $g.DrawString($label,$font,[Drawing.Brushes]::AntiqueWhite,$box,$fmt)
    [pscustomobject]@{label=$label;x=$x;y=$y;w=$w}
    $x+=$w+8
}
$bitmap.Save("$root/Assets/Textures/text.png",[Drawing.Imaging.ImageFormat]::Png)
$g.Dispose()
$font.Dispose()
$bitmap.Dispose()
$rects | ConvertTo-Json -Compress | Set-Content -LiteralPath "$PSScriptRoot/text.json" -Encoding utf8NoBOM
