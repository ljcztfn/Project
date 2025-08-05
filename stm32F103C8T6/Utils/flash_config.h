#ifndef __FLASH_CONFIG_H__
#define __FLASH_CONFIG_H__

#include "stm32f10x.h"

// === Flash底层操作函数声明 ===
void Flash_ErasePage(uint32_t addr);
void Flash_Write32(uint32_t addr, uint32_t data);
void Flash_ReadData(uint32_t addr, char *buffer, int len);

// === Flash配置相关定义 ===
#define FLASH_CONFIG_ADDR       0x0800F000
#define FLASH_EMPTY_SIGNAL      0xFFFFFFFF
#define CONFIG_HAS_WIFI         14
#define WIFI_CONFIG_MAX_LEN     40

// === 配置管理函数 ===
uint8_t FlashConfig_HasWiFi(void);
uint8_t FlashConfig_ReadWiFi(char *buffer, uint32_t *len);
uint8_t FlashConfig_SaveWiFi(char *wifi_info);
uint8_t FlashConfig_ParseWiFi(char *config, char *ssid, char *password);

#endif
