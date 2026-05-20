# 進捗記録

## 2026-05-19: 初期版作成完了

### 完了項目

#### Phase 1: C++ core
- types.hpp, params.hpp, features.hpp, model.hpp, scenario.hpp, signal_generator.hpp, simulator.hpp, csv.hpp
- features.cpp, model.cpp, signal_generator.cpp, simulator.cpp, csv.cpp
- Catch2テスト: test_features, test_model, test_signal_generator, test_simulator
- CMakeLists.txt (root, core, bindings)

#### Phase 2: pybind11 binding
- pybind_module.cpp (全型・関数・to_dict()を公開)
- pyproject.toml (scikit-build-core)

#### Phase 3: PySide6 UI
- MainWindow (app.py)
- ScenarioPanel: シナリオ選択・パラメータ入力・Run/Reset
- ParameterPanel: 主要パラメータ + Advanced折りたたみ
- PlotPanel: pyqtgraph 3段プロット (加速度 / モデル内部状態 / sickness&stage)
- StatePanel: stage名・LED色プレビュー・数値表示
- LogPanel: CSV export / load

#### Pure-Python fallback
- bridge.py にC++ core未ビルド時のfallback実装を含む
- C++ビルド不要でGUI開発・動作確認が可能

### 動作確認結果 (Pure-Python fallback, 30秒シミュレーション)

| Scenario | Max Sickness | Final Stage |
|---|---|---|
| Stationary | 3.6 | 0 (Normal) |
| SuddenBrake | 6.7 | 0 (Normal) |
| CurveLeftRight | 16.6 | 1 (Discomfort) |
| RecoveryAfterMotion | 11.1 | 0 (Normal) |

仕様書の期待動作と一致:
- 静止では酔わない
- 持続的揺れ(CurveLeftRight)が最もsicknessを上げる
- 後半静止(RecoveryAfterMotion)で回復する

### 未着手

- C++ビルド実行・テスト通過確認
- pybind11モジュールのビルド・importテスト
- GUIの実機起動確認
- パラメータチューニング（急ブレーキ単体でstage 1-2に達するよう調整など）
- Phase 4: 実センサログ再生
- Phase 5: Arduino移植
