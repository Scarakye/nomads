# Converts every PNG of a folder to 24-bit BMP in <folder>/bmp, so the analysis needs numpy only (Blender's Python has it; no extra installs).
param([string]$Dir)
Add-Type -AssemblyName System.Drawing
New-Item -ItemType Directory -Force "$Dir/bmp" | Out-Null
Get-ChildItem "$Dir/*.png" | ForEach-Object {
  $i = [Drawing.Bitmap]::FromFile($_.FullName); $o = New-Object Drawing.Bitmap $i.Width, $i.Height, ([Drawing.Imaging.PixelFormat]::Format24bppRgb)
  $g = [Drawing.Graphics]::FromImage($o); $g.DrawImage($i, 0, 0, $i.Width, $i.Height); $g.Dispose(); $i.Dispose()
  $o.Save("$Dir/bmp/$($_.BaseName).bmp", [Drawing.Imaging.ImageFormat]::Bmp); $o.Dispose() }
