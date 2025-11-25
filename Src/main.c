/*
 * @author         : Emre Karaca
 * Pinout:
 * - PA1: Buzzer (Output)
 * - PA5: HC-SR04 Trig (Output)
 * - PA6: HC-SR04 Echo (Timer Input, TIM3_CH1)
 *
 * - PB0: LCD RS (Output)
 * - PB1: LCD E (Output)
 * - PB2: LCD D4 (Output)
 * - PB3: LCD D5 (Output)
 * - PB4: LCD D6 (Output)
 * - PB5: LCD D7 (Output)
 */
#include <stdio.h>
#include <stdint.h>
#include "stm32f4xx.h"

#define LCD_RS_PIN (1U << 0)  // PB0
#define LCD_E_PIN  (1U << 1)  // PB1
#define LCD_D4_PIN (1U << 2)  // PB2
#define LCD_D5_PIN (1U << 3)  // PB3
#define LCD_D6_PIN (1U << 4)  // PB4
#define LCD_D7_PIN (1U << 5)  // PB5
#define LCD_DATA_MASK (LCD_D4_PIN | LCD_D5_PIN | LCD_D6_PIN | LCD_D7_PIN)

// Error codes for HC-SR04 sensor
#define HCSR04_TIMEOUT_RISING  999
#define HCSR04_TIMEOUT_FALLING 998

void SystemClock_Config_16MHz(void); // Clock config prototype
void GPIO_Init(void);
void TIM3_Init(void);
void delay_us(volatile uint32_t us);
void delay_ms(volatile uint32_t ms);

void LCD_Init(void);
void LCD_SendCommand(uint8_t cmd);
void LCD_SendData(uint8_t data);
void LCD_SendString(const char* str);
void LCD_SetCursor(uint8_t row, uint8_t col);
void LCD_Clear(void);

uint32_t HCSR04_Read(void);
void Buzzer_Beep(uint32_t ms);


int main(void) {
	// Force system clock to 16MHz HSI
	SystemClock_Config_16MHz();

	GPIO_Init();  // Configure all GPIO pins
	TIM3_Init();  // Configure Timer 3 for Input Capture
	LCD_Init();   // Initialize the LCD

	LCD_SendString("Parking Sensor");
	delay_ms(1500);
	LCD_Clear();
	LCD_SendString("Dist: ");

	uint32_t distance = 0;
	char dist_buffer[16]; // String buffer for sprintf

	while (1) {
		// Get distance
		distance = HCSR04_Read();

		// Format the distance into a string
		sprintf(dist_buffer, "%-3lu cm", distance);

		LCD_SetCursor(0, 7); // Set cursor to (row 0, col 7)
		LCD_SendString(dist_buffer);

		if (distance < 5 && distance != HCSR04_TIMEOUT_RISING && distance != HCSR04_TIMEOUT_FALLING) {
			GPIOA->BSRR = GPIO_BSRR_BS1; // Turn buzzer ON
			delay_ms(100); // Delay to not overload the loop
		}
		else if (distance <= 50 && distance != HCSR04_TIMEOUT_RISING && distance != HCSR04_TIMEOUT_FALLING) {
			GPIOA->BSRR = (GPIO_BSRR_BS1 << 16U); // Ensure buzzer is OFF before beep
			delay_ms(distance * 5);
			Buzzer_Beep(100);
		}
		else {
			GPIOA->BSRR = (GPIO_BSRR_BS1 << 16U); // Turn buzzer OFF
			delay_ms(100);
		}
	}
}


void SystemClock_Config_16MHz(void) {
	// Enable HSI (16MHz)
	RCC->CR |= RCC_CR_HSION;

	// Wait for HSI to be ready
	while (!(RCC->CR & RCC_CR_HSIRDY)) {
		// Wait
	}

	// Set HSI as system clock source FIRST
	// Clear SW[1:0] bits to 00
	RCC->CFGR &= ~(RCC_CFGR_SW);
	// Wait for HSI to be used as clock
	while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI) {
		// Wait
	}

	// NOW that the clock is slow (16MHz), set Flash Latency to 0
    FLASH->ACR &= ~(FLASH_ACR_LATENCY); // Clear all latency bits
    FLASH->ACR |= FLASH_ACR_LATENCY_0WS; // Set to 0 Wait States

	// Turn off the PLL, as we are not using it
	RCC->CR &= ~(RCC_CR_PLLON);
}


void GPIO_Init(void) {
	// Enable Clocks for GPIOA and GPIOB
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;

	// Configure GPIOA Pins

	// PA1 (Buzzer): General Purpose Output
	GPIOA->MODER &= ~(GPIO_MODER_MODER1); // Clear bits [3:2]
	GPIOA->MODER |= GPIO_MODER_MODER1_0;  // Set to 01 (Output)

	// PA5 (Trig): General Purpose Output
	GPIOA->MODER &= ~(GPIO_MODER_MODER5); // Clear bits [11:10]
	GPIOA->MODER |= GPIO_MODER_MODER5_0;  // Set to 01 (Output)

	// PA6 (Echo): Alternate Function
	GPIOA->MODER &= ~(GPIO_MODER_MODER6); // Clear bits [13:12]
	GPIOA->MODER |= GPIO_MODER_MODER6_1;  // Set to 10 (Alternate Function)

	// Set PA6 to Alternate Function 2 (AF2), which is TIM3_CH1
	GPIOA->AFR[0] &= ~(GPIO_AFRL_AFSEL6); // Clear bits [27:24] for AFRL6
	GPIOA->AFR[0] |= (2 << GPIO_AFRL_AFSEL6_Pos); // Set to 0010 (AF2)

	// Configure GPIOB Pins (All Outputs)
	// Set PB0, PB1, PB2, PB3, PB4, PB5 to General Purpose Output (01)
	uint32_t moder_mask = GPIO_MODER_MODER0 | GPIO_MODER_MODER1 | GPIO_MODER_MODER2 |
						  GPIO_MODER_MODER3 | GPIO_MODER_MODER4 | GPIO_MODER_MODER5;
	uint32_t moder_conf = GPIO_MODER_MODER0_0 | GPIO_MODER_MODER1_0 | GPIO_MODER_MODER2_0 |
						  GPIO_MODER_MODER3_0 | GPIO_MODER_MODER4_0 | GPIO_MODER_MODER5_0;
	GPIOB->MODER = (GPIOB->MODER & ~moder_mask) | moder_conf;
}


void TIM3_Init(void) {
	// Enable TIM3 Clock
	RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

	// Set Prescaler
	// System clock is 16MHz. APB1 clock is also 16MHz.
	// We want the timer to tick every 1 microsecond (1 MHz).
	// Prescaler = (16,000,000 / 1,000,000) - 1 = 15
	TIM3->PSC = 15;

	// Configure Channel 1 for Input Capture
	TIM3->CCMR1 &= ~(TIM_CCMR1_CC1S);      // Clear bits
	TIM3->CCMR1 |= TIM_CCMR1_CC1S_0;      // Set to 01

	// Set Input Filter (Optional, but good for noise)
	TIM3->CCMR1 |= (3 << TIM_CCMR1_IC1F_Pos);

	// 5. Select Polarity: Capture on Rising Edge
	TIM3->CCER &= ~(TIM_CCER_CC1P);

	// 6. Enable Capture on Channel 1
	TIM3->CCER |= TIM_CCER_CC1E;
}


uint32_t HCSR04_Read(void) {
	uint32_t t1 = 0, t2 = 0, pulse_width = 0;
	volatile uint32_t timeout = 0;

	// Send 10us TRIG pulse to PA5
	GPIOA->BSRR = GPIO_BSRR_BR5; // Set PA5 LOW
	delay_us(2);
	GPIOA->BSRR = GPIO_BSRR_BS5; // Set PA5 HIGH
	delay_us(10);
	GPIOA->BSRR = GPIO_BSRR_BR5; // Set PA5 LOW

	// Enable TIM3 and clear counter
	TIM3->CR1 |= TIM_CR1_CEN;
	TIM3->CNT = 0;
	TIM3->SR &= ~TIM_SR_CC1IF; // Clear capture flag

	// Increased timeout value to500,000, ~156ms
	const uint32_t timeout_val = 500000;

	// Wait for Rising Edge
	timeout = 0;
	while (!(TIM3->SR & TIM_SR_CC1IF)) {
		timeout++;
		if (timeout > timeout_val) {
			TIM3->CR1 &= ~TIM_CR1_CEN;
			return HCSR04_TIMEOUT_RISING; // Error: Timeout on rising edge
		}
	}
	t1 = TIM3->CCR1; // Read capture value
	TIM3->SR &= ~TIM_SR_CC1IF; // Clear flag

	// Reconfigure for Falling Edge
	TIM3->CCER |= TIM_CCER_CC1P;

	// Wait for Falling Edge
	timeout = 0;
	while (!(TIM3->SR & TIM_SR_CC1IF)) {
		timeout++;
		if (timeout > timeout_val) {
			TIM3->CR1 &= ~TIM_CR1_CEN; // Stop timer
			return HCSR04_TIMEOUT_FALLING; // Error: Timeout on falling edge
		}
	}
	t2 = TIM3->CCR1; // Read capture value
	TIM3->SR &= ~TIM_SR_CC1IF; // Clear flag

	// Stop timer and reconfigure for Rising Edge
	TIM3->CR1 &= ~TIM_CR1_CEN;
	TIM3->CCER &= ~(TIM_CCER_CC1P);

	// Calculate pulse width
	if (t2 > t1) {
		pulse_width = t2 - t1;
	} else {
		// Handle timer overflow (max 65535 us)
		pulse_width = (0xFFFF - t1) + t2;
	}

	// Calculate distance
	// Sound speed = 343 m/s = 0.0343 cm/us
	// Distance = (pulse_width * 0.0343) / 2  (divide by 2 for round trip)
	// Distance = pulse_width / 58.3
	return pulse_width / 58;
}


void LCD_Send4bit(uint8_t nibble) {
	// Clear previous data bits (PB2-PB5)
	GPIOB->BSRR = (LCD_DATA_MASK << 16U); // Reset bits

	// We shift the 4-bit nibble (0-15) left by 2 to match pins PB2-PB5
	GPIOB->BSRR = (nibble & 0x0F) << 2;

	// Pulse the Enable (E) pin (PB1)
	GPIOB->BSRR = LCD_E_PIN;          // E = 1
	delay_us(1);                      // t_pulse_width
	GPIOB->BSRR = (LCD_E_PIN << 16U); // E = 0
	delay_us(1);
}


void LCD_Send(uint8_t value, int is_data) {
	// Set RS pin (PB0)
	if (is_data) {
		GPIOB->BSRR = LCD_RS_PIN;          // RS = 1
	} else {
		GPIOB->BSRR = (LCD_RS_PIN << 16U); // RS = 0
	}

	// Send High Nibble (bits 7-4)
	LCD_Send4bit(value >> 4);

	// Send Low Nibble (bits 3-0)
	LCD_Send4bit(value & 0x0F);

	delay_us(50); // Wait for command to execute
}


void LCD_SendCommand(uint8_t cmd) {
	LCD_Send(cmd, 0);
}


void LCD_SendData(uint8_t data) {
	LCD_Send(data, 1);
}


void LCD_Init(void) {
	delay_ms(50);

	// Send 0x03
	LCD_Send4bit(0x03);
	delay_ms(5); // Wait > 4.1ms

	// Send 0x03
	LCD_Send4bit(0x03);
	delay_us(100); // Wait > 100us

	// Send 0x03
	LCD_Send4bit(0x03);
	delay_us(100);

	// Set 4-bit mode
	LCD_Send4bit(0x02);
	delay_us(100);

	// Standard 4-bit Mode Commands
	LCD_SendCommand(0x28); // Function Set: 4-bit, 2-line, 5x8 font
	LCD_SendCommand(0x0C); // Display ON, Cursor OFF, Blink OFF
	LCD_SendCommand(0x01); // Clear Display
	delay_ms(2);           // Clear is a slow command
	LCD_SendCommand(0x06); // Entry Mode Set: Increment cursor, no shift
}


void LCD_SendString(const char* str) {
	while (*str) {
		LCD_SendData(*str++);
	}
}


void LCD_Clear(void) {
	LCD_SendCommand(0x01);
	delay_ms(2);
}


void LCD_SetCursor(uint8_t row, uint8_t col) {
	uint8_t cmd = (row == 0) ? (0x80 + col) : (0xC0 + col);
	LCD_SendCommand(cmd);
}


void Buzzer_Beep(uint32_t ms) {
	// Set PA1 HIGH
	GPIOA->BSRR = GPIO_BSRR_BS1;
	delay_ms(ms);
	// Set PA1 LOW
	GPIOA->BSRR = (GPIO_BSRR_BS1 << 16U);
}


void delay_us(volatile uint32_t us) {
	// (16 / 5) = ~3.2. We use 3 as a safe multiplier.
	for (volatile uint32_t i = 0; i < (us * 3); i++) {
		__NOP(); // No-operation to prevent loop from being optimized out
	}
}


void delay_ms(volatile uint32_t ms) {
	for (volatile uint32_t i = 0; i < ms; i++) {
		delay_us(1000);
	}
}
