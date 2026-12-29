#include "vbat.h"

#include "board.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"

#define SAMPLES 16
#define MIN_MV  5000 /* below this the board is not on 12 V */

static adc_oneshot_unit_handle_t s_adc;
static adc_cali_handle_t s_cali;

void vbat_init(void)
{
    const adc_oneshot_unit_init_cfg_t unit = {.unit_id = ADC_UNIT_1};
    const adc_oneshot_chan_cfg_t channel = {.atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_DEFAULT};
    const adc_cali_curve_fitting_config_t cali = {
        .unit_id = ADC_UNIT_1, .atten = ADC_ATTEN_DB_12, .bitwidth = ADC_BITWIDTH_DEFAULT};
    if (adc_oneshot_new_unit(&unit, &s_adc) != ESP_OK ||
        adc_oneshot_config_channel(s_adc, (adc_channel_t)PIN_VBAT, &channel) != ESP_OK ||
        adc_cali_create_scheme_curve_fitting(&cali, &s_cali) != ESP_OK) {
        s_cali = NULL;
    }
}

uint32_t vbat_read_mv(void)
{
    if (!s_cali) {
        return 0;
    }
    uint32_t sum = 0;
    for (int i = 0; i < SAMPLES; i++) {
        int mv = 0;
        if (adc_oneshot_get_calibrated_result(s_adc, s_cali, (adc_channel_t)PIN_VBAT, &mv) != ESP_OK) {
            return 0;
        }
        sum += (uint32_t)mv;
    }
    const uint32_t mv = sum * VBAT_RATIO / SAMPLES;
    return mv < MIN_MV ? 0 : mv;
}
