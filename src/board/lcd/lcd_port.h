/*
 * lcd_port.h
 *
 *  Created on: 2026年11月18日
 *      Author: Wendell
 */

#ifndef LCD_PORT_H_
#define LCD_PORT_H_

#include <stdbool.h>
#include "hal_data.h"

/* WarmStart must have opened g_ioport before calling this function.
 * Opens SPI only; does not perform the panel reset/initialization sequence.
 * Call from the main loop with interrupts enabled. Repeated calls are safe.
 */
fsp_err_t lcd_port_init(void);

/* Blocking, 8-bit transfer. Does not change CS/DC.
 * Exclusive single-caller use of g_spi_lcd; no ISR or masked-interrupt calls.
 * length==0 is a no-op. Otherwise data must remain valid until return.
 * On completion timeout / callback error, SPI is closed before returning:
 * call lcd_port_init() and reinitialize the panel before drawing again.
 */
fsp_err_t lcd_port_spi_write(const uint8_t * data, uint32_t length);

/* true = electrical HIGH; false = LOW (CS and RESET are active LOW).
 * GPIO failures are latched and reported by init / the next SPI write.
 */
void lcd_port_cs(bool high);
void lcd_port_dc(bool high);
void lcd_port_reset(bool high);
void lcd_port_delay_ms(uint32_t milliseconds);

/* Called by FSP interrupt handlers; only records the transfer result. */
void lcd_spi_callback(spi_callback_args_t * p_args);

#endif /* LCD_PORT_H_ */

