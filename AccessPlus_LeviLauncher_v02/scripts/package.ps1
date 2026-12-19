param(
    [switch]$Clean,
    [string]$Ndk = ""
)

$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
Set-Location $Root

if ($Ndk -ne "") { $env:ANDROID_NDK_HOME = $Ndk }

$NdkPath = $env:ANDROID_NDK_HOME
if (-not $NdkPath) { $NdkPath = $env:ANDROID_NDK_ROOT }
if (-not $NdkPath -and $env:ANDROID_HOME) {
    $candidate = Get-ChildItem (Join-Path $env:ANDROID_HOME "ndk") -Directory -ErrorAction SilentlyContinue |
        Sort-Object Name -Descending | Select-Object -First 1
    if ($candidate) { $NdkPath = $candidate.FullName }
}
if (-not $NdkPath -and $env:ANDROID_SDK_ROOT) {
    $candidate = Get-ChildItem (Join-Path $env:ANDROID_SDK_ROOT "ndk") -Directory -ErrorAction SilentlyContinue |
        Sort-Object Name -Descending | Select-Object -First 1
    if ($candidate) { $NdkPath = $candidate.FullName }
}
if (-not $NdkPath -or -not (Test-Path (Join-Path $NdkPath "build/cmake/android.toolchain.cmake"))) {
    throw "Android NDK not found. Set ANDROID_NDK_HOME or pass -Ndk <path>."
}
if (-not (Get-Command cmake -ErrorAction SilentlyContinue)) { throw "CMake is not installed." }
if (-not (Get-Command ninja -ErrorAction SilentlyContinue)) { throw "Ninja is not installed." }

$Build = Join-Path $Root "build-arm64-v8a"
$Dist = Join-Path $Root "dist/arm64-v8a"
$Stage = Join-Path $Dist "AccessPlus"

if ($Clean -and (Test-Path $Build)) { Remove-Item $Build -Recurse -Force }
if (Test-Path $Dist) { Remove-Item $Dist -Recurse -Force }
New-Item -ItemType Directory -Force -Path $Dist | Out-Null

cmake -S $Root -B $Build -G Ninja `
    "-DCMAKE_TOOLCHAIN_FILE=$(Join-Path $NdkPath 'build/cmake/android.toolchain.cmake')" `
    -DANDROID_ABI=arm64-v8a `
    -DANDROID_PLATFORM=android-21 `
    -DANDROID_STL=c++_shared `
    -DCMAKE_BUILD_TYPE=Release
if ($LASTEXITCODE -ne 0) { throw "CMake configure failed." }

cmake --build $Build --config Release
if ($LASTEXITCODE -ne 0) { throw "Native build failed." }

if (-not (Test-Path (Join-Path $Build "package/AccessPlus/libaccessplus.so"))) {
    throw "Build completed but libaccessplus.so was not found."
}

New-Item -ItemType Directory -Force -Path (Join-Path $Stage "config") | Out-Null
Copy-Item (Join-Path $Build "package/AccessPlus/libaccessplus.so") $Stage
Copy-Item (Join-Path $Build "package/AccessPlus/manifest.json") $Stage
Copy-Item (Join-Path $Root "config/config.json") (Join-Path $Stage "config/")
Copy-Item (Join-Path $Root "config/config.schema.json") (Join-Path $Stage "config/")

$Archive = Join-Path $Dist "AccessPlus-0.3.0-arm64-v8a.levipack"
if (Test-Path $Archive) { Remove-Item $Archive -Force }
Compress-Archive -Path (Join-Path $Stage "*") -DestinationPath $Archive -Force

Write-Host "Created: $Archive"
Write-Host "Package contents:"
Get-ChildItem $Stage -Recurse | ForEach-Object { Write-Host $_.FullName }
