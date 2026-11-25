#ifndef JOYSTICK_CONFIG_H_
#define JOYSTICK_CONFIG_H_

#include "bsp_api.h"

/* Source: schematic uploaded and physical directions confirmed by the user
 * on 2026-11-20. SW3 TM-4175-B-A; COM (pin 5) goes to GND.
 * External 10k pull-ups and 100nF capacitors; GPIO reads LOW when pressed.
 * Five IRQs: up15, down10, left11, right4, center14. All active LOW.
 */
#define JOYSTICK_PIN_UP       (BSP_IO_PORT_04_PIN_04) /* C, SW3 pin 3 */
#define JOYSTICK_PIN_DOWN     (BSP_IO_PORT_07_PIN_09) /* B, SW3 pin 4 */
#define JOYSTICK_PIN_LEFT     (BSP_IO_PORT_07_PIN_08) /* D, SW3 pin 6 */
#define JOYSTICK_PIN_RIGHT    (BSP_IO_PORT_04_PIN_02) /* A, SW3 pin 1 */
#define JOYSTICK_PIN_CENTER   (BSP_IO_PORT_04_PIN_03) /* CEN, SW3 pin 2 */
#define JOYSTICK_ACTIVE_LEVEL (BSP_IO_LEVEL_LOW)

#endif /* JOYSTICK_CONFIG_H_ */
