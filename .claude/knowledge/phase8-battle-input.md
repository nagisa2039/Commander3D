# Phase 8h: playable battle in PIE (2026-12-06)

First time the battle is played in the editor (PIE). Rules stay in the Domain; the new classes only turn input into
`UCommanderBattleController` calls. Editor work is done through the `unreal` MCP (user agreed: editing assets *through
the editor* counts as "handle binary assets in the editor" under rule 7; saving only after the user confirms).

## Added (module Commander3D, `Presentation/`)
- `UCommanderBattleInput` (UObject, no World): selection state `Idle -> UnitSelected -> UnitMoved`.
  - Idle: click a player unit that has not acted -> UnitSelected (or UnitMoved if it already moved).
  - UnitSelected: click a movable cell -> `MoveUnit` (own cell = stay; the Domain accepts a move to the own cell);
    click another player unit -> switch; anything else -> drop the selection.
  - UnitMoved: click an attackable enemy -> `AttackUnit`; click itself -> `WaitUnit`; stray click -> nothing.
    `Cancel` drops the selection but the move stays (no undo, original-FE style). `WaitSelected`, `OpenChestSelected`, `EndPhase`.
  - Highlight: movable cells (UnitSelected) / cells of attackable enemies (UnitMoved). `OnSelectionChanged` delegate.
  - Test `Commander3D.Presentation.BattleInput` (written first; failed against a stub, then green).
- `ACommanderPlayerController`: mouse cursor; left click -> deproject the cursor onto the board's horizontal plane ->
  `WorldToCell` -> `ClickCell` (outside the board = cancel); right click cancel, W wait, C chest, E end phase (legacy
  `BindKey` on the input component). Spawns a fixed top-down `ACameraActor` framing the map (pitch 60, looking toward -Y
  so X runs left to right). Battle log / Victory / Defeat are shown with `AddOnScreenDebugMessage` + `LogTemp` until a HUD exists.
  Console exec commands for testing without a mouse: `CommanderClick X Y`, `CommanderCancel`, `CommanderWait`, `CommanderChest`, `CommanderEndPhase`.
  The member is `BoardCamera` (`Camera` shadows `APlayerController::Camera`, UHT error).
- `ACommanderBattleGameMode` (development start-up): `StartPlay` starts `DevCampaignName` (default `test_campaign`) if
  no campaign runs, deploys roster units up to the limit if none is deployed, `StartBattle` on the first board, then
  `AttachToBoard` on every `ACommanderPlayerController`. `DefaultPawnClass = nullptr`.

## Fix
- `ACommanderBattleBoard::StartBattle` cleared the tile pieces *after* `BeginBattle` had redrawn, so tiles were missing
  until the next change. It now redraws after clearing.

## Editor (via MCP, one undo scope)
- `BP_CommanderGameMode` reparented to `CommanderBattleGameMode`, its `PlayerControllerClass` = `BP_CommanderPlayerController_C`.
- `BP_CommanderPlayerController` reparented to `CommanderPlayerController`.
- `PL_Test` WorldSettings `DefaultGameMode` = `BP_CommanderGameMode_C`; added `DirectionalLight` (atmosphere sun),
  `SkyLight` (real-time capture), `SkyAtmosphere`. `BP_BattleBoard` (parent `CommanderBattleBoard`) was already placed at the origin.

## Verified (2026-12-06)
- Automation `Commander3D` 20/20, CTest 21/21, CheckDomainPurity OK, Commander3DEditor build OK.
- PIE: board, walls, costly terrain, units, chests, shop render; movable-cell highlight; move + chest (+300 gold);
  enemy phase; attack by clicks (select -> stay -> click enemy); defeat reported ("Defeat..."). No warnings in the log.
  Driven by the console exec commands through `ClaudeBridge.RunConsoleCommand` (target "pie").
- Real mouse / keys (2026-12-06, computer-use on the PIE viewport, BP_CommanderPlayerController): left click selects the
  right unit and moves to the clicked cell (deprojection OK), right click cancels, C opens the chest, W waits, E ends the
  phase. Legacy `BindKey` works under Enhanced Input. No warnings in the log.

## Notes
- `CaptureViewport` captures the editor world, not the PIE view; to see PIE use a desktop screenshot (computer-use, `unrealeditor.exe`, monitor "BenQ GL2460").
- `Proj/Saved/Logs` is denied to Claude; write test logs with `-abslog=<.claude/temp/...>`.
- Not done: HUD / unit info / menus (WBP_*), retry / next chapter after the result, animation, title & preparation flow.
