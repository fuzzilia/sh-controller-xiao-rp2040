#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include "pico/stdlib.h"
#include "pico/binary_info.h"
#include "bsp/board.h"
#include "tusb.h"

#include "usb_descriptors.h"

const uint BLUE_LED_PIN = 25;
const uint GREEN_LED_PIN = 16;
const uint RED_LED_PIN = 17;
#define LED_ON 0
#define LED_OFF 1

//--------------------------------------------------------------------+
// Device callbacks
//--------------------------------------------------------------------+

// Invoked when device is mounted
void tud_mount_cb(void)
{
}

// Invoked when device is unmounted
void tud_umount_cb(void)
{
}

// Invoked when usb bus is suspended
// remote_wakeup_en : if host allow us  to perform remote wakeup
// Within 7ms, device must draw an average of current less than 2.5 mA from bus
void tud_suspend_cb(bool remote_wakeup_en)
{
    (void)remote_wakeup_en;
}

// Invoked when usb bus is resumed
void tud_resume_cb(void)
{
}

void main_task();

int main(void)
{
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

    while (1)
    {
        // gpio_put(RED_LED_PIN, LED_ON);
        // sleep_ms(250);
        // gpio_put(RED_LED_PIN, LED_OFF);
        // puts("Hello World\n");
        // sleep_ms(250);
        tud_task();
        main_task();

        if (tud_hid_ready())
        {
            // gpio_put(RED_LED_PIN, LED_ON);
            // static uint8_t data[] = {0x01, 0x02, 0x03, 0x05};
            // tud_hid_report(0x55, data, sizeof(data));
        }
    }
}

void main_task()
{
    const uint32_t interval_ms = 10;
    static uint32_t start_ms = 0;
    if (board_millis() - start_ms < interval_ms)
    {
        return;
    }

    static bool last_is_pushed = false;
    bool const is_pushed = board_button_read();
    // gpio_put(GREEN_LED_PIN, is_pushed ? LED_ON : LED_OFF);
    if (last_is_pushed == is_pushed)
    {
        return;
    }
    last_is_pushed = is_pushed;

    if (tud_suspended())
    {
        tud_remote_wakeup();
        return;
    }

    if (!tud_hid_ready())
    {
        return;
    }

    uint8_t keycode[6] = {0};
    // gpio_put(RED_LED_PIN, is_pushed ? LED_ON : LED_OFF);
    if (is_pushed)
    {
        keycode[0] = HID_KEY_A;
    }
    gpio_put(GREEN_LED_PIN, is_pushed ? LED_ON : LED_OFF);
    // tud_hid_keyboard_report(REPORT_ID_KEYBOARD, 0, keycode);

    static uint8_t data[] = {0x01, 0x05, 0x03, 0x05, 0x03, 0x05, 0x03, 0x05, 0x03, 0x05};
    tud_hid_report(0x33, data, 8);
}

void tud_hid_report_complete_cb(uint8_t instance, uint8_t const *report, uint16_t len)
{
    (void)instance;
    (void)len;
    (void)report;
}

void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id, hid_report_type_t report_type, uint8_t const *buffer, uint16_t bufsize)
{
    (void)instance;
    // gpio_put(BLUE_LED_PIN, LED_ON);
    if (report_id == 0x33)
    {
        gpio_put(BLUE_LED_PIN, LED_ON);
    }
    if (report_id == 0x55 || report_id == 0x01 || report_id == 0x00)
    {
        gpio_put(GREEN_LED_PIN, LED_ON);
    }

    static uint8_t data[] = {0x01, 0x05, 0x03, 0x05, 0x03, 0x05, 0x03, 0x05};
    for (int i = 1; i < sizeof(data); i++)
    {
        data[i] = buffer[i];
    }
    data[4] = report_id;
    data[5] = bufsize;
    data[6] = buffer[0];
    tud_hid_report(0x33, data, 8);

    // if (report_type == HID_REPORT_TYPE_OUTPUT)
    // {
    //     // Set keyboard LED e.g Capslock, Numlock etc...
    //     if (report_id == REPORT_ID_KEYBOARD)
    //     {
    //         // bufsize should be (at least) 1
    //         if (bufsize < 1)
    //             return;

    //         uint8_t const kbd_leds = buffer[0];

    //         if (kbd_leds & KEYBOARD_LED_CAPSLOCK)
    //         {
    //             // Capslock On: disable blink, turn led on
    //             blink_interval_ms = 0;
    //             board_led_write(true);
    //         }
    //         else
    //         {
    //             // Caplocks Off: back to normal blink
    //             board_led_write(false);
    //             blink_interval_ms = BLINK_MOUNTED;
    //         }
    //     }
    // }
}

uint16_t tud_hid_get_report_cb(uint8_t itf, uint8_t report_id, hid_report_type_t report_type, uint8_t *buffer, uint16_t reqlen)
{
    // TODO not Implemented
    (void)itf;
    (void)report_id;
    (void)report_type;
    (void)buffer;
    (void)reqlen;

    return 0;
}
