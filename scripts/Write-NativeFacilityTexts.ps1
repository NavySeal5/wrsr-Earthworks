# Shared native text generator for offline review and the eventual Workshop release.
function Get-NativeFacilityTextIds([string]$ItemId) {
    switch ($ItemId) {
        '9100000012' { $nameId = 479496872 }
        '9100000013' { $nameId = 479496874 }
        '9100000014' { $nameId = 479496876 }
        default { throw "Unknown Earthworks facility item: $ItemId" }
    }
    [pscustomobject]@{ NameId = $nameId; DescriptionId = $nameId + 1; Marker = "earthworks_planning_${ItemId}_native_en.txt" }
}
function Write-NativeFacilityTexts([string]$Item, $BuildingText, $Ids) {
    foreach ($lang in @('en','de','ru')) {
        $name = $BuildingText.name.$lang
        $description = $BuildingText.description.$lang
        foreach ($text in @($name, $description)) {
            if ([string]::IsNullOrWhiteSpace($text) -or $text -match '[|\r\n\x00]') { throw 'Invalid native facility text.' }
        }
        $file = "earthworks_planning_$($BuildingText.id)_native_${lang}.txt"
        $content = "`n===`n|$($Ids.NameId)||$name|`n$($Ids.DescriptionId)||$description|`n"
        [IO.File]::WriteAllText((Join-Path $Item $file), $content, [Text.UTF8Encoding]::new($true))
    }
}
