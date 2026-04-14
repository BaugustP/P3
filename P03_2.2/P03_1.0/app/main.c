/*
 * P03_1.0.c
 *
 * Created: 2026-02-27 15:20:22
 * Author : august
 */ 

#include <avr/io.h>
#include <p3.h>
#define BW  0
#define RGB 1

int main(void)
{
    lcd_init();
    hardware_init();
    timer0_ctc_init();
    rgb_pwm_init();
    
    while (1) 
    {
       general_overflow_management();
             
       /************************************************************************/
       /* B&W mode                                                             */
       /************************************************************************/
       if(menu_variable == BW) {
            
            lcd_gotoxy(1,1);
            lcd_print(bw_row1);
            lcd_gotoxy(1,2);
            lcd_print(row2);
            
            display_driver();
            bw_mode_management();                                                                                   
       } 
            
        /************************************************************************/
        /* RGB mode                                                             */
        /************************************************************************/
        else if(menu_variable == RGB) {
            
            lcd_gotoxy(1,1);
            lcd_print(rgb_row1);
            lcd_gotoxy(1,2);
            lcd_print(row2);
            
            display_driver();
            rgb_mode_management();
            expose(time_sek,red_channel,green_channel,blue_channel);                  
        }                                                                         
    }
}

