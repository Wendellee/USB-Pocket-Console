#include "key_port.h"
#include "joystick_config.h"
#include "hal_data.h"
#include <stddef.h>

#if !defined(VECTOR_NUMBER_ICU_IRQ14) || !defined(VECTOR_NUMBER_ICU_IRQ15) || \
    !defined(VECTOR_NUMBER_ICU_IRQ10) || !defined(VECTOR_NUMBER_ICU_IRQ11) || !defined(VECTOR_NUMBER_ICU_IRQ4)
#error "Configure all five joystick IRQ stacks and synchronize generated vectors."
#endif

static const bsp_io_port_pin_t s_pins[KEY_PORT_COUNT] =
{
    JOYSTICK_PIN_UP, JOYSTICK_PIN_DOWN, JOYSTICK_PIN_LEFT,
    JOYSTICK_PIN_RIGHT, JOYSTICK_PIN_CENTER
};

/* Board-owned instances mirror the XML stacks. Do not separately open the
 * corresponding generated g_* instances. FSP supplies vector/ELC routing.
 */
static icu_instance_ctrl_t s_irq_ctrl[KEY_PORT_COUNT];
static uint8_t s_open_count;
static bool s_tick_owned;
static const icu_extended_cfg_t s_irq_extend =
{
    .filter_src = EXTERNAL_IRQ_DIGITAL_FILTER_PCLK_DIV
};
#define KEY_IRQ_CONFIG(channel_number, vector_number) \
    {.channel = (channel_number), .ipl = 12U, .irq = (vector_number), \
     .trigger = EXTERNAL_IRQ_TRIGGER_FALLING, .clock_source_div = EXTERNAL_IRQ_CLOCK_SOURCE_DIV_64, \
     .filter_enable = true, .p_callback = key_port_irq_callback, .p_context = NULL, .p_extend = &s_irq_extend}
static const external_irq_cfg_t s_irq_cfg[KEY_PORT_COUNT] =
{
    KEY_IRQ_CONFIG(15U, VECTOR_NUMBER_ICU_IRQ15),
    KEY_IRQ_CONFIG(10U, VECTOR_NUMBER_ICU_IRQ10),
    KEY_IRQ_CONFIG(11U, VECTOR_NUMBER_ICU_IRQ11),
    KEY_IRQ_CONFIG(4U, VECTOR_NUMBER_ICU_IRQ4),
    KEY_IRQ_CONFIG(14U, VECTOR_NUMBER_ICU_IRQ14)
};
#undef KEY_IRQ_CONFIG

static key_port_service_fn_t s_service;
static volatile uint32_t s_now_ms;
static volatile uint32_t s_irq_mask;
static volatile uint32_t s_irq_count;
static volatile bool s_open;
static uint8_t s_tick_divider;

static void key_port_close_irqs(void)
{
    while (s_open_count != 0U)
    {
        --s_open_count;
        (void) R_ICU_ExternalIrqDisable(&s_irq_ctrl[s_open_count]);
        (void) R_ICU_ExternalIrqClose(&s_irq_ctrl[s_open_count]);
    }
}

fsp_err_t key_port_read(key_port_id_t id, bool * pressed)
{
    if (pressed == NULL)
    {
        return FSP_ERR_INVALID_POINTER;
    }
    if ((uint32_t) id >= KEY_PORT_COUNT)
    {
        return FSP_ERR_INVALID_ARGUMENT;
    }
    bsp_io_level_t level;
    fsp_err_t err = R_IOPORT_PinRead(&g_ioport_ctrl, s_pins[id], &level);
    if (err == FSP_SUCCESS)
    {
        *pressed = (level == JOYSTICK_ACTIVE_LEVEL);
    }
    return err;
}

fsp_err_t key_port_init(key_port_service_fn_t service)
{
    if ((service == NULL) || (__get_IPSR() != 0U) || (__get_PRIMASK() != 0U) ||
        (__get_BASEPRI() != 0U) || (__get_FAULTMASK() != 0U))
    {
        return FSP_ERR_INVALID_CALL;
    }
    if (s_open || ((SysTick->CTRL & SysTick_CTRL_ENABLE_Msk) != 0U))
    {
        return FSP_ERR_IN_USE;
    }
    uint32_t ticks = SystemCoreClock / 1000U;
    if ((ticks == 0U) || ((ticks - 1U) > SysTick_LOAD_RELOAD_Msk))
    {
        return FSP_ERR_INVALID_RATE;
    }
    fsp_err_t err = FSP_SUCCESS;
    for (uint32_t i = 0U; i < KEY_PORT_COUNT; ++i)
    {
        err = R_ICU_ExternalIrqOpen(&s_irq_ctrl[i], &s_irq_cfg[i]);
        if (err != FSP_SUCCESS)
        {
            key_port_close_irqs();
            return err;
        }
        ++s_open_count;
    }
    s_now_ms = 0U;
    s_tick_divider = 0U;
    s_irq_count = 0U;
    s_irq_mask = (1UL << KEY_PORT_COUNT) - 1UL; /* Include keys held at boot. */
    s_service = service;
    if (SysTick_Config(ticks) != 0U)
    {
        key_port_close_irqs();
        s_service = NULL;
        return FSP_ERR_INVALID_RATE;
    }
    s_tick_owned = true;
    NVIC_SetPriority(SysTick_IRQn, 13U); /* Below SPI and all key IRQ priorities. */
    s_open = true;
    for (uint32_t i = 0U; i < KEY_PORT_COUNT; ++i)
    {
        err = R_ICU_ExternalIrqEnable(&s_irq_ctrl[i]);
        if (err != FSP_SUCCESS)
        {
            key_port_deinit();
            break;
        }
    }
    return err;
}

void key_port_deinit(void)
{
    if (s_tick_owned)
    {
        SysTick->CTRL = 0U;
        SCB->ICSR = SCB_ICSR_PENDSTCLR_Msk;
        s_tick_owned = false;
    }
    key_port_close_irqs();
    s_open = false;
    s_service = NULL;
}

uint32_t key_port_now_ms(void)
{
    return s_now_ms;
}

uint32_t key_port_irq_count(void)
{
    return s_irq_count;
}

void key_port_irq_callback(external_irq_callback_args_t * p_args)
{
    if ((p_args != NULL) && s_open)
    {
        for (uint32_t i = 0U; i < KEY_PORT_COUNT; ++i)
        {
            if (p_args->channel == s_irq_cfg[i].channel)
            {
                ++s_irq_count;
                s_irq_mask |= 1UL << i;
                break;
            }
        }
    }
}

void SysTick_Handler(void)
{
    if (!s_open)
    {
        return;
    }
    ++s_now_ms;
    if (++s_tick_divider >= 5U)
    {
        s_tick_divider = 0U;
        /* Key IRQs can preempt SysTick: consume notifications atomically. */
        uint32_t primask = __get_PRIMASK();
        __disable_irq();
        uint32_t mask = s_irq_mask;
        s_irq_mask = 0U;
        __set_PRIMASK(primask);
        s_service(s_now_ms, mask);
    }
}
