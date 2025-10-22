# Build Example Plugins
param(
    [string]$Plugin = "all",
    [string]$Config = "Release"
)

$ErrorActionPreference = "Stop"
$ExamplesDir = $PSScriptRoot

function Build-Plugin {
    param([string]$PluginName)
    
    $PluginDir = Join-Path $ExamplesDir $PluginName
    if (-not (Test-Path $PluginDir)) {
        Write-Error "Plugin directory not found: $PluginDir"
        return $false
    }
    
    Write-Host "`nBuilding: $PluginName" -ForegroundColor Cyan
    
    $BuildDir = Join-Path $PluginDir "build"
    if (Test-Path $BuildDir) {
        Remove-Item -Recurse -Force $BuildDir
    }
    
    New-Item -ItemType Directory -Path $BuildDir -Force | Out-Null
    Push-Location $BuildDir
    
    $BuildSuccess = $false
    
    try {
        Write-Host "Configuring..." -ForegroundColor Green
        cmake .. *>&1 | Tee-Object -Variable cmakeOutput | Out-Host
        $cmakeExitCode = $LASTEXITCODE
        
        if ($cmakeExitCode -ne 0) {
            Write-Host "CMake exited with code: $cmakeExitCode" -ForegroundColor Red
            throw "CMake configuration failed"
        }
        
        Write-Host "Building..." -ForegroundColor Green
        cmake --build . --config $Config *>&1 | Tee-Object -Variable buildOutput | Out-Host
        $buildExitCode = $LASTEXITCODE
        
        if ($buildExitCode -ne 0) {
            Write-Host "Build exited with code: $buildExitCode" -ForegroundColor Red
            throw "Build failed"
        }
        
        $DllPath = Join-Path $BuildDir "$Config\$PluginName.dll"
        $SoPath = Join-Path $BuildDir "$PluginName.so"
        $ParentSoPath = Join-Path $PluginDir "$PluginName.so"
        
        if (Test-Path $DllPath) {
            Copy-Item $DllPath (Join-Path $PluginDir "plugin.dll") -Force
            Write-Host "Created: plugin.dll" -ForegroundColor Green
            $BuildSuccess = $true
        } elseif (Test-Path $SoPath) {
            Copy-Item $SoPath (Join-Path $PluginDir "plugin.so") -Force
            Write-Host "Created: plugin.so (from build dir)" -ForegroundColor Green
            $BuildSuccess = $true
        } elseif (Test-Path $ParentSoPath) {
            Copy-Item $ParentSoPath (Join-Path $PluginDir "plugin.so") -Force
            Write-Host "Created: plugin.so (from parent dir)" -ForegroundColor Green
            $BuildSuccess = $true
        } else {
            Write-Host "Warning: Output file not found" -ForegroundColor Yellow
            Write-Host "  Checked: $DllPath" -ForegroundColor Yellow
            Write-Host "  Checked: $SoPath" -ForegroundColor Yellow
            Write-Host "  Checked: $ParentSoPath" -ForegroundColor Yellow
        }
        
    } catch {
        Write-Host "Build failed: $_" -ForegroundColor Red
        $BuildSuccess = $false
    } finally {
        Pop-Location
    }
    
    return $BuildSuccess
}

Write-Host "WebSocket Chat - Example Plugin Builder`n" -ForegroundColor Magenta

$Plugins = @()
if ($Plugin -eq "all") {
    $Plugins = Get-ChildItem -Path $ExamplesDir -Directory | 
               Where-Object { Test-Path (Join-Path $_.FullName "CMakeLists.txt") } |
               Select-Object -ExpandProperty Name
} else {
    $Plugins = @($Plugin)
}

if ($Plugins.Count -eq 0) {
    Write-Error "No plugins found to build"
    exit 1
}

Write-Host "Plugins: $($Plugins -join ', ')`n"

$SuccessCount = 0
$FailCount = 0

foreach ($PluginName in $Plugins) {
    if (Build-Plugin -PluginName $PluginName) {
        $SuccessCount++
    } else {
        $FailCount++
    }
}

Write-Host "`n========================================" -ForegroundColor Cyan
Write-Host "Success: $SuccessCount | Failed: $FailCount" -ForegroundColor Cyan
Write-Host "========================================" -ForegroundColor Cyan

if ($FailCount -eq 0) {
    Write-Host "All plugins built successfully!`n" -ForegroundColor Green
    exit 0
} else {
    Write-Host "Some plugins failed to build`n" -ForegroundColor Red
    exit 1
}
