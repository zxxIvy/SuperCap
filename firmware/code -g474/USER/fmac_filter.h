#ifndef USER_FMAC_FILTER_H_
#define USER_FMAC_FILTER_H_

#include <stdint.h>

#include "stm32g4xx_hal.h"

HAL_StatusTypeDef fmac_filter_configure(FMAC_HandleTypeDef* fmac, int16_t* output_buffer,
                                        uint16_t* output_size);

#endif  // USER_FMAC_FILTER_H_
