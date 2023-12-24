#ifndef SH_CONTROLLER_FLASH_H_
#define SH_CONTROLLER_FLASH_H_

#include "SHConfig.h"
// HIDへ依存をもたせる意図は無いが、SettingSaveResultを参照するためにincludeしている。
#include "Hid.h"
#include <memory>

std::unique_ptr<SHConfig> LoadConfig();
SettingSaveResult SaveConfig(uint8_t *data, uint16_t size);

#endif // SH_CONTROLLER_FLASH_H_