/*
 * p3.h
 *
 * Created: 2026-03-04 16:04:46
 *  Author: augus
 */ 


#ifndef P3_H_
#define P3_H_

/* Includes for p3 */
#include <avr/io.h>
#include <stdbool.h>
#include <avr/interrupt.h>

/************************************************************************/
/* Volatile interrupt variables                                         */
/************************************************************************/
extern volatile uint8_t overflow_count;
extern volatile uint8_t one_second_flag;
extern volatile bool sw3;
extern volatile bool sw4;
extern volatile bool rotary1_cw;
extern volatile bool rotary1_ccw;
extern volatile bool rotary2_cw;
extern volatile bool rotary2_ccw;
extern volatile bool rotary1_sw;
extern volatile bool rotary2_sw;
extern volatile uint8_t rgb_variable;
extern volatile uint8_t menu_variable;

/************************************************************************/
/* Function variables                                                   */
/************************************************************************/
extern uint8_t rgb_row1[];
extern uint16_t red_channel;
extern uint16_t green_channel;
extern uint16_t blue_channel;
extern uint8_t bw_row1[];
extern uint8_t bw_filter;
extern uint8_t row2[];
extern uint8_t time_sek;

/************************************************************************/
/* Prototypes                                                           */
/************************************************************************/
void hardware_init();
void rgb_pwm_init();
void lcdCommand (unsigned char cmd);
void lcdData (unsigned char data);
void lcd_init ();
void lcd_gotoxy (unsigned char x, unsigned char y);
void lcd_print (unsigned char * str);
void timer0_ctc_init(void);
void expose(uint8_t exposure_time,uint8_t red, uint16_t green, uint16_t blue);
void rgb_pwm_set(uint8_t red, uint16_t green, uint16_t blue);
void bw_mode_management();
void rgb_mode_management();
void general_overflow_management();
void display_driver();







#endif /* P3_H_ */