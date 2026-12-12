# M1 结果：驱动加载 + MMIO 访问通过

日期：2026-12-12

## 现象

以非 PnP 内核服务方式加载（`sc create HimaxTouch type= kernel start= demand`），驱动成功运行。

`C:\HimaxTouch.log`：

```
==== HimaxTouch M1 build (v0.1) ====
[M1] mapped GENI SE0 at FFFFC8019907F000
[M1] reg+0x00 = 0x00000009
[M1] reg+0x04 = 0x00000009
[M1] reg+0x08 = 0x00000000
[M1] reg+0x0C = 0x00000000
[M1] reg+0x10 = 0x00000048
[M1] reg+0x14 = 0x00000000
[M1] reg+0x18 = 0x00000000
[M1] reg+0x1C = 0x00000000
[M1] unmap done
[M1] WdfDriverCreate = 0x00000000
```

## 结论

1. KMDF 驱动可以在 TB331FC 上以 legacy service 方式加载（`testsigning on` + `nointegritychecks on`，未签名也可加载）
2. `MmMapIoSpace(0x04A80000, 0x1000)` 成功，内核态可以直接访问 QUP0 SE0 寄存器块
3. 读回值 `0x00=0x9` 并非 GENI 的 `FW_REVISION`（正常应为 `0x102`），说明 **GCC 中 QUP0 SE0 的时钟尚未使能**，寄存器处于未初始化状态

## 对 M2 的要求

必须先把 GCC 侧的时钟/复位打开，再初始化 GENI：

- Novatek 驱动日志中的参考值：`GCC: vote=00005fe0 rcg_update=0`、`qup0 s0 cbcr=00004220 (on)`
- GENI 初始化后预期可读到 `fw_rev = 0x00000102`、`proto = 1`、`tx_depth = 16`、`rx_depth = 32`
- 参考实现：Linux `drivers/spi/spi-geni-qcom.c` 的 `geni_spi_config` / `geni_se_init`
