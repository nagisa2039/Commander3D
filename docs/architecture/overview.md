# アーキテクチャ概要

## 流れ

```
[Input/UI] → Command → [Application] → [Domain] → Events + 新しい状態
                                                      ↓
                        [Presentation: Event再生(アニメ/エフェクト/UI更新)]
```

## Bounded Context

| Context | 責務 | 場所 |
|---|---|---|
| Battle(中核) | Grid、移動、ターン、攻撃、アイテム、宝箱、店、AI、勝敗 | `CommanderDomain/Public/Battle`、`CommanderApplication/Public/Battle` |
| MasterData | クラス、武器、アイテム、地形、マップ、章の定義(JSON、読み取り専用) | `Proj/Content/Data`、`Commander3D/.../Infrastructure`(パーサ) |
| Roster | 永続キャラクター、レベル、経験値、所持品、所持金、難易度 | `CommanderDomain/Public/Roster` |
| Campaign | 章の進行、準備(出撃・買い物)、セーブ・ロード | `CommanderApplication/Public/Battle/Campaign.h`、`Preparation.h`、`Infrastructure/SaveStorage` |

Context はフォルダと namespace で分け、UEモジュールは層ごとに分ける(下記)。

## 主な型

- Aggregate: `Battle`(マップ、ユニット、ターン/フェーズ、宝箱、店を含む)
- Entity: `BattleUnit`
- Value Object: `GridCoord`、`UnitId`、`Stats`、`Weapon`、`Item` など
- Domain の計算: 移動範囲(`MovementRange.h`)、戦闘(`Combat.h`)、成長(`Progression.h`)、勝敗(`VictoryCondition.h`)、乱数(`IRandomSource`)
- Application: `BattleSession` ファサード。`BattleCommand`(13種)を受けて `Result<BattleEvent 列>` を返す。`EnemyAi` は同じ Command 経路を使う。`Campaign` / `Preparation` が章の進行と準備を担う。

## UEモジュール

```
CommanderDomain(UE依存なし、ヘッダのみ)
   ← CommanderApplication(UE依存なし、ヘッダのみ)
      ← Commander3D(Infrastructure: JSON・セーブ / Presentation: サブシステム・コントローラ・アクター・UI)
CommanderTests(Editor専用、Automation)
```

## Presentation の構成

- `UCommanderCampaignSubsystem`: Blueprint / UI から Campaign・Preparation を呼ぶ入口。
- `UCommanderBattleController`: 1戦闘を進める。BattleSession へ Command を渡し、View 構造体と Event(ログ)を返す。
- `UCommanderBattleInput`: カーソルと選択状態(UI 状態のみ、ルールなし)。
- `ACommanderBattleBoard`: 盤面の描画(当面はエンジンの基本形状)。
- `ACommanderPlayerController` / `ACommanderBattleGameMode`: 入力・カメラ・起動。
- UI: C++ の `UUserWidget` 派生クラスに表示ロジックを置き、WBP はレイアウトだけを持つ(`BindWidget`)。選べる行動や予測値などの判断は Domain / Application の Query から取る。

## テスト方針

- Domain / Application: CMake + CTest(UE不要、`Tests/Core`)
- Infrastructure / Presentation: UE Automation Test(`Commander3D.*`)
- 画面: PIE をコンソールコマンド(`Commander*`)で操作して確認する。

## 前提

- 正方形グリッドで論理的には2D。高低差は地形属性。
- シングルプレイ専用、1マップ数十ユニットまで。
- 初代FE風(移動やり直しなし、武器耐久あり)。
