/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    spi.c
  * @brief   This file provides code for the configuration
  *          of the SPI instances.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "spi.h"

/* USER CODE BEGIN 0 */

/* 延迟宏定义 */
#define delay_ms(ms)  HAL_Delay(ms)

/* 外部声明（定义在其他文件中） */
extern UART_HandleTypeDef huart1;
extern osThreadId_t ADC_TaskHandle;

/* 静态变量 */
static volatile uint8_t dwt_initialized = 0;

/* 全局变量定义（已在 spi.h 中声明为 extern） */
uint8_t ScanMode = 0;           // 扫描模式：0=单端8路，1=差分4路
int32_t AdcNow[8] = {0};        // 8路ADC采集结果
uint8_t Channel = 0;            // 当前通道
char adc_flag = 0;              // ADC标志

uint8_t spi_dummy_tx[3] = {0xFF, 0xFF, 0xFF}; 
uint8_t spi_rx_buf[3]   = {0};                // 接收ADC数据的缓冲区

#define RB_SIZE 8192 
#define RB_MASK (RB_SIZE - 1)
int32_t RingBuffer[RB_SIZE];
volatile uint32_t rb_head = 0; // 生产者位置
volatile uint32_t rb_tail = 0; // 消费者位置

volatile uint32_t isr_sample_count = 0;

/* 私有函数声明（仅在 spi.c 内部使用） */
void delay_us(uint32_t us);
void ADS1256_Start_RDATAC(void);
void ADS1256_Stop_RDATAC(void);
int32_t ADS1256_ReadData_RDATAC_Fast(void);
/* USER CODE END 0 */

SPI_HandleTypeDef hspi1;

/* SPI1 init function */
void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */
  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */
  /* USER CODE END SPI1_Init 1 */
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_2EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_64;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */
  /* USER CODE END SPI1_Init 2 */

}

void HAL_SPI_MspInit(SPI_HandleTypeDef* spiHandle)
{

  GPIO_InitTypeDef GPIO_InitStruct = {0};
  if(spiHandle->Instance==SPI1)
  {
  /* USER CODE BEGIN SPI1_MspInit 0 */
  /* USER CODE END SPI1_MspInit 0 */
    /* SPI1 clock enable */
    __HAL_RCC_SPI1_CLK_ENABLE();

    __HAL_RCC_GPIOB_CLK_ENABLE();
    /**SPI1 GPIO Configuration
    PB3     ------> SPI1_SCK
    PB4     ------> SPI1_MISO
    PB5     ------> SPI1_MOSI
    */
    GPIO_InitStruct.Pin = GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    GPIO_InitStruct.Alternate = GPIO_AF5_SPI1;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /* USER CODE BEGIN SPI1_MspInit 1 */
  /* USER CODE END SPI1_MspInit 1 */
  }
}

void HAL_SPI_MspDeInit(SPI_HandleTypeDef* spiHandle)
{

  if(spiHandle->Instance==SPI1)
  {
  /* USER CODE BEGIN SPI1_MspDeInit 0 */
  /* USER CODE END SPI1_MspDeInit 0 */
    /* Peripheral clock disable */
    __HAL_RCC_SPI1_CLK_DISABLE();

    /**SPI1 GPIO Configuration
    PB3     ------> SPI1_SCK
    PB4     ------> SPI1_MISO
    PB5     ------> SPI1_MOSI
    */
    HAL_GPIO_DeInit(GPIOB, GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5);

  /* USER CODE BEGIN SPI1_MspDeInit 1 */
  /* USER CODE END SPI1_MspDeInit 1 */
  }
}

/* USER CODE BEGIN 1 */

/*-----------------------------------------------------------------
 * DWT 微秒延迟实现
 *-----------------------------------------------------------------*/
void delay_us(uint32_t us)
{
    if (!dwt_initialized) {
        HAL_Delay((us + 999) / 1000);
        return;
    }
    
    uint32_t ticks = us * (SystemCoreClock / 1000000);
    uint32_t start = DWT->CYCCNT;
    uint32_t end = start + ticks;
    
    if (end > start) {
        while (DWT->CYCCNT < end && DWT->CYCCNT >= start);
    } else {
        while (DWT->CYCCNT >= start || DWT->CYCCNT < end);
    }
}

void DWT_Init(void)
{
    if (dwt_initialized) return;
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    DWT->CYCCNT = 0;
    dwt_initialized = 1;
}

/*-----------------------------------------------------------------
 * SPI 底层读写函数
 *-----------------------------------------------------------------*/
uint8_t SPI1_ReadWrite_Data(uint8_t dat)
{
    uint8_t rxdat;
    HAL_SPI_TransmitReceive(&hspi1, &dat, &rxdat, 1, 1000);
    return rxdat;
}

void ADS1256_Send8Bit(uint8_t data)
{
    SPI1_ReadWrite_Data(data);
}

uint8_t ADS1256_Recive8Bit(void)
{
    return SPI1_ReadWrite_Data(0xFF);
}

/*-----------------------------------------------------------------
 * ADS1256 寄存器操作
 *-----------------------------------------------------------------*/
void ADS1256_WriteReg(uint8_t RegID, uint8_t RegValue)
{
    ADS1256_CS_L;
    ADS1256_Send8Bit(CMD_WREG | RegID);
    ADS1256_Send8Bit(0x00);
    ADS1256_Send8Bit(RegValue);
    ADS1256_CS_H;
}

uint8_t ADS1256_ReadReg(uint8_t RegID)
{
    uint8_t RegValue;
    ADS1256_CS_L;
    ADS1256_Send8Bit(CMD_RREG | RegID);
    ADS1256_Send8Bit(0x00);
    delay_us(1);
    RegValue = ADS1256_Recive8Bit();
    ADS1256_CS_H;
    return RegValue;
}

void ADS1256_WriteCmd(uint8_t cmd)
{
    ADS1256_CS_L;
    ADS1256_Send8Bit(cmd);
    ADS1256_CS_H;
}

/*-----------------------------------------------------------------
 * 等待 DRDY
 *-----------------------------------------------------------------*/
uint32_t ADS1256_WaitDRDY_Timeout(uint32_t timeout_ms)
{
    uint32_t start_time = HAL_GetTick();
    while (ADS1256_DRDY != GPIO_PIN_RESET) {
        if ((HAL_GetTick() - start_time) > timeout_ms) return 1;
    }
    return 0;
}

void ADS1256_WaitDRDY(void)
{
    ADS1256_WaitDRDY_Timeout(1000);
}

/*-----------------------------------------------------------------
 * 硬件复位
 *-----------------------------------------------------------------*/
void ADS1256_ResetHard(void)
{
    ADS1256_RST_L;
    delay_us(5);
    ADS1256_RST_H;
    delay_us(5);
}

/*-----------------------------------------------------------------
 * 读取单次数据（非连续模式）
 *-----------------------------------------------------------------*/
int32_t ADS1256_ReadData(void)
{
    uint32_t read = 0;
    ADS1256_CS_L;
    ADS1256_Send8Bit(CMD_RDATA);
    delay_us(1);
    read = ADS1256_Recive8Bit() << 16;
    read += (ADS1256_Recive8Bit() << 8);
    read += ADS1256_Recive8Bit();
    ADS1256_CS_H;
    if (read & 0x800000) {
        read -= 0x800000;
        read += 0x80000000;
    }
    return (int32_t)read;
}

/*-----------------------------------------------------------------
 * 连续读模式相关（内部使用）
 *-----------------------------------------------------------------*/
 void ADS1256_Start_RDATAC(void)
{
    ADS1256_WaitDRDY_Timeout(100);
    ADS1256_CS_L;
    ADS1256_Send8Bit(CMD_RDATAC);
    delay_us(2);
    ADS1256_CS_H;
}

void ADS1256_Stop_RDATAC(void)
{
    ADS1256_WaitDRDY_Timeout(100);
    ADS1256_CS_L;
    ADS1256_Send8Bit(CMD_SDATAC);
    ADS1256_CS_H;
}

int32_t ADS1256_ReadData_RDATAC_Fast(void)
{
    uint8_t tx[3] = {0xFF, 0xFF, 0xFF};
    uint8_t rx[3] = {0};
    uint32_t read = 0;
    
    ADS1256_CS_L;
    // 放弃危险的裸机寄存器读写，改用安全的 HAL 库
    HAL_SPI_TransmitReceive(&hspi1, tx, rx, 3, 5); 
    ADS1256_CS_H;
    
    // 拼接 24 位数据
    read = (rx[0] << 16) | (rx[1] << 8) | rx[2];
    
    // 【修复核心Bug】：正确的 24位有符号数 转 32位有符号数
    // 绝对不能用减法！直接用按位或（|）补齐高 8 位的 1 即可
    if (read & 0x800000) 
    {
        read |= 0xFF000000; 
    }
    
    return (int32_t)read;
}

/*-----------------------------------------------------------------
 * 通道设置
 *-----------------------------------------------------------------*/
void ADS1256_SetChannal(uint8_t ch)
{
    if (ch > 7) return;
    ADS1256_WriteReg(REG_MUX, (ch << 4) | NEGTIVE_AINCOM);
}

void ADS1256_SetDiffChannal(uint8_t ch)
{
    if (ch == 0)      ADS1256_WriteReg(REG_MUX, (POSITIVE_AIN0 | NEGTIVE_AIN1));
    else if (ch == 1) ADS1256_WriteReg(REG_MUX, (POSITIVE_AIN2 | NEGTIVE_AIN3));
    else if (ch == 2) ADS1256_WriteReg(REG_MUX, (POSITIVE_AIN4 | NEGTIVE_AIN5));
    else if (ch == 3) ADS1256_WriteReg(REG_MUX, (POSITIVE_AIN6 | NEGTIVE_AIN7));
}

/*-----------------------------------------------------------------
 * ADS1256 初始化（最终稳定版）
 *-----------------------------------------------------------------*/
void ADS1256_Init(void)
{
    GPIO_InitTypeDef GPIO_Initure = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();

    /* DRDY - PA11 输入 */
    GPIO_Initure.Pin = GPIO_PIN_11;
    GPIO_Initure.Mode = GPIO_MODE_INPUT;
    GPIO_Initure.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &GPIO_Initure);

    /* RST - PA12 输出 */
    GPIO_Initure.Pin = GPIO_PIN_12;
    GPIO_Initure.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_Initure.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &GPIO_Initure);

    /* CS - PA15 输出 */
    GPIO_Initure.Pin = GPIO_PIN_15;
    GPIO_Initure.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_Initure.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &GPIO_Initure);

    ADS1256_ResetHard();
    delay_ms(50);

    ADS1256_WriteReg(REG_STATUS, 0x00);
    delay_ms(2);
    ADS1256_WriteReg(REG_MUX, (POSITIVE_AIN0 | NEGTIVE_AINCOM));
    delay_ms(2);
    ADS1256_WriteReg(REG_ADCON, (CLKOUT_OFF | DETECT_OFF) | PGA_1);
    delay_ms(2);
    ADS1256_WriteReg(REG_DRATE, DATARATE_1K);
    delay_ms(2);

    ADS1256_WriteCmd(CMD_SELFCAL);
    delay_ms(500);
}

/*-----------------------------------------------------------------
 * 单次读取指定通道（轮询方式）
 *-----------------------------------------------------------------*/
int32_t ADS1256_ReadAdc(uint8_t ch)
{
    int32_t read = 0;
    uint32_t timeout_start;
    uint32_t timeout_ms = 100;
    
    timeout_start = HAL_GetTick();
    while (ADS1256_DRDY == GPIO_PIN_RESET) {
        if ((HAL_GetTick() - timeout_start) > timeout_ms) return 0;
    }
    timeout_start = HAL_GetTick();
    while (ADS1256_DRDY == GPIO_PIN_SET) {
        if ((HAL_GetTick() - timeout_start) > timeout_ms) return 0;
    }
    
    ADS1256_SetChannal(ch);
    delay_us(10);
    ADS1256_WriteCmd(CMD_SYNC);
    delay_us(10);
    ADS1256_WriteCmd(CMD_WAKEUP);
    delay_us(20);
    
    timeout_start = HAL_GetTick();
    while (ADS1256_DRDY == GPIO_PIN_RESET) {
        if ((HAL_GetTick() - timeout_start) > timeout_ms) return 0;
    }
    timeout_start = HAL_GetTick();
    while (ADS1256_DRDY == GPIO_PIN_SET) {
        if ((HAL_GetTick() - timeout_start) > timeout_ms) return 0;
    }
    
    read = ADS1256_ReadData();
    return read;
}

/*-----------------------------------------------------------------
 * 从缓冲区获取最新值（需要先启动扫描）
 *-----------------------------------------------------------------*/
int32_t ADS1256_GetAdc(uint8_t ch)
{
    if (ch > 7) return 0;
    ADS1256_StopScan();
    int32_t iTemp = AdcNow[ch];
    ADS1256_StartScan();
    return iTemp;
}

/*-----------------------------------------------------------------
 * 外部中断扫描模式控制
 *-----------------------------------------------------------------*/
void ADS1256_StartScan(void)
{
    GPIO_InitTypeDef GPIO_Initure = {0};
    __HAL_RCC_GPIOA_CLK_ENABLE();
    GPIO_Initure.Pin = GPIO_PIN_11;
    GPIO_Initure.Mode = GPIO_MODE_IT_FALLING;
    GPIO_Initure.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &GPIO_Initure);
    HAL_NVIC_SetPriority(EXTI15_10_IRQn, 8, 0);
    HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
}

void ADS1256_StopScan(void)
{
    HAL_NVIC_DisableIRQ(EXTI15_10_IRQn);
    GPIO_InitTypeDef GPIO_Initure = {0};
    GPIO_Initure.Pin = GPIO_PIN_11;
    GPIO_Initure.Mode = GPIO_MODE_INPUT;
    GPIO_Initure.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &GPIO_Initure);
}

/*-----------------------------------------------------------------
 * 中断服务例程（由外部中断调用）
 *-----------------------------------------------------------------*/
void ADS1256_ISR(void)
{
    if (ScanMode == 0) {
        if (adc_flag == 1) {
            ADS1256_SetChannal(Channel);
            delay_us(10);
            ADS1256_WriteCmd(CMD_SYNC);
            delay_us(10);
            ADS1256_WriteCmd(CMD_WAKEUP);
            delay_us(10);
            adc_flag = 0;
        }
        AdcNow[Channel] = ADS1256_ReadData();
    }
}

/*-----------------------------------------------------------------
 * 简单软件延时
 *-----------------------------------------------------------------*/
void ADS1256_Delay(uint16_t t)
{
    do { ; } while (--t);
}

/*-----------------------------------------------------------------
 * 连续采集一个通道（非中断方式）
 *-----------------------------------------------------------------*/
void ADS1256_ContinuousRead(uint8_t channel)
{
    if (channel > 7) return;
    AdcNow[channel] = ADS1256_ReadAdc(channel);
}

/*-----------------------------------------------------------------
 * GPIO 外部中断回调（DRDY 引脚）
 *-----------------------------------------------------------------*/
// void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
// {
//     if (GPIO_Pin == GPIO_PIN_11) {
//         RingBuffer[rb_head & RB_MASK] = ADS1256_ReadData_RDATAC_Fast();
//         rb_head++;
        
//         // 【核心修复】：只有在"恰好"达到 1024 个数据时才去触发标志。
//         // 如果任务堵塞导致数据积压，等任务醒来自己会用 while 循环消化完。
//         if (((rb_head - rb_tail) > 0) && ((rb_head - rb_tail) % 1024 == 0)) {
//             if (ADC_TaskHandle != NULL) {
//                 osThreadFlagsSet(ADC_TaskHandle, 0x01);
//             }
//         }
//     }
// }

// 假设这是你的 DRDY 引脚中断回调
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    if (GPIO_Pin == GPIO_PIN_11) // 替换为你实际的引脚宏
    {
        // 仅仅发送一个标志位给 ADC_Task，立刻退出中断！绝不逗留！
        if (ADC_TaskHandle != NULL) {
            osThreadFlagsSet(ADC_TaskHandle, 0x01); 
        }
    }
}
/* USER CODE END 1 */

