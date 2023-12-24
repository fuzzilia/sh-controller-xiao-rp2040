#include "Input.h"
#include "Common.h"
#include "hardware/i2c.h"
#include "pico/binary_info.h"
#include "pico/stdlib.h"
#include <array>

static const std::array<uint8_t, 3> DirectButtonPins = {0, 1, 2};
static const int CONFIG_BUTTON_INDEX = 0;
static const uint8_t PAD_BORD_ADDRESS = 0x19;
static const int PAD_PACKET_SIZE = 12;
static const int PAD_BUTTON_COUNT = 7;
static const uint16_t STICK_CENTER_VALUE = 0x0200;
static const uint16_t STICK_MAX_VALUE = 0x0388;
static const uint16_t STICK_MIN_VALUE = 0x0088;

////// stored pad state
static uint8_t padButtonState = 0;
static int timeoutSuspendCounter = 0;
static uint16_t stickX = STICK_CENTER_VALUE;
static uint16_t stickY = STICK_CENTER_VALUE;

static float AnalogValueToFloat(uint16_t uintValue) {
    if (uintValue >= STICK_MAX_VALUE) {
        return 1.0f;
    }
    if (uintValue <= STICK_MIN_VALUE) {
        return -1.0f;
    }
    int32_t intValue = uintValue - STICK_CENTER_VALUE;
    return ((float)intValue / ((float)(STICK_MAX_VALUE - STICK_MIN_VALUE) / 2));
}

float StickValue(int, TwoDimension dimension) {
    switch (dimension) {
    case TwoDimension::X:
        return AnalogValueToFloat(stickX);
    case TwoDimension::Y:
        return AnalogValueToFloat(stickY);
    default:
        return 0.0f;
    }
}

bool ButtonIsOn(int index) {
    if (index < DirectButtonPins.size()) {
        return !gpio_get(DirectButtonPins[index]);
    } else {
        int padButtonIndex = index - DirectButtonPins.size();
        return (padButtonState & (0x01 << padButtonIndex)) != 0;
    }
}

void InitializeInput() {
    for (const auto pin : DirectButtonPins) {
        gpio_init(pin);
        gpio_set_dir(pin, GPIO_IN);
        gpio_pull_up(pin);
    }

    i2c_init(i2c_default, 400 * 1000);
    gpio_set_function(PICO_DEFAULT_I2C_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(PICO_DEFAULT_I2C_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(PICO_DEFAULT_I2C_SDA_PIN);
    gpio_pull_up(PICO_DEFAULT_I2C_SCL_PIN);
    // Make the I2C pins available to picotool
    bi_decl(bi_2pins_with_func(PICO_DEFAULT_I2C_SDA_PIN,
                               PICO_DEFAULT_I2C_SCL_PIN, GPIO_FUNC_I2C));
}

void ClearInputState() {
    padButtonState = 0;
    stickX = STICK_CENTER_VALUE;
    stickY = STICK_CENTER_VALUE;
}

void RefreshInput() {
    // DEBUG_PRINT("Refresh");
    // DEBUG_PRINT("Next");
    uint8_t buffer[PAD_PACKET_SIZE];
    if (timeoutSuspendCounter > 0) {
        // 一度タイムアウトした後はしばらくお休み
        timeoutSuspendCounter--;
        sleep_ms(10);
    }
    int result = i2c_read_timeout_us(i2c_default, PAD_BORD_ADDRESS, buffer,
                                     PAD_PACKET_SIZE, false, 30000);
    // DEBUG_PRINT("End?");
    if (result == PICO_ERROR_TIMEOUT) {
        DEBUG_PRINT("I2C Timeout");
        ClearInputState();
        timeoutSuspendCounter = 10;
        return;
    } else if (result == PICO_ERROR_GENERIC) {
        DEBUG_PRINT("I2C GenericError");
        ClearInputState();
        return;
    } else if (result != PAD_PACKET_SIZE) {
        DEBUG_PRINT("I2C UnexpectedPacketSize");
        ClearInputState();
        return;
    }

    uint8_t buttonState = 0;
    for (int i = 0; i < PAD_BUTTON_COUNT; i++) {
        buttonState |= buffer[i + 1] << i;
    }
    padButtonState = buttonState;
    stickX = (buffer[8] << 8) | buffer[9];
    stickY = (buffer[10] << 8) | buffer[11];

    // DEBUG_PRINT("End");
}

bool ConfigButtonIsOn() {
    return ButtonIsOn(DirectButtonPins[0]) | ButtonIsOn(DirectButtonPins[1]);
}