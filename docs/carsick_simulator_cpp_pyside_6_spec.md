# 車酔いモデル検証シミュレータ仕様書

## 1. 目的

本仕様書は，車酔いゲロボット用の車酔いモデルを検証するためのシミュレータ実装方針を定義する．

本シミュレータは，実センサを接続しない段階でも，疑似信号によって車酔いモデルの挙動を検証できるようにする．また，将来のArduino/ESP32実装へ移植しやすいよう，モデル本体と疑似信号生成はC++ coreとして実装する．

GUIはPython/PySide6で実装し，C++ coreをpybind11経由で呼び出す．

## 2. 基本方針

### 2.1 技術スタック

```text
Core model:
  C++20

Build:
  CMake

Testing:
  Catch2 または GoogleTest

Python binding:
  pybind11

GUI:
  Python 3.11+
  PySide6
  pyqtgraph

Data handling:
  pandas
  CSV
  optional: Parquet
```

### 2.2 設計原則

1. Arduino/ESP32へ移植する可能性がある処理はC++ coreに置く．
2. Python/PySide6はUI，表示，CSV読み書き，操作パネルに限定する．
3. 疑似信号生成もC++ coreに置く．
4. C++ coreはGUIに依存しない．
5. C++ coreは単体テスト可能にする．
6. Python UIはC++ coreのAPIを呼ぶだけにする．
7. 実センサログと疑似信号は同じ`SensorSample`型で扱う．

## 3. 対象モデル

### 3.1 モデルの前提

車酔い要因は，以下の三層で扱う．

```text
1. 蓄積
   高周波・微細刺激，環境不快，持続的負荷．
   background_stress / fragility を上げる．

2. 急変
   急ブレーキ，急加速，急カーブ，低周波・大振幅揺れ．
   event_load として sickness を直接上げる．

3. 不一致
   視覚−前庭不一致，音と運動の非同期，予測と実測のずれ．
   sensory_conflict / prediction_error として sickness を上げる．
```

### 3.2 状態変数

```text
background_stress      # 高周波・長時間・環境不快の蓄積
vibration_stress       # 微細振動由来の蓄積．初期実装ではbackground_stressの主成分
fragility              # 酔いやすさ係数
event_load             # 急変・大振幅・低周波運動の直接負荷
sensory_conflict       # 感覚統合ずれ
prediction_error       # 予測できなさ
predictability_support # 予測を助ける手がかり
sickness               # 酔いの累積状態
stage                  # 5段階表現
```

### 3.3 5段階状態

```cpp
enum class SickStage {
    Normal = 0,
    Discomfort = 1,
    MildSickness = 2,
    Nausea = 3,
    Vomit = 4
};
```

| stage | 名称 | 意味 |
|---:|---|---|
| 0 | Normal | 平常 |
| 1 | Discomfort | 違和感 |
| 2 | MildSickness | 軽度酔い |
| 3 | Nausea | 強い吐き気 |
| 4 | Vomit | 嘔吐・限界状態 |

初期閾値は以下とする．

```text
sickness < 15   -> Normal
sickness < 35   -> Discomfort
sickness < 60   -> MildSickness
sickness < 85   -> Nausea
otherwise       -> Vomit
```

## 4. プロジェクト構成

```text
carsick-simulator/
  CMakeLists.txt
  pyproject.toml
  README.md
  AGENTS.md

  core/
    CMakeLists.txt
    include/
      carsick/
        types.hpp
        params.hpp
        features.hpp
        model.hpp
        signal_generator.hpp
        scenario.hpp
        simulator.hpp
        csv.hpp
    src/
      features.cpp
      model.cpp
      signal_generator.cpp
      simulator.cpp
      csv.cpp
    tests/
      test_features.cpp
      test_model.cpp
      test_signal_generator.cpp
      test_simulator.cpp

  bindings/
    CMakeLists.txt
    pybind_module.cpp

  python/
    carsick_ui/
      __init__.py
      main.py
      app.py
      bridge.py
      widgets/
        parameter_panel.py
        scenario_panel.py
        plot_panel.py
        state_panel.py
        log_panel.py
      utils/
        dataframe.py
        csv_io.py

  scripts/
    run_ui.bat              # Windows用：ダブルクリック起動
    run_ui.ps1              # optional: PowerShell起動
    run_tests.bat           # optional: テスト実行

  examples/
    run_cli_simulation.cpp
    run_python_simulation.py

  data/
    sample_logs/
    exported_logs/

  docs/
    model_notes.md
    ui_notes.md
    arduino_porting_notes.md
```

## 5. C++ core仕様

### 5.1 名前空間

```cpp
namespace carsick {
    // all core types and functions
}
```

### 5.2 基本型

#### SensorSample

```cpp
struct SensorSample {
    double t_sec = 0.0;

    double ax = 0.0;
    double ay = 0.0;
    double az = 1.0;

    double gx = 0.0;
    double gy = 0.0;
    double gz = 0.0;

    double visual_frame_diff = 0.0;
    double visual_reliability = 1.0;
    double visual_fatigue = 0.0;

    double audio_level = 0.0;
    double audio_peak = 0.0;
    double audio_motion_sync = 0.0;
};
```

加速度はg単位，角速度はdeg/s単位とする．

#### FeatureState

```cpp
struct FeatureState {
    bool initialized = false;

    double prev_ax = 0.0;
    double prev_ay = 0.0;
    double prev_az = 1.0;

    double acc_lp = 1.0;
    double pred_acc_mag = 1.0;
    double pred_gyro_mag = 0.0;
};
```

#### Features

```cpp
struct Features {
    double acc_mag = 0.0;
    double acc_excess = 0.0;
    double acc_delta = 0.0;
    double gyro_mag = 0.0;
    double gyro_mag_scaled = 0.0;

    double fine_vibration = 0.0;
    double vibration_input = 0.0;

    double prediction_error = 0.0;
    double gyro_prediction_error = 0.0;
    double gyro_prediction_error_scaled = 0.0;

    double event_load = 0.0;
    double sensory_conflict = 0.0;
    double predictability_support = 0.0;
};
```

#### CarsickParams

```cpp
struct CarsickParams {
    double dt_sec = 0.05;

    double alpha_vibration = 0.90;
    double beta_prediction = 0.95;

    double w_acc = 1.0;
    double w_jerk = 3.0;
    double w_gyro = 0.5;
    double gyro_scale = 100.0;

    double w_pred_acc = 2.0;
    double w_pred_gyro = 0.5;

    double vibration_noise_floor = 0.01;
    double vib_gain = 0.05;
    double vib_leak = 0.9995;

    double background_leak = 0.9995;
    double background_gain = 1.0;

    double fragility_gain = 0.8;
    double conflict_fragility_gain = 0.2;

    double input_gain = 0.5;
    double sickness_leak = 0.995;
    double conflict_gain = 0.1;
    double recovery_bias = 0.0;

    double predictability_support_gain = 0.2;

    double th_normal = 15.0;
    double th_discomfort = 35.0;
    double th_mild = 60.0;
    double th_nausea = 85.0;
};
```

#### CarsickState

```cpp
struct CarsickState {
    double t_sec = 0.0;

    double vibration_stress = 0.0;
    double background_stress = 0.0;
    double fragility = 1.0;
    double sickness = 0.0;

    SickStage stage = SickStage::Normal;

    FeatureState feature_state;
};
```

#### StepOutput

```cpp
struct StepOutput {
    double t_sec = 0.0;

    double ax = 0.0;
    double ay = 0.0;
    double az = 1.0;
    double gx = 0.0;
    double gy = 0.0;
    double gz = 0.0;

    double acc_mag = 0.0;
    double acc_excess = 0.0;
    double acc_delta = 0.0;
    double gyro_mag = 0.0;
    double fine_vibration = 0.0;
    double vibration_stress = 0.0;
    double background_stress = 0.0;

    double event_load = 0.0;
    double prediction_error = 0.0;
    double sensory_conflict = 0.0;
    double predictability_support = 0.0;
    double fragility = 1.0;

    double sickness = 0.0;
    SickStage stage = SickStage::Normal;
};
```

## 6. 特徴量計算仕様

### 6.1 加速度ベクトルの大きさ

```text
acc_mag = sqrt(ax^2 + ay^2 + az^2)
acc_excess = abs(acc_mag - 1.0)
```

### 6.2 jerk相当量

```text
acc_delta = sqrt((ax - prev_ax)^2 + (ay - prev_ay)^2 + (az - prev_az)^2)
```

### 6.3 角速度の大きさ

```text
gyro_mag = sqrt(gx^2 + gy^2 + gz^2)
gyro_mag_scaled = gyro_mag / gyro_scale
```

### 6.4 微細振動

```text
acc_lp = alpha_vibration * acc_lp + (1 - alpha_vibration) * acc_mag
fine_vibration = abs(acc_mag - acc_lp)
vibration_input = max(0, fine_vibration - vibration_noise_floor)
```

### 6.5 予測誤差

```text
pred_acc_mag = beta_prediction * pred_acc_mag + (1 - beta_prediction) * acc_mag
prediction_error = abs(acc_mag - pred_acc_mag)

pred_gyro_mag = beta_prediction * pred_gyro_mag + (1 - beta_prediction) * gyro_mag
gyro_prediction_error = abs(gyro_mag - pred_gyro_mag)
gyro_prediction_error_scaled = gyro_prediction_error / gyro_scale
```

### 6.6 event_load

```text
event_load =
    w_acc  * acc_excess
  + w_jerk * acc_delta
  + w_gyro * gyro_mag_scaled
```

### 6.7 sensory_conflict初期仕様

初期実装では，視覚・聴覚入力が未使用でも0でよい．

視覚不一致を有効にする場合は，以下の簡易規則を使う．

```text
if event_load is high and visual_frame_diff is low:
    sensory_conflict += imu_motion_without_visual_motion

if event_load is low and visual_frame_diff is high:
    sensory_conflict += visual_motion_without_imu_motion

if audio_peak is high and event_load is low:
    sensory_conflict += audio_event_without_motion
```

閾値と重みは`CarsickParams`へ後で追加する．

## 7. 車酔い状態更新仕様

### 7.1 vibration_stress

```text
vibration_stress = vibration_stress * vib_leak + vib_gain * vibration_input
vibration_stress = clamp(vibration_stress, 0, 100)
```

### 7.2 background_stress

初期実装では，`vibration_stress`を主成分とする．

```text
background_stress = background_stress * background_leak
                  + background_gain * vibration_input
background_stress = clamp(background_stress, 0, 100)
```

または，単純に以下でもよい．

```text
background_stress = vibration_stress
```

初期実装では後者を採用し，後で視覚・聴覚・環境要因を加える．

### 7.3 fragility

```text
fragility = 1.0
          + fragility_gain * (background_stress / 100.0)
          + conflict_fragility_gain * sensory_conflict
```

### 7.4 instant_sickness_input

```text
predictability_modifier = 1.0 + w_pred_acc * prediction_error

support_modifier = max(0.0,
    1.0 - predictability_support_gain * predictability_support
)

instant_sickness_input =
    event_load
  * fragility
  * predictability_modifier
  * support_modifier
```

### 7.5 sickness

```text
sickness = sickness * sickness_leak
         + input_gain * instant_sickness_input
         + conflict_gain * sensory_conflict
         - recovery_bias

sickness = clamp(sickness, 0, 100)
```

### 7.6 stage分類

```cpp
SickStage classifyStage(double sickness, const CarsickParams& params) {
    if (sickness < params.th_normal) return SickStage::Normal;
    if (sickness < params.th_discomfort) return SickStage::Discomfort;
    if (sickness < params.th_mild) return SickStage::MildSickness;
    if (sickness < params.th_nausea) return SickStage::Nausea;
    return SickStage::Vomit;
}
```

初期実装ではヒステリシスなし．stageが頻繁にちらつく場合，後で導入する．

## 8. CarsickModel API

```cpp
class CarsickModel {
public:
    CarsickModel();
    explicit CarsickModel(const CarsickParams& params);

    void reset();
    void reset(const CarsickParams& params);

    StepOutput step(const SensorSample& sample);

    const CarsickState& state() const;
    const CarsickParams& params() const;
    void setParams(const CarsickParams& params);

private:
    CarsickParams params_;
    CarsickState state_;
};
```

`step()`は内部状態を更新し，その時点の`StepOutput`を返す．

## 9. 疑似信号生成仕様

### 9.1 方針

疑似信号生成はC++ core側に実装する．Python側では生成しない．

理由：

```text
- Arduino/ESP32移植対象と同じSensorSample型を使える．
- 疑似信号，実センサログ，シリアル入力を同じモデル入力として扱える．
- モデル検証ロジックがPython側へ漏れない．
- C++単体テストで，入力生成からsickness出力まで確認できる．
```

### 9.2 ScenarioType

```cpp
enum class ScenarioType {
    Stationary,
    FineVibration,
    SuddenBrake,
    SuddenAcceleration,
    CurveLeftRight,
    SwayLowFrequency,
    IrregularDrive,
    RecoveryAfterMotion,
    VisualConflictFixedScreen,
    VisualOnlyMotion
};
```

### 9.3 ScenarioConfig

```cpp
struct ScenarioConfig {
    ScenarioType type = ScenarioType::Stationary;
    double duration_sec = 60.0;
    double dt_sec = 0.05;
    double noise_std = 0.005;
    double amplitude = 1.0;
    double frequency_hz = 0.2;
    unsigned int seed = 1;
};
```

### 9.4 SignalGenerator API

```cpp
class SignalGenerator {
public:
    explicit SignalGenerator(const ScenarioConfig& config);
    std::vector<SensorSample> generate() const;

private:
    ScenarioConfig config_;
};
```

### 9.5 シナリオ仕様

#### Stationary

静止状態．微小ノイズのみ．

```text
ax = noise
ay = noise
az = 1.0 + noise
gx = noise
gy = noise
gz = noise
```

#### FineVibration

高周波・小振幅振動．`background_stress`の上昇確認に使う．

```text
az = 1.0 + A * sin(2π f t) + noise
f = 8〜20 Hz
A = 0.01〜0.05 g
```

#### SuddenBrake

前後方向の急変．`event_load`と`sickness`上昇確認に使う．

```text
axに短時間の負方向パルスを入れる．
```

#### SuddenAcceleration

前後方向の急加速．

```text
axに短時間の正方向パルスを入れる．
```

#### CurveLeftRight

左右方向の加速度とyaw回転を入れる．

```text
ay = A * sin(2π f t)
gz = G * sin(2π f t)
```

#### SwayLowFrequency

0.1〜0.5 Hz程度の低周波揺れ．

```text
ay = A * sin(2π f t)
f = 0.1〜0.5 Hz
```

#### IrregularDrive

ランダムな加減速・旋回イベントを混ぜる．`prediction_error`確認に使う．

#### RecoveryAfterMotion

前半に揺れを入れ，後半を静止させる．`sickness`の回復確認に使う．

#### VisualConflictFixedScreen

IMUは動くが視覚変化が少ない条件．固定画面注視を模す．

```text
IMU event_load: 高い
visual_frame_diff: 低い
visual_reliability: 低〜中
```

#### VisualOnlyMotion

視覚変化は大きいがIMUが小さい条件．映像酔い的条件を模す．

```text
IMU event_load: 低い
visual_frame_diff: 高い
```

## 10. Simulator API

疑似信号生成とモデル更新を一括で実行するAPIを用意する．Python UIは基本的にこのAPIを呼ぶ．

```cpp
std::vector<SensorSample> generateSignal(
    const ScenarioConfig& config
);

std::vector<StepOutput> simulateScenario(
    const ScenarioConfig& config,
    const CarsickParams& params
);

std::vector<StepOutput> simulateSamples(
    const std::vector<SensorSample>& samples,
    const CarsickParams& params
);
```

`simulateSamples()`は実センサログCSVを読み込んだ場合に使う．

## 11. CSV仕様

### 11.1 出力CSV列

```text
time_ms,
ax,ay,az,gx,gy,gz,
acc_mag,acc_excess,acc_delta,gyro_mag,
fine_vibration,vibration_stress,background_stress,
event_load,prediction_error,fragility,
visual_frame_diff,visual_reliability,visual_fatigue,
audio_level,audio_peak,audio_motion_sync,
sensory_conflict,predictability_support,
sickness,stage
```

### 11.2 stage出力

`stage`は数値と文字列の両方を出せるようにする．

```text
stage_id,stage_name
0,Normal
1,Discomfort
2,MildSickness
3,Nausea
4,Vomit
```

### 11.3 入力CSV

実センサログを読み込む場合，最低限以下を要求する．

```text
time_ms,ax,ay,az,gx,gy,gz
```

視聴覚列は任意とする．存在しない場合は初期値で補完する．

## 12. pybind11 binding仕様

### 12.1 Pythonモジュール名

```python
import carsick_core
```

### 12.2 公開型

```text
CarsickParams
SensorSample
StepOutput
ScenarioConfig
ScenarioType
SickStage
CarsickModel
generate_signal
simulate_scenario
simulate_samples
```

### 12.3 Python側使用例

```python
import carsick_core as cc

params = cc.CarsickParams()
config = cc.ScenarioConfig()
config.type = cc.ScenarioType.SuddenBrake
config.duration_sec = 60.0
config.dt_sec = 0.05

outputs = cc.simulate_scenario(config, params)
```

### 12.4 pandas変換

C++ bindingは`list[StepOutput]`を返す．Python側`bridge.py`でDataFrameへ変換する．

```python
def outputs_to_dataframe(outputs):
    return pd.DataFrame([o.to_dict() for o in outputs])
```

pybind11側で`to_dict()`相当のメソッドを公開してもよい．

## 13. Python/PySide6 UI仕様

### 13.1 画面構成

```text
MainWindow
  ├── ScenarioPanel
  ├── ParameterPanel
  ├── PlotPanel
  ├── StatePanel
  └── LogPanel
```

### 13.2 ScenarioPanel

機能：

```text
- ScenarioType選択
- duration_sec入力
- dt_sec入力
- amplitude入力
- frequency_hz入力
- noise_std入力
- seed入力
- Runボタン
- Resetボタン
```

### 13.3 ParameterPanel

調整対象：

```text
alpha_vibration
beta_prediction
w_acc
w_jerk
w_gyro
w_pred_acc
w_pred_gyro
vibration_noise_floor
vib_gain
vib_leak
fragility_gain
input_gain
sickness_leak
conflict_gain
thresholds
```

最初は主要パラメータのみ表示し，詳細パラメータは折りたたみでもよい．

### 13.4 PlotPanel

pyqtgraphで以下を表示する．

```text
- ax, ay, az
- gx, gy, gz
- event_load
- background_stress
- sensory_conflict
- prediction_error
- sickness
- stage
```

初期表示は以下を推奨する．

```text
Plot 1: ax, ay, az
Plot 2: event_load, background_stress, sensory_conflict
Plot 3: sickness, stage
```

### 13.5 StatePanel

現在時刻または最終時刻の状態を表示する．

```text
- stage名
- sickness値
- background_stress値
- event_load値
- sensory_conflict値
- 顔アイコンまたは絵文字表示
- LED色プレビュー
```

LEDプレビュー対応：

```text
Normal: green
Discomfort: yellow-green / yellow
MildSickness: yellow / cyan-green
Nausea: purple / red
Vomit: red blink
```

### 13.6 LogPanel

機能：

```text
- CSV export
- CSV load
- 実センサログ読み込み
- 疑似信号ログ保存
- パラメータJSON保存
- パラメータJSON読み込み
```

## 14. CLI・起動スクリプト仕様

GUIとは別に，C++またはPython CLIでシナリオを実行できるようにする．

また，Windows環境では，ユーザーがコマンドを入力せずにGUIを起動できるよう，ダブルクリック起動用のバッチファイルをプロジェクト内に置く．

### 14.1 C++ CLI

```bash
carsick_cli --scenario sudden_brake --duration 60 --dt 0.05 --out brake.csv
```

### 14.2 Python CLI

```bash
python -m carsick_ui.run --scenario sudden_brake --duration 60 --out brake.csv
```

CLIは自動テスト・バッチ実行・AIエージェントによる検証に使う．


### 14.3 Windowsダブルクリック起動バッチ

Windows環境では，以下のバッチファイルを置く．

```text
scripts/run_ui.bat
```

目的は，ユーザーがターミナル操作なしでPySide6 GUIを起動できるようにすることである．

```bash
@echo off
setlocal

cd /d "%~dp0\.."

if exist .venv\Scripts\activate.bat (
    call .venv\Scripts\activate.bat
)

python -m carsick_ui.main

if errorlevel 1 (
    echo.
    echo [ERROR] GUI failed to start.
    pause
)
```

- プロジェクトルートへ移動してから起動する．
- `.venv` が存在する場合は自動で有効化する．
- GUI起動に失敗した場合はウィンドウを閉じず，`pause`でエラーを確認できるようにする．
- 正常終了時はそのまま閉じてよい．
- 一般利用では`run_ui.bat`を優先し，PowerShell版は任意とする．

## 15. テスト仕様

### 15.1 Feature tests

```text
- 静止入力でacc_magが約1になる．
- 静止入力でacc_deltaが0付近になる．
- 急変入力でacc_deltaが増加する．
- 高周波小振幅入力でfine_vibrationが増加する．
```

### 15.2 Model tests

```text
- 静止状態ではsicknessが上がらない．
- 急ブレーキでsicknessが上がる．
- 揺れ停止後にsicknessが下がる．
- FineVibrationだけではsicknessが急上昇しない．
- FineVibration後の急変では，fragilityによりsickness上昇が強まる．
- stage閾値が正しく分類される．
```

### 15.3 Signal tests

```text
- Stationaryは指定長のサンプルを返す．
- SuddenBrakeには負方向パルスが含まれる．
- CurveLeftRightには周期的なay/gz変化が含まれる．
- seed固定時にIrregularDriveが再現可能である．
```

### 15.4 Binding tests

```text
- PythonからCarsickParamsを作成できる．
- Pythonからsimulate_scenarioを呼べる．
- 戻り値をDataFrame化できる．
```

## 16. Arduino移植方針

### 16.1 移植対象

Arduinoへ移植する対象：

```text
- SensorSample相当の型
- CarsickParamsの一部
- FeatureState
- Features
- CarsickState
- computeFeatures
- updateSickness
- classifyStage
```

移植しない対象：

```text
- pybind11
- Python UI
- CSV入出力の高度処理
- std::vectorを多用するシミュレーションAPI
- 重い疑似信号生成器
```

### 16.2 Arduino用制約

```text
- 動的確保を避ける．
- std::vectorを使わない．
- doubleではなくfloatを使う可能性を考慮する．
- ループ周期は50ms程度を想定する．
- Serial出力はCSV互換にする．
```

### 16.3 移植しやすくする設計

C++ coreでは，Arduino移植予定の関数を標準ライブラリ依存少なめに書く．

```cpp
Features computeFeatures(
    const SensorSample& sample,
    FeatureState& feature_state,
    const CarsickParams& params
);

void updateState(
    CarsickState& state,
    const Features& features,
    const CarsickParams& params
);
```

この2関数をArduino側へ優先的に移植する．

## 17. 実装順

### Phase 1: C++ core最小実装

```text
1. types.hpp
2. params.hpp
3. features.hpp/cpp
4. model.hpp/cpp
5. scenario.hpp
6. signal_generator.hpp/cpp
7. simulator.hpp/cpp
8. C++ tests
```

完了条件：

```text
- C++単体で疑似信号を生成できる．
- simulateScenarioでStepOutput列が得られる．
- CSVに保存できる．
- 静止・急ブレーキ・回復シナリオのテストが通る．
```

### Phase 2: Python binding

```text
1. pybind11導入
2. carsick_coreモジュール作成
3. 型と関数を公開
4. Pythonからsimulate_scenario実行
5. pandas DataFrame化
```

完了条件：

```text
- PythonからC++ coreを呼べる．
- DataFrameとしてグラフ化できる．
```

### Phase 3: PySide6 UI

```text
1. MainWindow
2. ScenarioPanel
3. ParameterPanel
4. PlotPanel
5. StatePanel
6. LogPanel
```

完了条件：

```text
- GUIからシナリオを選べる．
- GUIからパラメータを変更できる．
- Runでシミュレーションできる．
- sicknessとstageを可視化できる．
- CSV保存できる．
```

### Phase 4: 実センサログ再生

```text
1. Arduino CSVログを読み込む．
2. SensorSample列へ変換する．
3. simulateSamplesで再計算する．
4. 疑似信号と実ログを比較する．
```

### Phase 5: Arduino移植

```text
1. computeFeaturesをArduinoへ移植．
2. updateStateをArduinoへ移植．
3. classifyStageをArduinoへ移植．
4. MPU-6050入力で動かす．
5. Serial CSV出力をPCシミュレータで再生する．
```

## 18. AIエージェント向け作業指示

### 18.1 実装時の優先順位

```text
1. C++ coreの型定義を固定する．
2. computeFeaturesとCarsickModel::stepを実装する．
3. SignalGeneratorを実装する．
4. simulateScenarioを実装する．
5. C++ testsを作る．
6. pybind11 bindingを作る．
7. PythonでDataFrame変換する．
8. PySide6 UIを作る．
```

### 18.2 やらないこと

初期実装では以下をしない．

```text
- WebAssembly化
- Web UI化
- Unity/Godot化
- 実車リアルタイム接続
- 高度なOpenCV処理
- 音声認識
- 馴化モデルの有効化
- ヒステリシス実装
```

### 18.3 コーディング方針

```text
- C++ coreは小さい関数に分ける．
- Arduino移植予定関数は標準ライブラリ依存を最小化する．
- Python UIにモデル式を書かない．
- パラメータはCarsickParamsに集約する．
- 出力列名は固定する．
- 乱数シナリオはseedで再現可能にする．
```

## 19. 完了条件

初期版の完了条件：

```text
- C++ coreがビルドできる．
- C++ testsが通る．
- Pythonからcarsick_coreをimportできる．
- GUIから疑似信号シナリオを実行できる．
- sicknessが時系列で表示される．
- stage 0〜4が表示される．
- CSV保存できる．
- 実センサログCSVを読み込んで同じモデルに流せる．
```

## 20. 将来拡張

### 20.1 ヒステリシス

stage遷移のちらつきが問題になった場合，stageごとに上昇閾値と下降閾値を分ける．

### 20.2 馴化

馴化は初期実装では無効．将来，以下を追加する．

```text
habituation
repeated_exposure_score
novelty_score
dishabituation
```

### 20.3 視聴覚拡張

初期は値だけ受け取れる形にする．高度処理は後回し．

```text
visual_frame_diff
visual_reliability
visual_fatigue
audio_level
audio_peak
audio_motion_sync
```

### 20.4 UI拡張

```text
- 顔プレビュー
- LEDプレビュー
- パラメータプリセット
- 複数シナリオ比較
- 実ログと疑似ログの重ね描き
- レポート出力
```

## 21. 当面の推奨最小実装

最初に作るべき最小単位は以下である．

```text
C++:
  SensorSample
  CarsickParams
  CarsickState
  Features
  StepOutput
  CarsickModel::step
  SignalGenerator::generate
  simulateScenario

Python:
  carsick_core binding
  outputs_to_dataframe
  PySide6 MainWindow
  ScenarioPanel
  ParameterPanel
  PlotPanel
```

この段階で，実センサなしに以下を確認する．

```text
- 静止では酔わない．
- 急ブレーキではsicknessが上がる．
- 微細振動単独では急激に酔わない．
- 微細振動後の急変では酔いやすくなる．
- 入力停止後にsicknessが回復する．
```

この確認ができた後，Arduino側のMPU-6050ログを読み込んで同じモデルに流す．

