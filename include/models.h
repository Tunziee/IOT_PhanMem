#pragma once
// =============================================================================
// SnapDoor IoT — models.h  (KHUNG — giai đoạn PRE-00)
//
// Định nghĩa kiểu dữ liệu dùng chung, theo mô hình dữ liệu minh họa trong
// docx mục 10.1–10.2. Chỉ là khung kiểu: CHƯA có logic, CHƯA được module nào
// sử dụng. Struct sự kiện/cấu hình đầy đủ (quyền sở hữu buffer, event_id bền
// vững, timestamp nullable) sẽ được hoàn thiện ở mốc 01–04 và thống nhất với
// docs/API_CONTRACT.md.
// =============================================================================

#include <stdint.h>

enum class DoorState : uint8_t { Unknown, Closed, Open };

enum class EventType : uint8_t {
    DoorOpen,     // "DOOR_OPEN"
    BootOpen,     // "BOOT_OPEN" — chính sách CHƯA chốt (docx 6.2)
    TestCapture,  // lệnh TEST_CAPTURE — không phải cảnh báo xâm nhập
};

enum class ImageStatus : uint8_t { Ok, Error, None };

enum class StorageProvider : uint8_t { None, Firebase, Supabase, SdCard };

enum class SyncStatus : uint8_t { New, Synced, Pending, Failed };
