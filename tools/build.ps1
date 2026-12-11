param([string]$BuildDir = "build-vs", [string]$Configuration = "Release", [string]$Generator = "Visual Studio 18 2026")
$ErrorActionPreference = "Stop"
cmake -S $PSScriptRoot\.. -B $PSScriptRoot\..\$BuildDir -G $Generator -A x64 -DGRUG_BUILD_TESTS=ON
cmake --build $PSScriptRoot\..\$BuildDir --config $Configuration
