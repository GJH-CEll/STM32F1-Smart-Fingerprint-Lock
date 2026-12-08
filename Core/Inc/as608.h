#ifndef __AS608_H
#define __AS608_H

#ifdef __cplusplus
extern "C" {
#endif

#include "main.h"

#define CharBuffer1 0x01
#define CharBuffer2 0x02

typedef struct
{
  uint16_t pageID;
  uint16_t mathscore;
} SearchResult;

typedef struct
{
  uint16_t PS_max;
  uint8_t PS_level;
  uint32_t PS_addr;
  uint8_t PS_size;
  uint8_t PS_N;
} SysPara;

extern uint32_t AS608Addr;
extern SysPara AS608Para;
extern uint16_t ValidN;

void AS608_StaGPIO_Init(void);
uint8_t AS608_Init(void);
uint8_t AS608_IsFingerPresent(void);

uint8_t PS_GetImage(void);
uint8_t PS_GenChar(uint8_t BufferID);
uint8_t PS_Match(void);
uint8_t PS_Search(uint8_t BufferID, uint16_t StartPage, uint16_t PageNum, SearchResult *p);
uint8_t PS_RegModel(void);
uint8_t PS_StoreChar(uint8_t BufferID, uint16_t PageID);
uint8_t PS_DeletChar(uint16_t PageID, uint16_t N);
uint8_t PS_Empty(void);
uint8_t PS_ReadSysPara(SysPara *p);
uint8_t PS_HighSpeedSearch(uint8_t BufferID, uint16_t StartPage, uint16_t PageNum, SearchResult *p);
uint8_t PS_ValidTempleteNum(uint16_t *ValidN);
uint8_t PS_HandShake(uint32_t *PS_Addr);
const char *EnsureMessage(uint8_t ensure);

#ifdef __cplusplus
}
#endif

#endif /* __AS608_H */
