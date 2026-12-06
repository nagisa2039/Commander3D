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

## Phase 8i: in-game cursor and gamepad (2026-12-06)
Every device moves one cell cursor; "confirm" = `ClickCell(cursor)`. Claude drives the same cursor through console
commands instead of mouse coordinates.
- `UCommanderBattleInput`: `GetCursor`, `MoveCursor(DX, DY)` / `SetCursor(X, Y)` (stay inside the map, false otherwise),
  `Confirm`, `CycleReadyUnit(Dir)` (player units that have not acted, wraps), `ResetCursor` (first ready player unit;
  called by `SetController` and after a successful `EndPhase`), `OnCursorChanged`. UI state only, no rule.
  Test `Commander3D.Presentation.BattleInput` extended first (failed against stubs, then green).
- `ACommanderBattleBoard::SetCursorCell`: yellow frame of 4 thin bars, built once and only moved (not part of `Redraw`).
- `ACommanderPlayerController` (legacy `BindKey`, no new asset):

  | action | gamepad | keyboard | mouse |
  |---|---|---|---|
  | move cursor | left stick / d-pad | arrows | hover (only while the mouse moves) |
  | confirm | A | Enter / Space | left click |
  | cancel | B | Backspace (not Esc: ends PIE) | right click |
  | wait / chest | X / Y | W / C | - |
  | next / prev ready unit | RB / LB | Tab / Shift+Tab | - |
  | end phase | Menu | E | - |

  Directions are polled in `PlayerTick` (stick threshold 0.5) and repeat after 0.25 s every 0.08 s. Screen up = row - 1
  (camera looks along -Y). Pad / key input hides the OS cursor; moving the mouse shows it again. A resting mouse never
  takes the cursor.
- Status line (on-screen, fixed key, replaced in place) and `LogTemp` line:
  `[Cursor] <command> -> ok|ignored|blocked | cursor (x,y) <unit> | state <idle|selected #id move-to (x,y)...|moved #id targets (x,y)...> | turn N <player|enemy|over> phase`.
  The highlighted cells are listed so a console user knows which cells a confirm accepts.
- Console: `CommanderCursor DX DY`, `CommanderCursorTo X Y`, `CommanderConfirm`, `CommanderNextUnit`, `CommanderPrevUnit`,
  `CommanderStatus` (+ the older `CommanderClick` (now also moves the cursor), `CommanderCancel`, `CommanderWait`,
  `CommanderChest`, `CommanderEndPhase`). `ClaudeBridge.RunConsoleCommand` (target "pie") returns the `[Cursor]` line
  in `logLines`, so no separate `ReadLog` is needed.

### Verified (2026-12-06)
- Automation `Commander3D` 20/20, CTest 21/21, CheckDomainPurity OK, Commander3DEditor build OK (before the
  move-to/targets part of the status line).
- PIE, console only: next unit -> select -> cursor move -> move -> chest; select -> move next to the boss -> attack
  (targets listed, hit logged). Cursor frame and status line visible on screen.
- PIE, real keyboard / mouse (computer-use): Tab, Enter (select, move, wait on itself), Down, held Right (repeats, stops
  at the map edge), mouse hover moves the cursor, E ends the phase and turn 2 starts with the cursor on a ready unit.
  No warnings in the log.
- The move-to/targets status text was added afterwards (checked in PIE with Live Coding); after closing the editor,
  Commander3DEditor build OK and Automation `Commander3D` 20/20 on the final source.
- UNVERIFIED: a real gamepad (Claude cannot press one).

## Notes
- Live Coding through MCP: toolset `LiveCodingToolset.LiveCodingToolset`, tool `CompileLiveCoding` (the generated
  `Proj/CLAUDE.md` says `LiveCodingToolset.CompileLiveCoding`, which is "not found"). After a Live Coding compile, UBT
  refuses to build until the editor exits.
- computer-use `open_application("Unrealeditor")` starts a *new*, empty editor (project browser) when the project's
  editor is not the one it finds; that stray instance also holds Live Coding and blocks UBT. Bring the editor forward
  some other way (e.g. click its taskbar window) or check for extra `UnrealEditor.exe` processes afterwards.
- `CaptureViewport` captures the editor world, not the PIE view; to see PIE use a desktop screenshot (computer-use, `unrealeditor.exe`, monitor "BenQ GL2460").
- `Proj/Saved/Logs` is denied to Claude; write test logs with `-abslog=<.claude/temp/...>`.
- Not done: HUD / unit info / menus (WBP_*), retry / next chapter after the result, animation, title & preparation flow,
  camera scrolling for maps larger than the screen.
