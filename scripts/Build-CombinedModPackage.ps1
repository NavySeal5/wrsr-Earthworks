[CmdletBinding()]
param(
    [string]$GameRoot = '',
    [string]$ItemId = '9100000015',
    [switch]$Release,
    [switch]$NativeLanguageCandidate
)

$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

if ($NativeLanguageCandidate -and $Release) { throw 'Native language candidate is not a release.' }
# The old WIP default applies only to the historical non-native staging route.
if (($NativeLanguageCandidate -or $Release) -and -not $PSBoundParameters.ContainsKey('ItemId')) { $ItemId = '3839682596' }
$useNativeTexts = $NativeLanguageCandidate -or $Release
if ($useNativeTexts) { . (Join-Path $PSScriptRoot 'Write-NativeFacilityTexts.ps1') }
$repo = Split-Path $PSScriptRoot -Parent
. (Join-Path $PSScriptRoot 'Resolve-GameRoot.ps1')
$GameRoot = Resolve-EarthworksGameRoot $GameRoot
$version = (Get-Content -LiteralPath (Join-Path $repo 'VERSION') -Raw).Trim()
$sourceRoot = Join-Path $repo $(if ($useNativeTexts) { 'build\earthworks-workshop-native-candidate' } else { 'build\earthworks-workshop' })
$wipRoot = Join-Path $GameRoot 'media_soviet\workshop_wip'
$wipItem = Join-Path $wipRoot $ItemId
$packageRoot = if ($NativeLanguageCandidate) { Join-Path $repo 'build\playtest\EarthworksPlanning-NativeCandidate' } elseif ($Release) { Join-Path $repo 'build\playtest\EarthworksPlanning-Release' } else { Join-Path $repo 'build\playtest\EarthworksPlanning' }
$pluginSource = Join-Path $repo $(if ($NativeLanguageCandidate) { 'build\compile-review\bin\EarthworksPlanning.dll' } else { 'build\windows-x64\bin\EarthworksPlanning.dll' })
$rmlManifestSource = Join-Path $repo 'assets\rml\EarthworksPlanning.rml.json'
$tesmioInstallerSource = Join-Path $repo 'scripts\Install-TesmioPlugin.ps1'
$tesmioInstallerWrapperSource = Join-Path $repo 'scripts\Install-TesmioPlugin.cmd'
$playerReadmeSource = Join-Path $repo 'docs\PLAYER_INSTALLATION.md'
$workshopDescriptionSource = Join-Path $repo 'description.txt'
$releaseWorkshopConfigSource = Join-Path $repo 'assets\workshop\workshopconfig.ini'
$releaseWorkshopPreviewSource = Join-Path $wipItem 'previewimage.png'

$facilities = @(
    [pscustomobject]@{ SourceId = '9100000012'; Name = 'Small' },
    [pscustomobject]@{ SourceId = '9100000013'; Name = 'Medium' },
    [pscustomobject]@{ SourceId = '9100000014'; Name = 'Large' }
)

if ($ItemId -notmatch '^\d{10}$') { throw 'ItemId must contain exactly 10 digits.' }
if (-not (Test-Path -LiteralPath $pluginSource)) { throw 'Build the player-facing plugin before packaging.' }
if (-not (Test-Path -LiteralPath $rmlManifestSource)) { throw "RML manifest template is missing: $rmlManifestSource" }
if (-not (Test-Path -LiteralPath $tesmioInstallerSource)) { throw "Tesmio installer is missing: $tesmioInstallerSource" }
if (-not (Test-Path -LiteralPath $tesmioInstallerWrapperSource)) { throw "Tesmio installer wrapper is missing: $tesmioInstallerWrapperSource" }
if (-not (Test-Path -LiteralPath $workshopDescriptionSource)) { throw "Workshop description is missing: $workshopDescriptionSource" }
# Verify the whole icon set before creating or replacing any package file.
Add-Type -AssemblyName System.Drawing
$menuIcons = foreach ($button in 'earthworks_planning','earthworks_new_site','earthworks_blueprints') {
    foreach ($suffix in '','_open') {
        $path = Join-Path $repo "assets\gui\$button$suffix.png"
        if (-not (Test-Path -LiteralPath $path -PathType Leaf)) { throw "Missing Terrain tools icon: $path" }
        $image = [System.Drawing.Image]::FromFile($path)
        try {
            if ($image.RawFormat.Guid -ne [System.Drawing.Imaging.ImageFormat]::Png.Guid -or
                $image.Width -ne 96 -or $image.Height -ne 96 -or
                -not [System.Drawing.Image]::IsAlphaPixelFormat($image.PixelFormat)) {
                throw "Expected a 96 x 96 PNG with an alpha channel: $path"
            }
        } finally { $image.Dispose() }
        $path
    }
}
if ($Release) {
    $binary = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($pluginSource))
    if (-not $binary.Contains($version + [char]0)) { throw "Build Earthworks $version before staging the release." }
    foreach ($document in @('CHANGELOG.md','KNOWN_ISSUES.md','COMPATIBILITY.md','THIRD_PARTY_NOTICES.md')) {
        if (-not (Test-Path -LiteralPath (Join-Path $repo $document))) { throw "Release documentation is missing: $document" }
    }
}
if ($Release -and -not (Test-Path -LiteralPath $releaseWorkshopConfigSource)) { throw "Workshop item config is missing: $releaseWorkshopConfigSource" }
if ($Release -and -not (Test-Path -LiteralPath $releaseWorkshopPreviewSource)) { throw "Workshop preview is missing: $releaseWorkshopPreviewSource" }
if (-not (Test-Path -LiteralPath $playerReadmeSource)) { throw "Player documentation is missing: $playerReadmeSource" }
if (-not (Test-Path -LiteralPath $sourceRoot)) { throw "Facility package sources are missing: $sourceRoot" }

if ($Release -and -not (Test-Path -LiteralPath $wipItem)) {
    throw "The existing Workshop item folder is missing: $wipItem. Create or open the item in game before staging a release."
}

if (-not $NativeLanguageCandidate -and (Test-Path -LiteralPath $wipItem)) {
    $existingConfig = Join-Path $wipItem 'workshopconfig.ini'
    if (-not (Test-Path -LiteralPath $existingConfig)) {
        throw "Refusing to modify an existing unrecognized WIP folder: $wipItem"
    }
    $existingText = Get-Content -LiteralPath $existingConfig -Raw
    $expectedIdPattern = '(?m)^\$ITEM_ID\s+' + [regex]::Escape($ItemId) + '\s*$'
    if ($existingText -notmatch $expectedIdPattern) {
        throw "Refusing to modify an existing WIP folder that does not match this package: $wipItem"
    }
    if ($Release -and $existingText -notmatch '(?m)^\$OWNER_ID\s+\d+\s*$') {
        throw "The Workshop item config has no valid owner field: $existingConfig"
    }
    if (-not $Release -and $existingText -notmatch '(?m)^\$ITEM_NAME\s+"Earthworks Planning \(Playtest\)"\s*$') {
        throw "Refusing to modify an existing WIP folder that does not match this package: $wipItem"
    }
}

$playtestParent = [IO.Path]::GetFullPath((Join-Path $repo 'build\playtest'))
$packageFullPath = [IO.Path]::GetFullPath($packageRoot)
if (-not $packageFullPath.StartsWith($playtestParent + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
    throw "Refusing to clean playtest output outside the generated build folder: $packageFullPath"
}
if (Test-Path -LiteralPath $packageRoot) {
    $resolvedPackage = [IO.Path]::GetFullPath((Resolve-Path -LiteralPath $packageRoot).Path)
    if (-not $resolvedPackage.StartsWith($playtestParent + [IO.Path]::DirectorySeparatorChar, [StringComparison]::OrdinalIgnoreCase)) {
        throw "Resolved playtest output is outside the generated build folder: $resolvedPackage"
    }
    Remove-Item -LiteralPath $resolvedPackage -Recurse -Force
}

function Copy-ScaledPng([string]$Source, [string]$Destination, [int]$MaxSide = 512) {
    $sourceImage = [System.Drawing.Image]::FromFile($Source)
    try {
        $scale = [Math]::Min(1.0, $MaxSide / [double][Math]::Max($sourceImage.Width, $sourceImage.Height))
        $width = [Math]::Max(1, [int][Math]::Round($sourceImage.Width * $scale))
        $height = [Math]::Max(1, [int][Math]::Round($sourceImage.Height * $scale))
        $bitmap = [System.Drawing.Bitmap]::new($width, $height, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
        try {
            $graphics = [System.Drawing.Graphics]::FromImage($bitmap)
            try {
                $graphics.Clear([System.Drawing.Color]::Transparent)
                $graphics.CompositingQuality = [System.Drawing.Drawing2D.CompositingQuality]::HighQuality
                $graphics.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
                $graphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::HighQuality
                $graphics.DrawImage($sourceImage, 0, 0, $width, $height)
            } finally { $graphics.Dispose() }
            $bitmap.Save($Destination, [System.Drawing.Imaging.ImageFormat]::Png)
        } finally { $bitmap.Dispose() }
    } finally { $sourceImage.Dispose() }
}

function New-PackagePreview([string[]]$Images, [string]$Destination) {
    $tileWidth = 320
    $tileHeight = 240
    $labelHeight = 48
    $canvas = [System.Drawing.Bitmap]::new($tileWidth * $Images.Count, $tileHeight + $labelHeight, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
    try {
        $graphics = [System.Drawing.Graphics]::FromImage($canvas)
        try {
            $graphics.Clear([System.Drawing.Color]::FromArgb(255, 51, 58, 61))
            $graphics.CompositingQuality = [System.Drawing.Drawing2D.CompositingQuality]::HighQuality
            $graphics.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
            $graphics.SmoothingMode = [System.Drawing.Drawing2D.SmoothingMode]::HighQuality
            $labels = @('Small', 'Medium', 'Large')
            for ($i = 0; $i -lt $Images.Count; $i++) {
                $img = [System.Drawing.Image]::FromFile($Images[$i])
                try {
                    $availableWidth = $tileWidth - 20
                    $availableHeight = $tileHeight - 20
                    $scale = [Math]::Min($availableWidth / [double]$img.Width, $availableHeight / [double]$img.Height)
                    $drawWidth = [int][Math]::Round($img.Width * $scale)
                    $drawHeight = [int][Math]::Round($img.Height * $scale)
                    $x = $i * $tileWidth + [int](($tileWidth - $drawWidth) / 2)
                    $y = [int](($tileHeight - $drawHeight) / 2)
                    $graphics.DrawImage($img, $x, $y, $drawWidth, $drawHeight)
                } finally { $img.Dispose() }
                $font = [System.Drawing.Font]::new('Arial', 20, [System.Drawing.FontStyle]::Bold)
                try {
                    $format = [System.Drawing.StringFormat]::new()
                    try {
                        $format.Alignment = [System.Drawing.StringAlignment]::Center
                        $format.LineAlignment = [System.Drawing.StringAlignment]::Center
                        $rect = [System.Drawing.RectangleF]::new([single]($i * $tileWidth), [single]$tileHeight, [single]$tileWidth, [single]$labelHeight)
                        $graphics.DrawString($labels[$i], $font, [System.Drawing.Brushes]::White, $rect, $format)
                    } finally { $format.Dispose() }
                } finally { $font.Dispose() }
            }
        } finally { $graphics.Dispose() }
        $canvas.Save($Destination, [System.Drawing.Imaging.ImageFormat]::Png)
    } finally { $canvas.Dispose() }
}

$expectedIdLines = @("`$ITEM_ID $ItemId", '$OWNER_ID 0', '$ITEM_TYPE WORKSHOP_ITEMTYPE_BUILDING', '$VISIBILITY 0')
$itemLines = [System.Collections.Generic.List[string]]::new()
$itemLines.AddRange([string[]]$expectedIdLines)
$packageTitle = if ($Release) { "Earthworks Planning (Candidate $version)" } else { 'Earthworks Planning (Playtest)' }
$packageDescription = if ($Release) {
    "Candidate $version. Includes the Earthworks plugin and Small, Medium, and Large facilities. TesmioLoader is primary; RML is an optional fallback."
} else {
    'Local playtest package. Includes Earthworks Planning and the Small, Medium, and Large Earthworks facilities. TesmioLoader is primary; RML is an optional fallback.'
}
$itemLines.Add("`$ITEM_NAME `"$packageTitle`"")
$itemLines.Add("`$ITEM_DESC `"$packageDescription`"")

New-Item -ItemType Directory -Path $packageRoot -Force | Out-Null
if (-not $Release -and -not $NativeLanguageCandidate) { New-Item -ItemType Directory -Path $wipItem -Force | Out-Null }

$previewSources = [System.Collections.Generic.List[string]]::new()
foreach ($facility in $facilities) {
    $sourceItem = Join-Path $sourceRoot $facility.SourceId
    $sourceWorkshopConfig = Join-Path $sourceItem 'workshopconfig.ini'
    if (-not (Test-Path -LiteralPath $sourceWorkshopConfig)) { throw "Missing source package: $sourceWorkshopConfig" }
    $objectMatch = Select-String -LiteralPath $sourceWorkshopConfig -Pattern '^\$OBJECT_BUILDING\s+(\S+)\s*$' | Select-Object -First 1
    if (-not $objectMatch) { throw "No building object is declared in $sourceWorkshopConfig" }
    $objectName = $objectMatch.Matches[0].Groups[1].Value
    $sourceObject = Join-Path $sourceItem $objectName
    if (-not (Test-Path -LiteralPath $sourceObject)) { throw "Building object folder is missing: $sourceObject" }

    $objectTarget = Join-Path $packageRoot $objectName
    New-Item -ItemType Directory -Path $objectTarget -Force | Out-Null
    foreach ($required in @('building.ini', 'renderconfig.ini', 'model.nmf')) {
        $path = Join-Path $sourceObject $required
        if (-not (Test-Path -LiteralPath $path)) { throw "Required runtime file is missing: $path" }
        Copy-Item -LiteralPath $path -Destination $objectTarget -Force
    }

    $renderConfig = Get-Content -LiteralPath (Join-Path $sourceObject 'renderconfig.ini') -Raw
    $materialMatch = [regex]::Match($renderConfig, '(?im)^\s*MATERIAL\s+(\S+)\s*$')
    if (-not $materialMatch.Success) { throw "No MATERIAL reference in $(Join-Path $sourceObject 'renderconfig.ini')" }
    $materialName = $materialMatch.Groups[1].Value
    $materialSource = Join-Path $sourceObject $materialName
    if (-not (Test-Path -LiteralPath $materialSource)) { throw "Referenced material file is missing: $materialSource" }
    Copy-Item -LiteralPath $materialSource -Destination (Join-Path $objectTarget $materialName) -Force

    $materialText = Get-Content -LiteralPath $materialSource -Raw
    $textureMatches = [regex]::Matches($materialText, '(?im)^\s*\$TEXTURE(?:_MTL)?\s+\d+\s+(\S+)\s*$')
    foreach ($match in $textureMatches) {
        $textureName = $match.Groups[1].Value
        $textureSource = Join-Path $sourceObject $textureName
        if (Test-Path -LiteralPath $textureSource) {
            Copy-Item -LiteralPath $textureSource -Destination (Join-Path $objectTarget $textureName) -Force
        } elseif ($match.Value -match '\$TEXTURE_MTL') {
            throw "Required facility texture is missing: $textureSource"
        }
    }

    $iconSource = Join-Path $sourceObject 'imagegui.png'
    if (-not (Test-Path -LiteralPath $iconSource)) { throw "Building image is missing: $iconSource" }
    $iconTarget = Join-Path $objectTarget 'imagegui.png'
    Copy-ScaledPng $iconSource $iconTarget 512
    $previewSources.Add($iconTarget)
    if ($useNativeTexts) {
        $ids = Get-NativeFacilityTextIds $facility.SourceId
        foreach ($lang in @('en','de','ru')) {
            $file = "earthworks_planning_$($facility.SourceId)_native_${lang}.txt"
            Copy-Item -LiteralPath (Join-Path $sourceItem $file) -Destination (Join-Path $packageRoot $file) -Force
        }
        $itemLines.Add("`$ADD_CUSTOM_TEXT_UTF8 $($ids.Marker)")
    }
    $itemLines.Add("`$OBJECT_BUILDING $objectName")
}

foreach ($destination in @($packageRoot)) {
    $config = Join-Path $destination 'workshopconfig.ini'
    if ($Release) {
        $templateConfig = Get-Content -LiteralPath $releaseWorkshopConfigSource -Raw
        $templateId = [regex]::Match($templateConfig, '(?m)^\$ITEM_ID\s+(\d{10})\s*$')
        if (-not $templateId.Success -or $templateId.Groups[1].Value -ne $ItemId) {
            throw "Release ItemId $ItemId does not match the in-game Workshop config template. Update assets\workshop\workshopconfig.ini from the created Workshop item."
        }
        $localItemConfig = Join-Path $wipItem 'workshopconfig.ini'
        $localConfigText = Get-Content -LiteralPath $localItemConfig -Raw
        $localItemId = [regex]::Match($localConfigText, '(?m)^\$ITEM_ID\s+(\d{10})\s*$')
        $localOwnerId = [regex]::Match($localConfigText, '(?m)^\$OWNER_ID\s+(\d+)\s*$')
        if (-not $localItemId.Success -or $localItemId.Groups[1].Value -ne $ItemId) {
            throw "The local Workshop item at $wipItem does not match ID $ItemId."
        }
        if (-not $localOwnerId.Success -or $localOwnerId.Groups[1].Value -eq '0') {
            throw "The local Workshop item at $wipItem has no valid owner ID. Open and save the item in game first."
        }
        # The game owns these files. Do not rewrite item metadata or replace its preview.
        if ($localConfigText -notmatch '(?m)^\$END\s*$') { throw "Missing end marker in $localItemConfig" }
        foreach ($line in $itemLines) {
            if ($line -notmatch '^\$(ADD_CUSTOM_TEXT_UTF8|OBJECT_BUILDING)\s+') { continue }
            $pattern = '(?m)^' + [regex]::Escape($line) + '\s*$'
            if ([regex]::Matches($localConfigText, $pattern).Count -ne 1) {
                throw "Expected one declaration in the existing Workshop item: $line"
            }
        }
        Copy-Item -LiteralPath $localItemConfig -Destination $config -Force
    } else {
        $configLines = @($itemLines.ToArray()) + '$END'
        [IO.File]::WriteAllLines($config, [string[]]$configLines, [Text.UTF8Encoding]::new($false))
    }
    $plugins = Join-Path $destination 'plugins'
    New-Item -ItemType Directory -Path $plugins -Force | Out-Null
    Copy-Item -LiteralPath $pluginSource -Destination (Join-Path $plugins 'EarthworksPlanning.dll') -Force
    $manifest = Get-Content -LiteralPath $rmlManifestSource -Raw | ConvertFrom-Json
    $manifest.version = $version
    $manifestText = $manifest | ConvertTo-Json -Depth 16
    [IO.File]::WriteAllText((Join-Path $plugins 'EarthworksPlanning.rml.json'), $manifestText, [Text.UTF8Encoding]::new($false))
    $gui = Join-Path $destination 'media_soviet\gui'
    New-Item -ItemType Directory -Path $gui -Force | Out-Null
    Copy-Item -LiteralPath $menuIcons -Destination $gui -Force
    Copy-Item -LiteralPath $tesmioInstallerSource -Destination (Join-Path $destination 'Install-TesmioPlugin.ps1') -Force
    Copy-Item -LiteralPath $tesmioInstallerWrapperSource -Destination (Join-Path $destination 'Install-TesmioPlugin.cmd') -Force
    Copy-Item -LiteralPath $workshopDescriptionSource -Destination (Join-Path $destination 'description.txt') -Force
    Copy-Item -LiteralPath $playerReadmeSource -Destination (Join-Path $destination 'README.md') -Force
    if (-not $Release) {
        New-PackagePreview $previewSources.ToArray() (Join-Path $destination 'previewimage.png')
    } else {
        Copy-Item -LiteralPath $releaseWorkshopPreviewSource -Destination (Join-Path $destination 'previewimage.png') -Force
        $previewBytes = (Get-Item -LiteralPath (Join-Path $destination 'previewimage.png')).Length
        if ($previewBytes -gt 1MB) { throw "Workshop preview exceeds 1 MB: $previewBytes bytes" }
    }
}

if ($Release) {
    foreach ($document in @('CHANGELOG.md','KNOWN_ISSUES.md','COMPATIBILITY.md','THIRD_PARTY_NOTICES.md')) {
        Copy-Item -LiteralPath (Join-Path $repo $document) -Destination (Join-Path $packageRoot $document) -Force
    }
    Copy-Item -LiteralPath (Join-Path $repo 'LICENSES') -Destination $packageRoot -Recurse -Force
}
if (-not $NativeLanguageCandidate) {
    # Assemble the complete item locally. Copy changed files only, with the DLL last.
    $files = Get-ChildItem -LiteralPath $packageRoot -Recurse -File | Sort-Object { $_.Extension -eq '.dll' }
    foreach ($file in $files) {
        $relative = $file.FullName.Substring($packageRoot.Length + 1)
        if ($Release -and $relative -in @('workshopconfig.ini','previewimage.png')) { continue }
        $target = Join-Path $wipItem $relative
        $expectedHash = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash
        if ((Test-Path -LiteralPath $target -PathType Leaf) -and (Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -eq $expectedHash) { continue }
        New-Item -ItemType Directory -Path (Split-Path $target -Parent) -Force | Out-Null
        Copy-Item -LiteralPath $file.FullName -Destination $target -Force
        if ((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash -ne $expectedHash) { throw "Copy failed: $target" }
    }
}

if ($Release) {
    Write-Host "Release candidate files staged in Workshop item: $wipItem"
    Write-Host 'The existing Workshop configuration and preview are unchanged.'
    Write-Host 'Workshop upload was not performed.'
} else {
    $previewBytes = (Get-Item -LiteralPath (Join-Path $packageRoot 'previewimage.png')).Length
    if ($previewBytes -gt 1MB) { throw "Combined Workshop preview exceeds 1 MB: $previewBytes bytes" }
    Write-Host "Clean playtest package created: $packageRoot"
    if ($NativeLanguageCandidate) {
        Write-Host 'Native language candidate prepared offline. No WIP item, plugin installation, or game files changed.'
    } else {
        Write-Host "Single local game WIP item refreshed: $wipItem"
    }
    Write-Host 'Includes the three buildings, the Tesmio plugin installer, and the RML fallback manifest. Workshop upload was not performed.'
}
