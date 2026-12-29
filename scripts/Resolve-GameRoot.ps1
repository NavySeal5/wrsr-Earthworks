function Resolve-EarthworksGameRoot([string]$GameRoot) {
    if ([string]::IsNullOrWhiteSpace($GameRoot)) {
        $repo = Split-Path $PSScriptRoot -Parent
        $candidates = @(
            (Split-Path $repo -Parent),
            (Join-Path ([IO.Path]::GetPathRoot($repo)) 'SteamLibrary\steamapps\common\SovietRepublic'),
            (Join-Path ${env:ProgramFiles(x86)} 'Steam\steamapps\common\SovietRepublic')
        )
    } else {
        $candidates = @($GameRoot)
    }
    foreach ($candidate in $candidates) {
        $donor = Join-Path $candidate 'media_soviet\buildings_types\muddy_construction.ini'
        if (Test-Path -LiteralPath $donor -PathType Leaf) {
            return (Resolve-Path -LiteralPath $candidate).ProviderPath
        }
    }
    throw 'Cannot find the game assets. Specify -GameRoot with the folder that contains media_soviet.'
}
