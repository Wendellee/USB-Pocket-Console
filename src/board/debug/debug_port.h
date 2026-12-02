#ifndef DEBUG_PORT_H_
#define DEBUG_PORT_H_
/* RTT is a RAM transport over the J-Link debug interface, not USB CDC. */
void debug_port_init(void);
void debug_port_printf(const char * format, ...);
int debug_port_get_key(void);
#endif
