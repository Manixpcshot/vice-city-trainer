$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$placeholder = New-TemporaryFile
try {
    $env:VICE_SETUP_PAYLOAD = $placeholder.FullName
    $env:VICE_WEBVIEW_SHA256 = '0' * 64
    $env:VICE_WEBVIEW_BOOTSTRAP_SHA256 = '0' * 64
    $manifest = Join-Path $root 'installer/src-tauri/Cargo.toml'
    $target = Join-Path $root 'installer/src-tauri/target'
    & cargo build --locked --release --manifest-path $manifest --target-dir $target --bin vice-story-import
    if ($LASTEXITCODE) { throw 'Story save helper compilation failed' }
    Copy-Item -LiteralPath (Join-Path $target 'release/vice-story-import.exe') -Destination (Join-Path $root 'build/vice-story-import.exe') -Force
} finally {
    Remove-Item -LiteralPath $placeholder.FullName -Force
}
