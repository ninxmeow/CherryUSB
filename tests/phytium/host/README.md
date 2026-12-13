# PE2204 USB Host

在本目录执行以下命令。

```sh
source /etc/profile.d/phytium_dev.sh
make load_kconfig LOAD_CONFIG_NAME=pe2204_aarch32_demo_xhci_hardfp
make image
tftpboot 0xf0000000 freertos.elf
bootelf 0xf0000000
```

默认从 `AARCH32_CROSS_PATH` 的上一级目录查找 `phytium-free-rtos-sdk`。其他目录布局可在编译前设置环境变量 `FREERTOS_SDK_DIR`。

工程的 `Kconfig` 引入了 `../../../Kconfig`，可通过 `make menuconfig` 中的 `CherryUSB Configuration` 配置本地协议栈。

工程通过 `../../../cherryusb.mk` 编译本仓库的 Host、Hub、FreeRTOS OSAL 和 xHCI 驱动。仅在预处理链接脚本时定义 `CONFIG_USE_CHERRY_USB`，用于保留类驱动表。

在 UART1 的 Letter Shell 中依次执行以下命令。

```text
usbh start 0
lsusb -V
lsusb -t
usbh stop
usbh start 1
usbh stop
```

`usbh start` 默认选择控制器 0。当前只配置了一条逻辑总线，切换控制器前请先执行 `usbh stop`。Hub 线程初始化 xHCI 时会打印寄存器基址、控制器能力和环地址。插拔设备时查看串口中的 `connected` 和 `disconnected` 日志。

当前驱动支持 Control、Bulk、Interrupt 和 ISO 传输。同一端点可以排队多个 URB。普通完成后保留 `hcpriv`，停止使用时调用 `usbh_kill_urb()` 释放。