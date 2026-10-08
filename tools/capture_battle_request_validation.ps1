$ErrorActionPreference = 'Stop'
$seraphRoot = Split-Path -Parent $PSScriptRoot
Push-Location $seraphRoot
try {
    $seraphUtf8 = [Text.UTF8Encoding]::new($false)
    function Invoke-ScriptProof([string]$Name, [string]$Program, [string[]]$Arguments) {
        $seraphLog = Join-Path $seraphRoot "build/battle-request-$Name.log"
        & $Program @Arguments *> $seraphLog
        if ($LASTEXITCODE -ne 0) { throw "$Program failed with exit $LASTEXITCODE; see $seraphLog" }
        $seraphText = [IO.File]::ReadAllText($seraphLog).TrimEnd() + "`n"
        [IO.File]::WriteAllText($seraphLog, $seraphText, $seraphUtf8)
    }
    # Preserve output from the one required full CTest run. Do not rerun passing
    # contracts merely to collect their diagnostic evidence.
    $seraphCtest = [IO.File]::ReadAllText((Join-Path $seraphRoot 'build/Testing/Temporary/LastTest.log'))
    $seraphSections = [regex]::Split($seraphCtest, '(?m)^(?=\d+/\d+ Testing:)')
    function Save-ScriptTest([string]$Name, [string]$Test) {
        $seraphMatch = @($seraphSections | Where-Object { $_ -match ('^\d+/\d+ Testing: '+[regex]::Escape($Test)+'\r?\n') })
        if ($seraphMatch.Count -ne 1 -or $seraphMatch[0] -notmatch '(?m)^Test Passed\.\r?$') { throw "Missing passed CTest evidence: $Test" }
        $seraphOutput = [regex]::Match($seraphMatch[0], '(?s)Output:\r?\n-+\r?\n(.*?)<end of output>')
        if (-not $seraphOutput.Success) { throw "Missing CTest output: $Test" }
        [IO.File]::WriteAllText((Join-Path $seraphRoot "build/battle-request-$Name.log"), $seraphOutput.Groups[1].Value.TrimEnd()+"`n", $seraphUtf8)
    }
    $seraphCases = @(
        @{ name='request-tests'; test='battle_action_request_contracts' },
        @{ name='field-param-tests'; test='battle_field_param_contracts' },
        @{ name='turn-tests'; test='battle_scheduler_turn_contracts' },
        @{ name='script-tests'; test='battle_script_runtime_contracts' },
        @{ name='phase-tests'; test='battle_scheduler_main_contracts' },
        @{ name='message-tests'; test='battle_message_contracts' },
        @{ name='scheduler-tests'; test='battle_scheduler_start_contracts' },
        @{ name='main-tests'; test='battle_main_controls_wait_contracts' },
        @{ name='tail-tests'; test='battle_main_tail_contracts' },
        @{ name='screen-tests'; test='battle_screen_contracts' },
        @{ name='fade-tests'; test='battle_fade_contracts' },
        @{ name='startup'; test='battle_startup_contracts' },
        @{ name='timing'; test='battle_timing_contracts' },
        @{ name='appearance'; test='battle_appearance_contracts' },
        @{ name='background'; test='battle_background_contracts' },
        @{ name='initiative'; test='battle_initiative_contracts' },
        @{ name='render'; test='battle_render_contracts' },
        @{ name='enemy'; test='battle_enemy_contracts' },
        @{ name='player'; test='battle_player_model_contracts' },
        @{ name='init'; test='battle_init_prefix_contracts' }
    )
    $seraphCombined = ''
    foreach ($seraphCase in $seraphCases) {
        Save-ScriptTest $seraphCase.name $seraphCase.test
        $seraphCombined += [IO.File]::ReadAllText((Join-Path $seraphRoot "build/battle-request-$($seraphCase.name).log"))
    }
    [IO.File]::WriteAllText((Join-Path $seraphRoot 'build/battle-request-contract-tests.log'), $seraphCombined, $seraphUtf8)
    Save-ScriptTest 'lifecycle' 'field_map_lifecycle_contracts'
    Save-ScriptTest 'battle-inventory' 'oracle_conformance'
    Save-ScriptTest 'field-inventory' 'event_oracle_inventory'
    Save-ScriptTest 'story-render' 'field_story_render_contracts'
    Save-ScriptTest 'story-presentation' 'field_story_presentation_contracts'
    $seraphKeys = @('--confirm-tick','533','--key-tick','700','--key-tick','800','--key-tick','1360','--key-tick','2000','--key-tick','2200','--key-tick','3000','--key-tick','3200','--key-tick','3600','--key-tick','3800','--key-tick','4000','--key-tick','4200')
    Invoke-ScriptProof 'mid-preview' './build/Release/ffseraph_narration.exe' (@('../Android/proper_obb','--snapshot','build/battle-request-mid-preview.png','--tick','4310') + $seraphKeys)
    foreach ($seraphView in @('preview','field-preview')) {
        $seraphArgs = @('../Android/proper_obb','--snapshot',"build/battle-request-$seraphView.png",'--tick','5000') + $seraphKeys
        if ($seraphView -eq 'field-preview') { $seraphArgs += @('--battle-view','0') }
        Invoke-ScriptProof $seraphView './build/Release/ffseraph_narration.exe' $seraphArgs
        Copy-Item -LiteralPath 'build/Release/opening-preview-last-stop.txt' -Destination "build/battle-request-$seraphView-stop.txt"
    }
    foreach ($seraphName in @('build','request-tests','field-param-tests','turn-tests','script-tests','phase-tests','message-tests','scheduler-tests','main-tests','tail-tests','screen-tests','fade-tests','contract-tests','lifecycle','battle-inventory','field-inventory','story-render','story-presentation','mid-preview','preview','field-preview')) {
        $seraphPath = Join-Path $seraphRoot "build/battle-request-$seraphName.log"
        $seraphClean = [regex]::Replace([IO.File]::ReadAllText($seraphPath), '(?m)[ \t]+(?=\r?$)', '').TrimEnd()+"`n"
        [IO.File]::WriteAllText($seraphPath, $seraphClean, $seraphUtf8)
        Copy-Item -LiteralPath $seraphPath -Destination "reports/battle-request-$seraphName.log"
    }
    foreach ($seraphView in @('mid-preview','preview','field-preview')) {
        Copy-Item -LiteralPath "build/battle-request-$seraphView.png" -Destination "reports/battle-request-$seraphView.png"
        if ($seraphView -ne 'mid-preview') {
            Copy-Item -LiteralPath "build/battle-request-$seraphView-stop.txt" -Destination "reports/battle-request-$seraphView-stop.txt"
        }
    }
    Write-Output 'Captured focused contracts, actual opening lifecycle, inventories, mid-startup and final battle/field previews. Run the frozen hash audit next.'
} finally { Pop-Location }
