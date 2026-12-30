#ifndef APP_CONFIG_H
#define APP_CONFIG_H
#define DEFAULT_SENSOR_ID 123u
#define LORA_CHANNEL 0u
/* 0 = no end-of-line resistor (standard v5); 1 = 10k EOL across each contact. */
#ifndef FLOAT_EOL_ENABLED
#define FLOAT_EOL_ENABLED 0
#endif
#if FLOAT_EOL_ENABLED != 0 && FLOAT_EOL_ENABLED != 1
#error FLOAT_EOL_ENABLED must be 0 or 1
#endif
#define I2C_ADDRESS 0x42u  /* 7-bit */
#define I2C_WINDOW_MS 600u
#define VREF_NOMINAL_MV 1200u
#define MIN_RUN_MV 2200u /* provisional margin over 2100mV spec */
#define MIN_COUNT_FLASH_MV 2200u /* provisional; recheck VSW after RF before counter save */
#define MIN_FLASH_MV 3000u /* conservative application guard; commission at stable 3.3V */
#define LORA_RF_GUARD_MS 1000u /* verify with real RF capture */
#ifndef FORCE_E220_WRITE
#define FORCE_E220_WRITE 0
#endif
#ifndef BENCH_MODE
#define BENCH_MODE 0 /* 1: no DONE pulse; run once then idle */
#endif
#endif
