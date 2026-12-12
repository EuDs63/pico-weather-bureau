$ErrorActionPreference = 'Stop'
Push-Location "$PSScriptRoot/.."
try {
    [xml]$manifest = Get-Content -Raw -Encoding utf8 -LiteralPath AndroidManifest.xml
    $label = '桌面气象局'
    if ($manifest.manifest.application.label -cne $label) { throw 'Launcher label is corrupted' }
    $tool = @('../.tools/native/android-15/aapt2.exe','.tools/native/android-15/aapt2.exe') |
        Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
    if ($tool -and (Test-Path -LiteralPath 'WeatherBureau.apk')) {
        $info = & $tool dump badging WeatherBureau.apk
        if ($LASTEXITCODE -or $info -cnotcontains "application-label:'$label'" -or
            !($info -clike "package: name='com.euds.nimbusarchive' *") -or
            !($info -clike "launchable-activity: name='com.euds.nimbusarchive.WeatherBureauActivity'*")) {
            throw 'Wrong APK identity, name, or activity'
        }
        Write-Output "PASS launcher identity and title $label"
    }
    New-Item -ItemType Directory -Path build -Force | Out-Null
    function Invoke-NativeTest([string]$name, [string[]]$sources) {
        $exe = "build/$name.exe"
        & g++.exe -O2 -std=c++17 -Wall -Wextra -Isrc @sources -o $exe
        if ($LASTEXITCODE) { throw "$name compilation failed ($LASTEXITCODE)" }
        & "./$exe"
        if ($LASTEXITCODE) { throw "$name failed ($LASTEXITCODE)" }
    }
    Invoke-NativeTest 'weather_test' @('tests/weather_test.cpp', 'src/controls.cpp')
    Invoke-NativeTest 'sound_test' @('tests/sound_test.cpp')
} finally {
    Pop-Location
}
