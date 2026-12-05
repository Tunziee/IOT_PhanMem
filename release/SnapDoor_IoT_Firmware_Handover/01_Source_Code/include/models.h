#pragma once
// =============================================================================
// SnapDoor IoT — models.h
//
// Kiểu dữ liệu dùng chung (docx 10.1–10.2). Biên dịch được ở native.
// Struct sự kiện/cấu hình đầy đủ (event_id bền vững, timestamp nullable, quyền
// sở hữu buffer) hoàn thiện ở mốc 02–04 và thống nhất với docs/API_CONTRACT.md.
// =============================================================================

#include <stdint.h>

namespace snapdoor {

enum class DoorState : uint8_t { Unknown, Closed, Open };

// Chế độ bảo vệ đã ÁP DỤNG trên thiết bị (applied), không phải desired từ App.
enum class ArmMode : uint8_t { Disarmed, Armed };

enum class EventType : uint8_t {
    DoorOpen,     // "DOOR_OPEN"  — cạnh CLOSED→OPEN ổn định
    BootOpen,     // "BOOT_OPEN"  — cửa đang mở lúc khởi động; chính sách OPEN (O-001)
    TestCapture,  // lệnh TEST_CAPTURE — không phải cảnh báo xâm nhập
};

enum class ImageStatus : uint8_t { Ok, Error, None };

enum class StorageProvider : uint8_t { None, Firebase, Supabase, SdCard };

enum class SyncStatus : uint8_t { New, Synced, Pending, Failed, Processing, Partial, Unverified };

// Ảnh chụp cấu hình tại thời điểm sự kiện (snapshot), tránh race khi config đổi.
struct ConfigSnapshot {
    ArmMode  mode;
    bool     buzzer_enabled;
    uint32_t buzzer_duration_sec;
    bool     notification_enabled;
    uint32_t config_version;
};

}  // namespace snapdoor
