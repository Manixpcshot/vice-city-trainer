param([string]$Output = (Join-Path $PSScriptRoot '../dist'), [switch]$OfflineBundle)
$ErrorActionPreference = 'Stop'
$version = (Get-Content (Join-Path $PSScriptRoot '../VERSION') -Raw).Trim()
$setupName = if ($OfflineBundle) { "ViceCityTrainer-Setup-Offline-$version.exe" } else { "ViceCityTrainer-Setup-$version.exe" }
$setup = (Resolve-Path -LiteralPath (Join-Path $Output $setupName)).Path
$testRoot = Join-Path (Split-Path $setup) ('setup-test-' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $testRoot | Out-Null
$localAppData = Join-Path $testRoot 'LocalAppData'
New-Item -ItemType Directory -Path $localAppData | Out-Null

function Invoke-Setup([string]$Mode, [string]$Target, [int]$ExpectedCode = 0) {
    $result = Start-Process -FilePath $setup -ArgumentList "$Mode `"$Target`"" -WindowStyle Hidden -PassThru -Wait -Environment @{ LOCALAPPDATA = $localAppData }
    if ($result.ExitCode -ne $ExpectedCode) {
        throw "Setup $Mode for $Target exited with code $($result.ExitCode), expected $ExpectedCode"
    }
}

try {
    Invoke-Setup '--offline' $testRoot 1
    $layouts = @(
        @{ Name = 'VODKA'; Engine = 'vodka.exe'; Loader = 'xinput1_4.dll' }
        @{ Name = 'LARP'; Engine = 'bin/larp.exe'; Loader = 'bin/xinput1_4.dll' }
        @{ Name = 'LARP More Better'; Engine = 'bin/larp.exe'; Manifest = 'bin/BUILD.txt' }
        @{ Name = 'LARP More Better Zen 5'; Engine = 'bin/larp-znver5.exe' }
        @{ Name = 'VIctory'; Engine = 'victory-launcher.exe'; InstallRoot = (Join-Path $localAppData 'victory') }
    )
    foreach ($layout in $layouts) {
        $fixture = Join-Path $testRoot $layout.Name
        $installRoot = if ($layout.InstallRoot) { $layout.InstallRoot } else { $fixture }
        New-Item -ItemType Directory -Path "$fixture/bin","$installRoot/mods/ViceCityTrainerData" -Force | Out-Null
        Set-Content -LiteralPath "$fixture/$($layout.Engine)" -Value fixture
        if ($layout.Manifest) { Set-Content -LiteralPath "$fixture/$($layout.Manifest)" -Value 'larp-more-better' }
        $preserved = @('Story.sav', 'mods/OtherMod.asi', 'mods/ViceCityTrainerData/settings.ini')
        foreach ($file in $preserved) {
            Set-Content -LiteralPath "$installRoot/$file" -Value sentinel -NoNewline
        }

        $selected = if ($layout.Engine.StartsWith('bin/')) { "$fixture/bin" } else { $fixture }
        Invoke-Setup '--offline' $selected
        $trainer = "$installRoot/mods/VodkaTrainer.asi"
        $marker = "$installRoot/mods/ViceCityTrainerData/install.version"
        if (-not (Test-Path -LiteralPath $trainer -PathType Leaf) -or
            -not (Test-Path -LiteralPath "$installRoot/mods/ViceHook.dll" -PathType Leaf) -or
            (Get-Content -LiteralPath $marker -Raw) -ne $version) {
            throw "Setup did not install the bundled trainer for $($layout.Name)"
        }
        foreach ($loader in @('xinput1_4.dll', 'bin/xinput1_4.dll')) {
            if ((Test-Path -LiteralPath "$fixture/$loader" -PathType Leaf) -ne ($loader -eq $layout.Loader)) {
                throw "Unexpected loader placement for $($layout.Name)"
            }
            if ($fixture -ne $installRoot -and (Test-Path -LiteralPath "$installRoot/$loader")) {
                throw "Setup added an unnecessary loader for $($layout.Name)"
            }
        }
        if ($fixture -ne $installRoot -and (Test-Path -LiteralPath "$fixture/mods")) {
            throw "Setup installed a mod folder beside the launcher for $($layout.Name)"
        }
        $preserved += 'mods/ViceHook.dll'
        if ($layout.Loader) { $preserved += $layout.Loader }
        foreach ($file in $preserved) {
            Set-Content -LiteralPath "$installRoot/$file" -Value sentinel -NoNewline
        }
        Invoke-Setup '--offline' $fixture

        Invoke-Setup '--remove' $fixture
        Invoke-Setup '--remove' $fixture
        if ((Test-Path -LiteralPath $trainer) -or (Test-Path -LiteralPath $marker)) {
            throw "Uninstall left the trainer installed for $($layout.Name)"
        }
        foreach ($file in $preserved) {
            if ((Get-Content -LiteralPath "$installRoot/$file" -Raw) -ne 'sentinel') {
                throw "Setup changed $file for $($layout.Name)"
            }
        }
        Write-Output "Offline install and uninstall passed for $($layout.Name)"
    }
} finally {
    $fixtureRoot = (Resolve-Path -LiteralPath $testRoot).Path
    if ((Split-Path $fixtureRoot) -eq (Split-Path $setup)) {
        Remove-Item -LiteralPath $fixtureRoot -Recurse -Force
    }
}
