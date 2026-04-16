#ifndef __DRIVER_CAPTURE_H
#define __DRIVER_CAPTURE_H

#include <stdio.h>
#include "n32g45x.h"  

extern uint16_t pe_ln_err_cnt;

void driver_capture_init(void);
void get_capture_value(uint16_t *value1, uint16_t *value2);
void get_pe_capture_value(uint16_t *value); //地线与火零反接
void clear_capture_value(void);
void clear_pe_capture_value(void); //地线与火零反接

#endif
