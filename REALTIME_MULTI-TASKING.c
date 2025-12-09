#pragma config FOSC = EXTRC_CLKOUT
#pragma config WDTE = OFF
#pragma config PWRTE = ON
#pragma config MCLRE = ON
#pragma config CP = OFF
#pragma config CPD = OFF
#pragma config BOREN = OFF
#pragma config IESO = ON
#pragma config FCMEN = ON
#pragma config LVP = OFF

#pragma config BOR4V = BOR40V
#pragma config WRT = OFF

#include <xc.h>
#include <stdint.h>
#define _XTAL_FREQ 4000000

volatile unsigned int count = 0;
volatile unsigned long count_1_ms = 0;
volatile unsigned int min=0;
int A, B;
int button_count = 0;
int enter=0;
volatile int select = 0; // New variable for multiplexing control

unsigned int led_1=1200;
unsigned int led_2=2100;
unsigned int led_3=3500;

const unsigned int seg[12] = {
    0x3F,0x06,0x5B,0x4F,0x66,0x6D,
    0x7D,0x07,0x7F,0x6F,0x00,0x40
};


// Function to set segment data (no delay needed here anymore)
void SET_SEGMENT(int a, int b)
{
    A = a;
    B = b;
}


void SET()
{
    int active = 1;
    while(active)
    {

        if(RA1 == 1)
        {
            __delay_ms(5);
            while(RA1 == 1);
            count++;
        }

        if(RA2 == 1)
        {
            __delay_ms(5);
            while(RA2 == 1);
            count--;
        }

        if(RA0 == 1)
        {
            __delay_ms(5);
            while(RA0 == 1);
            min=0;
            enter=1;
            active = 0;
        }


        if(count > 99) count = 99;
        if(count < 0)  count = 0;


        A = count / 10;
        B = count % 10;
        __delay_ms(2);
    }
}


void __interrupt() isr(void)
{
    if(TMR1IF)
    {

        TMR1=65411;


        if(select == 0)
        {
            RC1 = 1; // Turn OFF Digit 2
            RC0 = 0; // Turn ON Digit 1
            PORTB = seg[A];
            select = 1;
        }
        else
        {
            RC0 = 1; // Turn OFF Digit 1
            RC1 = 0; // Turn ON Digit 2
            PORTB = seg[B];
            select = 0;
        }


        count_1_ms++;


        if(count_1_ms == led_1)
        {
            RD0 = !RD0;
            led_1=led_1+1200;
            if(led_1 >= 58800)
            {
                led_1=1200;
            }
        }
     if(count_1_ms == led_2)
        {
            RD1 = !RD1;
            led_2=led_2+2100;
            if(led_2 >= 58800)
            {
                led_2=2100;
            }
        }
        if(count_1_ms == led_3)
        {
            RD3 = !RD3;
            led_3=led_3+3500;
            if(led_3 >= 59500)
            {
                led_3=3500;
            }
        }

        if(enter)
        {
            RD2=1;RD4=1;
            if(count_1_ms >= 60000)
            {
                count_1_ms=0;
                min++;
            }
        }

        if(count_1_ms >= 60000)
            {
                count_1_ms=0;
            }

          if(count <= min)
          {
              enter=0;
              RD2=RD4=0;
          }

        TMR1IF = 0;
    }
}


void main()
{
    PORTA = PORTB = PORTC = PORTD = PORTE = 0x00;
    TRISA = 0x07;  // RA0, RA1, RA2 inputs
    TRISB = TRISC = TRISD = TRISE = 0x00;

    ANSEL = 0x00;
    ANSELH = 0x00;


    TMR1 = 65411;
    T1CON = 0X31;          // Prescale 1:4, internal clock, Timer1 ON
    PIE1 = 0x01;           // enable TMR1 interrupt
    INTCON = 0xC0;       // GIE + PEIE


    A = count / 10;
    B = count % 10;
    RD2=RD4=0;


    SET_SEGMENT(A, B);

    while(1)
    {



        if(RA0 == 1)
        {
            __delay_ms(5); // Add debounce delay for robustness
            while(RA0 == 1);  // debounce

            button_count++;

            switch(button_count)
            {
                case 1:

                    SET();
                    button_count =0;
                    break;
            }
        }
    }
}
