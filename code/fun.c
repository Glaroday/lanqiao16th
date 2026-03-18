#include "headfile.h"

RTC_TimeTypeDef sTime = {0};
RTC_DateTypeDef sDate = {0};
extern TIM_HandleTypeDef htim1;
extern TIM_HandleTypeDef htim2;
extern TIM_HandleTypeDef htim3;
int lcd_clearallensure;
int b1_state,b1_laststate,b2_state,b2_laststate,b3_state,b3_laststate,b4_state,b4_laststate;
int lcd_mode;
int para_state;
char text[30];
int fs_value_intended = 100;
int fs_value = 100;
int frequency_range = 2000;
int frequency_range_intended = 2000;
int adc1_value,adc2_value;
int ds_value = 1;
int ds_value_intended = 1;
int dr_value = 80;
int dr_value_intended = 80;
int lock_state;
float duty_out;
int frequency_out;
int activate_lock_num;
int frequency_in;
int minus,cf_recd,cd_recd,df_recd;
void activate_lock(){
	if (activate_lock_num ==0){
		lock_state = 0;
	}
}

void lcd_clearall(){
	if (lcd_clearallensure == 0){
		LCD_Clear(Black);
	}	
}
void led_show(uint8_t led,uint8_t mode){
	HAL_GPIO_WritePin(GPIOD,GPIO_PIN_2,GPIO_PIN_SET);
	if (mode){
		HAL_GPIO_WritePin(GPIOC,GPIO_PIN_8 << (led - 1) ,GPIO_PIN_RESET);
	}else{
		HAL_GPIO_WritePin(GPIOC,GPIO_PIN_8 << (led - 1) ,GPIO_PIN_SET);
	}
	HAL_GPIO_WritePin(GPIOD,GPIO_PIN_2,GPIO_PIN_RESET);
}

void b1_statescan(){
	b1_state=HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_0);
	if (b1_state == 0 && b1_laststate == 1){
		lcd_mode ++;
		lcd_mode %=3;
		lcd_clearallensure = 0;
	}
	b1_laststate = b1_state;
}

void b2_pwm_scan(TIM_HandleTypeDef *htim){
	b2_state=HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_1);
	if (b2_state == 0 && b2_laststate == 1){
		if (htim == &htim1){
			TIM1->CNT = 0;
		}
	}
	if (b2_state ==1 && b2_laststate == 0){
		if (htim == &htim1){
			if (TIM1->CNT<20000){
				lock_state ++;
				lock_state %=2;
			}else{
           sTime.Hours = 0;
           sTime.Minutes = 0;
           sTime.Seconds = 0;
					 HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
			}
			TIM1->CNT=0;
		}
	}
	b2_laststate = b2_state;
}
void b2_para_scan(){
	b2_state=HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_1);
	if (b2_state == 0 && b2_laststate == 1){
		para_state ++;
		para_state %=4;
	}
	b2_laststate = b2_state;
}

void b3_para_scan(){
	b3_state=HAL_GPIO_ReadPin(GPIOB,GPIO_PIN_2);
	if (b3_state == 0 && b3_laststate == 1){
		if (para_state == 0 ){
			ds_value_intended ++;
		}else if (para_state ==1 ){
			dr_value_intended +=10;
		}else if (para_state == 2){
			fs_value_intended +=100;
		}else if (para_state == 3){
			frequency_range_intended +=1000;
		}
	}
	b3_laststate = b3_state;
}

void b4_para_scan(){
	b4_state=HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_0);
	if (b4_state == 0 && b4_laststate == 1){
		if (para_state == 0 ){
			ds_value_intended --;
		}else if (para_state ==1 ){
			dr_value_intended -=10;
		}else if (para_state == 2){
			fs_value_intended -=100;
		}else if (para_state == 3){
			frequency_range_intended -=1000;
		}
	}
	b4_laststate = b4_state;
}

void proper_judge(){
	if (ds_value_intended < dr_value_intended && fs_value_intended < frequency_range_intended && frequency_range_intended > 1000 && dr_value_intended >10 && dr_value_intended<=100 && ds_value_intended > 0 ){
		ds_value = ds_value_intended;
		dr_value = dr_value_intended;
		fs_value = fs_value_intended;
		frequency_range = frequency_range_intended;
	}else{
		ds_value_intended = ds_value;
		dr_value_intended = dr_value;
		fs_value_intended = fs_value;
		frequency_range_intended = frequency_range;
	}
	
}

void pwm_generate(){
	if (lock_state == 0){
		int duty_steps = (dr_value - 10)/ds_value;
		int duty_step_length = 4096/duty_steps;
		if (adc1_value !=0){
			duty_out = (10 + (((adc1_value / duty_step_length)+1) * ds_value));
		}else{
			duty_out = 10;
		}
		int frequency_steps = (frequency_range - 1000)/fs_value;
		int frequency_step_length = 4096/frequency_steps;
		if (adc2_value != 0){
			frequency_out = 1000 + (((adc2_value / frequency_step_length)+1) * fs_value);
		}else{
			frequency_out = 1000;
		}
	}
	TIM3->CCR2 = 80000/frequency_out;
	TIM3->ARR = (TIM3->CCR2 / (duty_out/100))-1;
}

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim){
	if (htim == &htim2){
		frequency_in = HAL_TIM_ReadCapturedValue(&htim2,TIM_CHANNEL_1);
		TIM2->CNT = 0;
		frequency_in = 1000000/frequency_in;
	}
}

void detect_abnormal(){
	minus = abs(frequency_out - frequency_in);
	if (minus > 1000){
		cf_recd = frequency_out;
		cd_recd = duty_out;
		df_recd = frequency_in;
		led_show(3,1);
	}else{
		led_show(3,0);
	}
}

void lcd_show(){
		HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
		HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);
	if (lcd_mode == 0 ){
		led_show(1,1);
		lcd_clearall();
		lcd_clearallensure ++;
		b2_pwm_scan(&htim1);
		proper_judge();
		para_state = 0;
		pwm_generate();
		activate_lock();
		activate_lock_num =1;
		detect_abnormal();
		sprintf(text,"       PWM");
		LCD_DisplayStringLine(Line1,(uint8_t *)text);
		sprintf(text,"   CF=%dHz",frequency_out);
		LCD_DisplayStringLine(Line3,(uint8_t *)text);
		sprintf(text,"   CD=%.0f%%",duty_out);
		LCD_DisplayStringLine(Line4,(uint8_t *)text);
		sprintf(text,"   DF=%dHz    ",frequency_in);
		LCD_DisplayStringLine(Line5,(uint8_t *)text);
		if (lock_state == 0){
			led_show(2,0);
		sprintf(text,"   ST=UNLOCK");
		LCD_DisplayStringLine(Line6,(uint8_t *)text);
		}else{
			led_show(2,1);
		sprintf(text,"   ST=LOCK     ");
		LCD_DisplayStringLine(Line6,(uint8_t *)text);
		}

		sprintf(text,"   %dH%dM%dS      ",sTime.Hours,sTime.Minutes,sTime.Seconds);
		LCD_DisplayStringLine(Line7,(uint8_t *)text);
		HAL_ADC_Start(&hadc1);
		HAL_ADC_Start(&hadc2);
		adc1_value = HAL_ADC_GetValue(&hadc2);
		adc2_value = HAL_ADC_GetValue(&hadc1);
		
	}else if (lcd_mode == 1){
		led_show(1,0);
		led_show(2,0);
		lcd_clearall();
		lcd_clearallensure ++;
		sprintf(text,"       RECD");
		LCD_DisplayStringLine(Line1,(uint8_t *)text);
		sprintf(text,"   CF=%dHz",cf_recd);
		LCD_DisplayStringLine(Line3,(uint8_t *)text);
		sprintf(text,"   CD=%d%%",cd_recd);
		LCD_DisplayStringLine(Line4,(uint8_t *)text);
		sprintf(text,"   DF=%dHz",df_recd);
		LCD_DisplayStringLine(Line5,(uint8_t *)text);
		sprintf(text,"   XF=%dHz",minus);
		LCD_DisplayStringLine(Line6,(uint8_t *)text);
		sprintf(text,"   %dH%dM%dS         ",sTime.Hours,sTime.Minutes,sTime.Seconds);
		LCD_DisplayStringLine(Line7,(uint8_t *)text);
	}else if (lcd_mode == 2){
		lcd_clearall();
		lcd_clearallensure ++;
		b2_para_scan();
		b3_para_scan();
		b4_para_scan();
		sprintf(text,"       PARA");
		LCD_DisplayStringLine(Line1,(uint8_t *)text);
		sprintf(text,"   DS=%d%%    ",ds_value_intended);
		LCD_DisplayStringLine(Line3,(uint8_t *)text);
		sprintf(text,"   DR=%d%%    ",dr_value_intended);
		LCD_DisplayStringLine(Line4,(uint8_t *)text);
		sprintf(text,"   FS=%dHz    ",fs_value_intended);
		LCD_DisplayStringLine(Line5,(uint8_t *)text);
		sprintf(text,"   FR=%dHz    ",frequency_range_intended);
		LCD_DisplayStringLine(Line6,(uint8_t *)text);
	}
	
}
