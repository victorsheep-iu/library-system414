# 打包提交脚本
# 用途：一条命令生成可直接提交的压缩包，只包含 git 已跟踪的文件，自动排除 exe、bin、临时产物。
# 用法：powershell -ExecutionPolicy Bypass -File tools\打包.ps1
#       powershell -ExecutionPolicy Bypass -File tools\打包.ps1 -OutDir D:\提交 -Verify
# 参数：-OutDir 输出目录（默认为仓库上一级的 dist 目录）
#       -Verify 打包前先跑 tools\自检.ps1（20 条用例），未通过则中止打包
# 退出码：0 打包成功；1 打包失败或校验未通过

[CmdletBinding()]
param(
    [string]$OutDir = '',
    [switch]$Verify
)

$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8

$repo = Split-Path -Parent $PSScriptRoot
$git = 'C:\Git\cmd\git.exe'
if (-not (Test-Path $git)) { $git = (Get-Command git -ErrorAction SilentlyContinue).Source }
if (-not $git) { Write-Host '未找到 git，无法打包。'; exit 1 }
if ($OutDir -eq '') { $OutDir = Join-Path (Split-Path -Parent $repo) 'dist' }
if (-not (Test-Path $OutDir)) { New-Item -ItemType Directory -Path $OutDir -Force | Out-Null }

Write-Host '=== 1/4 检查工作区状态 ==='
$dirty = & $git -C $repo status --porcelain
if ($dirty) {
    Write-Host '  工作区存在未提交改动，以下文件不会进入压缩包：'
    $dirty | ForEach-Object { Write-Host "    $_" }
} else {
    Write-Host '  工作区干净，压缩包与当前提交完全一致'
}
$head = (& $git -C $repo rev-parse --short HEAD).Trim()
$subject = (& $git -C $repo log -1 --pretty=format:'%s').Trim()
Write-Host "  当前提交：$head $subject"

if ($Verify) {
    Write-Host ''
    Write-Host '=== 2/4 运行自检 ==='
    $selfcheck = Join-Path $repo 'tools\自检.ps1'
    if (-not (Test-Path $selfcheck)) { Write-Host '  未找到 tools\自检.ps1，跳过'; }
    else {
        & powershell -ExecutionPolicy Bypass -File $selfcheck | Out-Host
        if ($LASTEXITCODE -ne 0) { Write-Host '  自检未通过，中止打包。'; exit 1 }
        Write-Host '  自检通过'
    }
} else {
    Write-Host ''
    Write-Host '=== 2/4 跳过自检（加 -Verify 参数可在打包前跑 20 条用例）==='
}

Write-Host ''
Write-Host '=== 3/4 生成压缩包 ==='
$stamp = Get-Date -Format 'MMdd-HHmm'
$name = "library-system414-$head-$stamp"
$zip = Join-Path $OutDir "$name.zip"
if (Test-Path $zip) { Remove-Item $zip -Force }
& $git -C $repo archive --format=zip --prefix="$name/" -o $zip HEAD
if ($LASTEXITCODE -ne 0) { Write-Host '  git archive 失败'; exit 1 }

# 附一份提交清单，便于验收人核对版本
$manifest = Join-Path $env:TEMP "manifest-$stamp.txt"
$lines = @()
$lines += '库管理系统课程设计 —— 提交包清单'
$lines += ''
$lines += "生成时间：$(Get-Date -Format 'yyyy-MM-dd HH:mm:ss')"
$lines += "对应提交：$head"
$lines += "提交说明：$subject"
$lines += "打包方式：git archive HEAD（仅含已跟踪文件，不含 exe、bin 与临时产物）"
$lines += ''
$lines += '成员与提交次数：'
$stat = & $git -C $repo shortlog -sne HEAD
$lines += $stat
$lines += ''
$lines += '提交记录（最近 20 条）：'
$lines += (& $git -C $repo log -20 --pretty=format:'%h %ad %an %s' --date=short)
$lines += ''
$lines += '包内主要目录：src 源码、docs 文档、tests 测试用例、data 样例数据、tools 自检与打包脚本'
[IO.File]::WriteAllLines($manifest, $lines, (New-Object System.Text.UTF8Encoding($false)))

Add-Type -AssemblyName System.IO.Compression.FileSystem
$zipObj = [System.IO.Compression.ZipFile]::Open($zip, 'Update')
[System.IO.Compression.ZipFileExtensions]::CreateEntryFromFile($zipObj, $manifest, "$name/提交清单.txt") | Out-Null
$zipObj.Dispose()
Remove-Item $manifest -Force

Write-Host ''
Write-Host '=== 4/4 校验包内容 ==='
$zipObj = [System.IO.Compression.ZipFile]::OpenRead($zip)
$entries = $zipObj.Entries
$count = $entries.Count
$bad = $entries | Where-Object { $_.FullName -match '\.(exe|o|obj)$' -or $_.FullName -match '/bin/' -or $_.FullName -match '/\.git/' }
$hasSrc = ($entries | Where-Object { $_.FullName -match 'src/.*\.cpp$' }).Count
$hasDocs = ($entries | Where-Object { $_.FullName -match 'docs/.*\.(md|docx|pdf)$' }).Count
$zipObj.Dispose()

Write-Host "  文件条目数：$count"
Write-Host "  src 源码文件：$hasSrc 个"
Write-Host "  docs 文档文件：$hasDocs 个"
if ($bad) {
    Write-Host '  发现不应打包的文件：'
    $bad | ForEach-Object { Write-Host "    $($_.FullName)" }
    Write-Host '  打包失败'; exit 1
} else {
    Write-Host '  未包含 exe、中间文件、bin 目录或 .git 目录'
}
$size = [math]::Round((Get-Item $zip).Length / 1MB, 2)
Write-Host ''
Write-Host "压缩包：$zip"
Write-Host "大小：$size MB"
Write-Host '打包完成'
exit 0
