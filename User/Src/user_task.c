// // #include "user_task.h"

// // #include "cmsis_os.h"
// // #include "lwip/sockets.h"

// // #include <stdint.h>
// // #include <string.h>
// // #include "spi.h"
// // #include "usart.h"

// // #define DEST_IP_ADDR "192.168.1.5"
// // #define DEST_PORT    8080

// // #define BATCH_SIZE 1024
// // #define RB_SIZE 8192 
// // #define RB_MASK (RB_SIZE - 1)

// // extern void MX_GPIO_Init(void);
// // extern void MX_DMA_Init(void);
// // extern void MX_USART1_UART_Init(void);
// // extern void MX_SPI1_Init(void);

// // extern void ADS1256_ContinuousRead(uint8_t channel);
// // extern void ADS1256_StartScan(void);
// // extern int32_t AdcNow[8];
// // extern int32_t RingBuffer[];
// // extern volatile uint32_t rb_head;
// // extern volatile uint32_t rb_tail;

// // static volatile int tcp_client_sock = -1;
// // static volatile uint8_t tcp_is_connected = 0;

// // static osThreadId_t tcpCoreTaskHandle;
// // static const osThreadAttr_t tcpCoreTask_attributes = {
// //   .name = "tcpCoreTask",
// //   .stack_size = 1024 * 4,
// //   .priority = (osPriority_t) osPriorityNormal,
// // };

// // // static osThreadId_t tcpSendTaskHandle;
// // // static const osThreadAttr_t tcpSendTask_attributes = {
// // //   .name = "tcpSendTask",
// // //   .stack_size = 512 * 4,
// // //   .priority = (osPriority_t) osPriorityNormal,
// // // };

// // osThreadId_t ADC_TaskHandle;                    // ADC 任务句柄
// // const osThreadAttr_t ADC_Task_attributes = {    // ADC 任务属性
// //     .name = "ADC_Task",
// //     .stack_size = 128 * 4,
// //     .priority = osPriorityNormal,
// // };

// // static void StartTcpCoreTask(void *argument);
// // // static void StartTcpSendTask(void *argument);
// // static void vADC_Task(void *argument);
// // void User_TaskInit(void)
// // {
// //   tcpCoreTaskHandle = osThreadNew(StartTcpCoreTask, NULL, &tcpCoreTask_attributes);
// //   // tcpSendTaskHandle = osThreadNew(StartTcpSendTask, NULL, &tcpSendTask_attributes);
// //   ADC_TaskHandle =    osThreadNew(vADC_Task, NULL, &ADC_Task_attributes);
// // }

// // static void StartTcpCoreTask(void *argument)
// // {
// //   struct sockaddr_in dest_addr;
// //   char rx_buffer[128];
// //   int err;
// //   fd_set readset;
// //   struct timeval tv;

// //   (void)argument;
// //   osDelay(3000);

// //   while (1)
// //   {
// //     if (tcp_is_connected == 0)
// //     {
// //       // 【统一清理区】：只要断开了，这里负责安全地回收旧 Socket
// //       if (tcp_client_sock >= 0) 
// //       {
// //           close(tcp_client_sock);
// //           tcp_client_sock = -1;
// //           osDelay(5000); // 等待底层释放 TCP 控制块，非常重要！
// //       }

// //       dest_addr.sin_addr.s_addr = inet_addr(DEST_IP_ADDR);
// //       dest_addr.sin_family = AF_INET;
// //       dest_addr.sin_port = htons(DEST_PORT);

// //       tcp_client_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_IP);
// //       if (tcp_client_sock < 0)
// //       {
// //         osDelay(1000);
// //         continue;
// //       }

// //       // 1. 设置发送超时 (SO_SNDTIMEO)：防止拔网线后 send() 永久卡死
// //       // 设置为 1 秒超时 (1000ms)
// //       struct timeval timeout;
// //       timeout.tv_sec = 1;
// //       timeout.tv_usec = 0;
// //       setsockopt(tcp_client_sock, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

// //       // 2. 开启 TCP Keep-Alive 保活探测：让底层自动探测死链接
// //       int keepalive = 1;
// //       setsockopt(tcp_client_sock, SOL_SOCKET, SO_KEEPALIVE, &keepalive, sizeof(keepalive));
      
// //       /* ========================================================================= */


// //       // 尝试连接服务端
// //       err = connect(tcp_client_sock, (struct sockaddr *)&dest_addr, sizeof(dest_addr));
// //       if (err == 0)
// //       {
// //         tcp_is_connected = 1; // 连接成功
// //       }
// //       else
// //       {
// //         // 连不上，直接进入下一次 while 循环，依靠开头的 close 清理
// //         osDelay(2000); 
// //       }
// //     }
// //     else
// //     {
// //       // 【安全检查】：防止 socket 无效时传入 select 导致 MCU 死机
// //       if (tcp_client_sock < 0) {
// //           tcp_is_connected = 0;
// //           continue;
// //       }

// //       FD_ZERO(&readset);
// //       FD_SET(tcp_client_sock, &readset);
// //       tv.tv_sec = 0;
// //       tv.tv_usec = 500000; // 500ms 超时

// //       int ret = select(tcp_client_sock + 1, &readset, NULL, NULL, &tv);
      
// //       // 注意：这 500ms 内，ADC 任务可能已经把 tcp_is_connected 改成 0 了
// //       // 但是没关系，下一轮 while 循环就会捕捉到并进入清理逻辑

// //       if (ret > 0) 
// //       {
// //         // 收到数据，或者是服务端主动断开
// //         int len = recv(tcp_client_sock, rx_buffer, sizeof(rx_buffer) - 1, 0);
// //         if (len <= 0)
// //         {
// //           tcp_is_connected = 0; // 服务端关闭了脚本
// //         }
// //       }
// //       else if (ret < 0) 
// //       {
// //         // select 自身报错（底层严重断连）
// //         tcp_is_connected = 0; 
// //       }
// //       // 如果 ret == 0，说明只是超时没收到数据，正常现象，继续循环即可
// //     }
// //   }
// // }

// // // static void StartTcpSendTask(void *argument)
// // // {
// // //   const char *tx_data = "Hello Server!\r\n";

// // //   (void)argument;

// // //   while (1)
// // //   {
// // //     if ((tcp_is_connected == 1) && (tcp_client_sock >= 0))
// // //     {
// // //       int err = send(tcp_client_sock, tx_data, strlen(tx_data), 0);
// // //       if (err < 0)
// // //       {
// // //         osDelay(500);
// // //       }
// // //     }

// // //     osDelay(2000);
// // //   }
// // // }

// // // void vADC_Task(void *argument)
// // // {
// // //     static int32_t linear_batch[BATCH_SIZE]; 
// // //     //uint32_t batch_count = 0;
// // //     (void)argument;
    
// // //     // log_puts("ADC Task Started - 1k SPS RingBuffer Test\r\n"); // 注释掉！

// // //     // 1. 锁定通道 1
// // //     ADS1256_SetChannal(1);
// // //     osDelay(5); // 多给一点稳定时间
    
// // //     // 2. 同步并唤醒，使通道切换生效
// // //     ADS1256_WriteCmd(CMD_SYNC);
// // //     delay_us(5);
// // //     ADS1256_WriteCmd(CMD_WAKEUP);
// // //     delay_us(5);
    
// // //     // --- 关键清理步骤 ---
// // //     // 在开启中断前，强制清空环形缓冲区的指针，防止有脏数据
// // //     rb_head = 0;
// // //     rb_tail = 0;
// // //     // 清除可能堆积的任务标志位
// // //     osThreadFlagsClear(0x01); 
    
// // //     // 3. 开启外部中断
// // //     ADS1256_StartScan(); 

// // //     // 4. 下达连续读模式指令
// // //     ADS1256_Start_RDATAC();

// // //     for(;;)
// // //     {
// // //         // 1. 等待至少 BATCH_SIZE (1024) 个点就绪的信号
// // //         osThreadFlagsWait(0x01, osFlagsWaitAny, osWaitForever);
        
// // //         // 2. 从环形缓冲区“拉直”数据
// // //         for (int i = 0; i < BATCH_SIZE; i++)
// // //         {
// // //             linear_batch[i] = RingBuffer[rb_tail & RB_MASK];
// // //             rb_tail++;
// // //         }
        
// // //         // 3. 触发阻塞式串口发送 (替代了原本的等待状态和 DMA 发送)
// // //         // 参数4: 超时时间。这里设为 HAL_MAX_DELAY 确保大数据包能完全发完
// // //         HAL_UART_Transmit(&huart1, (uint8_t*)linear_batch, BATCH_SIZE * 4, HAL_MAX_DELAY);
// // //     }
// // // }

// // void vADC_Task(void *argument)
// // {
// //     static int32_t linear_batch[BATCH_SIZE]; 
// //     (void)argument;
    
// //     ADS1256_SetChannal(1);
// //     osDelay(5); 
// //     ADS1256_WriteCmd(CMD_SYNC);
// //     delay_us(5);
// //     ADS1256_WriteCmd(CMD_WAKEUP);
// //     delay_us(5);
    
// //     rb_head = 0;
// //     rb_tail = 0;
// //     osThreadFlagsClear(0x01); 
    
// //     ADS1256_StartScan(); 
// //     ADS1256_Start_RDATAC();

// //     for(;;)
// //     {
// //         // 阻塞等待积攒够 1024 个点
// //         osThreadFlagsWait(0x01, osFlagsWaitAny, osWaitForever);
        
// //         // 只要环形缓冲区里还有 >= BATCH_SIZE 的数据，就一直取
// //         // 这个 while 循环可以防止网络短暂卡顿导致的 RB 堆积问题
// //         while ((rb_head - rb_tail) >= BATCH_SIZE)
// //         {
// //             for (int i = 0; i < BATCH_SIZE; i++)
// //             {
// //                 linear_batch[i] = RingBuffer[rb_tail & RB_MASK];
// //                 rb_tail++;
// //             }
            
// //             if ((tcp_is_connected == 1) && (tcp_client_sock >= 0))
// //             {
// //                 // 发送 4096 字节 (1024 * 4)
// //                 int bytes_sent = send(tcp_client_sock, (uint8_t*)linear_batch, BATCH_SIZE * 4, 0);
                
// //                 if (bytes_sent < 0)
// //                 {
// //                     // send 返回 < 0 表示连接断开或严重错误。
// //                     // 此时直接 break 放弃当前循环，防止死锁。
// //                     // 未消费的数据会在下一次连接成功时清空或继续发送。
// //                     tcp_is_connected = 0;

// //                     break; 
// //                 }
// //             }
// //         }
// //     }
// // }

// #include "user_task.h"

// #include "cmsis_os.h"
// #include "lwip/sockets.h"

// #include <stdint.h>
// #include <string.h>
// #include "spi.h"
// #include "usart.h"

// #define DEST_IP_ADDR "192.168.1.5"
// #define DEST_PORT    8080

// #define BATCH_SIZE 1024
// #define RB_SIZE 8192 
// #define RB_MASK (RB_SIZE - 1)

// extern void MX_GPIO_Init(void);
// extern void MX_DMA_Init(void);
// extern void MX_USART1_UART_Init(void);
// extern void MX_SPI1_Init(void);

// extern void ADS1256_ContinuousRead(uint8_t channel);
// extern void ADS1256_StartScan(void);
// extern int32_t AdcNow[8];
// extern int32_t RingBuffer[];
// extern volatile uint32_t rb_head;
// extern volatile uint32_t rb_tail;

// /* ========================================================================= *
//  * 全局变量与句柄定义
//  * ========================================================================= */
// // 唯一的 Socket 句柄，仅限当前文件的任务内部使用，彻底杜绝跨任务死锁
// static int tcp_client_sock = -1;

// osThreadId_t ADC_TaskHandle;                    
// const osThreadAttr_t ADC_Task_attributes = {    
//     .name = "ADC_Task",
//     .stack_size = 256 * 4,  // 稍微增大栈空间，以支持子函数的嵌套调用
//     .priority = osPriorityNormal,
// };

// /* ========================================================================= *
//  * 私有函数声明
//  * ========================================================================= */
// static void vADC_Task(void *argument);
// static void ADC_Hardware_Init(void);
// static int  TCP_TryConnect(void);
// static void TCP_Disconnect(void);
// static int  TCP_SendADCData(void);

// /* ========================================================================= *
//  * 任务初始化入口
//  * ========================================================================= */
// void User_TaskInit(void)
// {
//     // 废弃了 tcpCoreTask，我们只需要这一个大一统的调度任务！
//     ADC_TaskHandle = osThreadNew(vADC_Task, NULL, &ADC_Task_attributes);
// }

// /* ========================================================================= *
//  * 模块 1：ADC 硬件初始化
//  * ========================================================================= */
// static void ADC_Hardware_Init(void)
// {
//     ADS1256_SetChannal(1);
//     osDelay(5); 
//     ADS1256_WriteCmd(CMD_SYNC);
//     delay_us(5);
//     ADS1256_WriteCmd(CMD_WAKEUP);
//     delay_us(5);
    
//     // 清理缓冲区指针和标志位，防止有脏数据
//     rb_head = 0;
//     rb_tail = 0;
//     osThreadFlagsClear(0x01); 
    
//     // 启动外部中断和连续读模式
//     ADS1256_StartScan(); 
//     ADS1256_Start_RDATAC();
// }

// /* ========================================================================= *
//  * 模块 2：TCP 连接管理
//  * 返回值: 1 成功，0 失败
//  * ========================================================================= */
// static int TCP_TryConnect(void)
// {
//     struct sockaddr_in dest_addr;
//     int err;

//     // 容错：如果旧 Socket 没关干净，先关掉
//     if (tcp_client_sock >= 0) {
//         TCP_Disconnect();
//     }

//     dest_addr.sin_addr.s_addr = inet_addr(DEST_IP_ADDR);
//     dest_addr.sin_family = AF_INET;
//     dest_addr.sin_port = htons(DEST_PORT);

//     tcp_client_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_IP);
//     if (tcp_client_sock < 0) {
//         return 0; // 创建 Socket 失败
//     }

//     // 1. 设置发送超时 (SO_SNDTIMEO)：防止物理拔网线后 send() 永久卡死
//     struct timeval timeout;
//     timeout.tv_sec = 1;
//     timeout.tv_usec = 0;
//     setsockopt(tcp_client_sock, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

//     // 2. 开启 TCP Keep-Alive 保活探测 (可选增强)
//     int keepalive = 1;
//     setsockopt(tcp_client_sock, SOL_SOCKET, SO_KEEPALIVE, &keepalive, sizeof(keepalive));

//     // 3. 尝试连接 Python 服务端
//     err = connect(tcp_client_sock, (struct sockaddr *)&dest_addr, sizeof(dest_addr));
//     if (err != 0) {
//         TCP_Disconnect(); // 连不上直接回收资源
//         return 0;
//     }

//     return 1; // 连接成功
// }

// /* ========================================================================= *
//  * 模块 3：TCP 断开与清理
//  * ========================================================================= */
// static void TCP_Disconnect(void)
// {
//     if (tcp_client_sock >= 0) {
//         shutdown(tcp_client_sock, SHUT_RDWR);
//         close(tcp_client_sock);
//         tcp_client_sock = -1;
//         osDelay(1000);
//     }
    
//     // 【防积压核心】：断网期间清空堆积的数据
//     // 这样重连后发给电脑的第一包数据永远是最新的实时波形，不会塞满历史垃圾数据
//     rb_tail = rb_head;
//     osThreadFlagsClear(0x01);
// }

// /* ========================================================================= *
//  * 模块 4：提取并发送 ADC 数据
//  * 返回值: 1 发送成功，0 发生网络错误导致断开
//  * ========================================================================= */
// static int TCP_SendADCData(void)
// {
//     static int32_t linear_batch[BATCH_SIZE]; 
//     int bytes_sent;

//     // 只要环形缓冲区里还有 >= BATCH_SIZE 的数据，就一直取
//     while ((rb_head - rb_tail) >= BATCH_SIZE)
//     {
//         for (int i = 0; i < BATCH_SIZE; i++)
//         {
//             linear_batch[i] = RingBuffer[rb_tail & RB_MASK];
//             rb_tail++;
//         }
        
//         // 1. 阻塞发送数据
//         bytes_sent = send(tcp_client_sock, (uint8_t*)linear_batch, BATCH_SIZE * 4, 0);
        
//         if (bytes_sent < 0) {
//             return 0; // 发送报错，通知断网
//         }

//         // 【关键修复 3】：主动探查电脑端是否“主动挂断”
//         // 使用 MSG_DONTWAIT（非阻塞模式）去摸一下接收通道。
//         // 因为是非阻塞，它只需要 1 微秒就会返回，绝不影响 ADC 发送的实时性。
//         char dummy;
//         int check = recv(tcp_client_sock, &dummy, 1, MSG_DONTWAIT);
        
//         // 在 TCP Socket 规范里，如果 recv 返回 0，100% 代表对方点击了断开/关闭连接！
//         if (check == 0) {
//             return 0; // 瞬间察觉被挂断，立刻通知主循环进入清理重连！
//         }
//     }
    
//     return 1; // 发送成功
// }
// /* ========================================================================= *
//  * 核心调度器：ADC 主任务
//  * ========================================================================= */
// static void vADC_Task(void *argument)
// {
//     (void)argument;
    
//     // 第一步：只在开机时执行一次硬件初始化
//     ADC_Hardware_Init();

//     for(;;)
//     {
//         // 第二步：检查网络状态。如果没连上，就反复死磕重连。
//         if (tcp_client_sock < 0)
//         {
//             if (TCP_TryConnect() == 0) {
//                 osDelay(1000); // 连不上就休息 1 秒再试，防止 CPU 占满
//                 continue;      // 直接跳回 for 循环开头重新连
//             }
//         }

//         // 第三步：既然连上了，就等外部中断采集够数据。
//         // 设置 2000ms 超时，防止极端情况下一直不来中断导致任务死锁。
//         osThreadFlagsWait(0x01, osFlagsWaitAny, 2000);
        
//         // 第四步：数据已就绪，调用发送模块。
//         if (TCP_SendADCData() == 0)
//         {
//             // 如果返回 0，说明发到一半网络断了。立刻调用清理程序！
//             TCP_Disconnect();
//         }
//     }
// }



#include "user_task.h"
#include "cmsis_os.h"
#include "lwip/sockets.h"
#include <stdint.h>
#include <string.h>
#include "spi.h"
#include "usart.h"

#define DEST_IP_ADDR "192.168.1.5"
#define DEST_PORT    8080

#define BATCH_SIZE 1024
#define RB_SIZE 8192 
#define RB_MASK (RB_SIZE - 1)

extern void MX_GPIO_Init(void);
extern void MX_DMA_Init(void);
extern void MX_USART1_UART_Init(void);
extern void MX_SPI1_Init(void);

extern void ADS1256_SetChannal(uint8_t channel);
extern void ADS1256_WriteCmd(uint8_t cmd);
extern void ADS1256_StartScan(void);
extern void ADS1256_Start_RDATAC(void);
extern void delay_us(uint32_t us);

#ifndef CMD_SYNC
#define CMD_SYNC   0xFC
#define CMD_WAKEUP 0x00
#endif

extern int32_t AdcNow[8];
extern int32_t RingBuffer[];
extern volatile uint32_t rb_head;
extern volatile uint32_t rb_tail;

/* ========================================================================= */
static int tcp_client_sock = -1;

osThreadId_t ADC_TaskHandle;                    
const osThreadAttr_t ADC_Task_attributes = {    
    .name = "ADC_Task",
    .stack_size = 256 * 4,  
    .priority = osPriorityNormal, // ADC任务优先级稍高，绝不能错过中断
};

osThreadId_t TCP_TaskHandle;                    
const osThreadAttr_t TCP_Task_attributes = {    
    .name = "TCP_Task",
    .stack_size = 512 * 4,  
    .priority = osPriorityNormal,      // 网络任务优先级正常
};

static void vADC_Task(void *argument);
static void vTCP_Task(void *argument);
static void ADC_Hardware_Init(void);

void User_TaskInit(void)
{
    ADC_TaskHandle = osThreadNew(vADC_Task, NULL, &ADC_Task_attributes);
    TCP_TaskHandle = osThreadNew(vTCP_Task, NULL, &TCP_Task_attributes);
}

static void ADC_Hardware_Init(void)
{
    ADS1256_SetChannal(1);
    osDelay(5); 
    ADS1256_WriteCmd(CMD_SYNC);
    delay_us(5);
    ADS1256_WriteCmd(CMD_WAKEUP);
    delay_us(5);
    
    rb_head = 0;
    rb_tail = 0;
    osThreadFlagsClear(0x01); 
    
    ADS1256_StartScan(); 
    ADS1256_Start_RDATAC();
}

/* ========================================================================= *
 * 🔵 生产者：ADC 任务
 * 职责：仅负责唤醒与清标志，实际数据由外部中断 (EXTI) 塞入 RingBuffer
 * ========================================================================= */

static void vADC_Task(void *argument)
{
    (void)argument;
    ADC_Hardware_Init();

    for(;;)
    {
        // 1. 阻塞等待 EXTI 中断的信号（来 1 个数据唤醒 1 次）
        osThreadFlagsWait(0x01, osFlagsWaitAny, osWaitForever);
        
        // 2. 此时处于【任务上下文】，可以安全地调用 HAL 阻塞库！
        // 哪怕 SPI 稍微卡了一下，FreeRTOS 也可以安全地切去处理以太网，不会死机。
        RingBuffer[rb_head & RB_MASK] = ADS1256_ReadData_RDATAC_Fast();
        rb_head++;
        
        // （注意：你不需要在这里管 1024 的事情。因为在另一个 TCP_Task 里，
        // 我们已经写了 if ((rb_head - rb_tail) >= 1024) 的自动判定逻辑，它攒够了自己会发的。）
    }
}
/* ========================================================================= *
 * 🟢 消费者：TCP 任务 (防错位完整发送机制)
 * ========================================================================= */
static void vTCP_Task(void *argument)
{
    (void)argument;
    struct sockaddr_in dest_addr;
    static int32_t linear_batch[BATCH_SIZE]; 
    
    dest_addr.sin_addr.s_addr = inet_addr(DEST_IP_ADDR);
    dest_addr.sin_family = AF_INET;
    dest_addr.sin_port = htons(DEST_PORT);

    for(;;)
    {
        // ---------------------------------------------------------
        // 1. 断线重连逻辑
        // ---------------------------------------------------------
        if (tcp_client_sock < 0)
        {
            tcp_client_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_IP);
            if (tcp_client_sock < 0) {
                osDelay(1000);
                continue;
            }

            // 设置 2 秒超时，防止发不出去卡死
            struct timeval timeout;
            timeout.tv_sec = 2; 
            timeout.tv_usec = 0;
            setsockopt(tcp_client_sock, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

            if (connect(tcp_client_sock, (struct sockaddr *)&dest_addr, sizeof(dest_addr)) != 0) {
                close(tcp_client_sock);
                tcp_client_sock = -1;
                osDelay(1000); 
                continue;
            }

            // 【非常关键】：连上瞬间，清空旧数据，防止上位机接到底层堆积的垃圾
            rb_tail = rb_head;
        }

        // ---------------------------------------------------------
        // 2. 有数据 -> 强制完整发送
        // ---------------------------------------------------------
        if ((rb_head - rb_tail) >= BATCH_SIZE) 
        {
            // 提取 1024 个点
            for (int i = 0; i < BATCH_SIZE; i++) {
                linear_batch[i] = RingBuffer[rb_tail & RB_MASK];
                rb_tail++;
            }

            // 【核心修复】：循环发送，保证 4096 字节一个不少发完！杜绝错位产生 FF！
            uint8_t *send_ptr = (uint8_t*)linear_batch;
            int bytes_to_send = BATCH_SIZE * 4;
            int send_failed = 0;

            while (bytes_to_send > 0) 
            {
                int bytes_sent = send(tcp_client_sock, send_ptr, bytes_to_send, 0);
                
                if (bytes_sent <= 0) {
                    // 发送报错或超时，视为断开
                    send_failed = 1;
                    break;
                }
                
                // 指针推移，扣除已发送的数据
                send_ptr += bytes_sent;
                bytes_to_send -= bytes_sent;
            }

            if (send_failed) {
                close(tcp_client_sock);
                tcp_client_sock = -1;
                continue; 
            }
        }
        // ---------------------------------------------------------
        // 3. 没数据 -> 监听服务端是否断开，并主动休眠让出 CPU
        // ---------------------------------------------------------
        else 
        {
            fd_set readset;
            struct timeval tv;
            
            FD_ZERO(&readset);
            FD_SET(tcp_client_sock, &readset);
            tv.tv_sec = 0;
            tv.tv_usec = 10000; // 等待 10ms

            int ret = select(tcp_client_sock + 1, &readset, NULL, NULL, &tv);

            if (ret > 0 && FD_ISSET(tcp_client_sock, &readset)) 
            {
                // 如果可读，说明收到数据或者对面正常关掉了脚本
                char dummy;
                int len = recv(tcp_client_sock, &dummy, 1, MSG_DONTWAIT);
                if (len <= 0) {
                    close(tcp_client_sock);
                    tcp_client_sock = -1;
                }
            } 
            else if (ret < 0) 
            {
                // 网络异常断开
                close(tcp_client_sock);
                tcp_client_sock = -1;
            }
        }
    }
}