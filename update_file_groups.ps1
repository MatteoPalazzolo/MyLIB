#Requires -Version 7.0

$ProjPath             = ".\mylib.uvprojx"
$SourceDir            = ".\Source"
$UpdateAsmIncludePath = $false   # Imposta a $true per aggiornare anche gli include dell'assembler (Aads)

function Format-KeilPath([string]$BaseDir, [string]$TargetPath) {
    $rel = [System.IO.Path]::GetRelativePath($BaseDir, $TargetPath) -replace '/', '\'
    if ($rel -eq '.') {
        return '.\'
    }
    if ($rel.StartsWith('..') -or [System.IO.Path]::IsPathRooted($rel)) {
        return $rel
    }
    return ".\$rel"
}

function Set-IncludePathNode($XmlDoc, $VariousControlsNode, [string]$Value) {
    if ($null -eq $VariousControlsNode) { return }
    $node = $VariousControlsNode.SelectSingleNode("IncludePath")
    if ($null -eq $node) {
        $node = $XmlDoc.CreateElement("IncludePath")
        [void]$VariousControlsNode.AppendChild($node)
    }
    $node.InnerText = $Value
}

$projFull   = (Resolve-Path -LiteralPath $ProjPath).Path
$projRoot   = Split-Path -Parent $projFull
$sourceFull = (Resolve-Path -LiteralPath $SourceDir).Path

Copy-Item -LiteralPath $projFull -Destination "$projFull.bak" -Force

[xml]$xml = Get-Content -LiteralPath $projFull -Raw

# 1. Raccoglie .\Source e tutte le sottocartelle (anche vuote)
$allDirs = @(
    $sourceFull
    Get-ChildItem -LiteralPath $sourceFull -Recurse -Directory | Select-Object -ExpandProperty FullName
)
$includePathString = (
    $allDirs |
        ForEach-Object { Format-KeilPath $projRoot $_ } |
        Select-Object -Unique |
        Sort-Object
) -join ';'

# 2. Raccoglie tutti i file .c, .h, .s (inclusi .S) sotto Source
$files = Get-ChildItem -LiteralPath $sourceFull -Recurse -File |
    Where-Object { $_.Extension.ToLowerInvariant() -in '.c', '.h', '.s' }

$byFolder = $files | Group-Object {
    $relDir = [System.IO.Path]::GetRelativePath($sourceFull, $_.DirectoryName)
    if ($relDir -eq '.') { '.' } else { $relDir -replace '\\', '/' }
}

$targets = @($xml.Project.Targets.Target)
foreach ($target in $targets) {
    # Aggiorna il blocco Groups
    $groupsNode = $target.SelectSingleNode("Groups")
    if ($null -eq $groupsNode) {
        $groupsNode = $xml.CreateElement("Groups")
        [void]$target.AppendChild($groupsNode)
    }
    $groupsNode.RemoveAll()

    foreach ($bucket in ($byFolder | Sort-Object Name)) {
        $group = $xml.CreateElement("Group")

        $nameNode = $xml.CreateElement("GroupName")
        $nameNode.InnerText = $bucket.Name
        [void]$group.AppendChild($nameNode)

        $filesNode = $xml.CreateElement("Files")
        foreach ($f in ($bucket.Group | Sort-Object Name)) {
            $fileNode = $xml.CreateElement("File")

            $fn = $xml.CreateElement("FileName")
            $fn.InnerText = $f.Name
            [void]$fileNode.AppendChild($fn)

            $ft = $xml.CreateElement("FileType")
            $ft.InnerText = switch ($f.Extension.ToLowerInvariant()) {
                '.c' { '1' }
                '.s' { '2' }
                '.h' { '5' }
            }
            [void]$fileNode.AppendChild($ft)

            $fp = $xml.CreateElement("FilePath")
            $fp.InnerText = Format-KeilPath $projRoot $f.FullName
            [void]$fileNode.AppendChild($fp)

            [void]$filesNode.AppendChild($fileNode)
        }

        [void]$group.AppendChild($filesNode)
        [void]$groupsNode.AppendChild($group)
    }

    # Aggiorna IncludePath del compilatore C (Cads)
    $cadsVC = $target.SelectSingleNode("TargetOption/TargetArmAds/Cads/VariousControls")
    Set-IncludePathNode $xml $cadsVC $includePathString

    # Opzionale: aggiorna IncludePath dell'assembler (Aads)
    if ($UpdateAsmIncludePath) {
        $aadsVC = $target.SelectSingleNode("TargetOption/TargetArmAds/Aads/VariousControls")
        Set-IncludePathNode $xml $aadsVC $includePathString
    }
}

$settings = [System.Xml.XmlWriterSettings]::new()
$settings.Indent = $true
$settings.IndentChars = "  "
$settings.Encoding = [System.Text.UTF8Encoding]::new($false)

$writer = [System.Xml.XmlWriter]::Create($projFull, $settings)
try {
    $xml.Save($writer)
} finally {
    $writer.Close()
}

Write-Host "Aggiornati $($targets.Count) target con $(($includePathString -split ';').Count) include path."