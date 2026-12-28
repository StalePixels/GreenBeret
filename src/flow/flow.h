/* Bank flow: the loads, the menus, and the order of a game. */
#ifndef FLOW_H
#define FLOW_H

#include <stdint.h>
#include "spooge.h"

void *flow_run(void);
uint8_t load_all(void);             /* 0: a file could not be read */

extern orig_read_t load_request;    /* main memory */

#endif
