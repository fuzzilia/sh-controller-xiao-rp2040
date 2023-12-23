#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bsp/board.h"
#include "pico/binary_info.h"
#include "pico/stdlib.h"
#include "tusb.h"

#include <hardware/flash.h>
#include <iomanip>
#include <sstream>

#include "Hid.h"
#include "usb_descriptors.h"

const uint BLUE_LED_PIN = 25;
const uint GREEN_LED_PIN = 16;
const uint RED_LED_PIN = 17;
#define LED_ON 0
#define LED_OFF 1

void main_task();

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

    // gpio_put(GREEN_LED_PIN, LED_ON);
    // sleep_ms(250);
    // gpio_put(GREEN_LED_PIN, LED_OFF);

    // puts("Start!\n");

    while (1) {
        // gpio_put(RED_LED_PIN, LED_ON);
        // sleep_ms(250);
        // gpio_put(RED_LED_PIN, LED_OFF);
        // puts("Hello World\n");
        // sleep_ms(250);
        tud_task();
        main_task();
        CustomHidTask();
    }
}

void main_task() {
    const uint32_t interval_ms = 10;
    static uint32_t start_ms = 0;
    if (board_millis() - start_ms < interval_ms) {
        return;
    }

    static bool last_is_pushed = false;
    bool const is_pushed = board_button_read();
    // gpio_put(GREEN_LED_PIN, is_pushed ? LED_ON : LED_OFF);
    if (last_is_pushed == is_pushed) {
        return;
    }
    last_is_pushed = is_pushed;

    if (tud_suspended()) {
        tud_remote_wakeup();
        return;
    }

    if (!tud_hid_ready()) {
        return;
    }

    uint8_t keycode[6] = {0};
    // gpio_put(RED_LED_PIN, is_pushed ? LED_ON : LED_OFF);
    if (is_pushed) {
        keycode[0] = HID_KEY_A;
    }
    gpio_put(GREEN_LED_PIN, is_pushed ? LED_ON : LED_OFF);
    // tud_hid_keyboard_report(REPORT_ID_KEYBOARD, 0, keycode);

    if (is_pushed) {
        DebugPrint("Hello world.");
    } else {
        // DebugPrint(DumpFlash(0x01F0));
    }
}
