#include "oled.h"
#include "oledfont.h"
#include <string.h>

/*
 * 0.96 inch SSD1306 OLED, 128x64, software I2C.
 * SCL -> PB8, SDA -> PB9.
 * Driver adapted from the supplied STM32F103C8T6 IIC example.
 */

#define OLED_SCL_Clr()   (GPIOB->BRR  = GPIO_PIN_8)
#define OLED_SCL_Set()   (GPIOB->BSRR = GPIO_PIN_8)

#define OLED_SDA_Clr()   (GPIOB->BRR  = GPIO_PIN_9)
#define OLED_SDA_Set()   (GPIOB->BSRR = GPIO_PIN_9)

static uint8_t OLED_GRAM[128][8];

static void IIC_delay(void)
{
  uint8_t t = 3;
  while (t--)
  {
  }
}

static void I2C_Start(void)
{
  OLED_SDA_Set();
  OLED_SCL_Set();
  IIC_delay();
  OLED_SDA_Clr();
  IIC_delay();
  OLED_SCL_Clr();
  IIC_delay();
}

static void I2C_Stop(void)
{
  OLED_SDA_Clr();
  OLED_SCL_Set();
  IIC_delay();
  OLED_SDA_Set();
}

static void I2C_WaitAck(void)
{
  OLED_SDA_Set();
  IIC_delay();
  OLED_SCL_Set();
  IIC_delay();
  OLED_SCL_Clr();
  IIC_delay();
}

static void Send_Byte(uint8_t dat)
{
  uint8_t i;

  for (i = 0; i < 8; i++)
  {
    if (dat & 0x80)
    {
      OLED_SDA_Set();
    }
    else
    {
      OLED_SDA_Clr();
    }

    IIC_delay();
    OLED_SCL_Set();
    IIC_delay();
    OLED_SCL_Clr();
    dat <<= 1;
  }
}

static void OLED_WR_Byte(uint8_t dat, uint8_t mode)
{
  I2C_Start();
  Send_Byte(0x78);
  I2C_WaitAck();
  Send_Byte(mode ? 0x40 : 0x00);
  I2C_WaitAck();
  Send_Byte(dat);
  I2C_WaitAck();
  I2C_Stop();
}

void OLED_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOB_CLK_ENABLE();

  OLED_SCL_Set();
  OLED_SDA_Set();

  GPIO_InitStruct.Pin = GPIO_PIN_8 | GPIO_PIN_9;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  HAL_Delay(100);

  OLED_WR_Byte(0xAE, OLED_CMD);  /* display off */
  OLED_WR_Byte(0x00, OLED_CMD);  /* low column address */
  OLED_WR_Byte(0x10, OLED_CMD);  /* high column address */
  OLED_WR_Byte(0x40, OLED_CMD);  /* start line */
  OLED_WR_Byte(0x81, OLED_CMD);  /* contrast */
  OLED_WR_Byte(0xCF, OLED_CMD);
  OLED_WR_Byte(0xA1, OLED_CMD);  /* segment remap */
  OLED_WR_Byte(0xC8, OLED_CMD);  /* COM scan direction */
  OLED_WR_Byte(0xA6, OLED_CMD);  /* normal display */
  OLED_WR_Byte(0xA8, OLED_CMD);  /* multiplex ratio */
  OLED_WR_Byte(0x3F, OLED_CMD);
  OLED_WR_Byte(0xD3, OLED_CMD);  /* display offset */
  OLED_WR_Byte(0x00, OLED_CMD);
  OLED_WR_Byte(0xD5, OLED_CMD);  /* clock divide */
  OLED_WR_Byte(0x80, OLED_CMD);
  OLED_WR_Byte(0xD9, OLED_CMD);  /* pre-charge */
  OLED_WR_Byte(0xF1, OLED_CMD);
  OLED_WR_Byte(0xDA, OLED_CMD);  /* COM pins */
  OLED_WR_Byte(0x12, OLED_CMD);
  OLED_WR_Byte(0xDB, OLED_CMD);  /* VCOMH */
  OLED_WR_Byte(0x30, OLED_CMD);
  OLED_WR_Byte(0x20, OLED_CMD);  /* page addressing mode */
  OLED_WR_Byte(0x02, OLED_CMD);
  OLED_WR_Byte(0x8D, OLED_CMD);  /* charge pump */
  OLED_WR_Byte(0x14, OLED_CMD);

  OLED_Clear();
  OLED_WR_Byte(0xAF, OLED_CMD);  /* display on */
}

void OLED_Refresh(void)
{
  uint8_t i;
  uint8_t n;

  for (i = 0; i < 8; i++)
  {
    OLED_WR_Byte((uint8_t)(0xB0 + i), OLED_CMD);
    OLED_WR_Byte(0x00, OLED_CMD);
    OLED_WR_Byte(0x10, OLED_CMD);

    I2C_Start();
    Send_Byte(0x78);
    I2C_WaitAck();
    Send_Byte(0x40);
    I2C_WaitAck();

    for (n = 0; n < 128; n++)
    {
      Send_Byte(OLED_GRAM[n][i]);
      I2C_WaitAck();
    }

    I2C_Stop();
  }
}

void OLED_ClearBuffer(void)
{
  uint8_t i;
  uint8_t n;

  for (i = 0; i < 8; i++)
  {
    for (n = 0; n < 128; n++)
    {
      OLED_GRAM[n][i] = 0;
    }
  }
}

void OLED_Clear(void)
{
  OLED_ClearBuffer();
  OLED_Refresh();
}

void OLED_DrawPoint(uint8_t x, uint8_t y, uint8_t t)
{
  uint8_t i;
  uint8_t m;
  uint8_t n;

  if (x > 127 || y > 63)
  {
    return;
  }

  i = y / 8;
  m = y % 8;
  n = (uint8_t)(1U << m);

  if (t)
  {
    OLED_GRAM[x][i] |= n;
  }
  else
  {
    OLED_GRAM[x][i] = (uint8_t)~OLED_GRAM[x][i];
    OLED_GRAM[x][i] |= n;
    OLED_GRAM[x][i] = (uint8_t)~OLED_GRAM[x][i];
  }
}

void OLED_ShowChar(uint8_t x, uint8_t y, char chr, uint8_t size1, uint8_t mode)
{
  uint8_t i;
  uint8_t m;
  uint8_t temp;
  uint8_t size2;
  uint8_t chr1;
  uint8_t x0 = x;
  uint8_t y0 = y;

  if (size1 == 8)
  {
    size2 = 6;
  }
  else
  {
    size2 = (uint8_t)((size1 / 8 + ((size1 % 8) ? 1 : 0)) * (size1 / 2));
  }

  chr1 = (uint8_t)(chr - ' ');

  for (i = 0; i < size2; i++)
  {
    if (size1 == 8)
    {
      temp = asc2_0806[chr1][i];
    }
    else if (size1 == 16)
    {
      temp = asc2_1608[chr1][i];
    }
    else
    {
      return;
    }

    for (m = 0; m < 8; m++)
    {
      if (temp & 0x01)
      {
        OLED_DrawPoint(x, y, mode);
      }
      else
      {
        OLED_DrawPoint(x, y, (uint8_t)!mode);
      }

      temp >>= 1;
      y++;
    }

    x++;

    if ((size1 != 8) && ((x - x0) == size1 / 2))
    {
      x = x0;
      y0 = (uint8_t)(y0 + 8);
    }

    y = y0;
  }
}

void OLED_ShowString(uint8_t x, uint8_t y, const char *chr, uint8_t size1, uint8_t mode)
{
  while ((*chr >= ' ') && (*chr <= '~'))
  {
    OLED_ShowChar(x, y, *chr, size1, mode);

    if (size1 == 8)
    {
      x = (uint8_t)(x + 6);
    }
    else
    {
      x = (uint8_t)(x + size1 / 2);
    }

    chr++;
  }
}

void OLED_ShowStringCentered(uint8_t y, const char *str, uint8_t size1)
{
  uint16_t width;
  uint8_t x;

  if (size1 == 8)
  {
    width = (uint16_t)strlen(str) * 6U;
  }
  else
  {
    width = (uint16_t)strlen(str) * 8U;
  }

  x = (width >= 128U) ? 0U : (uint8_t)((128U - width) / 2U);
  OLED_ShowString(x, y, str, size1, OLED_DATA);
}
