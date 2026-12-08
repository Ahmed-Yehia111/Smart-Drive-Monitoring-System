/*
 * PIC16F877A driver-monitoring alert controller
 * mikroC PRO for PIC; configure the project for PIC16F877A, 12 MHz HS.
 * UART: 9600 baud, 8N1, receive on RC7. Python sends one ASCII state digit.
 */

volatile unsigned int timer_ticks;

void interrupt() {
    if (TMR1IF_bit && TMR1IE_bit) {
        TMR1H = 0xF1;
        TMR1L = 0x7A;
        TMR1IF_bit = 0;
        timer_ticks++;
    }
}

/* 16x2 HD44780-compatible LCD, 4-bit mode. */
sbit LCD_RS at RD0_bit;
sbit LCD_EN at RD1_bit;
sbit LCD_D4 at RD2_bit;
sbit LCD_D5 at RD3_bit;
sbit LCD_D6 at RD4_bit;
sbit LCD_D7 at RD5_bit;

sbit LCD_RS_Direction at TRISD0_bit;
sbit LCD_EN_Direction at TRISD1_bit;
sbit LCD_D4_Direction at TRISD2_bit;
sbit LCD_D5_Direction at TRISD3_bit;
sbit LCD_D6_Direction at TRISD4_bit;
sbit LCD_D7_Direction at TRISD5_bit;

/* Active-high buzzer and indicator LED signals. */
sbit BUZZER at RC0_bit;
sbit LED1 at RB0_bit;
sbit LED2 at RB1_bit;
sbit LED3 at RB2_bit;
sbit LED4 at RB3_bit;
sbit BRAKE_LED1 at RB4_bit;
sbit BRAKE_LED2 at RB5_bit;

void SetAllOutputsOff() {
    BUZZER = 0;
    LED1 = 0;
    LED2 = 0;
    LED3 = 0;
    LED4 = 0;
    BRAKE_LED1 = 0;
    BRAKE_LED2 = 0;
}

unsigned char GetAlertLevel(unsigned int closed_ms) {
    if (closed_ms >= 15000U) {
        return 3;
    } else if (closed_ms >= 10000U) {
        return 2;
    } else if (closed_ms >= 5000U) {
        return 1;
    } else {
        return 0;
    }
}

void UpdateOutputs(unsigned char state, unsigned char alert_level,
                   unsigned int closed_ms, unsigned int cycle_ms) {
    unsigned char hazard_on;

    if (state == 1) {
        if (alert_level == 1) {
            BUZZER = ((closed_ms % 1000U) < 200U);
        } else {
            BUZZER = (alert_level >= 2);
        }

        hazard_on = (alert_level >= 2 && cycle_ms < 500U);
        LED1 = hazard_on;
        LED2 = hazard_on;
        LED3 = hazard_on;
        LED4 = hazard_on;
        BRAKE_LED1 = (alert_level >= 3);
        BRAKE_LED2 = (alert_level >= 3);
    } else if (state == 2) {
        BUZZER = 0;
        LED1 = 0;
        LED2 = 0;
        LED3 = 0;
        LED4 = 0;
        BRAKE_LED1 = (closed_ms >= 2000U);
        BRAKE_LED2 = (closed_ms >= 2000U);
    } else {
        SetAllOutputsOff();
    }
}

void ShowState(unsigned char state_value, unsigned char alert_level) {
    Lcd_Cmd(_LCD_CLEAR);

    if (state_value == 0) {
        Lcd_Out(1, 1, "OPEN EYES");
        Lcd_Out(2, 1, "SYSTEM NORMAL");
    } else if (state_value == 1) {
        Lcd_Out(1, 1, "EYES CLOSED");
        if (alert_level == 0) {
            Lcd_Out(2, 1, "WAITING");
        } else if (alert_level == 1) {
            Lcd_Out(2, 1, "BUZZER PULSING");
        } else if (alert_level == 2) {
            Lcd_Out(2, 1, "HAZARD BLINKING");
        } else {
            Lcd_Out(2, 1, "BRAKE LIGHTS ON");
        }
    } else if (state_value == 2) {
        Lcd_Out(1, 1, "NO DRIVER");
        if (alert_level == 0) {
            Lcd_Out(2, 1, "WAITING 2 SEC");
        } else {
            Lcd_Out(2, 1, "BRAKE LIGHTS ON");
        }
    } else {
        Lcd_Out(1, 1, "NO DRIVER");
        Lcd_Out(2, 1, "ALERTS OFF");
    }
}

void main() {
    unsigned char state;
    unsigned char previous_state;
    unsigned char incoming_char;
    unsigned char alert_level;
    unsigned char previous_alert_level;
    unsigned int closed_ms;
    unsigned int cycle_ms;
    unsigned int elapsed_ticks;

    ADCON1 = 0x06;       /* Configure analog-capable pins as digital I/O. */
    PORTA = 0;
    PORTB = 0;
    PORTC = 0;
    PORTD = 0;
    PORTE = 0;
    TRISA = 0xFF;         /* PORTA unused. */
    TRISB = 0xC0;         /* RB0-RB5 LEDs; RB6/RB7 remain inputs. */
    TRISC = 0xBE;         /* RC0 buzzer; RC1-RC5 inputs; RC6 TX, RC7 RX. */
    TRISD = 0xC0;         /* RD0-RD5 LCD; RD6/RD7 remain inputs. */
    TRISE = 0x07;         /* PORTE unused. */

    Lcd_Init();
    Lcd_Cmd(_LCD_CURSOR_OFF);
    UART1_Init(9600);
    Delay_ms(100);

    state = 3;
    previous_state = state;
    previous_alert_level = 0;
    closed_ms = 0;
    cycle_ms = 0;
    SetAllOutputsOff();
    ShowState(state, 0);

    timer_ticks = 0;
    T1CON = 0x30;          /* Timer1 off, internal clock, 1:8 prescaler. */
    TMR1H = 0xF1;          /* 3750 counts at 12 MHz produce a 10 ms period. */
    TMR1L = 0x7A;
    TMR1IF_bit = 0;
    TMR1IE_bit = 1;
    PEIE_bit = 1;
    T1CON = 0x31;          /* Start Timer1. */
    GIE_bit = 1;

    while (1) {
        GIE_bit = 0;
        elapsed_ticks = timer_ticks;
        timer_ticks = 0;
        GIE_bit = 1;

        while (elapsed_ticks > 0U) {
            if (state == 1) {
                if (closed_ms < 15000U) {
                    closed_ms += 10;
                    if (closed_ms > 15000U) {
                        closed_ms = 15000U;
                    }
                }
                if (GetAlertLevel(closed_ms) >= 2) {
                    cycle_ms += 10;
                    if (cycle_ms >= 1000U) {
                        cycle_ms = 0;
                    }
                } else {
                    cycle_ms = 0;
                }
            } else if (state == 2) {
                if (closed_ms < 2000U) {
                    closed_ms += 10;
                }
                cycle_ms = 0;
            } else {
                closed_ms = 0;
                cycle_ms = 0;
            }
            elapsed_ticks--;
        }

        while (UART1_Data_Ready()) {
            if (FERR_bit) {
                UART1_Read();
            } else {
                incoming_char = UART1_Read();
                if (incoming_char >= '0' && incoming_char <= '2') {
                    if (state != incoming_char - '0') {
                        state = incoming_char - '0';
                        closed_ms = 0;
                        cycle_ms = 0;
                    }
                }
            }
        }
        if (OERR_bit) {
            CREN_bit = 0;
            CREN_bit = 1;
        }

        if (state == 1) {
            alert_level = GetAlertLevel(closed_ms);
        } else if (state == 2 && closed_ms >= 2000U) {
            alert_level = 1;
        } else {
            alert_level = 0;
        }

        UpdateOutputs(state, alert_level, closed_ms, cycle_ms);

        if (state != previous_state || alert_level != previous_alert_level) {
            ShowState(state, alert_level);
            previous_state = state;
            previous_alert_level = alert_level;
        }
    }
}