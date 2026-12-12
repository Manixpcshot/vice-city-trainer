param([string]$Output = (Join-Path $PSScriptRoot '../dist'), [string]$RuntimeZip, [switch]$SkipTrainerBuild)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$version = (Get-Content (Join-Path $root 'VERSION') -Raw).Trim()
if ($version -notmatch '^\d+\.\d+\.\d+$') { throw 'Invalid VERSION' }
$outputPath = [IO.Path]::GetFullPath($Output)
New-Item -ItemType Directory -Force $outputPath | Out-Null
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
        Invoke-WebRequest -UseBasicParsing -Uri 'https://github.com/ACDevkit/Kerosene/releases/download/v0.11.0-alpha/Kerosene-0.11.0-alpha-larp.zip' -OutFile $RuntimeZip
    }
    $expected = '62445E2197A55662655D963144290CD380A122E01D7E3689A072107523CEB257'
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
    $notices | Set-Content -LiteralPath "$work/payload/mods/ViceCityTrainerData/LICENSES.txt" -Encoding utf8
    $payload = Join-Path $outputPath 'ViceCityTrainer-Payload.zip'
    Compress-Archive -Path "$work/payload/*" -DestinationPath $payload -CompressionLevel Optimal -Force
    ((Get-FileHash -LiteralPath $payload).Hash.ToLowerInvariant() + '  ViceCityTrainer-Payload.zip') |
        Set-Content -LiteralPath "$payload.sha256" -Encoding ascii

    $csc = Join-Path $env:windir 'Microsoft.NET/Framework64/v4.0.30319/csc.exe'
    $setup = Join-Path $outputPath "ViceCityTrainer-Setup-$version.exe"
    Push-Location (Join-Path $root 'installer')
    try {
        $versionFile = Join-Path $root 'VERSION'
        $hero = Join-Path $root 'installer\assets\vice-city-night.png'
        & $csc /nologo /target:winexe /platform:x64 /optimize+ "/out:$setup" `
            /r:System.Windows.Forms.dll /r:System.Drawing.dll /r:System.Web.Extensions.dll /r:System.IO.Compression.dll `
            "/resource:$payload,setup.payload" "/resource:$versionFile,setup.version" `
            "/resource:$hero,setup.hero" Setup.cs Packages.cs
        if ($LASTEXITCODE) { throw 'Installer compilation failed' }
    } finally { Pop-Location }
    $verify = Start-Process -FilePath $setup -ArgumentList '--verify' -WindowStyle Hidden -PassThru -Wait
    if ($verify.ExitCode) { throw 'Embedded payload verification failed' }
    Get-Item -LiteralPath $setup,$payload,"$payload.sha256"
} finally {
    $verified = (Resolve-Path -LiteralPath $work).Path
    if ($verified.StartsWith($outputPath.TrimEnd('\') + '\', [StringComparison]::OrdinalIgnoreCase)) {
        Remove-Item -LiteralPath $verified -Recurse -Force
    }
}
