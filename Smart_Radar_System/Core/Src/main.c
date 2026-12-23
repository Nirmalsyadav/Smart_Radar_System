/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include "lvgl.h"
#include "st7735.h"
#include "lv_port_disp.h"
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_gpio.h"
#include "stm32f4xx_hal_tim.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
typedef struct
{
    float distance_cm;
    float previous_distance_cm;
    uint32_t echo_time_us;
    uint32_t current_time_ms;
    uint32_t previous_time_ms;

    float speed_cm_s;

} Ultrasonic_t;


typedef enum{
   JOY_CENTER,
   JOY_LEFT,
   JOY_RIGHT,
   JOY_UP,
   JOY_DOWN


}JoystickDirection_t;


typedef enum{
  PAGE_RADAR,
  PAGE_DATA,
  PAGE_SETTINGS
}Page_t;
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;
DMA_HandleTypeDef hdma_adc1;

SPI_HandleTypeDef hspi1;

TIM_HandleTypeDef htim2;

UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
float radar_range = 100.0f;
lv_obj_t *radar_page;
lv_obj_t *data_page;
lv_obj_t *settings_page;

static lv_obj_t *range_label;
/* Shared UI objects, accessible from the update functions. */
lv_obj_t *menu_buttons[3];
static lv_obj_t *data_distance_label;
static lv_obj_t *data_echo_label;
static lv_obj_t *data_speed_label;

Ultrasonic_t sensor = {0};
volatile uint32_t rising_edge=0;
volatile uint32_t falling_edge=0;
volatile uint32_t echo_time_us=0;

volatile uint8_t capture_state=0;
volatile uint8_t echo_ready=0;


volatile uint16_t joystick_adc[2] = {0, 0};

JoystickDirection_t joystick_direction=JOY_CENTER;
JoystickDirection_t previous_direction = JOY_CENTER;
Page_t current_page=PAGE_RADAR;
uint32_t last_uart_tx = 0;
char tx_data[150];
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_ADC1_Init(void);
static void MX_SPI1_Init(void);
static void MX_TIM2_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */

void Delay_us(uint32_t us);


/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
/* Convert echo pulse duration to one-way distance in centimeters. */
void Ultrasonic_CalculateSpeed(Ultrasonic_t *sensor)
{
    // Calculate elapsed time in seconds
    float delta_time = (sensor->current_time_ms -
                        sensor->previous_time_ms) / 1000.0f;

    // Avoid division by zero
    if (delta_time > 0.0f)
    {
        // Calculate relative speed in cm/s
        sensor->speed_cm_s = (sensor->distance_cm -
                              sensor->previous_distance_cm) / delta_time;
    }
}
void Ultrasonic_CalculateDistance(Ultrasonic_t *sensor)
{
    sensor->distance_cm =
        (sensor->echo_time_us * 0.0343f) / 2.0f;
}
void Delay_us(uint32_t us)
{
    uint32_t start = __HAL_TIM_GET_COUNTER(&htim2);

    while ((__HAL_TIM_GET_COUNTER(&htim2) - start) < us)
    {
    }
}
void Ultrasonic_Trigger(void)
{

  HAL_GPIO_WritePin(US_TRIG_GPIO_Port, US_TRIG_Pin, GPIO_PIN_RESET);
    Delay_us(2);
  HAL_GPIO_WritePin(US_TRIG_GPIO_Port, US_TRIG_Pin, GPIO_PIN_SET);
    Delay_us(10);

HAL_GPIO_WritePin(US_TRIG_GPIO_Port, US_TRIG_Pin, GPIO_PIN_RESET);

}


JoystickDirection_t Joystick_GetDirection(uint16_t x, uint16_t y)
{
    if (x > 3000)
    {
        return JOY_RIGHT;
    }
    else if (x < 1000)
    {
        return JOY_LEFT;
    }
 else if (y > 3000)
{
    return JOY_DOWN;
}
else if (y < 1000)
{
    return JOY_UP;
}
    else
    {
        return JOY_CENTER;
    }
}
 
/* Update the page enum without wrapping at either end. */
void page_update(JoystickDirection_t direction){
       if (direction == JOY_RIGHT)
    {
        if (current_page == PAGE_RADAR)
        {
            current_page = PAGE_DATA;
        }else if (current_page==PAGE_DATA) {
             current_page=PAGE_SETTINGS;
        }
    }else if(direction == JOY_LEFT)
    {
      if (current_page == PAGE_SETTINGS)
        {
            current_page = PAGE_DATA;
        }else if (current_page==PAGE_DATA) {
             current_page=PAGE_RADAR;
        }
    }
    
    
    
}

/* Highlight the selected navigation button. */
void UI_UpdateMenu(void)
{
    for (uint8_t i = 0; i < 3; i++)
    {
        if (i == current_page)
        {
            lv_obj_set_style_bg_color(
                menu_buttons[i],
                lv_color_hex(0x165D38), 0);
        }
        else
        {
            lv_obj_set_style_bg_color(
                menu_buttons[i],
                lv_color_hex(0x0C2A1C), 0);
        }
    }
}
/* Create a transparent content container below the common title. */
static lv_obj_t *UI_CreatePage(lv_obj_t *screen)
{
    lv_obj_t *page = lv_obj_create(screen);
    lv_obj_set_size(page, 128, 110);
    lv_obj_set_pos(page, 0, 25);
    lv_obj_set_style_bg_opa(page, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(page, 0, 0);
    lv_obj_set_style_pad_all(page, 0, 0);
    lv_obj_remove_flag(page, LV_OBJ_FLAG_SCROLLABLE);
    return page;
}

/* Show only the selected page; the navigation stays visible. */
static void UI_ShowPage(void)
{
    lv_obj_t *pages[] = {radar_page, data_page, settings_page};
    for (uint8_t i = 0; i < 3; i++)
    {
        if (i == current_page)
            lv_obj_remove_flag(pages[i], LV_OBJ_FLAG_HIDDEN);
        else
            lv_obj_add_flag(pages[i], LV_OBJ_FLAG_HIDDEN);
    }
    UI_UpdateMenu();
}

/* Create a small, centered label inside a content page. */
static lv_obj_t *UI_PageLabel(lv_obj_t *page, const char *text, int16_t y)
{
    lv_obj_t *label = lv_label_create(page);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_10, 0);
    lv_obj_set_style_text_color(label, lv_color_hex(0x55FF9B), 0);
    lv_obj_align(label, LV_ALIGN_TOP_MID, 0, y);
    return label;
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_ADC1_Init();
  MX_SPI1_Init();
  MX_TIM2_Init();
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  /* Start joystick DMA, ultrasonic timer and LVGL display. */
 HAL_ADC_Start_DMA(&hadc1,(uint32_t*)joystick_adc,2);
HAL_TIM_Base_Start(&htim2);
HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1);
lv_init();

lv_tick_set_cb(HAL_GetTick);

lv_port_disp_init();



lv_obj_t *screen = lv_screen_active();

lv_obj_set_style_bg_color(screen,
                          lv_color_hex(0x031710), 0);

lv_obj_remove_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

/* Create all three content pages before adding their widgets. */
radar_page = UI_CreatePage(screen);
data_page = UI_CreatePage(screen);
settings_page = UI_CreatePage(screen);

lv_obj_t *distance_label = lv_label_create(radar_page);
lv_label_set_text(distance_label, "Distance: -- cm");
lv_obj_set_style_text_font(distance_label, &lv_font_montserrat_10, 0);

lv_obj_set_style_text_color(distance_label,
                            lv_color_hex(0x55FF9B), 0);

lv_obj_align(distance_label, LV_ALIGN_TOP_MID, 0, 82);


lv_obj_t *title = lv_label_create(screen);

lv_label_set_text(title, "SMART RADAR");

lv_obj_set_style_text_color(title,
                            lv_color_hex(0x55FF9B), 0);

lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 5);



lv_obj_t *separator = lv_obj_create(screen);

lv_obj_set_size(separator, 118, 1);

lv_obj_set_style_bg_color(separator,
                          lv_color_hex(0x246A48), 0);

lv_obj_set_style_border_width(separator, 0, 0);

lv_obj_align(separator, LV_ALIGN_TOP_MID, 0, 23);

uint16_t radar_sizes[] = {110, 80, 50, 20};

for (uint8_t i = 0; i < 4; i++)
{
    lv_obj_t *arc = lv_arc_create(radar_page);

    lv_obj_set_size(arc, radar_sizes[i], radar_sizes[i]);

    lv_arc_set_bg_angles(arc, 180, 360);

    lv_obj_set_style_arc_color(arc,
                              lv_color_hex(0x246A48),
                              LV_PART_MAIN);

    lv_obj_set_style_arc_width(arc, 1, LV_PART_MAIN);

    lv_obj_remove_style(arc, NULL, LV_PART_INDICATOR);
    lv_obj_remove_style(arc, NULL, LV_PART_KNOB);

    lv_obj_remove_flag(arc, LV_OBJ_FLAG_CLICKABLE);

    lv_obj_align(arc, LV_ALIGN_TOP_MID, 0,
                 60 - radar_sizes[i] / 2);
}

static lv_point_precise_t radar_lines[4][2] =
{
    {{9, 60},  {119, 60}},  // Horizontal
    {{64, 60}, {64, 5}},   // Vertical
    {{64, 60}, {25, 21}},   // Left diagonal
    {{64, 60}, {103, 21}}   // Right diagonal
};

for (uint8_t i = 0; i < 4; i++)
{
    lv_obj_t *line = lv_line_create(radar_page);

    lv_line_set_points(line, radar_lines[i], 2);

    lv_obj_set_style_line_width(line, 1, 0);

    lv_obj_set_style_line_color(line,
                               lv_color_hex(0x246A48), 0);

    lv_obj_set_pos(line, 0, 0);
}
lv_obj_t *object_dot = lv_obj_create(radar_page);

lv_obj_set_size(object_dot, 8, 8);

lv_obj_set_style_radius(object_dot, LV_RADIUS_CIRCLE, 0);

lv_obj_set_style_bg_color(object_dot,
                          lv_color_hex(0x55FF9B), 0);

lv_obj_set_style_border_width(object_dot, 0, 0);

lv_obj_remove_flag(object_dot, LV_OBJ_FLAG_SCROLLABLE);

lv_obj_set_pos(object_dot, 60, 56);


/* RADAR status and initial hidden object marker. */
lv_obj_t *status_label = UI_PageLabel(radar_page, "WAITING", 97);
lv_obj_add_flag(object_dot, LV_OBJ_FLAG_HIDDEN);

/* DATA: live distance, echo duration and relative speed. */
UI_PageLabel(data_page, "LIVE DATA", 5);
data_distance_label = UI_PageLabel(data_page, "Distance: -- cm", 28);
data_echo_label = UI_PageLabel(data_page, "Echo: -- us", 46);
data_speed_label = UI_PageLabel(data_page, "Speed: -- cm/s", 68);

/* SETTINGS: display existing fixed range; editing is not implemented yet. */
UI_PageLabel(settings_page, "SETTINGS", 5);
UI_PageLabel(settings_page, "Detection range", 30);
range_label = UI_PageLabel(settings_page, "100 cm", 48);
UI_PageLabel(settings_page, "UP/DOWN to adjust", 78);

/* Shared bottom navigation buttons. */
const char *menu_names[] = {"RADAR", "DATA", "SET"};



for (uint8_t i = 0; i < 3; i++)
{
    menu_buttons[i] = lv_button_create(screen);

    lv_obj_set_size(menu_buttons[i], 40, 20);
    lv_obj_set_pos(menu_buttons[i], 2 + (i * 42), 138);

    lv_obj_set_style_radius(menu_buttons[i], 3, 0);

    lv_obj_set_style_bg_color(menu_buttons[i],
        lv_color_hex(i == 0 ? 0x165D38 : 0x0C2A1C), 0);

    lv_obj_t *label = lv_label_create(menu_buttons[i]);

    lv_label_set_text(label, menu_names[i]);
    lv_obj_set_style_text_font(label,
                          &lv_font_montserrat_10, 0);
    lv_obj_center(label);
}

UI_ShowPage();
uint32_t last_trigger = 0;
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */
    /* USER CODE BEGIN 3 */
    /* Existing ultrasonic acquisition and joystick processing. */
if (HAL_GetTick() - last_trigger >= 100)
{
    last_trigger = HAL_GetTick();

    HAL_TIM_IC_Stop_IT(&htim2, TIM_CHANNEL_1);

    capture_state = 0;

    __HAL_TIM_SET_CAPTUREPOLARITY(
        &htim2,
        TIM_CHANNEL_1,
        TIM_INPUTCHANNELPOLARITY_RISING);

    __HAL_TIM_CLEAR_FLAG(&htim2, TIM_FLAG_CC1);

    HAL_TIM_IC_Start_IT(&htim2, TIM_CHANNEL_1);

    Ultrasonic_Trigger();
}
if (echo_ready == 1)
{
    sensor.echo_time_us = echo_time_us;
    echo_ready = 0;

    // Validate echo measurement
    if (sensor.echo_time_us >= 116 &&
        sensor.echo_time_us <= 23324)
    {
        // Save previous distance and time
        sensor.previous_distance_cm = sensor.distance_cm;
        sensor.previous_time_ms = sensor.current_time_ms;

        // Calculate current distance and time
        Ultrasonic_CalculateDistance(&sensor);
        sensor.current_time_ms = HAL_GetTick();

        // Calculate relative speed
        if (sensor.previous_time_ms != 0)
        {
            Ultrasonic_CalculateSpeed(&sensor);
            lv_label_set_text_fmt(data_speed_label,
                "Speed: %d cm/s", (int)sensor.speed_cm_s);
        }
        else
        {
            lv_label_set_text(data_speed_label, "Speed: -- cm/s");
        }

        // Update DATA page
        lv_label_set_text_fmt(data_distance_label,
            "Distance: %d cm", (int)sensor.distance_cm);

        lv_label_set_text_fmt(data_echo_label,
            "Echo: %lu us", (unsigned long)sensor.echo_time_us);

        // Update RADAR page
        lv_label_set_text_fmt(distance_label,
            "Distance: %d cm", (int)sensor.distance_cm);

    
        float distance = sensor.distance_cm;

        if (distance > radar_range)
        {
            lv_obj_add_flag(object_dot, LV_OBJ_FLAG_HIDDEN);
            lv_label_set_text(status_label, "OUT OF RANGE");
        }
        else
        {
            lv_obj_remove_flag(object_dot, LV_OBJ_FLAG_HIDDEN);

            int16_t position =
                (int16_t)((distance / radar_range) * 50);

            lv_obj_set_pos(object_dot, 60, 56 - position);

            lv_label_set_text(status_label, "OBJECT DETECTED");
        }
    }
    else
    {
        // Invalid echo handling
        lv_label_set_text(distance_label, "Invalid echo");
        lv_label_set_text(data_distance_label, "Distance: invalid");
        lv_label_set_text(data_echo_label, "Echo: invalid");
        lv_label_set_text(data_speed_label, "Speed: invalid");
        sensor.current_time_ms = 0;
        lv_label_set_text(status_label, "INVALID ECHO");

        lv_obj_add_flag(object_dot, LV_OBJ_FLAG_HIDDEN);
    }
}

joystick_direction = Joystick_GetDirection(joystick_adc[0],
                                           joystick_adc[1]);

/* One page change per joystick push; no circular navigation. */
if (previous_direction == JOY_CENTER &&
    (joystick_direction == JOY_LEFT || joystick_direction == JOY_RIGHT))
{
    Page_t old_page = current_page;
    page_update(joystick_direction);
    if (old_page != current_page)
        UI_ShowPage();
}

if (current_page == PAGE_SETTINGS &&
    previous_direction == JOY_CENTER)
{
    if (joystick_direction == JOY_UP)
    {
        if (radar_range < 400.0f)
        {
            radar_range += 10.0f;
        }
    }
    else if (joystick_direction == JOY_DOWN)
    {
        if (radar_range > 20.0f)
        {
            radar_range -= 10.0f;
        }
    }

    // Update range display
    lv_label_set_text_fmt(range_label,
        "%d cm", (int)radar_range);
}

previous_direction = joystick_direction;

if (HAL_GetTick() - last_uart_tx >= 1000)
{
    last_uart_tx = HAL_GetTick();

    int length = snprintf(tx_data, sizeof(tx_data),
        "{\"distance\":%d,\"speed\":%d,\"range\":%d}\r\n",
        (int)sensor.distance_cm,
        (int)sensor.speed_cm_s,
        (int)radar_range);

    if (length > 0 && length < sizeof(tx_data))
    {
        HAL_UART_Transmit(&huart1,
                          (uint8_t *)tx_data,
                          length,
                          100);
    }
}
    lv_timer_handler();
    HAL_Delay(5);
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */



void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 200;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = ENABLE;
  hadc1.Init.ContinuousConvMode = ENABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 2;
  hadc1.Init.DMAContinuousRequests = ENABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SEQ_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_1;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_84CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_4;
  sConfig.Rank = 2;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_64;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief TIM2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM2_Init(void)
{

  /* USER CODE BEGIN TIM2_Init 0 */

  /* USER CODE END TIM2_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};
  TIM_IC_InitTypeDef sConfigIC = {0};

  /* USER CODE BEGIN TIM2_Init 1 */

  /* USER CODE END TIM2_Init 1 */
  htim2.Instance = TIM2;
  htim2.Init.Prescaler = 99;
  htim2.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim2.Init.Period = 4294967295;
  htim2.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim2.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim2, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_TIM_IC_Init(&htim2) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim2, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sConfigIC.ICPolarity = TIM_INPUTCHANNELPOLARITY_RISING;
  sConfigIC.ICSelection = TIM_ICSELECTION_DIRECTTI;
  sConfigIC.ICPrescaler = TIM_ICPSC_DIV1;
  sConfigIC.ICFilter = 0;
  if (HAL_TIM_IC_ConfigChannel(&htim2, &sConfigIC, TIM_CHANNEL_1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM2_Init 2 */

  /* USER CODE END TIM2_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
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
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA2_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA2_Stream0_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA2_Stream0_IRQn, 0, 0);
  HAL_NVIC_EnableIRQ(DMA2_Stream0_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, US_TRIG_Pin|TFT_DC_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, TFT_CS_Pin|TFT_RST_Pin, GPIO_PIN_SET);

  /*Configure GPIO pins : US_TRIG_Pin TFT_CS_Pin TFT_DC_Pin TFT_RST_Pin */
  GPIO_InitStruct.Pin = US_TRIG_Pin|TFT_CS_Pin|TFT_DC_Pin|TFT_RST_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : JOY_SW_Pin */
  GPIO_InitStruct.Pin = JOY_SW_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(JOY_SW_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */

void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{

    if(htim->Instance==TIM2 && htim->Channel == HAL_TIM_ACTIVE_CHANNEL_1){


             if(capture_state==0){

                  rising_edge = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);
                 capture_state = 1;
                __HAL_TIM_SET_CAPTUREPOLARITY(htim,
                TIM_CHANNEL_1, TIM_INPUTCHANNELPOLARITY_FALLING);
             }
             else{

              falling_edge = HAL_TIM_ReadCapturedValue(htim, TIM_CHANNEL_1);

            echo_time_us = falling_edge - rising_edge;

            capture_state = 0;
            echo_ready = 1;

            __HAL_TIM_SET_CAPTUREPOLARITY(htim,
                TIM_CHANNEL_1, TIM_INPUTCHANNELPOLARITY_RISING);
             }
    }





}




/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
