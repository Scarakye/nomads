<#
Offline pixel maths for the material tests (material-test-1). Windows PowerShell 5.1 + .NET System.Drawing
(built in: no new dependency). The Editor only takes the shots; this measures them without stalling it.

  powershell -NoProfile -File mt_images.ps1 -Dir <folder>            # stats.json: files from pairs.json, else every PNG
  powershell -NoProfile -File mt_images.ps1 -Dir <run_dir> -Sheets   # + contact/<group>.png from sheets.json

stats.json = { files: { name: [mean luma 0..255, coloured fraction] }, pairs: { "file|baseline": [% pixels diff > Tol, max diff] } }
Written by mt_plan.py prep; read by mt_plan.py merge / calib.
#>
param([Parameter(Mandatory = $true)][string]$Dir, [switch]$Sheets, [int]$Step = 4, [int]$Tol = 4, [int]$Thumb = 320)
$ErrorActionPreference = 'Stop'
Add-Type -ReferencedAssemblies System.Drawing -TypeDefinition @'
using System;
using System.Drawing;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;
public static class MtImg {
    static byte[] Load(string path, out int w, out int h, out int stride) {
        using (var bmp = new Bitmap(path)) {
            w = bmp.Width; h = bmp.Height;
            var d = bmp.LockBits(new Rectangle(0, 0, w, h), ImageLockMode.ReadOnly, PixelFormat.Format24bppRgb);
            stride = d.Stride;
            var buf = new byte[stride * h];
            Marshal.Copy(d.Scan0, buf, 0, buf.Length);
            bmp.UnlockBits(d);
            return buf;   // BGR byte order
        }
    }
    // [mean Rec.709 luma of the 8-bit values, share of sampled pixels whose channel spread > 20]
    public static double[] Stats(string path, int step) {
        int w, h, s; var b = Load(path, out w, out h, out s);
        double sum = 0; long n = 0, col = 0;
        for (int y = 0; y < h; y += step) for (int x = 0; x < w; x += step) {
            int i = y * s + x * 3; int B = b[i], G = b[i + 1], R = b[i + 2];
            sum += 0.2126 * R + 0.7152 * G + 0.0722 * B; n++;
            if (Math.Max(R, Math.Max(G, B)) - Math.Min(R, Math.Min(G, B)) > 20) col++;
        }
        return new double[] { sum / n, (double)col / n };
    }
    // [% of ALL pixels whose largest channel difference exceeds tol, largest difference]; [-1, -1] if sizes differ
    public static double[] Changed(string a, string b, int tol) {
        int w1, h1, s1, w2, h2, s2;
        var A = Load(a, out w1, out h1, out s1); var B = Load(b, out w2, out h2, out s2);
        if (w1 != w2 || h1 != h2) return new double[] { -1, -1 };
        long n = 0, hit = 0; int maxd = 0;
        for (int y = 0; y < h1; y++) for (int x = 0; x < w1; x++) {
            int i = y * s1 + x * 3;
            int d = Math.Max(Math.Abs(A[i] - B[i]), Math.Max(Math.Abs(A[i + 1] - B[i + 1]), Math.Abs(A[i + 2] - B[i + 2])));
            n++; if (d > tol) hit++; if (d > maxd) maxd = d;
        }
        return new double[] { 100.0 * hit / n, maxd };
    }
}
'@

$pairsFile = Join-Path $Dir 'pairs.json'
if (Test-Path $pairsFile) {
    $p = Get-Content $pairsFile -Raw | ConvertFrom-Json
    $files = @($p.files); $pairs = @($p.pairs)
} else {
    $files = @(Get-ChildItem $Dir -Filter *.png | ForEach-Object { $_.Name }); $pairs = @()
}
$stats = [ordered]@{}
foreach ($f in $files) {
    $v = [MtImg]::Stats((Join-Path $Dir $f), $Step)
    $stats[$f] = @([math]::Round($v[0], 2), [math]::Round($v[1], 4))
}
$changed = [ordered]@{}
foreach ($pr in $pairs) {
    $v = [MtImg]::Changed((Join-Path $Dir $pr[0]), (Join-Path $Dir $pr[1]), $Tol)
    $changed["$($pr[0])|$($pr[1])"] = @([math]::Round($v[0], 2), [int]$v[1])
}
[ordered]@{ files = $stats; pairs = $changed } | ConvertTo-Json -Depth 4 | Out-File (Join-Path $Dir 'stats.json') -Encoding utf8
"stats: $($files.Count) files, $($pairs.Count) pairs"

if ($Sheets) {
    $sheetDef = Get-Content (Join-Path $Dir 'sheets.json') -Raw | ConvertFrom-Json
    $outDir = Join-Path $Dir 'contact'
    New-Item -ItemType Directory -Force $outDir | Out-Null
    $font = New-Object System.Drawing.Font('Segoe UI', 10)
    $white = [System.Drawing.Brushes]::White
    foreach ($g in $sheetDef.PSObject.Properties) {
        $cols = @($g.Value.cols); $rows = @($g.Value.rows)
        $first = $null
        foreach ($row in $rows) { foreach ($cell in @($row)[1..(@($row).Count - 1)]) { if ($cell -and -not $first) { $first = $cell } } }
        $im0 = [System.Drawing.Image]::FromFile((Join-Path $Dir $first))
        $th = [int]($Thumb * $im0.Height / $im0.Width); $im0.Dispose()
        $label = 120; $head = 22
        $bmp = New-Object System.Drawing.Bitmap ($label + $cols.Count * ($Thumb + 4)), ($head + $rows.Count * ($th + 4))
        $gr = [System.Drawing.Graphics]::FromImage($bmp)
        $gr.Clear([System.Drawing.Color]::FromArgb(24, 24, 24))
        $gr.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
        for ($c = 0; $c -lt $cols.Count; $c++) { $gr.DrawString($cols[$c], $font, $white, $label + $c * ($Thumb + 4) + 2, 3) }
        for ($r = 0; $r -lt $rows.Count; $r++) {
            $row = @($rows[$r]); $y = $head + $r * ($th + 4)
            $gr.DrawString($row[0], $font, $white, 4, $y + 4)
            for ($c = 1; $c -lt $row.Count; $c++) {
                if (-not $row[$c]) { continue }
                $im = [System.Drawing.Image]::FromFile((Join-Path $Dir $row[$c]))
                $gr.DrawImage($im, $label + ($c - 1) * ($Thumb + 4), $y, $Thumb, $th)
                $im.Dispose()
            }
        }
        $gr.Dispose()
        $bmp.Save((Join-Path $outDir ($g.Name + '.png')), [System.Drawing.Imaging.ImageFormat]::Png)
        $bmp.Dispose()
    }
    "sheets: $(@($sheetDef.PSObject.Properties).Count) in $outDir"
}
