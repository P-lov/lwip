/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    spi.h
  * @brief   This file contains all the function prototypes for
  *          the spi.c file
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
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __SPI_H__
#define __SPI_H__

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "cmsis_os.h"
/* USER CODE BEGIN Includes */
// DWT 微秒延迟
void DWT_Init(void);
void delay_us(uint32_t us);

// SPI 底层
uint8_t SPI1_ReadWrite_Data(uint8_t dat);

// ADS1256 基础操作
void ADS1256_Send8Bit(uint8_t data);
uint8_t ADS1256_Recive8Bit(void);
void ADS1256_WriteReg(uint8_t RegID, uint8_t RegValue);
uint8_t ADS1256_ReadReg(uint8_t RegID);
void ADS1256_WriteCmd(uint8_t cmd);
void ADS1256_WaitDRDY(void);
uint32_t ADS1256_WaitDRDY_Timeout(uint32_t timeout_ms);
void ADS1256_ResetHard(void);
int32_t ADS1256_ReadData(void);

// 连续读模式相关
void ADS1256_Start_RDATAC(void);
void ADS1256_Stop_RDATAC(void);
int32_t ADS1256_ReadData_RDATAC_Fast(void);

// 通道设置
void ADS1256_SetChannal(uint8_t ch);
void ADS1256_SetDiffChannal(uint8_t ch);

// 初始化和采集
void ADS1256_Init(void);
int32_t ADS1256_ReadAdc(uint8_t ch);
int32_t ADS1256_GetAdc(uint8_t ch);
void ADS1256_ContinuousRead(uint8_t channel);

// 中断扫描模式控制
void ADS1256_StartScan(void);
void ADS1256_StopScan(void);
void ADS1256_ISR(void);

// 软件延时
void ADS1256_Delay(uint16_t t);

// 全局变量声明（已在 spi.c 中定义）
extern uint8_t ScanMode;
extern int32_t AdcNow[8];
extern uint8_t Channel;
extern char adc_flag;
/* USER CODE END Includes */

extern SPI_HandleTypeDef hspi1;

/* USER CODE BEGIN Private defines */

/*-----------------------------------------------------------------
 * ADS1256 寄存器地址
 *-----------------------------------------------------------------*/
#define REG_STATUS  0   // 状态寄存器
#define REG_MUX     1   // 输入多路复用器控制寄存器
#define REG_ADCON   2   // A/D控制寄存器
#define REG_DRATE   3   // A/D数据速率
#define REG_IO      4   // GPIO控制寄存器
#define REG_OFC0    5   // 偏移校准字节0
#define REG_OFC1    6   // 偏移校准字节1
#define REG_OFC2    7   // 偏移校准字节2
#define REG_FSC0    8   // 满量程校准字节0
#define REG_FSC1    9   // 满量程校准字节1
#define REG_FSC2    10  // 满量程校准字节2

/*-----------------------------------------------------------------
 * ADS1256 命令定义
 *-----------------------------------------------------------------*/
#define CMD_WAKEUP     0x00  // 完成同步并退出待机
#define CMD_RDATA      0x01  // 读取数据
#define CMD_RDATAC     0x03  // 连续读取数据
#define CMD_SDATAC     0x0F  // 停止连续读取数据
#define CMD_RREG       0x10  // 读寄存器
#define CMD_WREG       0x50  // 写寄存器
#define CMD_SELFCAL    0xF0  // 偏移和增益自校准
#define CMD_SELFOCAL   0xF1  // 偏移自校准
#define CMD_SELFGCAL   0xF2  // 增益自校准
#define CMD_SYSOCAL    0xF3  // 系统偏移校准
#define CMD_SYSGCAL    0xF4  // 系统增益校准
#define CMD_SYNC       0xFC  // 同步A/D转换
#define CMD_STANDBY    0xFD  // 进入待机模式
#define CMD_RESET      0xFE  // 复位

/*-----------------------------------------------------------------
 * PGA 增益设置
 *-----------------------------------------------------------------*/
#define PGA_1          0x00
#define PGA_2          0x01
#define PGA_4          0x02
#define PGA_8          0x03
#define PGA_16         0x04
#define PGA_32         0x05
#define PGA_64         0x06

/*-----------------------------------------------------------------
 * 多路复用器输入选择（正端）
 *-----------------------------------------------------------------*/
#define POSITIVE_AIN0   0x00
#define POSITIVE_AIN1   0x10
#define POSITIVE_AIN2   0x20
#define POSITIVE_AIN3   0x30
#define POSITIVE_AIN4   0x40
#define POSITIVE_AIN5   0x50
#define POSITIVE_AIN6   0x60
#define POSITIVE_AIN7   0x70
#define POSITIVE_AINCOM 0x80

/*-----------------------------------------------------------------
 * 多路复用器输入选择（负端）
 *-----------------------------------------------------------------*/
#define NEGTIVE_AIN0    0x00
#define NEGTIVE_AIN1    0x01
#define NEGTIVE_AIN2    0x02
#define NEGTIVE_AIN3    0x03
#define NEGTIVE_AIN4    0x04
#define NEGTIVE_AIN5    0x05
#define NEGTIVE_AIN6    0x06
#define NEGTIVE_AIN7    0x07
#define NEGTIVE_AINCOM  0x08

/*-----------------------------------------------------------------
 * 数据速率设置
 *-----------------------------------------------------------------*/
#define DATARATE_30K    0xF0
#define DATARATE_15K    0xE0
#define DATARATE_7_5K   0xD0
#define DATARATE_3_7_5K 0xC0
#define DATARATE_2K     0xB0
#define DATARATE_1K     0xA1
#define DATARATE_500    0x92
#define DATARATE_100    0x82
#define DATARATE_60     0x72
#define DATARATE_50     0x63
#define DATARATE_30     0x53
#define DATARATE_25     0x43
#define DATARATE_15     0x33
#define DATARATE_10     0x23
#define DATARATE_5      0x13
#define DATARATE_2_5    0x02

/*-----------------------------------------------------------------
 * 状态寄存器位定义
 *-----------------------------------------------------------------*/
#define MSB_FRIST       (0x00 << 3)
#define LSB_FRIST       (0x01 << 3)
#define ACAL_OFF        (0x00 << 2)
#define ACAL_ON         (0x01 << 2)
#define BUFEN_OFF       (0x00 << 1)
#define BUFEN_ON        (0x01 << 1)

/*-----------------------------------------------------------------
 * ADCON 寄存器位定义
 *-----------------------------------------------------------------*/
#define CLKOUT_OFF      (0x00 << 5)
#define CLKOUT_CLKIN    (0x01 << 5)
#define DETECT_OFF      (0x00 << 3)
#define DETECT_ON_2UA   (0x02 << 3)

/*-----------------------------------------------------------------
 * 硬件引脚定义（根据实际连接修改）
 *-----------------------------------------------------------------*/
#define ADS1256_RST_L   HAL_GPIO_WritePin(GPIOA, GPIO_PIN_12, GPIO_PIN_RESET)
#define ADS1256_RST_H   HAL_GPIO_WritePin(GPIOA, GPIO_PIN_12, GPIO_PIN_SET)
#define ADS1256_CS_L    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_15, GPIO_PIN_RESET)
#define ADS1256_CS_H    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_15, GPIO_PIN_SET)
#define ADS1256_DRDY    HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_11)

/* USER CODE END Private defines */

void MX_SPI1_Init(void);

/* USER CODE BEGIN Prototypes */

/* USER CODE END Prototypes */

#ifdef __cplusplus
}
#endif

#endif /* __SPI_H__ */

