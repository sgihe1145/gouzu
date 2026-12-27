$ErrorActionPreference = 'Stop'
Set-Location -LiteralPath $PSScriptRoot
function Restore-File([string]$Name, [string[]]$Parts, [string]$Expected) {
    $target = Join-Path $PSScriptRoot $Name
    if (Test-Path -LiteralPath $target) {
        if ((Get-FileHash -LiteralPath $target -Algorithm SHA256).Hash.ToLowerInvariant() -eq $Expected) { Write-Host "Already verified: $Name"; return }
        throw "Existing file differs; move it aside: $Name"
    }
    $temp = $target + '.partial'
    if (Test-Path -LiteralPath $temp) { throw "Existing partial file; move it aside: $temp" }
    try {
        $out = [IO.File]::Open($temp, [IO.FileMode]::CreateNew)
        try {
            foreach ($part in $Parts) {
                $inputFile = [IO.File]::OpenRead((Join-Path $PSScriptRoot $part))
                try { $inputFile.CopyTo($out) } finally { $inputFile.Dispose() }
            }
        } finally { $out.Dispose() }
        if ((Get-FileHash -LiteralPath $temp -Algorithm SHA256).Hash.ToLowerInvariant() -ne $Expected) { throw "SHA-256 mismatch: $Name" }
        Move-Item -LiteralPath $temp -Destination $target
        Write-Host "Verified: $Name"
    } catch { if (Test-Path -LiteralPath $temp) { Remove-Item -LiteralPath $temp }; throw }
}
Restore-File '狗族-Windows.zip' @('parts/windows-zip.part00','parts/windows-zip.part01','parts/windows-zip.part02') '62a4ae443746d539db4049ce50d2c4f2ec4c7e20f3a151545ae8a3c7ccaacea0'
Restore-File '狗族-Windows安装程序.exe' @('parts/windows-setup.part00','parts/windows-setup.part01') '81ad5ee4bf8cf740c11ef72f1444a6c7ecca028dcf39c49980434519e5ad8b9d'
