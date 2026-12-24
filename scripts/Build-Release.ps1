param([string]$Output = (Join-Path $PSScriptRoot '../dist'), [string]$RuntimeZip, [string]$WebViewInstaller, [string]$WebViewBootstrapper, [switch]$SkipTrainerBuild)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$version = (Get-Content (Join-Path $root 'VERSION') -Raw).Trim()
if ($version -notmatch '^\d+\.\d+\.\d+$') { throw 'Invalid VERSION' }
$outputPath = [IO.Path]::GetFullPath($Output)
New-Item -ItemType Directory -Force $outputPath | Out-Null

function Get-SignedMicrosoftFile([string]$Path, [long]$Min, [long]$Max) {
    $file = Get-Item -LiteralPath $Path
    $signature = Get-AuthenticodeSignature -LiteralPath $file.FullName
    if ($signature.Status -ne 'Valid' -or
        $signature.SignerCertificate.GetNameInfo('SimpleName', $false) -ne 'Microsoft Corporation' -or
        $file.Length -lt $Min -or $file.Length -gt $Max) {
        throw "Expected a signed Microsoft WebView2 installer at $Path"
    }
    return $file
}

function Add-WebViewBundle([string]$SetupPath, [IO.FileInfo]$RuntimeFile, [byte]$Mode) {
    $source = [IO.File]::OpenRead($RuntimeFile.FullName)
    try {
        $destination = [IO.File]::Open($SetupPath, [IO.FileMode]::Append, [IO.FileAccess]::Write)
        try {
            $source.CopyTo($destination)
            $destination.Write([BitConverter]::GetBytes([uint64]$source.Length))
            $destination.Write([byte[]](86, 67, 84, 87, 86, 50, 1, $Mode))
        } finally { $destination.Dispose() }
    } finally { $source.Dispose() }
}
if (-not $SkipTrainerBuild) {
    Push-Location $root
    try {
        $vs = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
        $install = & $vs -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
        if (-not $install) { throw 'Visual Studio C++ Build Tools not found' }
        $vc = Join-Path $install 'VC/Auxiliary/Build/vcvars64.bat'
        $command = 'call "' + $vc + '" >nul && call build.cmd'
        & cmd.exe /d /c $command
        if ($LASTEXITCODE) { throw 'Trainer compilation failed' }
    } finally { Pop-Location }
}
$trainer = Join-Path $root 'build/VodkaTrainer.asi'
if (-not (Test-Path -LiteralPath $trainer)) { throw 'Trainer binary is missing' }

$work = Join-Path $outputPath ('.build-' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Force "$work/payload/mods/ViceCityTrainerData" | Out-Null
try {
    if (-not $RuntimeZip) {
        $RuntimeZip = Join-Path $work 'vicehook-distribution.zip'
        Invoke-WebRequest -UseBasicParsing -Uri 'https://github.com/ACDevkit/Kerosene/releases/download/v0.14.0-alpha/Kerosene-0.14.0-alpha-larp.zip' -OutFile $RuntimeZip
    }
    $expected = '96670568DA388BC843266C3D0DA31A5C756065734B75F6F12D9F8E829375EC5A'
    if ((Get-FileHash -LiteralPath $RuntimeZip -Algorithm SHA256).Hash -ne $expected) {
        throw 'ViceHook distribution checksum did not match'
    }
    Expand-Archive -LiteralPath $RuntimeZip -DestinationPath "$work/runtime"
    Copy-Item -LiteralPath $trainer,"$work/runtime/mods/ViceHook.dll" -Destination "$work/payload/mods"
    Copy-Item -LiteralPath "$work/runtime/bin/xinput1_4.dll" -Destination "$work/payload"
    Copy-Item -LiteralPath "$root/VERSION" -Destination "$work/payload"
    $notices = foreach ($license in (Get-ChildItem -LiteralPath "$root/licenses" -File | Sort-Object Name)) {
        $license.Name
        Get-Content -LiteralPath $license.FullName -Raw
    }
    $notices += foreach ($name in @('ViceHook-LICENSE.txt', 'ViceHook-NOTICE.md')) {
        "Bundled ViceHook (Kerosene v0.14.0-alpha) $name"
        Get-Content -LiteralPath "$work/runtime/licenses/$name" -Raw
    }
    $notices | Set-Content -LiteralPath "$work/payload/mods/ViceCityTrainerData/LICENSES.txt" -Encoding utf8
    $payload = Join-Path $outputPath 'ViceCityTrainer-Payload.zip'
    Compress-Archive -Path "$work/payload/*" -DestinationPath $payload -CompressionLevel Optimal -Force
    ((Get-FileHash -LiteralPath $payload).Hash.ToLowerInvariant() + '  ViceCityTrainer-Payload.zip') |
        Set-Content -LiteralPath "$payload.sha256" -Encoding ascii

    $setup = Join-Path $outputPath "ViceCityTrainer-Setup-$version.exe"
    $offlineSetup = Join-Path $outputPath "ViceCityTrainer-Setup-Offline-$version.exe"
    if (-not $WebViewInstaller) {
        $WebViewInstaller = Join-Path $work 'MicrosoftEdgeWebView2RuntimeInstallerX64.exe'
        Invoke-WebRequest -UseBasicParsing -Uri 'https://go.microsoft.com/fwlink/p/?LinkId=2124701' -OutFile $WebViewInstaller
    }
    if (-not $WebViewBootstrapper) {
        $WebViewBootstrapper = Join-Path $work 'MicrosoftEdgeWebView2Setup.exe'
        Invoke-WebRequest -UseBasicParsing -Uri 'https://go.microsoft.com/fwlink/p/?LinkId=2124703' -OutFile $WebViewBootstrapper
    }
    $runtimeFile = Get-SignedMicrosoftFile $WebViewInstaller 20MB 512MB
    $bootstrapperFile = Get-SignedMicrosoftFile $WebViewBootstrapper 100KB 8MB
    $previousPayload = $env:VICE_SETUP_PAYLOAD
    $previousWebViewHash = $env:VICE_WEBVIEW_SHA256
    $previousBootstrapHash = $env:VICE_WEBVIEW_BOOTSTRAP_SHA256
    Push-Location (Join-Path $root 'installer/src-tauri')
    try {
        $env:VICE_SETUP_PAYLOAD = $payload
        $env:VICE_WEBVIEW_SHA256 = (Get-FileHash -LiteralPath $runtimeFile.FullName -Algorithm SHA256).Hash
        $env:VICE_WEBVIEW_BOOTSTRAP_SHA256 = (Get-FileHash -LiteralPath $bootstrapperFile.FullName -Algorithm SHA256).Hash
        & cargo build --locked --release --target-dir target --bin vice-city-trainer-setup
        if ($LASTEXITCODE) { throw 'Installer compilation failed' }
        Copy-Item -LiteralPath 'target/release/vice-city-trainer-setup.exe' -Destination $setup -Force
        Copy-Item -LiteralPath 'target/release/vice-city-trainer-setup.exe' -Destination $offlineSetup -Force
        Add-WebViewBundle $setup $bootstrapperFile 1
        Add-WebViewBundle $offlineSetup $runtimeFile 0
    } finally {
        $env:VICE_SETUP_PAYLOAD = $previousPayload
        $env:VICE_WEBVIEW_SHA256 = $previousWebViewHash
        $env:VICE_WEBVIEW_BOOTSTRAP_SHA256 = $previousBootstrapHash
        Pop-Location
    }
    foreach ($bundle in @($setup, $offlineSetup)) {
        $verify = Start-Process -FilePath $bundle -ArgumentList '--verify' -WindowStyle Hidden -PassThru -Wait
        if ($verify.ExitCode) { throw "Embedded payload verification failed for $bundle" }
    }
    Get-Item -LiteralPath $setup,$offlineSetup,$payload,"$payload.sha256"
} finally {
    $verified = (Resolve-Path -LiteralPath $work).Path
    if ($verified.StartsWith($outputPath.TrimEnd('\') + '\', [StringComparison]::OrdinalIgnoreCase)) {
        Remove-Item -LiteralPath $verified -Recurse -Force
    }
}
