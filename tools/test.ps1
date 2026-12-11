param([string]$BuildDir = "build", [string]$Configuration = "Release")
$ErrorActionPreference = "Stop"
ctest --test-dir $PSScriptRoot\..\$BuildDir -C $Configuration --output-on-failure
