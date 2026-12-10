# Keil 命令行封装：供 Trae 任务调用，行为与 Keil 里按 F7 / 下载完全一致
# 用法: _keil-cli.ps1 -Action build|rebuild|clean|flash -Root "工程根目录"

param(
    [Parameter(Mandatory = $true)]
    [ValidateSet('build', 'rebuild', 'clean', 'flash')]
    [string]$Action,

    [Parameter(Mandatory = $true)]
    [string]$Root
)

$ErrorActionPreference = 'Stop'
$OutputEncoding = [Console]::OutputEncoding = New-Object System.Text.UTF8Encoding($false)

$uv = 'C:\Keil_v5\UV4\UV4.exe'
if (-not (Test-Path -LiteralPath $uv)) {
    $uv = @('C:\Keil_v5\UV4\UV4.exe', 'C:\Keil\UV4\UV4.exe') |
          Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
}
if (-not $uv -or -not (Test-Path -LiteralPath $uv)) {
    Write-Host "未找到 Keil UV4.exe"
    exit 4
}

$rootPath = [IO.Path]::GetFullPath($Root)

# 兼容两种入口：工程根目录，或直接是 Project 子目录
$projDir = Join-Path $rootPath 'Project'
$uvprojx = $null
if (Test-Path -LiteralPath $projDir) {
    $uvprojx = Get-ChildItem -LiteralPath $projDir -Filter '*.uvprojx' -File -ErrorAction SilentlyContinue | Select-Object -First 1
}
if (-not $uvprojx) {
    $uvprojx = Get-ChildItem -LiteralPath $rootPath -Filter '*.uvprojx' -File -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($uvprojx) { $projDir = $rootPath }
}
if (-not $uvprojx) {
    Write-Host "没有找到 .uvprojx：$rootPath"
    exit 3
}

$switch = switch ($Action) {
    'build'   { '-b' }
    'rebuild' { '-r' }
    'clean'   { '-c' }
    'flash'   { '-f' }
}

$log = Join-Path $projDir ("keil_" + $Action + ".log")
if (Test-Path -LiteralPath $log) { Remove-Item -LiteralPath $log -Force }

$actionName = @{ build = '构建'; rebuild = '重新构建'; clean = '清理'; flash = '烧录' }[$Action]
Write-Host "工程: $($uvprojx.Name)  动作: $actionName"

$p = Start-Process -FilePath $uv -ArgumentList @($switch, $uvprojx.FullName, '-j0', '-o', $log) -Wait -PassThru -WindowStyle Hidden

if (Test-Path -LiteralPath $log) {
    Get-Content -LiteralPath $log -Encoding Default | ForEach-Object { $_.TrimEnd() }
}

switch ($p.ExitCode) {
    0 { Write-Host "结果: 成功" }
    1 { Write-Host "结果: 有警告，无错误" }
    2 { Write-Host "结果: 失败，请看上面的日志" }
    3 { Write-Host "结果: 致命错误，工程无法打开" }
    default { Write-Host "结果: 退出码 $($p.ExitCode)" }
}

exit $p.ExitCode