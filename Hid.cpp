#include "Hid.h"

#include <algorithm>
#include <iomanip>
#include <list>
#include <sstream>
#include <stdlib.h>
#include <string.h>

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
    ShowSettings,
};

enum class SettingPacketType {
    Data,
    Header,
};

enum class SettingReplyType {
    None,
    InvalidState,
    PacketReceived,
    Complete,
    InvalidPacketData,
    InvalidPacketOrder,
    InvalidSetting,
    Unknown,
};

#define DEBUG_MESSAGE_CHUNK_SIZE 16
#define SETTING_DATA_CHUNK_SIZE 16

uint8_t receivingSettingBuffer[512];
int receivedSettingChunkCount = 0;
int receivingSettingSize = 0;

static void SendDebugMessage();
static std::string DumpFlash();
static void ReplyForSaveSetting(SettingReplyType type, uint8_t errorCode);

static std::list<std::string> debugPrintMessages;
static int16_t dumpBufferBlock = -1;

static SetSettingCallback setSettingCallback = nullptr;
static ShowCurrentSettingCallback showCurrentSettingCallback = nullptr;

bool SendKey(KeyboardValue key) {
    if (tud_suspended()) {
        tud_remote_wakeup();
        return false;
    }

    if (!tud_hid_ready()) {
        return false;
    }

    uint8_t keycode[6] = {0};
    keycode[0] = key.keyCode();
    tud_hid_keyboard_report(REPORT_ID_KEYBOARD, key.modifier(), keycode);
    return true;
}

void DebugPrint(const std::string &message) {
    if (debugPrintMessages.size() > 10) {
        debugPrintMessages.pop_front();
    }
    debugPrintMessages.push_back(message);
    SendDebugMessage();
}

static void SendDebugMessage() {
    static int sendingIndex = 0;
    static std::string sendingMessage;
    if (debugPrintMessages.empty() && sendingIndex == 0) {
        return;
    }
    if (!tud_hid_ready()) {
        return;
    }

    uint8_t buffer[CUSTOM_REPORT_SIZE] = {0};

    if (sendingIndex == 0) {
        sendingMessage = debugPrintMessages.front();
        debugPrintMessages.pop_front();
    }

    int messageStartIndex = sendingIndex * DEBUG_MESSAGE_CHUNK_SIZE;
    int remainSize = sendingMessage.length() - messageStartIndex;
    bool isLast = remainSize <= DEBUG_MESSAGE_CHUNK_SIZE;
    buffer[0] = static_cast<uint8_t>(ResponsePacketType::DebugMessage);
    buffer[1] = isLast ? 0 : 1;
    memcpy(buffer + (sizeof(buffer) - DEBUG_MESSAGE_CHUNK_SIZE),
           sendingMessage.c_str() + messageStartIndex,
           std::min(DEBUG_MESSAGE_CHUNK_SIZE, remainSize));
    if (isLast) {
        sendingIndex = 0;
    } else {
        sendingIndex++;
    }
    tud_hid_report(CUSTOM_REPORT_ID, buffer, sizeof(buffer));
}

static void ReplyForSaveSetting(SettingReplyType type, uint8_t errorCode = 0) {
    uint8_t buffer[CUSTOM_REPORT_SIZE] = {0};
    buffer[0] = static_cast<uint8_t>(ResponsePacketType::SaveSettingsReply);
    buffer[1] = static_cast<uint8_t>(type);
    buffer[2] = errorCode;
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

SettingReplyType
SettingSaveResultTypeToReplyType(SettingSaveResultType result) {
    switch (result) {
    case SettingSaveResultType::Succeeded:
        return SettingReplyType::Complete;

    case SettingSaveResultType::InvalidSetting:
        return SettingReplyType::InvalidSetting;

    case SettingSaveResultType::UnknownError:
    default:
        return SettingReplyType::Unknown;
    }
}

void CustomHidTask() {}

void RegisterSetSettingCallback(SetSettingCallback callback) {
    setSettingCallback = callback;
}

void RegisterShowCurrentSettingCallback(ShowCurrentSettingCallback callback) {
    showCurrentSettingCallback = callback;
}

///////////////////////////////////////////////////////////////////////////////
// 以下、pico-sdkで決められた名前で定義しなければならない関数郡
///////////////////////////////////////////////////////////////////////////////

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
            switch (static_cast<SettingPacketType>(buffer[2])) {
            case SettingPacketType::Header:
                if (receivedSettingChunkCount == 0 &&
                    receivingSettingSize == 0) {
                    uint16_t size = (buffer[4] << 8) | buffer[3];
                    if (size > sizeof(receivingSettingBuffer) || size == 0) {
                        ReplyForSaveSetting(
                            SettingReplyType::InvalidPacketData);
                    } else {
                        ReplyForSaveSetting(SettingReplyType::PacketReceived);
                        receivingSettingSize = size;
                    }
                } else {
                    ReplyForSaveSetting(SettingReplyType::InvalidState);
                    receivedSettingChunkCount = 0;
                    receivingSettingSize = 0;
                }
                break;

            case SettingPacketType::Data: {
                if (receivingSettingSize == 0) {
                    ReplyForSaveSetting(SettingReplyType::InvalidState);
                    break;
                }
                uint8_t packetNumber = buffer[3];
                if (receivedSettingChunkCount != packetNumber) {
                    ReplyForSaveSetting(SettingReplyType::InvalidPacketOrder);
                    receivedSettingChunkCount = 0;
                    receivingSettingSize = 0;
                    break;
                }
                memcpy(receivingSettingBuffer +
                           (SETTING_DATA_CHUNK_SIZE * packetNumber),
                       buffer + 5, SETTING_DATA_CHUNK_SIZE);
                receivedSettingChunkCount++;
                if (receivedSettingChunkCount * SETTING_DATA_CHUNK_SIZE >=
                    receivingSettingSize) {
                    auto result = setSettingCallback(receivingSettingBuffer,
                                                     receivingSettingSize);
                    ReplyForSaveSetting(
                        SettingSaveResultTypeToReplyType(result.type),
                        result.errorCode);
                    receivingSettingSize = 0;
                    receivedSettingChunkCount = 0;
                }
                break;
            }
            }
            break;

        case RequestPacketType::ShowSettings:
            if (showCurrentSettingCallback != nullptr) {
                showCurrentSettingCallback();
            }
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