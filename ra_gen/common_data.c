/* generated common source file - do not edit */
#include "common_data.h"
icu_instance_ctrl_t g_right_irq4_ctrl;

/** External IRQ extended configuration for ICU HAL driver */
const icu_extended_cfg_t g_right_irq4_ext_cfg =
{ .filter_src = EXTERNAL_IRQ_DIGITAL_FILTER_PCLK_DIV, };

const external_irq_cfg_t g_right_irq4_cfg =
{ .channel = 4, .trigger = EXTERNAL_IRQ_TRIG_FALLING, .filter_enable = true, .clock_source_div =
          EXTERNAL_IRQ_CLOCK_SOURCE_DIV_64,
  .p_callback = key_port_irq_callback,
  /** If NULL then do not add & */
#if defined(NULL)
    .p_context           = NULL,
#else
  .p_context = (void*) &NULL,
#endif
  .p_extend = (void*) &g_right_irq4_ext_cfg,
  .ipl = (12),
#if defined(VECTOR_NUMBER_ICU_IRQ4)
    .irq                 = VECTOR_NUMBER_ICU_IRQ4,
#else
  .irq = FSP_INVALID_VECTOR,
#endif
        };
/* Instance structure to use this module. */
const external_irq_instance_t g_right_irq4 =
{ .p_ctrl = &g_right_irq4_ctrl, .p_cfg = &g_right_irq4_cfg, .p_api = &g_external_irq_on_icu };
icu_instance_ctrl_t g_left_irq11_ctrl;

/** External IRQ extended configuration for ICU HAL driver */
const icu_extended_cfg_t g_left_irq11_ext_cfg =
{ .filter_src = EXTERNAL_IRQ_DIGITAL_FILTER_PCLK_DIV, };

const external_irq_cfg_t g_left_irq11_cfg =
{ .channel = 11, .trigger = EXTERNAL_IRQ_TRIG_FALLING, .filter_enable = true, .clock_source_div =
          EXTERNAL_IRQ_CLOCK_SOURCE_DIV_64,
  .p_callback = key_port_irq_callback,
  /** If NULL then do not add & */
#if defined(NULL)
    .p_context           = NULL,
#else
  .p_context = (void*) &NULL,
#endif
  .p_extend = (void*) &g_left_irq11_ext_cfg,
  .ipl = (12),
#if defined(VECTOR_NUMBER_ICU_IRQ11)
    .irq                 = VECTOR_NUMBER_ICU_IRQ11,
#else
  .irq = FSP_INVALID_VECTOR,
#endif
        };
/* Instance structure to use this module. */
const external_irq_instance_t g_left_irq11 =
{ .p_ctrl = &g_left_irq11_ctrl, .p_cfg = &g_left_irq11_cfg, .p_api = &g_external_irq_on_icu };
icu_instance_ctrl_t g_down_irq10_ctrl;

/** External IRQ extended configuration for ICU HAL driver */
const icu_extended_cfg_t g_down_irq10_ext_cfg =
{ .filter_src = EXTERNAL_IRQ_DIGITAL_FILTER_PCLK_DIV, };

const external_irq_cfg_t g_down_irq10_cfg =
{ .channel = 10, .trigger = EXTERNAL_IRQ_TRIG_FALLING, .filter_enable = true, .clock_source_div =
          EXTERNAL_IRQ_CLOCK_SOURCE_DIV_64,
  .p_callback = key_port_irq_callback,
  /** If NULL then do not add & */
#if defined(NULL)
    .p_context           = NULL,
#else
  .p_context = (void*) &NULL,
#endif
  .p_extend = (void*) &g_down_irq10_ext_cfg,
  .ipl = (12),
#if defined(VECTOR_NUMBER_ICU_IRQ10)
    .irq                 = VECTOR_NUMBER_ICU_IRQ10,
#else
  .irq = FSP_INVALID_VECTOR,
#endif
        };
/* Instance structure to use this module. */
const external_irq_instance_t g_down_irq10 =
{ .p_ctrl = &g_down_irq10_ctrl, .p_cfg = &g_down_irq10_cfg, .p_api = &g_external_irq_on_icu };
icu_instance_ctrl_t g_up_irq15_ctrl;

/** External IRQ extended configuration for ICU HAL driver */
const icu_extended_cfg_t g_up_irq15_ext_cfg =
{ .filter_src = EXTERNAL_IRQ_DIGITAL_FILTER_PCLK_DIV, };

const external_irq_cfg_t g_up_irq15_cfg =
{ .channel = 15, .trigger = EXTERNAL_IRQ_TRIG_FALLING, .filter_enable = true, .clock_source_div =
          EXTERNAL_IRQ_CLOCK_SOURCE_DIV_64,
  .p_callback = key_port_irq_callback,
  /** If NULL then do not add & */
#if defined(NULL)
    .p_context           = NULL,
#else
  .p_context = (void*) &NULL,
#endif
  .p_extend = (void*) &g_up_irq15_ext_cfg,
  .ipl = (12),
#if defined(VECTOR_NUMBER_ICU_IRQ15)
    .irq                 = VECTOR_NUMBER_ICU_IRQ15,
#else
  .irq = FSP_INVALID_VECTOR,
#endif
        };
/* Instance structure to use this module. */
const external_irq_instance_t g_up_irq15 =
{ .p_ctrl = &g_up_irq15_ctrl, .p_cfg = &g_up_irq15_cfg, .p_api = &g_external_irq_on_icu };
icu_instance_ctrl_t g_center_irq14_ctrl;

/** External IRQ extended configuration for ICU HAL driver */
const icu_extended_cfg_t g_center_irq14_ext_cfg =
{ .filter_src = EXTERNAL_IRQ_DIGITAL_FILTER_PCLK_DIV, };

const external_irq_cfg_t g_center_irq14_cfg =
{ .channel = 14, .trigger = EXTERNAL_IRQ_TRIG_FALLING, .filter_enable = true, .clock_source_div =
          EXTERNAL_IRQ_CLOCK_SOURCE_DIV_64,
  .p_callback = key_port_irq_callback,
  /** If NULL then do not add & */
#if defined(NULL)
    .p_context           = NULL,
#else
  .p_context = (void*) &NULL,
#endif
  .p_extend = (void*) &g_center_irq14_ext_cfg,
  .ipl = (12),
#if defined(VECTOR_NUMBER_ICU_IRQ14)
    .irq                 = VECTOR_NUMBER_ICU_IRQ14,
#else
  .irq = FSP_INVALID_VECTOR,
#endif
        };
/* Instance structure to use this module. */
const external_irq_instance_t g_center_irq14 =
{ .p_ctrl = &g_center_irq14_ctrl, .p_cfg = &g_center_irq14_cfg, .p_api = &g_external_irq_on_icu };
ioport_instance_ctrl_t g_ioport_ctrl;
const ioport_instance_t g_ioport =
{ .p_api = &g_ioport_on_ioport, .p_ctrl = &g_ioport_ctrl, .p_cfg = &g_bsp_pin_cfg, };
void g_common_init(void)
{
}
