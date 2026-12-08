#include "rc522.h"

/*
 * RC522 driver ported from the reference project:
 * https://gitee.com/turn-into-dust/stm32-f4-smart-fingerprint-lock
 *
 * PCB pins:
 *   CS   -> PB15
 *   SCK  -> PB14
 *   MOSI -> PB12
 *   MISO -> PB13
 *   RST  -> PA8
 */

#define MFRC522_CS(x)     ((x) ? (GPIOB->BSRR = GPIO_PIN_15) : (GPIOB->BRR = GPIO_PIN_15))
#define MFRC522_RST(x)    ((x) ? (GPIOA->BSRR = GPIO_PIN_8)  : (GPIOA->BRR = GPIO_PIN_8))

#define RC522_MOSI_HIGH() (GPIOB->BSRR = GPIO_PIN_12)
#define RC522_MOSI_LOW()  (GPIOB->BRR  = GPIO_PIN_12)
#define RC522_SCK_HIGH()  (GPIOB->BSRR = GPIO_PIN_14)
#define RC522_SCK_LOW()   (GPIOB->BRR  = GPIO_PIN_14)
#define RC522_MISO_READ() ((GPIOB->IDR & GPIO_PIN_13) != 0U)

static void RC522_DelayUs(uint16_t us)
{
  for (volatile uint32_t i = 0; i < ((uint32_t)us * 8U); i++)
  {
    __NOP();
  }
}

static void STM32_SPI3_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  MFRC522_CS(1);
  RC522_SCK_LOW();
  RC522_MOSI_LOW();
  MFRC522_RST(1);

  GPIO_InitStruct.Pin = GPIO_PIN_12 | GPIO_PIN_14 | GPIO_PIN_15;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = GPIO_PIN_13;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLDOWN;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = GPIO_PIN_8;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

static void SPI3_Send(uint8_t val)
{
  RC522_SCK_LOW();

  for (uint8_t i = 0; i < 8; i++)
  {
    if (val & (1U << (7 - i)))
    {
      RC522_MOSI_HIGH();
    }
    else
    {
      RC522_MOSI_LOW();
    }

    RC522_DelayUs(5);
    RC522_SCK_HIGH();
    RC522_DelayUs(5);
    (void)RC522_MISO_READ();
    RC522_SCK_LOW();
  }
}

static uint8_t SPI3_Receive(void)
{
  uint8_t recv_data = 0;

  RC522_SCK_LOW();

  for (uint8_t i = 0; i < 8; i++)
  {
    RC522_MOSI_LOW();
    RC522_DelayUs(5);
    RC522_SCK_HIGH();
    RC522_DelayUs(5);

    if (RC522_MISO_READ())
    {
      recv_data |= (uint8_t)(1U << (7 - i));
    }

    RC522_SCK_LOW();
  }

  return recv_data;
}

void Write_MFRC522(uint8_t addr, uint8_t val)
{
  MFRC522_CS(0);
  SPI3_Send((uint8_t)((addr << 1) & 0x7E));
  SPI3_Send(val);
  MFRC522_CS(1);
}

uint8_t Read_MFRC522(uint8_t addr)
{
  uint8_t val;

  MFRC522_CS(0);
  SPI3_Send((uint8_t)(((addr << 1) & 0x7E) | 0x80));
  val = SPI3_Receive();
  MFRC522_CS(1);

  return val;
}

void SetBitMask(uint8_t reg, uint8_t mask)
{
  uint8_t tmp = Read_MFRC522(reg);
  Write_MFRC522(reg, (uint8_t)(tmp | mask));
}

void ClearBitMask(uint8_t reg, uint8_t mask)
{
  uint8_t tmp = Read_MFRC522(reg);
  Write_MFRC522(reg, (uint8_t)(tmp & (uint8_t)~mask));
}

void AntennaOn(void)
{
  uint8_t temp = Read_MFRC522(TxControlReg);

  if ((temp & 0x03U) == 0)
  {
    SetBitMask(TxControlReg, 0x03U);
  }
}

void AntennaOff(void)
{
  ClearBitMask(TxControlReg, 0x03U);
}

void MFRC522_Reset(void)
{
  MFRC522_RST(1);
  HAL_Delay(1);
  MFRC522_RST(0);
  HAL_Delay(1);
  MFRC522_RST(1);
  HAL_Delay(1);

  Write_MFRC522(CommandReg, PCD_RESETPHASE);
}

void MFRC522_Initializtion(void)
{
  STM32_SPI3_Init();
  MFRC522_Reset();
  HAL_Delay(10);

  Write_MFRC522(TModeReg, 0x8D);
  Write_MFRC522(TPrescalerReg, 0x3E);
  Write_MFRC522(TReloadRegL, 0x32);
  Write_MFRC522(TReloadRegH, 0x00);
  Write_MFRC522(TxASKReg, 0x40);
  Write_MFRC522(ModeReg, 0x3D);
  Write_MFRC522(CommandReg, 0x00);

  AntennaOn();
}

uint8_t MFRC522_ToCard(uint8_t command, uint8_t *sendData, uint8_t sendLen,
                       uint8_t *backData, uint16_t *backLen)
{
  uint8_t status = MI_ERR;
  uint8_t irqEn = 0x00;
  uint8_t waitIRq = 0x00;
  uint8_t lastBits;
  uint8_t n;
  uint16_t i;

  switch (command)
  {
    case PCD_AUTHENT:
      irqEn = 0x12;
      waitIRq = 0x10;
      break;

    case PCD_TRANSCEIVE:
      irqEn = 0x77;
      waitIRq = 0x30;
      break;

    default:
      break;
  }

  Write_MFRC522(ComIEnReg, (uint8_t)(irqEn | 0x80));
  ClearBitMask(ComIrqReg, 0x80);
  SetBitMask(FIFOLevelReg, 0x80);
  Write_MFRC522(CommandReg, PCD_IDLE);

  for (i = 0; i < sendLen; i++)
  {
    Write_MFRC522(FIFODataReg, sendData[i]);
  }

  Write_MFRC522(CommandReg, command);

  if (command == PCD_TRANSCEIVE)
  {
    SetBitMask(BitFramingReg, 0x80);
  }

  i = 2000;
  do
  {
    n = Read_MFRC522(ComIrqReg);
    i--;
  } while ((i != 0) && !(n & 0x01U) && !(n & waitIRq));

  ClearBitMask(BitFramingReg, 0x80);

  if (i != 0)
  {
    if (!(Read_MFRC522(ErrorReg) & 0x1BU))
    {
      if (n & irqEn & 0x01U)
      {
        status = MI_NOTAGERR;
      }

      if (command == PCD_TRANSCEIVE)
      {
        n = Read_MFRC522(FIFOLevelReg);
        lastBits = (uint8_t)(Read_MFRC522(ControlReg) & 0x07U);

        if (lastBits != 0)
        {
          *backLen = (uint16_t)((n - 1U) * 8U + lastBits);
        }
        else
        {
          *backLen = (uint16_t)(n * 8U);
        }

        if (n == 0)
        {
          n = 1;
        }
        if (n > MAX_LEN)
        {
          n = MAX_LEN;
        }

        for (i = 0; i < n; i++)
        {
          backData[i] = Read_MFRC522(FIFODataReg);
        }
      }

      status = MI_OK;
    }
    else
    {
      status = MI_ERR;
    }
  }

  Write_MFRC522(ControlReg, 0x80);
  Write_MFRC522(CommandReg, PCD_IDLE);

  return status;
}

uint8_t MFRC522_Request(uint8_t reqMode, uint8_t *TagType)
{
  uint8_t status;
  uint16_t backBits;

  Write_MFRC522(BitFramingReg, 0x07);
  TagType[0] = reqMode;

  status = MFRC522_ToCard(PCD_TRANSCEIVE, TagType, 1, TagType, &backBits);

  if ((status != MI_OK) || (backBits != 0x10U))
  {
    status = MI_ERR;
  }

  return status;
}

uint8_t MFRC522_Anticoll(uint8_t *serNum)
{
  uint8_t status;
  uint8_t i;
  uint8_t serNumCheck = 0;
  uint16_t unLen;

  ClearBitMask(Status2Reg, 0x08);
  ClearBitMask(CollReg, 0x80);
  Write_MFRC522(BitFramingReg, 0x00);

  serNum[0] = PICC_ANTICOLL1;
  serNum[1] = 0x20;

  status = MFRC522_ToCard(PCD_TRANSCEIVE, serNum, 2, serNum, &unLen);

  if (status == MI_OK)
  {
    for (i = 0; i < 4; i++)
    {
      serNumCheck ^= serNum[i];
    }

    if (serNumCheck != serNum[i])
    {
      status = MI_ERR;
    }
  }

  SetBitMask(CollReg, 0x80);
  return status;
}

void CalulateCRC(uint8_t *pIndata, uint8_t len, uint8_t *pOutData)
{
  uint16_t i;
  uint8_t n;

  ClearBitMask(DivIrqReg, 0x04);
  SetBitMask(FIFOLevelReg, 0x80);
  Write_MFRC522(CommandReg, PCD_IDLE);

  for (i = 0; i < len; i++)
  {
    Write_MFRC522(FIFODataReg, pIndata[i]);
  }

  Write_MFRC522(CommandReg, PCD_CALCCRC);

  i = 1000;
  do
  {
    n = Read_MFRC522(DivIrqReg);
    i--;
  } while ((i != 0) && !(n & 0x04U));

  pOutData[0] = Read_MFRC522(CRCResultRegL);
  pOutData[1] = Read_MFRC522(CRCResultRegH);

  Write_MFRC522(CommandReg, PCD_IDLE);
}

uint8_t MFRC522_SelectTag(uint8_t *serNum)
{
  uint8_t i;
  uint8_t status;
  uint8_t size;
  uint16_t recvBits;
  uint8_t buffer[9];

  buffer[0] = PICC_ANTICOLL1;
  buffer[1] = 0x70;
  buffer[6] = 0x00;

  for (i = 0; i < 4; i++)
  {
    buffer[i + 2] = serNum[i];
    buffer[6] ^= serNum[i];
  }

  CalulateCRC(buffer, 7, &buffer[7]);
  ClearBitMask(Status2Reg, 0x08);

  status = MFRC522_ToCard(PCD_TRANSCEIVE, buffer, 9, buffer, &recvBits);

  if ((status == MI_OK) && (recvBits == 0x18U))
  {
    size = buffer[0];
  }
  else
  {
    size = 0;
  }

  return size;
}

uint8_t MFRC522_Auth(uint8_t authMode, uint8_t BlockAddr, uint8_t *Sectorkey, uint8_t *serNum)
{
  uint8_t status;
  uint16_t recvBits;
  uint8_t i;
  uint8_t buff[12];

  buff[0] = authMode;
  buff[1] = BlockAddr;

  for (i = 0; i < 6; i++)
  {
    buff[i + 2] = Sectorkey[i];
  }

  for (i = 0; i < 4; i++)
  {
    buff[i + 8] = serNum[i];
  }

  status = MFRC522_ToCard(PCD_AUTHENT, buff, 12, buff, &recvBits);

  if ((status != MI_OK) || (!(Read_MFRC522(Status2Reg) & 0x08U)))
  {
    status = MI_ERR;
  }

  return status;
}

uint8_t MFRC522_Read(uint8_t blockAddr, uint8_t *recvData)
{
  uint8_t status;
  uint16_t unLen;

  recvData[0] = PICC_READ;
  recvData[1] = blockAddr;
  CalulateCRC(recvData, 2, &recvData[2]);

  status = MFRC522_ToCard(PCD_TRANSCEIVE, recvData, 4, recvData, &unLen);

  if ((status != MI_OK) || (unLen != 0x90U))
  {
    status = MI_ERR;
  }

  return status;
}

uint8_t MFRC522_Write(uint8_t blockAddr, uint8_t *writeData)
{
  uint8_t status;
  uint16_t recvBits;
  uint8_t i;
  uint8_t buff[18];

  buff[0] = PICC_WRITE;
  buff[1] = blockAddr;
  CalulateCRC(buff, 2, &buff[2]);

  status = MFRC522_ToCard(PCD_TRANSCEIVE, buff, 4, buff, &recvBits);

  if ((status != MI_OK) || (recvBits != 4U) || ((buff[0] & 0x0FU) != 0x0AU))
  {
    status = MI_ERR;
  }

  if (status == MI_OK)
  {
    for (i = 0; i < 16; i++)
    {
      buff[i] = writeData[i];
    }

    CalulateCRC(buff, 16, &buff[16]);
    status = MFRC522_ToCard(PCD_TRANSCEIVE, buff, 18, buff, &recvBits);

    if ((status != MI_OK) || (recvBits != 4U) || ((buff[0] & 0x0FU) != 0x0AU))
    {
      status = MI_ERR;
    }
  }

  return status;
}

void MFRC522_Halt(void)
{
  uint16_t unLen;
  uint8_t buff[4];

  buff[0] = PICC_HALT;
  buff[1] = 0;
  CalulateCRC(buff, 2, &buff[2]);

  MFRC522_ToCard(PCD_TRANSCEIVE, buff, 4, buff, &unLen);
}

uint8_t MFRC522_Init(void)
{
  uint8_t version;

  MFRC522_Initializtion();
  HAL_Delay(10);

  version = Read_MFRC522(VersionReg);

  return ((version == 0x91U) || (version == 0x92U)) ? 1U : 0U;
}

uint8_t MFRC522_ReadCardUID(uint8_t *uid, uint8_t *uid_len)
{
  uint8_t tagType[2];
  uint8_t serNum[5];
  uint8_t i;
  uint8_t size;

  if (MFRC522_Request(PICC_REQALL, tagType) != MI_OK)
  {
    return 0;
  }

  if (MFRC522_Anticoll(serNum) != MI_OK)
  {
    return 0;
  }

  size = MFRC522_SelectTag(serNum);
  if (size == 0)
  {
    return 0;
  }

  for (i = 0; i < 4; i++)
  {
    uid[i] = serNum[i];
  }
  *uid_len = 4;

  MFRC522_Halt();
  return 1;
}
