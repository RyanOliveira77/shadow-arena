# Run on Windows from the art branch, with Unreal closed.
[CmdletBinding()]
param(
    [Parameter(Mandatory=$true)][string]$Package,
    [ValidateSet("Guardiao","Duelista")][string]$Knight="Guardiao",
    [string]$Blender,
    [string]$UnrealEditor
)
$ErrorActionPreference="Stop"
$Root=(Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$Project=Join-Path $Root "ShadowReborn.uproject"
if (!(Test-Path -LiteralPath $Project -PathType Leaf)) { throw "ShadowReborn.uproject not found" }
if (Get-Process UnrealEditor,UnrealEditor-Cmd -ErrorAction SilentlyContinue) { throw "Close Unreal Editor before importing." }
if (!$Blender) {
    $Blender=Get-ChildItem -Path "$env:ProgramFiles\Blender Foundation\Blender 4.2*\blender.exe" -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty FullName
}
if (!$UnrealEditor) { $UnrealEditor="$env:ProgramFiles\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor-Cmd.exe" }
if (!$Blender -or !(Test-Path -LiteralPath $Blender -PathType Leaf)) { throw "Install Blender 4.2 LTS or specify -Blender full path." }
if (!(Test-Path -LiteralPath $UnrealEditor -PathType Leaf)) { throw "Specify -UnrealEditor path to UE 5.8 UnrealEditor-Cmd.exe." }
$Package=(Resolve-Path -LiteralPath $Package).Path
$Stage=Join-Path $Root "ContentInbox\rigged_heroes_v1"
$Receipt=Join-Path $Root "Saved\ContentPipeline\rigged_import_result.json"
if (Test-Path $Stage) { throw "Existing staging folder. Inspect and move it aside first: $Stage" }
if (Test-Path $Receipt) { throw "Existing import receipt. Inspect previous import first: $Receipt" }
$Work=Join-Path $Root ("Saved\ContentPipeline\RiggedInput_"+[guid]::NewGuid().ToString("N"))
if ((Get-Item -LiteralPath $Package).PSIsContainer) {
    $InputDir=$Package
} else {
    if ([IO.Path]::GetExtension($Package) -ne ".zip") { throw "Supply the rigged ZIP or extracted directory." }
    Expand-Archive -LiteralPath $Package -DestinationPath $Work
    $InputDir=Join-Path $Work "ShadowReborn_Rigged"
}
if (!(Test-Path -LiteralPath (Join-Path $InputDir "Cavaleiro\Cavaleiro_Base_Rig.glb"))) { throw "Wrong package directory." }
Push-Location $Root
try {
    & $Blender --background --python-exit-code 1 --python (Join-Path $PSScriptRoot "stage_rigged_heroes.py") -- $InputDir --knight $Knight
    if ($LASTEXITCODE -ne 0) { throw "Blender conversion failed; keep the partial staging folder for diagnosis." }
    if (!(Test-Path (Join-Path $Stage "manifest.json"))) { throw "Blender did not create a manifest." }
    $Script=Join-Path $PSScriptRoot "import_rigged_heroes_unreal.py"
    # Use the built-in editor-only Python plugin and legacy FBX import path.
    $Log=Join-Path $Root "Saved\ContentPipeline\RiggedImport.log"
    & $UnrealEditor $Project "-run=pythonscript" "-script=$Script" "-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities" "-ini:Engine:[ConsoleVariables]:Interchange.FeatureFlags.Import.FBX=0" "-unattended" "-nop4" "-abslog=$Log"
    if ($LASTEXITCODE -ne 0 -or !(Test-Path $Receipt)) { throw "Unreal import not confirmed. Inspect $Log; no catalog activation was made." }
    $Result=Get-Content -LiteralPath $Receipt -Raw | ConvertFrom-Json
    if ($Result.status -ne "imported_for_review" -or $Result.meshes -ne 5 -or $Result.animations -ne 65) { throw "Unexpected import receipt." }
    Write-Host "Imported 5 equipped heroes and 65 clips. Review catalog: $($Result.catalog)"
    Write-Host "Review in Editor before enabling VisualCatalog; no config or gameplay was changed."
} finally { Pop-Location }
