/*
 * ECE 153B
 *
 * Name(s):
 * Section:
 * Project
 */

#include "stm32l476xx.h"
#include "SysClock.h"
#include "SysTimer.h"
#include "LED.h"
#include "DMA.h"
#include "UART.h"
#include "motor.h"
#include "SPI.h"
#include "I2C.h"
#include "accelerometer.h"
#include <stdio.h>
#include <string.h>

static char buffer[IO_SIZE];
static int lowThreshold = 62;
static int highThreshold = 72;

uint32_t delay_counter = 0; // Measuring 4 Second Delay
uint16_t delay_active = 0; // Is 4 Second Delay Active?

int consoleCtrl = 0; // When active, code waits 4 seconds before next command and holds
int hold = 0; // When active, code is in the process of performing a command, next command must wait
int gdOpen = 0;
int gdClose = 0;
double * xVal;
double * yVal;
double * zVal;
double temp;

void UART_onInput(char* inputs, uint32_t size) {
	//TODO
	  if((strncasecmp(inputs, "open", size) == 0) && (size == 4)) {
			if(!hold && !consoleCtrl){
			  printf("Opening Garage Door\r\n");
        setDire(0); // Is 0 clockwise or counterclockwise?
        gdOpen = 1;
        consoleCtrl = 1;
			} else {
				//enqueue command
			} 
    } else if((strncasecmp(inputs, "close", size) == 0) && (size == 5)) {
			if(!hold && !consoleCtrl){
			  printf("Closing Garage Door\r\n");
        setDire(1); // Is 1 clockwise?
        gdClose = 1;
        consoleCtrl = 1;
			} else {
				//enqueue command
			}
    }
}

int main(void) {
	// Switch System Clock = 80 MHz
	System_Clock_Init(); 
	Motor_Init();
	SysTick_Init();
	UART2_Init();
	LED_Init();	
	SPI1_GPIO_Init();
	SPI1_Init();
	initAcc();
	I2C_GPIO_Init();
	I2C_Initialization();
	
	sprintf(buffer, "Program Starts.\r\n");
	UART_print(buffer);
	
	// Go to Default State
	gdClose = 1;
	hold = 1;
	
	while(1) {
		//TODO
		readValues(xVal, yVal, zVal); // Read accelerometer
		// UART_onInput(input, size); // Reading Inputs from Console
		
		if(consoleCtrl && delay_counter == 4000){
			consoleCtrl = 0;
			delay_counter = 0;
		}
		
		// If open command is active and door is open, reset open control and hold
    if(gdOpen && (*zVal >= 0.95)){ // Decide whether - or +
        setDire(2);
        gdOpen = 0;
        hold = 0;
        printf("Door Opened.\r\n");
    }

    // If close command is active and door is closed, reset close control and hold
    if(gdClose && (*yVal >= 0.95)){ // Decide whether - or +
        setDire(2);
        gdClose = 0;
        hold = 0;
        printf("Door closed.\r\n");
    }

    // If temp exceeds high threshold, then open or enqueue open command
    if(temp >= highThreshold){
        if(hold || consoleCtrl){ // If other command/wait is active, enqueue command
            // Enqueue open command
        } else{ // Otherwise activate command
            printf("Temperature too high. Door opening.\r\n");
            setDire(0);
            gdOpen = 1;
            hold = 1;
        }
        
    } else if (temp <= lowThreshold){
        if(hold || consoleCtrl){
            // Enqueue close command
        } else{
            printf("Temperature too low. Door Closing.\r\n");
            setDire(1);
            gdClose = 1;
            hold = 1;
        }
    }
	}
}
