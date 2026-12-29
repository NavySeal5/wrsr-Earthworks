# Regenerate all three Terrain tools buttons and their open states.
[CmdletBinding()]
param([string] $OutputDirectory)
if (-not $OutputDirectory) {
    $OutputDirectory = Join-Path (Split-Path $PSScriptRoot -Parent) 'assets\gui'
}
$ErrorActionPreference = 'Stop'
if (-not ('EarthworksMenuArt' -as [type])) {
    Add-Type -AssemblyName System.Drawing
    $references = @('System.Drawing.dll')
    if ($PSVersionTable.PSEdition -eq 'Core') {
        $references += 'System.Drawing.Common.dll', 'System.Drawing.Primitives.dll', 'System.Numerics.Vectors.dll'
        foreach ($file in 'System.Private.Windows.Core.dll', 'System.Private.Windows.GdiPlus.dll') {
            if (Test-Path -LiteralPath (Join-Path $PSHOME $file)) { $references += $file }
        }
    }
    Add-Type -Path (Join-Path $PSScriptRoot 'EarthworksMenuArt.cs') -ReferencedAssemblies $references
}
[EarthworksMenuArt]::new().Generate($ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($OutputDirectory))
