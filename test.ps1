$ErrorActionPreference = 'Stop'
$exe = Join-Path $PSScriptRoot 'college.exe'
$folder = Join-Path ([IO.Path]::GetTempPath()) ('college-test-' + [guid]::NewGuid())
New-Item -ItemType Directory -Path $folder | Out-Null
$db = Join-Path $folder 'test.db'
function Run([string[]]$lines) {
    $result = ($lines -join "`n") | & $exe $db 2>&1
    if ($LASTEXITCODE -ne 0) { throw "Application failed: $result" }
    return ($result -join "`n")
}
function Check([string]$text, [string]$expected) {
    if (!$text.Contains($expected)) { throw "Missing expected output: $expected`n$text" }
}
$out = Run @('admin','Test Admin','secret','1','admin','secret',
    '1','1','S1','Alice Smith','CS','studentpass','1234567890','1','10000','2000','3000','4000','0',
    '3','1','S1','1','10001','2500','3','missing','3','S1','0',
    '4','1','S1','1','101','80','70','60','50','40','90','85','95','0',
    '2','1','E1','Bob Jones','CS','staffpass','Lecturer','100000',
    '2','E1','2026-12','100000','10000','5000','5000','0',
    '2','E1','2026-12','4','2','2026-11','4','2','2026-12','0','0','0')
Check $out 'Enter an integer from 1 to 10000.'
Check $out 'Transaction 1'
Check $out 'Bus=7500'
Check $out 'Record not found.'
Check $out 'Enter an integer from 0 to 100.'
Check $out 'Salary already paid for this month.'
Check $out 'Total matching salary payments: 0 cents'
Check $out 'Total matching salary payments: 110000 cents'
$out = Run @('3','S1','wrong','3','S1','studentpass','1','2','3','0','2','E1','staffpass','1','2','0','0')
Check $out 'Invalid credentials'
Check $out 'Backlogs 1'
Check $out 'Transaction 1'
Check $out 'Total=16500'
Check $out 'Net 110000 cents'
$out = Run @('1','admin','secret','1','2','S1','2','S2','3','S2','1','0','0','3','S2','studentpass','0')
Check $out 'Archived; history retained'
Check $out 'Invalid credentials'
$out = Run @('1','admin','secret','1','2','S2','7','0','0','3','S2','studentpass','1','2','0','0')
Check $out 'Student S2 | semester 1'
Check $out 'student S2'
Write-Host 'PASS: persistence, roles, invalid login, fees, overpayment, missing IDs, marks bounds, backlogs, salary duplicates, monthly totals, ID migration, archive and restore.'
Write-Host "Test database retained at $db"
