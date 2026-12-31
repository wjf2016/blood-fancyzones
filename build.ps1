param(
    [switch]$SkipTests,
    [switch]$SkipInstaller
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path

# 1. 配置工具链（复用本机已有工具）
$bloodBin = "F:\编程开发\blood\toolchain\blood-0.0.28\bin"
$clangBin = "E:\Android\Sdk\ndk\28.2.13676358\toolchains\llvm\prebuilt\windows-x86_64\bin"
$lldBin   = "C:\Users\user\.rustup\toolchains\stable-x86_64-pc-windows-msvc\lib\rustlib\x86_64-pc-windows-msvc\bin\gcc-ld"
$nsisExe  = "C:\Users\user\AppData\Local\tauri\NSIS\makensis.exe"
$vcvars   = "C:\Program Files (x86)\Microsoft Visual Studio\2019\BuildTools\VC\Auxiliary\Build\vcvars64.bat"

$env:PATH = "$bloodBin;$clangBin;$lldBin;" + $env:PATH
$env:BLOOD_CC = "$clangBin\clang.exe"

# 2. 注入 MSVC / Windows SDK INCLUDE & LIB
$vcVarsOut = cmd /c "`"$vcvars`" >nul && set"
foreach ($line in $vcVarsOut) {
    if ($line -match '^(INCLUDE|LIB|LIBPATH|WindowsSdkDir|WindowsSDKVersion|VCToolsInstallDir)=(.*)$') {
        [Environment]::SetEnvironmentVariable($matches[1], $matches[2], 'Process')
    }
}

Push-Location $root
try {
    if (-not $SkipTests) {
        Write-Host "=== [1/3] 运行 Blood 核心单元测试 ===" -ForegroundColor Cyan
        blood test --format=compact
        if ($LASTEXITCODE -ne 0) { throw "blood test failed ($LASTEXITCODE)" }
    }

    Write-Host "=== [2/3] 编译 Release EXE ===" -ForegroundColor Cyan
    New-Item -ItemType Directory -Force -Path "$root\dist" | Out-Null
    $outExe = "$root\dist\BloodFancyZones.exe"
    blood build blood_fancyzones.main -o $outExe
    if ($LASTEXITCODE -ne 0) { throw "blood build failed ($LASTEXITCODE)" }
    $exeSize = (Get-Item $outExe).Length
    Write-Host ("构建成功: {0} ({1:N0} 字节, {2:N2} KB)" -f $outExe, $exeSize, ($exeSize / 1024)) -ForegroundColor Green

    if (-not $SkipInstaller) {
        Write-Host "=== [3/3] 打包 NSIS 安装程序 ===" -ForegroundColor Cyan
        & $nsisExe /INPUTCHARSET UTF8 "$root\installer\blood-fancyzones.nsi"
        if ($LASTEXITCODE -ne 0) { throw "makensis failed ($LASTEXITCODE)" }
        $setupExe = "$root\dist\BloodFancyZones-Setup-1.0.0.exe"
        if (Test-Path $setupExe) {
            $setupSize = (Get-Item $setupExe).Length
            Write-Host ("安装包生成成功: {0} ({1:N0} 字节, {2:N2} KB)" -f $setupExe, $setupSize, ($setupSize / 1024)) -ForegroundColor Green
        }
    }
} finally {
    Pop-Location
}
