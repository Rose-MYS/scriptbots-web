param([string]$Headless = (Join-Path $PSScriptRoot '../build/headless.exe'))
$ErrorActionPreference = 'Stop'
foreach ($mode in 'shared-baseline', 'shared-baseline-interventions') {
    $scriptArgs = @()
    if ($mode -like '*-interventions') { $scriptArgs += Join-Path $PSScriptRoot 'interventions/basic.txt' }
    foreach ($seed in 1..3) {
        $expected = @(Get-Content -LiteralPath (Join-Path $PSScriptRoot "$mode/seed-$seed.txt") -Encoding UTF8)
        $actual = @(& $Headless $seed 2000 200 @scriptArgs)
        if ($LASTEXITCODE -ne 0) { throw "headless failed for seed=$seed (exit $LASTEXITCODE)" }
        $failed = $false
        for ($i = 0; $i -lt [Math]::Max($expected.Count, $actual.Count); $i++) {
            if ($i -ge $expected.Count -or $i -ge $actual.Count -or $expected[$i] -cne $actual[$i]) {
                Write-Output "FAIL seed=$seed line=$($i + 1)"
                if ($i -lt $expected.Count) { Write-Output "- $($expected[$i])" }
                if ($i -lt $actual.Count) { Write-Output "+ $($actual[$i])" }
                $failed = $true
            }
        }
        if ($failed) { exit 1 }
        Write-Output "PASS $mode seed=$seed steps=2000 every=200"
    }
}
exit 0
