// а здесь "закончились" синглтоны(
#pragma once

#include <string_view>
#include <charconv>
#include <cstdio>
#include <climits>
#include <array>
#include <algorithm>
#include <numeric>

#include "FreeRTOS/Queue.hpp"
#include "FreeRTOS/Task.hpp"
#include <FreeRTOS/Mutex.hpp>
#include "uart/uart.hpp"
#include "vcom/vcom.hpp"
#include "pin_controler/pin_controller.hpp"

enum class SourceId : uint8_t {
    UART,
    VCOM
};

enum class FilterMethod : uint8_t { NONE, MEAN, MEDIAN, MIN, MAX };

class CliParser {
private:
    inline static bool generator_is_start = false;
    inline static FilterMethod current_filter = FilterMethod::NONE;

    static void sendReply(SourceId source, std::string_view msg) {
        if (source == SourceId::UART) {
            CmsisUart1::sendBuffer(msg.data(), msg.size());
        } 
        else if (source == SourceId::VCOM) {
            if (CdcDevice::isConnected()) {
                CdcDevice::sendBuffer(msg.data(), msg.size());
            }
        }
    }

    static std::string_view float_to_sv(char* buf_start, char* buf_end, float value, int precision = 1) {
        if (buf_start >= buf_end) return std::string_view(buf_start, 0);
        char* ptr = buf_start;
        //Обработка знака
        if (value < 0.0f) {
            if (ptr < buf_end) *ptr++ = '-';
            value = -value;
        }
        // Поправка на округление (для precision = 1 это 0.5, для precision = 2 это 0.05 и т.д.)
        float multiplier = 1.0f;
        for (int i = 0; i < precision; ++i) multiplier *= 10.0f;
        value = std::round(value * multiplier) / multiplier;
        //Разделение на части
        unsigned long int_part = static_cast<unsigned long>(value);
        unsigned long frac_part = static_cast<unsigned long>(std::round((value - int_part) * multiplier));
        // Обработка переполнения дробной части при округлении (например, 0.99 -> 1.00)
        if (frac_part >= multiplier) {
            int_part += 1;
            frac_part = 0;
        }
        //Перевод целой части (запись задом наперед, затем разворот)
        char* int_start = ptr;
        if (int_part == 0) {
            if (ptr < buf_end) *ptr++ = '0';
        } else {
            while (int_part > 0 && ptr < buf_end) {
                *ptr++ = '0' + (int_part % 10);
                int_part /= 10;
            }
            // Разворачиваем целую часть в буфере
            char* low = int_start;
            char* high = ptr - 1;
            while (low < high) {
                char temp = *low;
                *low++ = *high;
                *high-- = temp;
            }
        }
        //Добавляем точку
        if (precision > 0 && ptr < buf_end) {
            *ptr++ = '.';
            //Перевод дробной части (с сохранением ведущих нулей, например .05)
            char* frac_start = ptr;
            for (int i = 0; i < precision && ptr < buf_end; ++i) {
                *ptr++ = '0'; // Заполняем нулями
            }
            char* frac_end = ptr - 1;
            while (frac_part > 0 && frac_end >= frac_start) {
                *frac_end-- = '0' + (frac_part % 10);
                frac_part /= 10;
            }
        }
        return std::string_view(buf_start, ptr - buf_start);
    }
////////////////////////////////////////////////////////

    inline static uint32_t filter_buff[100] = {};

//Среднее арифметическое (Mean)
//простое среднее арифметическе
    static uint32_t calculateMean(uint32_t* arr, size_t count) {
        // uint64_t sum = std::accumulate(arr->begin(), arr->begin() + count, 0ULL);
        uint64_t sum = 0;
        for(uint8_t i = 0; i < count; ++i){
            sum += arr[i];
        }
        return static_cast<uint32_t>((sum + (count / 2)) / count);
    }

//Медиана (Median)
//сортируем, берем чентральный элемент
//если элементов четное число, берем среднее центральных
    static uint32_t calculateMedian(uint32_t* arr, size_t count) {
        // Идем по массиву и сортируем его по возрастанию
        for (size_t i = 1; i < count; ++i) {
            uint32_t key = arr[i];
            int32_t j = static_cast<int32_t>(i) - 1;
            
            while (j >= 0 && arr[j] > key) {
                arr[j + 1] = arr[j];
                j = j - 1;
            }
            arr[j + 1] = key;
        }
        if(!count%2){//четное
            return ((arr[count / 2] + arr[count / 2 + 1])/2);
        }
        return arr[count / 2 + 1];//нечетное
    }

// //Минимальное значение (Min)
    static uint32_t calculateMin(uint32_t* arr, size_t count) {
        uint32_t res = 0xffffffff;
        for(uint8_t i = 0; i < count; ++i) if(res > arr[i]) res = arr[i];
        return res;
    }

// //Максимальное значение (Max)
    static uint32_t calculateMax(uint32_t* arr, size_t count) {
        uint32_t res = 0;
        for(uint8_t i = 0; i < count; ++i) if(res < arr[i]) res = arr[i];
        return res;
    }
//в теории можно дописат калмана, но надо понимать
//физику процесса 

//for debug 
public:    
//**************************************************************************************/
////// echo <text>
    static void cmdEcho(SourceId source, std::string_view args){// complite
        sendReply(source, "ECHO ");
        sendReply(source,args);
        sendReply(source,"\r\n");
    }

////// pinout
    static void cmdPinout(SourceId source, std::string_view args){// complite 
        std::array<char, 25> buff{};
        for (const auto& pin : McuPinsMatrix) {
            PinRuntimeState& l_pin = McuResourceManager::getRuntimeState(pin.index);
            sendReply(source, pin.name_str); sendReply(source,"\t");
            sendReply(source, l_pin.owner_description); sendReply(source,"\t");
            if(l_pin.usage == PinUsage::GENERATOR){
                sendReply(source, float_to_sv(buff.data(), buff.data() + buff.size(), l_pin.gen_freq,2));
                sendReply(source, "Hz ");
                sendReply(source, float_to_sv(buff.data(), buff.data() + buff.size(), l_pin.gen_duty,0));
                sendReply(source, "%");
            }
            if(pin.timer.has_value()) sendReply(source, pin.timer->description);
            sendReply(source, "\n\r");
        }
        if(generator_is_start){
            sendReply(source, "Generators are started\n\r");
        }else{
            sendReply(source, "Generators are stoped\n\r");
        }
    }
////// config_gen <pin> <freq> <duty>
    static void cmdConfig_gen(SourceId source, std::string_view args){// complite
        if (args.empty()) {
            sendReply(source, "ERROR: Usage: <pin> <freq> <duty_int>\r\n");
            return;
        }
        if(generator_is_start){
            sendReply(source, "ERROR: before spot generator\r\n");
            return;
        }
        size_t pin_space = args.find(' ');
        if (pin_space == std::string_view::npos) {
            sendReply(source, "ERROR: Missing frequency and duty cycle\r\n");
            return;
        }
        //pin
        std::string_view pin = args.substr(0,pin_space);
        std::string_view remaining = args.substr(pin_space + 1);
        size_t non_space = remaining.find_first_not_of(" \t");
        if (non_space == std::string_view::npos) {
            sendReply(source, "ERROR: Missing frequency argument\r\n");
            return;
        }
        remaining.remove_prefix(non_space);
        //freq
        float freq = 0.0;
        //Парсим целую часть числа
        int int_part = 0;
        auto [ptr1, ec1] = std::from_chars(remaining.data(), remaining.data() + remaining.size(), int_part);
        if (ec1 != std::errc{}) {
            sendReply(source, "ERROR: Invalid frequency format\r\n");
            return;
        }
        freq = static_cast<float>(int_part);
        // Вычисляем, где остановился парсер целой части
        remaining = std::string_view(ptr1, (remaining.data() + remaining.size()) - ptr1);
        //Если следующий символ — точка, значит есть дробная часть
        if (!remaining.empty() && remaining[0] == '.') {
            remaining.remove_prefix(1); // Отрезаем точку
            // Считаем, сколько цифр в дробной части, чтобы правильно рассчитать делитель
            size_t fract_digits = remaining.find_first_not_of("0123456789");
            if (fract_digits == std::string_view::npos) {
                fract_digits = remaining.size();
            }
            if (fract_digits > 0) {
                int fract_part = 0;
                // Парсим дробную часть как целое число
                auto [ptr_f, ec_f] = std::from_chars(remaining.data(), remaining.data() + fract_digits, fract_part);
                if (ec_f == std::errc{}) {
                    // Вычисляем делитель (10, 100, 1000 и т.д. в зависимости от количества цифр)
                    float divider = 1.0f;
                    for (size_t i = 0; i < fract_digits; ++i) {
                        divider *= 10.0f;
                    }
                    // Добавляем дробную часть к результату
                    freq += static_cast<float>(fract_part) / divider;
                }
                // Сдвигаем остаток строки за дробную часть
                remaining.remove_prefix(fract_digits);
            }
        }
        // Пропускаем пробелы перед третьим аргументом
        non_space = remaining.find_first_not_of(" \t");
        if (non_space == std::string_view::npos) {
            sendReply(source, "ERROR: Missing duty cycle argument\r\n");
            return;
        }
        remaining.remove_prefix(non_space);
        //duty
        uint8_t duty = 0;
        auto [ptr2, ec2] = std::from_chars(remaining.data(), remaining.data() + remaining.size(), duty);
        if (ec2 != std::errc{}) {
            sendReply(source, "ERROR: Invalid duty cycle format\r\n");
            return;
        }
        if (duty < 1 || duty > 99) {
            sendReply(source, "ERROR: Out of range. Duty: 1-99\r\n");
            return;
        }
        std::string_view tmp = McuResourceManager::configureGenerator(pin, freq, duty);
        if(tmp == "% (hardware)" || tmp == "% (software)"){
            std::array<char, 25> buff{};
            sendReply(source, "GEN CONFIGURED on ");
            sendReply(source, pin);
            sendReply(source, ": ");
            sendReply(source, float_to_sv(buff.data(), buff.data() + buff.size(), freq,0));
            sendReply(source, "Hz ");
            sendReply(source, float_to_sv(buff.data(), buff.data() + buff.size(), duty,0));
        }else{
            sendReply(source, "PIN IS BUSY: ");
        }
        sendReply(source,tmp);
        sendReply(source, "\n\r");
    }
////// gen <start/stop>
    static void cmdGen(SourceId source, std::string_view args){// complite
         if (args == "start") {
            SoftwareSystemCore::start_all_generators();
            generator_is_start = true;
            sendReply(source, "GEN STARTED\n\r");            
        } else if (args == "stop") {
            SoftwareSystemCore::stop_all_generators();
            generator_is_start = false;
            sendReply(source, "GEN STOPPED\n\r");
        } else {
            sendReply(source, "ERROR: Use 'gen start' or 'gen stop'\r\n");
        }
    }
////// config_measure <pin>
    static void cmdConfig_measure(SourceId source, std::string_view args){// complit
        if (args.empty()) {
            sendReply(source, "ERROR: Usage: config_measure <pin>\r\n");
            return;
        }
        size_t pin_space = args.find(' ');
        std::string_view pin;
        if (pin_space == std::string_view::npos) {
            pin = args;
        }
        //pin
        std::string_view tmp = McuResourceManager::configureMeasurement(pin);
        if(tmp == "(hardware)"|| tmp =="(software)"){
            sendReply(source, "MEASURE CONFIGURED on ");
            sendReply(source, pin);
            sendReply(source, " ");
        }else{
            sendReply(source, "ERROR: Pin");
            sendReply(source, pin);
            sendReply(source, " is already used by");
        }
        sendReply(source,tmp);
        sendReply(source,"\n\r");
    }
////// measure_params <avg> <filter> <timeout_ms>
    static void cmdMeasure_params(SourceId source, std::string_view args){
            if (args.empty()) {
            sendReply(source, "ERROR: Usage: <avg> <filter> <timeout>\r\n");
            return;
        }
        //Обязательный параметр: avg
        uint8_t avg = 0;
        auto [ptr1, ec1] = std::from_chars(args.data(), args.data() + args.size(), avg);
        if (ec1 != std::errc{}) {
            sendReply(source, "ERROR: Invalid avg format\r\n");
            return;
        }
        if (avg < 1 || avg > 100) {
            sendReply(source, "ERROR: Out of range. avg: 1-100\r\n");
            return;
        }
        // Создаем контейнеры для опциональных параметров
        std::optional<std::string_view> filter;
        std::optional<uint32_t> timeout;

        std::string_view remaining(ptr1, (args.data() + args.size()) - ptr1);
        // Пропускаем пробелы перед вторым аргументом
        size_t non_space = remaining.find_first_not_of(" \t");
        // Если дальше что-то есть, пытаемся парсить filter
        if (non_space != std::string_view::npos) {
            remaining.remove_prefix(non_space);
            // Ищем пробел, отделяющий filter от timeout
            size_t str_space = remaining.find_first_of(" \t");
            if (str_space == std::string_view::npos) {
                filter = remaining; 
                remaining = {}; // Больше парсить нечего
            } else {
                // Если пробел есть, забираем только слово до пробела
                filter = remaining.substr(0, str_space);
                remaining.remove_prefix(str_space);
            }
            if((filter!="none")||(filter!="mean")|(filter!="median")|(filter!="min")|(filter!="max")){
                sendReply(source, "ERROR: filter must be none, mean, median, min or max\r\n");
                return;
            }
            // Если строка еще не кончилась, проверяем пробелы перед третьим аргументом
            non_space = remaining.find_first_not_of(" \t");
            if (non_space != std::string_view::npos) {
                remaining.remove_prefix(non_space);
                // Пытаемся распарсить timeout
                uint32_t parsed_timeout = 0;
                auto [ptr2, ec2] = std::from_chars(remaining.data(), remaining.data() + remaining.size(), parsed_timeout);
                if (ec2 != std::errc{}) {
                    sendReply(source, "ERROR: Invalid timeout format\r\n");
                    return;
                }
                timeout = parsed_timeout; // Записываем, если парсинг успешен
                if((timeout < 1)||timeout > 10000){
                    sendReply(source, "ERROR: Out of range. timeout: 1-10000\r\n");
                    return;
                }
            }
        }
// ==========================================================
        McuResourceManager::setMeasureAVG(avg);
        // Отправляем отчет
        std::array<char, 25> buff{};
        if (filter.has_value()) { 
            if(filter.value() == "none"){
                current_filter = FilterMethod::NONE;
            }else if(filter.value() == "mean"){
                current_filter = FilterMethod::MEAN;
            }else if(filter.value() == "median"){
                current_filter = FilterMethod::MEDIAN;
            }else if(filter.value() == "min"){
                current_filter = FilterMethod::MIN;
            }else if(filter.value() == "max"){
                current_filter = FilterMethod::MAX;
            }else 
                current_filter = FilterMethod::NONE;
        }
        if (timeout.has_value()) {
            if(timeout.value() > 10000) timeout.value() = 10000;
            McuResourceManager::setMeasureTimeout(timeout.value());            
        }
        
        sendReply(source, "MEASURE PARAMS: avg=");
        sendReply(source, float_to_sv(buff.data(), buff.data() + buff.size(), McuResourceManager::getMeasureParams().avg_samples ,0));
        sendReply(source, ", filter=");
        switch (current_filter)
        {
        case FilterMethod::NONE :
            sendReply(source, "none");
            break;
        case FilterMethod::MEAN :
            sendReply(source, "mean");
            break;
        case FilterMethod::MEDIAN :
            sendReply(source, "median");
            break;
        case FilterMethod::MIN :
            sendReply(source, "min");
            break;
        case FilterMethod::MAX :
            sendReply(source, "max");
            break;
        }
        sendReply(source, ", timeout=");
        sendReply(source, float_to_sv(buff.data(), buff.data() + buff.size(), McuResourceManager::getMeasureParams().timeout_ms ,0));
        sendReply(source, "ms\r\n");
    }
////// freq
    static void cmdFreq(FreeRTOS::TaskBase *task, SourceId source, std::string_view args){
        ulTaskNotifyTake(pdTRUE, 0);
        int8_t res = SoftwareSystemCore::executeMeasurement(task);
        if(res == -1){
            sendReply(source, "ERROR: No measurement pin configured. Use config_measure first.\r\n");
            return;
        }else if(res == -2){
            sendReply(source, "ERROR: UNKNOW CAPTURE METHOD\n\r");
            return;
        }
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(11000));
        ActiveMeasureState status = SoftwareSystemCore::getMeasuremnetStatus().value();
        if(status.success){
            std::array<char, 20> buff{};
            SoftwareSystemCore::getRawMeasurment(filter_buff, status.captured_samples);
            if(current_filter != FilterMethod::NONE)
                sendReply(source, "FREQ ");
            if(status.captured_samples > 1){
                if(current_filter != FilterMethod::NONE){
                    //filter
                    uint32_t f_result = 0;
                    switch (current_filter) {
                        case FilterMethod::NONE: break;
                        case FilterMethod::MEAN: f_result = calculateMean(filter_buff,status.captured_samples); break;
                        case FilterMethod::MEDIAN: 
                            f_result = calculateMedian(filter_buff, status.captured_samples); 
                            SoftwareSystemCore::getRawMeasurment(filter_buff, status.captured_samples);
                            break;
                        case FilterMethod::MIN: f_result = calculateMin(filter_buff, status.captured_samples); break;
                        case FilterMethod::MAX: f_result = calculateMin(filter_buff, status.captured_samples); break;
                    }
                    sendReply(source, float_to_sv(buff.data(), buff.data() + buff.size(), static_cast<uint32_t>(f_result),0));  
                    sendReply(source, " Hz");
                }
                //params      
                sendReply(source, " (avg=");
                sendReply(source, float_to_sv(buff.data(), buff.data() + buff.size(), status.captured_samples,0));
                sendReply(source, ", filter=");      
                switch (current_filter) {
                    case FilterMethod::NONE:   sendReply(source, "none"); break;
                    case FilterMethod::MEAN:   sendReply(source, "mean"); break;
                    case FilterMethod::MEDIAN: sendReply(source, "median"); break;
                    case FilterMethod::MIN:    sendReply(source, "min"); break;
                    case FilterMethod::MAX:    sendReply(source, "max"); break;
                }
                //raw data
                sendReply(source, ", raw: ");
                for(uint8_t i = 0; i < status.captured_samples; ++i){
                    sendReply(source, float_to_sv(buff.data(), buff.data() + buff.size(), filter_buff[i],0));
                    if(i != (status.captured_samples-1)) sendReply(source, ",");
                }
                sendReply(source, ")");
            }else{
                sendReply(source, float_to_sv(buff.data(), buff.data() + buff.size(), filter_buff[0],0));
                sendReply(source, " Hz");
            }            
        }else{
            if(status.error_msg == ""){
                sendReply(source, "ERROR: Unknown hardware error\n\r");
            }else
                sendReply(source, status.error_msg);
        }
        sendReply(source, "\n\r"); 
    }
///////////////////////////////////////////////////////////////////////////////////////////
    static void cmdHelp(SourceId source) {
        sendReply(source, "Available commands:\r\n");
        sendReply(source, "  help - Show this help message\r\n");
        sendReply(source, "  echo <text> - Return ECHO <text>\r\n");
        sendReply(source, "  pinout- A list of pins with their status and hardware capabilities\r\n");
        sendReply(source, "  config_gen <pin> <freq> <duty> - Set up a pin for continuous signal generation\r\n");
        sendReply(source, "  gen <start/stop> - Start/stop generation\r\n");  
        sendReply(source, "  config_measure <pin> - Set up a pin for frequency measurement\r\n");
        sendReply(source, "  measure_params <avg> <filter> <timeout_ms> - Set the measurement parameters\r\n");
        sendReply(source, "     filter must be none, mean, median, min or max\r\n");        
        sendReply(source, "  freq - Show measuse\r\n");
    }

public:
    static void parseAndExecute(FreeRTOS::TaskBase *task, SourceId source, std::string_view line) {
        size_t start = line.find_first_not_of(" \t\r\n");
        if (start == std::string_view::npos) return;
        line.remove_prefix(start);

        size_t space_pos = line.find(' ');
        std::string_view command = (space_pos == std::string_view::npos) ? line : line.substr(0, space_pos);
        std::string_view arguments = (space_pos == std::string_view::npos) ? std::string_view{} : line.substr(space_pos + 1);

        size_t arg_start = arguments.find_first_not_of(" \t");
        if (arg_start != std::string_view::npos) {
            arguments.remove_prefix(arg_start);
        }
   
        if (command == "help") {
            cmdHelp(source);
        } else if (command == "echo") {
            cmdEcho(source, arguments);
        } else if (command == "pinout") {
            cmdPinout(source, arguments);
        } else if (command == "config_gen") {
            cmdConfig_gen(source, arguments);
        } else if (command == "gen") {
            cmdGen(source, arguments);
        } else if (command == "config_measure") {
            cmdConfig_measure(source, arguments);
        } else if (command == "measure_params") {
            cmdMeasure_params(source, arguments);
        } else if (command == "freq") {
            cmdFreq(task, source, arguments);
        } else {
            sendReply(source, "ERROR: Unknown command. Type 'help'\r\n");
        }
    }
};

template <typename QueueElementType>
class CliChannelTask : public FreeRTOS::StaticTask<512> {
private:
    static constexpr size_t STR_LEN = 64;
    
    FreeRTOS::QueueBase<QueueElementType>& sourceQueue; 
    SourceId id;                            
    
    char lineBuffer[STR_LEN];
    size_t bufferIdx = 0;
    
    // CliParser parser; 

    void sendEcho(const char* data, size_t size) {
        if (id == SourceId::UART) {
                CmsisUart1::sendBuffer(data, size);
        } else if (id == SourceId::VCOM) {
            if (CdcDevice::isConnected()) {
                CdcDevice::sendBuffer(data, size);
            }
        }
    }

    FreeRTOS::StaticMutex mutex;

public:
    CliChannelTask(const UBaseType_t priority, const char* name, 
                   FreeRTOS::QueueBase<QueueElementType>& queue, SourceId sourceId)
        : FreeRTOS::StaticTask<512>(priority, name),
          sourceQueue(queue),
          id(sourceId) {}

    void taskFunction() final {
        for (;;) {
            auto optChar = sourceQueue.receive(portMAX_DELAY);
            
            if (optChar.has_value()) {
                char c = static_cast<char>(*optChar);

                // Обработка символа ввода (Enter)
                if (c == '\r' || c == '\n') {
                    sendEcho("\r\n", 2);

                    if (bufferIdx > 0) {
                        lineBuffer[bufferIdx] = '\0'; 
                        
                        std::string_view completeLine(lineBuffer, bufferIdx);

                        if (mutex.isValid()) {
                            if (mutex.lock()) {
                                CliParser::parseAndExecute(this, id, completeLine);
                                mutex.unlock();
                                bufferIdx = 0;
                            } 
                        }                         
                    }
                } 
                //Обработка стирания символа (Backspace)
                else if (c == '\b' || c == 127) {
                    if (bufferIdx > 0) {
                        bufferIdx--;
                        sendEcho("\b \b", 3);
                    }
                }
                //Накопление обычных текстовых символов
                else if (bufferIdx < (STR_LEN - 1)) {
                    if (c >= ' ' && c <= '~') {
                        lineBuffer[bufferIdx++] = c;
                        sendEcho(&c, 1);
                    }
                } 
                else {
                    // Защита от переполнения буфера текстовой строки
                    bufferIdx = 0;
                    sendEcho("\r\nERROR: Buffer Overflow\r\n", 26);
                }
            }
        }
    }
};
