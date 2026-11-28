function Test-Cli {
    foreach ($option in '--help', '-h') {
        $help = Invoke-Translator $option
        if ($help.Code -ne 0 -or $help.Out -cnotmatch '^Usage: cfg10' -or $help.Err -cne '') {
            throw "Unexpected help response for $option"
        }
    }
    foreach ($arguments in '', '--bogus', '--input', '-i ""', '-i file extra') {
        $badUsage = Invoke-Translator $arguments
        if ($badUsage.Code -ne 2 -or $badUsage.Out -cne '' -or $badUsage.Err -cnotmatch '^Usage: cfg10') {
            throw "Unexpected usage response for '$arguments'"
        }
    }
    $missing = Invoke-Translator ('-i "{0}"' -f (Join-Path $Scratch 'does not exist.cfg'))
    if ($missing.Code -ne 1 -or $missing.Out -cne '' -or $missing.Err -cnotmatch 'cannot open input file') {
        throw 'Expected missing file error.'
    }

    $bom = [string][char]0xFEFF
    $unicodeName = 'with spaces ' + [char]0x0416
    $path = Join-Path $Scratch "$unicodeName.cfg"
    [System.IO.File]::WriteAllText($path, $bom + "dict(A=1)`r`n", $Utf8)
    Assert-Success 'short option, UTF-8 BOM and a Unicode path' (
        Invoke-Translator ('-i "{0}"' -f $path)
    ) ('"A": 1' + "`n")

    $invalid = Join-Path $Scratch 'invalid-utf8.cfg'
    [System.IO.File]::WriteAllBytes($invalid, [byte[]]@(0x5B, 0x5B, 0xC3, 0x28, 0x5D, 0x5D))
    $result = Invoke-Translator ('-i "{0}"' -f $invalid)
    if ($result.Code -ne 1 -or $result.Out -cne '' -or $result.Err -cnotmatch ':1:3: invalid UTF-8') {
        throw 'Expected a located UTF-8 error.'
    }

    Assert-Translation 'multiline text and YAML escapes' (
        'dict(true=[[null]], Value=[[a"b\c' + "`r`n`t" + 'd]], Null=[[0]])'
    ) ('"true": "null"' + "`n" + '"Value": "a\"b\\c\r\n\td"' + "`n" + '"Null": "0"' + "`n")
    $unicode = [string][char]0x2028 + [char]0x85
    Assert-Translation 'YAML Unicode line separators' "[[$unicode]]" ('"\u2028\x85"' + "`n")

    $longKey = 'A' * 1024
    Assert-Translation 'long YAML key' "dict(Outer=dict($longKey=1))" (
        '"Outer":' + "`n" + '  ? "' + $longKey + '"' + "`n  : 1`n"
    )
    Write-Host 'PASS CLI and YAML'
}

function Test-Examples {
    foreach ($name in 'weather', 'library', 'cinema') {
        $inputPath = Join-Path $Root "examples\$name.cfg"
        $outputPath = Join-Path $PSScriptRoot "$name.yaml"
        $expected = [System.IO.File]::ReadAllText($outputPath, $Utf8).Replace("`r`n", "`n")
        Assert-Success $name (Invoke-Translator ('--input "{0}"' -f $inputPath)) $expected
    }
    Write-Host 'PASS three domain examples'
}
