function Test-Parser {
    Assert-Translation 'empty document' '' "{}`n"
    Assert-Translation 'positive integer' '+32' "32`n"
    Assert-Translation 'negative integer' '-32' "-32`n"
    Assert-Translation 'zero' '0' "0`n"
    Assert-Translation 'negative zero' '-0' "0`n"
    Assert-Translation 'large integer' '+9223372036854775808123' "9223372036854775808123`n"
    Assert-Translation 'empty text' '[[]]' ('""' + "`n")
    Assert-Translation 'single right bracket' '[[a[b] c]]' ('"a[b] c"' + "`n")
    Assert-Translation 'empty dictionary' 'dict()' "{}`n"
    Assert-Translation 'nested dictionaries' 'dict(A=dict(B=dict(C=0)), D=dict())' (
        '"A":' + "`n" + '  "B":' + "`n" + '    "C": 0' + "`n" + '"D": {}' + "`n"
    )

    foreach ($source in '01', '-01', '+00', '1.5', '-', 'dict(a1=1)', 'dict(a_b=1)',
        'dict(a:1)', 'dict(a=1 b=2)', 'dict(a=1,)', 'dict(a=1', '[[unclosed',
        '$a b$', 'seta = 1', '1 2', 'dict() dict()') {
        Assert-Rejected 'invalid syntax' $source ':1:\d+:'
    }
    Assert-Rejected 'line number' "dict(`nA = 01`n)" ':2:\d+:'

    $depth = 128
    $nested = ('dict(A=' * $depth) + '0' + (')' * $depth)
    $expected = for ($i = 0; $i -lt $depth; $i++) {
        ('  ' * $i) + '"A":' + $(if ($i -eq $depth - 1) { ' 0' })
    }
    Assert-Translation 'dictionary depth limit' $nested (($expected -join "`n") + "`n")
    Assert-Rejected 'excessive syntax depth' "dict(A=$nested)" ':1:\d+:.*nesting exceeds 128 levels'
    Write-Host 'PASS parser'
}
