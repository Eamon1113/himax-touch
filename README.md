# HimaxTouch — TB331FC (HX83102J) Windows ARM64 touch driver

为 Lenovo TB331FC（Xiaoxin Pad 2024，SM6225）编写的 Himax HX83102J TDDI 触摸驱动。

## 背景

原发布包里的 `TB331FCTouch`（Novatek NT36523N）与本机屏幕的 Himax 芯片协议不兼容，
日志中 `TrimID` 全部读回 `0xFF`（芯片不响应 Novatek 命令），因此触摸不可用。

本仓库从零实现一个 Windows KMDF + VHF 驱动，协议参考 Linux 上游 `hid-himax`（HX83102J，
SPI mode 3，HID over SPI）。

## 里程碑

- **M1** 编译链跑通：CI 用 EWDK 产出 ARM64 `HimaxTouch.sys/.inf`，能安装并加载，能写日志
- **M2** 硬件访问：映射 QUP0 SE0（0x04A80000），按 `spi-geni-qcom` 初始化 GENI SPI（mode 3），
  读回寄存器并通过日志验证
- **M3** 芯片识别：按 `hid-himax` 的 AHB 命令读取芯片 flash 中的 HID 描述符（VID/PID/报告描述符）
- **M4** 上报：解析 HID 触摸报告，通过 VHF 输出多点触摸
- **M5** 电源管理：屏幕开关时暂停/恢复轮询

## 目录

```
driver/   驱动源码与 INF
.github/  CI（EWDK + msbuild ARM64）
docs/     协议笔记
```
