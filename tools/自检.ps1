# 图书管理系统 一键自检脚本
#
# 用法（在项目根目录或任意位置都可以执行）：
#   powershell -ExecutionPolicy Bypass -File tools\自检.ps1
#   powershell -ExecutionPolicy Bypass -File tools\自检.ps1 -SkipBuild   # 跳过编译，只跑用例
#
# 做三件事：
#   1. 用与交付一致的方式编译全部源码（-std=c++11 -Wall -Wextra -static）；
#   2. 在 bin\selfcheck 下复制一份数据，逐条跑关键回归用例，不碰仓库里的 data\books.txt；
#   3. 打印 PASS/FAIL 汇总，有任何一条失败就以退出码 1 结束，方便交给别人或接自动化。
#
# 覆盖的用例编号与 tests\测试用例表.md 一一对应。

param(
    [switch]$SkipBuild
)

$ErrorActionPreference = 'Continue'

$root = Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)
$buildDir = Join-Path $root 'bin\selfcheck'
$exe = Join-Path $buildDir 'library-system.exe'
$utf8 = New-Object System.Text.UTF8Encoding($false)

$script:pass = 0
$script:fail = 0
$script:failList = @()

function Write-Text($path, $text) {
    [System.IO.File]::WriteAllText($path, $text, $utf8)
}

function Report($name, $ok, $detail) {
    if ($ok) {
        $script:pass++
        Write-Host ("  [PASS] {0}" -f $name) -ForegroundColor Green
    } else {
        $script:fail++
        $script:failList += $name
        Write-Host ("  [FAIL] {0}  -> {1}" -f $name, $detail) -ForegroundColor Red
    }
}

# ---------- 1. 编译 ----------
Write-Host ''
Write-Host '=== 1/3 编译 ===' -ForegroundColor Cyan

if ($SkipBuild) {
    Write-Host '  已按参数跳过编译，直接使用已有 exe' -ForegroundColor DarkGray
    if (-not (Test-Path $exe)) {
        Write-Host ('  找不到 {0}，无法继续' -f $exe) -ForegroundColor Red
        exit 1
    }
} else {
    $gppCandidates = @(
        'C:\Program Files\CodeBlocks\MinGW\bin\g++.exe',
        'C:\Program Files (x86)\CodeBlocks\MinGW\bin\g++.exe',
        'C:\MinGW\bin\g++.exe'
    )
    $gpp = $null
    foreach ($c in $gppCandidates) {
        if (Test-Path $c) { $gpp = $c; break }
    }
    if (-not $gpp) {
        $cmd = Get-Command g++ -ErrorAction SilentlyContinue
        if ($cmd) { $gpp = $cmd.Source }
    }
    if (-not $gpp) {
        Write-Host '  没找到 g++，请确认装了 Code::Blocks 自带编译器，或把 g++ 加进 PATH' -ForegroundColor Red
        exit 1
    }
    Write-Host ('  编译器：{0}' -f $gpp)

    New-Item -ItemType Directory -Force -Path $buildDir | Out-Null
    $tmpDir = Join-Path $buildDir 'tmp'
    New-Item -ItemType Directory -Force -Path $tmpDir | Out-Null
    $env:TMP = $tmpDir
    $env:TEMP = $tmpDir

    Push-Location $root
    & $gpp -std=c++11 -Wall -Wextra -static 'src/*.cpp' -o $exe 2>&1 | ForEach-Object { Write-Host ('  ' + $_) }
    $code = $LASTEXITCODE
    Pop-Location

    if ($code -ne 0) {
        Write-Host '  编译失败，后续用例无法执行' -ForegroundColor Red
        exit 1
    }
    Write-Host '  编译通过' -ForegroundColor Green
}

# ---------- 2. 用例 ----------
Write-Host ''
Write-Host '=== 2/3 回归用例 ===' -ForegroundColor Cyan

$fullData = @'
1001|C语言程序设计|谭浩强|清华大学出版社|45.00|0|0|0
1002|数据结构（C语言版）|严蔚敏|清华大学出版社|39.50|S001|1|2
1003|高等数学|同济大学|高等教育出版社|32.00|0|0|0
1004|算法导论|Thomas H. Cormen|机械工业出版社|128.00|S002|1|1
1005|计算机网络|谢希仁|电子工业出版社|55.00|0|0|0
1006|操作系统概念|Abraham Silberschatz|机械工业出版社|98.00|0|0|0
1007|数据库系统概论|王珊|高等教育出版社|42.00|S003|1|3
1008|线性代数|同济大学|高等教育出版社|24.50|0|0|0
1009|编译原理|张素琴|清华大学出版社|49.00|0|0|0
1010|人工智能：一种现代方法|Stuart Russell|人民邮电出版社|139.00|S004|1|1
1011|离散数学|屈婉玲|清华大学出版社|38.00|0|0|0
1012|软件工程|张海藩|人民邮电出版社|36.00|0|0|0
'@ -replace "`r`n", "`n"

# 跑一次程序：每个用例独立目录与数据副本，互不影响
function Invoke-Case($name, $dataText, $inputText) {
    $dir = Join-Path $buildDir $name
    New-Item -ItemType Directory -Force -Path (Join-Path $dir 'data') | Out-Null
    Copy-Item -LiteralPath $exe -Destination $dir -Force
    Write-Text (Join-Path $dir 'data\books.txt') $dataText
    Write-Text (Join-Path $dir 'in.txt') $inputText

    Push-Location $dir
    cmd /c "library-system.exe < in.txt > out.txt 2>&1" | Out-Null
    Pop-Location

    $outPath = Join-Path $dir 'out.txt'
    if (-not (Test-Path $outPath)) { return '' }
    return (Get-Content -LiteralPath $outPath -Raw -Encoding UTF8)
}

function Get-RecordLines($text) {
    if (-not $text) { return @() }
    # 输出里的记录行以 4 位编号开头
    return @($text -split "`n" | Where-Object { $_ -match '^\d{4}\s' })
}

# T36 空表排序
$o = Invoke-Case 'T36' '' "5`n1`n`n0`n`n0`n0`n"
Report 'T36 空表排序提示' ($o -match '图书馆里没有书，无法排序！') '没有出现"图书馆里没有书，无法排序！"'

# T37 只有一条记录
$oneLine = "1003|高等数学|同济大学|高等教育出版社|32.00|0|0|0`n"
$o = Invoke-Case 'T37' $oneLine "5`n1`n`n0`n`n0`n0`n"
$rec = Get-RecordLines $o
Report 'T37 单条记录提示' (($o -match '当前只有 1 条记录，无需排序') -and ($rec.Count -eq 1)) ('提示={0}，记录行数={1}' -f ($o -match '当前只有 1 条记录'), $rec.Count)

# T38 按价格排序后字段不串位
$o = Invoke-Case 'T38' $fullData "5`n2`n`n0`n`n0`n0`n"
$rec = Get-RecordLines $o
$firstOk = ($rec.Count -gt 0) -and ($rec[0] -match '^1008')
$lastOk = ($rec.Count -gt 0) -and ($rec[$rec.Count - 1] -match '^1010') -and ($rec[$rec.Count - 1] -match '139\.00') -and ($rec[$rec.Count - 1] -match '人工智能')
Report 'T38 价格升序且字段不串位' (($rec.Count -eq 12) -and $firstOk -and $lastOk) ('记录数={0}，首条为1008={1}，末条为1010且139.00配人工智能={2}' -f $rec.Count, $firstOk, $lastOk)

# T40 连续排两次结果一致
$o = Invoke-Case 'T40' $fullData "5`n2`n`n2`n`n0`n`n0`n0`n"
$rec = Get-RecordLines $o
$half = [int]($rec.Count / 2)
if ($half -gt 0) {
    $a = ($rec[0..($half - 1)]) -join '|'
    $b = ($rec[$half..($rec.Count - 1)]) -join '|'
    Report 'T40 重复排序幂等' (($rec.Count -eq 24) -and ($a -eq $b)) ('记录数={0}，两次结果一致={1}' -f $rec.Count, ($a -eq $b))
} else {
    Report 'T40 重复排序幂等' $false '没有取到记录行'
}

# T41 修改价格后回显整条记录
$o = Invoke-Case 'T41' $fullData "3`n1001`n4`n55.5`n`n0`n0`n"
Report 'T41 修改后回显' (($o -match '修改成功！修改后的图书信息如下：') -and ($o -match '55\.50')) '没有回显"修改成功"或新价格 55.50'

# T42 取消修改不误报成功
$o = Invoke-Case 'T42' $fullData "3`n1001`n0`n`n0`n0`n"
Report 'T42 取消不误报成功' (($o -match '已取消修改。') -and -not ($o -match '修改成功')) '取消后仍出现"修改成功"'

# T43 非法字段选项
$o = Invoke-Case 'T43' $fullData "3`n1001`n9`n`n0`n0`n"
Report 'T43 非法选项不误报成功' (($o -match '输入有误，修改取消！') -and -not ($o -match '修改成功')) '非法选项后仍出现"修改成功"'

# T45 排序→保存→重载后顺序保持（同一目录跑两次）
$dir = Join-Path $buildDir 'T45'
New-Item -ItemType Directory -Force -Path (Join-Path $dir 'data') | Out-Null
Copy-Item -LiteralPath $exe -Destination $dir -Force
Write-Text (Join-Path $dir 'data\books.txt') $fullData
Write-Text (Join-Path $dir 'in1.txt') "5`n2`n`n0`n`n9`n`n0`n"
Push-Location $dir
cmd /c "library-system.exe < in1.txt > out1.txt 2>&1" | Out-Null
Write-Text (Join-Path $dir 'in2.txt') "1`n4`n`n0`n`n0`n"
cmd /c "library-system.exe < in2.txt > out2.txt 2>&1" | Out-Null
Pop-Location
$o = Get-Content -LiteralPath (Join-Path $dir 'out2.txt') -Raw -Encoding UTF8
$rec = Get-RecordLines $o
$ok = ($rec.Count -eq 12) -and ($rec[0] -match '^1008') -and ($rec[$rec.Count - 1] -match '^1010')
Report 'T45 排序落盘重载顺序保持' $ok ('重载后记录数={0}，首条为1008={1}' -f $rec.Count, (($rec.Count -gt 0) -and ($rec[0] -match '^1008')))

# T46 修改价格后重新排序位置正确
# 注意：输出里前面还有修改回显的记录行，最后 12 行才是排序结果，只取这一段判断
$o = Invoke-Case 'T46' $fullData "3`n1001`n4`n9.9`n`n5`n2`n`n0`n`n0`n0`n"
$rec = Get-RecordLines $o
$tail = @()
if ($rec.Count -ge 12) { $tail = @($rec[($rec.Count - 12)..($rec.Count - 1)]) }
$ok = ($tail.Count -eq 12) -and ($tail[0] -match '^1001') -and ($tail[0] -match '9\.90')
Report 'T46 改价后重排位置正确' $ok ('排序结果首条是否为 1001 且价格 9.90：{0}' -f $ok)

# ---------- 3. 汇总 ----------
Write-Host ''
Write-Host '=== 3/3 结果 ===' -ForegroundColor Cyan
Write-Host ('  通过 {0} 条，失败 {1} 条' -f $script:pass, $script:fail)
if ($script:fail -gt 0) {
    Write-Host ('  未通过：{0}' -f ($script:failList -join '、')) -ForegroundColor Red
    Write-Host '  排查建议：先看 bin\selfcheck\<用例名>\out.txt 里程序的实际输出' -ForegroundColor Yellow
    exit 1
}
Write-Host '  全部通过，可以提交或打包' -ForegroundColor Green
exit 0
