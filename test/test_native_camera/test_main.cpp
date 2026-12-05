#include <unity.h>
#include <utility>
#include "config.h"
#include "hardware/CameraFrame.h"

using namespace snapdoor;
void setUp() {}
void tearDown() {}

static void releaseCount(void* context, void*) { ++*static_cast<int*>(context); }

void test_jpeg_markers_and_size() {
    const uint8_t valid[] = {0xFF, 0xD8, 0x01, 0x02, 0xFF, 0xD9};
    TEST_ASSERT_TRUE(isValidJpeg(valid, sizeof(valid), cfg::CAMERA_MAX_JPEG_BYTES));
    TEST_ASSERT_FALSE(isValidJpeg(nullptr, sizeof(valid), cfg::CAMERA_MAX_JPEG_BYTES));
    TEST_ASSERT_FALSE(isValidJpeg(valid, 3, cfg::CAMERA_MAX_JPEG_BYTES));
    TEST_ASSERT_FALSE(isValidJpeg(valid, sizeof(valid), 5));
    uint8_t corrupt[] = {0xFF, 0xD8, 0x01, 0x02, 0xFF, 0xD9};
    corrupt[5] = 0;
    TEST_ASSERT_FALSE(isValidJpeg(corrupt, sizeof(corrupt), cfg::CAMERA_MAX_JPEG_BYTES));
}

void test_frame_move_releases_once() {
    const uint8_t jpeg[] = {0xFF, 0xD8, 0xFF, 0xD9};
    int releases = 0;
    {
        CameraFrame first = CameraFrame::adopt(jpeg, sizeof(jpeg), (void*)1, &releases, releaseCount);
        CameraFrame second(std::move(first));
        TEST_ASSERT_FALSE(first.valid());
        TEST_ASSERT_TRUE(second.valid());
        TEST_ASSERT_EQUAL_PTR(jpeg, second.data());
        TEST_ASSERT_EQUAL_UINT32(sizeof(jpeg), second.size());
        second.reset();
        second.reset();
        TEST_ASSERT_EQUAL_INT(1, releases);
    }
    TEST_ASSERT_EQUAL_INT(1, releases);
}

void test_frame_move_assignment_releases_previous_handle() {
    int releases = 0;
    const uint8_t jpeg[] = {0xFF, 0xD8, 0xFF, 0xD9};
    {
        CameraFrame first = CameraFrame::adopt(jpeg, 4, (void*)1, &releases, releaseCount);
        CameraFrame second = CameraFrame::adopt(jpeg, 4, (void*)2, &releases, releaseCount);
        second = std::move(first);
        TEST_ASSERT_EQUAL_INT(1, releases);
        TEST_ASSERT_FALSE(first.valid());
    }
    TEST_ASSERT_EQUAL_INT(2, releases);
}

void test_null_handle_cannot_be_owned() {
    int releases = 0;
    CameraFrame frame = CameraFrame::adopt(nullptr, 0, nullptr, &releases, releaseCount);
    TEST_ASSERT_FALSE(frame.valid());
    frame.reset();
    TEST_ASSERT_EQUAL_INT(0, releases);
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_jpeg_markers_and_size);
    RUN_TEST(test_frame_move_releases_once);
    RUN_TEST(test_frame_move_assignment_releases_previous_handle);
    RUN_TEST(test_null_handle_cannot_be_owned);
    return UNITY_END();
}
