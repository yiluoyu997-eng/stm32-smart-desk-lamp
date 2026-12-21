/**
  ******************************************************************************
  * @file    Templates/Src/main.c
  * @author  MCD Application Team
  * @brief   Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2017 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "lamp_core.h"
#include "presence_gate.h"
#include "alarm_gate.h"
#include <stdio.h>
#include <string.h>

#define PWM_TIMER_PRESCALER 99U
#define PWM_TIMER_PERIOD 999U
#define PWM_COMMAND_BUFFER_SIZE 24U
#define FADE_RAMP_MS 4000U
#define FADE_PHASE_MS (2U * FADE_RAMP_MS)
#define AUTO_SAMPLE_MS 200U /* Fast response for hardware testing. */
#define AUTO_LOW_LUX 250U
#define AUTO_HIGH_LUX 350U
#define AUTO_STEP_PERCENT 25U

/** @addtogroup STM32F4xx_HAL_Examples
  * @{
  */

/** @addtogroup Templates
  * @{
  */

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
static UART_HandleTypeDef huart2;
static UART_HandleTypeDef huart1;
static I2C_HandleTypeDef hi2c1;
static TIM_HandleTypeDef htim1;
static TIM_HandleTypeDef htim4;
static uint8_t uart2_rx_byte;
static volatile char pwm_rx_command[PWM_COMMAND_BUFFER_SIZE];
static volatile uint8_t pwm_rx_length;
static volatile uint8_t pwm_rx_ready;
static uint16_t bh1750_address = (0x23U << 1);
static uint8_t pwm_warm_percent;
static uint8_t pwm_cool_percent;
static bool fade_enabled;
static bool crossfade_enabled;
static uint32_t fade_start_ms;
static bool auto_light_enabled;
static bool auto_sensor_ready;
static bool auto_lux_initialized;
static uint32_t auto_next_sample_ms;
static uint32_t auto_filtered_lux;
static uint8_t auto_brightness_percent;
static bool smart_mode_enabled;
static PresenceGate smart_presence_gate;
static bool oled_enabled;
static uint16_t oled_address;
static uint32_t oled_next_ms;
static uint8_t oled_char_index = 112U;
static char oled_lines[7][17];
static uint8_t rtc_display_hour, rtc_display_minute, rtc_display_second;
static bool rtc_display_valid;
static AlarmGate test_alarm;
static bool alarm_active, alarm_was_auto, alarm_was_smart;
static bool alarm_countdown_armed;
static uint32_t alarm_countdown_deadline;
static uint8_t alarm_previous_warm, alarm_previous_cool;
static uint32_t alarm_started_ms;
static bool buzzer_active;
static uint32_t buzzer_end_ms;
static int32_t sht_temp10;
static uint32_t sht_rh10;
static bool sht_valid;
static uint32_t sht_last_ok;
/* Private function prototypes -----------------------------------------------*/
static void SystemClock_Config(void);
static void Bringup_Init(void);
static void Bringup_Send(const uint8_t *data, uint16_t size);
static void PWM_Init(void);
static void PWM_TimerInit(TIM_HandleTypeDef *timer, TIM_TypeDef *instance);
static void PWM_CommandPoll(void);
static void PWM_ProcessCommand(const char *command);
static bool PWM_ParseDuty(const char *command, const char *prefix, uint8_t *duty);
static void PWM_SetDuty(TIM_HandleTypeDef *timer, uint8_t duty);
static void PWM_Report(void);
static void PWM_FadeUpdate(uint32_t now_ms);
static bool BH1750_Init(void);
static void BH1750_Report(void);
static void AutoLight_Update(uint32_t now_ms);
static void LD2410_Init(void);
static void LD2410_Poll(void);
static void LD2410_Report(void);
static void OLED_Update(uint32_t now_ms);
static void SHT_Update(uint32_t now_ms);
static void RTC_Update(uint32_t now_ms);
static void Encoder_Init(void);
static void Encoder_Poll(uint32_t now_ms);
static void Buzzer_Init(void);
static void Alarm_Update(uint32_t now_ms);
static void Alarm_Stop(void);
static void Error_Handler(void);

static uint8_t ld2410_frame[64];
static uint8_t ld2410_frame_length;
static uint8_t ld2410_target_state = 0xFFU;
static uint32_t ld2410_frame_count;
static uint32_t ld2410_byte_count;
static uint32_t ld2410_error_count;
static uint32_t ld2410_last_frame_ms;

/* Private functions ---------------------------------------------------------*/

/**
  * @brief  Main program
  * @param  None
  * @retval None
  */
int main(void)
{
  LampController lamp;
  LampConfig lamp_config = LampConfig_Default();
  LampInputs inputs = {0U, false, LAMP_PRESENCE_UNKNOWN, false};
  uint32_t next_control_ms = 0U;
  uint32_t next_led_ms = 0U;
  uint32_t next_heartbeat_ms = 0U;
  uint32_t next_ld2410_ms = 0U;
  static const uint8_t startup_message[] = "SMARTLAMP BRINGUP OK\r\n";
  static const uint8_t heartbeat_message[] = "SMARTLAMP HEARTBEAT\r\n";

  /* STM32F4xx HAL library initialization:
       - Configure the Flash prefetch, Flash preread and Buffer caches
       - Systick timer is configured by default as source of time base, but user
             can eventually implement his proper time base source (a general purpose
             timer for example or other time source), keeping in mind that Time base
             duration should be kept 1ms since PPP_TIMEOUT_VALUEs are defined and
             handled in milliseconds basis.
       - Low Level Initialization
     */
  HAL_Init();

  /* Configure the System clock to 100 MHz */
  SystemClock_Config();

  /* Safe board-only bring-up: LD2 on PA5 and ST-LINK VCP on USART2. */
  Bringup_Init();
  Bringup_Send(startup_message, (uint16_t)(sizeof(startup_message) - 1U));
  PWM_Init();
  PWM_Report();
  LD2410_Init();
  Encoder_Init();
  Buzzer_Init();
  AlarmGate_Init(&test_alarm);

  LampController_Init(&lamp, &lamp_config);

  /* Bring up the display and the existing smart control after standalone power-on. */
  PWM_ProcessCommand("OLED");
  PWM_ProcessCommand("SMART");

  /* Add your application code here
     */


  /* Infinite loop */
  while (1)
  {
    uint32_t now_ms = HAL_GetTick();
    PWM_CommandPoll();
    PWM_FadeUpdate(HAL_GetTick());
    AutoLight_Update(HAL_GetTick());
    LD2410_Poll();
    SHT_Update(HAL_GetTick());
    RTC_Update(HAL_GetTick());
    Alarm_Update(HAL_GetTick());
    Encoder_Poll(HAL_GetTick());
    if (buzzer_active && (int32_t)(HAL_GetTick()-buzzer_end_ms)>=0) {
      HAL_GPIO_WritePin(GPIOC,GPIO_PIN_0,GPIO_PIN_RESET);
      buzzer_active=false;
    }
    OLED_Update(HAL_GetTick());
    if ((int32_t)(now_ms - next_control_ms) >= 0)
    {
      (void)LampController_Update(&lamp, &inputs, now_ms);
      next_control_ms = now_ms + 50U;
    }

    if ((int32_t)(now_ms - next_led_ms) >= 0)
    {
      HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);
      next_led_ms = now_ms + 500U;
    }

    if ((int32_t)(now_ms - next_heartbeat_ms) >= 0)
    {
      Bringup_Send(heartbeat_message, (uint16_t)(sizeof(heartbeat_message) - 1U));
      next_heartbeat_ms = now_ms + 1000U;
    }

    if ((int32_t)(now_ms - next_ld2410_ms) >= 0)
    {
      LD2410_Report();
      next_ld2410_ms = now_ms + 1000U;
    }
  }
}

static void Bringup_Init(void)
{
  GPIO_InitTypeDef gpio_init = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_USART2_CLK_ENABLE();

  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_RESET);
  gpio_init.Pin = GPIO_PIN_5;
  gpio_init.Mode = GPIO_MODE_OUTPUT_PP;
  gpio_init.Pull = GPIO_NOPULL;
  gpio_init.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &gpio_init);

  gpio_init.Pin = GPIO_PIN_2 | GPIO_PIN_3;
  gpio_init.Mode = GPIO_MODE_AF_PP;
  gpio_init.Pull = GPIO_PULLUP;
  gpio_init.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  gpio_init.Alternate = GPIO_AF7_USART2;
  HAL_GPIO_Init(GPIOA, &gpio_init);

  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200U;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }

  HAL_NVIC_SetPriority(USART2_IRQn, 5U, 0U);
  HAL_NVIC_EnableIRQ(USART2_IRQn);
  if (HAL_UART_Receive_IT(&huart2, &uart2_rx_byte, 1U) != HAL_OK)
  {
    Error_Handler();
  }
}

static void Bringup_Send(const uint8_t *data, uint16_t size)
{
  if (HAL_UART_Transmit(&huart2, (uint8_t *)data, size, 50U) != HAL_OK)
  {
    Error_Handler();
  }
}

static void PWM_Init(void)
{
  GPIO_InitTypeDef gpio_init = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_TIM1_CLK_ENABLE();
  __HAL_RCC_TIM4_CLK_ENABLE();

  /* Hold both output pins low before switching them to timer alternate function. */
  gpio_init.Pin = GPIO_PIN_8;
  gpio_init.Mode = GPIO_MODE_OUTPUT_PP;
  gpio_init.Pull = GPIO_NOPULL;
  gpio_init.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &gpio_init);
  HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET);

  gpio_init.Pin = GPIO_PIN_6;
  HAL_GPIO_Init(GPIOB, &gpio_init);
  HAL_GPIO_WritePin(GPIOB, GPIO_PIN_6, GPIO_PIN_RESET);

  gpio_init.Mode = GPIO_MODE_AF_PP;
  gpio_init.Speed = GPIO_SPEED_FREQ_MEDIUM;
  gpio_init.Alternate = GPIO_AF1_TIM1;
  gpio_init.Pin = GPIO_PIN_8;
  HAL_GPIO_Init(GPIOA, &gpio_init);

  gpio_init.Alternate = GPIO_AF2_TIM4;
  gpio_init.Pin = GPIO_PIN_6;
  HAL_GPIO_Init(GPIOB, &gpio_init);

  PWM_TimerInit(&htim1, TIM1);
  PWM_TimerInit(&htim4, TIM4);
}

static void PWM_TimerInit(TIM_HandleTypeDef *timer, TIM_TypeDef *instance)
{
  TIM_OC_InitTypeDef output_config = {0};

  timer->Instance = instance;
  timer->Init.Prescaler = PWM_TIMER_PRESCALER;
  timer->Init.CounterMode = TIM_COUNTERMODE_UP;
  timer->Init.Period = PWM_TIMER_PERIOD;
  timer->Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  timer->Init.RepetitionCounter = 0U;
  timer->Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_PWM_Init(timer) != HAL_OK)
  {
    Error_Handler();
  }

  output_config.OCMode = TIM_OCMODE_PWM1;
  output_config.Pulse = 0U;
  output_config.OCPolarity = TIM_OCPOLARITY_HIGH;
  output_config.OCFastMode = TIM_OCFAST_DISABLE;
  if (HAL_TIM_PWM_ConfigChannel(timer, &output_config, TIM_CHANNEL_1) != HAL_OK ||
      HAL_TIM_PWM_Start(timer, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
}

static void PWM_CommandPoll(void)
{
  char command[PWM_COMMAND_BUFFER_SIZE];
  uint8_t command_length;

  __disable_irq();
  if (pwm_rx_ready == 0U)
  {
    __enable_irq();
    return;
  }

  command_length = pwm_rx_length;
  for (uint8_t index = 0U; index < command_length; index++)
  {
    command[index] = pwm_rx_command[index];
  }
  command[command_length] = '\0';
  pwm_rx_length = 0U;
  pwm_rx_ready = 0U;
  __enable_irq();

  if (command_length > 0U)
  {
    PWM_ProcessCommand(command);
  }
}

void USART2_IRQHandler(void)
{
  HAL_UART_IRQHandler(&huart2);
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART2)
  {
    if (pwm_rx_ready == 0U)
    {
      if (uart2_rx_byte == '\r' || uart2_rx_byte == '\n')
      {
        if (pwm_rx_length > 0U)
        {
          pwm_rx_ready = 1U;
        }
      }
      else if (pwm_rx_length < (PWM_COMMAND_BUFFER_SIZE - 1U))
      {
        pwm_rx_command[pwm_rx_length++] = (char)uart2_rx_byte;
      }
      else
      {
        pwm_rx_length = 0U;
      }
    }

    (void)HAL_UART_Receive_IT(&huart2, &uart2_rx_byte, 1U);
  }
}

static void Buzzer_Init(void)
{
  GPIO_InitTypeDef gpio={0};
  __HAL_RCC_GPIOC_CLK_ENABLE();
  HAL_GPIO_WritePin(GPIOC,GPIO_PIN_0,GPIO_PIN_RESET);
  gpio.Pin=GPIO_PIN_0; gpio.Mode=GPIO_MODE_OUTPUT_PP; gpio.Pull=GPIO_NOPULL; gpio.Speed=GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC,&gpio);
}

static void Encoder_Init(void)
{
  GPIO_InitTypeDef gpio = {0};
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  gpio.Mode = GPIO_MODE_INPUT; gpio.Pull = GPIO_PULLUP;
  gpio.Pin = GPIO_PIN_6 | GPIO_PIN_7; HAL_GPIO_Init(GPIOA, &gpio);
  gpio.Pin = GPIO_PIN_0; HAL_GPIO_Init(GPIOB, &gpio);
}

static void Encoder_Poll(uint32_t now_ms)
{
  static const int8_t transition[16] = {0,1,-1,0,-1,0,0,1,1,0,0,-1,0,-1,1,0};
  static uint32_t next_ms, key_changed_ms;
  static uint8_t previous = 0xFFU, key_raw = 1U, key_stable = 1U;
  static int8_t movement;
  uint8_t ab, key;
  int16_t brightness;
  if ((int32_t)(now_ms-next_ms)<0) return;
  next_ms=now_ms+2U;
  ab=(HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_6)?1U:0U) | (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_7)?2U:0U);
  key=HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_0)?1U:0U;
  if (previous==0xFFU) previous=ab;
  if (ab != previous) {
    int8_t delta=transition[(previous<<2)|ab];
    previous=ab;
    if (!delta) movement=0;
    else movement=(int8_t)(movement+delta);
    if (!alarm_active && (movement >= 4 || movement <= -4)) {
      brightness=(int16_t)pwm_warm_percent+(int16_t)pwm_cool_percent;
      brightness += movement > 0 ? 10 : -10;
      if (brightness<0) brightness=0;
      if (brightness>100) brightness=100;
      movement=0; fade_enabled=false; crossfade_enabled=false; auto_light_enabled=false;
      pwm_warm_percent=(uint8_t)((brightness+1)/2);
      pwm_cool_percent=(uint8_t)(brightness/2);
      PWM_SetDuty(&htim1,pwm_warm_percent); PWM_SetDuty(&htim4,pwm_cool_percent);
      Bringup_Send((const uint8_t *)"MODE MANUAL\r\n",13U); PWM_Report();
    }
  }
  if (key != key_raw) { key_raw=key; key_changed_ms=now_ms; }
  if (key_raw != key_stable && now_ms-key_changed_ms >= 30U) {
    key_stable=key_raw;
    if (key_stable==0U) {
      if (alarm_active) { Alarm_Stop(); return; }
      HAL_GPIO_WritePin(GPIOC,GPIO_PIN_0,GPIO_PIN_SET);
      buzzer_active=true; buzzer_end_ms=now_ms+80U;
      if (auto_light_enabled && smart_mode_enabled) {
        auto_light_enabled=false; fade_enabled=false; crossfade_enabled=false;
        Bringup_Send((const uint8_t *)"MODE MANUAL\r\n",13U); PWM_Report();
      } else PWM_ProcessCommand("SMART");
    }
  }
}

static void Alarm_Stop(void)
{
  alarm_active=false;
  buzzer_active=false;
  HAL_GPIO_WritePin(GPIOC,GPIO_PIN_0,GPIO_PIN_RESET);
  pwm_warm_percent=alarm_previous_warm; pwm_cool_percent=alarm_previous_cool;
  PWM_SetDuty(&htim1,pwm_warm_percent); PWM_SetDuty(&htim4,pwm_cool_percent);
  if (alarm_was_auto) PWM_ProcessCommand(alarm_was_smart ? "SMART" : "AUTO");
  Bringup_Send((const uint8_t *)"ALARM STOP\r\n",12U);
}

static void Alarm_Update(uint32_t now_ms)
{
  if (!alarm_active && ((alarm_countdown_armed && (int32_t)(now_ms-alarm_countdown_deadline)>=0) ||
      AlarmGate_Check(&test_alarm,rtc_display_valid,rtc_display_hour,rtc_display_minute))) {
    alarm_countdown_armed=false;
    alarm_previous_warm=pwm_warm_percent; alarm_previous_cool=pwm_cool_percent;
    alarm_was_auto=auto_light_enabled; alarm_was_smart=smart_mode_enabled;
    auto_light_enabled=false; fade_enabled=false; crossfade_enabled=false;
    alarm_started_ms=now_ms; alarm_active=true; buzzer_active=false;
    pwm_warm_percent=0U; pwm_cool_percent=0U;
    PWM_SetDuty(&htim1,pwm_warm_percent); PWM_SetDuty(&htim4,pwm_cool_percent);
    Bringup_Send((const uint8_t *)"ALARM START\r\n",13U);
  }
  if (!alarm_active) return;
  if (now_ms-alarm_started_ms >= 60000U) { Alarm_Stop(); return; }
  {
    uint32_t phase=(now_ms-alarm_started_ms)%4000U;
    uint8_t duty=(uint8_t)((phase<2000U ? phase : 4000U-phase)*25U/2000U);
    if (duty!=pwm_warm_percent || duty!=pwm_cool_percent) {
      pwm_warm_percent=duty; pwm_cool_percent=duty;
      PWM_SetDuty(&htim1,duty); PWM_SetDuty(&htim4,duty);
    }
  }
}

static void RTC_Update(uint32_t now_ms)
{
  static uint32_t next_ms;
  uint8_t time_data[3], status;
  if (!oled_enabled || (int32_t)(now_ms-next_ms)<0) return;
  next_ms=now_ms+1000U;
  rtc_display_valid=HAL_I2C_Mem_Read(&hi2c1,0x68U<<1,0U,I2C_MEMADD_SIZE_8BIT,time_data,3U,20U)==HAL_OK &&
    HAL_I2C_Mem_Read(&hi2c1,0x68U<<1,0x0FU,I2C_MEMADD_SIZE_8BIT,&status,1U,20U)==HAL_OK &&
    !(status&0x80U) && !(time_data[2]&0x40U);
  if (rtc_display_valid) {
    rtc_display_second=(uint8_t)(((time_data[0]>>4)*10U)+(time_data[0]&15U));
    rtc_display_minute=(uint8_t)(((time_data[1]>>4)*10U)+(time_data[1]&15U));
    rtc_display_hour=(uint8_t)(((time_data[2]>>4)*10U)+(time_data[2]&15U));
    rtc_display_valid=rtc_display_second<60U && rtc_display_minute<60U && rtc_display_hour<24U;
  }
}

static void SHT_Update(uint32_t now_ms)
{
  static uint32_t next_ms;
  static bool pending;
  static uint16_t addr = (0x44U << 1);
  uint8_t cmd[2]={0x24U,0x00U}, data[6], crc;
  bool ok=true;
  if (!oled_enabled || (int32_t)(now_ms-next_ms)<0) return;
  if (!pending) {
    if (HAL_I2C_Master_Transmit(&hi2c1,addr,cmd,2U,20U) != HAL_OK) {
      addr = addr == (0x44U << 1) ? (0x45U << 1) : (0x44U << 1);
      sht_valid=false; next_ms=now_ms+2000U; return;
    }
    pending=true; next_ms=now_ms+20U; return;
  }
  pending=false; next_ms=now_ms+2000U;
  if (HAL_I2C_Master_Receive(&hi2c1,addr,data,6U,20U)!=HAL_OK) ok=false;
  if (ok) for (unsigned int j=0U;j<2U;j++) {
    crc=0xFFU;
    for (unsigned int i=0U;i<2U;i++) {
      crc ^= data[j*3U+i];
      for (unsigned int b=0U;b<8U;b++) crc=(crc&0x80U)?(uint8_t)((crc<<1)^0x31U):(uint8_t)(crc<<1);
    }
    if (crc!=data[j*3U+2U]) ok=false;
  }
  if (ok) {
    uint32_t rt=((uint32_t)data[0]<<8)|data[1], rh=((uint32_t)data[3]<<8)|data[4];
    sht_temp10=-450+(int32_t)((1750U*rt)/65535U);
    sht_rh10=(1000U*rh)/65535U;
    sht_valid=true; sht_last_ok=now_ms;
  } else sht_valid=false;
}

static void OLED_Update(uint32_t now_ms)
{
  static const uint8_t digits[10][5] = {
    {0x3e,0x51,0x49,0x45,0x3e},{0,0x42,0x7f,0x40,0},{0x42,0x61,0x51,0x49,0x46},
    {0x21,0x41,0x45,0x4b,0x31},{0x18,0x14,0x12,0x7f,0x10},{0x27,0x45,0x45,0x45,0x39},
    {0x3c,0x4a,0x49,0x49,0x30},{1,0x71,9,5,3},{0x36,0x49,0x49,0x49,0x36},{6,0x49,0x49,0x29,0x1e}};
  static const uint8_t letters[26][5] = {
    {0x7e,9,9,9,0x7e},{0x7f,0x49,0x49,0x49,0x36},{0x3e,0x41,0x41,0x41,0x22},
    {0x7f,0x41,0x41,0x22,0x1c},{0x7f,0x49,0x49,0x49,0x41},{0x7f,9,9,9,1},
    {0x3e,0x41,0x49,0x49,0x7a},{0x7f,8,8,8,0x7f},{0,0x41,0x7f,0x41,0},
    {0x20,0x40,0x41,0x3f,1},{0x7f,8,0x14,0x22,0x41},{0x7f,0x40,0x40,0x40,0x40},
    {0x7f,2,0x0c,2,0x7f},{0x7f,4,8,0x10,0x7f},{0x3e,0x41,0x41,0x41,0x3e},
    {0x7f,9,9,9,6},{0x3e,0x41,0x51,0x21,0x5e},{0x7f,9,0x19,0x29,0x46},
    {0x46,0x49,0x49,0x49,0x31},{1,1,0x7f,1,1},{0x3f,0x40,0x40,0x40,0x3f},
    {0x1f,0x20,0x40,0x20,0x1f},{0x3f,0x40,0x38,0x40,0x3f},{0x63,0x14,8,0x14,0x63},
    {7,8,0x70,8,7},{0x61,0x51,0x49,0x45,0x43}};
  uint8_t pos[7] = {0x00,0x21,0,0,0x22,0,0};
  uint8_t data[7] = {0x40,0,0,0,0,0,0};
  char c;
  const uint8_t *glyph = NULL;
  if (!oled_enabled) return;
  if (oled_char_index >= 112U) {
    if ((int32_t)(now_ms - oled_next_ms) < 0) return;
    if (!auto_light_enabled) {
      uint8_t raw[2];
      if (!auto_sensor_ready) auto_sensor_ready = BH1750_Init();
      if (auto_sensor_ready && HAL_I2C_Master_Receive(&hi2c1, bh1750_address, raw, 2U, 100U) == HAL_OK) {
        auto_filtered_lux = ((((uint32_t)raw[0] << 8) | raw[1]) * 10U) / 12U;
        auto_lux_initialized = true;
      } else { auto_sensor_ready = false; auto_lux_initialized = false; }
    }
    if (auto_sensor_ready && auto_lux_initialized)
      (void)snprintf(oled_lines[0], sizeof(oled_lines[0]), "LUX %lu", (unsigned long)auto_filtered_lux);
    else (void)snprintf(oled_lines[0], sizeof(oled_lines[0]), "LUX UNKNOWN");
    if (ld2410_frame_count == 0U || now_ms - ld2410_last_frame_ms > 1500U || ld2410_target_state > 3U)
      (void)snprintf(oled_lines[1], sizeof(oled_lines[1]), "PERSON UNKNOWN");
    else (void)snprintf(oled_lines[1], sizeof(oled_lines[1]), "PERSON %s", ld2410_target_state ? "YES" : "NO");
    (void)snprintf(oled_lines[2], sizeof(oled_lines[2]), "MODE %s", auto_light_enabled && smart_mode_enabled ? "AUTO" : "MANUAL");
    if (sht_valid && now_ms-sht_last_ok < 6000U) {
      int32_t magnitude=sht_temp10<0 ? -sht_temp10 : sht_temp10;
      (void)snprintf(oled_lines[3],sizeof(oled_lines[3]),"TEMP %s%ld.%ld C",sht_temp10<0?"-":"",(long)(magnitude/10),(long)(magnitude%10));
      (void)snprintf(oled_lines[4],sizeof(oled_lines[4]),"HUM %lu.%lu PCT",(unsigned long)(sht_rh10/10U),(unsigned long)(sht_rh10%10U));
    } else {
      (void)snprintf(oled_lines[3],sizeof(oled_lines[3]),"TEMP UNKNOWN");
      (void)snprintf(oled_lines[4],sizeof(oled_lines[4]),"HUM UNKNOWN");
    }
    if (rtc_display_valid) (void)snprintf(oled_lines[5],sizeof(oled_lines[5]),"TIME %02u:%02u:%02u",rtc_display_hour,rtc_display_minute,rtc_display_second);
    else (void)snprintf(oled_lines[5],sizeof(oled_lines[5]),"TIME UNKNOWN");
    if (alarm_active) (void)snprintf(oled_lines[6],sizeof(oled_lines[6]),"ALARM RING");
    else if (alarm_countdown_armed) (void)snprintf(oled_lines[6],sizeof(oled_lines[6]),"ALARM WAIT");
    else if (test_alarm.armed) (void)snprintf(oled_lines[6],sizeof(oled_lines[6]),"ALARM %02u:%02u",test_alarm.hour,test_alarm.minute);
    else (void)snprintf(oled_lines[6],sizeof(oled_lines[6]),"ALARM OFF");
    for (unsigned int row=0U; row<7U; row++) { size_t n=strlen(oled_lines[row]); while (n<16U) oled_lines[row][n++]=' '; oled_lines[row][16]='\0'; }
    oled_char_index=0U;
    oled_next_ms=now_ms+1000U;
  }
  c=oled_lines[oled_char_index / 16U][oled_char_index % 16U];
  if (c >= '0' && c <= '9') glyph=digits[c-'0'];
  else if (c >= 'A' && c <= 'Z') glyph=letters[c-'A'];
  if (glyph) memcpy(&data[1], glyph, 5U);
  else if (c == '.') data[3]=0x60U;
  else if (c == '-') data[3]=0x08U;
  else if (c == ':') data[3]=0x36U;
  pos[2]=(uint8_t)((oled_char_index % 16U)*6U); pos[3]=(uint8_t)(pos[2]+5U);
  pos[5]=pos[6]=(uint8_t)(oled_char_index / 16U);
  if (HAL_I2C_Master_Transmit(&hi2c1, oled_address, pos, sizeof(pos), 20U) != HAL_OK ||
      HAL_I2C_Master_Transmit(&hi2c1, oled_address, data, sizeof(data), 20U) != HAL_OK) oled_enabled=false;
  oled_char_index++;
}

static void PWM_ProcessCommand(const char *command)
{
  uint8_t duty;

  if (strcmp(command, "ALARM60") == 0)
  {
    if (alarm_active) {
      const char *err="ALARM ERROR ACTIVE\r\n";
      Bringup_Send((const uint8_t *)err,(uint16_t)strlen(err));
    } else {
      test_alarm.armed=false;
      alarm_countdown_deadline=HAL_GetTick()+60000U;
      alarm_countdown_armed=true;
      const char *msg="ALARM ARMED 60S\r\n";
      Bringup_Send((const uint8_t *)msg,(uint16_t)strlen(msg));
    }
    return;
  }
  else if (strcmp(command, "ALARMTEST") == 0)
  {
    char msg[48]; int len;
    if (!rtc_display_valid || alarm_active) {
      const char *err="ALARM ERROR RTC OR ACTIVE\r\n";
      Bringup_Send((const uint8_t *)err,(uint16_t)strlen(err));
    } else {
      uint16_t m=(uint16_t)((rtc_display_hour*60U+rtc_display_minute+1U)%1440U);
      (void)AlarmGate_Arm(&test_alarm,(uint8_t)(m/60U),(uint8_t)(m%60U));
      len=snprintf(msg,sizeof(msg),"ALARM ARMED %02u:%02u\r\n",test_alarm.hour,test_alarm.minute);
      if (len>0 && (size_t)len<sizeof(msg)) Bringup_Send((const uint8_t *)msg,(uint16_t)len);
    }
    return;
  }
  else if (strcmp(command, "BEEP") == 0)
  {
    GPIO_InitTypeDef gpio={0};
    __HAL_RCC_GPIOC_CLK_ENABLE();
    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_0,GPIO_PIN_RESET);
    gpio.Pin=GPIO_PIN_0; gpio.Mode=GPIO_MODE_OUTPUT_PP; gpio.Pull=GPIO_NOPULL; gpio.Speed=GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOC,&gpio);
    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_0,GPIO_PIN_SET);
    HAL_Delay(150U);
    HAL_GPIO_WritePin(GPIOC,GPIO_PIN_0,GPIO_PIN_RESET);
    Bringup_Send((const uint8_t *)"BEEP DONE\r\n",11U);
    return;
  }
  else if (strncmp(command, "T=", 2U) == 0)
  {
    unsigned yr,mo,day,weekday,hh,mm,ss;
    uint8_t data[7], status;
    bool ok=false;
    if (sscanf(command+2,"%2u%2u%2u%1u%2u%2u%2u",&yr,&mo,&day,&weekday,&hh,&mm,&ss)==7 &&
        yr<=99U && mo>=1U && mo<=12U && day>=1U && day<=31U && weekday>=1U && weekday<=7U && hh<24U && mm<60U && ss<60U) {
      unsigned v[7]={ss,mm,hh,weekday,day,mo,yr};
      for (unsigned i=0U;i<7U;i++) data[i]=(uint8_t)(((v[i]/10U)<<4)|(v[i]%10U));
      ok=BH1750_Init();
      if (ok) ok=HAL_I2C_Mem_Write(&hi2c1,0x68U<<1,0U,I2C_MEMADD_SIZE_8BIT,data,7U,100U)==HAL_OK;
      if (ok) ok=HAL_I2C_Mem_Read(&hi2c1,0x68U<<1,0x0FU,I2C_MEMADD_SIZE_8BIT,&status,1U,100U)==HAL_OK;
      if (ok) { status &= (uint8_t)~0x80U; ok=HAL_I2C_Mem_Write(&hi2c1,0x68U<<1,0x0FU,I2C_MEMADD_SIZE_8BIT,&status,1U,100U)==HAL_OK; }
    }
    if (ok) Bringup_Send((const uint8_t *)"RTC SET OK\r\n",12U);
    else Bringup_Send((const uint8_t *)"RTC SET ERROR\r\n",15U);
    return;
  }
  else if (strcmp(command, "RTC") == 0)
  {
    uint8_t time_data[7], status;
    char msg[128]; int len;
    bool ok=BH1750_Init();
    if (ok) ok=HAL_I2C_Mem_Read(&hi2c1,0x68U<<1,0U,I2C_MEMADD_SIZE_8BIT,time_data,7U,100U)==HAL_OK;
    if (ok) ok=HAL_I2C_Mem_Read(&hi2c1,0x68U<<1,0x0FU,I2C_MEMADD_SIZE_8BIT,&status,1U,100U)==HAL_OK;
    if (ok) {
      len=snprintf(msg,sizeof(msg),"RTC RAW %02X %02X %02X %02X %02X %02X %02X STATUS %02X\r\n",time_data[0],time_data[1],time_data[2],time_data[3],time_data[4],time_data[5],time_data[6],status);
      if (len>0 && (size_t)len<sizeof(msg)) Bringup_Send((const uint8_t *)msg,(uint16_t)len);
    } else Bringup_Send((const uint8_t *)"RTC ERROR\r\n",11U);
    return;
  }
  else if (strcmp(command, "SHT") == 0)
  {
    uint8_t cmd[2] = {0x24U, 0x00U}, data[6], crc;
    uint16_t address = (0x44U << 1);
    bool ok = BH1750_Init();
    char msg[96]; int len;
    if (ok && HAL_I2C_IsDeviceReady(&hi2c1, address, 2U, 50U) != HAL_OK) address = (0x45U << 1);
    if (ok) ok = HAL_I2C_Master_Transmit(&hi2c1, address, cmd, 2U, 100U) == HAL_OK;
    if (ok) { HAL_Delay(20U); ok = HAL_I2C_Master_Receive(&hi2c1, address, data, 6U, 100U) == HAL_OK; }
    if (ok) {
      for (unsigned int j=0U; j<2U; j++) {
        crc=0xFFU;
        for (unsigned int i=0U; i<2U; i++) {
          crc ^= data[j*3U+i];
          for (unsigned int bit=0U; bit<8U; bit++) crc=(crc & 0x80U) ? (uint8_t)((crc<<1)^0x31U) : (uint8_t)(crc<<1);
        }
        if (crc != data[j*3U+2U]) ok=false;
      }
    }
    if (ok) {
      uint32_t raw_t=((uint32_t)data[0]<<8)|data[1], raw_h=((uint32_t)data[3]<<8)|data[4];
      int32_t t100=-4500 + (int32_t)((17500U*raw_t)/65535U);
      uint32_t h100=(10000U*raw_h)/65535U;
      len=snprintf(msg,sizeof(msg),"SHT OK addr=0x%02X temp_centi=%ld rh_centi=%lu CRC=OK\r\n",(unsigned)(address>>1),(long)t100,(unsigned long)h100);
      if (len>0 && (size_t)len<sizeof(msg)) Bringup_Send((const uint8_t *)msg,(uint16_t)len);
    } else Bringup_Send((const uint8_t *)"SHT ERROR communication or CRC\r\n",32U);
    return;
  }
  else if (strcmp(command, "OLED") == 0)
  {
    static const uint8_t init[] = {0x00,0xAE,0xD5,0x80,0xA8,0x3F,0xD3,0x00,0x40,0x8D,0x14,0x20,0x00,0xA1,0xC8,0xDA,0x12,0x81,0x7F,0xD9,0xF1,0xDB,0x40,0xA4,0xA6,0x21,0x00,0x7F,0x22,0x00,0x07,0xAF};
    uint8_t data[17];
    uint16_t address = (0x3CU << 1);
    bool ok = BH1750_Init();
    if (ok && HAL_I2C_IsDeviceReady(&hi2c1, address, 2U, 50U) != HAL_OK)
      address = (0x3DU << 1);
    if (ok) ok = HAL_I2C_Master_Transmit(&hi2c1, address, (uint8_t *)init, sizeof(init), 100U) == HAL_OK;
    data[0] = 0x40U;
    for (unsigned int i = 1U; i < sizeof(data); i++) data[i] = 0x00U;
    for (unsigned int i = 0U; ok && i < 64U; i++)
      ok = HAL_I2C_Master_Transmit(&hi2c1, address, data, sizeof(data), 100U) == HAL_OK;
    if (ok) { oled_address = address; oled_enabled = true; oled_next_ms = 0U; Bringup_Send((const uint8_t *)"OLED TEST SENT\r\n", 16U); }
    else Bringup_Send((const uint8_t *)"OLED TEST ERROR\r\n", 17U);
    return;
  }
  else if (strcmp(command, "OFF") == 0)
  {
    fade_enabled = false;
    crossfade_enabled = false;
    auto_light_enabled = false;
    pwm_warm_percent = 0U;
    pwm_cool_percent = 0U;
    PWM_SetDuty(&htim1, pwm_warm_percent);
    PWM_SetDuty(&htim4, pwm_cool_percent);
  }
  else if (PWM_ParseDuty(command, "WARM=", &duty))
  {
    fade_enabled = false;
    crossfade_enabled = false;
    auto_light_enabled = false;
    pwm_warm_percent = duty;
    PWM_SetDuty(&htim1, pwm_warm_percent);
  }
  else if (PWM_ParseDuty(command, "COOL=", &duty))
  {
    fade_enabled = false;
    crossfade_enabled = false;
    auto_light_enabled = false;
    pwm_cool_percent = duty;
    PWM_SetDuty(&htim4, pwm_cool_percent);
  }
  else if (strcmp(command, "FADE") == 0)
  {
    auto_light_enabled = false;
    pwm_warm_percent = 0U;
    pwm_cool_percent = 0U;
    PWM_SetDuty(&htim1, 0U);
    PWM_SetDuty(&htim4, 0U);
    fade_start_ms = HAL_GetTick();
    crossfade_enabled = false;
    fade_enabled = true;
    Bringup_Send((const uint8_t *)"FADE START\r\n", 12U);
    return;
  }
  else if (strcmp(command, "CROSS") == 0)
  {
    auto_light_enabled = false;
    pwm_warm_percent = 0U;
    pwm_cool_percent = 0U;
    PWM_SetDuty(&htim1, 0U);
    PWM_SetDuty(&htim4, 0U);
    fade_start_ms = HAL_GetTick();
    fade_enabled = true;
    crossfade_enabled = true;
    Bringup_Send((const uint8_t *)"CROSS START\r\n", 13U);
    return;
  }
  else if (strcmp(command, "AUTO") == 0 || strcmp(command, "SMART") == 0)
  {
    uint16_t combined = (uint16_t)pwm_warm_percent + pwm_cool_percent;
    fade_enabled = false;
    crossfade_enabled = false;
    auto_brightness_percent = combined > 100U ? 100U : (uint8_t)combined;
    auto_sensor_ready = false;
    auto_lux_initialized = false;
    auto_next_sample_ms = HAL_GetTick();
    auto_light_enabled = true;
    smart_mode_enabled = strcmp(command, "SMART") == 0;
    if (smart_mode_enabled)
    {
      static const uint8_t started[] = "SMART START\r\n";
      PresenceGate_Init(&smart_presence_gate, HAL_GetTick(), ld2410_frame_count,
                        ld2410_error_count);
      Bringup_Send(started, (uint16_t)(sizeof(started) - 1U));
    }
    else
    {
      static const uint8_t started[] = "AUTO START\r\n";
      Bringup_Send(started, (uint16_t)(sizeof(started) - 1U));
    }
    return;
  }
  else
  {
    char error_message[96];
    int message_length = snprintf(error_message, sizeof(error_message),
                                  "PWM ERROR: cmd=[%s], use WARM, COOL, OFF, FADE, CROSS, AUTO, SMART\r\n",
                                  command);
    if (message_length > 0 && (size_t)message_length < sizeof(error_message))
    {
      Bringup_Send((const uint8_t *)error_message, (uint16_t)message_length);
    }
    return;
  }

  PWM_Report();
}

static void PWM_FadeUpdate(uint32_t now_ms)
{
  uint32_t elapsed;
  uint32_t phase;
  uint8_t duty;
  uint8_t warm;
  uint8_t cool;

  if (!fade_enabled)
  {
    return;
  }

  elapsed = now_ms - fade_start_ms;
  if (crossfade_enabled)
  {
    if (elapsed < 2000U)
    {
      cool = (uint8_t)((elapsed * 100U) / 2000U);
      warm = 0U;
    }
    else
    {
      phase = (elapsed - 2000U) % FADE_PHASE_MS;
      warm = (phase <= FADE_RAMP_MS)
               ? (uint8_t)((phase * 100U) / FADE_RAMP_MS)
               : (uint8_t)(((FADE_PHASE_MS - phase) * 100U) / FADE_RAMP_MS);
      cool = (uint8_t)(100U - warm);
    }
  }
  else
  {
    elapsed %= (2U * FADE_PHASE_MS);
    phase = elapsed % FADE_PHASE_MS;
    duty = (phase <= FADE_RAMP_MS)
             ? (uint8_t)((phase * 100U) / FADE_RAMP_MS)
             : (uint8_t)(((FADE_PHASE_MS - phase) * 100U) / FADE_RAMP_MS);
    cool = (elapsed < FADE_PHASE_MS) ? duty : 0U;
    warm = (elapsed < FADE_PHASE_MS) ? 0U : duty;
  }

  if (pwm_warm_percent != warm || pwm_cool_percent != cool)
  {
    pwm_warm_percent = warm;
    pwm_cool_percent = cool;
    PWM_SetDuty(&htim1, warm);
    PWM_SetDuty(&htim4, cool);
  }
}

static bool PWM_ParseDuty(const char *command, const char *prefix, uint8_t *duty)
{
  const char *cursor;
  uint16_t value = 0U;

  if (strncmp(command, prefix, strlen(prefix)) != 0)
  {
    return false;
  }

  cursor = command + strlen(prefix);
  if (*cursor == '\0')
  {
    return false;
  }

  while (*cursor != '\0')
  {
    if (*cursor < '0' || *cursor > '9')
    {
      return false;
    }
    value = (uint16_t)(value * 10U + (uint16_t)(*cursor - '0'));
    if (value > 100U)
    {
      return false;
    }
    cursor++;
  }

  *duty = (uint8_t)value;
  return true;
}

static void PWM_SetDuty(TIM_HandleTypeDef *timer, uint8_t duty)
{
  uint32_t period_ticks = __HAL_TIM_GET_AUTORELOAD(timer) + 1U;
  uint32_t compare_value = (period_ticks * (uint32_t)duty) / 100U;
  __HAL_TIM_SET_COMPARE(timer, TIM_CHANNEL_1, compare_value);
}

static void PWM_Report(void)
{
  char message[48];
  int message_length = snprintf(message, sizeof(message),
                                "PWM WARM=%u%% COOL=%u%%\r\n",
                                (unsigned int)pwm_warm_percent,
                                (unsigned int)pwm_cool_percent);

  if (message_length > 0)
  {
    Bringup_Send((const uint8_t *)message, (uint16_t)message_length);
  }
}

static bool BH1750_Init(void)
{
  GPIO_InitTypeDef gpio_init = {0};
  uint8_t command;

  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_I2C1_CLK_ENABLE();

  gpio_init.Pin = GPIO_PIN_8 | GPIO_PIN_9;
  gpio_init.Mode = GPIO_MODE_AF_OD;
  gpio_init.Pull = GPIO_PULLUP;
  gpio_init.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  gpio_init.Alternate = GPIO_AF4_I2C1;
  HAL_GPIO_Init(GPIOB, &gpio_init);

  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 100000U;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0U;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0U;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    return false;
  }

  if (HAL_I2C_IsDeviceReady(&hi2c1, (0x23U << 1), 2U, 100U) == HAL_OK)
  {
    bh1750_address = (0x23U << 1);
  }
  else if (HAL_I2C_IsDeviceReady(&hi2c1, (0x5CU << 1), 2U, 100U) == HAL_OK)
  {
    bh1750_address = (0x5CU << 1);
  }
  else
  {
    return false;
  }

  command = 0x01U; /* Power on. */
  if (HAL_I2C_Master_Transmit(&hi2c1, bh1750_address, &command, 1U, 100U) != HAL_OK)
  {
    return false;
  }
  command = 0x10U; /* Continuous high-resolution mode. */
  if (HAL_I2C_Master_Transmit(&hi2c1, bh1750_address, &command, 1U, 100U) != HAL_OK)
  {
    return false;
  }
  HAL_Delay(180U);
  return true;
}

static void AutoLight_Update(uint32_t now_ms)
{
  uint8_t data[2];
  uint32_t lux;
  uint8_t warm;
  uint8_t cool;
  char message[96];
  int message_length;
  PresenceAction presence_action = PRESENCE_TRACK;

  if (!auto_light_enabled || (int32_t)(now_ms - auto_next_sample_ms) < 0)
  {
    return;
  }
  auto_next_sample_ms = now_ms + AUTO_SAMPLE_MS;

  if (!auto_sensor_ready)
  {
    auto_sensor_ready = BH1750_Init();
  }
  if (!auto_sensor_ready ||
      HAL_I2C_Master_Receive(&hi2c1, bh1750_address, data, 2U, 100U) != HAL_OK)
  {
    static const uint8_t error_message[] = "AUTO BH1750 ERROR: brightness held\r\n";
    auto_sensor_ready = false;
    auto_lux_initialized = false;
    if (smart_mode_enabled)
    {
      PresenceGate_Pause(&smart_presence_gate, HAL_GetTick(), ld2410_frame_count,
                         ld2410_error_count);
    }
    Bringup_Send(error_message, (uint16_t)(sizeof(error_message) - 1U));
    return;
  }

  lux = ((((uint32_t)data[0] << 8) | data[1]) * 10U) / 12U;
  if (!auto_lux_initialized)
  {
    auto_filtered_lux = lux;
    auto_lux_initialized = true;
  }
  else
  {
    auto_filtered_lux = lux; /* Do not delay changes during testing. */
  }

  if (smart_mode_enabled)
  {
    uint32_t tick = HAL_GetTick();
    bool fresh = ld2410_frame_count > 0U &&
                 (tick - ld2410_last_frame_ms) <= 1500U && ld2410_target_state <= 3U;
    presence_action = PresenceGate_Update(&smart_presence_gate, tick, ld2410_frame_count,
                                          ld2410_error_count, fresh, ld2410_target_state,
                                          auto_brightness_percent);
    /* Bypass the normal vacancy timeout while testing. */
    if (presence_action == PRESENCE_STANDBY)
    {
      presence_action = PRESENCE_OFF;
    }
    if (presence_action == PRESENCE_HOLD)
    {
      static const uint8_t waiting[] = "SMART radar unavailable: brightness held\r\n";
      Bringup_Send(waiting, (uint16_t)(sizeof(waiting) - 1U));
      return;
    }
  }

  if (presence_action == PRESENCE_OFF || presence_action == PRESENCE_STANDBY)
  {
    if (presence_action == PRESENCE_OFF)
    {
      auto_brightness_percent = 0U;
    }
    uint8_t target = (presence_action == PRESENCE_OFF || auto_filtered_lux > AUTO_HIGH_LUX)
                       ? 0U : 10U;
    if (auto_brightness_percent > target)
    {
      uint8_t difference = (uint8_t)(auto_brightness_percent - target);
      auto_brightness_percent = difference <= AUTO_STEP_PERCENT
                                  ? target : (uint8_t)(auto_brightness_percent - AUTO_STEP_PERCENT);
    }
  }
  else if (auto_filtered_lux < AUTO_LOW_LUX)
  {
    auto_brightness_percent = auto_brightness_percent > (100U - AUTO_STEP_PERCENT)
                                ? 100U : (uint8_t)(auto_brightness_percent + AUTO_STEP_PERCENT);
  }
  else if (auto_filtered_lux > AUTO_HIGH_LUX)
  {
    auto_brightness_percent = auto_brightness_percent < AUTO_STEP_PERCENT
                                ? 0U : (uint8_t)(auto_brightness_percent - AUTO_STEP_PERCENT);
  }

  warm = (uint8_t)((auto_brightness_percent + 1U) / 2U);
  cool = (uint8_t)(auto_brightness_percent / 2U);
  pwm_warm_percent = warm;
  pwm_cool_percent = cool;
  PWM_SetDuty(&htim1, warm);
  PWM_SetDuty(&htim4, cool);

  if (smart_mode_enabled)
  {
    message_length = snprintf(message, sizeof(message),
                              "SMART lux=%lu radar=%u action=%u vacancy=%lu warm=%u%% cool=%u%%\r\n",
                              (unsigned long)lux, (unsigned int)ld2410_target_state,
                              (unsigned int)presence_action,
                              (unsigned long)smart_presence_gate.vacancy_ms,
                              (unsigned int)warm, (unsigned int)cool);
  }
  else
  {
    message_length = snprintf(message, sizeof(message),
                              "AUTO lux=%lu filtered=%lu warm=%u%% cool=%u%%\r\n",
                              (unsigned long)lux, (unsigned long)auto_filtered_lux,
                              (unsigned int)warm, (unsigned int)cool);
  }
  if (message_length > 0 && (size_t)message_length < sizeof(message))
  {
    Bringup_Send((const uint8_t *)message, (uint16_t)message_length);
  }
}

static void BH1750_Report(void)
{
  uint8_t data[2];
  char message[64];
  int message_length;

  if (HAL_I2C_Master_Receive(&hi2c1, bh1750_address, data, 2U, 100U) == HAL_OK)
  {
    uint32_t raw = ((uint32_t)data[0] << 8) | data[1];
    uint32_t lux = (raw * 10U) / 12U;
    message_length = snprintf(message, sizeof(message),
                              "BH1750 OK addr=0x%02lX raw=%lu lux=%lu\r\n",
                              (unsigned long)(bh1750_address >> 1),
                              (unsigned long)raw, (unsigned long)lux);
  }
  else
  {
    uint32_t ready_23 = (HAL_I2C_IsDeviceReady(&hi2c1, (0x23U << 1), 2U, 50U) == HAL_OK) ? 1U : 0U;
    uint32_t ready_5c = (HAL_I2C_IsDeviceReady(&hi2c1, (0x5CU << 1), 2U, 50U) == HAL_OK) ? 1U : 0U;
    message_length = snprintf(message, sizeof(message),
                              "BH1750 ERROR ready23=%lu ready5C=%lu\r\n",
                              (unsigned long)ready_23, (unsigned long)ready_5c);
  }

  if (message_length > 0)
  {
    Bringup_Send((const uint8_t *)message, (uint16_t)message_length);
  }
}

static void LD2410_Init(void)
{
  GPIO_InitTypeDef gpio_init = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_USART1_CLK_ENABLE();

  gpio_init.Pin = GPIO_PIN_10;
  gpio_init.Mode = GPIO_MODE_AF_PP;
  gpio_init.Pull = GPIO_PULLUP;
  gpio_init.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  gpio_init.Alternate = GPIO_AF7_USART1;
  HAL_GPIO_Init(GPIOA, &gpio_init);

  huart1.Instance = USART1;
  huart1.Init.BaudRate = 256000U;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
}

static void LD2410_Poll(void)
{
  uint8_t byte;
  HAL_StatusTypeDef status = HAL_UART_Receive(&huart1, &byte, 1U, 1U);

  if (status != HAL_OK)
  {
    if (HAL_UART_GetError(&huart1) != HAL_UART_ERROR_NONE)
    {
      ld2410_error_count++;
      __HAL_UART_CLEAR_OREFLAG(&huart1);
      huart1.ErrorCode = HAL_UART_ERROR_NONE;
      huart1.RxState = HAL_UART_STATE_READY;
      ld2410_frame_length = 0U;
    }
    return;
  }

  ld2410_byte_count++;

  if (ld2410_frame_length < 4U)
  {
    ld2410_frame[ld2410_frame_length++] = byte;
    if (ld2410_frame_length == 4U &&
        !(ld2410_frame[0] == 0xF4U && ld2410_frame[1] == 0xF3U &&
          ld2410_frame[2] == 0xF2U && ld2410_frame[3] == 0xF1U))
    {
      ld2410_frame[0] = ld2410_frame[1];
      ld2410_frame[1] = ld2410_frame[2];
      ld2410_frame[2] = ld2410_frame[3];
      ld2410_frame_length = 3U;
    }
    return;
  }

  if (ld2410_frame_length >= sizeof(ld2410_frame))
  {
    ld2410_frame_length = 0U;
    return;
  }

  ld2410_frame[ld2410_frame_length++] = byte;
  if (ld2410_frame_length >= 13U &&
      ld2410_frame[ld2410_frame_length - 4U] == 0xF8U &&
      ld2410_frame[ld2410_frame_length - 3U] == 0xF7U &&
      ld2410_frame[ld2410_frame_length - 2U] == 0xF6U &&
      ld2410_frame[ld2410_frame_length - 1U] == 0xF5U)
  {
    /* LD2410 basic target-data frame: type 0x02, followed by target state. */
    if (ld2410_frame[6] == 0x02U)
    {
      ld2410_target_state = ld2410_frame[8];
      ld2410_frame_count++;
      ld2410_last_frame_ms = HAL_GetTick();
    }
    ld2410_frame_length = 0U;
  }
}

static void LD2410_Report(void)
{
  char message[96];
  const char *state_text = "UNKNOWN";
  const char *rx_level = (HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_10) == GPIO_PIN_SET) ? "HIGH" : "LOW";
  uint32_t age_ms = HAL_GetTick() - ld2410_last_frame_ms;
  int message_length;

  if (ld2410_target_state == 0U) state_text = "NOBODY";
  else if (ld2410_target_state == 1U) state_text = "MOVING";
  else if (ld2410_target_state == 2U) state_text = "STATIONARY";
  else if (ld2410_target_state == 3U) state_text = "MOVING+STATIONARY";

  if (ld2410_frame_count == 0U || age_ms > 1000U)
  {
    message_length = snprintf(message, sizeof(message),
                              "LD2410 ERROR rx=%s bytes=%lu frames=%lu uart_errors=%lu age_ms=%lu\r\n",
                              rx_level,
                              (unsigned long)ld2410_byte_count,
                              (unsigned long)ld2410_frame_count,
                              (unsigned long)ld2410_error_count,
                              (unsigned long)age_ms);
  }
  else
  {
    message_length = snprintf(message, sizeof(message),
                              "LD2410 OK state=%s rx=%s bytes=%lu frames=%lu uart_errors=%lu age_ms=%lu\r\n",
                              state_text,
                              rx_level,
                              (unsigned long)ld2410_byte_count,
                              (unsigned long)ld2410_frame_count,
                              (unsigned long)ld2410_error_count,
                              (unsigned long)age_ms);
  }

  if (message_length > 0)
  {
    Bringup_Send((const uint8_t *)message, (uint16_t)message_length);
  }
}

/**
  * @brief  System Clock Configuration
  *         The system Clock is configured as follow :
  *            System Clock source            = PLL (HSI)
  *            SYSCLK(Hz)                     = 100000000
  *            HCLK(Hz)                       = 100000000
  *            AHB Prescaler                  = 1
  *            APB1 Prescaler                 = 2
  *            APB2 Prescaler                 = 1
  *            HSI Frequency(Hz)              = 16000000
  *            PLL_M                          = 16
  *            PLL_N                          = 400
  *            PLL_P                          = 4
  *            PLL_Q                          = 7
  *            VDD(V)                         = 3.3
  *            Main regulator output voltage  = Scale1 mode
  *            Flash Latency(WS)              = 3
  * @param  None
  * @retval None
  */
static void SystemClock_Config(void)
{
  RCC_ClkInitTypeDef RCC_ClkInitStruct;
  RCC_OscInitTypeDef RCC_OscInitStruct;

  /* Enable Power Control clock */
  __HAL_RCC_PWR_CLK_ENABLE();

  /* The voltage scaling allows optimizing the power consumption when the device is
     clocked below the maximum system frequency, to update the voltage scaling value
     regarding system frequency refer to product datasheet.  */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /* Enable HSI Oscillator and activate PLL with HSI as source */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = 0x10;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 400;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 7;
  if(HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /* Select PLL as system clock source and configure the HCLK, PCLK1 and PCLK2
     clocks dividers */
  RCC_ClkInitStruct.ClockType = (RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2);
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
  if(HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @param  None
  * @retval None
  */
static void Error_Handler(void)
{
  /* User may add here some code to deal with this error */
  while(1)
  {
  }
}

#ifdef  USE_FULL_ASSERT

/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t* file, uint32_t line)
{
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */

  /* Infinite loop */
  while (1)
  {
  }
}
#endif

/**
  * @}
  */

/**
  * @}
  */
