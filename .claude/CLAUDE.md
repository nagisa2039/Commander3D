# CLAUDE.md

Environment and operating notes for Claude Code. Project rules live in the root `CLAUDE.md` (Japanese); read it first. This file is tracked.

## Hard rules

- **Do not run `git commit` or `git push` unless the user explicitly asks in the current turn.** Leave changes in the working tree and propose commit message/split instead. Earlier approvals do not carry over.
- **A commit request ("コミットして") includes a normal `git push` of those commits in the same turn.** It never covers force-push or history rewriting.
- Never rewrite history or force-push without explicit instruction. The remote history is unrelated to local history (see Git state).
- Do not claim anything unverified. Mark unchecked points as "unverified".
- Prefer the dedicated tools (Read / Write / Edit / Glob / Grep) for reading, writing, creating, and searching files. Do not use shell commands (`cat`, `sed -i`, `echo >`, heredocs, `python` one-liners, etc.) for file operations unless the dedicated tools cannot do the job.

## Layout

- Git root: `Commander3D/`. UE project: `Proj/` (`Proj/Commander3D.uproject`). UE paths below are relative to `Proj/`.
- Tracked outside `Proj/`: `.gitignore`, `.gitattributes`, `.mcp.json`, `CLAUDE.md`, `docs/`, `Tests/Core/` (CMake+CTest), `Tools/`.
- Master data: `Proj/Content/Data/` (JSON).

## Modules

- `CommanderDomain` <- `CommanderApplication` <- `Commander3D` (Infrastructure + Presentation); `CommanderTests` (Editor-only Automation).
- Domain/Application: standard C++ only. No `CoreMinimal.h`, `U/A/F` types, `TArray`, `FString`.
- When adding a module, register it in `Commander3D.uproject` `Modules` and in both `Source/*.Target.cs` `ExtraModuleNames` (tests: Editor target only).
- Details: `docs/architecture/overview.md`, `docs/domain/glossary.md`.

## Build environment

- Engine: Launcher (Installed Build) at `C:\Program Files\Epic Games\UE_5.8`, reported 5.8.4. `EngineAssociation` is a GUID.
- Toolchain: VS 18 Community, MSVC 14.51, Windows SDK 10.0.26100. `.vsconfig` is aligned with this (generic `VC.Tools`/`VC.ATL`, `Windows11SDK.26100`).
- Targets: `Commander3D` (Game), `Commander3DEditor` (Editor). `BuildSettingsVersion.V7`, `EngineIncludeOrderVersion.Unreal5_8`, C++20.
- Build verified: `Commander3DEditor Win64 Development` succeeds (~50 s).

```
& "C:\Program Files\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat" Commander3DEditor Win64 Development "$PWD\Proj\Commander3D.uproject" -waitmutex
& "C:\Program Files\Epic Games\UE_5.8\Engine\Binaries\Win64\UnrealEditor.exe" "$PWD\Proj\Commander3D.uproject"
```

Tests:
- CTest (cmake is not on PATH; the script loads vcvars64 first): `Tools\RunCoreTests\run_core_tests.bat` (from the git root; builds into `.claude/temp/core-build`).
- Automation (editor closed): `UnrealEditor-Cmd.exe <uproject> -ExecCmds="Automation RunTests Commander3D; Quit" -unattended -nullrhi -abslog=<git root>\.claude\temp\ue-test.log` (`Proj/Saved/Logs` is denied to Claude).
- Domain purity: `python Tools/CheckDomainPurity/check_domain_purity.py`.

## Git state

- Branch `main`, upstream `origin/main`. `origin` = https://github.com/nagisa2039/Commander3D (public, user's personal repo).
- 2026-11-07: local history was rewritten and force-pushed over `origin/main` (old `0392931`, paths `Commander3D/...`) at user's explicit request. Old remote commit may remain reachable by SHA on GitHub (UNVERIFIED). All commit hashes before that date changed; do not trust older hash references.
- `SecurityToken=` lines were purged from all commits on `main`; generated dirs (`Proj/Intermediate|Saved|Binaries|DerivedDataCache|.vs`) were purged too (a >100MB file blocked the push). Never force-push or rewrite history again without explicit instruction.
- `*.sln` / `*.slnx` are untracked and ignored (generated). `.gitignore` anchors `/Proj/Build/`.
- `.gitattributes`: LF for source/config/data, CRLF for `.bat/.sln/.slnx`, LFS for UE binaries and common art/audio/video. LFS 3.7.1 installed; `Proj/Content/Map/PL_Test.umap` is the first LFS-tracked file.
- `.claude/` is tracked except scratch dirs (gitignored): `.claude/temp/`, `.claude/output/`.
- Conventional Commits. One commit = one rule or one vertical slice. Keep refactor / feature / format / binary changes separate. Commit trailer: `Co-Authored-By: Claude Opus 5.5 <noreply@anthropic.com>`.

## Config state

- `Config/DefaultEngine.ini`: `GameDefaultMap`/`EditorStartupMap` = `/Game/Map/PL_Test.PL_Test`; RayTracing and Substrate off; Lumen GI/Reflection and Virtual Shadow Maps on; DX12 SM6; `ActiveGameNameRedirects` from `TP_Blank`.
- `Commander3D.uproject`: plugin `AndroidFileServer` disabled (editor regenerated its settings incl. SecurityToken).
- `Config/DefaultInput.ini`: Enhanced Input classes; no legacy action/axis mappings.
- `Config/DefaultGame.ini`: `ProjectID` only.
- The editor rewrites `Proj/.vsconfig` and may regenerate ini sections; check `git status` after editor sessions.

## Debugging (vs-debugger MCP)

- MCP servers are installed packages, so root `.mcp.json` has no machine paths: `vsdebugmcp` (.NET tool `VsDebugMcp`), `cmd /c ue-mcp-server` (npm `ue-mcp-server`, `UE_PROJECT: "Proj"`). Install / update: `.claude/knowledge/tooling-mcp-servers.md`.
- MCP server `vs-debugger` (VisualStudioMCP) drives the Visual Studio debugger via EnvDTE. Requires `Proj/Commander3D.sln` open in VS. Full workflow and tool list: @C:\Users\noani\Project\VisualStudioMCP\CLAUDE.md
- Key rule: after asking the human to reproduce, call `wait_for_break` immediately in the same turn; never ask the user to "tell me when it stops". If it returns `running`, call it again.
- To inspect variables, launch with `configuration="DebugGame Editor"`, `platform="Win64"`, `startupProject="Commander3D"` (Development Editor optimizes variables away). Prefer tracepoints; never leave temporary `UE_LOG` / `UE_DEBUG_BREAK` in the code after investigation.

## Unreal Editor operation (unreal / unreal-tools MCP)

- `unreal` (official MCP, HTTP localhost:8000, only while the editor runs) and `unreal-tools` (UnrealEngineMCP; launch/close editor, status, crash report) are registered in root `.mcp.json`. The ClaudeBridge plugin is in `Proj/Plugins/ClaudeBridge`.
- Usage guide (generated): @Proj/CLAUDE.md. Start with `project_status`; launch with `editor_launch`. C++ build/debug is the `vs-debugger` MCP's job, not these.
- Playing the battle in PIE: drive the in-game cursor with console commands (`CommanderCursor DX DY`, `CommanderCursorTo X Y`, `CommanderConfirm`, `CommanderNextUnit`, `CommanderWait`, `CommanderEndPhase`, `CommanderStatus`) via `RunConsoleCommand` (target "pie"), not mouse coordinates. Each prints a `[Cursor]` line with the cell, the unit there, the state and the cells a confirm accepts. Details: `.claude/knowledge/phase8-battle-input.md`.

## Progress

Phases 0-8 (rules, data, campaign, save, battle presentation with cursor input) are done; 0-10 (CI) is open.
Remaining work and its order: `docs/roadmap.md` (roadmap v2, 2026-12-06). Per-phase details: `.claude/knowledge/`.
Rule: after implementing, run CTest, CheckDomainPurity, the UE build and Automation (`Commander3D`), and check in PIE when the screen changes. Commit messages in Japanese; add knowledge at commit time.

## Handover

Full background (Japanese): `.claude/temp/Commander3D_handover.md` (gitignored scratch).
