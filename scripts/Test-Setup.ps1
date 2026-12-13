param([string]$Output = (Join-Path $PSScriptRoot '../dist'), [switch]$OfflineBundle)
$ErrorActionPreference = 'Stop'
$version = (Get-Content (Join-Path $PSScriptRoot '../VERSION') -Raw).Trim()
$setupName = if ($OfflineBundle) { "ViceCityTrainer-Setup-Offline-$version.exe" } else { "ViceCityTrainer-Setup-$version.exe" }
$setup = (Resolve-Path -LiteralPath (Join-Path $Output $setupName)).Path
$fixture = Join-Path (Split-Path $setup) ('setup-test-' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path "$fixture/mods/ViceCityTrainerData" -Force | Out-Null

function Invoke-Setup([string]$Mode, [int]$ExpectedCode = 0) {
    $result = Start-Process -FilePath $setup -ArgumentList "$Mode `"$fixture`"" -WindowStyle Hidden -PassThru -Wait
    if ($result.ExitCode -ne $ExpectedCode) {
        throw "Setup $Mode exited with code $($result.ExitCode), expected $ExpectedCode"
    }
}

try {
    Invoke-Setup '--offline' 1
    Set-Content -LiteralPath "$fixture/vodka.exe" -Value fixture
    $preserved = @('Story.sav', 'xinput1_4.dll', 'mods/ViceHook.dll', 'mods/OtherMod.asi', 'mods/ViceCityTrainerData/settings.ini')
    foreach ($file in $preserved) {
        Set-Content -LiteralPath "$fixture/$file" -Value sentinel -NoNewline
    }

    Invoke-Setup '--offline'
    $trainer = "$fixture/mods/VodkaTrainer.asi"
    $marker = "$fixture/mods/ViceCityTrainerData/install.version"
    if (-not (Test-Path -LiteralPath $trainer -PathType Leaf) -or
        (Get-Content -LiteralPath $marker -Raw) -ne $version) {
        throw 'Setup did not install the bundled trainer'
    }

    Invoke-Setup '--remove'
    Invoke-Setup '--remove'
    if ((Test-Path -LiteralPath $trainer) -or (Test-Path -LiteralPath $marker)) {
        throw 'Uninstall left the trainer installed'
    }
    foreach ($file in $preserved) {
        if ((Get-Content -LiteralPath "$fixture/$file" -Raw) -ne 'sentinel') {
            throw "Setup changed $file"
        }
    }
    Write-Output 'Offline install and uninstall passed'
} finally {
    $fixtureRoot = (Resolve-Path -LiteralPath $fixture).Path
    if ((Split-Path $fixtureRoot) -eq (Split-Path $setup)) {
        Remove-Item -LiteralPath $fixtureRoot -Recurse -Force
    }
}
