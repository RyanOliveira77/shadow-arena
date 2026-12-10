param(
    [string]$EngineRoot = "$env:USERPROFILE\Epic Games\UE_5.8",
    [switch]$SkipTests,
    [switch]$IncludePython
)
$ErrorActionPreference = 'Stop'
$Root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$Project = Join-Path $Root 'ShadowReborn.uproject'
$Build = Join-Path $EngineRoot 'Engine\Build\BatchFiles\Build.bat'
$Editor = Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
if (!(Test-Path $Project) -or !(Test-Path $Build)) {
    throw "Projeto ou Build.bat ausente. Confira -EngineRoot."
}
if (Get-Process UnrealEditor -ErrorAction SilentlyContinue) {
    throw "Feche UnrealEditor antes da compilacao."
}
$Logs = Join-Path $Root ('Saved\Validation\' + (Get-Date -Format 'yyyyMMdd-HHmmss-fff'))
New-Item -ItemType Directory -Path $Logs -Force | Out-Null
$BuildLog = Join-Path $Logs 'Build.log'
if ($IncludePython) {
    Push-Location $Root
    try {
        & python -m unittest discover -s backend -p 'test_*.py' -v 2>&1 | Tee-Object -FilePath (Join-Path $Logs 'BackendTests.log')
        if ($LASTEXITCODE -ne 0) { throw 'Testes Python do backend falharam.' }
        & python -m unittest discover -s scripts -p 'test_content_pipeline.py' -v 2>&1 | Tee-Object -FilePath (Join-Path $Logs 'ContentTests.log')
        if ($LASTEXITCODE -ne 0) { throw 'Testes Python de conteudo falharam.' }
    } finally { Pop-Location }
}
Write-Host "Compilando $Project"
& $Build ShadowRebornEditor Win64 Development "-Project=$Project" -WaitMutex 2>&1 | Tee-Object -FilePath $BuildLog
if ($LASTEXITCODE -ne 0) { throw "Compilacao falhou. Log: $BuildLog" }
if ($SkipTests) { Write-Host "Compilacao concluida; testes ignorados."; exit 0 }
if (!(Test-Path $Editor)) { throw "UnrealEditor-Cmd.exe ausente." }
$TestLog = Join-Path $Logs 'Automation.log'
$Report = Join-Path $Logs 'AutomationReport'
& $Editor $Project -unattended -nop4 -nosplash -nullrhi -nosound "-ExecCmds=Automation RunTests ShadowReborn.Rules" "-TestExit=Automation Test Queue Empty" "-ReportExportPath=$Report" "-abslog=$TestLog"
$Code = $LASTEXITCODE
if ($Code -ne 0) { throw "Editor de testes terminou com codigo $Code. Log: $TestLog" }
$Index = Join-Path $Report 'index.json'
if (!(Test-Path $Index)) { throw "Relatorio nao encontrado. Testes nao confirmados." }
$Results = Get-Content $Index -Raw | ConvertFrom-Json
$Tests = @($Results.tests | Where-Object { $_.fullTestPath -like 'ShadowReborn.Rules.*' })
$Required = @('Zone','Progression','Loot','RoomCode','CombatFreedom','InventoryLayout','Feedback','HitResolution','VisualTiming','VisualTransitions','InventoryIdentity','DodgeDirection','BotSteering','MenuPresentation','MatchConfirmation','OfflineMenuLayout','KnightKit')
foreach ($Name in $Required) {
    if (!($Tests | Where-Object { $_.fullTestPath -eq "ShadowReborn.Rules.$Name" })) {
        throw "Teste obrigatorio ausente: $Name"
    }
}
$Failed = @($Tests | Where-Object { $_.state -ne 'Success' })
if ($Failed.Count -gt 0) {
    $Failed | Select-Object fullTestPath,state | Format-Table
    throw "Um ou mais testes nao passaram."
}
Write-Host "Compilacao e $($Tests.Count) testes de regras confirmados. Gameplay LAN ainda exige teste manual."
