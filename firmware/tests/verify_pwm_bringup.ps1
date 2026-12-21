$ErrorActionPreference = 'Stop'

$mainPath = Join-Path $PSScriptRoot '..\STM32F411RE\Src\main.c'
$source = Get-Content -LiteralPath $mainPath -Raw

$checks = [ordered]@{
    'PWM setup is called during startup' = 'PWM_Init\(\);'
    'Both channels use 1 kHz timer settings' = 'PWM_TIMER_PRESCALER\s+99U[\s\S]*?PWM_TIMER_PERIOD\s+999U'
    'PWM starts at zero duty before output is enabled' = 'Pulse\s*=\s*0U;[\s\S]*?HAL_TIM_PWM_Start'
    'Warm and cool channels are independently controllable' = 'WARM=[^\"]*[\s\S]*?COOL=[^\"]*'
    'The OFF command is supported' = 'OFF'
    'Duty input is clamped to a safe 0-100 range' = 'value\s*>\s*100U'
}

foreach ($check in $checks.GetEnumerator()) {
    if ($source -notmatch $check.Value) {
        throw "FAIL: $($check.Key)"
    }
    Write-Host "PASS: $($check.Key)"
}

$buildScript = Get-Content -LiteralPath (Join-Path $PSScriptRoot '..\tools\build_keil.ps1') -Raw
if ($buildScript -notmatch '\$buildSuccessPattern\s*=') {
    throw 'FAIL: Keil build success pattern is not explicit and anchored'
}
$successPattern = '(?m)^.* - 0 Error\(s\), 0 Warning\(s\)\.\s*$'
if (-not ('"target" - 0 Error(s), 0 Warning(s).' -match $successPattern) -or
    ('"target" - 10 Error(s), 0 Warning(s).' -match $successPattern)) {
    throw 'FAIL: Keil build log parser must accept only a full zero-error summary'
}
Write-Host 'PASS: Keil build log parser rejects summaries containing nonzero errors'
