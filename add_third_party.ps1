# add_third_party.ps1
# Shows everything under third_party in Solution Explorer, in matching subfolders.
# Edits NTULIB.vcxproj and NTULIB.vcxproj.filters (backups: *.bak). Safe to run again.
# It does not change the build: the MAKEFILE decides what is compiled.
# Close Visual Studio before running it.

$ErrorActionPreference = 'Stop'
$root  = if ($PSScriptRoot) { $PSScriptRoot } else { (Get-Location).Path }
$proj  = Join-Path $root 'NTULIB.vcxproj'
$filt  = Join-Path $root 'NTULIB.vcxproj.filters'
$third = Join-Path $root 'third_party'
$top   = 'Third party'                       # folder name shown in Solution Explorer
$ns    = 'http://schemas.microsoft.com/developer/msbuild/2003'

foreach ($p in $proj, $filt, $third) {
    if (-not (Test-Path -LiteralPath $p)) { throw "Not found: $p. Put this script in the NTULIB folder." }
}

$files = @(Get-ChildItem -LiteralPath $third -Recurse -File | Sort-Object FullName | ForEach-Object {
    $rel = $_.FullName.Substring($third.Length + 1).Replace('/', '\')
    $cut = $rel.LastIndexOf('\')
    [pscustomobject]@{
        Path   = 'third_party\' + $rel
        Filter = if ($cut -lt 0) { $top } else { $top + '\' + $rel.Substring(0, $cut) }
        Type   = if ($_.Extension -in '.h', '.hpp') { 'ClInclude' } else { 'None' }
    }
})

function Open-Xml([string]$path) {
    $x = New-Object System.Xml.XmlDocument
    $x.Load($path)
    # Remove what an earlier run, or adding by hand, put there
    foreach ($n in @($x.GetElementsByTagName('*') | Where-Object {
        $i = $_.GetAttribute('Include')
        ($_.LocalName -eq 'Filter' -and ($i -eq $top -or $i -like "$top\*")) -or
        ($_.LocalName -ne 'Filter' -and $i -match '(^|\\)third_party\\')
    })) { [void]$n.ParentNode.RemoveChild($n) }
    foreach ($g in @($x.GetElementsByTagName('ItemGroup') | Where-Object {
        $_.ChildNodes.Count -eq 0 -and $_.Attributes.Count -eq 0 })) { [void]$g.ParentNode.RemoveChild($g) }
    return $x
}

function Add-Group($x) {
    $g = $x.CreateElement('ItemGroup', $ns)
    $last = @($x.DocumentElement.ChildNodes | Where-Object { $_.LocalName -eq 'ItemGroup' })[-1]
    [void]$x.DocumentElement.InsertAfter($g, $last)
    return $g
}

function Save-Xml($x, [string]$path) {
    Copy-Item -LiteralPath $path -Destination "$path.bak" -Force
    $s = New-Object System.Xml.XmlWriterSettings
    $s.Indent = $true
    $s.Encoding = New-Object System.Text.UTF8Encoding($true)
    $w = [System.Xml.XmlWriter]::Create($path, $s)
    try { $x.Save($w) } finally { $w.Close() }
}

# Project file: the list of files
$x = Open-Xml $proj
$g = Add-Group $x
foreach ($f in $files) {
    $e = $x.CreateElement($f.Type, $ns)
    $e.SetAttribute('Include', $f.Path)
    [void]$g.AppendChild($e)
}

# Filters file: the folders, then which folder each file is in
$y = Open-Xml $filt
$folders = New-Object 'System.Collections.Generic.SortedSet[string]' ([StringComparer]::OrdinalIgnoreCase)
foreach ($f in $files) {
    $parts = $f.Filter.Split('\')
    for ($i = 0; $i -lt $parts.Count; $i++) { [void]$folders.Add(($parts[0..$i] -join '\')) }
}
$g = Add-Group $y
foreach ($d in $folders) {
    $e = $y.CreateElement('Filter', $ns)
    $e.SetAttribute('Include', $d)
    $u = $y.CreateElement('UniqueIdentifier', $ns)
    $u.InnerText = '{' + [guid]::NewGuid().ToString() + '}'
    [void]$e.AppendChild($u)
    [void]$g.AppendChild($e)
}
$g = Add-Group $y
foreach ($f in $files) {
    $e = $y.CreateElement($f.Type, $ns)
    $e.SetAttribute('Include', $f.Path)
    $u = $y.CreateElement('Filter', $ns)
    $u.InnerText = $f.Filter
    [void]$e.AppendChild($u)
    [void]$g.AppendChild($e)
}

Save-Xml $x $proj
Save-Xml $y $filt
Write-Host "Added $($files.Count) files in $($folders.Count) folders. Open the solution in Visual Studio."