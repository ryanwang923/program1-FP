# build_web.ps1 - Web (HTML5) build of Rhythm Snake with Emscripten.
#
# Usage (PowerShell, in the project folder):
#   .\build_web.ps1            build into build\web\
#   .\build_web.ps1 -Serve     build, then serve on http://localhost:8080
#   .\build_web.ps1 -Zip       build, then pack build\rhythm_snake_web.zip for itch.io
#
# Output: build\web\index.html (+ .js, .wasm, and .data = the assets folder). Upload the zip made by -Zip
# to itch.io as an "HTML" project (index.html must be at the top of the zip).
#
# Requires: emsdk installed in C:\emsdk, raylib built for the web
# (libraylib.web.a) in C:\raylib-src\src. Change the paths below if needed.
#
# AI disclosure: drafted with Claude (Anthropic); checked by building and
# opening the result in a browser.

param(
    [switch]$Serve,
    [switch]$Zip,
    [string]$EmsdkPath  = 'C:\emsdk',
    [string]$RaylibSrc  = 'C:\raylib-src\src'
)

$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot

# Put emcc on PATH for this PowerShell session only.
$env:EMSDK_QUIET = '1'
. (Join-Path $EmsdkPath 'emsdk_env.ps1') | Out-Null

New-Item -ItemType Directory -Force 'build\web' | Out-Null
$sources = Get-ChildItem 'src\*.c' | ForEach-Object { $_.FullName }

emcc $sources `
    -o build\web\index.html `
    -std=c99 -Wall -Wextra -Os `
    -DPLATFORM_WEB `
    -I $RaylibSrc `
    (Join-Path $RaylibSrc 'libraylib.web.a') `
    -sUSE_GLFW=3 `
    -sALLOW_MEMORY_GROWTH=1 `
    --shell-file web\shell.html `
    --preload-file assets

if ($LASTEXITCODE -ne 0) { throw 'emcc failed' }
Write-Host 'Web build done: build\web\index.html'

if ($Zip) {
    Compress-Archive -Path 'build\web\*' -DestinationPath 'build\rhythm_snake_web.zip' -Force
    Write-Host 'Zip for itch.io: build\rhythm_snake_web.zip'
}

if ($Serve) {
    Write-Host 'Serving on http://localhost:8080 (Ctrl+C to stop)'
    py -m http.server 8080 --bind 127.0.0.1 --directory build\web
}
