$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$build = Join-Path $root 'build'
$source = Join-Path $root 'src/f8_menu.rs'
$library = Join-Path $build 'F8Menu.lib'

# Match the trainer's x64 target and /MT runtime. Ask rustc which system
# libraries its version of std needs on the final MSVC link line.
$diagnostics = & rustc --edition=2021 --target=x86_64-pc-windows-msvc --crate-type=staticlib `
    --color never --print=native-static-libs -O -C panic=abort -C target-feature=+crt-static -o $library $source 2>&1
$result = $LASTEXITCODE
$diagnostics | ForEach-Object { Write-Host $_ }
if ($result) { throw 'F8 menu compilation failed' }

$nativeLibraries = ($diagnostics | Select-String '^note: native-static-libs: (.+)$').Matches.Groups[1].Value
if (-not $nativeLibraries) { throw 'Rust linker dependencies were not reported' }
"build\F8Menu.lib $nativeLibraries" | Set-Content -LiteralPath (Join-Path $build 'F8MenuLink.txt') -Encoding ascii
