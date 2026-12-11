$ErrorActionPreference = "Stop"
$projectRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$cudaExecutable = Join-Path $projectRoot "build-vs-cuda\Release\grug.exe"
$cpuExecutable = Join-Path $projectRoot "build-vs\Release\grug.exe"
$executable = if (Test-Path -LiteralPath $cudaExecutable) { $cudaExecutable } else { $cpuExecutable }
if (-not (Test-Path -LiteralPath $executable)) {
    throw "GRUG is not built yet. Run tools\build.ps1 first."
}

if ($executable -eq $cudaExecutable) {
    $cudaRoot = if ($env:CUDA_PATH) { $env:CUDA_PATH } else { Join-Path $env:ProgramFiles "NVIDIA GPU Computing Toolkit\CUDA\v13.5" }
    $cudaBin = Join-Path $cudaRoot "bin"
    $cudaBin64 = Join-Path $cudaBin "x64"
    if (Test-Path -LiteralPath $cudaBin) {
        $env:PATH = "$cudaBin;$env:PATH"
    }
    if (Test-Path -LiteralPath $cudaBin64) {
        $env:PATH = "$cudaBin64;$env:PATH"
    }
}

Push-Location $projectRoot
try {
    & $executable
} finally {
    Pop-Location
}
