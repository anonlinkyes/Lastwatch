# Bake the original dimension-preserving prop models once from the UE editor module.
[CmdletBinding()]
param([string]$EngineRoot=(Join-Path $HOME 'Epic Games\UE_5.9'))
$ErrorActionPreference='Stop'
$root=Split-Path -Parent $PSScriptRoot
$project=(Resolve-Path -LiteralPath (Join-Path $root 'Lastwatch.uproject')).Path
$engine=(Resolve-Path -LiteralPath (Join-Path $EngineRoot 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe')).Path
$stamp=Get-Date -Format 'yyyyMMdd-HHmmss-fff'
$folder=Join-Path $root "Saved\Checks\Carvings-$stamp"
New-Item -ItemType Directory -Path $folder | Out-Null
$log=Join-Path $folder 'Bake.log'
$flags=@("""$project""",'-WatchBakeShapes','-NoSteam','-NoLiveCoding','-unattended','-nop4','-NoCrashDialog',
    '-NoLoadingScreen','-NoPause','-RenderOffScreen','-NoRestoreOpenAssetTabs','-nosound','-nosplash','-NoStartupMovies',
    '-NoLogTimes','-ForceLogFlush','-NoSync','-corelimit=10','-ExecCmds="Automation RunTests Lastwatch.Workshop.BakeShapes;SoftQuit"',
    "-ReportExportPath=""$folder\Report""","-abslog=""$log""")
$process=Start-Process -FilePath $engine -WorkingDirectory $root -ArgumentList $flags -WindowStyle Hidden -PassThru
if(!$process.WaitForExit(450000)) { throw "Shape bake timed out. Check $log" }
Select-String -LiteralPath $log -Pattern 'LASTWATCH WORKSHOP|: Error:|Fatal error:|Ensure condition failed' | Select-Object -First 20 | ForEach-Object { $_.Line }
if($process.ExitCode -ne 0) { throw "Shape bake failed. See $log" }
$result=Get-Content -LiteralPath (Join-Path $folder 'Report\index.json') -Raw | ConvertFrom-Json
if($result.succeeded -ne 1 -or $result.failed -ne 0) { throw "Check the asset build in $log" }
$names=@('Planed','Forged','Sewn','StaveX','StaveY','StaveZ','SheetX','SheetY','SheetZ','Turned',
    'Skull','Mandible','Caul','Belly','OilCoat','WardenMask','Breastplate','Pauldron','Boot','Gauntlet',
    'Rib','LongBone','Tooth','Tusk','Claw','Horn','Tendon','Bandage','Scale','Fringe',
    'GlovePalm','Finger','FingerPad','Forearm','WristCuff','ThumbWeb',
    'KeeperFace','HairCap','FeltHat','KeeperCoat','Wrap','Pack','FieldBoot','Lock','Smock','Trouser','Roll','HoodTail',
    'FoxHead','FoxCup','FoxBrush','FoxPaw')
foreach($base in $names) {
    $target=Join-Path $root "Content\Art\Morning\SM_$base.uasset"
    if(!(Test-Path $target -PathType Leaf)) {throw "Missing $target"}
}
"PASS $($names.Count) models in $folder"
