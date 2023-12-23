#include "Hid.h"

#include <algorithm>
#include <iomanip>
#include <list>
#include <sstream>
#include <stdlib.h>
#include <string.h>

#include "bsp/board.h"
#include "pico/binary_info.h"
#include "pico/stdlib.h"
#include "tusb.h"

#include "usb_descriptors.h"
#include <hardware/flash.h>

enum class ResponsePacketType {
    Echo,
    DebugMessage,
    SaveSettingsReply,
};

enum class RequestPacketType {
    Echo,
    DumpFlash,
    SaveSettings,
};

#define DEBUG_MESSAGE_CHUNK_SIZE 16

static void SendDebugMessage();
static std::string DumpFlash();

static std::list<std::string> debugPrintMessages;
static int debugPrintMessageSendingIndex = 0;
static int16_t dumpBufferBlock = -1;

void DebugPrint(const std::string &message) {
    debugPrintMessages.push_back(message);
    SendDebugMessage();
}

static void SendDebugMessage() {
    if (debugPrintMessages.empty()) {
        return;
    }
    uint8_t buffer[CUSTOM_REPORT_SIZE];
    memset(buffer, 0, sizeof(buffer));
    auto &message = debugPrintMessages.front();
    int messageStartIndex =
        debugPrintMessageSendingIndex * DEBUG_MESSAGE_CHUNK_SIZE;
    int remainSize = message.length() - messageStartIndex;
    bool isLast = remainSize <= DEBUG_MESSAGE_CHUNK_SIZE;
    buffer[0] = static_cast<uint8_t>(ResponsePacketType::DebugMessage);
    buffer[1] = isLast ? 0 : 1;
    memcpy(buffer + (sizeof(buffer) - DEBUG_MESSAGE_CHUNK_SIZE),
           message.c_str() + messageStartIndex,
           std::min(DEBUG_MESSAGE_CHUNK_SIZE, remainSize));
    if (isLast) {
        debugPrintMessages.pop_front();
        debugPrintMessageSendingIndex = 0;
    } else {
        debugPrintMessageSendingIndex++;
    }
    tud_hid_report(CUSTOM_REPORT_ID, buffer, sizeof(buffer));
}

std::string DumpFlash(uint16_t block) {
    std::ostringstream stream;

    stream << "Flash Dump block=" << (int)block << std::endl;

    const uint8_t *flashData =
        (const uint8_t *)(XIP_BASE + ((uint32_t)block * 0x1000));

    for (int i = 0; i < 0x100; i++) {
        for (int j = 0; j < 0x10; j++) {
            stream << std::hex << std::setw(2) << (int)flashData[i * 0x10 + j]
                   << " ";
        }
        stream << std::endl;
    }

    return stream.str();
}

void CustomHidTask() {}

extern "C" {
void tud_hid_report_complete_cb(uint8_t instance, uint8_t const *report,
                                uint16_t len) {
    (void)instance;
    (void)len;

    uint8_t reportId = report[0];
    uint8_t packetType = report[1];
    if (reportId == CUSTOM_REPORT_ID && len == CUSTOM_REPORT_SIZE + 1) {
        switch (packetType) {
        case static_cast<uint8_t>(ResponsePacketType::DebugMessage):
            // DebugMessageはパケットを分けて送信するため、未送信分があれば送信する。
            SendDebugMessage();
            break;

        default:
            break;
        }
    }
}

// ホストから送信されたデータをこちらで受け取った際に実行されるコールバック
void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id,
                           hid_report_type_t report_type, uint8_t const *buffer,
                           uint16_t bufsize) {
    (void)instance;

    // ここで扱うレポートは固定サイズのみ +1はreportIdの分
    if (bufsize != CUSTOM_REPORT_SIZE + 1) {
        return;
    }

    // 何故か引数のreport_idは0になる。
    // そうでない場合は想定していないデータなので念のためreturn
    if (report_id != 0) {
        return;
    }

    // パケットの一番最初のバイトが実際のreport id
    uint8_t dataReportId = buffer[0];

    {
        std::ostringstream stream;
        stream << "Report id = " << dataReportId << std::endl;
        stream << (int)buffer[1] << " " << (int)buffer[2] << " "
               << (int)buffer[3] << std::endl;
        DebugPrint(stream.str());
    }

    if (dataReportId == CUSTOM_REPORT_ID) {

        switch (static_cast<RequestPacketType>(buffer[1])) {
        case RequestPacketType::Echo:
            tud_hid_report(CUSTOM_REPORT_ID, buffer + 1, bufsize - 1);
            break;
        case RequestPacketType::DumpFlash: {
            uint16_t block = (buffer[3] << 8) | buffer[2];
            if (block > 0x01FF) {
                std::ostringstream stream;
                stream << "Invalid block number. " << block << std::endl;
                DebugPrint(stream.str());
            } else {
                DebugPrint(DumpFlash(block));
                // dumpBufferBlock = static_cast<int16_t>(block);
            }
            break;
        }

        case RequestPacketType::SaveSettings:
            // TODO
            break;

        default:
            break;
        }
    }
}

uint16_t tud_hid_get_report_cb(uint8_t itf, uint8_t report_id,
                               hid_report_type_t report_type, uint8_t *buffer,
                               uint16_t reqlen) {
    (void)itf;
    (void)report_id;
    (void)report_type;
    (void)buffer;
    (void)reqlen;

    return 0;
}

//--------------------------------------------------------------------+
// Device callbacks
//--------------------------------------------------------------------+

void tud_mount_cb(void) {}

void tud_umount_cb(void) {}

void tud_suspend_cb(bool remote_wakeup_en) { (void)remote_wakeup_en; }

void tud_resume_cb(void) {}
}