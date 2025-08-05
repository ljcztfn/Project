#include "stm32f10x.h"
#include "freertos.h"
#include "task.h"
#include "timers.h"  // 确保包含定时器头文件
#include "UART1.h"
#include "UART2.h"
#include "UART3.h"
#include "Delay.h"
#include "Sensor.h"
#include "OLED.h"
#include "buzzer.h"
#include "flash_config.h"
QueueHandle_t queue_hc05, queue_esp01s;
float g_light_intensity;
float g_temperature;

// 定义LED引脚
#define LED_PIN     GPIO_Pin_5     // 假设LED连接到PA5引脚
#define LED_ON      1       // 高电平点亮LED（根据实际硬件调整）
#define LED_OFF     0

// 初始化LED引脚
void LED_Init(void) {
    // 配置GPIO为推挽输出
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);

    GPIO_InitStructure.GPIO_Pin = LED_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // 默认关闭LED
    GPIO_WriteBit(GPIOA, LED_PIN, Bit_RESET);
}




// 连接状态标志
typedef enum {
    CONNECTION_INIT,
    CONNECTION_WIFI_CONNECTING,
    CONNECTION_TCP_CONNECTING,
    CONNECTION_ESTABLISHED,
    CONNECTION_FAILED
} ConnectionStatus;

ConnectionStatus g_connection_status = CONNECTION_INIT;

void disconnect(void);
void Update_OLED_Display(float light_intensity, float temperature);

// 获取系统运行时间
uint32_t GetSystemTime(void) {
    return xTaskGetTickCount();
}


// task1函数，增强WiFi连接逻辑
void task1(void *p) {
    char buf[100] = {0};
    int connect_attempts = 0;
    const int MAX_ATTEMPTS = 3;  // 最大连接尝试次数

    //初始化LED
    LED_Init();

    while (1) {  // 主循环：允许重新配置------------------------------
        // 重置状态
        g_connection_status = CONNECTION_INIT;
        connect_attempts = 0;
        memset(buf, 0, sizeof(buf));

        char config[WIFI_CONFIG_MAX_LEN] = {0};
        char ssid[32] = {0}, password[32] = {0};

        // 1. 尝试从Flash读取WiFi配置----------------------------------------
        printf1("Checking Flash for WiFi config...\r\n");

        if (FlashConfig_HasWiFi()) {
            uint32_t len;

            if (FlashConfig_ReadWiFi(config, &len)) {
                printf1("Loaded config: %s\r\n", config);

                // 解析配置
                if (FlashConfig_ParseWiFi(config, ssid, password)) {
                    printf1("Parsed: SSID=%s, Password=%s\r\n", ssid, password);

                    // 2. 尝试连接WiFi（最多3次）------------------------------------------
                    while (connect_attempts < MAX_ATTEMPTS) {
                        connect_attempts++;
                        printf1("WiFi connect attempt %d/%d\r\n", connect_attempts, MAX_ATTEMPTS);

                        // 发送连接指令
                        sprintf(buf, "AT+CWJAP_DEF=\"%s\",\"%s\"\r\n", ssid, password);
                        printf1("Sending: %s", buf);
                        printf3(buf);

                        // 等待连接结果
                        g_connection_status = CONNECTION_WIFI_CONNECTING;
                        memset(buf, 0, sizeof(buf));

                        uint32_t timeout = 15000;  // 15秒超时
                        uint32_t start_time = GetSystemTime();

                        while (GetSystemTime() - start_time < timeout) {
                            char ch = 0;
                            BaseType_t ret = xQueueReceive(queue_esp01s, &ch, 100);

                            if (ret == pdPASS) {
                                int len = strlen(buf);

                                if (len < sizeof(buf) - 1) {
                                    buf[len] = ch;
                                    buf[len + 1] = '\0';

                                    // 检查是否连接成功
                                    if (strstr(buf, "OK") != NULL) {
                                        printf1("WiFi Connected!\r\n");
                                        g_connection_status = CONNECTION_ESTABLISHED;

                                        // 连接成功，LED快速闪烁3次
                                        for (int i = 0; i < 3; i++) {
                                            GPIO_WriteBit(GPIOA, LED_PIN, LED_ON);    // 点亮LED
                                            vTaskDelay(200);                          // 延时200ms
                                            GPIO_WriteBit(GPIOA, LED_PIN, LED_OFF);   // 熄灭LED
                                            vTaskDelay(200);                          // 延时200ms
                                        }

                                        break;
                                    } else if (strstr(buf, "ERROR") != NULL) {
                                        printf1("WiFi Connection Failed!\r\n");
                                        g_connection_status = CONNECTION_FAILED;

                                        // WiFi连接失败，LED常亮表示错误
                                        GPIO_WriteBit(GPIOA, LED_PIN, LED_ON);
                                        vTaskDelay(1000);

                                        break;
                                    }
                                }
                            }
                        }

                        // 连接成功则跳出循环
                        if (g_connection_status == CONNECTION_ESTABLISHED) {
                            break;
                        }

                        // 连接失败，延时后重试
                        printf1("WiFi connect attempt %d failed. Retrying...\r\n", connect_attempts);
                        vTaskDelay(pdMS_TO_TICKS(2000));
                    }

                    // 连接成功，继续后续操作
                    if (g_connection_status == CONNECTION_ESTABLISHED) {
                        // 3. TCP连接-----------------------------------------------------
                        for (int i = 0; i < 100; i++) {
                            buf[i] = 0;
                        }

                        char cmd[100] = {0};
                        sprintf(cmd, "AT+CIPSTART=\"TCP\",\"47.115.220.165\",9024\r\n");
                        printf1("105: cmd: %s \r\n", cmd);
                        printf3("%s", cmd);

                        g_connection_status = CONNECTION_TCP_CONNECTING;

                        while (1) {
                            char ch = 0;
                            BaseType_t ret = xQueueReceive(queue_esp01s, &ch, 1000);

                            if (ret == pdFAIL) {
                                printf1("115: TCP Time Out!\r\n");
                                g_connection_status = CONNECTION_FAILED;
                                return;
                            } else {
                                buf[strlen(buf)] = ch;
                                printf1("120: buf: %s \r\n", buf);

                                if (strstr(buf, "CONNECT") != NULL && strstr(buf, "OK") != NULL) {
                                    printf1("124: TCP Connected Success!\r\n");
                                    g_connection_status = CONNECTION_ESTABLISHED;
                                    break;
                                }

                                if (strstr(buf, "ERROR") != NULL) {
                                    printf1("130: TCP Connected Error!\r\n");
                                    g_connection_status = CONNECTION_FAILED;
                                    return;
                                }
                            }
                        }


                        //4.开启透传并准备发送数据---------------------------------------
                        //    // 开启透传模式
                        printf3("AT+CIPMODE=1\r\n");

                        while (1) {
                            char ch = 0;
                            BaseType_t ret = xQueueReceive(queue_esp01s, &ch, 1000);

                            if (ret == pdFAIL) {
                                printf1("148: timeout\r\n");
                            } else {
                                buf[strlen(buf)] = ch;
                                printf1("151: buf: %s \r\n", buf);

                                if (strstr(buf, "OK") != NULL) {
                                    printf1("154: Transparent mode enabled\r\n");
                                    break;
                                }
                            }
                        }

                        for (int i = 0; i < 100; i++) {
                            buf[i] = 0;
                        }

                        printf3("AT+CIPSEND\r\n");

                        while (1) {
                            char ch = 0;
                            BaseType_t ret = xQueueReceive(queue_esp01s, &ch, 1000);

                            if (ret == pdFAIL) {
                                printf1("173: timeout\r\n");
                            } else {
                                buf[strlen(buf)] = ch;
                                printf1("176: buf:%s \r\n", buf);

                                if (strstr(buf, ">") != NULL) {
                                    printf1("179: Ready to send data:\r\n");
                                    break;
                                }
                            }
                        }


                        // 5. 数据发送循环---------------------------------------------------
                        // 发送代码
                        printf1("197: Entering continuous data send mode...\r\n");
                        g_connection_status = CONNECTION_ESTABLISHED;

                        while (1) {
                            // 读取最新传感器数据
                            float temp = g_temperature;
                            float light = g_light_intensity;

                            // 组装数据
                            char uploadBuf[50];
                            sprintf(uploadBuf, "Temperature=%.2f°C,Light=%.2flux\n", temp, light);

                            // 发送数据
                            printf3(uploadBuf);
                            printf1("Sent: %s", uploadBuf);

                            // 延时（控制发送频率）
                            vTaskDelay(5000);
                        }

                        // 进入无限循环，保持连接
                        while (1) {
                            vTaskDelay(1000);  // 保持任务活跃
                        }
                    }
                }
            }
        }

        // 5. Flash配置不存在或WiFi连接失败，进入蓝牙配置模式
        printf1("Entering Bluetooth configuration mode...\r\n");
        printf1("Please send WiFi config via Bluetooth (format: !ssid=password!)\r\n");

        int flag = 0;
        memset(buf, 0, sizeof(buf));

        while (1) {
            printf1("67: Waiting for Bluetooth input...\r\n");

            // WiFi连接失败，LED常亮表示错误
            GPIO_WriteBit(GPIOA, LED_PIN, LED_ON);
            vTaskDelay(1000);
            char ch = 0;
            BaseType_t ret = xQueueReceive(queue_hc05, &ch, 1000);

            if (ret == pdFAIL) {
                printf1("Bluetooth timeout\r\n");
            } else {
                if (ch == '!') {
                    flag++;
                }

                int len = strlen(buf);

                if (len < sizeof(buf) - 1) {
                    buf[len] = ch;
                    buf[len + 1] = '\0';
                }

                printf1("BT received: %s\r\n", buf);

                // 检查是否收到完整配置
                if (flag == 2) {
                    // 蓝牙接收成功
                    printf2("{\"status\":0,\"wifi_name\":\"%s\"}\r\n", ssid);
                    GPIO_WriteBit(GPIOA, LED_PIN, LED_OFF);
                    vTaskDelay(1000);

                    // 保存配置
                    if (FlashConfig_SaveWiFi(buf)) {
                        printf1("New WiFi config saved\r\n");
                        break;  // 跳出蓝牙接收循环，重新尝试连接
                    } else {
                        printf1("Failed to save config\r\n");
                        flag = 0;  // 重置标志，继续等待
                        memset(buf, 0, sizeof(buf));
                    }
                }
            }
        }

        // 延时后重新开始连接流程
        vTaskDelay(1000);
    }
}




// 定义阈值
#define TEMPERATURE__HIGH 30.0f  // 温度上限(℃)
#define LIGHT_HIGH      800.0f // 光照上限(lux)
// 传感器数据显示
void taskSensor(void *p) {
    while (1) {
        //读传感器数据
        g_light_intensity = Get_Light_Intensity();
        g_temperature = Get_Temperature();
        //更新OLED显示
        Update_OLED_Display(g_light_intensity, g_temperature);

        //检查阈值并控制蜂鸣器
        if (g_temperature > TEMPERATURE__HIGH ||
                g_light_intensity > LIGHT_HIGH) {
            //超过阈值，开启蜂鸣器
            Buzzer_Control(0);
            OLED_ShowString(3, 6, "Danger!");
            printf3("-----Danger!-----\n");
        } else {
            //正常范围，关闭蜂鸣器
            Buzzer_Control(1);
            OLED_ShowString(3, 6, "          ");
        }

        //Delay_ms(300);
        vTaskDelay(300);
    }
}








int main(void) {
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_4);
    SystemInit();
    ADC_Config();
    OLED_Init();
    OLED_ShowString(1, 1, "Temp:");
    OLED_ShowString(2, 1, "Light:");
    USART1_Init();
    USART2_Init();
    USART3_Init();
    Delay_Init();
    //Buzzer_Init();

    Delay_ms(3000);
    Buzzer_Init();
    queue_hc05 = xQueueCreate(100, 1);
    queue_esp01s = xQueueCreate(150, 1);
    printf1("---------------start-------------------\r\n");
    //开始链结
    Buzzer_Alarm(2000);
    // 创建任务
    xTaskCreate(task1, "task1", configMINIMAL_STACK_SIZE * 4, NULL, tskIDLE_PRIORITY + 2, NULL);  // 提高优先级
    xTaskCreate(taskSensor, "sensor", configMINIMAL_STACK_SIZE * 2, NULL, tskIDLE_PRIORITY + 1, NULL);

    vTaskStartScheduler();

    while (1) {}
}

// 退出透传模式并断开TCP连接
void disconnect(void) {
    char buf[100] = {0};

    // 1. 退出透传模式
    printf1("195: Exiting  mode...\r\n");
    Delay_ms(2000); // 等待2s以上确保模块就绪

    // 发送+++
    printf3("+++");
    Delay_ms(2000); // 等待模块响应

    // 2. 断开TCP连接
    printf1("203: Disconnecting TCP...\r\n");

    for (int i = 0; i < 100; i++) {

        buf[i] = 0;
    }

    printf3("AT+CIPCLOSE\r\n");

    // 等待断开响应
    TickType_t startTime = xTaskGetTickCount();

    while ((xTaskGetTickCount() - startTime) < pdMS_TO_TICKS(3000)) { // 3秒超时
        char ch = 0;

        if (xQueueReceive(queue_esp01s, &ch, pdMS_TO_TICKS(100)) == pdPASS) {
            buf[strlen(buf)] = ch;

            if (strstr(buf, "CLOSED") != NULL) {
                printf1("217: TCP connection closed successfully\r\n");
                return;
            }
        }
    }

    printf1("223: TCP disconnect failed\r\n");
}



//更新 OLED 显示
//light_intensity: 光照强度
//temperature: 温度
void Update_OLED_Display(float light_intensity, float temperature) {
    char temp_str[16];
    char light_str[16];

    sprintf(temp_str, "%.2fC", temperature);
    sprintf(light_str, "%.2flux", light_intensity);

    OLED_ShowString(1, 7, temp_str);
    OLED_ShowString(2, 7, light_str);
}



