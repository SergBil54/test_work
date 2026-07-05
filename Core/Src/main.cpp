/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "spi.h"
#include "tim.h"
#include "usb_device.h"

#include <FreeRTOS/Task.hpp>

#include <uart/uart.hpp>
#include <vcom/vcom.hpp>
#include "cli_derector/cli_director.hpp"
#include "pin_controler/pin_controller.hpp"
/* Private function prototypes -----------------------------------------------*/
extern "C" {
  void SystemClock_Config(void);

  void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName) {
      /* Сюда управление попадет, если стек любой задачи будет разрушен! */
      (void)xTask;
      (void)pcTaskName;
      //Отключили прерывания
      __disable_irq();     
      while(1) {
        // Поставьте точку останова.
        // Переменная pcTaskName в отладчике покажет имя задачи-виновника!
        __asm("NOP");
      }
  }
}

FreeRTOS::StaticQueue<uint8_t, 128> rxQueue; 
FreeRTOS::StaticQueue<uint8_t, 128> txQueue; 

FreeRTOS::StaticQueue<uint8_t, 128> usbRxQueue; 
FreeRTOS::StaticQueue<uint8_t, 128> usbTxQueue;

class MainTask : public FreeRTOS::StaticTask<configMINIMAL_STACK_SIZE> {
 public:
  MainTask(const UBaseType_t priority, const char* name)
      : FreeRTOS::StaticTask<configMINIMAL_STACK_SIZE>(priority, name) {}
  void taskFunction() final;
};

MainTask task((tskIDLE_PRIORITY ), "MainTask");
static CliChannelTask<uint8_t> cliUart((tskIDLE_PRIORITY ), "CLI_U", rxQueue, SourceId::UART);
static CliChannelTask<uint8_t> cliVCOM((tskIDLE_PRIORITY ), "CLI_V", usbRxQueue, SourceId::VCOM);

void MainTask::taskFunction() {
  SoftwareSystemCore::initTimerCore();
  CmsisUart1::init(115200, 72000000, rxQueue, txQueue);
  CdcDevice::init(usbRxQueue, usbTxQueue);
  CmsisUart1::sendString("test work GENERATOR\r\n");   
  CdcDevice::sendString("test work GENERATOR!\r\n"); 
  //for debug
  // McuResourceManager::instance().configureGenerator("PA0", 1, 50);
  // McuResourceManager::instance().configureGenerator("PA2", 2, 50);
  // McuResourceManager::instance().configureGenerator("PA3", 10, 50);
  // McuResourceManager::instance().configureGenerator("PA4", 100, 50);
  // McuResourceManager::instance().configureGenerator("PA5", 1000, 50);
  // McuResourceManager::instance().configureGenerator("PA6", 2000, 50);
  // SoftwareSystemCore::instance().start_all_generators();

  // McuResourceManager::instance().configureMeasurement("PB0");
    
  for (;;) {
      FreeRTOS::TaskBase::suspend();
  }
}

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  HAL_Init();
  SystemClock_Config();
  MX_USB_DEVICE_Init();
  RCC->APB2ENR |= RCC_APB2ENR_IOPAEN;
  RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
  RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;
  
  RCC->APB2ENR |= RCC_APB2ENR_AFIOEN;

  RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
  RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

  McuResourceManager::init();
  
  FreeRTOS::Kernel::startScheduler();
  while (1){
  }
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_PeriphCLKInitTypeDef PeriphClkInit = {0};
  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK){
    Error_Handler();
  }
  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK|RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK){
    Error_Handler();
  }
  PeriphClkInit.PeriphClockSelection = RCC_PERIPHCLK_USB;
  PeriphClkInit.UsbClockSelection = RCC_USBCLKSOURCE_PLL_DIV1_5;
  if (HAL_RCCEx_PeriphCLKConfig(&PeriphClkInit) != HAL_OK){
    Error_Handler();
  }
}
/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM1 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  if (htim->Instance == TIM1){
    HAL_IncTick();
  }
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  __disable_irq();
  while (1){
  }
}
