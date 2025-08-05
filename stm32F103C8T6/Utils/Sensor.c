#include "Sensor.h"

/**
 * @brief  获取光照强度（单位：lux）
 * @note   光敏电阻的电阻值随光照强度变化，其与光照度的关系通常非线性。
 *         这里假设光敏电阻与一个固定的上拉电阻（10kΩ）构成分压电路，
 *         公式基于简单的线性关系计算光照强度。
 * @retval float 光照强度（单位：lux）
*/
float Get_Light_Intensity(void) {
 // 读取 ADC 值 (0 ~ 4095)，对应光敏电阻的电压分压值
 uint16_t adc_value = ADC_Read(ADC_Channel_1); // 读取 PA1（光敏电阻传感器）
 
 // 将 ADC 数值转换为电压值（单位：V），参考电压为 3.3V
 float voltage = (adc_value / 4096.0) * 3.3;
 
 // 计算光照强度 (单位：lux)
 // 光敏电阻与 10kΩ 电阻形成分压电路，并使用线性关系估算光照强度
 float light_intensity = (3.3 - voltage) * 1000 / 3.3; // 简化计算公式
 
 return light_intensity; // 返回计算出的光照强度
}

/**
 * @brief  计算温度（单位：°C）
 * @note   采用 Steinhart-Hart 公式计算热敏电阻温度，适用于 NTC 热敏电阻。
 *         热敏电阻与一个固定电阻（10kΩ）构成分压电路，
 *         需要先计算热敏电阻的电阻值，再用公式求温度。
 * @retval float 温度值（单位：°C）
*/
float Get_Temperature(void) {
 // 读取 ADC 值 (0 ~ 4095)，对应热敏电阻的电压分压值
 uint16_t adc_value = ADC_Read(ADC_Channel_0); // 读取 PA0（热敏电阻传感器）
 
 // 将 ADC 数值转换为电压值（单位：V），参考电压为 3.3V
 float voltage = (adc_value / 4096.0) * 3.3;
 
 // 计算热敏电阻的实际阻值（分压公式推导）
 float resistance = (10000.0 * voltage) / (3.3 - voltage); // 上拉电阻 10kΩ
 
 // 使用 Steinhart-Hart 公式计算温度（适用于 10kΩ NTC 热敏电阻）
 // Steinhart-Hart 公式参数（使用 B 参数公式，适用于 10kΩ 热敏电阻）
 float temperature = 1 / (0.003354 + (0.000256985 * log(resistance / 10000.0))) - 273.15;
 
 return temperature; // 返回计算出的温度值
}
