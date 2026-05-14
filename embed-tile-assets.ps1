# Embeds graphics/*.bmp as base64 data URLs into the HTML between /*__EMBEDDED_ASSETS_*__*/ markers.
#
# Usage:
#   .\embed-tile-assets.ps1                     → writes tile-game-standalone.html (markers + inlines tile-game.js)
#   .\embed-tile-assets.ps1 -InPlace             → replaces markers in tile-game.html only (tile-game.js stays external)
#   .\embed-tile-assets.ps1 -OutFile my.html     → custom output path (ignored when -InPlace)
#   .\embed-tile-assets.ps1 -Verbose             → extra detail (marker offsets, JSON size)
#
param(
    [switch]$InPlace,
    [switch]$Backup,
    [string]$OutFile = "",
    [switch]$Verbose
)

$ErrorActionPreference = "Stop"

function Write-Log {
    param(
        [Parameter(Mandatory)] [string] $Message,
        [ValidateSet("INFO", "WARN", "ERROR", "DEBUG")] [string] $Level = "INFO"
    )
    $ts = Get-Date -Format "yyyy-MM-dd HH:mm:ss.fff"
    Write-Host "[$ts] [$Level] $Message"
}

$script:startTime = Get-Date
Write-Log "Starting embed-tile-assets.ps1"
Write-Log "Parameters: InPlace=$InPlace Backup=$Backup OutFile='$OutFile' Verbose=$Verbose"

$root = Split-Path -Parent $MyInvocation.MyCommand.Path
Write-Log "Project root: $root"

$src = Join-Path $root "tile-game.html"
if (-not (Test-Path $src)) {
    Write-Log "tile-game.html not found at $src" "ERROR"
    throw "Missing tile-game.html at $src"
}
$srcSizeKb = [math]::Round((Get-Item $src).Length / 1KB, 2)
Write-Log ('Source HTML: {0} ({1} KB)' -f $src, $srcSizeKb)

$gfx = Join-Path $root "graphics"
if (-not (Test-Path $gfx)) {
    Write-Log "graphics folder not found at $gfx" "ERROR"
    throw "Missing graphics folder with BMP files at $gfx"
}
Write-Log "Graphics directory: $gfx"

$required = @("open", "intro", "back", "tile", "pc1", "pc2", "pc3", "win")
$map = @{}

$bmpFiles = Get-ChildItem (Join-Path $gfx "*.bmp")
Write-Log "Found $($bmpFiles.Count) BMP file(s) in graphics"

foreach ($f in $bmpFiles) {
    $key = $f.BaseName.ToLowerInvariant()
    $bytes = [System.IO.File]::ReadAllBytes($f.FullName)
    $b64 = [Convert]::ToBase64String($bytes)
    $dataUrl = "data:image/bmp;base64,$b64"
    $map[$key] = $dataUrl
    Write-Log ("Embedded key '{0}' <= {1} - raw {2} bytes, data URL {3} chars" -f $key, $f.Name, $bytes.Length, $dataUrl.Length)
}

Write-Log "Validating $($required.Count) required asset name(s)"
foreach ($name in $required) {
    if (-not $map.ContainsKey($name)) {
        Write-Log "Missing required BMP: graphics\$name.bmp" "ERROR"
        throw "Missing required BMP: graphics\$name.bmp"
    }
}
Write-Log "All required assets present"

$html = [System.IO.File]::ReadAllText($src)
Write-Log "Read HTML template: $($html.Length) characters"

$markerStart = "/*__EMBEDDED_ASSETS_START__*/"
$markerEnd = "/*__EMBEDDED_ASSETS_END__*/"
$i0 = $html.IndexOf($markerStart)
$i1 = $html.IndexOf($markerEnd)
if ($i0 -lt 0 -or $i1 -lt 0) {
    Write-Log "Markers not found in tile-game.html (start=$markerStart)" "ERROR"
    throw "Could not find asset markers in tile-game.html"
}
if ($Verbose) {
    Write-Log "Marker start index: $i0, marker end index: $i1 (block length $($i1 + $markerEnd.Length - $i0))" "DEBUG"
}

$json = ($map | ConvertTo-Json -Compress)
$jsonMb = [math]::Round($json.Length / 1MB, 3)
Write-Log ('Serialized asset map to JSON: {0} characters ({1} MB)' -f $json.Length, $jsonMb)

$nl = [Environment]::NewLine
$replacement = $markerStart + $nl + "window.__TILE_EMBEDDED_ASSETS__ = " + $json + ";" + $nl + $markerEnd
$merged = $html.Substring(0, $i0) + $replacement + $html.Substring($i1 + $markerEnd.Length)
$mergedMb = [math]::Round($merged.Length / 1MB, 3)
Write-Log ('Merged HTML length (markers only): {0} characters ({1} MB)' -f $merged.Length, $mergedMb)

$jsPath = Join-Path $root "tile-game.js"
if (-not (Test-Path $jsPath)) {
    Write-Log "tile-game.js not found at $jsPath" "ERROR"
    throw "Missing tile-game.js (game logic must live next to tile-game.html)"
}

if (-not $InPlace) {
    $jsContent = [System.IO.File]::ReadAllText($jsPath)
    $jsKb = [math]::Round((Get-Item $jsPath).Length / 1KB, 2)
    Write-Log ('Inlining tile-game.js ({0} KB) into standalone output' -f $jsKb)
    $pattern = '<script\s+src="tile-game\.js"\s*>\s*</script>|<script\s+src="tile-game\.js"\s*/>'
    if ($merged -notmatch $pattern) {
        Write-Log "Could not find <script src=""tile-game.js""> in tile-game.html for inlining" "ERROR"
        throw "tile-game.html must contain <script src=""tile-game.js""></script> for standalone build"
    }
    $inlineScript = "<script>`n" + $jsContent + "`n</script>"
    $merged = [regex]::Replace($merged, $pattern, $inlineScript, 1)
    Write-Log ('Merged length after JS inline: {0} characters ({1} MB)' -f $merged.Length, ([math]::Round($merged.Length / 1MB, 3)))
}

if ($InPlace) {
    if ($Backup) {
        $bak = $src + ".bak"
        Copy-Item -LiteralPath $src -Destination $bak -Force
        $bakKb = [math]::Round((Get-Item $bak).Length / 1KB, 2)
        Write-Log ('Created backup: {0} ({1} KB)' -f $bak, $bakKb)
    }
    else {
        Write-Log "No backup requested (-Backup not set); overwriting $src" "WARN"
    }
    [System.IO.File]::WriteAllText($src, $merged)
    $outKb = [math]::Round((Get-Item $src).Length / 1KB, 2)
    Write-Log ('Wrote in-place: {0} ({1} KB)' -f $src, $outKb) "INFO"
    Write-Log "Embedded $($map.Count) image key(s) into tile-game.html"
}
else {
    $out = if ($OutFile) { Join-Path $root $OutFile } else { Join-Path $root "tile-game-standalone.html" }
    [System.IO.File]::WriteAllText($out, $merged)
    $sz = (Get-Item $out).Length
    $szKb = [math]::Round($sz / 1KB, 2)
    Write-Log ('Wrote: {0} ({1} KB, {2} image key(s))' -f $out, $szKb, $map.Count)
}

$elapsed = (Get-Date) - $script:startTime
Write-Log ('Finished in {0}s' -f ([math]::Round($elapsed.TotalSeconds, 3)))
