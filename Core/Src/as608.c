#include "as608.h"
#include <string.h>

/*
 * AS608 fingerprint module, protocol ported from the reference project.
 * PCB wiring:
 *   VCC -> 3.3V
 *   TX  -> PA3 / USART2_RX
 *   RX  -> PA2 / USART2_TX
 *   GND -> GND
 *   WAK -> PA1
 *   VT  -> 3.3V
 *
 * USART2: 57600 8N1.
 */

#define AS608_RX_LEN        64U
#define AS608_UART_BAUD     57600U

uint32_t AS608Addr = 0xFFFFFFFFU;
SysPara AS608Para;
uint16_t ValidN;

static UART_HandleTypeDef huart2;
static volatile uint8_t as608_rx_buf[AS608_RX_LEN];
static volatile uint16_t as608_rx_len;

static void AS608_ResetRx(void)
{
  as608_rx_len = 0;
}

static void AS608_RxByte(uint8_t ch)
{
  if (as608_rx_len < AS608_RX_LEN)
  {
    as608_rx_buf[as608_rx_len++] = ch;
  }
  else
  {
    as608_rx_len = 0;
  }
}

void USART2_IRQHandler(void)
{
  uint32_t status = USART2->SR;

  if (status & (USART_SR_RXNE | USART_SR_ORE))
  {
    uint8_t ch = (uint8_t)(USART2->DR & 0xFFU);

    if (status & USART_SR_RXNE)
    {
      AS608_RxByte(ch);
    }
  }
}

static void MYUSART_SendData(uint8_t data)
{
  while ((USART2->SR & USART_SR_TXE) == 0)
  {
  }
  USART2->DR = data;
}

static void SendHead(void)
{
  MYUSART_SendData(0xEF);
  MYUSART_SendData(0x01);
}

static void SendAddr(void)
{
  MYUSART_SendData((uint8_t)(AS608Addr >> 24));
  MYUSART_SendData((uint8_t)(AS608Addr >> 16));
  MYUSART_SendData((uint8_t)(AS608Addr >> 8));
  MYUSART_SendData((uint8_t)(AS608Addr));
}

static void SendFlag(uint8_t flag)
{
  MYUSART_SendData(flag);
}

static void SendLength(uint16_t length)
{
  MYUSART_SendData((uint8_t)(length >> 8));
  MYUSART_SendData((uint8_t)length);
}

static void Sendcmd(uint8_t cmd)
{
  MYUSART_SendData(cmd);
}

static void SendCheck(uint16_t check)
{
  MYUSART_SendData((uint8_t)(check >> 8));
  MYUSART_SendData((uint8_t)check);
}

static uint8_t *AS608_JudgeStr(uint16_t waittime)
{
  uint32_t start = HAL_GetTick();
  uint8_t header[7];

  header[0] = 0xEF;
  header[1] = 0x01;
  header[2] = (uint8_t)(AS608Addr >> 24);
  header[3] = (uint8_t)(AS608Addr >> 16);
  header[4] = (uint8_t)(AS608Addr >> 8);
  header[5] = (uint8_t)(AS608Addr);
  header[6] = 0x07;

  AS608_ResetRx();

  while ((HAL_GetTick() - start) < waittime)
  {
    uint16_t len = as608_rx_len;

    for (uint16_t i = 0; (i + 11U) <= len; i++)
    {
      if ((as608_rx_buf[i] == header[0]) &&
          (as608_rx_buf[i + 1U] == header[1]) &&
          (as608_rx_buf[i + 2U] == header[2]) &&
          (as608_rx_buf[i + 3U] == header[3]) &&
          (as608_rx_buf[i + 4U] == header[4]) &&
          (as608_rx_buf[i + 5U] == header[5]) &&
          (as608_rx_buf[i + 6U] == header[6]))
      {
        uint16_t payload_len = (uint16_t)((as608_rx_buf[i + 7U] << 8) | as608_rx_buf[i + 8U]);
        /* AS608 length field includes the confirmation code, data and checksum. */
        uint16_t total_len = (uint16_t)(9U + payload_len);

        if ((i + total_len) <= len)
        {
          return (uint8_t *)&as608_rx_buf[i];
        }
      }
    }

    HAL_Delay(1);
  }

  return 0;
}

void AS608_StaGPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();

  GPIO_InitStruct.Pin = GPIO_PIN_1;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

uint8_t AS608_IsFingerPresent(void)
{
  return (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_1) == GPIO_PIN_SET) ? 1U : 0U;
}

static void AS608_UART_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_USART2_CLK_ENABLE();

  /* PA2 = USART2_TX */
  GPIO_InitStruct.Pin = GPIO_PIN_2;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /* PA3 = USART2_RX */
  GPIO_InitStruct.Pin = GPIO_PIN_3;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  huart2.Instance = USART2;
  huart2.Init.BaudRate = AS608_UART_BAUD;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;

  HAL_UART_Init(&huart2);

  __HAL_UART_ENABLE_IT(&huart2, UART_IT_RXNE);

  HAL_NVIC_SetPriority(USART2_IRQn, 2, 0);
  HAL_NVIC_EnableIRQ(USART2_IRQn);
}

uint8_t PS_GetImage(void)
{
  uint16_t temp;
  uint8_t ensure;
  uint8_t *data;

  SendHead();
  SendAddr();
  SendFlag(0x01);
  SendLength(0x03);
  Sendcmd(0x01);
  temp = (uint16_t)(0x01 + 0x03 + 0x01);
  SendCheck(temp);

  data = AS608_JudgeStr(2000);
  ensure = data ? data[9] : 0xFF;

  return ensure;
}

uint8_t PS_GenChar(uint8_t BufferID)
{
  uint16_t temp;
  uint8_t ensure;
  uint8_t *data;

  SendHead();
  SendAddr();
  SendFlag(0x01);
  SendLength(0x04);
  Sendcmd(0x02);
  MYUSART_SendData(BufferID);
  temp = (uint16_t)(0x01 + 0x04 + 0x02 + BufferID);
  SendCheck(temp);

  data = AS608_JudgeStr(2000);
  ensure = data ? data[9] : 0xFF;

  return ensure;
}

uint8_t PS_Match(void)
{
  uint16_t temp;
  uint8_t ensure;
  uint8_t *data;

  SendHead();
  SendAddr();
  SendFlag(0x01);
  SendLength(0x03);
  Sendcmd(0x03);
  temp = (uint16_t)(0x01 + 0x03 + 0x03);
  SendCheck(temp);

  data = AS608_JudgeStr(2000);
  ensure = data ? data[9] : 0xFF;

  return ensure;
}

uint8_t PS_Search(uint8_t BufferID, uint16_t StartPage, uint16_t PageNum, SearchResult *p)
{
  uint16_t temp;
  uint8_t ensure;
  uint8_t *data;

  SendHead();
  SendAddr();
  SendFlag(0x01);
  SendLength(0x08);
  Sendcmd(0x04);
  MYUSART_SendData(BufferID);
  MYUSART_SendData((uint8_t)(StartPage >> 8));
  MYUSART_SendData((uint8_t)StartPage);
  MYUSART_SendData((uint8_t)(PageNum >> 8));
  MYUSART_SendData((uint8_t)PageNum);
  temp = (uint16_t)(0x01 + 0x08 + 0x04 + BufferID +
                    (StartPage >> 8) + (uint8_t)StartPage +
                    (PageNum >> 8) + (uint8_t)PageNum);
  SendCheck(temp);

  data = AS608_JudgeStr(2000);
  if (data)
  {
    ensure = data[9];
    p->pageID = (uint16_t)((data[10] << 8) + data[11]);
    p->mathscore = (uint16_t)((data[12] << 8) + data[13]);
  }
  else
  {
    ensure = 0xFF;
  }

  return ensure;
}

uint8_t PS_RegModel(void)
{
  uint16_t temp;
  uint8_t ensure;
  uint8_t *data;

  SendHead();
  SendAddr();
  SendFlag(0x01);
  SendLength(0x03);
  Sendcmd(0x05);
  temp = (uint16_t)(0x01 + 0x03 + 0x05);
  SendCheck(temp);

  data = AS608_JudgeStr(2000);
  ensure = data ? data[9] : 0xFF;

  return ensure;
}

uint8_t PS_StoreChar(uint8_t BufferID, uint16_t PageID)
{
  uint16_t temp;
  uint8_t ensure;
  uint8_t *data;

  SendHead();
  SendAddr();
  SendFlag(0x01);
  SendLength(0x06);
  Sendcmd(0x06);
  MYUSART_SendData(BufferID);
  MYUSART_SendData((uint8_t)(PageID >> 8));
  MYUSART_SendData((uint8_t)PageID);
  temp = (uint16_t)(0x01 + 0x06 + 0x06 + BufferID +
                    (PageID >> 8) + (uint8_t)PageID);
  SendCheck(temp);

  data = AS608_JudgeStr(2000);
  ensure = data ? data[9] : 0xFF;

  return ensure;
}

uint8_t PS_DeletChar(uint16_t PageID, uint16_t N)
{
  uint16_t temp;
  uint8_t ensure;
  uint8_t *data;

  SendHead();
  SendAddr();
  SendFlag(0x01);
  SendLength(0x07);
  Sendcmd(0x0C);
  MYUSART_SendData((uint8_t)(PageID >> 8));
  MYUSART_SendData((uint8_t)PageID);
  MYUSART_SendData((uint8_t)(N >> 8));
  MYUSART_SendData((uint8_t)N);
  temp = (uint16_t)(0x01 + 0x07 + 0x0C +
                    (PageID >> 8) + (uint8_t)PageID +
                    (N >> 8) + (uint8_t)N);
  SendCheck(temp);

  data = AS608_JudgeStr(2000);
  ensure = data ? data[9] : 0xFF;

  return ensure;
}

uint8_t PS_Empty(void)
{
  uint16_t temp;
  uint8_t ensure;
  uint8_t *data;

  SendHead();
  SendAddr();
  SendFlag(0x01);
  SendLength(0x03);
  Sendcmd(0x0D);
  temp = (uint16_t)(0x01 + 0x03 + 0x0D);
  SendCheck(temp);

  data = AS608_JudgeStr(2000);
  ensure = data ? data[9] : 0xFF;

  return ensure;
}

uint8_t PS_ReadSysPara(SysPara *p)
{
  uint16_t temp;
  uint8_t ensure;
  uint8_t *data;

  SendHead();
  SendAddr();
  SendFlag(0x01);
  SendLength(0x03);
  Sendcmd(0x0F);
  temp = (uint16_t)(0x01 + 0x03 + 0x0F);
  SendCheck(temp);

  data = AS608_JudgeStr(1000);
  if (data)
  {
    ensure = data[9];
    p->PS_max = (uint16_t)((data[14] << 8) + data[15]);
    p->PS_level = data[17];
    p->PS_addr = ((uint32_t)data[18] << 24) + ((uint32_t)data[19] << 16) +
                 ((uint32_t)data[20] << 8) + data[21];
    p->PS_size = data[23];
    p->PS_N = data[25];
  }
  else
  {
    ensure = 0xFF;
  }

  return ensure;
}

uint8_t PS_HighSpeedSearch(uint8_t BufferID, uint16_t StartPage, uint16_t PageNum, SearchResult *p)
{
  uint16_t temp;
  uint8_t ensure;
  uint8_t *data;

  SendHead();
  SendAddr();
  SendFlag(0x01);
  SendLength(0x08);
  Sendcmd(0x1B);
  MYUSART_SendData(BufferID);
  MYUSART_SendData((uint8_t)(StartPage >> 8));
  MYUSART_SendData((uint8_t)StartPage);
  MYUSART_SendData((uint8_t)(PageNum >> 8));
  MYUSART_SendData((uint8_t)PageNum);
  temp = (uint16_t)(0x01 + 0x08 + 0x1B + BufferID +
                    (StartPage >> 8) + (uint8_t)StartPage +
                    (PageNum >> 8) + (uint8_t)PageNum);
  SendCheck(temp);

  data = AS608_JudgeStr(2000);
  if (data)
  {
    ensure = data[9];
    p->pageID = (uint16_t)((data[10] << 8) + data[11]);
    p->mathscore = (uint16_t)((data[12] << 8) + data[13]);
  }
  else
  {
    ensure = 0xFF;
  }

  return ensure;
}

uint8_t PS_ValidTempleteNum(uint16_t *ValidN)
{
  uint16_t temp;
  uint8_t ensure;
  uint8_t *data;

  SendHead();
  SendAddr();
  SendFlag(0x01);
  SendLength(0x03);
  Sendcmd(0x1D);
  temp = (uint16_t)(0x01 + 0x03 + 0x1D);
  SendCheck(temp);

  data = AS608_JudgeStr(2000);
  if (data)
  {
    ensure = data[9];
    *ValidN = (uint16_t)((data[10] << 8) + data[11]);
  }
  else
  {
    ensure = 0xFF;
  }

  return ensure;
}

uint8_t PS_HandShake(uint32_t *PS_Addr)
{
  AS608_ResetRx();

  SendHead();
  SendAddr();
  MYUSART_SendData(0x01);
  MYUSART_SendData(0x00);
  MYUSART_SendData(0x00);

  HAL_Delay(200);

  if ((as608_rx_len >= 9U) &&
      (as608_rx_buf[0] == 0xEF) &&
      (as608_rx_buf[1] == 0x01) &&
      (as608_rx_buf[6] == 0x07))
  {
    *PS_Addr = ((uint32_t)as608_rx_buf[2] << 24) +
               ((uint32_t)as608_rx_buf[3] << 16) +
               ((uint32_t)as608_rx_buf[4] << 8) +
               as608_rx_buf[5];
    AS608_ResetRx();
    return 0;
  }

  AS608_ResetRx();
  return 1;
}

uint8_t AS608_Init(void)
{
  uint8_t i;

  AS608_StaGPIO_Init();
  AS608_UART_Init();

  AS608Addr = 0xFFFFFFFFU;

  for (i = 0; i < 3U; i++)
  {
    if (PS_HandShake(&AS608Addr) == 0)
    {
      break;
    }
    HAL_Delay(200);
  }

  if (i == 3U)
  {
    return 0;
  }

  AS608Para.PS_max = 300;
  AS608Para.PS_level = 3;
  AS608Para.PS_addr = AS608Addr;
  AS608Para.PS_size = 0;
  AS608Para.PS_N = 0;

  (void)PS_ReadSysPara(&AS608Para);
  (void)PS_ValidTempleteNum(&ValidN);

  return 1;
}

const char *EnsureMessage(uint8_t ensure)
{
  switch (ensure)
  {
    case 0x00: return "OK";
    case 0x01: return "PACKET ERR";
    case 0x02: return "NO FINGER";
    case 0x03: return "IMAGE FAIL";
    case 0x04: return "TOO LIGHT";
    case 0x05: return "TOO WET";
    case 0x06: return "TOO DIRTY";
    case 0x07: return "TOO FEW FEATURES";
    case 0x08: return "NO MATCH";
    case 0x09: return "NO MATCH";
    case 0x0A: return "MERGE FAIL";
    case 0x0B: return "BAD ID";
    case 0x10: return "DELETE FAIL";
    case 0x11: return "EMPTY FAIL";
    case 0x1F: return "FP LIBRARY FULL";
    case 0x20: return "BAD ADDRESS";
    default:   return "FP ERROR";
  }
}
