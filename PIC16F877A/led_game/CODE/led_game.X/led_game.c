
#include <xc.h>
#include <stdlib.h>

#define _XTAL_FREQ 20000000

// CONFIGURATION BITS
#pragma config FOSC = HS
#pragma config WDTE = OFF
#pragma config PWRTE = ON
#pragma config BOREN = ON
#pragma config LVP = OFF
#pragma config CPD = OFF
#pragma config WRT = OFF
#pragma config CP = OFF

// LCD CONNECTIONS
#define EN RD2
#define RS RD3

// LED CONNECTIONS
#define BLUE   RC0
#define GREEN  RC1
#define RED    RC2
#define YELLOW RC3

// BUZZER
#define BUZZER RC4

// START BUTTON
#define START RB4

// MEDIUM SPEED
#define LED_ON_TIME 450
#define LED_GAP_TIME 300

// LCD PULSE
void lcd_pulse()
{
    EN = 1;
    __delay_ms(2);
    EN = 0;
    __delay_ms(2);
}

// LCD COMMAND
void lcd_command(unsigned char cmd)
{
    RS = 0;

    PORTD = (PORTD & 0x0F) | (cmd & 0xF0);
    lcd_pulse();

    PORTD = (PORTD & 0x0F) | ((cmd << 4) & 0xF0);
    lcd_pulse();
}

// LCD DATA
void lcd_data(unsigned char data)
{
    RS = 1;

    PORTD = (PORTD & 0x0F) | (data & 0xF0);
    lcd_pulse();

    PORTD = (PORTD & 0x0F) | ((data << 4) & 0xF0);
    lcd_pulse();
}

// LCD STRING
void lcd_string(const char *str)
{
    while(*str)
    {
        lcd_data(*str++);
    }
}

// LCD INITIALIZATION
void lcd_init()
{
    __delay_ms(20);

    RS = 0;
    EN = 0;

    PORTD = (PORTD & 0x0F) | 0x30;
    lcd_pulse();
    __delay_ms(5);

    PORTD = (PORTD & 0x0F) | 0x30;
    lcd_pulse();
    __delay_ms(1);

    PORTD = (PORTD & 0x0F) | 0x30;
    lcd_pulse();

    PORTD = (PORTD & 0x0F) | 0x20;
    lcd_pulse();

    lcd_command(0x28);
    lcd_command(0x0C);
    lcd_command(0x06);
    lcd_command(0x01);

    __delay_ms(2);
}

// TURN OFF LEDS
void led_off()
{
    PORTC &= 0xF0;
}

// DISPLAY LED AND BUZZER
void show_led(unsigned char n)
{
    led_off();

    if(n == 0)
        BLUE = 1;

    else if(n == 1)
        GREEN = 1;

    else if(n == 2)
        RED = 1;

    else if(n == 3)
        YELLOW = 1;

    // Active buzzer ON
    BUZZER = 1;

    __delay_ms(LED_ON_TIME);

    // Buzzer and LED OFF
    BUZZER = 0;
    led_off();

    __delay_ms(LED_GAP_TIME);
}

// GET BUTTON INPUT
unsigned char get_button()
{
    while(RB0 && RB1 && RB2 && RB3);

    __delay_ms(30);

    if(RB0 == 0)
    {
        while(RB0 == 0);
        return 0;
    }

    if(RB1 == 0)
    {
        while(RB1 == 0);
        return 1;
    }

    if(RB2 == 0)
    {
        while(RB2 == 0);
        return 2;
    }

    if(RB3 == 0)
    {
        while(RB3 == 0);
        return 3;
    }

    return 255;
}

// WIN SOUND
void win_sound()
{
    unsigned char i;

    for(i = 0; i < 3; i++)
    {
        BUZZER = 1;
        __delay_ms(200);

        BUZZER = 0;
        __delay_ms(200);
    }
}

// LOSE SOUND
void lose_sound()
{
    BUZZER = 1;
    __delay_ms(800);

    BUZZER = 0;
}

// MAIN PROGRAM
void main()
{
    unsigned char sequence[4];
    unsigned char i;
    unsigned char input;
    unsigned char correct;

    volatile unsigned int seed = 0;

    ADCON1 = 0x06;

    TRISB = 0x1F;
    TRISC = 0x00;
    TRISD = 0x00;

    PORTB = 0xFF;
    PORTC = 0x00;
    PORTD = 0x00;

    OPTION_REG = 0x88;
    TMR0 = 0;

    lcd_init();

    while(1)
    {
        led_off();
        BUZZER = 0;

        lcd_command(0x01);
        lcd_string("MEMORY GAME");

        lcd_command(0xC0);
        lcd_string("Press START");

        // WAIT FOR START
        seed = 0;

        while(START == 1)
        {
            seed++;
        }

        __delay_ms(30);

        while(START == 0);

        srand((unsigned int)(seed + TMR0));

        // GENERATE RANDOM SEQUENCE
        for(i = 0; i < 4; i++)
        {
            sequence[i] = rand() % 4;
        }

        __delay_ms(500);

        // COMPUTER TURN
        lcd_command(0x01);
        lcd_string("Watch the LEDs");

        __delay_ms(700);

        for(i = 0; i < 4; i++)
        {
            show_led(sequence[i]);
        }

        // PLAYER TURN
        lcd_command(0x01);
        lcd_string("Your Turn!");

        correct = 1;

        for(i = 0; i < 4; i++)
        {
            input = get_button();

            // BLINK PRESSED LED
            if(input != 255)
            {
                show_led(input);
            }

            // CHECK ANSWER
            if(input == 255 || input != sequence[i])
            {
                correct = 0;
                break;
            }
        }

        led_off();
        BUZZER = 0;

        // DISPLAY RESULT
        lcd_command(0x01);

        if(correct == 1)
        {
            lcd_string("YOU WIN!");

            lcd_command(0xC0);
            lcd_string("Well Done!");

            win_sound();
        }
        else
        {
            lcd_string("YOU LOST!");

            lcd_command(0xC0);
            lcd_string("Try Again!");

            lose_sound();
        }

        __delay_ms(2000);
    }
}

