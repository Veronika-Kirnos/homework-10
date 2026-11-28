function Test-Evaluator {
    Assert-Translation 'declarations only' "set X = 1`nset Y = `$X`$" "{}`n"
    Assert-Translation 'scalar reference' "set X = +14`n`$X`$" "14`n"
    Assert-Translation 'reference chain' "set A = [[true]]`nset B = `$A`$`n`$B`$" ('"true"' + "`n")
    Assert-Translation 'names are case sensitive' "set x = 1`nset X = 2`ndict(x=`$x`$, X=`$X`$)" (
        '"x": 1' + "`n" + '"X": 2' + "`n"
    )
    $config = @'
set Base = 2
set Default = dict(Count = $Base$, Empty = dict())
dict(Outer = dict(Left = $Default$), Right = $Default$)
'@
    $yaml = @(
        '"Outer":', '  "Left":', '    "Count": 2', '    "Empty": {}',
        '"Right":', '  "Count": 2', '  "Empty": {}'
    )
    Assert-Translation 'nested dictionary references' $config (($yaml -join "`n") + "`n")

    Assert-Rejected 'unknown constant' 'dict(A=$Missing$)' ':1:\d+: unknown constant ''Missing'''
    Assert-Rejected 'forward reference' "set A = `$B`$`nset B = 2`n`$A`$" ':1:\d+: unknown constant ''B'''
    Assert-Rejected 'self reference' "set A = `$A`$`n`$A`$" ':1:\d+: unknown constant ''A'''
    Assert-Rejected 'duplicate constant' "set A = 1`nset A = 2`n`$A`$" ':2:\d+: duplicate constant ''A'''
    Assert-Rejected 'duplicate dictionary key' 'dict(Outer=dict(A=1, A=2))' ':1:\d+: duplicate key ''A'''

    $base = ('dict(A=' * 128) + '0' + (')' * 128)
    Assert-Rejected 'excessive expanded depth' "set Base = $base`ndict(A=`$Base`$)" (
        ':2:\d+: expanded dictionary nesting exceeds 128 levels'
    )
    Write-Host 'PASS evaluator'
}
