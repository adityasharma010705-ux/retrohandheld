#include "retrohandheld_input_adapter.h"
#include "config.h"
#include "input_mapper.h"
#include "retrohandheld_input_map.h"
#if RH_HARDWARE_WIRING_CONFIRMED
#include "direct_buttons_espidf.h"
#include "joystick_adc_espidf.h"
#include "joystick_axes.h"
#include "joystick_mapper.h"
static rh_direct_buttons_t s_buttons;
static rh_joystick_adc_t s_adc=RH_JOYSTICK_ADC_INITIALIZER;
static int s_ready;
#endif
void rh_retrohandheld_input_init(void){
#if RH_HARDWARE_WIRING_CONFIRMED
 const gpio_num_t pins[RH_DIRECT_BUTTON_COUNT]={RG_GPIO_BTN_UP,RG_GPIO_BTN_DOWN,RG_GPIO_BTN_LEFT,RG_GPIO_BTN_RIGHT,RG_GPIO_BTN_A,RG_GPIO_BTN_B,RG_GPIO_BTN_X,RG_GPIO_BTN_Y,RG_GPIO_BTN_L1,RG_GPIO_BTN_L2,RG_GPIO_BTN_R1,RG_GPIO_BTN_R2,RG_GPIO_BTN_L3,RG_GPIO_BTN_R3,RG_GPIO_BTN_START,RG_GPIO_BTN_SELECT,RG_GPIO_BTN_VOLUME_DOWN,RG_GPIO_BTN_VOLUME_UP};
 const adc_channel_t channels[4]={RG_ADC_JOYSTICK_LX,RG_ADC_JOYSTICK_LY,RG_ADC_JOYSTICK_RX,RG_ADC_JOYSTICK_RY};
 s_ready=0;if(rh_direct_buttons_init(&s_buttons,pins)!=0)return;
 if(rh_joystick_adc_init(&s_adc,channels)!=ESP_OK){rh_direct_buttons_deinit(&s_buttons);return;}s_ready=1;
#endif
}
void rh_retrohandheld_input_deinit(void){
#if RH_HARDWARE_WIRING_CONFIRMED
 if(s_adc.initialized)(void)rh_joystick_adc_deinit(&s_adc);rh_direct_buttons_deinit(&s_buttons);s_ready=0;
#endif
}
uint32_t rh_retrohandheld_input_read(void){
#if RH_HARDWARE_WIRING_CONFIRMED
 if(!s_ready)return 0;uint32_t buttons=0;if(rh_direct_buttons_read(&s_buttons,&buttons)!=0)return 0;
 rh_joystick_adc_reading_t r;if(rh_joystick_adc_read(&s_adc,&r)==ESP_OK){
 const int raw[4]={r.left_x,r.left_y,r.right_x,r.right_y};
 const rh_joystick_calibration_t l={RH_JOYSTICK_L_CENTER_X,RH_JOYSTICK_L_CENTER_Y,RH_JOYSTICK_L_DEADZONE,RH_JOYSTICK_L_INVERT_X,RH_JOYSTICK_L_INVERT_Y};
 const rh_joystick_calibration_t q={RH_JOYSTICK_R_CENTER_X,RH_JOYSTICK_R_CENTER_Y,RH_JOYSTICK_R_DEADZONE,RH_JOYSTICK_R_INVERT_X,RH_JOYSTICK_R_INVERT_Y};
 rh_joystick_axes_t axes;if(rh_joystick_axes_from_raw(raw,&l,&q,&axes)==0)buttons|=rh_dual_joystick_directions(axes.left_x,axes.left_y,axes.right_x,axes.right_y,RH_JOYSTICK_DIGITAL_THRESHOLD);
 }return rh_retrohandheld_map_buttons(buttons);
#else
 return 0;
#endif
}
