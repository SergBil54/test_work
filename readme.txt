Тестовое задание: Программируемый измерительно-управляющий контроллер

Разработана  прошивка для микроконтроллера семейства STM32F1(STM32F103CBT6).
Прошивка базируется на ОCРВ FreeRTOS, виртуальный COM-порт реализован при помощи 
HAL библиотеки от ST, для работы с остальной периферией  CMSIS.

Физические ограничения:
таймер 1 используется HAL библиотекой.
таймер 4 используется для реализации программного ШИМ, частотомера, и реализации таймаутов.

аппаратный генератор
	диапазон частот 1Гц — 36МГц, шаг 1Гц
	скважность 1-99%, шаг 1%
программный генератор
	диапазон частот 1Гц — 10КГц, шаг 1Гц
	скважность 1-99%, шаг 1%
аппаратный частотомер
	точность 1Гц
	не целесообразно пытаться измерять частоты выше ~100КГц, обусловлено длительностью 
	обработки прерывания захвата
программный частотомер
	точность 1Гц
	не целесообразно пытаться измерять частоты выше ~100КГц, обусловлено длительностью
	обработки прерывания EXTI  и тактовой частотой таймера (7,2МГц)
	Оба частотомера при событии Over capture сообщат от этом «ERROR: Over capture input signal» 
	и прекратят измерение.

Реализованные команды

Основные команды
help
возвращает список доступных команд:
Available commands:
  help - Show this help message
  echo <text> - Return ECHO <text>
  pinout- A list of pins with their status and hardware capabilities
  config_gen <pin> <freq> <duty> - Set up a pin for continuous signal generation
  gen <start/stop> - Start/stop generation
  config_measure <pin> - Set up a pin for frequency measurement
  measure_params <avg> <filter> <timeout_ms> - Set the measurement parameters
	filter must be none, mean, median, min or max
  freq - Show measuse

echo <text>
возвращает:
ECHO <text>

pinout
Показывает состояние пинов и доступные ресурсы:
PA0     MEASUREMENT (HARDWARE)  TIM2 CH1
PA1     FREE    TIM2 CH2
PA2     FREE    TIM2 CH3
PA3     FREE    TIM2 CH4
PA4     FREE
PA5     FREE
PA6     FREE    TIM3 CH1
PA7     FREE    TIM3 CH2
PA8     FREE
PA9     USART1_TX
PA10    USART1_RX
PA11    USB_DM
PA12    USB_DP
PA13    SWDIO
PA14    SWCLK
PA15    FREE
PB0     GENERATOR (HARDWARE)    1000000.00Hz 50%	TIM3 CH3
PB1     FREE    TIM3 CH4
PB2     FREE
PB3     FREE
PB4     FREE
PB5     FREE
PB6     FREE
PB7     FREE
PB8     FREE
PB9     FREE
PB10    FREE
PB11    FREE
PB12    FREE
PB13    FREE
PB14    FREE
PB15    FREE
PC13    FREE
PC14    FREE
PC15    FREE
PD0     RCC_OSC_IN
PD1     RCC_OSC_OUT
Generators are started

Команды генератора

config_gen <pin> <freq> <duty>
Настраивает пин для непрерывной генерации сигнала, возвращает:
GEN CONFIGURED on PB0: 1000000Hz 50% (hardware)
Выполняется только при остановленном генераторе

gen <start/stop>
Запустить/остановить генерацию

Команды частотомера

config_measure <pin>
Настраивает пин для измерения частоты

measure_params <avg> <filter> <timeout>
Установить параметры измерения
допускаются команды вида
measure_params <avg> <filter>
measure_params <avg>
avg может находиться в диапазоне от 1 до 100
filter может принимать:
	none, mean, median, min или max
timeout может находиться в диапазоне от 1 до 10000


freq
Выполняет измерение с текущими параметрами

Архитектура проекта.

	Прошивка построена с использованием ОСРВ, что автоматически решает задачи 
синхронизации и позволяет сосредоточится на основных задачах проекта.
После старта системы и минимально необходимой инициализации периферии 
стартуют 3 задачи: MainTask, cliUart, cliVCOM.
MainTask проводит настройку UART, CDC Device и засыпает.
Задачи CliUart и CliVCOM отвечают за связь и реализованы в классе CliChannelTask. 
Они собирают строку команды при получении «\n\r» вызывают метод  CliParser::parseAndExecute
в  котором определяется команда и вызывается ее обработчик.

	За менеджмент ресурсов отвечает отвечает класс McuResourceManager. Он хранит 
данные о пинах в двух массивах структур, один содержит доступные ресурсы 
пина(McuPinsMatrix), второй данные текущей конфигурации(PinRuntimeState states[37]), 
настраивает конфигурации пинов в соответствии с этими данными.

	Класс SoftwareSystemCore реализует всю логику генераторов и частотомеров, 
при запуске он получает данные о конфигурациях пинов из McuResourceManager 
и настраивает соответствующую периферию.
	С аппраратным шим все просто, настраивается и запускается соответствующий таймер в режиме PWM.
	В программном генераторе организована очередь событий, которая всегда поддерживается в 
сортированном состоянии по возрастанию «расстояния» до события которое уже произошли 
«задвигаются» на свою новую позиции в очереди.
	И в программном и аппаратном частотомере реализовано расширение таймера до 32 бит 
по двум отсчетам вычисляется частота. Реализована защита от повторного захвата пока 
идет обработка прерываний. 