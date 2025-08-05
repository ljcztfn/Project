#include "flash_config.h"
#include <string.h>
// === Flash底层操作函数实现 ===
void Flash_ErasePage(uint32_t addr) {
    FLASH_Unlock();
    FLASH_ErasePage(addr);
    FLASH_Lock();
}

void Flash_Write32(uint32_t addr, uint32_t data) {
    FLASH_Unlock();
    FLASH_ProgramWord(addr, data);
    FLASH_Lock();
}

void Flash_ReadData(uint32_t addr, char *buffer, int len) {
    for (int i = 0; i < len; i++) {
        buffer[i] = *(__IO uint8_t *)(addr + i);
    }
}

// === 配置解析函数（适配!ssid=password!格式） ===
uint8_t FlashConfig_ParseWiFi(char *config, char *ssid, char *password) {
    char *eq_pos = strchr(config, '=');
    char *end_pos = strchr(eq_pos + 1, '!');
    
    if (eq_pos && end_pos && eq_pos < end_pos) {
        int ssid_len = eq_pos - config - 1;
        strncpy(ssid, config + 1, ssid_len);
        ssid[ssid_len] = '\0';
        
        int pass_len = end_pos - eq_pos - 1;
        strncpy(password, eq_pos + 1, pass_len);
        password[pass_len] = '\0';
		return 1;
    }
	else{
		return 0;
	}
	
}

// === 配置管理函数 ===
uint8_t FlashConfig_HasWiFi(void) {
    uint32_t status = *(volatile uint32_t*)FLASH_CONFIG_ADDR;
    return (status != FLASH_EMPTY_SIGNAL && status == CONFIG_HAS_WIFI);
}

uint8_t FlashConfig_ReadWiFi(char *buffer, uint32_t *len) {
    if (!FlashConfig_HasWiFi()) return 0;
    
    uint32_t dataLen = *(volatile uint32_t*)(FLASH_CONFIG_ADDR + 4);
    if (dataLen == 0 || dataLen > WIFI_CONFIG_MAX_LEN) return 0;
    
    Flash_ReadData(FLASH_CONFIG_ADDR + 8, buffer, dataLen);
    buffer[dataLen] = '\0';
    if (len) *len = dataLen;
    return 1;
}

uint8_t FlashConfig_SaveWiFi(char *wifi_info) {
    uint32_t len = strlen(wifi_info);
    if (len == 0 || len > WIFI_CONFIG_MAX_LEN) return 0;
    
    Flash_ErasePage(FLASH_CONFIG_ADDR);
    Flash_Write32(FLASH_CONFIG_ADDR, CONFIG_HAS_WIFI);
    Flash_Write32(FLASH_CONFIG_ADDR + 4, len);
    
    for (int i = 0; i < len; i += 4) {
        uint32_t word = 0;
        for (int j = 0; j < 4 && (i + j) < len; j++) {
            ((uint8_t*)&word)[j] = wifi_info[i + j];
        }
        Flash_Write32(FLASH_CONFIG_ADDR + 8 + i, word);
    }
    return 1;
}
