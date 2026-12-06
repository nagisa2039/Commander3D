<!-- unreal-engine-mcp:begin -->
## Unreal Engine の操作（UnrealEngineMCP）

このプロジェクトでは、2つの MCP サーバーで Unreal Editor を操作する。

- `unreal`: Epic 公式の MCP（エディタ内で動く）。エディタ内の操作はすべてこちら。
  ClaudeBridge プラグインが `ClaudeBridge.ClaudeEditorToolset`（状態、ログ、コンソール、Undo）を追加している。
- `unreal-tools`: エディタの起動・終了、プロジェクトの初期設定、エディタ停止中のログ確認。

### 進め方
1. 最初に `unreal-tools` の `project_status` を呼ぶ。`warnings` があれば先に解消する。
   エディタが動いていなければ `editor_launch` で起動する（公式 MCP と英語 UI を自動で有効にする）。
2. 編集は公式ツールを使う: `list_toolsets` → ツールを調べる → `call_tool`。
   - **ツールを調べるときは `unreal-tools` の `toolset_tools` を使う**（名前・要約・必須引数の一覧。`tools` を指定するとその分だけの完全なスキーマ）。
     公式の `describe_toolset` は BlueprintTools などで結果が大きすぎて失敗する。
   - **`call_tool` の書き方**: `toolset_name` はツールセットの完全な名前、`tool_name` は短い名前だけ。
     例: `{"toolset_name": "ClaudeBridge.ClaudeEditorToolset", "tool_name": "GetStatus", "arguments": {}}`
     （`tool_name` にツールセット名を付けない）
   - オブジェクトの指定は `{"refPath": "/Game/Path/Asset.Asset"}`。レベル上のアクターは `find_actors` の結果の refPath を使う。

   | やりたいこと | toolset_name | 主な tool_name |
   |---|---|---|
   | アクターの配置・検索・削除・フォルダ | `editor_toolset.toolsets.scene.SceneTools` | `add_to_scene_from_class`, `add_to_scene_from_asset`, `find_actors`, `set_actor_folder` |
   | トランスフォーム・ラベル・タグ・コンポーネント | `editor_toolset.toolsets.actor.ActorTools` | `set_actor_transform`, `set_label`, `add_tag`, `add_component` |
   | プロパティの取得・設定 | `editor_toolset.toolsets.object.ObjectTools` | `get_properties`, `set_properties`, `list_properties` |
   | Blueprint | `editor_toolset.toolsets.blueprint.BlueprintTools` | `create`, `add_variable`, `list_graphs`, `write_graph_dsl`, `compile_blueprint` |
   | マテリアル | `editor_toolset.toolsets.material.MaterialTools` | `create_material`, `add_expression`, `connect_expressions`, `connect_to_output` |
   | PIE・ビューポートのキャプチャ | `EditorToolset.EditorAppToolset` | `StartPIE`, `StopPIE`, `IsPIERunning`, `CaptureViewport` |
   | 状態・ログ・Undo・コンソール | `ClaudeBridge.ClaudeEditorToolset` | `GetStatus`, `ReadLog`, `BeginUndoScope`, `EndUndoScope`, `RunConsoleCommand` |
   | 公式にない操作（許可時のみ） | `ClaudeBridge.ClaudePythonToolset` | `ExecutePython` |

   よく使う呼び出しの正しい引数（`arguments` の中身）。公式ツールは、意味の上では省略できそうな引数も必須のことが多い:
   - `find_actors`: `{"name": "Lamp_", "tag": "", "collision_channels": []}`（3つとも必須。使わないものは空にする）
   - `get_properties`: `{"instance": {"refPath": "..."}, "properties": ["Tags"]}`
   - `set_properties`: `{"instance": {"refPath": "..."}, "values": "{\"Tags\": [\"Light\"]}"}`（キーは `object` ではなく `instance`。`values` は JSON の**文字列**）
   - `add_to_scene_from_asset`: `{"asset_path": "/Engine/BasicShapes/Cube.Cube", "name": "Crate_1", "xform": {"location": {"x": 0, "y": 0, "z": 50}, "rotation": {"pitch": 0, "yaw": 0, "roll": 0}, "scale": {"x": 1, "y": 1, "z": 1}}}`
   - `StartPIE`: `{"options": {"bSimulate": false, "playMode": "PlayMode_InViewPort", "warmupSeconds": 1}}`
   - `MaterialTools.add_expression` の `expression_class`: `{"refPath": "/Script/Engine.MaterialExpressionMultiply"}`（クラス名だけでは不可）

   よくある落とし穴:
   - Blueprint のグラフ: `list_graphs` で得た refPath（`/Game/X/BP_Y.BP_Y:EventGraph`）を `write_graph_dsl` の `graph` に渡す。
     先に `get_graph_dsl_docs` を読む。BeginPlay は `(event EventBeginPlay ...)`
   - 物理シミュレーション: StaticMeshComponent に `set_properties` で `{"Mobility": "Movable", "bodyInstance": {"bSimulatePhysics": true}}`（`bSimulatePhysics` 単独では設定できない）
   - `ProgrammaticToolset.execute_tool_script` は、先に `get_execution_environment` を読み、`run()` 関数を定義したスクリプトを渡す
   - ライトの色は `get_properties` では 0〜1 に正規化されて返ることがある（赤 = r:1, g:0, b:0）
   - アクターのラベルとアウトライナーのフォルダは `get_properties` では読めない（`ActorLabel` / `FolderPath` はエラー）。
     ラベルは `ActorTools.get_label`、フォルダは `SceneTools.get_actors_in_folder` / `get_folders` を使う
3. **ひとまとまりの変更は Undo スコープで囲む**:
   `ClaudeBridge.ClaudeEditorToolset.BeginUndoScope`（例: Label = "Claude: 敵の配置"）→ 変更 → `EndUndoScope`。
   人間が Ctrl+Z 1回でその変更をまとめて戻せる。スコープなしだと、公式ツールの変更が Undo に記録されないことがある。
4. 変更したら必ず確かめる:
   `GetStatus` の `LogCursor` を控える → 変更 → `ReadLog`（`SinceCursor` = 控えた値, `MinVerbosity` = "Warning"）、
   コンパイル結果、`EditorToolset.EditorAppToolset.CaptureViewport`、または PIE（`StartPIE` / `StopPIE`）。
5. C++ を変えたとき:
   - 関数の中身だけ → Live Coding（`LiveCodingToolset.CompileLiveCoding`）。画面ありで起動したエディタでのみ使える。
     変更はそのセッション限りなので、作業の区切りでビルドもしておく
   - UCLASS / UPROPERTY / ヘッダを変えた → `editor_close` → ビルド（Visual Studio MCP、なければ人間に頼む）→ `editor_launch`
   - `editor_launch` がビルドの問題で起動を拒否したら、先にビルドする
6. エディタが落ちたとき（ツールが急に `not_reachable` になった、`project_status` がクラッシュを報告した）:
   `crash_report` で原因の要点を確認し、ユーザーに伝えてから `editor_launch` で再起動する。
   `lastMcpToolCalls` に出ている呼び出しを、そのまま繰り返さない。

### 守ること
- このプロジェクトでは、作業に必要なアセットの保存は Claude が行ってよい(ルート `CLAUDE.md` のルール7)。アセット削除は頼まれたときだけ行う。
- 公式ツールの `set_properties` の `values` は JSON の文字列。プロパティ名は `list_properties` の結果に合わせる(UMG のウィジェットは `text` などの小文字始まり)。
- UMG の編集は `UMGToolSet.UMGToolSet`(`AddWidget`、`CompileWidgetBlueprint` など)を使う。親クラスの変更は `BlueprintTools.set_parent`、保存は `AssetTools.save_assets`。
- 未保存の変更があるのにエディタを閉じるときは、必ず人間に確認する。
- Python 実行の許可（`allow_python`）は、人間に頼まれたときだけ変更する。
<!-- unreal-engine-mcp:end -->
