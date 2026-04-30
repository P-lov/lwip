#include "user_task.h"

#include "cmsis_os.h"
//#include "lwip/sockets.h"

#include <stdint.h>
#include <string.h>
#include "spi.h"
#include "usart.h"

// #define DEST_IP_ADDR "192.168.1.5"
// #define DEST_PORT    8080

#define BATCH_SIZE 1024
#define RB_SIZE 8192 
#define RB_MASK (RB_SIZE - 1)

extern void MX_GPIO_Init(void);
extern void MX_DMA_Init(void);
extern void MX_USART1_UART_Init(void);
extern void MX_SPI1_Init(void);

extern void ADS1256_ContinuousRead(uint8_t channel);
extern void ADS1256_StartScan(void);
extern int32_t AdcNow[8];
extern int32_t RingBuffer[];
extern volatile uint32_t rb_head;
extern volatile uint32_t rb_tail;

// static volatile int tcp_client_sock = -1;
// static volatile uint8_t tcp_is_connected = 0;

// static osThreadId_t tcpCoreTaskHandle;
// static const osThreadAttr_t tcpCoreTask_attributes = {
//   .name = "tcpCoreTask",
//   .stack_size = 1024 * 4,
//   .priority = (osPriority_t) osPriorityNormal,
// };

// static osThreadId_t tcpSendTaskHandle;
// static const osThreadAttr_t tcpSendTask_attributes = {
//   .name = "tcpSendTask",
//   .stack_size = 512 * 4,
//   .priority = (osPriority_t) osPriorityNormal,
// };

osThreadId_t ADC_TaskHandle;                    // ADC 任务句柄
const osThreadAttr_t ADC_Task_attributes = {    // ADC 任务属性
    .name = "ADC_Task",
    .stack_size = 128 * 4,
    .priority = osPriorityNormal,
};

// static void StartTcpCoreTask(void *argument);
// static void StartTcpSendTask(void *argument);
static void vADC_Task(void *argument);
void User_TaskInit(void)
{
  // tcpCoreTaskHandle = osThreadNew(StartTcpCoreTask, NULL, &tcpCoreTask_attributes);
  // tcpSendTaskHandle = osThreadNew(StartTcpSendTask, NULL, &tcpSendTask_attributes);
  ADC_TaskHandle =    osThreadNew(vADC_Task, NULL, &ADC_Task_attributes);
}

// static void StartTcpCoreTask(void *argument)
// {
//   struct sockaddr_in dest_addr;
//   char rx_buffer[128];
//   int err;

//   (void)argument;

//   osDelay(3000);

//   while (1)
//   {
//     if (tcp_is_connected == 0)
//     {
//       dest_addr.sin_addr.s_addr = inet_addr(DEST_IP_ADDR);
//       dest_addr.sin_family = AF_INET;
//       dest_addr.sin_port = htons(DEST_PORT);

//       tcp_client_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_IP);
//       if (tcp_client_sock < 0)
//       {
//         osDelay(1000);
//         continue;
//       }

//       err = connect(tcp_client_sock, (struct sockaddr *)&dest_addr, sizeof(dest_addr));
//       if (err == 0)
//       {
//         tcp_is_connected = 1;
//       }
//       else
//       {
//         close(tcp_client_sock);
//         tcp_client_sock = -1;
//         osDelay(2000);
//       }
//     }
//     else
//     {
//       int len = recv(tcp_client_sock, rx_buffer, sizeof(rx_buffer) - 1, 0);

//       if (len > 0)
//       {
//         rx_buffer[len] = '\0';
//       }
//       else
//       {
//         tcp_is_connected = 0;
//         close(tcp_client_sock);
//         tcp_client_sock = -1;
//         osDelay(1000);
//       }
//     }
//   }
// }

// static void StartTcpSendTask(void *argument)
// {
//   const char *tx_data = "Hello Server!\r\n";

//   (void)argument;

//   while (1)
//   {
//     if ((tcp_is_connected == 1) && (tcp_client_sock >= 0))
//     {
//       int err = send(tcp_client_sock, tx_data, strlen(tx_data), 0);
//       if (err < 0)
//       {
//         osDelay(500);
//       }
//     }

//     osDelay(2000);
//   }
// }

void vADC_Task(void *argument)
{
    static int32_t linear_batch[BATCH_SIZE]; 
    //uint32_t batch_count = 0;
    (void)argument;
    
    // log_puts("ADC Task Started - 1k SPS RingBuffer Test\r\n"); // 注释掉！

    // 1. 锁定通道 1
    ADS1256_SetChannal(1);
    osDelay(5); // 多给一点稳定时间
    
    // 2. 同步并唤醒，使通道切换生效
    ADS1256_WriteCmd(CMD_SYNC);
    delay_us(5);
    ADS1256_WriteCmd(CMD_WAKEUP);
    delay_us(5);
    
    // --- 关键清理步骤 ---
    // 在开启中断前，强制清空环形缓冲区的指针，防止有脏数据
    rb_head = 0;
    rb_tail = 0;
    // 清除可能堆积的任务标志位
    osThreadFlagsClear(0x01); 
    
    // 3. 开启外部中断
    ADS1256_StartScan(); 

    // 4. 下达连续读模式指令
    ADS1256_Start_RDATAC();

    for(;;)
    {
        // 1. 等待至少 BATCH_SIZE (1024) 个点就绪的信号
        osThreadFlagsWait(0x01, osFlagsWaitAny, osWaitForever);
        
        // 2. 从环形缓冲区“拉直”数据
        for (int i = 0; i < BATCH_SIZE; i++)
        {
            linear_batch[i] = RingBuffer[rb_tail & RB_MASK];
            rb_tail++;
        }
        
        // 3. 触发阻塞式串口发送 (替代了原本的等待状态和 DMA 发送)
        // 参数4: 超时时间。这里设为 HAL_MAX_DELAY 确保大数据包能完全发完
        HAL_UART_Transmit(&huart1, (uint8_t*)linear_batch, BATCH_SIZE * 4, HAL_MAX_DELAY);
    }
}
