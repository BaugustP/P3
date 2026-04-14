/*
 * p3.c
 *
 * Created: 2026-02-27 15:23:38
 *  Author: august
 */ 

#include "p3.h"
#define F_CPU 16000000UL
#include <util/delay.h>
#define BUZZER 0
#define FAN    3
#define RED    0
#define GREEN  1
#define BLUE   2

/************************************************************************/
/* Hardware initiation                                                  */
/* Declare inputs / outputs and interrupts                              */
/************************************************************************/
void hardware_init() {
    
    DDRD |= (1<<3);
    DDRB |= ((1<<BUZZER) | (1<<1) | (1<<2));                         // LED pwm, buzzer as outputs
    DDRC &= ~((1<<0) | (1<<1) | (1<<2) | (1<<3) | (1<<4) | (1<<5));      // PC0-PC5 as inputs
    PORTC |= ((1<<1) | (1<<2) |(1<<4) | (1<<5));                         // Internal pull-up PC1-PC2 & PC4-PC5
                                                        

    PCICR  |= (1<<PCIE1) | (1<<PCIE0);                                  // Enable PORTC & PORTB pin change interrupts
    PCMSK1 |= (1<<0) | (1<<1) | (1<<2) | (1<<3) | (1<<4) | (1<<5);      // Pin change enabled for PC0-PC5
    PCMSK0 |= (1<<4) | (1<<5);                                          // Pin change enabled for PB4,PB5    
    sei();                                                              // enable global interrupts
}

/****************************************************************************************/
/* RGB pwm initiation for PD3,PB1 & PB2                                                 */
/*                                                                                      */
/* PD3(red) uses timer 2 (8bit) and PB1(green) & PB2(blue) uses timer 1 (16bit)         */
/* Red channel  : 0-255    = 0-100% f= 122 Hz                                           */
/* Green channel: 0-1000 = 0-100% f= 125 Hz                                             */
/* Blue channel : 0-1000  = 0-100% f= 125 Hz                                            */
/****************************************************************************************/
void rgb_pwm_init () {
       
    ICR1 = 1000;
    OCR2B = 255;
    OCR1A = ICR1 - 0;
    OCR1B = ICR1 - 0;
    TCCR2A = 0x31;  /* Phase correct pwm, inverted.              */
    TCCR2B = 0x06;  /*  N = 256 (sets frequency to 122,5 Hz)     */
                
    TCCR1A = (1 << COM1A1) | (1 << COM1A0) |  /* Inverted PWM on OC1A    */
             (1 << COM1B1) | (1 << COM1B0);   /* Inverted PWM on OC1B    */
    TCCR1B = (1 << WGM13) |                   /* Phase Correct, TOP=ICR1 */
             (1 << CS11)  | (1 << CS10);      /* Prescaler=64 f= 125 Hz  */

}

/****************************************************************************************/
/* Functions for the display                                                            */
/* Uses PORTD (PD3 excluded)5-7 data, 0-2 RS,RW,EN                                      */
/*                                                                                      */
/* From the book:                                                                       */
/* "The AVR Microcontroller and embedded systems using assembly and C" Page:            */
/*                                                                                      */
/****************************************************************************************/
#define LCD_PORT PORTD
#define LCD_DDR DDRD
#define LCD_RS 0    // LCD RS
#define LCD_RW 1    // LCD RW
#define LCD_EN 2    // LCD EN

void lcdCommand (unsigned char cmd){
    
    LCD_PORT = (LCD_PORT & 0x0F) | (cmd & 0xF0); // high nibble
    LCD_PORT &= ~(1<<LCD_RS);                    // RS = 0 for command
    LCD_PORT &= ~(1<<LCD_RW);                    // RW = 0 for write
    LCD_PORT |= (1<<LCD_EN);                     // EN = 1 for H-to-L pulse
    _delay_us(1);                                // make EN pulse wider
    LCD_PORT &= ~(1<<LCD_EN);                    // EN = 0 for H-to_L pulse
    _delay_us(100);
    
    LCD_PORT = (LCD_PORT & 0x0F) | (cmd<<4);  // low nibble
    LCD_PORT |= (1<<LCD_EN);                  // EN = 1 for H-to-L pulse
    _delay_us(1);                             // make EN pulse wider
    LCD_PORT &= ~(1<<LCD_EN);                 // EN = 0 for H-to-L pulse
    _delay_us(100);                           // wait
}

void lcdData (unsigned char data) {
    
    LCD_PORT = (LCD_PORT & 0x0F) | (data & 0xF0);   // high nibble
    LCD_PORT |= (1<<LCD_RS);                        // RS = 1 for data
    LCD_PORT &= ~(1<<LCD_RW);                       // RW = 0 for write
    LCD_PORT |= (1<<LCD_EN);                        // EN = 1 for H-to-L pulse
    _delay_us(1);                                   // make EN pulse wider
    LCD_PORT &= ~(1<<LCD_EN);                       // make EN = 0 for H-to-L pulse
    LCD_PORT = (LCD_PORT&0x0F) | (data<<4);         // low nibble
    LCD_PORT |= (1<<LCD_EN);                        // EN = 1 for H-to-L pulse
    _delay_us(1);                                   // make EN pulse wider
    LCD_PORT &= ~(1<<LCD_EN);                       // EN = 0 for H-to-L pulse
    _delay_us(100);                                 // wait
}

void lcd_init () {
    
    LCD_DDR = 0xFF;
    LCD_PORT &= ~(1<<LCD_EN);   // LCD_EN = 0
    _delay_ms(1000);
    lcdCommand(0x33);           // send $33 init.
    lcdCommand(0x32);           // send $32 init.
    lcdCommand(0x28);           // init.LCD 2 line, 5'7 matrix
    lcdCommand(0x0e);           // display on, cursor on
    lcdCommand(0x01);           // clear LCD
    _delay_us(2000);
    lcdCommand(0x06);           // shift cursor right
}

const unsigned char firstCharAdr[]={0x80,0xC0,0x94,0xD4};
void lcd_gotoxy (unsigned char x, unsigned char y) {
    
    lcdCommand(firstCharAdr[y-1] + x - 1);
    _delay_us(100);
}

void lcd_print (unsigned char * str) {
    
    unsigned char i = 0;
    
    while(str[i] != 0) {  // while its not at the end of string
        
        lcdData (str[i]);   // show str[i] on the LCD
        i++;
    }
}

/************************************************************************/
/* Display driver                                                       */
/*                                                                      */
/* ACSII conversion                                                     */
/* Variables for BW mode & RGB                                          */
/* RGB variables is used in RGB mode to set pwm                         */
/* Time_sek controls exposure time                                      */
/************************************************************************/
uint8_t rgb_row1[] = "RGB: XXX XXX XXX";
uint16_t red_channel = 128;
uint16_t green_channel = 500;
uint16_t blue_channel = 500;   
uint8_t bw_row1[] = "B&W: XX         ";
uint8_t bw_filter = 0;   
uint8_t row2[] = "Time:XX";
uint8_t time_sek = 0;

void display_driver(){
    
    // Extract and convert each digit to ASCII(BW)
    bw_row1[5] = ((bw_filter % 100) / 10) + '0';   // Tens digit
    bw_row1[6] = (bw_filter % 10) + '0';           // Units digit
    
     // Extract and convert each digit to ASCII (Red channel)
    rgb_row1[5] = (red_channel / 100) + '0';          // hundreds digit
    rgb_row1[6] = ((red_channel % 100) / 10) + '0';   // Tens digit
    rgb_row1[7] = (red_channel % 10) + '0';           // Units digit
             
    // Extract and convert each digit to ASCII (Green channel)
    rgb_row1[9] = (green_channel/ 100) + '0';          // hundreds digit
    rgb_row1[10] = ((green_channel % 100) / 10) + '0';   // Tens digit
    rgb_row1[11] = (green_channel % 10) + '0';           // Units digit
             
    // Extract and convert each digit to ASCII (Blue channel)
    rgb_row1[13] = (blue_channel / 100) + '0';          // hundreds digit
    rgb_row1[14] = ((blue_channel % 100) / 10) + '0';   // Tens digit
    rgb_row1[15] = (blue_channel% 10) + '0';           // Units digit
            
    // Extract and convert each digit to ASCII(time)               
    row2[5] = ((time_sek % 100) / 10) + '0';   // Tens digit
    row2[6] = (time_sek % 10) + '0';           // Units digit 
}

/************************************************************************/
/* BW mode management                                                   */
/*                                                                      */
/* Each filter as a set RGB value to simulate actual-                   */
/* Ilford Multigrade filters 00-5                                       */
/* This scale is 0-10 to get rid of half steps in the gradation         */
/* OPT4048 sensor used to determine RGB values for each filter.         */
/* Overflow & rotary management                                         */
/************************************************************************/
void bw_mode_management(){
    
    if(bw_filter == 0){
        expose(time_sek,128,500,500);
    }
    else if(bw_filter == 1){
        expose(time_sek,128,500,500);
    }
    else if(bw_filter == 2){
        expose(time_sek,128,500,500);
    }
    else if(bw_filter == 3){
        expose(time_sek,128,500,500);
    }    
    else if(bw_filter == 4){
        expose(time_sek,128,500,500);
    }
    else if(bw_filter == 5){
        expose(time_sek,128,500,500);
    }    
    else if(bw_filter == 6){
        expose(time_sek,128,500,500);
    }
    else if(bw_filter == 7){
        expose(time_sek,128,500,500);
    }
    else if(bw_filter == 8){
        expose(time_sek,128,500,500);
    }
    else if(bw_filter == 9){
        expose(time_sek,128,500,500);
    } 
    else if(bw_filter == 10){
        expose(time_sek,128,500,500);
    }
                                   
    if(bw_filter == 11) {                
                bw_filter = 10;
            }
            
    else if(bw_filter == 255){                
        bw_filter = 0;
    }
            
    if(rotary1_cw){                
        rotary1_cw = 0;
        bw_filter++;
    }
            
    else if(rotary1_ccw){                
        rotary1_ccw = 0;
        bw_filter--;
    }
            
    else if(rotary2_cw) {            
        rotary2_cw = 0;     // clear flag
        time_sek++;
    } 
    else if(rotary2_ccw){            
        rotary2_ccw = 0;    // clear flag
        time_sek--;
    }                                   
}

/************************************************************************/
/* RGB mode management                                                  */
/*                                                                      */
/* OPT4048 sensor is used to determine starting filtration              */
/* Based on subtractive starting filtration of 50Y, 60M, 0C             */                                                                       
/* Overflow and rotary management                                       */
/************************************************************************/
void rgb_mode_management(){
    
    if(red_channel == 256){
        red_channel = 255;
    }
    else if(red_channel == 65535){
        red_channel = 0;
    }                                         
                         
    if(green_channel == 1000 ) {
            
        green_channel = 999;
    }
            
    else if(green_channel == 65535) {
                
        green_channel = 0;
    }
        
    if(blue_channel == 1000) {
            
        blue_channel = 999;
    }
             
    else if(blue_channel == 65535){
                 
        blue_channel = 0;
    }
        
    if(rgb_variable == 3) {
            
        rgb_variable = 0;
    }

    if(rgb_variable == RED){
            
        if (rotary1_cw) {
            rotary1_cw = 0;         
            red_channel++;
                
        }
            
        else if (rotary1_ccw) {
        rotary1_ccw = 0;        
        red_channel--;
            
        }
    } 
        
        else if(rgb_variable == GREEN){
            
        if (rotary1_cw) {
            rotary1_cw = 0;         
            green_channel++;
                
        }
            
        else if (rotary1_ccw) {
        rotary1_ccw = 0;        
        green_channel--;
            
        }
    }
        
        else if(rgb_variable == BLUE){
            
        if (rotary1_cw) {
            rotary1_cw = 0;        
            blue_channel++;
                
        }
            
        if (rotary1_ccw) {
        rotary1_ccw = 0;        
        blue_channel--;
            
        }
    } 
        
    if(rotary2_cw) {
            
        rotary2_cw = 0;     
        time_sek++;
    } 
    else if(rotary2_ccw){
            
        rotary2_ccw = 0;    
        time_sek--;
    }
}

/************************************************************************/
/* General overflow management                                          */
/************************************************************************/
void general_overflow_management(){
    
    if(menu_variable == 2) {
            
        menu_variable = 0;
    }
        
    if((time_sek == 99) || (time_sek == 255)){
            
        time_sek = 0;
    }            
}

/****************************************************************************************/
/* Timer initiation for exposure & buzzer time keeping                                  */
/*                                                                                      */
/* Uses Timer0 and compare match A interrupt                                            */
/* 125 interrupts = 1 second                                                            */
/*                                                                                      */
/****************************************************************************************/

void timer0_ctc_init(void) {
    
    TCCR0A = (1<<WGM01);            // Set CTC mode (WGM01 = 1, WGM00 = 0)
    OCR0A = 124;                    // Set compare match value 16MHz / 1024 / 125 interrupts = 1Hz    
    TIMSK0 = (1<<OCIE0A);           // enable timer0 compare match A interrupt
    
}

/****************************************************************************************/
/* Interrupts for rotary and switches                                                   */
/*                                                                                      */
/* Pin change interrupt active on PORTC PINS: PC0-PC5(Rotary 1 & 2)                     */
/* And PORTB PINS: PB4 & PB5                                                            */
/* Volatile interrupt variables                                                         */
/****************************************************************************************/
volatile uint8_t overflow_count  = 0;
volatile uint8_t one_second_flag = 0;
volatile bool rotary1_cw    = 0;
volatile bool rotary1_ccw   = 0;
volatile bool rotary2_cw    = 0;
volatile bool rotary2_ccw   = 0;
volatile bool rotary1_sw    = 0;
volatile bool rotary2_sw    = 0;
volatile uint8_t rgb_variable  = 0;
volatile uint8_t menu_variable = 0;
volatile bool sw3              = 0;
volatile bool sw4              = 0;
ISR(TIMER0_COMPA_vect) {
    overflow_count++;
    if (overflow_count >= 125) {
        overflow_count  = 0;
        one_second_flag = 1;
        
        PORTB |= (1<<BUZZER);
        _delay_us(100);
        PORTB &= ~(1<<BUZZER);
    }                  
}

ISR(PCINT1_vect) {
    
    static uint8_t pc0_last_state = 0;
    static uint8_t pc1_last_state = 0;
    static uint8_t pc2_last_state = 0;
    static uint8_t pc3_last_state = 0;
    static uint8_t pc4_last_state = 0;
    static uint8_t pc5_last_state = 0;

    uint8_t pc0_current_state = (PINC & (1<<0)) ? 1 : 0;
    uint8_t pc1_current_state = (PINC & (1<<1)) ? 1 : 0;
    uint8_t pc2_current_state = (PINC & (1<<2)) ? 1 : 0;
    uint8_t pc3_current_state = (PINC & (1<<3)) ? 1 : 0;
    uint8_t pc4_current_state = (PINC & (1<<4)) ? 1 : 0;
    uint8_t pc5_current_state = (PINC & (1<<5)) ? 1 : 0;

    if (pc1_current_state != pc1_last_state) {
        if (pc2_current_state != pc1_current_state) {
            rotary1_ccw = 1;    // Counter-Clockwise
            } else {
            rotary1_cw = 1;   // Clockwise
        }
    }
    
    else if (pc4_current_state != pc4_last_state) {
        if (pc5_current_state != pc4_current_state) {
            rotary2_ccw = 1;    // Counter-Clockwise
            } else {
            rotary2_cw = 1;   // Clockwise
        }
    }
    
    else if (!pc0_last_state && pc0_current_state) {
        
        rgb_variable++; 
        
    }
    
    else if(!pc3_last_state && pc3_current_state) {
        
        menu_variable++;
    }
    
    pc0_last_state = pc0_current_state;
    pc1_last_state = pc1_current_state;
    pc2_last_state = pc2_current_state;
    pc3_last_state = pc3_current_state;
    pc4_last_state = pc4_current_state;
    pc5_last_state = pc5_current_state;
}

ISR(PCINT0_vect){
    
    static uint8_t pb4_last_state = 0;
    static uint8_t pb5_last_state = 0;
    
    uint8_t pb4_current_state = (PINB & (1<<4)) ? 1 : 0;
    uint8_t pb5_current_state = (PINB & (1<<5)) ? 1 : 0;
    
    if(!pb4_last_state && pb4_current_state) {
        
        sw3 = 1;
    }
    
    else if(!pb5_last_state && pb5_current_state){
        
        sw4 = 1;
    }
    
    pb4_last_state = pb4_current_state;
    pb5_last_state = pb5_current_state;
}


/****************************************************************************************/
/* Exposure & burn function                                                             */
/*                                                                                      */
/* PRESS SW3(focus/burn): 5 second delay, then ON. Press again = OFF                    */
/* PRESS SW4(expose)    : 5 second delay, then ON for set time, then OFF                */
/*                                                                                      */
/* Buzzer clicks every second when function is active                                   */
/****************************************************************************************/
int8_t timer_counter = -5;
bool exposing = false;
bool burning_focusing = false;
void expose(uint8_t exposure_time,uint8_t red, uint16_t green, uint16_t blue) {
       
    if(sw4){
        
        sw4 = 0;    // clear flag 
        timer_counter = -5;
        exposing = true;
        rgb_pwm_set(0,0,0);
        TCCR0B = (1<<CS02) | (1<<CS00);     // activate timer        
        
        }
        
    else if(sw3){        
        sw3 = 0;
        
        if(!burning_focusing){      // first press turn on
            burning_focusing = true;
            timer_counter = -5;
            rgb_pwm_set(0,0,0);
            TCCR0B = (1<<CS02) | (1<<CS00);
        }
        else {                      // second press turn off
            burning_focusing = false;
            rgb_pwm_set(0,0,0);
            lcd_init();
            TCCR0B = 0;
            timer_counter = -5;            
            
        }      
    }        
                
    if(exposing){
        
        if(one_second_flag){           
            one_second_flag = 0;
            timer_counter++;
                       
        }
        
        if(timer_counter == 0) {
            rgb_pwm_set(red,green,blue);       
        }
    
        if(timer_counter >= exposure_time){        
            timer_counter = -5;      // reset timer counter after exposure
            TCCR0B = 0;             // deactivate timer   
            rgb_pwm_set(0,0,0);
            lcd_init();
            exposing = false;
            
        }
    }
    
    else if(burning_focusing){
        
        if(one_second_flag){           
            one_second_flag = 0;
            timer_counter++;
                        
        }
        
        if(timer_counter == 0) {
            rgb_pwm_set(red,green,blue);
        }                
    }                                                                                                
}

/****************************************************************************************/
/* RGB PWM settings function                                                            */
/*                                                                                      */
/* Used by other functions to set desired RGB values                                    */
/* Delay added to keep MOSFETS from switching all at once, which caused hardware issues.*/
/****************************************************************************************/
void rgb_pwm_set(uint8_t red, uint16_t green, uint16_t blue){
        
    OCR2B = ~red;
    _delay_us(100);
    OCR1A = 1000 - green;
    _delay_us(100);
    OCR1B = 1000 - blue;
    _delay_us(100);    
}




