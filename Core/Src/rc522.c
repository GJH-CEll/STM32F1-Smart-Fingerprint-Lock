#include "rc522.h"
#include <string.h>

/*
 * RC522 on the custom PCB:
 *   CS   -> PB15
 *   SCK  -> PB14
 *   MOSI -> PB12
 *   MISO -> PB13
 *   RST  -> PA8
 *
 * The pin order does not match the STM32 SPI2 alternate-function mapping,
 * so software SPI is used.
 */

#define RC522_CS_LOW()    (GPIOB->BRR  = GPIO_PIN_15)
#define RC522_CS_HIGH()   (GPIOB->BSRR = GPIO_PIN_15)
#define RC522_SCK_LOW()   (GPIOB->BRR  = GPIO_PIN_14)
#define RC522_SCK_HIGH()  (GPIOB->BSRR = GPIO_PIN_14)
#define RC522_MOSI_LOW()  (GPIOB->BRR  = GPIO_PIN_12)
#define RC522_MOSI_HIGH() (GPIOB->BSRR = GPIO_PIN_12)
#define RC522_MISO_READ() ((GPIOB->IDR & GPIO_PIN_13) != 0U)

#define RC522_RST_LOW()   (GPIOA->BRR  = GPIO_PIN_8)
#define RC522_RST_HIGH()  (GPIOA->BSRR = GPIO_PIN_8)

/* RC522 registers */
#define CommandReg        0x01
#define ComIEnReg         0x02
#define ComIrqReg         0x04
#define ErrorReg          0x06
#define FIFODataReg       0x09
#define FIFOLevelReg      0x0A
#define ControlReg        0x0C
#define BitFramingReg     0x0D
#define CollReg           0x0E
#define ModeReg           0x11
#define TxControlReg      0x14
#define TxASKReg          0x15
#define TModeReg          0x2A
#define TPrescalerReg     0x2B
#define TReloadRegH       0x2C
#define TReloadRegL       0x2D
#define VersionReg        0x37

/* RC522 commands */
#define PCD_IDLE          0x00
#define PCD_TRANSCEIVE    0x0C
#define PCD_RESETPHASE    0x0F

/* PICC commands */
#define PICC_REQIDL       0x26
#define PICC_ANTICOLL     0x93
#define PICC_SELECTTAG    0x93
#define PICC_HALT         0x50

#define MI_OK             0
#define MI_NOTAGERR       1
#define MI_ERR            2

static void RC522_Delay(void)
{
  for (volatile uint8_t i = 0; i < 2; i++)
  {
    __NOP();
  }
}

static uint8_t SPI_Transfer(uint8_t data)
{
  uint8_t rx = 0;

  for (uint8_t i = 0; i < 8; i++)
  {
    if (data & 0x80U)
    {
      RC522_MOSI_HIGH();
    }
    else
    {
      RC522_MOSI_LOW();
    }

    RC522_Delay();
    RC522_SCK_HIGH();
    RC522_Delay();

    rx <<= 1;
    if (RC522_MISO_READ())
    {
      rx |= 1U;
    }

    RC522_SCK_LOW();
    RC522_Delay();
    data <<= 1;
  }

  return rx;
}

static void RC522_WriteReg(uint8_t reg, uint8_t value)
{
  RC522_CS_LOW();
  SPI_Transfer((uint8_t)((reg << 1) & 0x7EU));
  SPI_Transfer(value);
  RC522_CS_HIGH();
}

static uint8_t RC522_ReadReg(uint8_t reg)
{
  uint8_t value;

  RC522_CS_LOW();
  SPI_Transfer((uint8_t)(((reg << 1) & 0x7EU) | 0x01U));
  value = SPI_Transfer(0x00);
  RC522_CS_HIGH();

  return value;
}

static void RC522_SetBitMask(uint8_t reg, uint8_t mask)
{
  RC522_WriteReg(reg, (uint8_t)(RC522_ReadReg(reg) | mask));
}

static void RC522_ClearBitMask(uint8_t reg, uint8_t mask)
{
  RC522_WriteReg(reg, (uint8_t)(RC522_ReadReg(reg) & (uint8_t)~mask));
}

static void RC522_AntennaOn(void)
{
  uint8_t value = RC522_ReadReg(TxControlReg);

  if ((value & 0x03U) != 0x03U)
  {
    RC522_WriteReg(TxControlReg, (uint8_t)(value | 0x03U));
  }
}

static uint8_t RC522_ToCard(uint8_t command,
                            uint8_t *sendData,
                            uint8_t sendLen,
                            uint8_t *backData,
                            uint16_t *backBits)
{
  uint8_t status = MI_ERR;
  uint8_t irqEn = 0x00;
  uint8_t waitIRq = 0x00;
  uint8_t lastBits;
  uint8_t n;
  uint16_t i;

  if (command == PCD_TRANSCEIVE)
  {
    irqEn = 0x12;
    waitIRq = 0x10;
  }

  RC522_WriteReg(CommandReg, PCD_IDLE);
  RC522_WriteReg(ComIEnReg, (uint8_t)(irqEn | 0x80U));
  RC522_ClearBitMask(ComIrqReg, 0x80U);
  RC522_SetBitMask(FIFOLevelReg, 0x80U);

  for (i = 0; i < sendLen; i++)
  {
    RC522_WriteReg(FIFODataReg, sendData[i]);
  }

  RC522_WriteReg(CommandReg, command);

  if (command == PCD_TRANSCEIVE)
  {
    RC522_SetBitMask(BitFramingReg, 0x80U);
  }

  i = 2000;
  do
  {
    n = RC522_ReadReg(ComIrqReg);
    i--;
  } while ((i != 0) && !(n & 0x01U) && !(n & waitIRq));

  RC522_ClearBitMask(BitFramingReg, 0x80U);

  if (i != 0)
  {
    if (!(RC522_ReadReg(ErrorReg) & 0x1BU))
    {
      status = MI_OK;

      if (n & irqEn & 0x01U)
      {
        status = MI_NOTAGERR;
      }

      if (command == PCD_TRANSCEIVE)
      {
        n = RC522_ReadReg(FIFOLevelReg);
        lastBits = (uint8_t)(RC522_ReadReg(ControlReg) & 0x07U);

        if (lastBits)
        {
          *backBits = (uint16_t)((n - 1U) * 8U + lastBits);
        }
        else
        {
          *backBits = (uint16_t)(n * 8U);
        }

        if (n == 0)
        {
          n = 1;
        }
        if (n > 16)
        {
          n = 16;
        }

        for (i = 0; i < n; i++)
        {
          backData[i] = RC522_ReadReg(FIFODataReg);
        }
      }
    }
    else
    {
      status = MI_ERR;
    }
  }

  return status;
}

static uint8_t RC522_Request(uint8_t reqMode, uint8_t *tagType)
{
  uint8_t status;
  uint16_t backBits;

  RC522_WriteReg(BitFramingReg, 0x07U);
  tagType[0] = reqMode;

  status = RC522_ToCard(PCD_TRANSCEIVE, tagType, 1, tagType, &backBits);

  if ((status != MI_OK) || (backBits != 0x10U))
  {
    status = MI_ERR;
  }

  return status;
}

static uint8_t RC522_Anticoll(uint8_t *serNum)
{
  uint8_t status;
  uint8_t i;
  uint8_t bcc;
  uint16_t unLen;

  RC522_WriteReg(BitFramingReg, 0x00U);
  serNum[0] = PICC_ANTICOLL;
  serNum[1] = 0x20U;
  RC522_ClearBitMask(CollReg, 0x80U);

  status = RC522_ToCard(PCD_TRANSCEIVE, serNum, 2, serNum, &unLen);

  if (status == MI_OK)
  {
    bcc = 0;
    for (i = 0; i < 4; i++)
    {
      bcc ^= serNum[i];
    }

    if (bcc != serNum[4])
    {
      status = MI_ERR;
    }
  }

  return status;
}

static uint8_t RC522_SelectTag(uint8_t *serNum)
{
  uint8_t buf[9];
  uint8_t i;
  uint8_t status;
  uint16_t unLen;

  buf[0] = PICC_SELECTTAG;
  buf[1] = 0x70U;

  for (i = 0; i < 5; i++)
  {
    buf[i + 2] = serNum[i];
  }

  buf[7] = 0;
  for (i = 2; i < 7; i++)
  {
    buf[7] ^= buf[i];
  }

  status = RC522_ToCard(PCD_TRANSCEIVE, buf, 9, buf, &unLen);

  return status;
}

static void RC522_Halt(void)
{
  uint8_t buf[4];
  uint16_t unLen;

  buf[0] = PICC_HALT;
  buf[1] = 0x00U;
  RC522_ToCard(PCD_TRANSCEIVE, buf, 2, buf, &unLen);
}

uint8_t RC522_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  uint8_t version;

  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  RC522_CS_HIGH();
  RC522_SCK_LOW();
  RC522_MOSI_LOW();
  RC522_RST_HIGH();

  GPIO_InitStruct.Pin = GPIO_PIN_12 | GPIO_PIN_14 | GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  RC522_RST_LOW();
  HAL_Delay(10);
  RC522_RST_HIGH();
  HAL_Delay(50);

  RC522_WriteReg(CommandReg, PCD_RESETPHASE);
  HAL_Delay(50);

  RC522_WriteReg(TModeReg, 0x8DU);
  RC522_WriteReg(TPrescalerReg, 0x3EU);
  RC522_WriteReg(TReloadRegL, 30);
  RC522_WriteReg(TReloadRegH, 0);
  RC522_WriteReg(TxASKReg, 0x40U);
  RC522_WriteReg(ModeReg, 0x3DU);
  RC522_AntennaOn();

  version = RC522_ReadReg(VersionReg);

  return ((version == 0x91U) || (version == 0x92U)) ? 1U : 0U;
}

uint8_t RC522_ReadCardUID(uint8_t *uid, uint8_t *uid_len)
{
  uint8_t tagType[2];
  uint8_t serNum[5];
  uint8_t i;

  if (RC522_Request(PICC_REQIDL, tagType) != MI_OK)
  {
    return 0;
  }

  if (RC522_Anticoll(serNum) != MI_OK)
  {
    return 0;
  }

  if (RC522_SelectTag(serNum) != MI_OK)
  {
    return 0;
  }

  for (i = 0; i < 4; i++)
  {
    uid[i] = serNum[i];
  }
  *uid_len = 4;

  RC522_Halt();
  return 1;
}
