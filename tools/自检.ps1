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
#
# 共 20 条：前 9 条是修改与排序模块的关键回归（T36、T37、T38、T40、T41、T42、T43、T45、T46），
# 后 11 条（S01~S11）是全菜单冒烟，覆盖查询、删除、插入、借阅、归还、统计、保存，
# 用于确认任何成员改动本模块之外的功能代码后，其他功能没有被弄坏。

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

# T39 同价格记录顺序稳定（插入排序是稳定排序，同价保持插入先后）
# 注意：$fullData 经 -replace 后末尾没有换行，拼接新记录前必须补一个 "`n"，否则会和 1012 粘成一行
$t39Data = $fullData + "`n" + "1013|数据库原理|王珊|高等教育出版社|45.00|0|0|0"
$o = Invoke-Case 'T39' $t39Data "5`n2`n`n0`n`n0`n0`n"
$rec = @(Get-RecordLines $o)
$idx1001 = -1; $idx1013 = -1
for ($i = 0; $i -lt $rec.Count; $i++) {
    if ($rec[$i] -match '^1001\s') { $idx1001 = $i }
    if ($rec[$i] -match '^1013\s') { $idx1013 = $i }
}
$ok = ($rec.Count -eq 13) -and ($idx1001 -ge 0) -and ($idx1013 -eq ($idx1001 + 1))
Report 'T39 同价记录顺序稳定' $ok ('记录数={0}，1001位置={1}，1013位置={2}' -f $rec.Count, $idx1001, $idx1013)

# ---------- 全菜单冒烟：确认任何人的改动没有弄坏其他模块 ----------
# 以下用例按当前 src 的实际行为断言，覆盖查询、删除、插入、借阅、归还、统计、保存七个模块。
# 说明：这是"防止改坏"的冒烟，不是对文档承诺的验收；文档与实现的差距记录在 docs\11-合并后一致性核对表.md。

# S1 查询-按编号命中（按编号查询输出"找到图书："，不输出"共找到 N 本"）
$o = Invoke-Case 'S01' $fullData "1`n1`n1001`n`n0`n`n0`n0`n"
$rec = @(Get-RecordLines $o)
$c1 = $o -match '找到图书'
$c2 = ($rec.Count -eq 1)
$c3 = ($rec.Count -ge 1) -and ($rec[0] -match '^1001')
$c4 = ($rec.Count -ge 1) -and ($rec[0] -match 'C语言程序设计')
Report 'S01 查询按编号命中 1001' ($c1 -and $c2 -and $c3 -and $c4) ('提示={0} 记录数={1} 编号={2} 书名={3}' -f $c1, $rec.Count, $c3, $c4)

# S2 查询-按书名部分匹配（"数据"应命中 2 本）
$o = Invoke-Case 'S02' $fullData "1`n2`n数据`n`n0`n`n0`n0`n"
$rec = Get-RecordLines $o
Report 'S02 查询按书名部分匹配' (($o -match '共找到 2 本图书') -and ($rec.Count -eq 2)) ('记录数={0}' -f $rec.Count)

# S3 查询-全部（查询全部只打印记录，不输出计数）
$o = Invoke-Case 'S03' $fullData "1`n4`n`n0`n`n0`n0`n"
$rec = Get-RecordLines $o
$okLast = ($rec.Count -eq 12) -and ($rec[$rec.Count - 1] -match '^1012') -and ($o -match '人工智能')
Report 'S03 查询全部返回 12 条' (($rec.Count -eq 12) -and ($rec[0] -match '^1001') -and $okLast) ('记录数={0}' -f $rec.Count)

# S4 查询-不存在
$o = Invoke-Case 'S04' $fullData "1`n1`n9999`n`n0`n`n0`n0`n"
Report 'S04 查询不存在给出提示' ($o -match '没有这本书') '没有出现"没有这本书"'

# S5 删除-已借出被拒，且不影响其他记录
$o = Invoke-Case 'S05' $fullData "2`n1002`n`n0`n0`n"
Report 'S05 删除已借出被拒' ($o -match '请先归还再删除') '没有出现"请先归还再删除"'

# S6 插入-重复编号被拒
$o = Invoke-Case 'S06' $fullData "4`n1001`n`n0`n0`n"
Report 'S06 插入重复编号被拒' ($o -match '已经有这本书了') '没有出现"已经有这本书了"'

# S7 借阅-成功后状态变为已借出
$o = Invoke-Case 'S07' $fullData "6`n1003`nS999`n`n0`n0`n"
Report 'S07 借阅成功并回显' (($o -match '借书成功') -and ($o -match 'S999') -and ($o -match '已借出')) '借阅成功提示或借书人/状态不正确'

# S8 借阅-借书人编号为空被拒（对应 T35 的实际行为）
$o = Invoke-Case 'S08' $fullData "6`n1003`n`n`n0`n0`n"
Report 'S08 空借书人编号被拒' ($o -match '无借书人编号，无法借阅') '没有出现"无借书人编号，无法借阅"'

# S9 归还-未借出被拒
$o = Invoke-Case 'S09' $fullData "7`n1003`n`n0`n0`n"
Report 'S09 归还未借出被拒' ($o -match '该书未被借出，无需归还') '没有出现"该书未被借出，无需归还"'

# S10 统计-四项总体数值与借出率
$o = Invoke-Case 'S10' $fullData "8`n`n0`n0`n"
$okTotal = $o -match '藏书总数：\s*12 本'
$okIn = $o -match '在馆图书：\s*8 本'
$okOut = $o -match '已借出图书：\s*4 本'
$okRate = $o -match '33\.3%'
Report 'S10 统计报表数值' ($okTotal -and $okIn -and $okOut -and $okRate) ('总数12={0} 在馆8={1} 借出4={2} 借出率33.3%={3}' -f $okTotal, $okIn, $okOut, $okRate)

# S11 保存-写入 12 条且文件行数一致
$dir = Join-Path $buildDir 'S11'
New-Item -ItemType Directory -Force -Path (Join-Path $dir 'data') | Out-Null
Copy-Item -LiteralPath $exe -Destination $dir -Force
Write-Text (Join-Path $dir 'data\books.txt') $fullData
Write-Text (Join-Path $dir 'in.txt') "9`n`n0`n0`n"
Push-Location $dir
cmd /c "library-system.exe < in.txt > out.txt 2>&1" | Out-Null
Pop-Location
$o = Get-Content -LiteralPath (Join-Path $dir 'out.txt') -Raw -Encoding UTF8
$savedLines = @((Get-Content -LiteralPath (Join-Path $dir 'data\books.txt') -Encoding UTF8) | Where-Object { $_.Trim() -ne '' })
Report 'S11 保存后文件仍为 12 条' (($o -match '保存成功') -and ($savedLines.Count -eq 12)) ('保存提示={0}，文件行数={1}' -f ($o -match '保存成功'), $savedLines.Count)

# S12 按作者查询英文小写 thomas（不区分大小写，对应 T36）
$o = Invoke-Case 'S12' $fullData "1`n3`nthomas`n`n0`n`n0`n0`n"
$rec = @(Get-RecordLines $o)
Report 'S12 按作者小写 thomas 命中' (($o -match '共找到 1 本图书') -and ($rec.Count -eq 1) -and ($rec[0] -match '算法导论')) ('记录数={0}' -f $rec.Count)

# S13 按书名空输入被拦截（对应 T37）
$o = Invoke-Case 'S13' $fullData "1`n2`n`n`n0`n`n0`n0`n"
$rec = @(Get-RecordLines $o)
Report 'S13 书名空输入被拦截' (($o -match '输入不能为空，已取消查询') -and ($rec.Count -eq 0)) ('提示={0} 记录数={1}' -f ($o -match '输入不能为空'), $rec.Count)

# S14 按书名全角括号部分匹配（对应 T38）
$o = Invoke-Case 'S14' $fullData "1`n2`n（C语言版）`n`n0`n`n0`n0`n"
$rec = @(Get-RecordLines $o)
Report 'S14 全角括号部分匹配' (($o -match '共找到 1 本图书') -and ($rec.Count -eq 1) -and ($rec[0] -match '数据结构')) ('记录数={0}' -f $rec.Count)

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
