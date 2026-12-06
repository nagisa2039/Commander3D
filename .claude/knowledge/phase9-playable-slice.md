# Phase 9: playable vertical slice (2026-12-06)

Roadmap v2 (`docs/roadmap.md`): build a playable title -> preparation -> battle -> result -> next chapter loop before
adding rules. Rule 7 changed: `.uasset` / `.umap` may be created, edited and saved inside the editor (MCP included),
never by rewriting files; binary changes go in their own `chore(content)` commit.

## 9-0: docs and UMG spike
- Docs: root `CLAUDE.md` (rule 7, roadmap pointer), `.claude/CLAUDE.md` (layout, modules, test commands, progress,
  trailer), `docs/architecture/overview.md` (actual modules / Presentation), new `docs/roadmap.md`,
  `Proj/CLAUDE.md` (saving allowed, set_properties / UMG notes).
- New `Tools/RunCoreTests/run_core_tests.bat` (tracked replacement of the scratch `runcore.bat`): loads vcvars64,
  builds `Tests/Core` into `.claude/temp/core-build`, runs CTest. It prints a harmless "'vswhere.exe' is not recognized".
- UMG through the official MCP works (`UMGToolSet.UMGToolSet`, not listed in the generated guide before):
  - `AddWidget` (root when no parent; returns widget / slot refPaths like `/Game/UI/WBP_Battle.WBP_Battle:WidgetTree.Root`),
    `RemoveWidget`, `CompileWidgetBlueprint`, `CreateWidgetBlueprint`, `ToggleWidgetAsVariable`, `BindToEventProperty`.
  - Properties: `ObjectTools.set_properties` with `values` as a JSON **string** and the lower-camel names from
    `list_properties` (`{"text": "..."}`); passing an object or `Text` silently returns false.
  - Reparent: `BlueprintTools.set_parent` (exists; not yet tried on a widget). Save: `AssetTools.save_assets`.
  - The spike was removed again; `WBP_Battle.uasset` was restored with `git checkout` (no change kept).
- Decision: UI = C++ `UUserWidget` subclasses (`BindWidget`) + WBP layouts built through UMGToolSet.

## 9-1: result flow (retry / next chapter)
- `UCommanderBattleInput`: new state `BattleOver`, entered from the controller's `OnFinished` (bound in
  `SetController`; also entered when attached to an already finished battle). Nothing but continue is accepted;
  `Cancel` / `ClearSelection` keep the state, only `SetController` leaves it. `CanContinue()` = BattleOver and the
  campaign step is Retry or NextChapter.
- `ACommanderBattleGameMode::StartCampaignBattle()` (split out of `StartPlay`): deploy roster units if nobody is
  deployed, `Board->StartBattle()`, `AttachToBoard` on every player controller. Used at start and after a battle.
- `ACommanderPlayerController`: confirm (any device / `CommanderConfirm`) in BattleOver calls `ContinueAfterBattle`
  -> `StartCampaignBattle`. `AttachToBoard` may be called again for the same board (re-attaches the input, shows
  "<chapter> - Turn 1"). Result message: "Victory!/Defeat... Confirm to retry the chapter. / Confirm to go to the next
  chapter. / The campaign is cleared." Status line: `state over lost, Confirm to retry the chapter.`
- Test `Commander3D.Presentation.BattleInput` extended first (red: 3 failures against a stub), then green.

### Verified (2026-12-06)
- CTest 21/21, Commander3DEditor build OK, Automation `Commander3D` 20/20, Presentation tests 3 more runs green.
- PIE (console via `ProgrammaticToolset.execute_tool_script` looping `RunConsoleCommand`): defeat -> confirm ->
  "Test Chapter - Turn 1", fresh battle; 6 retries in a row worked.
- UNVERIFIED in PIE: victory -> "campaign cleared" (the sample chapter was not won by the simple script; the
  automation test covers it only when its random battle is won) and NextChapter (test_campaign has one chapter;
  a second chapter comes with 9-6 / 9-7).
- Spamming Exec commands logs `LogConsoleManager` "Performance warning: Many (31) failed FindConsoleObject()" — caused
  by the console driving (Exec functions are not console objects), not by the game.

## Notes
- `ProgrammaticToolset.execute_tool_script` runs a sandboxed Python `run()` that may call any tool with
  `execute_tool("<Toolset>.<Tool>", json)`: good for long console-driven PIE sequences in one call.
- `Build.bat` needs the absolute `.uproject` path when the shell's working directory has drifted.
