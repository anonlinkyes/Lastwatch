# Package a finished Lastwatch Windows stage. No game or installer is started.
[CmdletBinding()]
param(
    [Parameter(Mandatory)][string]$Folder,
    [Parameter(Mandatory)][ValidatePattern('^[A-Za-z0-9][A-Za-z0-9_-]{0,79}$')][string]$Name,
    [Parameter(Mandatory)][string]$Readme,
    [switch]$RequireCoop
)
Set-StrictMode -Version Latest
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.IO.Compression
Add-Type -AssemblyName System.IO.Compression.FileSystem

function Assert-OrdinaryPath([System.IO.FileSystemInfo]$Item) {
    if ($Item.Attributes -band [System.IO.FileAttributes]::ReparsePoint) {
        throw "Links and junctions are not supported: $($Item.FullName)"
    }
}

$root = Split-Path -Parent $PSScriptRoot
$stage = Get-Item -LiteralPath $Folder
$instructions = Get-Item -LiteralPath $Readme
Assert-OrdinaryPath $stage
Assert-OrdinaryPath $instructions
if (!$stage.PSIsContainer -or $stage.Name -ne 'Windows') { throw 'Point -Folder at the staged Windows directory.' }
if ($instructions.PSIsContainer -or $instructions.Extension -notin '.txt','.md' -or !$instructions.Length) {
    throw 'A non-empty .txt or .md README is required.'
}
if ($Name -match '^(CON|PRN|NUL|AUX|COM[0-9]|LPT[0-9])$' -or $Name -match '[^A-Za-z0-9_-]') {
    throw 'Invalid Windows archive name.'
}
foreach ($directory in 'Builds','Saved','Saved\Checks') {
    $dir = [System.IO.Directory]::CreateDirectory((Join-Path $root $directory))
    Assert-OrdinaryPath $dir
}
$archive = Join-Path $root "Builds\$Name.zip"
$temporary = "$archive.partial"
$check = Join-Path $root "Saved\Checks\$Name"
foreach ($destination in $archive,$temporary,$check) {
    if (Test-Path -LiteralPath $destination) { throw "Refusing to overwrite $destination" }
}

# Default deny. Never traverse save games, logs, config or build metadata.
# Only the named bootstrap, game, cooked assets and staged runtime files ship.
$allowed = @(
    '^Lastwatch\.exe$'
    '^NOTICES\.txt$'
    '^Lastwatch/Binaries/Win64/Lastwatch(?:-Win64-(?:Shipping|Development|Test))?\.exe$'
    '^Lastwatch/Binaries/Win64/(?:[\w.-]+/)*[\w.-]+\.dll$'
    '^Lastwatch/Content/Paks/(?:global|Lastwatch-Windows)\.(?:pak|utoc|ucas)$'
    '^Engine/Binaries/ThirdParty/(?:[\w.-]+/)+[\w.-]+\.dll$'
    '^Engine/Plugins/(?:[\w.-]+/)+Binaries/(?:[\w.-]+/)*[\w.-]+\.dll$'
    '^Engine/Binaries/ThirdParty/Vulkan/Win64/VkLayer_[\w.-]+\.json$'
    '^Engine/Content/(?:Renderer/TessellationTable\.bin|Slate/Cursor/invisible\.cur)$'
    '^Engine/Extras/Redist/(?:en-us/)?(?:vc_redist\.x64|UEPrereqSetup_x64|UE4PrereqSetup_x64)\.exe$'
    '^(?:Lastwatch/Binaries/Win64/)?steam_appid\.txt$'
) -join '|'
$files = @{ 'README.txt' = $instructions.FullName }
$prefixLength = $stage.FullName.TrimEnd('\').Length + 1
$todo = [System.Collections.Generic.Stack[System.IO.DirectoryInfo]]::new()
$todo.Push($stage)
while ($todo.Count) {
    foreach ($item in $todo.Pop().EnumerateFileSystemInfos()) {
        if ($item.Name -in 'Saved','Config','Intermediate','Logs','Credentials','Secrets') { continue }
        Assert-OrdinaryPath $item
        $relative = $item.FullName.Substring($prefixLength).Replace('\','/')
        if ($item -is [System.IO.DirectoryInfo]) {
            if ($relative -match '^(Engine|Lastwatch)(/|$)') { $todo.Push($item) }
        } elseif ($relative -match $allowed) {
            $files.Add("Windows/$relative",$item.FullName)
        }
    }
}
foreach ($required in 'Lastwatch.exe','Lastwatch/Content/Paks/Lastwatch-Windows.pak') {
    if (!$files.ContainsKey("Windows/$required")) { throw "Incomplete stage, missing $required" }
}
if (!($files.Keys -match '^Windows/Lastwatch/Binaries/Win64/Lastwatch[^/]*\.exe$')) {
    throw 'Missing packaged Win64 game executable.'
}
if ($files.Keys -match '\.(utoc|ucas)$') {
    foreach ($container in 'global','Lastwatch-Windows') {
        foreach ($extension in 'utoc','ucas') {
            if (!$files.ContainsKey("Windows/Lastwatch/Content/Paks/$container.$extension")) {
                throw "Incomplete IoStore stage, missing $container.$extension"
            }
        }
    }
}
$hasSteam = [bool]($files.Keys -match '/steam_api64\.dll$')
if ($RequireCoop) {
    $steam = @($files.Keys -match '^Windows/Engine/Binaries/ThirdParty/Steamworks/[^/]+/Win64/steam_api64\.dll$')
    $runtime = @($files.Keys -match '^Windows/Engine/Extras/Redist/(?:en-us/)?vc_redist\.x64\.exe$')
    if ($steam.Count -ne 1 -or (Get-Item -LiteralPath $files[$steam[0]]).Length -le 0) {
        throw 'Co-op package needs the staged 64-bit Steamworks runtime.'
    }
    if ($runtime.Count -ne 1 -or (Get-Item -LiteralPath $files[$runtime[0]]).Length -le 0) {
        throw 'Co-op package needs the staged x64 Microsoft runtime installer.'
    }
}
$hashes = @{}
$stream = [System.IO.File]::Open($temporary,'CreateNew','Write','None')
try {
    $zip = [System.IO.Compression.ZipArchive]::new($stream,[System.IO.Compression.ZipArchiveMode]::Create,$true)
    try {
        foreach ($entry in ($files.Keys | Sort-Object)) {
            $source = [System.IO.File]::OpenRead($files[$entry])
            try {
                if ($entry -match '/steam_appid\.txt$') {
                    if (!$hasSteam) { continue }
                    if ($source.Length -gt 16 -or [System.IO.File]::ReadAllText($files[$entry]).Trim() -cne '480') {
                        throw 'Refusing a Steam app ID other than test ID 480.'
                    }
                }
                $hashes.Add($entry,(Get-FileHash -Algorithm SHA256 -LiteralPath $files[$entry]).Hash)
                $part = $zip.CreateEntry($entry,[System.IO.Compression.CompressionLevel]::Fastest)
                $outStream = $part.Open()
                try { $source.CopyTo($outStream) } finally { $outStream.Dispose() }
            } finally { $source.Dispose() }
        }
    } finally { $zip.Dispose() }
} finally { $stream.Dispose() }

# Publish only after validating the newly extracted directory against every
# original file, including the separate root README. Never replace a prior run.
New-Item -Path $check -ItemType Directory | Out-Null
[System.IO.Compression.ZipFile]::ExtractToDirectory($temporary,$check)
$actual = @(Get-ChildItem -LiteralPath $check -Recurse -File -Force)
if ($actual.Count -ne $hashes.Count) { throw 'Extracted file count mismatch.' }
foreach ($item in $actual) {
    $relative = $item.FullName.Substring($check.Length + 1).Replace('\','/')
    if (!$hashes.ContainsKey($relative) -or (Get-FileHash -LiteralPath $item.FullName -Algorithm SHA256).Hash -ne $hashes[$relative]) {
        throw "Unexpected file or SHA-256 mismatch: $relative"
    }
}
$digest = (Get-FileHash -LiteralPath $temporary -Algorithm SHA256).Hash
[System.IO.File]::Move($temporary,$archive)
[pscustomobject]@{
    Archive = $archive
    Bytes = (Get-Item -LiteralPath $archive).Length
    SHA256 = $digest
    VerifiedFiles = $hashes.Count
    Windows = Join-Path $check 'Windows'
}
