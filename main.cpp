#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bsp/board.h"
#include "pico/binary_info.h"
#include "pico/stdlib.h"
#include "tusb.h"

#include <iomanip>
#include <sstream>

#include "Flash.h"
#include "Hid.h"
#include "Input.h"
#include "SHController.h"
#include "usb_descriptors.h"
#include <queue>

const uint BLUE_LED_PIN = 25;
const uint GREEN_LED_PIN = 16;
const uint RED_LED_PIN = 17;
#define LED_ON 0
#define LED_OFF 1

static SHController *shController = nullptr;
static std::queue<KeyboardValue> sendingKeys;

void main_task();
void SendKeyTask();
SettingSaveResult OnSaveSettings(uint8_t *buffer, uint16_t size);
void OnShowSetting();

void PrintStickValueAsBar(std::ostringstream &stream, char center,
                          float value) {
    static const float maxValue = 1.2;
    static const int steps = 12;

    for (int i = 0; i < steps; i++) {
        if (value < (i + 1 - steps) * (maxValue / steps)) {
            stream << "-";
        } else {
            stream << " ";
        }
    }
    stream << center;
    for (int i = 0; i < steps; i++) {
        if (value > i * (maxValue / steps)) {
            stream << "+";
        } else {
            stream << " ";
        }
    }
}

void PrintInput() {
    std::ostringstream stream;

    stream << "Input : ";
    for (int i = 0; i < 10; i++) {
        stream << ButtonIsOn(i) ? 1 : 0;
    }

    stream << "  ";
    PrintStickValueAsBar(stream, 'X', StickValue(0, TwoDimension::X));
    stream << "  ";
    PrintStickValueAsBar(stream, 'Y', StickValue(0, TwoDimension::Y));

    DebugPrint(stream.str());
}

int main(void) {
    // bi_decl(bi_program_description("This is a test binary."));

    // stdio_init_all();
    board_init();
    tusb_init();
    gpio_init(GREEN_LED_PIN);
    gpio_set_dir(GREEN_LED_PIN, GPIO_OUT);
    gpio_init(RED_LED_PIN);
    gpio_set_dir(RED_LED_PIN, GPIO_OUT);
    gpio_init(BLUE_LED_PIN);
    gpio_set_dir(BLUE_LED_PIN, GPIO_OUT);
    gpio_put(RED_LED_PIN, LED_OFF);
    gpio_put(BLUE_LED_PIN, LED_OFF);
    gpio_put(GREEN_LED_PIN, LED_OFF);
    InitializeInput();

    RegisterSetSettingCallback(OnSaveSettings);
    RegisterShowCurrentSettingCallback(OnShowSetting);

    auto config = LoadConfig();
    shController =
        new SHController(std::move(config), ButtonIsOn, StickValue, nullptr);

    // gpio_put(GREEN_LED_PIN, LED_ON);
    // sleep_ms(250);
    // gpio_put(GREEN_LED_PIN, LED_OFF);

    uint loopCounter = 0;
    while (1) {
        tud_task();
        RefreshInput();
        CustomHidTask();
        shController->tick(sendingKeys);
        SendKeyTask();
        tud_task();
        sleep_ms(10);

        // if (loopCounter % 30 == 0) {
        //     PrintInput();
        // }
        loopCounter++;
    }
}

void SendKeyTask() {
    if (!sendingKeys.empty()) {
        if (SendKey(sendingKeys.front())) {
            sendingKeys.pop();
        }
    }
}

SettingSaveResult OnSaveSettings(uint8_t *buffer, uint16_t size) {
    auto result = SaveConfig(buffer, size);
    if (result.type == SettingSaveResultType::Succeeded) {
        delete shController;
        auto config = LoadConfig();
        DebugPrint(config->ToString());
        shController = new SHController(std::move(config), ButtonIsOn,
                                        StickValue, nullptr);
    }

    return result;
}

void OnShowSetting() {
    if (shController) {
        DebugPrint(shController->config().ToString());
    } else {
        auto config = LoadConfig();
        DebugPrint(config->ToString());
    }
}