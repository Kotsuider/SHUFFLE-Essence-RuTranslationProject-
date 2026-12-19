param([switch]$Restore)
$ErrorActionPreference = 'Stop'
$game = Split-Path -Parent $PSScriptRoot
$patch = Join-Path $game 'patch'
$payload = Join-Path $game '.nashaversija'
$backup = Join-Path $payload 'backup'
$work = Join-Path $payload 'work'
$configPath = Join-Path $PSScriptRoot 'config.json'
$marker = Join-Path $patch 'to_versia.ini'
$utf8 = New-Object Text.UTF8Encoding($false)

function Read-Index($folder) {
    $index = [IO.File]::ReadAllText((Join-Path $folder 'hashes.json')) | ConvertFrom-Json
    $entries = @($index.PSObject.Properties)
    if (!$entries.Count) { throw 'Пустой список файлов локализации.' }
    foreach ($entry in $entries) {
        if ($entry.Name -notmatch '^[a-z0-9_-]+\.sob$' -or $entry.Value -notmatch '^[a-f0-9]{64}$') {
            throw "Ошибка списка файлов: $($entry.Name)"
        }
    }
    return $entries
}

function Get-Digest($file) {
    $sha = [Security.Cryptography.SHA256]::Create()
    try { return [BitConverter]::ToString($sha.ComputeHash([IO.File]::ReadAllBytes($file))).Replace('-','') }
    finally { $sha.Dispose() }
}

function Check-Hash($file, $expected) {
    if ((Get-Digest $file) -ne $expected) {
        throw "Ошибка проверки SHA-256: $file"
    }
}

function Write-Atomic($path, $bytes) {
    $temp = "$path.$([guid]::NewGuid()).tmp"
    try {
        [IO.File]::WriteAllBytes($temp, $bytes)
        if ([IO.File]::Exists($path)) { [IO.File]::Replace($temp, $path, "$temp.old") }
        else { [IO.File]::Move($temp, $path) }
    } finally {
        [IO.File]::Delete($temp)
        [IO.File]::Delete("$temp.old")
    }
}

# A ready journal contains the complete pre-switch state, including both flags.
function Finish-Journal {
    if (!(Test-Path -LiteralPath $work)) { return }
    if (!(Test-Path -LiteralPath "$work/switch-journal")) {
        if ([IO.Directory]::GetFileSystemEntries($work).Count) { throw "Каталог занят: $work" }
        [IO.Directory]::Delete($work)
        return
    }
    if ((Test-Path -LiteralPath "$work/ready") -and !(Test-Path -LiteralPath "$work/done")) {
        foreach ($file in Get-ChildItem -LiteralPath $work -Filter '*.sob') {
            $dest = Join-Path $patch $file.Name
            if (!(Test-Path -LiteralPath $dest) -or (Get-Digest $dest) -ne (Get-Digest $file.FullName)) {
                Write-Atomic $dest ([IO.File]::ReadAllBytes($file.FullName))
            }
        }
        Write-Atomic $configPath ([IO.File]::ReadAllBytes("$work/config.json"))
        Write-Atomic $marker ([IO.File]::ReadAllBytes("$work/to_versia.ini"))
        [IO.File]::Delete("$work/ready")
    }
    foreach ($file in Get-ChildItem -LiteralPath $work -File | Where-Object { $_.Name -notin 'done','switch-journal' }) {
        [IO.File]::Delete($file.FullName)
    }
    [IO.File]::Delete("$work/done")
    [IO.File]::Delete("$work/switch-journal")
    [IO.Directory]::Delete($work)
}

if (Get-Process -Name 'SHFL_EP' -ErrorAction SilentlyContinue) { throw 'Сначала закройте игру.' }
[IO.Directory]::CreateDirectory($backup) | Out-Null
$lock = [IO.File]::Open("$backup/switch.lock", 'OpenOrCreate', 'ReadWrite', 'None')
try {
    Finish-Journal
    $state = [IO.File]::ReadAllText($marker).Trim()
    $wanted = [int](!$Restore)
    if ($state -eq "state=$wanted") { return }
    if ($state -notin 'state=0','state=1') { throw "Неизвестное состояние: $state" }
    $source = if ($Restore) { $backup } else { $payload }
    $entries = Read-Index $source
    $config = [IO.File]::ReadAllText($configPath) | ConvertFrom-Json
    $config.localization.active = [bool]$wanted
    [IO.Directory]::CreateDirectory($work) | Out-Null
    try {
        [IO.File]::WriteAllText("$work/switch-journal",'1')
        $hashes = [ordered]@{}
        foreach ($entry in $entries) {
            $name = $entry.Name
            Check-Hash (Join-Path $source $name) $entry.Value
            Copy-Item -LiteralPath (Join-Path $patch $name) -Destination $work
            if (!$Restore) {
                $hashes[$name] = Get-Digest "$work/$name"
                Write-Atomic "$backup/$name" ([IO.File]::ReadAllBytes("$work/$name"))
                Check-Hash "$backup/$name" $hashes[$name]
            }
        }
        if (!$Restore) {
            Write-Atomic "$backup/hashes.json" ($utf8.GetBytes(($hashes | ConvertTo-Json)))
        }
        Copy-Item -LiteralPath $configPath,$marker -Destination $work
        [IO.File]::WriteAllText("$work/ready",'1')
        foreach ($entry in $entries) {
            $dest = Join-Path $patch $entry.Name
            Write-Atomic $dest ([IO.File]::ReadAllBytes((Join-Path $source $entry.Name)))
            Check-Hash $dest $entry.Value
        }
        Write-Atomic $configPath ($utf8.GetBytes(($config | ConvertTo-Json -Depth 20)))
        if ($Restore) {
            Write-Atomic $marker ([IO.File]::ReadAllBytes("$backup/to_versia.ini"))
        } else {
            Write-Atomic "$backup/to_versia.ini" ([IO.File]::ReadAllBytes("$work/to_versia.ini"))
            Write-Atomic $marker ($utf8.GetBytes("state=1"))
        }
        [IO.File]::WriteAllText("$work/done",'1')
    } finally { Finish-Journal }
} finally { $lock.Dispose() }
