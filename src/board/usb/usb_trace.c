#include "usb_trace.h"
#include "bsp_api.h"
#include "board/debug/debug_port.h"

/* Linker --wrap observes the IRQ BEFORE the unmodified FSP handler clears it.
 * No printf, FIFO access, allocation or flag clearing is allowed in this hook.
 * Counts are flag observations, not a USB packet analyzer's packet count. */
void __real_usbfs_interrupt_handler(void);
typedef struct
{
    uint16_t status, type, value, index, length;
} setup_trace_t;
static volatile uint32_t s_irqs, s_ctrt, s_valid, s_dvst, s_sequences, s_used;
static volatile setup_trace_t s_first[8];

void __wrap_usbfs_interrupt_handler(void)
{
    uint16_t status = R_USB_FS0->INTSTS0;
    ++s_irqs;
    if ((status & R_USB_FS0_INTSTS0_DVST_Msk) != 0U) { ++s_dvst; }
    if ((status & R_USB_FS0_INTSTS0_VALID_Msk) != 0U) { ++s_valid; }
    if ((status & R_USB_FS0_INTSTS0_CTRT_Msk) != 0U)
    {
        ++s_ctrt;
        if ((status & R_USB_FS0_INTSTS0_CTSQ_Msk) == 6U) { ++s_sequences; }
        uint32_t n = s_used;
        if (n < 8U)
        {
            s_first[n].status = status;
            s_first[n].type = R_USB_FS0->USBREQ;
            s_first[n].value = R_USB_FS0->USBVAL;
            s_first[n].index = R_USB_FS0->USBINDX;
            s_first[n].length = R_USB_FS0->USBLENG;
            s_used = n + 1U;
        }
    }
    __real_usbfs_interrupt_handler();
}

void usb_trace_dump(void)
{
    setup_trace_t records[8];
    uint32_t irqs, ctrt, valid, dvst, sequences, used;
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    irqs = s_irqs; ctrt = s_ctrt; valid = s_valid; dvst = s_dvst;
    sequences = s_sequences; used = s_used;
    for (uint32_t i = 0U; i < used; ++i) { records[i] = s_first[i]; }
    __set_PRIMASK(mask);
    debug_port_printf("[USB-IRQ] total=%lu dvst=%lu ctrt=%lu valid=%lu sequence_errors=%lu saved=%lu\r\n",
        (unsigned long)irqs, (unsigned long)dvst, (unsigned long)ctrt,
        (unsigned long)valid, (unsigned long)sequences, (unsigned long)used);
    for (uint32_t i = 0U; i < used; ++i)
    {
        debug_port_printf("[USB-IRQ] #%lu sts=%04X type=%04X value=%04X index=%04X len=%u\r\n",
            (unsigned long)i, (unsigned)records[i].status, (unsigned)records[i].type,
            (unsigned)records[i].value, (unsigned)records[i].index, (unsigned)records[i].length);
    }
}
