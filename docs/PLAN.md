# 技术要点

## 硬件
- 触摸 IC：Himax HX83102J（TDDI，与显示共用模拟电源和复位）
- 总线：QUP0 SE0 SPI，基址 0x04A80000，SPI mode 3（CPOL=1, CPHA=1）
- 协议：HID over SPI，报告描述符由芯片 flash 提供

## 参考实现
- Linux `drivers/hid/hid-himax.c`（lore 补丁系列 1178862）
- Linux `drivers/spi/spi-geni-qcom.c`（GENI SPI 初始化）
- 原 Novatek 驱动日志中的 GCC/GENI 寄存器值（cbcr=0x4220、fw_rev=0x102）

## 已知寄存器
- GCC QUP0 SE0 CBCR：0x4220（on）
- GENI SPI 4a80000：fw_rev=00000102 proto=1 tx_depth=16 rx_depth=32

## 注意
- 驱动为测试签名，安装前需 `testsigning on` 与证书信任
- VHF 上报需 `vhf.sys`
