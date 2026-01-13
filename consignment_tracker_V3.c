#ifndef DS18B20_H
#define DS18B20_H
#include "stm32f407xx.h" 

#include <stdint.h>

//const char* broker = "test.mosquitto.org";
//const int port = 1883;

//const char* clientID = "client123";
//const char* topic = "test/topic";
//const char* message = "hello";

volatile unsigned char Gpsdata;
unsigned int finish = 0;
unsigned int pos_cnt = 0;
unsigned int lat_cnt = 0;
unsigned int log_cnt = 0;
unsigned int flg = 0;
unsigned int com_cnt = 0;
unsigned char lat[20] = "28.233";
unsigned char lg[20]  = "77.133";
unsigned char dir, dir1;
char time[16], date[16] = "04052025";
uint8_t time_cnt = 0, date_cnt = 0;

// === CONFIGURATION ===
#define DS18B20_PORT GPIOA
#define DS18B20_PIN  7 // PA7

void DS18B20_Init(void);
uint8_t DS18B20_Reset(void);
void DS18B20_WriteBit(uint8_t bit);
uint8_t DS18B20_ReadBit(void);
void DS18B20_WriteByte(uint8_t byte);
uint8_t DS18B20_ReadByte(void);

float DS18B20_ReadTemperature(void);
void DS18B20_SetTH_TL_Config(uint8_t th, uint8_t tl, uint8_t config);

#endif

char first_char = 0;
char c = '0';
int  valid_flag = 0;
char buff_data[250]= {0x00,};
char u4_data_BUFF[250] = {0x00,};
int rx_counter = 0;
int start_receive = 0;
int uart_4_data_received = 0;
int flag_1s,flag_15s = 0;
int counter_15s = 0;
char data_buff[100] = {0x00,};


//float lat = 20.0760;
float long_ = 74.8777;
float temp = 0.0;
int32_t weight_raw = 0;
char dt[30] = {'0','4','0','5','2','0','2','5','1','0','0','5','2','0'};
int temp_threshold_flag = 0;

float lc_read,lc_cal,lc_ratio,weight = 0.0;
float cal_weight = 0.7;
int weight_threshold_flag = 0;

void HX711_GPIO_Init(void);
uint8_t HX711_is_ready(void);
void HX711_set_clock(uint8_t state);
int32_t HX711_read(void);
void delay_us(uint32_t us);

void USART2_Init(void);
void USART2_Write(char ch);

void UART4_Init(void);
void UART4_write(int ch);
char UART4_read_string(void);
void UART4_SendString(char str[]);

void gps_string_parser(char temp);

void timer_init(void);
//void UART2_PrintInt(int32_t num);

// Pin Definitions for HX711
#define HX711_PORT GPIOB
#define HX711_DT_PIN  6  // PB6
#define HX711_SCK_PIN 7  // PB7

// UART2 Configuration Pins
#define UART2_TX_PIN 2  // PA2
#define UART2_RX_PIN 3  // PA3

void DS18B20_SetOutput(void) 
{
    DS18B20_PORT->MODER &= ~(3 << (DS18B20_PIN * 2));   // Clear mode bits
    DS18B20_PORT->MODER |=  (1 << (DS18B20_PIN * 2));   // Set to output (01)
}

void DS18B20_SetInput(void) 
{
    DS18B20_PORT->MODER &= ~(3 << (DS18B20_PIN * 2));   // Input mode (00)
}

void DS18B20_WritePin(uint8_t state) {
    if (state)
        DS18B20_PORT->BSRR = (1 << DS18B20_PIN);  // Set
    else
        DS18B20_PORT->BSRR = (1 << (DS18B20_PIN + 16)); // Reset
}

uint8_t DS18B20_ReadPin(void) {
    return (DS18B20_PORT->IDR >> DS18B20_PIN) & 0x01;
}

// === Delay Function (very rough NOPs) ===
//void delay_us(uint32_t us) {
//    for (volatile uint32_t i = 0; i < us * 20; i++) {
//        __asm("NOP");
//    }
//}

// === 1-Wire Reset + Presence Detection ===
uint8_t DS18B20_Reset(void) 
{
    uint8_t presence;

    DS18B20_SetOutput();
    DS18B20_WritePin(0);
    delay_us(480);

    DS18B20_SetInput();
    delay_us(70);

    presence = DS18B20_ReadPin();
    delay_us(410);

    return (presence == 0); // 0 = sensor present
}

// === 1-Wire Write ===
void DS18B20_WriteBit(uint8_t bit) {
    DS18B20_SetOutput();
    DS18B20_WritePin(0);
    if (bit) {
        delay_us(5);
        DS18B20_SetInput();
        delay_us(60);
    } else {
        delay_us(60);
        DS18B20_SetInput();
    }
}

uint8_t DS18B20_ReadBit(void) {
    uint8_t bit;

    DS18B20_SetOutput();
    DS18B20_WritePin(0);
    delay_us(3);
    DS18B20_SetInput();
    delay_us(10);
    bit = DS18B20_ReadPin();
    delay_us(50);

    return bit;
}

void DS18B20_WriteByte(uint8_t byte) {
    for (int i = 0; i < 8; i++) {
        DS18B20_WriteBit(byte & 0x01);
        byte >>= 1;
    }
}

uint8_t DS18B20_ReadByte(void) {
    uint8_t value = 0;
    for (int i = 0; i < 8; i++) {
        value >>= 1;
        if (DS18B20_ReadBit()) {
            value |= 0x80;
        }
    }
    return value;
}

float DS18B20_ReadTemperature(void) {
    uint8_t lsb, msb;
    int16_t raw_temp;

    DS18B20_Reset();
    DS18B20_WriteByte(0xCC); // Skip ROM
    DS18B20_WriteByte(0x44); // Convert T
    delay_us(750000); // Wait max conversion (12-bit)

    DS18B20_Reset();
    DS18B20_WriteByte(0xCC);
    DS18B20_WriteByte(0xBE); // Read Scratchpad

    lsb = DS18B20_ReadByte();
    msb = DS18B20_ReadByte();
    raw_temp = (msb << 8) | lsb;

    return raw_temp / 16.0;
}

void DS18B20_SetTH_TL_Config(uint8_t th, uint8_t tl, uint8_t config) {
    DS18B20_Reset();
    DS18B20_WriteByte(0xCC);  // Skip ROM
    DS18B20_WriteByte(0x4E);  // Write Scratchpad
    DS18B20_WriteByte(th);
    DS18B20_WriteByte(tl);
    DS18B20_WriteByte(config);
    delay_us(10);

    DS18B20_Reset();
    DS18B20_WriteByte(0xCC);
    DS18B20_WriteByte(0x48);  // Copy Scratchpad to EEPROM
    delay_us(10000);          // Wait 10 ms
}

void HX711_GPIO_Init(void) {
    // Enable GPIOB clock
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN;

    // Configure PB7 (SCK) as output
    HX711_PORT->MODER &= ~((uint32_t)3 << (HX711_SCK_PIN * 2));   // Clear mode
    HX711_PORT->MODER |= ((uint32_t)1 << (HX711_SCK_PIN * 2));     // Set to output
    HX711_PORT->OTYPER &= ~((uint32_t)1 << HX711_SCK_PIN);         // Push-pull
    HX711_PORT->OSPEEDR |= (3 << (HX711_SCK_PIN * 2));   // High speed

    // Configure PB6 (DT) as input
    HX711_PORT->MODER &= ~((uint32_t)3 << (HX711_DT_PIN * 2));     // Set as input
}

// 2. HX711 Readiness Check
uint8_t HX711_is_ready(void) {
    return !(HX711_PORT->IDR & (1 << HX711_DT_PIN));  // Return true if DT is LOW (data ready)
}

// 3. Set Clock Pin (SCK)
void HX711_set_clock(uint8_t state) {
    if (state)
        HX711_PORT->BSRR = (1 << HX711_SCK_PIN); // Set SCK pin high
    else
        HX711_PORT->BSRR = (1 << (HX711_SCK_PIN + 16)); // Set SCK pin low
}

// 4. Read Data from HX711
int32_t HX711_read(void) 
{
    // Wait for HX711 data to be ready
    while (!HX711_is_ready()); 

    int32_t value = 0;

    // Read 24 bits of data
    for (int i = 0; i < 24; i++) {
        value = value << 1;  // Shift the current value to make room for the next bit

        HX711_set_clock(1);  // Set SCK high
        delay_us(1);         // Small delay for timing

        if (HX711_PORT->IDR & (1 << HX711_DT_PIN)) {
            value++;  // If DT is high, set the bit to 1
        }

        HX711_set_clock(0);  // Set SCK low
        delay_us(1);         // Small delay for timing
    }

    // Pulse the clock once more to set the gain (optional: usually channel A, gain 128)
    HX711_set_clock(1);
    delay_us(1);
    HX711_set_clock(0);
    delay_us(1);

    // If the result is negative (most significant bit is 1), sign-extend to 32 bits
    if (value & 0x800000) {
        value |= 0xFF000000;  // Sign-extend the 24-bit value to 32-bit
    }

    return value;  // Return the 24-bit (signed) result as 32-bit
}

// 5. Delay function for microseconds
void delay_us(uint32_t us)
{
    SysTick->LOAD = 16 * us - 1; // 16MHz clock
    SysTick->VAL = 0;
    SysTick->CTRL = 5;
    while (!(SysTick->CTRL & 0x10000));
    SysTick->CTRL = 0;
}

// 6. UART2 Initialization
//void UART2_Init(void) {
//    // Enable UART2 and GPIOA clock
//    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
//    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;

//    // Configure PA2 (TX) and PA3 (RX) for UART2
//    GPIOA->MODER &= ~((uint32_t)3 << (UART2_TX_PIN * 2));  // Clear mode for PA2
//    GPIOA->MODER |= (2 << (UART2_TX_PIN * 2));   // Set PA2 to alternate function
//    GPIOA->MODER &= ~((uint32_t)3 << (UART2_RX_PIN * 2));  // Clear mode for PA3
//    GPIOA->MODER |= (2 << (UART2_RX_PIN * 2));   // Set PA3 to alternate function

//    // Set alternate function for PA2 (TX) and PA3 (RX)
//    GPIOA->AFR[0] |= (7 << (UART2_TX_PIN * 4));  // AF7 for USART2 TX
//    GPIOA->AFR[0] |= (7 << (UART2_RX_PIN * 4));  // AF7 for USART2 RX

//    // Configure USART2
//    USART2->BRR = 0x0683;  // Baud rate = 9600
//    USART2->CR1 |= USART_CR1_TE | USART_CR1_RE;  // Enable transmitter and receiver
//    USART2->CR1 |= USART_CR1_UE;  // Enable USART2
//}

// 7. UART2 Write

void USART2_Init(void)
{
    // 1. Enable clocks for USART2 and GPIOA
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;    // Enable USART2 clock
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;     // Enable GPIOA clock

    // 2. Configure PA2 (TX) as Alternate Function
    GPIOA->MODER &= ~GPIO_MODER_MODER2;      // Clear PA2 mode bits
    GPIOA->MODER |= GPIO_MODER_MODER2_1;     // Set PA2 to Alternate Function mode
    GPIOA->OTYPER &= ~GPIO_OTYPER_OT2;       // Set PA2 to push-pull
    GPIOA->PUPDR &= ~GPIO_PUPDR_PUPDR2;      // No pull-up/pull-down
    GPIOA->AFR[0] &= ~(0xF << (2 * 4));      // Clear AFR[0] bits for PA2
    GPIOA->AFR[0] |= (7 << (2 * 4));         // Set PA2 to AF7 (USART2 TX)

    // 3. Configure PA3 (RX) as Alternate Function
    GPIOA->MODER &= ~GPIO_MODER_MODER3;      // Clear PA3 mode bits
    GPIOA->MODER |= GPIO_MODER_MODER3_1;     // Set PA3 to Alternate Function mode
    GPIOA->OTYPER &= ~GPIO_OTYPER_OT3;       // Set PA3 to push-pull
    GPIOA->PUPDR &= ~GPIO_PUPDR_PUPDR3;      // No pull-up/pull-down
    GPIOA->AFR[0] &= ~(0xF << (3 * 4));      // Clear AFR[0] bits for PA3
    GPIOA->AFR[0] |= (7 << (3 * 4));         // Set PA3 to AF7 (USART2 RX)

    // 4. Configure USART2
    USART2->BRR = 0x0683;                    // Set baud rate to 9600 (16 MHz clock)
    USART2->CR1 = USART_CR1_TE | USART_CR1_RE; // Enable transmitter and receiver
    USART2->CR1 |= USART_CR1_UE;             // Enable USART2
}

void USART2_write(int ch)
{
	while(!(USART2->SR & 0x0080)){}
	  USART2->DR = (ch & 0xFF);
}

void USART2_SendChar(char c) 
{
    while (!(USART2->SR & (1 << 7))); // Wait for TXE
    USART2->DR = (c & 0xFF);
}

void USART2_SendString(char *str)
{
    while (*str) 
		{
        USART2_SendChar(*str++);
    }
}

void UART2_PrintInt(int32_t num) {
    char buffer[12];  // Enough for 32-bit int including sign
    int i = 0;

    if (num == 0) {
        USART2_write('0');
        return;
    }

    if (num < 0) {
        USART2_write('-');
        num = -num;
    }

    while (num > 0) {
        buffer[i++] = (char)(num % 10) + '0';
        num /= 10;
    }

    while (i > 0) {
        USART2_write(buffer[--i]);
    }
		USART2_write('\n');

}

void UART4_Init(void)
{
    // Enable clocks for UART4 and GPIOA
    RCC->APB1ENR |= RCC_APB1ENR_UART4EN;    // Enable UART4 clock
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;    // Enable GPIOA clock

    // Configure PA0 (TX) as Alternate Function
    GPIOA->MODER &= ~GPIO_MODER_MODER0;     // Clear PA0 mode
    GPIOA->MODER |= GPIO_MODER_MODER0_1;    // Set PA0 to Alternate Function mode
    GPIOA->OTYPER &= ~GPIO_OTYPER_OT0;      // Set PA0 to push-pull
    GPIOA->PUPDR &= ~GPIO_PUPDR_PUPDR0;     // No pull-up/pull-down
    GPIOA->AFR[0] |= 0x00000008;            // Set PA0 to AF8 (UART4 TX)

    // Configure PA1 (RX) as Alternate Function
    GPIOA->MODER &= ~GPIO_MODER_MODER1;     // Clear PA1 mode
    GPIOA->MODER |= GPIO_MODER_MODER1_1;    // Set PA1 to Alternate Function mode
    GPIOA->OTYPER &= ~GPIO_OTYPER_OT1;      // Set PA1 to push-pull
    GPIOA->PUPDR &= ~GPIO_PUPDR_PUPDR1;     // No pull-up/pull-down
    GPIOA->AFR[0] |= 0x00000080;            // Set PA1 to AF8 (UART4 RX)

    // Configure UART4
    UART4->BRR = 0x0683;                    // Set baud rate to 9600 (16 MHz clock)
    UART4->CR1 = USART_CR1_TE | USART_CR1_RE; // Enable transmitter and receiver
    UART4->CR1 |= USART_CR1_UE;             // Enable UART4
}

void uart1_gps_init(void)
{
    // 1. Enable clocks for USART1 and GPIOA
    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;

    // 2. Configure PA9 (TX) as Alternate Function
    GPIOA->MODER &= ~GPIO_MODER_MODER9;
    GPIOA->MODER |= GPIO_MODER_MODER9_1;
    GPIOA->OTYPER &= ~GPIO_OTYPER_OT9;
    GPIOA->PUPDR &= ~GPIO_PUPDR_PUPDR9;
    GPIOA->AFR[1] &= ~(0xF << (1 * 4));    // Clear bits
    GPIOA->AFR[1] |= (7 << (1 * 4));       // Set AF7 for PA9

    // 3. Configure PA10 (RX) as Alternate Function
    GPIOA->MODER &= ~GPIO_MODER_MODER10;
    GPIOA->MODER |= GPIO_MODER_MODER10_1;
    GPIOA->OTYPER &= ~GPIO_OTYPER_OT10;
    GPIOA->PUPDR &= ~GPIO_PUPDR_PUPDR10;
    GPIOA->AFR[1] &= ~(0xF << (2 * 4));
    GPIOA->AFR[1] |= (7 << (2 * 4));       // Set AF7 for PA10

    // 4. Configure USART1
    USART1->BRR = 0x0683; // For 9600 baud @ 16 MHz
    USART1->CR1 = USART_CR1_TE | USART_CR1_RE;
    USART1->CR1 |= USART_CR1_RXNEIE;
    USART1->CR1 |= USART_CR1_UE;

    NVIC_EnableIRQ(USART1_IRQn);
}

void UART4_SendString(char str[]) 
{
	int i = 0;
    for(i=0;i<32;i++)
	 {
        // Wait until TXE (Transmit Data Register Empty) is set
        while (!(UART4->SR & USART_SR_TXE));
        UART4->DR = str[i++]; // Load data into DR register
    }

    // Wait until TC (Transmission Complete) is set
    while (!(UART4->SR & USART_SR_TC));
}
void UART4_write(int ch)
{
    while (!(UART4->SR & USART_SR_TXE)) {} // Wait until TXE (Transmit Data Register Empty)
    UART4->DR = (ch & 0xFF);              // Transmit character
}
char UART4_read_string(void)
{
    while (!(UART4->SR & USART_SR_RXNE)) {} // Wait until TXE (Transmit Data Register Empty)
    return UART4->DR;              // Transmit character
}

void uart4_send_char(char c)
{
    while (!(UART4->SR & USART_SR_TXE));
    UART4->DR = c;
}

void uart4_send_string(const char* str)
{
    while (*str)
    {
        uart4_send_char(*str++);
    }
}

void gps_string_parser(char temp)
{
  if (first_char == 0 &&  temp == '$')
  {
    first_char = 1;
    valid_flag = 1;
    buff_data[0] = temp;
    rx_counter = 1;
		start_receive = 1;
  }
  if (start_receive)
  {
    buff_data[rx_counter] = temp;
    if (temp == '\r' && buff_data[rx_counter - 1] == '\n')
    {
      start_receive = 0;
      first_char = 0;
      rx_counter = 0;
      valid_flag = 0;
      uart_4_data_received = 1;
    }
    rx_counter = rx_counter + 1;
  }
}

void timer_init(void)
{
  RCC->APB1ENR|=RCC_APB1ENR_TIM2EN; //enable TIM2 clock
	RCC->AHB1ENR|=RCC_AHB1ENR_GPIOAEN;//Enable GPIOA clock
	
//	GPIOA->MODER|=GPIO_MODER_MODE5_0;//set PA5 as output
	//set timer prescaller and Auto Reload value
	TIM2->PSC=16000-1;
	TIM2->ARR=1000-1;
	TIM2->DIER|=TIM_DIER_UIE;//enable interrupt
	NVIC_EnableIRQ(TIM2_IRQn);
	TIM2->CR1|= TIM_CR1_CEN;
}
void TIM2_IRQHandler(void)
{
	TIM2->SR=0; //clear status register
	//set 1s flag
	flag_1s = 1;
}

//void sendMQTTConnectPacket() 
//{
//  uint8_t connectPacket[] = 
//	{
//    0x10, // MQTT CONNECT packet
//    0x18, // Remaining length = 24 bytes

//    // Variable Header
//    0x00, 0x04, 'M', 'Q', 'T', 'T', // Protocol Name
//    0x04, // Protocol Level = 4 (MQTT 3.1.1)
//    0x02, // Connect Flags = clean session
//    0x00, 0x3C, // Keep Alive = 60s

//    // Payload
//    0x00, 0x09, // Client ID length = 9
//    'c','l','i','e','n','t','1','2','3'
//  };

//  USART2_SendString("AT+CIPSEND");
//  delay_us(1000000);
//  USART2_write(connectPacket);
//  USART2_write(0x1A); // End of transmission (CTRL+Z for GSM or just omit for ESP)
//}

//void sendMQTTPublishPacket() 
//{
//  const char* topic = "test/topic";
//  const char* payload = "hello";

//  uint8_t topicLength = strlen(topic);
//  uint8_t payloadLength = strlen(payload);

//  uint8_t totalLength = 2 + topicLength + payloadLength; // 2 bytes for topic length

//  USART2_SendString("AT+CIPSEND");
//  delay_us(1000000);

//  USART2_write(0x30); // PUBLISH packet
//  USART2_write(totalLength);

//  // Topic
//  USART2_write(0x00);
//  USART2_write(topicLength);
//  USART2_write(topic);

//  // Payload
//  USART2_write(payload);

//  USART2_write(0x1A); // End of transmission
//}


int main(void) 
{
	//USART2_write('H');
	  __disable_irq();
    uart1_gps_init();  // Use UART1 now
    //uart4_init();
	  UART4_Init();
    __enable_irq();
	
    // Enable GPIOA and GPIOD clock
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIODEN;

    // Initialize UART2 for temperature output

    // Initialize LED on PD12 (for alert)
    GPIOD->MODER |= (GPIO_MODER_MODE12_0); // PD12 as output

    // Set up DS18B20 temperature sensor (with TH = 30°C, TL = 25°C, 12-bit resolution)
    DS18B20_SetTH_TL_Config(30, 25, 0x7F);  // Set threshold and resolution
	  SysTick->CTRL = 0;  // Disable SysTick before use
    HX711_GPIO_Init();
	 // uart1_gps_init();
    USART2_Init();
	  //UART4_Init();
	  timer_init();

    // Print an initial message
	   USART2_write('H');
    //UART2_Printf("HX711 Weight Sensor Initialized!\r\n");

    // Main loop
    while (1) 
		{
			
			if (finish)
        { 
            uart4_send_string("Latitude: ");
            uart4_send_string((char*)lat);
            uart4_send_string("\r\n");

            uart4_send_string("Longitude: ");
            uart4_send_string((char*)lg);
            uart4_send_string("\r\n\r\n");

            finish = 0;
        }
				
 if(flag_1s)
	{
		flag_1s = 0;
	
		counter_15s++;
		if(counter_15s >= 15)
		{
			flag_15s = 1;
			counter_15s = 0;
		}
		if(flag_15s)
		{
			flag_15s = 0;
			memset(data_buff,'\0',sizeof(data_buff));
			sprintf(data_buff,"$|%s|%s|%.2f|%.2f|%s|%d|%d|#\r\n",(char*)lat,(char*)lg,(float)temp,(float)weight,date,temp_threshold_flag,weight_threshold_flag);
			USART2_SendString(data_buff);
		}
	}
//		if(UART4->SR & USART_SR_RXNE)
//		{
//			c = UART4_read_string();
//			gps_string_parser(c);
//			//USART2_write(c);
//			if(uart_4_data_received)
//			{
//				uart_4_data_received = 0;
//				memset(u4_data_BUFF, '\0', sizeof(u4_data_BUFF));
//				strcpy(u4_data_BUFF,buff_data);
//				memset(buff_data, '\0', sizeof(buff_data));
//				
//				//serial_4_data_handler();
//				//rfid_tag_delete();
//				
////			for (int i = 0; i < 2; i++) 
////			{
////				for(int j = 0; j < 8; j++)
////				{
////					UART4_write(valid_rfid_tags[i][j]);
////				}
////      }
//				
//			for (int i = 0; i < strlen(u4_data_BUFF); i++) 
//			{
//        //USART2_write(u4_data_BUFF[i]); // Echo the received string
//      }
//		 }
//		}
        // Read the temperature from the DS18B20 sensor
        temp = DS18B20_ReadTemperature();

        // Print the temperature value via UART
        //printf("Temperature = %.2fC\r\n", temp);

        // Check temperature and control LED based on the threshold
        if (temp > 30.0) 
				{
            GPIOD->BSRR |= GPIO_BSRR_BS_12;  // Turn on LED (PD12)
					  temp_threshold_flag = 1;
					  
        } else 
				{
            GPIOD->BSRR |= GPIO_BSRR_BR_12;  // Turn off LED (PD12)
					  temp_threshold_flag = 0;
        }
				
        //UART2_PrintInt(temp);
        //delay_us(1000000);  // Delay 1 second (1000000 us)
				
				//USART2_write('E');
        // Read weight data from HX711
        weight_raw = HX711_read();
				lc_read = weight_raw - 406216;
				lc_cal = 643051 - 406216;
				lc_ratio = lc_read/lc_cal;
				weight = cal_weight * lc_ratio;
				if(weight >= 1.5)
				{
					weight_threshold_flag = 1;
				}
				if(weight < 0.0)
				{
					weight = 0.0;
					weight_threshold_flag = 0;
				}
				else
				{
					weight_threshold_flag = 0;
				}
				//UART2_PrintInt(weight_raw);
//				memset(data_buff,'\0',sizeof(data_buff));
//				sprintf(data_buff,"$|W:%d|T:%d|#\r\n",weight_raw,(int)temp);
        // Print the raw weight value via UART2
        //delay_us(1000000);  // Delay for ~0.5s (500 ms)
    }
}

void USART1_IRQHandler(void)
{
    if (USART1->SR & USART_SR_RXNE)
    {
			//volatile char dummy = USART2->DR;
        // Toggle an LED or send a known byte out of UART4 to confirm ISR entry
        //uart4_send_string("INTERRUPT\r\n");
			  //uart4_send_string("Latitude: ");
        Gpsdata = USART1->DR;
			  //uart4_send_string((char*)Gpsdata);
        flg = 1;

        if (finish == 0)
        {
            if (Gpsdata == '$' && pos_cnt == 0) pos_cnt = 1;
            else if (Gpsdata == 'G' && pos_cnt == 1) pos_cnt = 2;
            else if (Gpsdata == 'P' && pos_cnt == 2) pos_cnt = 3;
            else if (Gpsdata == 'R' && pos_cnt == 3) pos_cnt = 4;
            else if (Gpsdata == 'M' && pos_cnt == 4) pos_cnt = 5;
            else if (Gpsdata == 'C' && pos_cnt == 5) pos_cnt = 6;
            else if (pos_cnt == 6 && Gpsdata == ',') com_cnt++;

            if (Gpsdata == 'N' || Gpsdata == 'S') dir = Gpsdata;
            if (Gpsdata == 'E' || Gpsdata == 'W') dir1 = Gpsdata;

            if (com_cnt == 3 && flg == 1)
            {
                if (lat_cnt < sizeof(lat) - 2)
                    lat[lat_cnt++] = Gpsdata;
                flg = 0;
            }

            if (com_cnt == 5 && flg == 1)
            {
                if (log_cnt < sizeof(lg) - 2)
                    lg[log_cnt++] = Gpsdata;
                flg = 0;
            }
						if (com_cnt == 9 && flg == 1) 
							{
								if (date_cnt < sizeof(date) - 1)
								date[date_cnt++] = Gpsdata;
								flg = 0;
}

            if (Gpsdata == '*' && com_cnt >= 5 && flg == 1)
            {
                lat[lat_cnt++] = dir;
                lat[lat_cnt] = '\0';

                lg[log_cnt++] = dir1;
                lg[log_cnt] = '\0';
							
							  time[time_cnt] = '\0';
								date[date_cnt] = '\0';

                lat_cnt = 0;
                log_cnt = 0;
                flg = 0;
                finish = 1;
                com_cnt = 0;
                pos_cnt = 0;
            }
        }
    }
}
