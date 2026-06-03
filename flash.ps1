param(
  [string]$Port,
  [string]$Fqbn = "rp2040:rp2040:rpipicow",
  [string]$SketchDir = $PSScriptRoot,
  [switch]$SkipUpload
)

$ErrorActionPreference = "Stop"

# RP2040 upload tooling may spawn PowerShell to scan for the board.
# Force a process-scoped bypass so profile loading does not emit execution policy errors.
Set-ExecutionPolicy -Scope Process -ExecutionPolicy Bypass -Force

function Write-Step {
  param([string]$Message)
  Write-Host ""
  Write-Host "==> $Message"
}

function Invoke-ArduinoCli {
  param([string[]]$Arguments)

  & arduino-cli @Arguments
  if ($LASTEXITCODE -ne 0) {
    throw "arduino-cli $($Arguments -join ' ') failed with exit code $LASTEXITCODE"
  }
}

if ([string]::IsNullOrWhiteSpace($SketchDir)) {
  $SketchDir = $PSScriptRoot
}
if ([string]::IsNullOrWhiteSpace($SketchDir)) {
  $SketchDir = (Get-Location).Path
}

Write-Step "Checking Arduino CLI"
if (-not (Get-Command arduino-cli -ErrorAction SilentlyContinue)) {
  throw "arduino-cli was not found on PATH."
}
Invoke-ArduinoCli -Arguments @("version")

$ResolvedSketchDir = (Resolve-Path -LiteralPath $SketchDir).Path
$SketchName = Split-Path -Leaf $ResolvedSketchDir
if ([string]::IsNullOrWhiteSpace($SketchName)) {
  $SketchName = "main"
}

Write-Step "Checking sketch"
$InoFiles = @(Get-ChildItem -LiteralPath $ResolvedSketchDir -File -Filter "*.ino")
if ($InoFiles.Count -eq 0) {
  throw "No .ino sketch file was found in: $ResolvedSketchDir"
}

$NamedSketchFile = $InoFiles | Where-Object { $_.BaseName -eq $SketchName } | Select-Object -First 1
$RootMainSketchFile = $InoFiles | Where-Object { $_.Name -eq "main.ino" } | Select-Object -First 1
if ($NamedSketchFile) {
  $SketchFile = $NamedSketchFile
} elseif ($InoFiles.Count -eq 1) {
  $SketchFile = $InoFiles[0]
} elseif ($RootMainSketchFile) {
  $SketchFile = $RootMainSketchFile
} else {
  $SketchList = ($InoFiles | ForEach-Object { $_.Name }) -join ", "
  throw "Multiple .ino files were found in $ResolvedSketchDir. Rename the primary sketch to $SketchName.ino or keep only one .ino. Found: $SketchList"
}

$BuildRoot = Join-Path $PSScriptRoot ".arduino-sketch"
$BuildSketchDir = Join-Path $BuildRoot $SketchFile.BaseName
if (Test-Path -LiteralPath $BuildSketchDir) {
  Remove-Item -LiteralPath $BuildSketchDir -Recurse -Force
}
New-Item -ItemType Directory -Path $BuildSketchDir | Out-Null

$SourceFiles = Get-ChildItem -LiteralPath $ResolvedSketchDir -File |
  Where-Object { $_.Extension -in @(".ino", ".h", ".hpp", ".c", ".cpp") }

foreach ($SourceFile in $SourceFiles) {
  $TargetName = $SourceFile.Name
  Copy-Item -LiteralPath $SourceFile.FullName -Destination (Join-Path $BuildSketchDir $TargetName)
}

$FontsDir = Join-Path $ResolvedSketchDir "Fonts"
if (Test-Path -LiteralPath $FontsDir) {
  Copy-Item -LiteralPath $FontsDir -Destination (Join-Path $BuildSketchDir "Fonts") -Recurse
}

Write-Host "Project: $($SketchFile.BaseName)"
Write-Host "Sketch dir: $ResolvedSketchDir"
Write-Host "Using FQBN: $Fqbn"

Write-Step "Compiling"
Invoke-ArduinoCli -Arguments @("compile", "--fqbn", $Fqbn, $BuildSketchDir)

if ($SkipUpload) {
  Write-Step "Skipping upload"
  exit 0
}

Write-Step "Detecting connected boards"
$BoardListJson = & arduino-cli board list --format json
if ($LASTEXITCODE -ne 0) {
  throw "arduino-cli board list failed with exit code $LASTEXITCODE"
}

$DetectedBoards = @()
if (-not [string]::IsNullOrWhiteSpace($BoardListJson)) {
  $BoardList = $BoardListJson | ConvertFrom-Json
  if ($BoardList.detected_ports) {
    $DetectedBoards = @($BoardList.detected_ports)
  } else {
    $DetectedBoards = @($BoardList)
  }
}

$MatchingBoard = $DetectedBoards |
  Where-Object { $_.matching_boards -and ($_.matching_boards.fqbn -contains $Fqbn) } |
  Select-Object -First 1

if ([string]::IsNullOrWhiteSpace($Port)) {
  if ($MatchingBoard) {
    $Port = $MatchingBoard.port.address
  } elseif ($DetectedBoards.Count -eq 1) {
    $Port = $DetectedBoards[0].port.address
  } elseif ($DetectedBoards.Count -gt 1) {
    $Port = ($DetectedBoards | Where-Object { $_.port -and $_.port.address } | Select-Object -First 1).port.address
  }
}

if ([string]::IsNullOrWhiteSpace($Port)) {
  Write-Host "Detected ports:"
  foreach ($DetectedBoard in $DetectedBoards) {
    if ($DetectedBoard.port -and $DetectedBoard.port.address) {
      Write-Host " - $($DetectedBoard.port.address)"
    }
  }
  throw "No upload port was detected. Re-run with -Port COMx."
}

Write-Host "Using port: $Port"

Write-Step "Uploading"
Invoke-ArduinoCli -Arguments @("upload", "-p", $Port, "--fqbn", $Fqbn, $BuildSketchDir)

Write-Step "Done"
