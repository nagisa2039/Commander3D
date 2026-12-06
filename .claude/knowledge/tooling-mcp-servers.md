# Tooling: MCP servers for the editor and debugger (2026-12-06)

Root `.mcp.json` (tracked) starts every server by command name; no machine-specific path.

| server | kind | command | env | source repo (local, not yet under git) |
|---|---|---|---|---|
| `vs-debugger` | stdio | `vsdebugmcp` | `VSMCP_SOLUTION=\Commander3D.sln` | `C:\Users\<you>\Project\VisualStudioMCP` (.NET tool `VsDebugMcp` 0.1.0) |
| `unreal` | http | `http://localhost:8000/mcp` | - | Epic's official MCP (engine plugin `ModelContextProtocol`, started by `editor_launch`) |
| `unreal-tools` | stdio | `cmd /c ue-mcp-server` | `UE_PROJECT=Proj` | `C:\Users\<you>\Project\UnrealEngineMCP` (npm `ue-mcp-server` 0.4.0) |

## Install on a new machine (until published)
- `UnrealEngineMCP\mcp-server`: `npm install; npm pack; npm install -g .\ue-mcp-server-0.4.0.tgz` (pack bundles `templates/` and `build/ClaudeBridge` without .pdb/Intermediate; staged copies are removed by `postpack`).
- `VisualStudioMCP`: `dotnet pack src\VsDebugMcp -c Release; dotnet tool install -g VsDebugMcp --add-source .\nupkg`.
  If a running server locks `bin\Release`, add `--artifacts-path <other dir>`.
- Reopen Claude Code to load `.mcp.json`.

## Decisions
- M1: packages, not env vars: `.mcp.json` is shareable and needs no per-machine edits.
- M2: `cmd /c` for the npm command: npm installs a `.cmd` shim on Windows.
- M3: VsDebugMcp TFM `net10.0` (was `net10.0-windows`): `PackAsTool` rejects OS-specific TFMs (NETSDK1146). Windows-only declared via assembly `SupportedOSPlatform("windows")`.
- M4: do not use `npx -y <name>` before the packages are published: an unclaimed name could be taken by someone else (names were free on npm / NuGet on 2026-12-06).
- M5: `ue-mcp-server` decides "installed" by `templates/CLAUDE.md` next to `dist/` (`resolveAssetRoot` in `config.ts`); installed -> `project_setup` writes `cmd /c ue-mcp-server` into `.mcp.json`, checkout -> `node <repo>/mcp-server/dist/index.js`.
- `Proj/Plugins/ClaudeBridge` (source + .uplugin) is tracked: `.uproject` enables it, so the project needs it to open. Its `Binaries/`, `Intermediate/` are ignored.

## Verified (2026-12-06)
- Both commands start over stdio with the `.mcp.json` settings (initialize + tools/list); `project_setup` dry run from the installed package finds its template and plugin; checkout mode still resolves the repository root.
- Claude Code (desktop app) starts stdio servers with cwd = the folder it was opened in (`C:\...\Commander3D`): the
  vs-debugger MCP log (`%LOCALAPPDATA%\claude-cli-nodejs\Cache\<project>\mcp-logs-vs-debugger\*.jsonl`) shows the .NET
  host's `Content root path` = that folder. So `UE_PROJECT=Proj` works when Claude Code is opened at the repo root
  (opened in another folder, it would not).
- VsDebugMcp `net10.0` build with VS 18 running `Commander3D.sln`: `list_vs_instances` (same result as the old
  `-windows` build), `set_breakpoint` / `list_breakpoints` / `clear_breakpoints` all OK.
- UNVERIFIED: debugging-session tools of the `net10.0` build (`launch`, `wait_for_break`, `get_locals`, stepping) — not
  run (they start another editor under the debugger); first Claude Code start with the new `.mcp.json` (needs a restart).

## Not done
- `git init` / GitHub for both repos; `npm publish`, `dotnet nuget push` (need the user's accounts); LICENSE file for `ue-mcp-server`.
