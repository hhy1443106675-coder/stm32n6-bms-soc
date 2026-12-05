# stm32n6-bms-soc · 锂电池 SOC 估计与 STM32N647 边缘 AI 部署

[English](README.md) | [简体中文](README.zh-CN.md)

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
[![MCU: STM32N647](https://img.shields.io/badge/MCU-STM32N647-03234B.svg)](firmware/SOC_N647_gru/SOC_N647.ioc)
[![Framework: TensorFlow / Keras](https://img.shields.io/badge/ML-Keras%20%2B%20X--CUBE--AI-FF6F00.svg)](training/)

一套完整的**锂离子电池荷电状态（SOC）估计与嵌入式部署工程**：从 Python / Keras 模型训练（全连接 `DNN` 与时序 `Conv1D + GRU`）、自动生成 STM32 C 归一化宏定义，到基于 **ST Edge AI Core (`v2.2.0`) / X-CUBE-AI** 部署至 **STM32N647**（Cortex-M55）的实板推理与串口批量误差验收。

---

## 模型规格对比（源自 ST Edge AI Core 生成报告）

两套固件均面向 `stm32n6`（`float32` 无压缩），输入特征统一为 5 维（`V, I, T, V_avg, I_integ`）：

| 模型路线 | 固件目录 | 网络结构 | 输入维度 | 参数量 | 权重大小 (RO) | 激活内存 (RAM) | 计算量 (MACC) |
| :--- | :--- | :--- | :---: | :---: | :---: | :---: | :---: |
| **DNN** | [`firmware/SOC_N647`](firmware/SOC_N647) | `Dense(24, relu) -> Dense(12, relu) -> Dense(1)` | `(1, 5)` | 457 | 1,828 B (1.79 KiB) | 144 B | 493 |
| **Conv1D + GRU** | [`firmware/SOC_N647_gru`](firmware/SOC_N647_gru) | `Conv1D(32, k=3, relu) -> GRU(64) -> Dense(32, relu) -> Dense(1)` | `(1, 30, 5)` | 21,441 | 85,764 B (83.75 KiB) | 5,632 B (5.50 KiB) | 574,337 |

---

## STM32N647 实板调试关键要点

整理自 [`firmware/SOC_N647_gru/Appli/Core/Src/main.c`](firmware/SOC_N647_gru/Appli/Core/Src/main.c) 与 [`firmware/SOC_N647/Appli/Core/Src/main.c`](firmware/SOC_N647/Appli/Core/Src/main.c)：

1. **RIFSC 外设隔离配置**：`SystemIsolation_Config()` 需先使能 `__HAL_RCC_RIFSC_CLK_ENABLE()` 并为 `USART1`（`PA9`/`PA10`）和 `PG10` LED 配置 `GPIO_PIN_SEC | GPIO_PIN_NPRIV` 权限。
2. **裸机 Cache 一致性取舍**：开启 `SCB_EnableICache()`，但刻意保持关闭 `SCB_EnableDCache()`，让 CPU 与 AI 运行时直通共享物理 RAM，省去裸机下复杂的手动 Cache 清洗/失效同步。
3. **64 字节对齐缓冲**：`activations`、`in_data_buffer`、`out_data_buffer` 全部使用 `AI_ALIGNED(64)` 对齐并预留冗余空间。
4. **20 点实测批量验证**：`SOC_N647_gru` 内置 20 组覆盖 6%～98% SOC 的测试点，通过 `USART1` 打印逐点预测误差与批量平均误差，误差 `< 5%` 时点亮 `PG10` LED。

---

## Python 训练与参数导出用法

> **数据集说明**：脚本读取含 `V, I, T, V_avg, I_integ, SOC` 列的 CSV 数据（基于公开 **LG 18650HG2** 锂电池数据集整理）。大体积 `.csv`、`.h5` 与 `.pkl` 文件已在 `.gitignore` 中排除。

```bash
# 1. 安装依赖
pip install -r training/requirements.txt

# 2. 训练 DNN 或 Conv1D+GRU（训练结束自动打印 C 语言 #define 归一化常数）
python training/train_dnn.py --data data/soc_data.csv --model-out artifacts/battery_soc_model.h5 --scaler-out artifacts/scaler_dnn.pkl
python training/train_gru.py --data data/soc_data.csv --model-out artifacts/soc_model_gru.h5 --scaler-out artifacts/scaler_gru.pkl

# 3. 从已有 scaler 导出 C 宏/数组，或评估模型误差并出图
python training/get_params.py --scaler artifacts/scaler_gru.pkl
python training/verify_model.py --data data/soc_data.csv --model artifacts/soc_model_gru.h5 --plot-out artifacts/eval_gru.png --no-show
```

---

## 固件编译说明

> 为保持仓库轻量，X-CUBE-AI 静态库（`*.a`）与 `Debug/`/`Release/` 编译产物已排除。使用 **STM32CubeIDE** 编译前，先在 **STM32CubeMX** 中打开对应 `.ioc` 并通过 **X-CUBE-AI (`ST Edge AI Core v2.2.0`)** 点击一次 `Generate Code` 补回运行时 `.a` 静态库，即可直接编译 `Appli` 工程。

---

## 运行单元测试

```bash
python -m unittest discover -s tests -v
```

---

## 开源协议

本项目基于 [MIT License](LICENSE) 开源。
