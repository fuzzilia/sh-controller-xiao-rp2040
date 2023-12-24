
#ifndef SH_CONTROLLER_HID_H_
#define SH_CONTROLLER_HID_H_

#include "Common.h"
#include <functional>
#include <stdlib.h>
#include <string>

#include "SHConfig.h"

enum class SettingSaveResultType {
    Succeeded,
    InvalidSetting,
    UnknownError,
};

struct SettingSaveResult {
    SettingSaveResultType type;
    uint8_t errorCode;
};

// 設定が書き込まれたときに呼び出されるコールバック
typedef SettingSaveResult (*SetSettingCallback)(uint8_t *buffer, uint16_t size);

typedef void (*ShowCurrentSettingCallback)();

void DebugPrint(const std::string &message);
std::string DumpFlash(uint16_t block);
void CustomHidTask();
bool SendKey(KeyboardValue key);

void RegisterSetSettingCallback(SetSettingCallback callback);
void RegisterShowCurrentSettingCallback(ShowCurrentSettingCallback callback);

#endif /* SH_CONTROLLER_HID_H_ */
