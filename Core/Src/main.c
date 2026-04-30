/*
 ******************************************************
 *
 * STM32F411 FreeRTOS - 3 TASKS
 * Task 1: Dieu Khien LED (4 LEDs independent)
 * Task 2: Dieu Khien Dong Co Servo SG90(voi 6 goc khac nhau)
 * Task 3: USB CDC Nhan lenh & Dieu phoi
 *
 * Phan Cung: STM32F411 Discovery (vs USB FS)
 * Bo Cong Cu: STM32CubeMX & KeilC
 * HAL + FreeRTOS
 *
 ******************************************************
 */

#include "stm32f4xx_hal.h"
#include "cmsis_os.h"
#include "usb_device.h"
#include "usbd_cdc_if.h"
#include <string.h>
#include <stdio.h>

#define LED1_PIN   GPIO_PIN_12   // PD12
#define LED2_PIN   GPIO_PIN_13   // PD13
#define LED3_PIN   GPIO_PIN_14   // PD14
#define LED4_PIN   GPIO_PIN_15   // PD15
#define LED_PORT   GPIOD

#define MOTOR_IN1_PIN GPIO_PIN_0   // PB0
#define MOTOR_IN2_PIN GPIO_PIN_1   // PB1
#define MOTOR_PORT    GPIOB

/* PWM TIM3 CH1 -> PA6 */
#define MOTOR_PWM_TIM htim3

extern USBD_HandleTypeDef hUsbDeviceFS;

/* ================= GLOBAL ================= */
TIM_HandleTypeDef htim3;

osThreadId ledTaskHandle;
osThreadId motorTaskHandle;
osThreadId usbTaskHandle;

QueueHandle_t usbQueue;

uint8_t USB_RxBuf[64];
uint32_t USB_RxLen;

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM3_Init(void);

void StartLedTask(void const * argument);
void StartMotorTask(void const * argument);
void StartUsbTask(void const * argument);

uint8_t CDC_Receive_FS(uint8_t* Buf, uint32_t *Len)
{
    memcpy(USB_RxBuf, Buf, *Len);
    USB_RxLen = *Len;
    xQueueSendFromISR(usbQueue, USB_RxBuf, NULL);
    USBD_CDC_ReceivePacket(&hUsbDeviceFS);
    return USBD_OK;
}

int main(void)
{
    HAL_Init();
    SystemClock_Config();

    MX_GPIO_Init();
    MX_TIM3_Init();
    MX_USB_DEVICE_Init();

    HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);

    usbQueue = xQueueCreate(5, 64);

    osThreadDef(ledTask, StartLedTask, osPriorityNormal, 0, 256);
    ledTaskHandle = osThreadCreate(osThread(ledTask), NULL);

    osThreadDef(motorTask, StartMotorTask, osPriorityNormal, 0, 256);
    motorTaskHandle = osThreadCreate(osThread(motorTask), NULL);

    osThreadDef(usbTask, StartUsbTask, osPriorityAboveNormal, 0, 512);
    usbTaskHandle = osThreadCreate(osThread(usbTask), NULL);

    osKernelStart();

    while (1) {}
}
//--
void StartLedTask(void const * argument)
{
    while(1)
    {
        osDelay(50);
    }
}
//
void StartMotorTask(void const * argument)
{
    while(1)
    {
        osDelay(50);
    }
}
//---------------------------------------------------------------------------------------
void Servo_SetAngle(uint8_t angle)
{
    uint16_t pulse;
	
    pulse = 500 + (angle * 2000) / 180;
    __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, pulse);
}
//
uint8_t CDC_Transmit_Blocking(uint8_t* Buf, uint16_t Len)
{
    while (CDC_Transmit_FS(Buf, Len) == USBD_BUSY)
    {
        vTaskDelay(pdMS_TO_TICKS(1));
    }
    return USBD_OK;
}
//
void StartUsbTask(void const * argument)
{
	uint8_t rx[64];
//	char tx[64];
	char *cmd;
	
	for (;;)
	{
			if (xQueueReceive(usbQueue, rx, portMAX_DELAY) == pdTRUE)
			{
					if (strncmp((char*)rx, "L1ON", 4) == 0)
							HAL_GPIO_WritePin(LED_PORT, LED1_PIN, GPIO_PIN_SET);

					else if (strncmp((char*)rx, "L1OFF", 5) == 0)
							HAL_GPIO_WritePin(LED_PORT, LED1_PIN, GPIO_PIN_RESET);

					else if (strncmp((char*)rx, "L2ON", 4) == 0)
							HAL_GPIO_WritePin(LED_PORT, LED2_PIN, GPIO_PIN_SET);

					else if (strncmp((char*)rx, "L2OFF", 5) == 0)
							HAL_GPIO_WritePin(LED_PORT, LED2_PIN, GPIO_PIN_RESET);

					else if (strncmp((char*)rx, "L3ON", 4) == 0)
							HAL_GPIO_WritePin(LED_PORT, LED3_PIN, GPIO_PIN_SET);

					else if (strncmp((char*)rx, "L3OFF", 5) == 0)
							HAL_GPIO_WritePin(LED_PORT, LED3_PIN, GPIO_PIN_RESET);

					else if (strncmp((char*)rx, "L4ON", 4) == 0)
							HAL_GPIO_WritePin(LED_PORT, LED4_PIN, GPIO_PIN_SET);

					else if (strncmp((char*)rx, "L4OFF", 5) == 0)
							HAL_GPIO_WritePin(LED_PORT, LED4_PIN, GPIO_PIN_RESET);
					
					else if (strcmp(cmd, "AUTOLED") == 0){
							for(int i = 1; i <= 4; i++){
								HAL_GPIO_WritePin(LED_PORT, (1 << i), GPIO_PIN_SET);
								osDelay(1000);
								HAL_GPIO_WritePin(LED_PORT, (1 << i), GPIO_PIN_RESET);
					}
					}
					else if (strncmp((char*)rx,"AUTOLED2",8)==0)
					{ 
						for(int i=0;i<6;i++)
							{
								HAL_GPIO_TogglePin(GPIOD, LED1_PIN|LED2_PIN|LED3_PIN|LED4_PIN);
								osDelay(300);
							}
					}
            /* ================= 	SERVO ================= */
          else if (strncmp((char*)rx, "S0", 2) == 0)
					{
							Servo_SetAngle(0);
					}
					else if (strncmp((char*)rx, "S30", 3) == 0)
					{
							Servo_SetAngle(30);
					}
					else if (strncmp((char*)rx, "S45", 3) == 0)
					{
							Servo_SetAngle(45);
					}
					else if (strncmp((char*)rx, "S60", 3) == 0)
					{
							Servo_SetAngle(60);
					}
					else if (strncmp((char*)rx, "S90", 3) == 0)
					{
							Servo_SetAngle(90);
					}
					else if (strncmp((char*)rx, "S180", 4) == 0)
					{
							Servo_SetAngle(180);
					}
			/* ================= ACK ================= */
				//sprintf(tx, "OK:%s\r\n", (char*)rx);
				//CDC_Transmit_FS((uint8_t*)tx, strlen(tx));
        }
    }
}
//---------------------------------------------------------------------------------
static void MX_GPIO_Init(void)
{
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitTypeDef GPIO_InitStruct = {0};

    GPIO_InitStruct.Pin = LED1_PIN|LED2_PIN|LED3_PIN|LED4_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LED_PORT, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = MOTOR_IN1_PIN|MOTOR_IN2_PIN;
    HAL_GPIO_Init(MOTOR_PORT, &GPIO_InitStruct);
		
		GPIO_InitStruct.Pin = GPIO_PIN_6;
		GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
		GPIO_InitStruct.Pull = GPIO_NOPULL;
		GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
		GPIO_InitStruct.Alternate = GPIO_AF2_TIM3; 
		HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}
//
static void MX_TIM3_Init(void)
{
		__HAL_RCC_TIM3_CLK_ENABLE();

    htim3.Instance = TIM3;
    htim3.Init.Prescaler = 83;   // 84MHz / 84 = 1MHz
    htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim3.Init.Period = 20000 - 1;  //
    htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    HAL_TIM_PWM_Init(&htim3);

    TIM_OC_InitTypeDef sConfigOC = {0};
    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    sConfigOC.Pulse = 1500;   // 90
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
    HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_1);
}
//
void SystemClock_Config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLM = 8;
    RCC_OscInitStruct.PLL.PLLN = 336;
    RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
    RCC_OscInitStruct.PLL.PLLQ = 7;
    HAL_RCC_OscConfig(&RCC_OscInitStruct);

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
    HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2);
}
//
void Error_Handler(void)
{
    __disable_irq();
    while (1)
    {

    }
}
