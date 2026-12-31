param(
	[Parameter(Mandatory = $true, Position = 0)]
	[string]$Project,
	[switch]$Run
)
$ErrorActionPreference = 'Stop'
try {
	$projectPath = $Project
	if ($Project -notmatch '[\\/:]' -and -not (Test-Path -LiteralPath $projectPath)) {
		$projectPath = Join-Path (Split-Path -Parent $PSScriptRoot) $Project
	}
	if (-not (Test-Path -LiteralPath $projectPath)) { throw "Project not found: $Project" }
	$projectDir = (Resolve-Path -LiteralPath $projectPath).Path
	if (-not (Test-Path -LiteralPath $projectDir -PathType Container)) { throw "Project must be a directory: $projectDir" }
	$manifest = Join-Path $projectDir 'pc.sources'
	if (-not (Test-Path -LiteralPath $manifest -PathType Leaf)) { throw "Missing PC source manifest: $manifest" }
	$sources = @(Get-Content -LiteralPath $manifest | ForEach-Object { $_.Trim() } | Where-Object { $_ -and -not $_.StartsWith('#') })
	if ($sources.Count -eq 0) { throw "No source files listed in $manifest" }
	$paths = @($sources | ForEach-Object {
		$source = Join-Path $projectDir $_
		if (-not (Test-Path -LiteralPath $source -PathType Leaf)) { throw "Source file not found: $source" }
		(Resolve-Path -LiteralPath $source).Path
	})
	$outDir = Join-Path $projectDir 'build\pc'
	New-Item -ItemType Directory -Force -Path $outDir | Out-Null
	$exe = Join-Path $outDir ((Split-Path -Leaf $projectDir) + '.exe')
	$sim = Join-Path $PSScriptRoot 'picopad_pc.cpp'
	Push-Location $outDir
	try {
		$objects = @()
		$index = 0
		foreach ($source in (@($sim) + $paths)) {
			$object = Join-Path $outDir "source_$index.obj"
			& cl.exe /nologo /c /EHsc /std:c++14 /W4 /DPICOPAD_PC /TP $source "/Fo$object"
			if ($LASTEXITCODE -ne 0) { throw "Compilation failed for $source (exit code $LASTEXITCODE)" }
			$objects += $object
			$index++
		}
		& cl.exe /nologo @objects "/Fe:$exe" /link user32.lib gdi32.lib
		if ($LASTEXITCODE -ne 0) { throw "Link failed with exit code $LASTEXITCODE" }
	} finally { Pop-Location }
	Write-Host "Built: $exe"
	if ($Run) {
		$process = Start-Process -FilePath $exe -WorkingDirectory $projectDir -PassThru
		$deadline = [DateTime]::UtcNow.AddSeconds(10)
		do {
			Start-Sleep -Milliseconds 100
			$process.Refresh()
		} while (-not $process.HasExited -and -not $process.MainWindowHandle -and [DateTime]::UtcNow -lt $deadline)
		if ($process.HasExited) { throw 'Game exited before its window was ready.' }
		if (-not $process.MainWindowHandle -or -not $process.Responding) { throw "Game window did not become responsive (PID $($process.Id))." }
		Write-Host "Started PID $($process.Id)."
	}
} catch {
	Write-Error $_
	exit 1
}
