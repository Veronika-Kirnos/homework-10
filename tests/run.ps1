$ErrorActionPreference = 'Stop'
$Root = Split-Path $PSScriptRoot -Parent
$Executable = Join-Path $Root 'build\cfg10.exe'
$Scratch = Join-Path $Root 'build\test-output'
$Utf8 = [System.Text.UTF8Encoding]::new($false)

function Invoke-Translator([string]$Arguments) {
    $start = [System.Diagnostics.ProcessStartInfo]::new($Executable, $Arguments)
    $start.UseShellExecute = $false
    $start.RedirectStandardOutput = $true
    $start.RedirectStandardError = $true
    $start.StandardOutputEncoding = $Utf8
    $start.StandardErrorEncoding = $Utf8
    $process = [System.Diagnostics.Process]::Start($start)
    try {
        $stdout = $process.StandardOutput.ReadToEndAsync()
        $stderr = $process.StandardError.ReadToEndAsync()
        $process.WaitForExit()
        [pscustomobject]@{
            Code = $process.ExitCode
            Out = $stdout.Result
            Err = $stderr.Result
        }
    } finally {
        $process.Dispose()
    }
}

function Invoke-Input([string]$Name, [string]$Source) {
    $path = Join-Path $Scratch "$Name.cfg"
    [System.IO.File]::WriteAllText($path, $Source, $Utf8)
    Invoke-Translator ('--input "{0}"' -f $path)
}

function Assert-Success([string]$Name, $Result, [string]$Expected) {
    if ($Result.Code -ne 0 -or $Result.Err -cne '' -or $Result.Out -cne $Expected) {
        throw "$Name failed (exit $($Result.Code)). Expected '$Expected'; got '$($Result.Out)' $($Result.Err)"
    }
}

function Assert-Translation([string]$Name, [string]$Source, [string]$Expected) {
    Assert-Success $Name (Invoke-Input $Name $Source) $Expected
}

function Assert-Rejected([string]$Name, [string]$Source, [string]$DiagnosticPattern) {
    $result = Invoke-Input $Name $Source
    if ($result.Code -ne 1 -or $result.Out -cne '' -or $result.Err -cnotmatch $DiagnosticPattern) {
        throw "$Name should fail with '$DiagnosticPattern'; got exit $($result.Code), $($result.Err)"
    }
}

if (-not (Test-Path -LiteralPath $Executable -PathType Leaf)) {
    throw 'Run build.bat before running the tests.'
}
New-Item -Path $Scratch -ItemType Directory -Force | Out-Null

. (Join-Path $PSScriptRoot 'parser.ps1')
. (Join-Path $PSScriptRoot 'evaluator.ps1')
. (Join-Path $PSScriptRoot 'cli.ps1')

Test-Parser
Test-Evaluator
Test-Cli
Test-Examples
