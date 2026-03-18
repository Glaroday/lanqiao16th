#ifndef _fun_h
#define _fun_h

void lcd_clearall(void);
void led_show(uint8_t led,uint8_t mode);
void b1_statescan(void);
void b2_para_scan(void);
void b3_para_scan(void);
void b4_para_scan(void);
void pwm_generate(void);
void lcd_show(void);
void proper_judge(void);
void detect_abnormal(void);
void b2_pwm_scan(TIM_HandleTypeDef *htim);
#endif
