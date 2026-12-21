# 验收演练脚本
# 用途：把 docs\10-验收前自检清单.md 的八项做成一条命令，输出 go / no-go 与待办清单。
# 用法：powershell -ExecutionPolicy Bypass -File tools\验收演练.ps1
#       powershell -ExecutionPolicy Bypass -File tools\验收演练.ps1 -SkipBuild
#
# 分级：
#   [阻断] 不通过则退出码 1，不能提交 —— 编译失败、回归用例失败、仓库数据被弄脏；
#   [提醒] 不通过只列出来，由对应责任人处理 —— 副本文件、提交达标、文档一致性、报告同版、视频。
#
# 不做任何写操作：只读仓库、跑已编译/新编译的 exe（输出都落在 bin 目录），不改动源码与数据。

param(
    [switch]$SkipBuild
)

$ErrorActionPreference = 'Continue'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8

$repo = Split-Path -Parent $PSScriptRoot
$git = 'C:\Git\cmd\git.exe'
if (-not (Test-Path $git)) { $git = (Get-Command git -ErrorAction SilentlyContinue).Source }
if (-not $git) { Write-Host '未找到 git'; exit 1 }

$script:blockFail = 0
$script:warnList = @()

function Section($n, $title, $level) {
    Write-Host ''
    Write-Host ("=== {0}. {1}  [{2}] ===" -f $n, $title, $level) -ForegroundColor Cyan
}
function Ok($msg) { Write-Host ("  PASS  {0}" -f $msg) -ForegroundColor Green }
function BlockFail($msg) {
    $script:blockFail++
    Write-Host ("  FAIL  {0}" -f $msg) -ForegroundColor Red
}
function Warn($msg) {
    $script:warnList += $msg
    Write-Host ("  TODO  {0}" -f $msg) -ForegroundColor Yellow
}

Write-Host ''
Write-Host '########## 验收演练 ##########'
Write-Host ("仓库：{0}" -f $repo)
Write-Host ("提交：{0} {1}" -f (& $git -C $repo rev-parse --short HEAD), (& $git -C $repo log -1 --pretty=format:'%s'))

# ---------- 1. 编译与回归 ----------
Section 1 '编译与 24 条回归' '阻断'
$selfcheck = Join-Path $PSScriptRoot '自检.ps1'
if (-not (Test-Path $selfcheck)) {
    BlockFail '找不到 tools\自检.ps1'
} else {
    $args = @('-ExecutionPolicy', 'Bypass', '-File', $selfcheck)
    if ($SkipBuild) { $args += '-SkipBuild' }
    & powershell @args | ForEach-Object { Write-Host ('    ' + $_) }
    if ($LASTEXITCODE -eq 0) { Ok '编译通过，24 条用例全部通过' } else { BlockFail '编译或回归用例未通过，见上面的 FAIL 行' }
}

# ---------- 2. 仓库数据有没有被弄脏 ----------
Section 2 '仓库数据未被改动' '阻断'
$dataDirty = & $git -C $repo status --porcelain -- data
if ($dataDirty) {
    BlockFail ("data 目录有改动：{0}" -f ($dataDirty -join '; '))
} else {
    Ok 'data\books.txt 没有被运行程序写脏'
}

# ---------- 3. 工作区是否干净 ----------
Section 3 '工作区是否干净' '提醒'
$dirty = & $git -C $repo status --porcelain
if ($dirty) {
    Warn ("有 {0} 个未提交改动，打包时会漏掉：{1}" -f @($dirty).Count, (($dirty | Select-Object -First 5) -join '; '))
} else {
    Ok '工作区干净，打包内容与当前提交一致'
}

# ---------- 4. 重复文件与位置错误的副本 ----------
Section 4 '重复文件与错位副本' '提醒'
$dupPaths = @(
    'query.cpp',
    'file.cpp',
    '测试用例表.md',
    'docs\开发日志.md',
    'docs\AI使用说明.md'
)
$found = @()
foreach ($p in $dupPaths) {
    if (Test-Path (Join-Path $repo $p)) { $found += $p }
}
if ($found) {
    Warn ('存在重复/错位文件 {0} 个：{1}；应并回正式位置后删除，由文件作者本人处理' -f $found.Count, ($found -join '、'))
} else {
    Ok '没有重复文件，正式位置唯一'
}

# ---------- 5. 文档编号完整性 ----------
Section 5 '文档编号与用例编号' '提醒'
$docNums = @()
Get-ChildItem (Join-Path $repo 'docs') -Filter '*.md' | ForEach-Object {
    if ($_.Name -match '^(\d{2})-') { $docNums += [int]$Matches[1] }
}
$docNums = $docNums | Sort-Object -Unique
$missing = @()
for ($i = 1; $i -le 11; $i++) { if ($docNums -notcontains $i) { $missing += $i } }
if ($missing.Count -eq 0) { Ok 'docs 下 01~11 编号连续' } else { Warn ('docs 缺少编号：{0}' -f (($missing | ForEach-Object { '{0:00}' -f $_ }) -join '、')) }

$caseFile = Join-Path $repo 'tests\测试用例表.md'
if (Test-Path $caseFile) {
    $ids = Select-String -Path $caseFile -Pattern '^\|\s*(T\d+)\s*\|' | ForEach-Object { $_.Matches[0].Groups[1].Value }
    $dupIds = $ids | Group-Object | Where-Object { $_.Count -gt 1 } | Select-Object -ExpandProperty Name
    if ($dupIds) { Warn ('tests\测试用例表.md 中编号重复：{0}' -f ($dupIds -join '、')) }
    else { Ok ("tests\测试用例表.md 共 {0} 条用例，编号无重复" -f $ids.Count) }
} else {
    Warn '找不到 tests\测试用例表.md'
}

# ---------- 6. 报告 docx 与 pdf 是否同版 ----------
Section 6 '报告 docx 与 pdf 同版' '提醒'
$docx = Join-Path $repo 'docs\课程设计报告.docx'
$pdf = Join-Path $repo 'docs\课程设计报告.pdf'
if ((Test-Path $docx) -and (Test-Path $pdf)) {
    $t1 = (Get-Item $docx).LastWriteTime
    $t2 = (Get-Item $pdf).LastWriteTime
    $gapMin = [math]::Abs(($t1 - $t2).TotalMinutes)
    $bytes = [IO.File]::ReadAllBytes($pdf)
    # Windows PowerShell 5.1 没有 Encoding.Latin1，用代码页 28591 取得逐字节映射
    $txt = [Text.Encoding]::GetEncoding(28591).GetString($bytes)
    $m = [regex]::Match($txt, '/Type\s*/Pages.{0,200}?/Count\s+(\d+)', 'Singleline')
    $pages = if ($m.Success) { $m.Groups[1].Value } else { '未知' }
    if ($gapMin -le 180) {
        Ok ("docx 与 pdf 修改时间相差 {0:N0} 分钟，pdf {1} 页" -f $gapMin, $pages)
    } else {
        Warn ("docx 与 pdf 修改时间相差 {0:N0} 分钟，可能不是同一版；pdf {1} 页，需要用 Word 重新导出" -f $gapMin, $pages)
    }
} else {
    Warn '缺少 docx 或 pdf'
}

# ---------- 7. 每人提交是否达标 ----------
Section 7 '每人提交是否达标' '提醒'
$statScript = Join-Path $PSScriptRoot '提交统计.ps1'
if (Test-Path $statScript) {
    $md = @(& powershell -ExecutionPolicy Bypass -File $statScript -Markdown)
    $md | ForEach-Object { Write-Host ('    ' + $_) }
    $bad = @($md | Where-Object { $_ -match '次数不足|日期只有' })
    if ($bad.Count -gt 0) {
        Warn ("上表有 {0} 个 git 身份未单独达标；同一人的旧账号需合并后判断（例如两个账号合计 12 次、3 天即已达标）" -f $bad.Count)
    } else {
        Ok '各个 git 身份均满足次数与日期要求'
    }
} else {
    Warn '找不到 tools\提交统计.ps1'
}

# ---------- 8. 讲解视频 ----------
Section 8 '讲解视频是否就位' '提醒'
$exts = @('.mp4', '.mkv', '.mov', '.avi')
$videos = @()
foreach ($dir in @($repo, (Join-Path $repo 'docs'), (Join-Path $repo 'video'))) {
    if (Test-Path $dir) {
        $videos += @(Get-ChildItem -LiteralPath $dir -File -ErrorAction SilentlyContinue | Where-Object { $exts -contains $_.Extension.ToLower() })
    }
}
if ($videos.Count -gt 0) {
    foreach ($v in $videos) { Ok ("找到视频 {0}（{1:N1} MB）" -f $v.Name, ($v.Length / 1MB)) }
    if (-not (Test-Path (Join-Path $repo 'docs\05-开发日志.md')) ) { Warn '日志文件缺失' }
} else {
    Warn '仓库里没有视频文件；课程要求 3~5 分钟讲解视频，录完放进 docs\ 或 video\ 并在开发日志补一条记录'
}

# ---------- 汇总 ----------
Write-Host ''
Write-Host '########## 结果 ##########'
if ($script:blockFail -eq 0) {
    Write-Host '  阻断项全部通过：可以提交或打包' -ForegroundColor Green
} else {
    Write-Host ("  阻断项失败 {0} 项：先修这些，不要提交" -f $script:blockFail) -ForegroundColor Red
}
if ($script:warnList.Count -gt 0) {
    Write-Host ("  提醒项待处理 {0} 项：" -f $script:warnList.Count) -ForegroundColor Yellow
    $i = 0
    foreach ($w in $script:warnList) { $i++; Write-Host ("    {0}. {1}" -f $i, $w) -ForegroundColor Yellow }
} else {
    Write-Host '  提醒项也全部通过' -ForegroundColor Green
}

if ($script:blockFail -gt 0) { exit 1 }
exit 0
