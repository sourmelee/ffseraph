param([switch]$Check)
$ErrorActionPreference = 'Stop'
$seraph = Split-Path -Parent $PSScriptRoot
$workspace = Split-Path -Parent $seraph
$walk = Join-Path $seraph 'build/mc17-walk/Release/ffseraph_walk.exe'
$android = Join-Path $workspace 'Android'
if (!(Test-Path -LiteralPath $walk -PathType Leaf)) {
    throw 'Build the dedicated walking preview first. See the FFSeraph README.'
}

$original = Join-Path $android 'proper_obb'
$sources = @( @(
    @{ Label = 'Android original'; Root = $original }
    @{ Label = 'Existing Mobile opening assets'; Root = (Join-Path $android 'proper_obb_mobile') }
    @{ Label = 'FFOracle MC17 port'; Root = $original
       Overlay = (Join-Path $android 'proper_obb_mc17_preview/FFOracle Mobile port') }
    @{ Label = 'Accepted MC17 stairs'; Root = $original
       Overlay = (Join-Path $android 'proper_obb_mc17_preview/MC17 stair candidate') }
    @{ Label = 'MC75 Rift gaps highlighted'; Root = $original
       Overlay = (Join-Path $workspace 'reports/mc75_rift_2026-11-06/MC75 Rift gaps')
       MapKeys = @('12:4:2500', '15:0:2500') }
    @{ Label = 'MC75 Rift candidate'; Root = $original
       Overlay = (Join-Path $workspace 'reports/mc75_rift_2026-11-06/MC75 Rift candidate')
       MapKeys = @('12:4:2500', '15:0:2500') }
) | Where-Object {
    (Test-Path -LiteralPath $_.Root -PathType Container) -and
    (!$_.Overlay -or (Test-Path -LiteralPath $_.Overlay -PathType Container))
} )
if (!$sources.Count) { throw 'No preview asset directories were found.' }

$indexCache = @{}
function Read-MapKeys([string]$assetRoot) {
    if (!$indexCache.ContainsKey($assetRoot)) {
        $rows = & $walk $assetRoot --list-maps
        if ($LASTEXITCODE -ne 0) { throw "Could not read the map index in $assetRoot" }
        $indexCache[$assetRoot] = @($rows | ForEach-Object {
            if ($_ -match '^(\d+):(\d+):(-?\d+)$') {
                [pscustomobject]@{ Key = $_; Group = [int]$Matches[1]; Pack = [int]$Matches[2]; Id = [int]$Matches[3] }
            }
        } | Sort-Object Group, Pack, Id -Unique)
    }
    $indexCache[$assetRoot]
}

function Read-SourceMaps($assetSource) {
    Read-MapKeys $assetSource.Root | Where-Object { !$assetSource.MapKeys -or $_.Key -in $assetSource.MapKeys }
}

if ($Check) {
    foreach ($assetSource in $sources) {
        $keys = @(Read-SourceMaps $assetSource)
        if (!$keys.Count) { throw "No indexed maps for $($assetSource.Label)" }
        "$($assetSource.Label) - $($keys.Count) indexed map records"
    }
}

Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing
[Windows.Forms.Application]::EnableVisualStyles()
$form = [Windows.Forms.Form]::new()
$form.Text = 'FFSeraph Map Explorer'
$form.StartPosition = 'CenterScreen'
$form.ClientSize = [Drawing.Size]::new(560, 560)
$form.MinimumSize = [Drawing.Size]::new(480, 420)

$layout = [Windows.Forms.TableLayoutPanel]::new()
$layout.Dock = 'Fill'
$layout.Padding = [Windows.Forms.Padding]::new(12)
$layout.ColumnCount = 1
$layout.RowCount = 6
foreach ($h in 26, 30, 26, 30) {
    [void]$layout.RowStyles.Add([Windows.Forms.RowStyle]::new('Absolute', $h))
}
[void]$layout.RowStyles.Add([Windows.Forms.RowStyle]::new('Percent', 100))
[void]$layout.RowStyles.Add([Windows.Forms.RowStyle]::new('Absolute', 40))
$form.Controls.Add($layout)

$assetLabel = [Windows.Forms.Label]::new()
$assetLabel.Text = 'Artwork'
$assetLabel.TextAlign = 'MiddleLeft'
$assetList = [Windows.Forms.ComboBox]::new()
$assetList.DropDownStyle = 'DropDownList'
$assetList.Dock = 'Fill'
$assetList.AccessibleName = 'Artwork'
foreach ($source in $sources) { [void]$assetList.Items.Add($source.Label) }
$filterLabel = [Windows.Forms.Label]::new()
$filterLabel.Text = 'Filter by map ID or group:pack:ID'
$filterLabel.TextAlign = 'MiddleLeft'
$filterLabel.AutoSize = $true
$filter = [Windows.Forms.TextBox]::new()
$filter.Dock = 'Fill'
$filter.AccessibleName = 'Map filter'

$maps = [Windows.Forms.ListView]::new()
$maps.Dock = 'Fill'
$maps.View = 'Details'
$maps.FullRowSelect = $true
$maps.MultiSelect = $false
$maps.HideSelection = $false
$maps.AccessibleName = 'Matching map records'
[void]$maps.Columns.Add('Map ID', 125)
[void]$maps.Columns.Add('Group', 100)
[void]$maps.Columns.Add('Pack', 100)
$open = [Windows.Forms.Button]::new()
$open.Text = 'Explore selected map'
$open.Dock = 'Right'
$open.Width = 176
$form.AcceptButton = $open

$layout.Controls.Add($assetLabel, 0, 0)
$layout.Controls.Add($assetList, 0, 1)
$layout.Controls.Add($filterLabel, 0, 2)
$layout.Controls.Add($filter, 0, 3)
$layout.Controls.Add($maps, 0, 4)
$layout.Controls.Add($open, 0, 5)

function Show-Maps {
    $selection = if ($maps.SelectedItems.Count) { $maps.SelectedItems[0].Tag }
    $maps.BeginUpdate()
    try {
        $maps.Items.Clear()
        $source = $sources[$assetList.SelectedIndex]
        $search = $filter.Text.Trim()
        foreach ($row in (Read-SourceMaps $source)) {
            if ($search -and !(($row.Id.ToString().Contains($search)) -or $row.Key.Contains($search))) { continue }
            $item = [Windows.Forms.ListViewItem]::new($row.Id.ToString())
            [void]$item.SubItems.Add($row.Group.ToString())
            [void]$item.SubItems.Add($row.Pack.ToString())
            $item.Tag = $row.Key
            [void]$maps.Items.Add($item)
            if ($row.Key -eq $selection) { $item.Selected = $true }
        }
        if ($maps.Items.Count -and !$maps.SelectedItems.Count) { $maps.Items[0].Selected = $true }
    } finally {
        $maps.EndUpdate()
    }
    $open.Enabled = $maps.SelectedItems.Count -gt 0
}

function Open-SelectedMap {
    if (!$maps.SelectedItems.Count) { return }
    $source = $sources[$assetList.SelectedIndex]
    $info = [Diagnostics.ProcessStartInfo]::new($walk)
    $info.UseShellExecute = $false
    $info.CreateNoWindow = $true
    $info.RedirectStandardError = $true
    foreach ($arg in @($source.Root, '--map', $maps.SelectedItems[0].Tag, '--explore', 'yes')) {
        $info.ArgumentList.Add($arg)
    }
    if ($source.Overlay) {
        $info.ArgumentList.Add('--tileset-overlay')
        $info.ArgumentList.Add($source.Overlay)
    }
    $preview = [Diagnostics.Process]::Start($info)
    if ($preview.WaitForExit(200) -and $preview.ExitCode -ne 0) {
        [void][Windows.Forms.MessageBox]::Show($form, $preview.StandardError.ReadToEnd(), 'Map could not open')
    }
    $preview.Dispose()
}

$assetList.add_SelectedIndexChanged({ Show-Maps })
$filter.add_TextChanged({ Show-Maps })
$maps.add_SelectedIndexChanged({ $open.Enabled = $maps.SelectedItems.Count -gt 0 })
$maps.add_DoubleClick({ Open-SelectedMap })
$open.add_Click({ Open-SelectedMap })
$form.add_Shown({
    $assetList.SelectedIndex = 0
    [void]$filter.Focus()
})
if ($Check) {
    $null = $form.Handle
    $null = $maps.Handle
    $assetList.SelectedIndex = 0
    $filter.Text = '12:4:2500'
    if ($maps.Items.Count -ne 1 -or $maps.Items[0].Tag -ne '12:4:2500' -or !$open.Enabled) {
        throw 'The exact-key map filter did not select the Rift.'
    }
    $rift = $assetList.Items.IndexOf('MC75 Rift candidate')
    if ($rift -ge 0) {
        $assetList.SelectedIndex = $rift
        if ($maps.SelectedItems[0].Tag -ne '12:4:2500') { throw 'Artwork switching lost the selected map.' }
        $filter.Clear()
        if ($maps.Items.Count -ne 2) { throw 'The partial Rift overlay is available outside its reviewed maps.' }
    }
    'Picker controls and exact-key filtering passed.'
} else {
    [void]$form.ShowDialog()
}
$form.Dispose()
