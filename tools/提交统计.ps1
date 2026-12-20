# 提交统计脚本
# 用途：从 git log 直接算出每位成员的提交次数与覆盖日期，输出可直接粘进 docs\04-小组分工与贡献表.md 的行。
# 用法：powershell -ExecutionPolicy Bypass -File tools\提交统计.ps1
#       powershell -ExecutionPolicy Bypass -File tools\提交统计.ps1 -Markdown   # 只输出表格行
#
# 判定口径（与课程要求一致）：
#   1. 按作者邮箱归并同一人的多个身份；
#   2. 次数 = 该邮箱下的提交数；
#   3. 覆盖日期 = 作者时间的自然日去重（git log 的 %ad，不是提交时间 %cd）；
#   4. 次数 >= 6 且日期 >= 3 判为已达标。
#
# 注意：若某人提交的 %ad 与 %cd 不在同一天，说明作者时间被回填过，脚本会单独列出提醒。

param(
    [switch]$Markdown
)

$ErrorActionPreference = 'Stop'
[Console]::OutputEncoding = [System.Text.Encoding]::UTF8

$repo = Split-Path -Parent $PSScriptRoot
$git = 'C:\Git\cmd\git.exe'
if (-not (Test-Path $git)) { $git = (Get-Command git -ErrorAction SilentlyContinue).Source }
if (-not $git) { Write-Host '未找到 git'; exit 1 }

# 取全量提交：哈希、作者名、作者邮箱、作者日期、提交日期
$raw = & $git -C $repo log --pretty=format:'%h|%an|%ae|%ad|%cd' --date=format:'%Y-%m-%d'
if (-not $raw) { Write-Host '没有取到提交记录'; exit 1 }

$records = foreach ($line in $raw) {
    $f = $line -split '\|'
    if ($f.Count -ge 5) {
        [pscustomobject]@{
            哈希 = $f[0]; 作者 = $f[1]; 邮箱 = $f[2]; 作者日期 = $f[3]; 提交日期 = $f[4]
        }
    }
}

# 按邮箱归并
$groups = $records | Group-Object 邮箱 | Sort-Object { ($_.Group.Count) } -Descending

$rows = foreach ($g in $groups) {
    $names = ($g.Group | Select-Object -ExpandProperty 作者 -Unique) -join ' / '
    $days = ($g.Group | Select-Object -ExpandProperty 作者日期 -Unique | Sort-Object)
    $n = $g.Count
    $d = $days.Count
    $status = if ($n -ge 6 -and $d -ge 3) { '已达标' } elseif ($n -ge 6) { "次数达标，日期只有 $d 天" } else { "次数不足（$n 次）" }
    [pscustomobject]@{
        作者 = $names
        邮箱 = $g.Name
        次数 = $n
        日期数 = $d
        日期 = ($days -join '、')
        状态 = $status
    }
}

if ($Markdown) {
    foreach ($r in $rows) {
        '| {0} | `{1}` | {2} | {3}（{4} 天） | {5} |' -f $r.作者, $r.邮箱, $r.次数, ($r.日期 -replace '^\d{4}-', '' -replace '、\d{4}-', '、'), $r.日期数, $r.状态
    }
    exit 0
}

Write-Host ''
Write-Host '=== 每人提交统计（作者时间口径）===' -ForegroundColor Cyan
$rows | Format-Table -AutoSize 作者, 次数, 日期数, 日期, 状态 | Out-String -Width 200 | Write-Host

Write-Host '=== 可直接粘贴的表格行 ===' -ForegroundColor Cyan
foreach ($r in $rows) {
    '| {0} | `{1}` | {2} | {3}（{4} 天） | {5} |' -f $r.作者, $r.邮箱, $r.次数, ($r.日期 -replace '^\d{4}-', '' -replace '、\d{4}-', '、'), $r.日期数, $r.状态 | Write-Host
}

# 作者时间与提交时间不一致的记录：用于发现日期回填
$skew = $records | Where-Object { $_.作者日期 -ne $_.提交日期 }
Write-Host ''
if ($skew) {
    Write-Host ('=== 作者时间与提交时间不一致的 {0} 条 ===' -f $skew.Count) -ForegroundColor Yellow
    foreach ($s in $skew) {
        Write-Host ('  {0}  {1}  作者日期 {2}  提交日期 {3}' -f $s.哈希, $s.作者, $s.作者日期, $s.提交日期)
    }
    Write-Host '  说明：%ad 由提交者本地设置决定，可被回填；若按提交时间核对，这些提交实际发生在"提交日期"当天。' -ForegroundColor DarkGray
} else {
    Write-Host '作者时间与提交时间全部一致，没有回填痕迹' -ForegroundColor Green
}

Write-Host ''
Write-Host ('合计提交 {0} 条，参与人数 {1} 人' -f $records.Count, $groups.Count)
exit 0
