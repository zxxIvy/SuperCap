#include "fmac_filter.h"

static int16_t coefficients_a[] = {32257, 0};
static int16_t coefficients_b[] = {255, 255, 0};

HAL_StatusTypeDef fmac_filter_configure(FMAC_HandleTypeDef* fmac, int16_t* output_buffer,
                                        uint16_t* output_size)
{
  if (fmac == NULL || output_buffer == NULL || output_size == NULL)
  {
    return HAL_ERROR;
  }

  FMAC_FilterConfigTypeDef config = {0};
  config.CoeffBaseAddress = 0;
  config.CoeffBufferSize = 5;
  config.InputBaseAddress = 5;
  config.InputBufferSize = 7;
  config.InputThreshold = FMAC_THRESHOLD_1;
  config.OutputBaseAddress = 12;
  config.OutputBufferSize = 6;
  config.OutputThreshold = FMAC_THRESHOLD_1;
  config.pCoeffA = coefficients_a;
  config.CoeffASize = 2;
  config.pCoeffB = coefficients_b;
  config.CoeffBSize = 3;
  config.Filter = FMAC_FUNC_IIR_DIRECT_FORM_1;
  config.InputAccess = FMAC_BUFFER_ACCESS_NONE;
  config.OutputAccess = FMAC_BUFFER_ACCESS_DMA;
  config.Clip = FMAC_CLIP_ENABLED;
  config.P = 3;
  config.Q = 2;
  config.R = 0;

  HAL_StatusTypeDef status = HAL_FMAC_FilterConfig(fmac, &config);
  if (status != HAL_OK)
  {
    return status;
  }
  return HAL_FMAC_FilterStart(fmac, output_buffer, output_size);
}
