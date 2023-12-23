
#ifndef SH_CONTROLLER_HID_H_
#define SH_CONTROLLER_HID_H_

#include <string>

void DebugPrint(const std::string &message);
std::string DumpFlash(uint16_t block);
void CustomHidTask();

#endif /* SH_CONTROLLER_HID_H_ */
