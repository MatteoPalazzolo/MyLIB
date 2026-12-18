$ProjPath          = ".\mylib.uvprojx"
$SourceDir         = ".\Source"
$UpdateIncludePath = $true

Copy-Item -LiteralPath $ProjPath -Destination "$ProjPath.bak" -Force

$projFull   = (Resolve-Path -LiteralPath $ProjPath).Path
$projRoot   = Split-Path -Parent $projFull
$sourceFull = (Resolve-Path -LiteralPath $SourceDir).Path

[xml]$xml = Get-Content -LiteralPath $projFull -Raw

$files = Get-ChildItem -LiteralPath $sourceFull -Recurse -File |
    Where-Object { $_.Extension.ToLowerInvariant() -in ".c", ".h", ".s", ".cpp" }

$byFolder = $files | Group-Object {
    $relDir = [System.IO.Path]::GetRelativePath($sourceFull, $_.DirectoryName)
    if ($relDir -eq ".") { "." } else { $relDir -replace "\\", "/" }
}

# IncludePath: .\Source + tutte le sottocartelle che contengono almeno un file sorgente/header
$includeDirs = @(
    ".\Source"
    ($files | Select-Object -ExpandProperty DirectoryName -Unique | Sort-Object | ForEach-Object {
        $rel = [System.IO.Path]::GetRelativePath($projRoot, $_) -replace "/", "\"
        ".\$rel"
    })
) | Select-Object -Unique
$includePathString = $includeDirs -join ";"

foreach ($target in $xml.Project.Targets.Target) {
    # 1. Aggiorna <Groups>
    $groupsNode = $target.Groups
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
                ".c"    { "1" }
                ".s"    { "2" }
                ".h"    { "5" }
                ".cpp"  { "8" }
                default { "5" }
            }
            [void]$fileNode.AppendChild($ft)

            $fp = $xml.CreateElement("FilePath")
            $relFromProj = [System.IO.Path]::GetRelativePath($projRoot, $f.FullName) -replace "/", "\"
            $fp.InnerText = ".\$relFromProj"
            [void]$fileNode.AppendChild($fp)

            [void]$filesNode.AppendChild($fileNode)
        }

        [void]$group.AppendChild($filesNode)
        [void]$groupsNode.AppendChild($group)
    }

    # 2. (Opzionale) Aggiorna <IncludePath> in Cads
    if ($UpdateIncludePath) {
        $cadsInclude = $target.TargetOption.TargetArmAds.Cads.VariousControls.IncludePath
        if ($null -ne $cadsInclude) {
            $target.TargetOption.TargetArmAds.Cads.VariousControls.IncludePath = $includePathString
        }
    }
}

# Salva con indentazione a 2 spazi e UTF-8 senza BOM (compatibile con Keil uVision)
$settings = New-Object System.Xml.XmlWriterSettings
$settings.Indent = $true
$settings.IndentChars = "  "
$settings.Encoding = New-Object System.Text.UTF8Encoding($false)

$writer = [System.Xml.XmlWriter]::Create($projFull, $settings)
try {
    $xml.Save($writer)
} finally {
    $writer.Close()
}