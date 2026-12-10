<#
  Keil 四任务一键部署（Trae / VS Code）
  生成：
    <工程根目录>\_keil-cli.ps1
    <工程根目录>\.vscode\tasks.json

  任务：
    Keil 构建 / Keil 重新构建 / Keil 清理 / Keil 烧录
  烧录走 Keil 工程里已配置的调试器（本项目为 J-Link），与 Keil 里点“下载”完全一致。

  用法（在工程根目录执行）：
    powershell -NoProfile -ExecutionPolicy Bypass -File .\Deploy-KeilTasks.ps1

  可选参数：
    -Root <目录>      指定工程根目录（默认脚本所在目录）
    -SkipBuildCheck   跳过部署后的构建验证
#>
param(
    [string]$Root = $PSScriptRoot,
    [switch]$SkipBuildCheck
)

$ErrorActionPreference = 'Stop'
$OutputEncoding = [Console]::OutputEncoding = New-Object System.Text.UTF8Encoding($false)

if (-not $Root) { $Root = (Get-Location).Path }

# ---------- 1. 校验工程结构 ----------
$Root = [IO.Path]::GetFullPath($Root)
$projDir = Join-Path $Root 'Project'
$uvprojx = $null
if (Test-Path -LiteralPath $projDir) {
    $uvprojx = Get-ChildItem -LiteralPath $projDir -Filter '*.uvprojx' -File -ErrorAction SilentlyContinue | Select-Object -First 1
}
if (-not $uvprojx) {
    $uvprojx = Get-ChildItem -LiteralPath $Root -Filter '*.uvprojx' -File -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($uvprojx) { $projDir = $Root }
}
if (-not $uvprojx) {
    Write-Host "未找到 .uvprojx：$Root" -ForegroundColor Red
    Write-Host "请把本脚本放到工程根目录（含 Project 子目录的那层）后重试。" -ForegroundColor Yellow
    exit 3
}
Write-Host "工程: $($uvprojx.FullName)" -ForegroundColor Cyan

# ---------- 2. 查找 Keil UV4.exe ----------
function Find-Uv4 {
    if ($env:KEIL_UV4 -and (Test-Path -LiteralPath $env:KEIL_UV4)) { return $env:KEIL_UV4 }

    $drives = @()
    try {
        $drives = Get-CimInstance Win32_LogicalDisk -Filter "DriveType=3" -ErrorAction Stop | ForEach-Object { $_.DeviceID + '\' }
    } catch {
        $drives = @('C:\')
    }

    foreach ($d in $drives) {
        foreach ($n in @('Keil_v5', 'Keil', 'KeilMDK', 'Program Files\Keil_v5', 'Program Files (x86)\Keil_v5')) {
            $u = Join-Path $d "$n\UV4\UV4.exe"
            if (Test-Path -LiteralPath $u) { return $u }
        }
    }

    foreach ($k in @('HKLM:\SOFTWARE\WOW6432Node\Keil\Products\MDK',
                     'HKLM:\SOFTWARE\Keil\Products\MDK',
                     'HKCU:\SOFTWARE\Keil\Products\MDK')) {
        try {
            $p = (Get-ItemProperty -Path $k -ErrorAction Stop).Path
            if ($p) {
                $u = Join-Path $p 'UV4\UV4.exe'
                if (Test-Path -LiteralPath $u) { return $u }
            }
        } catch { }
    }
    return $null
}

$uv4 = Find-Uv4
if (-not $uv4) {
    Write-Host "未找到 Keil UV4.exe。" -ForegroundColor Red
    Write-Host "请安装 MDK，或设置环境变量 KEIL_UV4 指向 ...\UV4\UV4.exe 后重试。" -ForegroundColor Yellow
    exit 4
}
Write-Host "Keil: $uv4" -ForegroundColor Cyan

# ---------- 3. 检查 J-Link 与当前调试器 ----------
$jlink = @('C:\Program Files\SEGGER\JLink\JLink.exe',
           'C:\Program Files (x86)\SEGGER\JLink\JLink.exe') |
         Where-Object { Test-Path -LiteralPath $_ } | Select-Object -First 1
if ($jlink) {
    Write-Host "J-Link: $jlink" -ForegroundColor Cyan
} else {
    Write-Host "未发现 SEGGER J-Link 安装（烧录仍由 Keil 通过其内置 Segger 驱动调用）" -ForegroundColor Yellow
}

$uvoptx = Get-ChildItem -LiteralPath $projDir -Filter '*.uvoptx' -File -ErrorAction SilentlyContinue | Select-Object -First 1
$pMon = ''
if ($uvoptx) {
    $raw = Get-Content -LiteralPath $uvoptx.FullName -Raw
    if ($raw -match '<pMon>([^<]*)</pMon>') { $pMon = $Matches[1] }
}
if ($pMon -match 'JL2CM3') {
    Write-Host "调试器: J-Link（烧录将通过 J-Link 执行）" -ForegroundColor Green
} else {
    Write-Host "调试器当前不是 J-Link（pMon='$pMon'）。" -ForegroundColor Yellow
    Write-Host "请先在 Keil: Options for Target -> Debug 中选择 J-LINK / J-TRACE Cortex，再使用烧录任务。" -ForegroundColor Yellow
}

# ---------- 4. 生成 _keil-cli.ps1 ----------
$helper = @'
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

$uv = '__UV4__'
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
'@

$helperPath = Join-Path $Root '_keil-cli.ps1'
$helperText = $helper.Replace('__UV4__', $uv4)
[IO.File]::WriteAllText($helperPath, $helperText, (New-Object System.Text.UTF8Encoding($true)))
Write-Host "已生成: $helperPath" -ForegroundColor Green

# ---------- 5. 生成 .vscode/tasks.json ----------
$tasksJson = @'
{
  "version": "2.0.0",
  "tasks": [
    {
      "label": "Keil 构建",
      "type": "shell",
      "command": "powershell.exe",
      "args": [
        "-NoProfile",
        "-ExecutionPolicy",
        "Bypass",
        "-File",
        ".\\_keil-cli.ps1",
        "-Action",
        "build",
        "-Root",
        "."
      ],
      "options": { "cwd": "${workspaceFolder}" },
      "presentation": { "reveal": "always", "clear": true, "panel": "shared" },
      "problemMatcher": [],
      "group": { "kind": "build", "isDefault": true }
    },
    {
      "label": "Keil 重新构建",
      "type": "shell",
      "command": "powershell.exe",
      "args": [
        "-NoProfile",
        "-ExecutionPolicy",
        "Bypass",
        "-File",
        ".\\_keil-cli.ps1",
        "-Action",
        "rebuild",
        "-Root",
        "."
      ],
      "options": { "cwd": "${workspaceFolder}" },
      "presentation": { "reveal": "always", "clear": true, "panel": "shared" },
      "problemMatcher": [],
      "group": "build"
    },
    {
      "label": "Keil 清理",
      "type": "shell",
      "command": "powershell.exe",
      "args": [
        "-NoProfile",
        "-ExecutionPolicy",
        "Bypass",
        "-File",
        ".\\_keil-cli.ps1",
        "-Action",
        "clean",
        "-Root",
        "."
      ],
      "options": { "cwd": "${workspaceFolder}" },
      "presentation": { "reveal": "always", "clear": true, "panel": "shared" },
      "problemMatcher": [],
      "group": "build"
    },
    {
      "label": "Keil 烧录",
      "type": "shell",
      "command": "powershell.exe",
      "args": [
        "-NoProfile",
        "-ExecutionPolicy",
        "Bypass",
        "-File",
        ".\\_keil-cli.ps1",
        "-Action",
        "flash",
        "-Root",
        "."
      ],
      "options": { "cwd": "${workspaceFolder}" },
      "presentation": { "reveal": "always", "clear": true, "panel": "shared" },
      "problemMatcher": [],
      "dependsOn": "Keil 构建"
    }
  ]
}
'@

$vscodeDir = Join-Path $Root '.vscode'
if (-not (Test-Path -LiteralPath $vscodeDir)) {
    New-Item -ItemType Directory -Path $vscodeDir | Out-Null
}
$tasksPath = Join-Path $vscodeDir 'tasks.json'
if (Test-Path -LiteralPath $tasksPath) {
    $bak = "$tasksPath.bak_" + (Get-Date -Format 'yyyyMMddHHmmss')
    Copy-Item -LiteralPath $tasksPath -Destination $bak
    Write-Host "已备份原 tasks.json -> $bak" -ForegroundColor Yellow
}
[IO.File]::WriteAllText($tasksPath, $tasksJson, (New-Object System.Text.UTF8Encoding($false)))
Write-Host "已生成: $tasksPath" -ForegroundColor Green

# ---------- 6. 构建验证 ----------
if (-not $SkipBuildCheck) {
    Write-Host "`n开始验证构建..." -ForegroundColor Cyan
    & powershell.exe -NoProfile -ExecutionPolicy Bypass -File $helperPath -Action build -Root $Root
    if ($LASTEXITCODE -ne 0) {
        Write-Host "构建验证失败，请检查上面的日志。" -ForegroundColor Red
        exit $LASTEXITCODE
    }
}

Write-Host "`n完成。在 Trae 中执行 Tasks: Run Task，即可看到 4 个 Keil 任务。" -ForegroundColor Green
