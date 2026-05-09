# Builds tile-game-standalone.html by inlining graphics/*.bmp as base64 data URLs into tile-game.html
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$src = Join-Path $root "tile-game.html"
$out = Join-Path $root "tile-game-standalone.html"
if (-not (Test-Path $src)) { throw "Missing tile-game.html" }

$html = [System.IO.File]::ReadAllText($src)
$gfx = Join-Path $root "graphics"
if (-not (Test-Path $gfx)) { throw "Missing graphics folder with BMP files" }

$map = @{}
Get-ChildItem (Join-Path $gfx "*.bmp") | ForEach-Object {
    $b64 = [Convert]::ToBase64String([System.IO.File]::ReadAllBytes($_.FullName))
    $map[$_.BaseName.ToLowerInvariant()] = "data:image/bmp;base64,$b64"
}

$markerStart = "/*__EMBEDDED_ASSETS_START__*/"
$markerEnd = "/*__EMBEDDED_ASSETS_END__*/"
$i0 = $html.IndexOf($markerStart)
$i1 = $html.IndexOf($markerEnd)
if ($i0 -lt 0 -or $i1 -lt 0) { throw "Could not find asset markers in tile-game.html" }

$json = ($map | ConvertTo-Json -Compress)
$replacement = @"
$markerStart
window.__TILE_EMBEDDED_ASSETS__ = $json;
$markerEnd
"@
$before = $html.Substring(0, $i0)
$after = $html.Substring($i1 + $markerEnd.Length)
$merged = $before + $replacement + $after
[System.IO.File]::WriteAllText($out, $merged)
Write-Host "Wrote $out ($($map.Count) images)"
