#include "user_task.h"

#include "cmsis_os.h"
#include "lwip/sockets.h"

#include <stdint.h>
#include <string.h>

#define DEST_IP_ADDR "192.168.1.5"
#define DEST_PORT    8080

static volatile int tcp_client_sock = -1;
static volatile uint8_t tcp_is_connected = 0;

static osThreadId_t tcpCoreTaskHandle;
static const osThreadAttr_t tcpCoreTask_attributes = {
  .name = "tcpCoreTask",
  .stack_size = 1024 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

static osThreadId_t tcpSendTaskHandle;
static const osThreadAttr_t tcpSendTask_attributes = {
  .name = "tcpSendTask",
  .stack_size = 512 * 4,
  .priority = (osPriority_t) osPriorityNormal,
};

static void StartTcpCoreTask(void *argument);
static void StartTcpSendTask(void *argument);

void User_TaskInit(void)
{
  tcpCoreTaskHandle = osThreadNew(StartTcpCoreTask, NULL, &tcpCoreTask_attributes);
  tcpSendTaskHandle = osThreadNew(StartTcpSendTask, NULL, &tcpSendTask_attributes);
}

static void StartTcpCoreTask(void *argument)
{
  struct sockaddr_in dest_addr;
  char rx_buffer[128];
  int err;

  (void)argument;

  osDelay(3000);

  while (1)
  {
    if (tcp_is_connected == 0)
    {
      dest_addr.sin_addr.s_addr = inet_addr(DEST_IP_ADDR);
      dest_addr.sin_family = AF_INET;
      dest_addr.sin_port = htons(DEST_PORT);

      tcp_client_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_IP);
      if (tcp_client_sock < 0)
      {
        osDelay(1000);
        continue;
      }

      err = connect(tcp_client_sock, (struct sockaddr *)&dest_addr, sizeof(dest_addr));
      if (err == 0)
      {
        tcp_is_connected = 1;
      }
      else
      {
        close(tcp_client_sock);
        tcp_client_sock = -1;
        osDelay(2000);
      }
    }
    else
    {
      int len = recv(tcp_client_sock, rx_buffer, sizeof(rx_buffer) - 1, 0);

      if (len > 0)
      {
        rx_buffer[len] = '\0';
      }
      else
      {
        tcp_is_connected = 0;
        close(tcp_client_sock);
        tcp_client_sock = -1;
        osDelay(1000);
      }
    }
  }
}

static void StartTcpSendTask(void *argument)
{
  const char *tx_data = "Hello Server!\r\n";

  (void)argument;

  while (1)
  {
    if ((tcp_is_connected == 1) && (tcp_client_sock >= 0))
    {
      int err = send(tcp_client_sock, tx_data, strlen(tx_data), 0);
      if (err < 0)
      {
        osDelay(500);
      }
    }

    osDelay(2000);
  }
}
