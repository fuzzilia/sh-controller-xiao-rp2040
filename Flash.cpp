#include "Flash.h"
#include "SHConfig.h"

#include "bsp/board.h"
#include <hardware/flash.h>
#include <memory.h>
#include <pico/stdlib.h>

#define SETTING_AREA_OFFSET 0x1F0000

const uint8_t *settingArea = (const uint8_t *)(XIP_BASE + SETTING_AREA_OFFSET);

// 設定保存状態がこのアプリが意図して保存したものかどうかを判定するためのデータパターン
uint8_t fixedPattern[16] = {0x94, 0x2c, 0x21, 0x63, 0x76, 0x68, 0x47, 0x5d,
                            0xb7, 0xc6, 0x44, 0x3d, 0x64, 0xde, 0x55, 0x5b};

static std::vector<KeypadId> validKeypadIds = {
    KeypadId::ShControllerNrf52XiaoR,
    KeypadId::ShControllerNrf52XiaoL,
};

std::unique_ptr<SHConfig> LoadConfig() {
    return SHConfig::defaultConfig(KeypadId::ShControllerNrf52XiaoL);
    // if (memcmp(settingArea, fixedPattern, sizeof(fixedPattern))) {
    //     return std::unique_ptr<SHConfig>(
    //         new SHConfig(settingArea + sizeof(fixedPattern),
    //         validKeypadIds));
    // } else {
    //     return SHConfig::defaultConfig(KeypadId::ShControllerNrf52XiaoL);
    // }
}

SettingSaveResult SaveConfig(uint8_t *data, uint16_t size) {
    {
        SHConfig config(data, validKeypadIds);
        if (!config.isValid()) {
            return SettingSaveResult{
                .type = SettingSaveResultType::InvalidSetting,
                .errorCode = static_cast<uint8_t>(config.error()),
            };
        }
    }

    uint8_t *buffer = (uint8_t *)malloc(FLASH_PAGE_SIZE);
    if (!buffer) {
        return SettingSaveResult{
            .type = SettingSaveResultType::UnknownError,
            .errorCode = 0,
        };
    }

    memset(buffer, 0, sizeof(buffer));
    memcpy(buffer, fixedPattern, sizeof(fixedPattern));
    memcpy(buffer + sizeof(fixedPattern), data, size);

    uint32_t ints = save_and_disable_interrupts();
    flash_range_erase(SETTING_AREA_OFFSET, FLASH_SECTOR_SIZE);
    flash_range_program(SETTING_AREA_OFFSET, buffer, FLASH_PAGE_SIZE);
    restore_interrupts(ints);

    return SettingSaveResult{
        .type = SettingSaveResultType::Succeeded,
        .errorCode = 0,
    };
}