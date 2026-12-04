[CmdletBinding()]
param([string]$SettingsPath = '')

# Read the existing user setting once during local staging, not during gameplay.
# The plugin writes this key through the Windows profile API; the key and tags
# are ASCII. Get-Content detects UTF-16 BOMs and uses the system ANSI encoding
# for BOM-less files in Windows PowerShell 5.1.
if (-not $SettingsPath) {
    if (-not $env:LOCALAPPDATA) { return 'en' }
    $SettingsPath = Join-Path $env:LOCALAPPDATA 'EarthworksPlanning\settings.ini'
}
if (-not (Test-Path -LiteralPath $SettingsPath -PathType Leaf)) { return 'en' }
try {
    $lines = Get-Content -LiteralPath $SettingsPath -ErrorAction Stop
} catch {
    Write-Warning 'Cannot read Earthworks settings for local facility staging; using English.'
    return 'en'
}
$inEarthworks = $false
foreach ($line in $lines) {
    if ($line -match '^\s*\[([^\]]+)\]\s*$') {
        $inEarthworks = $Matches[1] -eq 'earthworks'
        continue
    }
    if ($inEarthworks -and $line -match '^\s*language\s*=\s*(.*?)\s*$') {
        $tag = $Matches[1].Trim()
        if ($tag.Length -ge 2 -and (($tag[0] -eq '"' -and $tag[-1] -eq '"') -or ($tag[0] -eq "'" -and $tag[-1] -eq "'"))) {
            $tag = $tag.Substring(1, $tag.Length - 2)
        }
        if ($tag -ceq 'de' -or $tag -ceq 'ru') { return $tag }
        return 'en'
    }
}
return 'en'
