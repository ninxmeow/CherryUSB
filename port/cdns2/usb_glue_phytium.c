/*
 * Copyright 2026 sakumisu
 *
 * SPDX-License-Identifier: Apache-2.0
 */
#include "usb_hc_cdns2.h"
#include "fparameters.h"
#include "fcache.h"
#include "fcpu_info.h"
#include "finterrupt.h"

#define PHYTIUM_CDNS2_IRQ_PRIO 13U

#if PHYTIUM_CDNS2_IRQ_PRIO < CONFIG_FREERTOS_MAX_API_CALL_INTERRUPT_PRIORITIES
#error "CDNS2 IRQ priority must allow FreeRTOS FromISR calls"
#endif

#ifndef CONFIG_USB_DCACHE_ENABLE
#error "USB DCACHE must be enabled on Phytium"
#endif

static const struct {
    uintptr_t base;
    uint32_t irq;
} phytium_cdns2_ports[] = {
    [FUSB2_ID_VHUB_0] = { FUSB2_0_VHUB_BASE_ADDR, FUSB2_0_VHUB_IRQ_NUM },
    [FUSB2_ID_1] = { FUSB2_1_BASE_ADDR, FUSB2_1_IRQ_NUM },
    [FUSB2_ID_2] = { FUSB2_2_BASE_ADDR, FUSB2_2_IRQ_NUM },
};

uintptr_t usb_get_cdns2_regbase(uint8_t id)
{
    if (id >= ARRAY_SIZE(phytium_cdns2_ports)) {
        return 0;
    }
    return phytium_cdns2_ports[id].base;
}

static uint32_t phytium_cdns2_irq(struct usbh_bus *bus)
{
    for (unsigned int i = 0; i < ARRAY_SIZE(phytium_cdns2_ports); i++) {
        if (bus->hcd.reg_base == phytium_cdns2_ports[i].base) {
            return phytium_cdns2_ports[i].irq;
        }
    }
    return 0;
}

static void phytium_cdns2_irq_handler(s32 vector, void *param)
{
    struct usbh_bus *bus = param;

    (void)vector;
    USBH_IRQHandler(bus->busid);
}

void usb_hc_low_level_init(struct usbh_bus *bus)
{
    uint32_t irq = phytium_cdns2_irq(bus);
    uint32_t cpu;

    if (!irq) {
        return;
    }

    InterruptMask(irq);
    GetCpuId(&cpu);
    InterruptSetTargetCpus(irq, cpu);
    InterruptSetPriority(irq, PHYTIUM_CDNS2_IRQ_PRIO);
    InterruptInstall(irq, phytium_cdns2_irq_handler, bus, "cdns2");
    InterruptUmask(irq);
}

void usb_hc_low_level_deinit(struct usbh_bus *bus)
{
    uint32_t irq = phytium_cdns2_irq(bus);

    if (irq) {
        InterruptMask(irq);
    }
}

#ifdef CONFIG_USB_DCACHE_ENABLE
void usb_dcache_clean(uintptr_t addr, size_t size)
{
    FCacheDCacheFlushRange(addr, size);
}

void usb_dcache_invalidate(uintptr_t addr, size_t size)
{
    FCacheDCacheInvalidateRange(addr, size);
}

void usb_dcache_flush(uintptr_t addr, size_t size)
{
    FCacheDCacheFlushRange(addr, size);
}
#endif
