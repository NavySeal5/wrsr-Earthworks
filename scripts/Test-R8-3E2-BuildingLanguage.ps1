# Windows PowerShell fixture test; does not launch the game or stage any files.
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest
$resolve = Join-Path $PSScriptRoot 'Resolve-BuildingLanguage.ps1'
$folder = Join-Path ([IO.Path]::GetTempPath()) ([Guid]::NewGuid().ToString())
[IO.Directory]::CreateDirectory($folder) | Out-Null
$file = Join-Path $folder 'settings.ini'
$checks = 0
try {
    if ((& $resolve -SettingsPath $file) -cne 'en') { throw 'Missing settings fallback failed' }
    $checks++
    $fixtures = @(
        @{ Text = "[earthworks]`r`nlanguage=de"; Expected = 'de' },
        @{ Text = "[earthworks]`r`nlanguage=en"; Expected = 'en' },
        @{ Text = "[earthworks]`r`nlanguage=ru"; Expected = 'ru' },
        @{ Text = "[ui_layout]`r`nlanguage=ru`r`n[earthworks]`r`nlanguage=de"; Expected = 'de' },
        @{ Text = "[earthworks]`r`n;language=de`r`n[ui_layout]`r`nlanguage=ru"; Expected = 'en' },
        @{ Text = "[earthworks]`r`nlanguage=fr"; Expected = 'en' },
        @{ Text = "[earthworks]`r`nlanguage=DE"; Expected = 'en' },
        @{ Text = "[EARTHWORKS]`r`nLANGUAGE = ru  "; Expected = 'ru' },
        @{ Text = ('[earthworks]' + "`r`n" + 'language="de"'); Expected = 'de' },
        @{ Text = ''; Expected = 'en' }
    )
    foreach ($enc in @([Text.Encoding]::ASCII, [Text.Encoding]::Unicode, [Text.UTF8Encoding]::new($true))) {
        foreach ($fixture in $fixtures) {
            [IO.File]::WriteAllText($file, $fixture.Text, $enc)
            $before = (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash
            $actual = & $resolve -SettingsPath $file
            if ($actual -cne $fixture.Expected) { throw "Expected $($fixture.Expected), got $actual" }
            if ((Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash -ne $before) { throw 'Settings modified' }
            $checks++
        }
    }
    Write-Host "Local building language fixtures: $checks/31 PASS"
} finally { Remove-Item -LiteralPath $folder -Recurse -Force }
