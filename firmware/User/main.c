/* IoTamboPY R16 Firmware v5. UART timing from the successful R16 bench trial.
 * Release: DONE on success and failure. Bench/commission: repeating error codes.
 */
#include "py32f0xx_hal.h"
#include "app_config.h"
#include "protocol.h"
#include "counter.h"
#include <string.h>
#include <stdbool.h>
#define MODE_PINS (GPIO_PIN_5|GPIO_PIN_6)
#define AUX GPIO_PIN_1
#define DONE GPIO_PIN_0
#define LED GPIO_PIN_3
#define RECORD_A 0x08004E00u
#define RECORD_B 0x08004E80u
#define RECORD_MAGIC 0x49545059u
static UART_HandleTypeDef uart;
static ADC_HandleTypeDef adc;
static I2C_HandleTypeDef i2c;
/* Observable with SWD while bench mode is used. */
volatile uint16_t debug_id,debug_h,debug_l,debug_water,debug_mv,debug_vsw;
volatile uint16_t debug_boot_count;
volatile uint32_t debug_count_total;
volatile int32_t debug_result;
/* R16 diagnostics: repeated LED codes in bench/commission only. */
volatile uint8_t debug_error_led;
volatile uint8_t debug_e220_ext;
volatile uint8_t debug_e220_current[6];
volatile uint8_t debug_reg_addr,debug_reg_len,debug_reg_reason;
volatile uint8_t debug_reg_reply[11];
volatile uint8_t debug_frame[FRAME_SIZE];
static uint32_t record_address, record_sequence;
static uint16_t sensor_id=DEFAULT_SENSOR_ID;
static uint32_t count_total, count_slot=COUNT_PAGE_COUNT;
_Static_assert(FLASH_PAGE_SIZE==COUNT_PAGE_BYTES,"unexpected hardware page size");
_Static_assert(COUNT_PAGE_BASE+COUNT_PAGE_COUNT*COUNT_PAGE_BYTES<=RECORD_A,"counter and ID pages overlap");
static void led(bool on) {HAL_GPIO_WritePin(GPIOB,LED,on?GPIO_PIN_SET:GPIO_PIN_RESET);}
static void blink(unsigned count, uint32_t ms)
{
    while(count--) {led(true);HAL_Delay(ms);led(false);if(count)HAL_Delay(ms);}
}
static void gpio_init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOF_CLK_ENABLE();
    GPIO_InitTypeDef g={0};
    /* Set output latches before switching pin mode. */
    HAL_GPIO_WritePin(GPIOB,DONE|LED,GPIO_PIN_RESET);
    HAL_GPIO_WritePin(GPIOA,MODE_PINS,GPIO_PIN_SET);
    g.Pin=DONE|LED;g.Mode=GPIO_MODE_OUTPUT_PP;g.Pull=GPIO_NOPULL;g.Speed=GPIO_SPEED_FREQ_LOW;HAL_GPIO_Init(GPIOB,&g);
    g.Pin=MODE_PINS;HAL_GPIO_Init(GPIOA,&g);
    g.Pin=AUX;g.Mode=GPIO_MODE_INPUT;g.Pull=GPIO_NOPULL;HAL_GPIO_Init(GPIOB,&g);
    g.Pin=GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_4;g.Mode=GPIO_MODE_ANALOG;HAL_GPIO_Init(GPIOA,&g);
    g.Pin=GPIO_PIN_2|GPIO_PIN_3;g.Mode=GPIO_MODE_AF_PP;g.Pull=GPIO_NOPULL;g.Speed=GPIO_SPEED_FREQ_HIGH;g.Alternate=GPIO_AF1_USART1;HAL_GPIO_Init(GPIOA,&g);
    g.Pin=GPIO_PIN_0|GPIO_PIN_1;g.Mode=GPIO_MODE_AF_OD;g.Pull=GPIO_NOPULL;g.Alternate=GPIO_AF12_I2C;HAL_GPIO_Init(GPIOF,&g);
}
static bool uart_init(void)
{
    __HAL_RCC_USART1_CLK_ENABLE();
    uart.Instance=USART1;
    uart.Init.BaudRate=9600;uart.Init.WordLength=UART_WORDLENGTH_8B;
    uart.Init.StopBits=UART_STOPBITS_1;uart.Init.Parity=UART_PARITY_NONE;
    uart.Init.Mode=UART_MODE_TX_RX;uart.Init.HwFlowCtl=UART_HWCONTROL_NONE;
    uart.Init.OverSampling=UART_OVERSAMPLING_16;
    return HAL_UART_Init(&uart)==HAL_OK;
}
static bool adc_init(void)
{
    __HAL_RCC_ADC_CLK_ENABLE();
    adc.Instance=ADC1;
    adc.Init.ClockPrescaler=ADC_CLOCK_SYNC_PCLK_DIV8;
    adc.Init.Resolution=ADC_RESOLUTION_12B;
    adc.Init.DataAlign=ADC_DATAALIGN_RIGHT;
    adc.Init.ScanConvMode=ADC_SCAN_DIRECTION_FORWARD;
    adc.Init.EOCSelection=ADC_EOC_SINGLE_CONV;
    adc.Init.LowPowerAutoWait=DISABLE;
    adc.Init.ContinuousConvMode=DISABLE;
    adc.Init.DiscontinuousConvMode=DISABLE;
    adc.Init.ExternalTrigConv=ADC_SOFTWARE_START;
    adc.Init.ExternalTrigConvEdge=ADC_EXTERNALTRIGCONVEDGE_NONE;
    adc.Init.Overrun=ADC_OVR_DATA_OVERWRITTEN;
    adc.Init.SamplingTimeCommon=ADC_SAMPLETIME_239CYCLES_5;
    return HAL_ADC_Init(&adc)==HAL_OK && HAL_ADC_Calibration_Start(&adc)==HAL_OK;
}
static bool adc_read(uint32_t ch,uint16_t *value)
{
    ADC_ChannelConfTypeDef c={0};
    c.Channel=ch;c.Rank=ADC_RANK_CHANNEL_NUMBER;c.SamplingTime=ADC_SAMPLETIME_239CYCLES_5;
    if(HAL_ADC_ConfigChannel(&adc,&c)!=HAL_OK)return false;
    HAL_Delay(1);
    uint32_t sum=0;
    bool ok=true;
    /* Discard first conversion after channel switch, average eight. */
    for(unsigned i=0;i<9;i++){
        if(HAL_ADC_Start(&adc)!=HAL_OK || HAL_ADC_PollForConversion(&adc,20)!=HAL_OK){ok=false;break;}
        uint32_t v=HAL_ADC_GetValue(&adc);
        if(i)sum+=v;
        if(HAL_ADC_Stop(&adc)!=HAL_OK){ok=false;break;}
    }
    (void)HAL_ADC_Stop(&adc);
    c.Rank=ADC_RANK_NONE;
    if(HAL_ADC_ConfigChannel(&adc,&c)!=HAL_OK)ok=false;
    if(ok)*value=(uint16_t)((sum+4)/8);
    return ok;
}
static bool measure(void)
{
    uint16_t ref=0,b=0,h=0,l=0;
    if(!adc_init())return false;
    if(!adc_read(ADC_CHANNEL_VREFINT,&ref)||!adc_read(ADC_CHANNEL_4,&b)||ref<1000u||ref>3000u)return false;
    debug_vsw=(uint16_t)((VREF_NOMINAL_MV*4095u+ref/2u)/ref);
    debug_mv=(uint16_t)((2u*VREF_NOMINAL_MV*b+ref/2u)/ref);
    bool h_ok=adc_read(ADC_CHANNEL_0,&h),l_ok=adc_read(ADC_CHANNEL_1,&l);
    debug_h=h;debug_l=l;debug_water=h_ok&&l_ok?water_level_from_adc(h,l):0u;
    HAL_ADC_DeInit(&adc);
    return true;
}
/* Two 128-byte pages; newest valid record wins. No periodic write. */
static bool record_valid(const uint32_t *r)
{
    return r[0]==RECORD_MAGIC && r[2]>0u && r[2]<65535u && r[3]==crc16((const uint8_t*)r,12);
}
static void id_load(void)
{
    const uint32_t *a=(const uint32_t*)RECORD_A,*b=(const uint32_t*)RECORD_B;
    bool av=record_valid(a),bv=record_valid(b);
    const uint32_t *p=0;
    if(av && bv)p=(int32_t)(b[1]-a[1])>0?b:a;
    else if(av)p=a;else if(bv)p=b;
    if(p){record_address=(uint32_t)(uintptr_t)p;record_sequence=p[1];sensor_id=(uint16_t)p[2];}
}
static bool id_save(uint16_t id)
{
    if(id==sensor_id)return true;
    uint32_t dst=record_address==RECORD_A?RECORD_B:RECORD_A;
    uint32_t w[FLASH_PAGE_SIZE/4u];
    for(unsigned i=0;i<FLASH_PAGE_SIZE/4u;i++)w[i]=0xffffffffu;
    w[0]=RECORD_MAGIC;w[1]=record_sequence+1u;w[2]=id;w[3]=crc16((const uint8_t*)w,12);
    FLASH_EraseInitTypeDef e={0};e.TypeErase=FLASH_TYPEERASE_PAGEERASE;e.PageAddress=dst;e.NbPages=1;
    uint32_t fault=0;
    if(HAL_FLASH_Unlock()!=HAL_OK)return false;
    bool ok=HAL_FLASH_Erase(&e,&fault)==HAL_OK &&
            HAL_FLASH_Program(FLASH_TYPEPROGRAM_PAGE,dst,w)==HAL_OK;
    HAL_FLASH_Lock();
    const uint32_t *r=(const uint32_t*)dst;
    if(!ok||!record_valid(r)||r[1]!=w[1]||r[2]!=id)return false;
    record_address=dst;record_sequence=w[1];sensor_id=id;return true;
}
static void count_load(void)
{
    for(uint32_t i=0;i<COUNT_PAGE_COUNT;i++){
        const uint32_t *r=(const uint32_t*)(uintptr_t)(COUNT_PAGE_BASE+i*COUNT_PAGE_BYTES);
        if(count_record_valid(r) && (count_slot==COUNT_PAGE_COUNT || count_is_newer(r[1],count_total))){
            count_slot=i;count_total=r[1];
        }
    }
    debug_count_total=count_total;
    debug_boot_count=(uint16_t)count_total;
}
static bool count_save(uint32_t total)
{
    uint32_t slot=count_next_slot(count_slot);
    uint32_t addr=COUNT_PAGE_BASE+slot*COUNT_PAGE_BYTES;
    uint32_t w[FLASH_PAGE_SIZE/4u];
    for(unsigned i=0;i<FLASH_PAGE_SIZE/4u;i++)w[i]=0xffffffffu;
    count_record_make(w,total);
    FLASH_EraseInitTypeDef e={0};
    e.TypeErase=FLASH_TYPEERASE_PAGEERASE;e.PageAddress=addr;e.NbPages=1;
    uint32_t fault=0;
    if(HAL_FLASH_Unlock()!=HAL_OK)return false;
    bool ok=HAL_FLASH_Erase(&e,&fault)==HAL_OK &&
            HAL_FLASH_Program(FLASH_TYPEPROGRAM_PAGE,addr,w)==HAL_OK;
    HAL_FLASH_Lock();
    const uint32_t *r=(const uint32_t*)(uintptr_t)addr;
    if(!ok||!count_record_valid(r)||r[1]!=total)return false;
    count_slot=slot;count_total=total;
    debug_count_total=total;debug_boot_count=(uint16_t)total;
    return true;
}
/* Recheck supply after RF; do not write flash during RF or at low voltage. */
static bool count_voltage_ok(void)
{
    uint16_t ref=0;
    if(!adc_init())return false;
    bool ok=adc_read(ADC_CHANNEL_VREFINT,&ref);
    HAL_ADC_DeInit(&adc);
    if(!ok||ref<1000u||ref>3000u)return false;
    uint32_t mv=(VREF_NOMINAL_MV*4095u+ref/2u)/ref;
    return mv>=MIN_COUNT_FLASH_MV;
}
/* I2C slave: write A1 ID_H ID_L XOR; STOP; after 100ms read 4 bytes.
   Read response: status ID_H ID_L XOR. A0 00 00 A0 requests current ID. */
static void id_service(void)
{
    __HAL_RCC_I2C_CLK_ENABLE();
    i2c.Instance=I2C1;i2c.Init.ClockSpeed=100000;i2c.Init.DutyCycle=I2C_DUTYCYCLE_2;
    i2c.Init.OwnAddress1=I2C_ADDRESS<<1;
    i2c.Init.GeneralCallMode=I2C_GENERALCALL_DISABLE;i2c.Init.NoStretchMode=I2C_NOSTRETCH_DISABLE;
    if(HAL_I2C_Init(&i2c)!=HAL_OK)return;
    uint8_t cmd[4];
    if(HAL_I2C_Slave_Receive(&i2c,cmd,4,I2C_WINDOW_MS)==HAL_OK){
        uint8_t status=1;
        if((cmd[0]^cmd[1]^cmd[2])==cmd[3]){
            if(cmd[0]==0xa0 && cmd[1]==0 && cmd[2]==0)status=0;
            if(cmd[0]==0xa1){
                uint16_t id=(uint16_t)(((uint16_t)cmd[1]<<8)|cmd[2]);
                if(id==0u||id==65535u)status=1;
                else if(id==sensor_id)status=0;
                else if(debug_vsw<MIN_FLASH_MV)status=2;
                else status=id_save(id)?0:3;
            }
        }
        uint8_t r[4]={status,(uint8_t)(sensor_id>>8),(uint8_t)sensor_id,0};
        r[3]=r[0]^r[1]^r[2];
        (void)HAL_I2C_Slave_Transmit(&i2c,r,4,1000);
    }
    HAL_I2C_DeInit(&i2c);
    __HAL_RCC_I2C_CLK_DISABLE();
}
static bool aux_high(void){return HAL_GPIO_ReadPin(GPIOB,AUX)==GPIO_PIN_SET;}
static bool aux_wait(bool high,uint32_t timeout)
{
    uint32_t start=HAL_GetTick();
    while(aux_high()!=high){if(HAL_GetTick()-start>=timeout)return false;}
    return true;
}
static bool mode_set(bool config)
{
    if(!aux_wait(true,2000))return false;
    HAL_Delay(2);
    HAL_GPIO_WritePin(GPIOA,MODE_PINS,config?GPIO_PIN_SET:GPIO_PIN_RESET);
    HAL_Delay(20);
    if(!aux_wait(true,2000))return false;
    HAL_Delay(2);return true;
}
static void uart_drain(void)
{
    uint8_t b;
    for(unsigned i=0;i<32;i++){if(HAL_UART_Receive(&uart,&b,1,2)!=HAL_OK)break;}
    __HAL_UART_CLEAR_OREFLAG(&uart);
}
/* Allow settling between complete configuration transactions, not between bytes. */
static bool reg_prepare(void)
{
    if(!aux_wait(true,1000))return false;
    HAL_Delay(30);
    uart_drain();
    return aux_wait(true,1000);
}
static bool reg_read_once(uint8_t reg,uint8_t *v,uint8_t n)
{
    uint8_t cmd[3]={0xc1,reg,n},rx[11]={0};
    debug_reg_addr=reg;debug_reg_len=n;
    for(unsigned i=0;i<11;i++)debug_reg_reply[i]=0;
    debug_reg_reason=1;
    if(n>8 || !reg_prepare())return false;
    debug_reg_reason=2;
    if(HAL_UART_Transmit(&uart,cmd,3,100)!=HAL_OK)return false;
    HAL_StatusTypeDef st=HAL_UART_Receive(&uart,rx,(uint16_t)(n+3),500);
    for(unsigned i=0;i<11;i++)debug_reg_reply[i]=rx[i];
    debug_reg_reason=3;
    if(st!=HAL_OK)return false;
    debug_reg_reason=4;
    if(rx[0]!=0xc1||rx[1]!=reg||rx[2]!=n)return false;
    debug_reg_reason=5;
    if(!aux_wait(true,1000))return false;
    memcpy(v,rx+3,n);
    debug_reg_reason=0;return true;
}
static bool reg_read(uint8_t reg,uint8_t *v,uint8_t n)
{
    for(unsigned attempt=0;attempt<3;attempt++){
        if(reg_read_once(reg,v,n))return true;
    }
    return false;
}
static bool read_config6(uint8_t *v)
{
    if(reg_read(0,v,6))return true;
    /* Some failures only affect a multi-byte response. Read individual registers. */
    for(uint8_t i=0;i<6;i++){
        if(!reg_read(i,&v[i],1)){debug_error_led=(uint8_t)(16u+i);return false;}
    }
    return true;
}
static bool reg_write(uint8_t reg,const uint8_t *v,uint8_t n,uint8_t compare_n)
{
    uint8_t cmd[11]={0xc0,reg,n},rx[11]={0};
    if(n>8||compare_n>n||!reg_prepare())return false;
    memcpy(cmd+3,v,n);
    if(HAL_UART_Transmit(&uart,cmd,(uint16_t)(n+3),100)!=HAL_OK ||
       HAL_UART_Receive(&uart,rx,(uint16_t)(n+3),1000)!=HAL_OK)return false;
    return rx[0]==0xc1&&rx[1]==reg&&rx[2]==n&&memcmp(rx+3,v,compare_n)==0&&aux_wait(true,1000);
}
static bool e220_config(void)
{
    uint8_t current[6],ext;
    uint8_t want[8]={(uint8_t)(sensor_id>>8),(uint8_t)sensor_id,0x70,0xe1,LORA_CHANNEL,0xc7,0,0};
    debug_error_led=6;
    if(!mode_set(true))return false;
    uart_drain();
    debug_error_led=7;
    if(!reg_read(0x09,&ext,1))return false;
    debug_e220_ext=ext;
    debug_error_led=8;
    if(ext&0x40u)return false; /* strict mode not supported */
    /* Enable low voltage mode if needed; preserve other bits. */
    if(ext&0x80u){
        debug_error_led=9;
        if(debug_vsw<MIN_FLASH_MV)return false;
        ext&=0x7fu;
        uint8_t check;
        debug_error_led=10;
        if(!reg_write(0x09,&ext,1,1)||!reg_read(0x09,&check,1)||check!=ext)return false;
    }
    debug_error_led=11;
    if(!read_config6(current))return false;
    for(unsigned i=0;i<6;i++)debug_e220_current[i]=current[i];
    if(FORCE_E220_WRITE||memcmp(current,want,6)!=0){
        debug_error_led=9;
        if(debug_vsw<MIN_FLASH_MV)return false;
        debug_error_led=12;
        if(!reg_write(0,want,8,6)||!read_config6(current)||memcmp(current,want,6)!=0)return false;
    }
    debug_error_led=13;
    return mode_set(false);
}
static bool e220_send(const uint8_t *p)
{
    if(!aux_wait(true,1000))return false;
    bool busy=false;
    /* Sample AUX during transmission too; maintain UART byte spacing below 3ms. */
    for(unsigned i=0;i<FRAME_SIZE;i++){
        uint8_t b=p[i];
        if(HAL_UART_Transmit(&uart,&b,1,50)!=HAL_OK)return false;
        if(!aux_high())busy=true;
    }
    if(!busy&&!aux_wait(false,150))return false;
    if(!aux_wait(true,3000))return false;
    /* AUX high alone can mean RF buffer hand-off. Guard then request sleep.
       No gateway ACK exists; verify timing and carrier-sense behavior on bench. */
    HAL_Delay(LORA_RF_GUARD_MS);
    if(!mode_set(true))return false;
    HAL_Delay(100);
    return aux_wait(true,2000);
}
static void shutdown(void)
{
    led(false);
#if !BENCH_MODE
    HAL_GPIO_WritePin(GPIOB,DONE,GPIO_PIN_SET);
    HAL_Delay(100); /* if external power bypasses TPL5110, end pulse then idle */
    HAL_GPIO_WritePin(GPIOB,DONE,GPIO_PIN_RESET);
#endif
    for(;;){__WFI();}
}
/* Release never loops blinking on error. Bench/commission keep power for diagnostics.
   Use stable external 3.3 V and J6 service bypass for service profiles. */
static void report_failure(int32_t result, uint8_t pulses)
{
    debug_result=result;
    debug_error_led=pulses;
    led(false);
#if BENCH_MODE
    HAL_GPIO_WritePin(GPIOB,DONE,GPIO_PIN_RESET);
    for(;;){
        HAL_Delay(1500);
        blink(pulses,180);
    }
#else
    shutdown();
#endif
}
int main(void)
{
    SystemCoreClockUpdate();
    HAL_Init();
    gpio_init();
    blink(1,80);
    id_load();
    count_load();
    HAL_Delay(250); /* allow battery divider and E220 startup to settle */
    if(!measure()){report_failure(-1,3);}
    if(debug_vsw<MIN_RUN_MV){report_failure(-2,4);}
    id_service();debug_id=sensor_id;
    if(!uart_init()){report_failure(-3,5);}
    if(!e220_config()){report_failure(-3,debug_error_led);}
    debug_error_led=0;
    uint8_t frame[FRAME_SIZE];
    /* Send prospective count, commit it only after local TX completion. */
    uint32_t next=count_total+1u;
    make_frame(frame,sensor_id,debug_water,(uint16_t)next,(float)debug_mv);
    for(unsigned i=0;i<FRAME_SIZE;i++)debug_frame[i]=frame[i];
    if(!e220_send(frame)){report_failure(-4,14);}
    if(!count_voltage_ok()||!count_save(next)){
        /* A packet may already have gone out; next boot can reuse this number. */
        report_failure(-5,15);
    }
    debug_result=1;debug_error_led=0;blink(2,80);shutdown();
    return 0;
}
