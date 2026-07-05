#pragma once

#include "stm32f103xb.h"
#include <string_view>
#include <array>
#include <optional>
#include <algorithm>
#include <cmath>
#include <cstdint>

// ============================================================================
// ПЕРЕЧИСЛЕНИЯ И ТИПЫ ДАННЫХ
// ============================================================================

enum class PinIndex : uint8_t {
    PA0, PA1, PA2, PA3, PA4, PA5, PA6, PA7, PA8, PA9, PA10, PA11, PA12, PA13, PA14, PA15,
    PB0, PB1, PB2, PB3, PB4, PB5, PB6, PB7, PB8, PB9, PB10, PB11, PB12, PB13, PB14, PB15,
    PC13, PC14, PC15, PD0, PD1
};

enum class PinUsage : uint8_t {
    FREE,
    SYSTEM,       
    COMMUNICATION,
    GENERATOR,    
    MEASUREMENT   
};

enum class GenMethod : uint8_t { NONE, HARDWARE_PWM, SOFTWARE_BITBANG };
enum class MeasMethod : uint8_t { NONE, HARDWARE_INPUT_CAPTURE, SOFTWARE_EXTI };

struct TimerHardware {
    std::string_view description; 
    uint8_t tim_num;  // 2, 3
    uint8_t channel;  // 1, 2, 3, 4
};

// ============================================================================
// СТРУКТУРЫ ХРАНЕНИЯ ДАННЫХ (FLASH + RAM)
// ============================================================================

struct PinRuntimeState {
    PinUsage usage = PinUsage::FREE;
    std::string_view owner_description = "FREE"; 
    // Параметры генератора
    float gen_freq = 0.0f;
    uint8_t gen_duty = 0;
    GenMethod gen_method = GenMethod::NONE;
    uint8_t gen_tim_num = 0;
    // Параметры измерения
    MeasMethod meas_method = MeasMethod::NONE;
};

struct PinStaticConfig {
    PinIndex index;
    std::string_view name_str;
    PinUsage default_usage;          
    std::string_view default_owner;   
    std::optional<TimerHardware> timer;     
    uint32_t gpio_port_base;     
    uint16_t pin_mask;           
};

struct MeasureParams {
    std::optional<PinIndex> measurement_pin = std::nullopt;
    uint8_t avg_samples = 1;
    uint32_t timeout_ms = 1000;
};

// Динамическое состояние программного частотомера
struct ActiveMeasureState {
    uint32_t prew_captured_time32 = 0;
    uint32_t last_captured_time32 = 0;
    uint8_t captured_samples = 0;
    bool is_first_edge = true;
    uint16_t target_pin_mask = 0;

    bool success = false;
    std::string_view error_msg = "";
};
// планировщик программного ШИМ
struct SoftGeneratorSheduler {
    uint32_t next_toggle_timestamp = 0; 
    uint32_t high_duration_ticks = 0;   
    uint32_t low_duration_ticks = 0;    
    GPIO_TypeDef* gpio = nullptr;       
    uint32_t pin_mask = 0;             
    bool is_high_phase = false;         
    bool is_active = false;             
};
//структура состояния формирователя таймаута
struct TImeoutEvent {
    uint32_t counter = 0;
    uint32_t timeout = 0;
    const FreeRTOS::TaskBase* caller_task_ptr = nullptr;
    TIM_TypeDef* TIMx = nullptr;
    bool is_active = false;
};

// ============================================================================
// МАТРИЦА STM32F103
// ============================================================================
inline constexpr std::array<PinStaticConfig, 37> McuPinsMatrix = {{
    // Порт А
    { PinIndex::PA0,  "PA0",  PinUsage::FREE,          "FREE",       TimerHardware{"TIM2 CH1", 2, 1}, GPIOA_BASE, GPIO_BSRR_BS0  },
    { PinIndex::PA1,  "PA1",  PinUsage::FREE,          "FREE",       TimerHardware{"TIM2 CH2", 2, 2}, GPIOA_BASE, GPIO_BSRR_BS1  },
    { PinIndex::PA2,  "PA2",  PinUsage::FREE,          "FREE",       TimerHardware{"TIM2 CH3", 2, 3}, GPIOA_BASE, GPIO_BSRR_BS2  }, 
    { PinIndex::PA3,  "PA3",  PinUsage::FREE,          "FREE",       TimerHardware{"TIM2 CH4", 2, 4}, GPIOA_BASE, GPIO_BSRR_BS3  },
    { PinIndex::PA4,  "PA4",  PinUsage::FREE,          "FREE",       std::nullopt,                    GPIOA_BASE, GPIO_BSRR_BS4  },
    { PinIndex::PA5,  "PA5",  PinUsage::FREE,          "FREE",       std::nullopt,                    GPIOA_BASE, GPIO_BSRR_BS5  },
    { PinIndex::PA6,  "PA6",  PinUsage::FREE,          "FREE",       TimerHardware{"TIM3 CH1", 3, 1}, GPIOA_BASE, GPIO_BSRR_BS6  },
    { PinIndex::PA7,  "PA7",  PinUsage::FREE,          "FREE",       TimerHardware{"TIM3 CH2", 3, 2}, GPIOA_BASE, GPIO_BSRR_BS7  },
    { PinIndex::PA8,  "PA8",  PinUsage::FREE,          "FREE",       std::nullopt,                    GPIOA_BASE, GPIO_BSRR_BS8  },
    { PinIndex::PA9,  "PA9",  PinUsage::COMMUNICATION, "USART1_TX",  std::nullopt,                    GPIOA_BASE, GPIO_BSRR_BS9  },
    { PinIndex::PA10, "PA10", PinUsage::COMMUNICATION, "USART1_RX",  std::nullopt,                    GPIOA_BASE, GPIO_BSRR_BS10 },
    { PinIndex::PA11, "PA11", PinUsage::COMMUNICATION, "USB_DM",     std::nullopt,                    GPIOA_BASE, GPIO_BSRR_BS11 },
    { PinIndex::PA12, "PA12", PinUsage::COMMUNICATION, "USB_DP",     std::nullopt,                    GPIOA_BASE, GPIO_BSRR_BS12 },
    { PinIndex::PA13, "PA13", PinUsage::SYSTEM,        "SWDIO",      std::nullopt,                    GPIOA_BASE, GPIO_BSRR_BS13 },
    { PinIndex::PA14, "PA14", PinUsage::SYSTEM,        "SWCLK",      std::nullopt,                    GPIOA_BASE, GPIO_BSRR_BS14 },
    { PinIndex::PA15, "PA15", PinUsage::FREE,          "FREE",       std::nullopt,                    GPIOA_BASE, GPIO_BSRR_BS15 },
    // Порт B
    { PinIndex::PB0,  "PB0",  PinUsage::FREE,          "FREE",       TimerHardware{"TIM3 CH3", 3, 3}, GPIOB_BASE, GPIO_BSRR_BS0  },
    { PinIndex::PB1,  "PB1",  PinUsage::FREE,          "FREE",       TimerHardware{"TIM3 CH4", 3, 4}, GPIOB_BASE, GPIO_BSRR_BS1  },
    { PinIndex::PB2,  "PB2",  PinUsage::FREE,          "FREE",       std::nullopt,                    GPIOB_BASE, GPIO_BSRR_BS2  },
    { PinIndex::PB3,  "PB3",  PinUsage::FREE,          "FREE",       std::nullopt,                    GPIOB_BASE, GPIO_BSRR_BS3  },
    { PinIndex::PB4,  "PB4",  PinUsage::FREE,          "FREE",       std::nullopt,                    GPIOB_BASE, GPIO_BSRR_BS4  },
    { PinIndex::PB5,  "PB5",  PinUsage::FREE,          "FREE",       std::nullopt,                    GPIOB_BASE, GPIO_BSRR_BS5  },
    { PinIndex::PB6,  "PB6",  PinUsage::FREE,          "FREE",       std::nullopt,                    GPIOB_BASE, GPIO_BSRR_BS6  },
    { PinIndex::PB7,  "PB7",  PinUsage::FREE,          "FREE",       std::nullopt,                    GPIOB_BASE, GPIO_BSRR_BS7  },
    { PinIndex::PB8,  "PB8",  PinUsage::FREE,          "FREE",       std::nullopt,                    GPIOB_BASE, GPIO_BSRR_BS8  },
    { PinIndex::PB9,  "PB9",  PinUsage::FREE,          "FREE",       std::nullopt,                    GPIOB_BASE, GPIO_BSRR_BS9  },
    { PinIndex::PB10, "PB10", PinUsage::FREE,          "FREE",       std::nullopt,                    GPIOB_BASE, GPIO_BSRR_BS10 },
    { PinIndex::PB11, "PB11", PinUsage::FREE,          "FREE",       std::nullopt,                    GPIOB_BASE, GPIO_BSRR_BS11 },
    { PinIndex::PB12, "PB12", PinUsage::FREE,          "FREE",       std::nullopt,                    GPIOB_BASE, GPIO_BSRR_BS12 },
    { PinIndex::PB13, "PB13", PinUsage::FREE,          "FREE",       std::nullopt,                    GPIOB_BASE, GPIO_BSRR_BS13 },
    { PinIndex::PB14, "PB14", PinUsage::FREE,          "FREE",       std::nullopt,                    GPIOB_BASE, GPIO_BSRR_BS14 },
    { PinIndex::PB15, "PB15", PinUsage::FREE,          "FREE",       std::nullopt,                    GPIOB_BASE, GPIO_BSRR_BS15 },
    // Порт C
    { PinIndex::PC13, "PC13", PinUsage::FREE,          "FREE",       std::nullopt,                    GPIOC_BASE, GPIO_BSRR_BS13 },
    { PinIndex::PC14, "PC14", PinUsage::FREE,          "FREE",       std::nullopt,                    GPIOC_BASE, GPIO_BSRR_BS14 },
    { PinIndex::PC15, "PC15", PinUsage::FREE,          "FREE",       std::nullopt,                    GPIOC_BASE, GPIO_BSRR_BS15 },
    // Порт D
    { PinIndex::PD0,  "PD0",  PinUsage::SYSTEM,        "RCC_OSC_IN", std::nullopt,                    GPIOD_BASE, GPIO_BSRR_BS0  },
    { PinIndex::PD1,  "PD1",  PinUsage::SYSTEM,        "RCC_OSC_OUT",std::nullopt,                    GPIOD_BASE, GPIO_BSRR_BS1  },
}};

// ============================================================================
// 4. КЛАСС МЕНЕДЖЕРА ЛИСТЕНЕРА И РЕСУРСОВ (Управление конфликтами)
// ============================================================================
class McuResourceManager {
private:
    McuResourceManager() = delete; // Запрещаем создание объекта

public:
//так-же "жертвой" __libc_init_array пали все "inline static std::array..."
    inline static PinRuntimeState states[37] = {};
    inline static MeasureParams current_meas_params;

    static void init() {
        for (size_t i = 0; i < McuPinsMatrix.size(); ++i) {
            states[i].usage = McuPinsMatrix[i].default_usage;
            states[i].owner_description = McuPinsMatrix[i].default_owner;
        }
    }

    // Поиск пина по текстовому имени
    static const PinStaticConfig* findPinConfig(std::string_view pin_str) {
        for (const auto& pin : McuPinsMatrix) {
            if (pin.name_str == pin_str) return &pin;
        }
        return nullptr;
    }

    static PinRuntimeState& getRuntimeState(PinIndex name) {
        return states[static_cast<size_t>(name)];
    }

    // ========================================================================
    // БИЗНЕС-ЛОГИКА: НАСТРОЙКА ГЕНЕРАТОРА (config_gen)
    // ========================================================================
    static std::string_view configureGenerator(std::string_view pin_str, float freq, int duty) {
        const auto* cfg = findPinConfig(pin_str);
        if (!cfg) return "ERROR: Pin not found in MCU matrix";        
        auto& state = getRuntimeState(cfg->index);

        //определение конфликтов пинов метода генерации и физических лимитов
        if (state.usage != PinUsage::FREE && state.usage != PinUsage::GENERATOR) {
            return state.owner_description; // Будет возвращено, например, "USART2_TX"
        }
        if (duty < 1 || duty > 99){
            return("ERROR: Out of range. Duty: 1-99");
        }
        bool use_hw = true;
        if (cfg->timer.has_value()){//пин умеет в аппаратный таймер
             // Проверяем, не занят ли этот аппаратный таймер другим пином для генерации
            for (const auto& pin : McuPinsMatrix) {
                if (pin.index != cfg->index && pin.timer.has_value() && cfg->timer->tim_num == pin.timer->tim_num) {//другой пин с нашим таймером
                    if (states[static_cast<size_t>(pin.index)].usage == PinUsage::GENERATOR && 
                        states[static_cast<size_t>(pin.index)].gen_method == GenMethod::HARDWARE_PWM) {//другой пин уже на аппаратном модуляторе
                            use_hw = false;
                            break;
                    }   
                }
            }
        }else{
            use_hw = false;
        }
        //конфигурируем канал
        if(use_hw){
            // АППАРТНЫЙ ШИМ
            if (freq > 36000000.0f) return "ERROR: Hardware PWM max frequency is 36000000 Hz";
            if (freq < 1.0f) return "ERROR: Hardware PWM min frequency is 1.0 Hz";           
            state.usage = PinUsage::GENERATOR;
            state.owner_description = "GENERATOR (HARDWARE)";
            state.gen_freq = freq;
            state.gen_duty = static_cast<uint8_t>(duty);
            state.gen_method = GenMethod::HARDWARE_PWM;
            state.gen_tim_num = cfg->timer->tim_num;
            return "% (hardware)";
        }else {
            // ПРОГРАММНЫЙ ШИМ (Bit-Banging через прерывания/таймер)
            // Верхний разумный предел для стабильной эмуляции на 72 МГц — около 10 кГц
            if (freq > 10000.0f) return "ERROR: Software emulation limits frequency to 10 kHz max";
            if (freq < 1.0f) return "ERROR: Software emulation min frequency is 1.0 Hz";
            state.usage = PinUsage::GENERATOR;
            state.owner_description = "GENERATOR (SOFTWARE)";
            state.gen_freq = freq;
            state.gen_duty = static_cast<uint8_t>(duty);
            state.gen_method = GenMethod::SOFTWARE_BITBANG;
            state.gen_tim_num = 0;
            return "% (software)";
        }
    }
    //========================================================================
    // БИЗНЕС-ЛОГИКА: НАСТРОЙКА ЧАСТОТОМЕРА (config_measure)
    // ========================================================================
    static std::string_view configureMeasurement(std::string_view pin_str) {
        const auto* cfg = findPinConfig(pin_str);
        if (!cfg) return "ERROR: Pin not found";
        auto& state = getRuntimeState(cfg->index);
        if (state.usage != PinUsage::FREE && state.usage != PinUsage::MEASUREMENT) {
            return state.owner_description; // конфликт пинов
        }
        bool timer_is_free = true;
        for (const auto& pin : McuPinsMatrix) {
            //проверям занятость аппаратного таймера
            if(cfg->timer.has_value() && pin.timer.has_value()){
                if(states[static_cast<size_t>(pin.index)].usage == PinUsage::GENERATOR && 
                   states[static_cast<size_t>(pin.index)].gen_method == GenMethod::HARDWARE_PWM &&
                   pin.timer.value().tim_num == cfg->timer.value().tim_num){
                    timer_is_free = false;
                }
            }
            //сброс пинов измерения
            if (states[static_cast<size_t>(pin.index)].usage == PinUsage::MEASUREMENT) {
                states[static_cast<size_t>(pin.index)].usage = PinUsage::FREE;
                states[static_cast<size_t>(pin.index)].meas_method = MeasMethod::NONE;
                states[static_cast<size_t>(pin.index)].owner_description =  "FREE";
            }   
        }        
        current_meas_params.measurement_pin = cfg->index;
        if (cfg->timer.has_value() && timer_is_free) {
            state.usage = PinUsage::MEASUREMENT;
            state.owner_description = "MEASUREMENT (HARDWARE)";
            state.meas_method = MeasMethod::HARDWARE_INPUT_CAPTURE;
            return "(hardware)";
        } else {
            state.usage = PinUsage::MEASUREMENT;
            state.owner_description = "MEASUREMENT (SOFTWARE EXTI)";
            state.meas_method = MeasMethod::SOFTWARE_EXTI;
            return "(software)";
        }
        return state.owner_description;
    }
    // ========================================================================
    // НАСТРОЙКА ПАРАМЕТРОВ (measure_params)
    // ========================================================================
    static bool setMeasureAVG(uint8_t avg) {
        if (avg < 1 || avg > 100) return false;
        current_meas_params.avg_samples = avg;
        return true;
    }

    static void setMeasureTimeout(uint32_t timeout) {
        current_meas_params.timeout_ms = timeout;
    }

    static const MeasureParams& getMeasureParams() { return current_meas_params;}
};
// ============================================================================
//
// ============================================================================
class GpioConfigurator {
 private:
    GpioConfigurator() = delete; // Запрещаем создание объекта
 public:
    enum class PinMode : uint8_t {PWM_Output, Input_Capture};
    enum class PullMode { Floating, PullUp, PullDown};
    enum class ExtiTrigger { Rising, Falling, Both};
    // Настройка пина на Push-Pull выход (макс. скорость 50 МГц)
    static void SetupPinOutput(GPIO_TypeDef* GPIOx, uint8_t pinNumber) {
        if (pinNumber > 15) return;
        // Полностью очищаем логику EXTI и подтяжки для этого пина перед сменой режима
        resetExtiAndPeripheralState(GPIOx, pinNumber);
        applyConfiguration(GPIOx, pinNumber, 0x03);
    }

    static void SetupPinCapt(GPIO_TypeDef* GPIOx, uint8_t pinNumber){
        if (pinNumber > 15) return;
        resetExtiAndPeripheralState(GPIOx, pinNumber);
        applyConfiguration(GPIOx, pinNumber, 0x8);
        GPIOx->BSRR = (1U << pinNumber);
    }

    // Настройка пина для аппаратного ШИМ
    static void SetupPinPWM(GPIO_TypeDef* GPIOx, uint8_t pinNumber) {
        if (pinNumber > 15) return;
        resetExtiAndPeripheralState(GPIOx, pinNumber);
        GPIOx->BRR = (1U << pinNumber); 
        applyConfiguration(GPIOx, pinNumber, 0x0B);// AF Output Push-Pull, 50MHz
    }  

    // Настройка пина как цифровой вход с привязкой к EXTI
    static void SetupPinExti(GPIO_TypeDef* GPIOx, uint8_t pinNumber, PullMode mode, ExtiTrigger trigger) {
        if (pinNumber > 15) return;
        resetExtiAndPeripheralState(GPIOx, pinNumber);
        uint32_t configBits = 0;
        if (mode == PullMode::Floating) {
            configBits = (0x01 << 2);
        } else {
            configBits = (0x02 << 2);
            if (mode == PullMode::PullUp) {
                GPIOx->BSRR = (1U << pinNumber);
            } else {
                GPIOx->BRR = (1U << pinNumber);
            }
        }
        applyConfiguration(GPIOx, pinNumber, configBits);
        // Привязываем линию EXTI к конкретному порту в AFIO->EXTICR
        uint8_t exticr_idx = pinNumber >> 2;
        uint8_t shift = (pinNumber & 0x03) << 2;
        uint32_t portCode = 0;
        if (GPIOx == GPIOA) portCode = 0;
        else if (GPIOx == GPIOB) portCode = 1;
        else if (GPIOx == GPIOC) portCode = 2;
        else if (GPIOx == GPIOD) portCode = 3;
        AFIO->EXTICR[exticr_idx] &= ~(0x0FU << shift);
        AFIO->EXTICR[exticr_idx] |= (portCode << shift);
        // Настраиваем триггеры и маску прерывания EXTI
        uint32_t pinMask = (1U << pinNumber);
        if (trigger == ExtiTrigger::Rising || trigger == ExtiTrigger::Both) {EXTI->RTSR |= pinMask;}
        if (trigger == ExtiTrigger::Falling || trigger == ExtiTrigger::Both) {EXTI->FTSR |= pinMask;}
        // Сбрасываем возможный старый зависший флаг прерывания, чтобы избежать ложного срабатывания
        EXTI->PR = pinMask; 
        // Разрешаем прерывание по линии
        EXTI->IMR |= pinMask;

        //Настройка контроллера NVIC
        IRQn_Type exti_irq;
        if (pinNumber >= 10)      exti_irq = EXTI15_10_IRQn;
        else if (pinNumber >= 5)  exti_irq = EXTI9_5_IRQn;
        else if (pinNumber == 4)  exti_irq = EXTI4_IRQn;
        else if (pinNumber == 3)  exti_irq = EXTI3_IRQn;
        else if (pinNumber == 2)  exti_irq = EXTI2_IRQn;
        else if (pinNumber == 1)  exti_irq = EXTI1_IRQn;
        else                      exti_irq = EXTI0_IRQn;
        
        NVIC_SetPriority(exti_irq, configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY); 
        NVIC_EnableIRQ(exti_irq);
    }

    //метод для полной очистки EXTI, AFIO и триггеров для пина
    static void resetExtiAndPeripheralState(GPIO_TypeDef* GPIOx, uint8_t pinNumber) {
        uint32_t pinMask = (1U << pinNumber);
        //Глушим EXTI для этой линии (запрещаем прерывание и убираем триггеры)
        EXTI->IMR  &= ~pinMask;
        EXTI->EMR  &= ~pinMask;
        EXTI->RTSR &= ~pinMask;
        EXTI->FTSR &= ~pinMask;
        EXTI->PR    = pinMask; // Очищаем флаг, если прерывание уже висело
        //сбрасываем привязку порта в EXTICR
        uint8_t exticr_idx = pinNumber >> 2;
        uint8_t shift = (pinNumber & 0x03) << 2;
        // Сбрасываем только если эта линия EXTI была привязана именно к нашему порту
        uint32_t currentPortCode = (AFIO->EXTICR[exticr_idx] >> shift) & 0x0F;
        uint32_t portCode = 0;
        if (GPIOx == GPIOA) portCode = 0;
        else if (GPIOx == GPIOB) portCode = 1;
        else if (GPIOx == GPIOC) portCode = 2;
        else if (GPIOx == GPIOD) portCode = 3;
        if (currentPortCode == portCode) {
            AFIO->EXTICR[exticr_idx] &= ~(0x0FU << shift);
        }
        GPIOx->BRR = pinMask;
    }
private:
    // Вспомогательный приватный метод для записи в CRL / CRH
    static void applyConfiguration(GPIO_TypeDef* GPIOx, uint8_t pinNumber, uint32_t configBits) {
        if (pinNumber < 8) {
            uint8_t shift = pinNumber * 4;
            GPIOx->CRL &= ~(0x0FU << shift);        // Очищаем 4 бита конфигурации
            GPIOx->CRL |= (configBits << shift);    // Записываем новые биты
        } else {
            uint8_t shift = (pinNumber - 8) * 4;
            GPIOx->CRH &= ~(0x0FU << shift);        // Очищаем 4 бита конфигурации
            GPIOx->CRH |= (configBits << shift);    // Записываем новые биты
        }
    }
};

// ============================================================================
// ОСНОВНОЙ КЛАСС ПРОГРАММНОГО ЯДРА
// ============================================================================
class SoftwareSystemCore {
private:
    SoftwareSystemCore() = delete;

    // Виртуальное расширение таймера до 32 бит. увеличивается в прерывании переполнения
    inline static uint32_t sw_timer_overflow_count = 0;
    inline static uint32_t hw_timer_overflow_count = 0;
    inline static bool overcaptureSW = false;

    // таймеры STM32F103 тактируются от 72 МГц 
    static constexpr uint32_t TIM_CLK = 72000000;
    static constexpr uint16_t MAX_ARR = 65535; 

    // Реестр планировщика для всех 37 пинов программного ШИМ
    inline static SoftGeneratorSheduler gen_scheduler_table[37] = {};
    
    inline static size_t active_gen_indices[37] = {}; // Очередь активных индексов
    inline static volatile size_t active_gen_count = 0;           // Количество активных генераторов
    
    // Состояние и буферы программного частотомера
    inline static ActiveMeasureState current_sw_meas_state = {};
    inline static ActiveMeasureState current_hw_meas_state = {};
    inline static uint32_t raw_samples_buffer[100] = {};
    inline static uint8_t required_avg_samples = 1;
    inline static bool meas_active = false;
    inline static MeasureParams local_meas_params;

    inline static TImeoutEvent event = {};

    // Константы тактирования
    static constexpr uint32_t SW_TICKS_PER_SEC = 7200000;
    static constexpr uint32_t HW_TICKS_PER_SEC = 72000000;
  
    static void setTimeoutEvent(uint32_t timeout_ms, const FreeRTOS::TaskBase *callerTask, uint32_t TIMx) {
        event.timeout = event.counter = timeout_ms;
        event.caller_task_ptr =callerTask;
        event.TIMx = reinterpret_cast<TIM_TypeDef*>(TIMx);
        event.is_active = true;       
    }

    static void resetTimeoutEvent(){
        event.counter = event.timeout;
    }

    static void cancelTimeoutEvent() {
        event.is_active = false;       
    }

public:
    static inline uint32_t getSystemTime32() {
        uint32_t high1, high2;
        uint16_t low;
        do {
            high1 = sw_timer_overflow_count;
            low = TIM4->CNT;
            high2 = sw_timer_overflow_count;
        } while (high1 != high2);
        return (high1 << 16) | low;
    }

     //Инициализация базового свободно бегущего таймера TIM4 (7.2 МГц)
    static void initTimerCore() {
        if ((TIM4->CR1 & TIM_CR1_CEN) == 0) {
            RCC->APB1ENR |= RCC_APB1ENR_TIM4EN;
            TIM4->PSC = 9;   
            TIM4->ARR = 0xFFFF; 
            TIM4->CNT = 0;
            TIM4->SR = 0;       
            TIM4->CCR2 = 7200;
            TIM4->DIER |= TIM_DIER_UIE | TIM_DIER_CC1IE | TIM_DIER_CC2IE; 
            NVIC_SetPriority(TIM4_IRQn, configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY);
            NVIC_EnableIRQ(TIM4_IRQn);
            TIM4->CR1 |= TIM_CR1_CEN; // Запуск таймера
        }
    }

    static void startSWGenerator(size_t pin_idx, float freq, uint8_t duty) {
        auto& node = gen_scheduler_table[pin_idx];
        const auto& cfg = McuPinsMatrix[pin_idx];
        //указатель на порт и маску пина для прерывания
        node.gpio = reinterpret_cast<GPIO_TypeDef*>(cfg.gpio_port_base);
        node.pin_mask = cfg.pin_mask;

        // Расчет тиков таймера (7.2 МГц)
        float total_period_ticks = SW_TICKS_PER_SEC / freq;
        node.high_duration_ticks = static_cast<uint32_t>((total_period_ticks * static_cast<float>(duty)) / 100.0f);
        node.low_duration_ticks = static_cast<uint32_t>(total_period_ticks) - node.high_duration_ticks;

        // Защитные интервалы
        if (node.high_duration_ticks == 0) node.high_duration_ticks = 1;
        if (node.low_duration_ticks == 0) node.low_duration_ticks = 1;

        node.is_high_phase = true;
        node.next_toggle_timestamp = getSystemTime32() + node.high_duration_ticks;

        // Защищаем критическую секцию изменения расписания
        __disable_irq();

        if (!node.is_active) {
            node.is_active = true;
            active_gen_indices[active_gen_count] = pin_idx;
            active_gen_count++;
        }

        // Сортировка вставками активных индексов по времени (по возрастанию)
        for (size_t i = 1; i < active_gen_count; ++i) {
            size_t key_idx = active_gen_indices[i];
            uint32_t key_time = gen_scheduler_table[key_idx].next_toggle_timestamp;
            int j = static_cast<int>(i) - 1;
            while (j >= 0 && gen_scheduler_table[active_gen_indices[j]].next_toggle_timestamp > key_time) {
                active_gen_indices[j + 1] = active_gen_indices[j];
                j--;
            }
            active_gen_indices[j + 1] = key_idx;
        }

        // Настройка физического пина
        size_t config_pin = pin_idx;
        if (config_pin > 15) config_pin -= 16;
        if (config_pin > 15) config_pin -= 4;
        GpioConfigurator::SetupPinOutput(node.gpio, config_pin);
        node.gpio->BSRR = node.pin_mask;

        // Загружаем в CCR1 время самого первого (ближайшего) события из очереди
        size_t next_idx = active_gen_indices[0];
        TIM4->CCR1 = static_cast<uint16_t>(gen_scheduler_table[next_idx].next_toggle_timestamp & 0xFFFF);

        __enable_irq();
    }

    static void startHWGenerator(size_t pin_idx, float freq, uint8_t duty) {
        TIM_TypeDef* TIMx = nullptr;
        const auto& cfg = McuPinsMatrix[pin_idx];
        if(pin_idx>15)pin_idx-=16;
        if(pin_idx>15)pin_idx-=4;
        GpioConfigurator::SetupPinPWM(reinterpret_cast<GPIO_TypeDef*>(cfg.gpio_port_base), pin_idx);
        // Расчет PSC и ARR для таймера :
        uint32_t total_divider = TIM_CLK / static_cast<uint32_t>(freq);
        uint32_t psc = 0;
        uint32_t arr = total_divider - 1;
        if (total_divider > MAX_ARR) {
            psc = total_divider / MAX_ARR;
            arr = (TIM_CLK / (psc + 1)) / static_cast<uint32_t>(freq) - 1;
        }
        uint32_t ccr_val = (duty * (arr + 1)) / 100;
        //ограничиваем ccr
        if(ccr_val == 0)ccr_val=1;
        if(ccr_val >= arr) ccr_val = arr - 1; 
        
        //конфигурируем таймер
        switch (cfg.timer->tim_num){
        case 2: TIMx = TIM2; break;
        case 3: TIMx = TIM3; break;
        default: return;
        }
        // 3. Базовая настройка таймера
        TIMx->CR1 &= ~TIM_CR1_CEN; // остановим, если был запущен
        TIMx->DIER &= ~(TIM_DIER_CC1IE | TIM_DIER_CC2IE | TIM_DIER_CC3IE | TIM_DIER_CC4IE | TIM_DIER_UIE);
        TIMx->PSC = psc;   
        TIMx->ARR = arr; 
        switch (cfg.timer->channel){
        case 1:
            TIMx->CCR1 = ccr_val;
            TIMx->CCMR1 &= ~TIM_CCMR1_OC1M;
            TIMx->CCMR1 |= (0x6 << TIM_CCMR1_OC1M_Pos) | TIM_CCMR1_OC1PE; // PWM mode 1 + Preload
            TIMx->CCER |= TIM_CCER_CC1E;
            break;
        case 2:
            TIMx->CCR2 = ccr_val;
            TIMx->CCMR1 &= ~TIM_CCMR1_OC2M;
            TIMx->CCMR1 |= (0x6 << TIM_CCMR1_OC2M_Pos) | TIM_CCMR1_OC2PE;
            TIMx->CCER |= TIM_CCER_CC2E;
            break;
        case 3:
            TIMx->CCR3 = ccr_val;
            TIMx->CCMR2 &= ~TIM_CCMR2_OC3M;
            TIMx->CCMR2 |= (0x6 << TIM_CCMR2_OC3M_Pos) | TIM_CCMR2_OC3PE;
            TIMx->CCER |= TIM_CCER_CC3E;
            break;
        case 4:
            TIMx->CCR4 = ccr_val;
            TIMx->CCMR2 &= ~TIM_CCMR2_OC4M;
            TIMx->CCMR2 |= (0x6 << TIM_CCMR2_OC4M_Pos) | TIM_CCMR2_OC4PE;
            TIMx->CCER |= TIM_CCER_CC4E;
            break;
        default:
            break;
        }     
        TIMx->CR1 |= TIM_CR1_CEN;
    }

    static void stopSWGenerator(size_t pin_idx) {
        gen_scheduler_table[pin_idx].is_active = false;
        // опускаем пин
        const auto& cfg = McuPinsMatrix[pin_idx];
        if (cfg.gpio_port_base) {
            reinterpret_cast<GPIO_TypeDef*>(cfg.gpio_port_base)->BRR = cfg.pin_mask;
        }
    }

    static void stopHWGenerator(size_t pin_idx) {
        TIM_TypeDef* TIMx = nullptr;
        const auto& cfg = McuPinsMatrix[pin_idx];
        if (cfg.gpio_port_base) {
            reinterpret_cast<GPIO_TypeDef*>(cfg.gpio_port_base)->BRR = cfg.pin_mask;
        }
         switch (cfg.timer->tim_num){
        case 2:
            TIMx = TIM2;
            break;
        case 3:
            TIMx = TIM3;
            break;
        default:
            return;
            break;
        }
        TIMx->CR1 &= ~TIM_CR1_CEN; 
        if(pin_idx>15)pin_idx-=16;
        if(pin_idx>15)pin_idx-=4;
        GpioConfigurator::resetExtiAndPeripheralState(reinterpret_cast<GPIO_TypeDef*>(cfg.gpio_port_base), pin_idx);
    }

    static void start_all_generators(){
        for (const auto& pin : McuPinsMatrix) {
            PinRuntimeState& l_pin = McuResourceManager::getRuntimeState(pin.index);
            if (l_pin.usage == PinUsage::GENERATOR) {
                if(l_pin.gen_method == GenMethod::SOFTWARE_BITBANG) {
                    startSWGenerator(static_cast<size_t>(pin.index) , l_pin.gen_freq , l_pin.gen_duty);
                }else{
                    startHWGenerator(static_cast<size_t>(pin.index) , l_pin.gen_freq , l_pin.gen_duty);
                }
            }
        }
    }

    static void stop_all_generators(){
        //блокируем планировщик
        active_gen_count = 0;
        for(uint8_t i = 0; i < 37; ++i) gen_scheduler_table[i] ={} ;
        for (const auto& pin : McuPinsMatrix) {
            PinRuntimeState& l_pin = McuResourceManager::getRuntimeState(pin.index);
            if (l_pin.usage == PinUsage::GENERATOR) {
                if(l_pin.gen_method == GenMethod::SOFTWARE_BITBANG) {
                    stopSWGenerator(static_cast<size_t>(pin.index));
                }else{
                    stopHWGenerator(static_cast<size_t>(pin.index));
                }
            }
        }
    }

    // ============================================================================
    // АППАРАТНЫЙ ЧАСТОТОМЕР
    // ============================================================================
    static void startHWMeasurement(size_t pin_idx, uint8_t avg_samples, const FreeRTOS::TaskBase *callerTask){
        if(callerTask == nullptr) return;
        current_hw_meas_state = ActiveMeasureState{};
        const auto& cfg = McuPinsMatrix[pin_idx];
        current_hw_meas_state.target_pin_mask = cfg.pin_mask;
        local_meas_params.avg_samples = avg_samples; 

        TIM_TypeDef* TIMx = nullptr;
        IRQn_Type irq_vector;
        switch (cfg.timer->tim_num) {
            case 2: TIMx = TIM2; irq_vector = TIM2_IRQn; break;
            case 3: TIMx = TIM3; irq_vector = TIM3_IRQn; break;
            default: return;
        }
        
        if(pin_idx > 15) pin_idx -= 16;
        if(pin_idx > 15) pin_idx -= 4;
        GpioConfigurator::SetupPinCapt(reinterpret_cast<GPIO_TypeDef*>(cfg.gpio_port_base), pin_idx);

        TIMx->CR1 &= ~TIM_CR1_CEN;
        TIMx->PSC = 0; 
        TIMx->ARR = 0xffff; 
        TIMx->DIER = 0;
        TIMx->CCMR1 = 0;
        TIMx->CCER = 0;

        uint8_t ch = cfg.timer->channel;
        setTimeoutEvent(local_meas_params.timeout_ms, callerTask, reinterpret_cast<uint32_t>(TIMx));       
        if (ch == 1) {
            TIMx->CCMR1 &= ~TIM_CCMR1_CC1S; 
            TIMx->CCMR1 |=  TIM_CCMR1_CC1S_0;
            TIMx->CCMR1 &= ~TIM_CCMR1_IC1F;
            TIMx->DIER |= (TIM_DIER_CC1IE | TIM_DIER_UIE);
            TIMx->CCER |= TIM_CCER_CC1E;
            current_hw_meas_state.target_pin_mask = TIM_SR_CC1IF;

            TIMx->SR = 0;
            NVIC_SetPriority(irq_vector, configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY);
            NVIC_EnableIRQ(irq_vector);
            TIMx->SR = 0;
            TIMx->CR1 |= TIM_CR1_CEN;
        }else if (ch == 2) {
            TIMx->CCMR1 &= ~TIM_CCMR1_CC2S; 
            TIMx->CCMR1 |=  TIM_CCMR1_CC2S_0;
            TIMx->CCMR1 &= ~TIM_CCMR1_IC2F;
            TIMx->DIER |= (TIM_DIER_CC2IE | TIM_DIER_UIE);
            TIMx->CCER |= TIM_CCER_CC2E;
            current_hw_meas_state.target_pin_mask = TIM_SR_CC2IF;

            TIMx->SR = 0;
            NVIC_SetPriority(irq_vector, configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY);
            NVIC_EnableIRQ(irq_vector);
            TIMx->SR = 0;
            TIMx->CR1 |= TIM_CR1_CEN;
        }else if (ch == 3) {
            TIMx->CCMR2 &= ~TIM_CCMR2_CC3S; 
            TIMx->CCMR2 |=  TIM_CCMR2_CC3S_0;
            TIMx->CCMR2 &= ~TIM_CCMR2_IC3F;
            TIMx->DIER |= (TIM_DIER_CC3IE | TIM_DIER_UIE);
            TIMx->CCER |= TIM_CCER_CC3E;
            current_hw_meas_state.target_pin_mask = TIM_SR_CC3IF;

            TIMx->SR = 0;
            NVIC_SetPriority(irq_vector, configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY);
            NVIC_EnableIRQ(irq_vector);
            TIMx->SR = 0;
            TIMx->CR1 |= TIM_CR1_CEN;
        }else if (ch == 4) {
            TIMx->CCMR2 &= ~TIM_CCMR2_CC4S; 
            TIMx->CCMR2 |=  TIM_CCMR2_CC4S_0;
            TIMx->CCMR2 &= ~TIM_CCMR2_IC4F;
            TIMx->DIER |= (TIM_DIER_CC4IE | TIM_DIER_UIE);          
            TIMx->CCER |= TIM_CCER_CC4E;
            current_hw_meas_state.target_pin_mask = TIM_SR_CC4IF;

            TIMx->SR = 0;
            NVIC_SetPriority(irq_vector, configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY);
            NVIC_EnableIRQ(irq_vector);
            TIMx->SR = 0;
            TIMx->CR1 |= TIM_CR1_CEN;
        }
    }

    // ============================================================================
    // ПРОГРАММНЫЙ ЧАСТОТОМЕР (EXTI)
    // ============================================================================
    static void startSWMeasurement(size_t pin_idx, uint8_t avg_samples, const FreeRTOS::TaskBase *callerTask) {
        if(callerTask == nullptr) return;
        current_sw_meas_state = ActiveMeasureState{};
        const auto& cfg = McuPinsMatrix[pin_idx];
        current_sw_meas_state.target_pin_mask = cfg.pin_mask;
        required_avg_samples = avg_samples;

        setTimeoutEvent(local_meas_params.timeout_ms, callerTask, 0);

        if(pin_idx>15)pin_idx-=16;
        if(pin_idx>15)pin_idx-=4;
        GpioConfigurator::SetupPinExti(reinterpret_cast<GPIO_TypeDef*>(cfg.gpio_port_base), pin_idx, GpioConfigurator::PullMode::PullUp, GpioConfigurator::ExtiTrigger::Rising);
        meas_active = true;
    }

    // ========================================================================
    // ВЫПОЛНЕНИЕ ИЗМЕРЕНИЯ
    // ========================================================================
    static int8_t executeMeasurement(FreeRTOS::TaskBase *task) {
        local_meas_params = McuResourceManager::getMeasureParams();
        if (!local_meas_params.measurement_pin.has_value()) {
            return -1;//"ERROR: No measurement pin configured. Use config_measure first.\r\n";
        }
        if(McuResourceManager::states[static_cast<size_t>(local_meas_params.measurement_pin.value())].meas_method == MeasMethod::HARDWARE_INPUT_CAPTURE){
            startHWMeasurement(static_cast<size_t>(local_meas_params.measurement_pin.value()), local_meas_params.avg_samples, task);
            return 0;
        }else 
        if(McuResourceManager::states[static_cast<size_t>(local_meas_params.measurement_pin.value())].meas_method == MeasMethod::SOFTWARE_EXTI){
            startSWMeasurement(static_cast<size_t>(local_meas_params.measurement_pin.value()), local_meas_params.avg_samples, task);
            return 0;
        } 
        return -2;// "ERROR: UNKNOW CAPTURE METHOD";
    }

    static MeasureParams getMeasParam(){
        return local_meas_params;
    }

    static  std::optional<ActiveMeasureState> getMeasuremnetStatus(){
        if (local_meas_params.measurement_pin.has_value()){
            PinRuntimeState& l_pin = McuResourceManager::getRuntimeState(local_meas_params.measurement_pin.value());
            if(l_pin.meas_method == MeasMethod::HARDWARE_INPUT_CAPTURE)
                return current_hw_meas_state;
            else
                return current_sw_meas_state;
        }
        return std::nullopt;
    }

    static void getRawMeasurment(uint32_t* dest, uint8_t count){
        for(uint8_t i = 0 ; i < count; ++i)
            dest[i] = raw_samples_buffer[i];
        // std::copy_n(raw_samples_buffer.begin(), count, dest->begin());
    }
    // ============================================================================
    // ИНТЕРФЕЙСНЫЕ ПРЕРЫВАНИЯ АППАРАТНОГО УРОВНЯ
    // ============================================================================
    static inline void handleGenericExtiISR(uint8_t line_num) {
        uint32_t current_mask = (1 << line_num);
        
        // Проверяем совпадение маски линии с маской измеряемого пина и статус флага PR
        if ((current_sw_meas_state.target_pin_mask == current_mask) && (EXTI->PR & current_mask)) {
            EXTI->PR = current_mask; // Сбрасываем флаг прерывания 
            if(overcaptureSW){
                overcaptureSW = false;
                EXTI->IMR &= ~current_sw_meas_state.target_pin_mask; // отключаем EXTI
                current_sw_meas_state.success = false;
                current_sw_meas_state.error_msg = "ERROR: Over capture input signal\n\r";

                if(event.caller_task_ptr){
                    BaseType_t higherPriorityTaskWoken = pdFALSE;
                    event.caller_task_ptr->notifyGiveFromISR(higherPriorityTaskWoken);
                    event.caller_task_ptr = nullptr;
                    if (higherPriorityTaskWoken) {
                        FreeRTOS::Kernel::yield();
                    }   
                }
                return;
            }
            overcaptureSW = true;
            if (!meas_active) return;
            uint32_t current_time = getSystemTime32();

            resetTimeoutEvent();
            if (current_sw_meas_state.is_first_edge) {
				current_sw_meas_state.last_captured_time32 = current_time;
				current_sw_meas_state.is_first_edge = false;
                return;
			}
			// Вычисляем дельту времени
			uint32_t period_ticks = current_time - current_sw_meas_state.last_captured_time32;
			current_sw_meas_state.last_captured_time32 = current_time;
			if (period_ticks > 0 && current_sw_meas_state.captured_samples < 100) {
				float instant_freq = SW_TICKS_PER_SEC / static_cast<float>(period_ticks);
				raw_samples_buffer[current_sw_meas_state.captured_samples++] = instant_freq;
				// Если набрали нужное количество отсчетов — будим задачу
				if (current_sw_meas_state.captured_samples >= required_avg_samples) {

                    EXTI->IMR &= ~current_sw_meas_state.target_pin_mask; // отключаем EXTI
					meas_active = false; // Блокируем дальнейшую обработку EXTI

                    current_sw_meas_state.success = true;
                    current_sw_meas_state.error_msg = "";

                    configASSERT(event.caller_task_ptr != nullptr);
                    BaseType_t higherPriorityTaskWoken = pdFALSE; 
                    event.caller_task_ptr->notifyGiveFromISR(higherPriorityTaskWoken); 
                    if (higherPriorityTaskWoken) {
                           FreeRTOS::Kernel::yield();
                    }
                    event.caller_task_ptr = nullptr;
				}
			}
            overcaptureSW = false;
		}
	}

    static inline void handleTim4Interrupt() {
        uint32_t sr = TIM4->SR; 
        //Обработка переполнения
        if (sr & TIM_SR_UIF) {
            TIM4->SR = (uint16_t)~TIM_SR_UIF; 
            sw_timer_overflow_count++;
        }
        //обработка Output Compare Канала 2. таймаут
        if ((sr & TIM_SR_CC2IF)) {
            TIM4->SR = (uint16_t)~TIM_SR_CC2IF;
            TIM4->CCR2 += 7200;
            if(event.is_active){
                if(event.counter){
                    event.counter--;
                }else{
                    event.is_active = false;
                    if(event.TIMx == nullptr){//софтовый
                        EXTI->IMR &= ~current_sw_meas_state.target_pin_mask; // отключаем EXTI
                        current_sw_meas_state.success = false;
                        current_sw_meas_state.error_msg = "FREQ 0 Hz (no signal)";
                    }else{//аппаратный
                        event.TIMx->DIER &= ~(TIM_DIER_CC1IE | TIM_DIER_CC2IE | TIM_DIER_CC3IE | TIM_DIER_CC4IE | TIM_DIER_UIE);
                        event.TIMx->CR1 &= ~TIM_CR1_CEN;
                        if (event.TIMx == TIM2) NVIC_DisableIRQ(TIM2_IRQn);
                        else if (event.TIMx == TIM3) NVIC_DisableIRQ(TIM3_IRQn);
                        current_hw_meas_state.success = false;
                        current_hw_meas_state.error_msg = "FREQ 0 Hz (no signal)";
                    }
                    if(event.caller_task_ptr){
                        BaseType_t higherPriorityTaskWoken = pdFALSE;
                        event.caller_task_ptr->notifyGiveFromISR(higherPriorityTaskWoken);
                        event.caller_task_ptr = nullptr;
                        if (higherPriorityTaskWoken) {
                            FreeRTOS::Kernel::yield();
                        }   
                    }
                }
            }
        }
        //Обработка Output Compare Канала 1. софт шим
        if ((sr & TIM_SR_CC1IF)) {
            TIM4->SR = (uint16_t)~TIM_SR_CC1IF; 
            if(active_gen_count){
                uint32_t current_time = getSystemTime32(); 
                //Обрабатываем и переключаем только те пины, чье время уже ПРИШЛО
                size_t processed_count = 0;
                for (size_t i = 0; i < active_gen_count; ++i) {
                    size_t idx = active_gen_indices[i];
                    auto& node = gen_scheduler_table[idx];
                    // Использование беззнакового приведения для защиты от джиттера и переполнений 32-битного времени
                    // Если (текущее_время - запланированное) в формате int32_t < 0, значит время еще НЕ ПРИШЛО
                    if (static_cast<int32_t>(current_time - node.next_toggle_timestamp) < 0) {
                        break;
                    }
                    if (node.is_high_phase) {
                        node.gpio->BRR = node.pin_mask; 
                        node.next_toggle_timestamp += node.low_duration_ticks;
                        node.is_high_phase = false;
                    } else {
                        node.gpio->BSRR = node.pin_mask; 
                        node.next_toggle_timestamp += node.high_duration_ticks;
                        node.is_high_phase = true;
                    }
                    processed_count++; // Запоминаем количество обработанных элементов
                }
                // Перемещаем обработанные элементы на их новые места.
                // Так как массив изначально упорядочен, мы просто сдвигаем измененные элементы .
                for (size_t p = 0; p < processed_count; ++p) {
                    size_t target_idx = active_gen_indices[0]; 
                    uint32_t target_time = gen_scheduler_table[target_idx].next_toggle_timestamp;
                
                    size_t j = 1;
                    while (j < active_gen_count && static_cast<int32_t>(gen_scheduler_table[active_gen_indices[j]].next_toggle_timestamp - target_time) < 0) {
                        active_gen_indices[j - 1] = active_gen_indices[j];
                        j++;
                    }
                    active_gen_indices[j - 1] = target_idx;
                }
                // Назначаем прерывание на следующее событие с защитой от пропуска тиков
                if (active_gen_count > 0) {
                    size_t next_idx = active_gen_indices[0];
                    uint32_t next_event = gen_scheduler_table[next_idx].next_toggle_timestamp;
                    uint16_t next_ccr = static_cast<uint16_t>(next_event & 0xFFFF);
                    uint16_t current_cnt = TIM4->CNT;

                    // Если мы вычисляли это слишком долго, или события слиплись по времени,
                    // сдвигаем CCR1 , чтобы дать процессору 
                    // гарантированно выйти из ISR и продвинуть системное время во FreeRTOS.
                    if (static_cast<int16_t>(current_cnt - next_ccr) >= 0) {
                        TIM4->CCR1 = current_cnt + 10;//90; 
                    } else {
                        TIM4->CCR1 = next_ccr;
                    }
                }
            }
        }
    }

    static inline void captureCalc(uint16_t current_ccr) {
        resetTimeoutEvent();
        current_hw_meas_state.last_captured_time32 = (hw_timer_overflow_count<<16) + current_ccr;

        if (current_hw_meas_state.is_first_edge) { 
            current_hw_meas_state.prew_captured_time32 = current_ccr; 
            hw_timer_overflow_count = 0;
            current_hw_meas_state.is_first_edge = false;
        } else {
            uint32_t period = current_hw_meas_state.last_captured_time32-current_hw_meas_state.prew_captured_time32;
            current_hw_meas_state.prew_captured_time32 = current_ccr;
            hw_timer_overflow_count = 0;

            if (period > 0 && current_hw_meas_state.captured_samples < 100) {
                raw_samples_buffer[current_hw_meas_state.captured_samples++] = HW_TICKS_PER_SEC / period;
                if (current_hw_meas_state.captured_samples >= local_meas_params.avg_samples) {
                    // Полная остановка периферии
                    event.TIMx->CR1 &= ~TIM_CR1_CEN;
                    event.TIMx->DIER &= ~(TIM_DIER_CC1IE | TIM_DIER_CC2IE | TIM_DIER_CC3IE | TIM_DIER_CC4IE | TIM_DIER_UIE);
                    event.TIMx->CCER &= ~(TIM_CCER_CC1E | TIM_CCER_CC2E | TIM_CCER_CC3E | TIM_CCER_CC4E);
                    if (event.TIMx == TIM2) NVIC_DisableIRQ(TIM2_IRQn);
                    else if (event.TIMx == TIM3) NVIC_DisableIRQ(TIM3_IRQn);

                    current_hw_meas_state.success = true;
                    current_hw_meas_state.error_msg = "";
                    cancelTimeoutEvent();

                    if(event.caller_task_ptr != nullptr){
                        bool higherPriorityTaskWoken = false;
                        event.caller_task_ptr->notifyGiveFromISR(higherPriorityTaskWoken); 
                        if (higherPriorityTaskWoken) {
                            FreeRTOS::Kernel::yield();
                        }
                        event.caller_task_ptr = nullptr;
                    }
                }
            }
        }
    }

    static inline void overaptureInteruptWorker(TIM_TypeDef* TIMx){
        // Полная остановка периферии
        event.TIMx->CR1 &= ~TIM_CR1_CEN;
        event.TIMx->DIER &= ~(TIM_DIER_CC1IE | TIM_DIER_CC2IE | TIM_DIER_CC3IE | TIM_DIER_CC4IE | TIM_DIER_UIE);
        event.TIMx->CCER &= ~(TIM_CCER_CC1E | TIM_CCER_CC2E | TIM_CCER_CC3E | TIM_CCER_CC4E);
        if (event.TIMx == TIM2) NVIC_DisableIRQ(TIM2_IRQn);
        else if (event.TIMx == TIM3) NVIC_DisableIRQ(TIM3_IRQn);

        current_hw_meas_state.success = false;
        current_hw_meas_state.error_msg = "ERROR: Over capture input signal\n\r";
        cancelTimeoutEvent();

        if(event.caller_task_ptr != nullptr){
            bool higherPriorityTaskWoken = false;
            event.caller_task_ptr->notifyGiveFromISR(higherPriorityTaskWoken); 
            if (higherPriorityTaskWoken) {
                FreeRTOS::Kernel::yield();
            }
            event.caller_task_ptr = nullptr;
        }
    }
	
    static inline void handleTim2and3Interrupt(TIM_TypeDef* TIMx) {
        uint32_t sr = TIMx->SR;
        uint16_t current_ccr=0; 
        // Переполнение 
        if (sr & TIM_SR_UIF) {
            TIMx->SR = ~TIM_SR_UIF;
            hw_timer_overflow_count ++; 
        }

        // перезахват
        if(sr & TIM_SR_CC1OF){
            TIMx->SR = ~TIM_SR_CC1OF;
            overaptureInteruptWorker(TIMx);
            return;
        }
        if(sr & TIM_SR_CC2OF){
            TIMx->SR = ~TIM_SR_CC2OF;
            overaptureInteruptWorker(TIMx);
            return;
        }
        if(sr & TIM_SR_CC3OF){
            TIMx->SR = ~TIM_SR_CC3OF;
            overaptureInteruptWorker(TIMx);
            return;
        }
        if(sr & TIM_SR_CC4OF){
            TIMx->SR = ~TIM_SR_CC4OF;
            overaptureInteruptWorker(TIMx);
            return;
        }

        // Захват
        if(sr & TIM_SR_CC1IF){
            current_ccr =TIMx->CCR1;
            if(current_hw_meas_state.target_pin_mask == TIM_SR_CC1IF){
                captureCalc(current_ccr);
                return;
            }
        }
        if(sr & TIM_SR_CC2IF){
            current_ccr =TIMx->CCR2;
            if(current_hw_meas_state.target_pin_mask == TIM_SR_CC2IF){
                captureCalc(current_ccr);
                return;
            }
        }
        if(sr & TIM_SR_CC3IF){
            current_ccr =TIMx->CCR3;
            if(current_hw_meas_state.target_pin_mask == TIM_SR_CC3IF){
                captureCalc(current_ccr);
                return;
            }
        }
        if(sr & TIM_SR_CC4IF){
            current_ccr =TIMx->CCR4;
            if(current_hw_meas_state.target_pin_mask == TIM_SR_CC4IF)
                captureCalc(current_ccr);
        }
        //по хорошену надо обработать еще captureOverflow, но китайский камень "сожрал"
        //слишком много времени. стыдно... но антиалисасинга не будет(
    }   
};

// ============================================================================
// СИ-ВЕКТОРЫ ТАБЛИЦЫ ПРЕРЫВАНИЙ
// ============================================================================
extern "C"{
    void TIM2_IRQHandler(void) { SoftwareSystemCore::handleTim2and3Interrupt(TIM2); }
    void TIM3_IRQHandler(void) { SoftwareSystemCore::handleTim2and3Interrupt(TIM3); }
	void TIM4_IRQHandler(void) { SoftwareSystemCore::handleTim4Interrupt(); }

	void EXTI0_IRQHandler(void) { SoftwareSystemCore::handleGenericExtiISR(0); }
	void EXTI1_IRQHandler(void) { SoftwareSystemCore::handleGenericExtiISR(1); }
	void EXTI2_IRQHandler(void) { SoftwareSystemCore::handleGenericExtiISR(2); }
	void EXTI3_IRQHandler(void) { SoftwareSystemCore::handleGenericExtiISR(3); }
	void EXTI4_IRQHandler(void) { SoftwareSystemCore::handleGenericExtiISR(4); }
	void EXTI9_5_IRQHandler(void) {
		uint32_t pr = EXTI->PR;
		if (pr & (1 << 5)) SoftwareSystemCore::handleGenericExtiISR(5);
		if (pr & (1 << 6)) SoftwareSystemCore::handleGenericExtiISR(6);
		if (pr & (1 << 7)) SoftwareSystemCore::handleGenericExtiISR(7);
		if (pr & (1 << 8)) SoftwareSystemCore::handleGenericExtiISR(8);
		if (pr & (1 << 9)) SoftwareSystemCore::handleGenericExtiISR(9);
	}
	void EXTI15_10_IRQHandler(void) {
		uint32_t pr = EXTI->PR;
		if (pr & (1 << 10)) SoftwareSystemCore::handleGenericExtiISR(10);
		if (pr & (1 << 11)) SoftwareSystemCore::handleGenericExtiISR(11);
		if (pr & (1 << 12)) SoftwareSystemCore::handleGenericExtiISR(12);
		if (pr & (1 << 13)) SoftwareSystemCore::handleGenericExtiISR(13);
		if (pr & (1 << 14)) SoftwareSystemCore::handleGenericExtiISR(14);
		if (pr & (1 << 15)) SoftwareSystemCore::handleGenericExtiISR(15);
	}
}