# Tài liệu tham chiếu (bản sao chỉ đọc)

Bản sao **nguyên trạng** từ thư mục gốc workspace `D:\DoAn_IoT` ngày 2026-12-01 (`cp -p`). Bản gốc vẫn nằm ở vị trí cũ. Không chỉnh sửa các file này; SHA256 đã đối chiếu trùng bản gốc.

| # | Tài liệu yêu cầu | File | SHA256 | Đọc được | Nội dung |
|---|---|---|---|---|---|
| 1 | iot.pptx | `iot.pptx` | 599db763…ad99d | Có (24 slide; slide 11, 17–22 là ảnh — đã render PNG) | Mục tiêu, kiến trúc, linh kiện, lưu đồ, Cloud, mockup App, dự phòng |
| 2 | Tài liệu thiết kế | `SnapDoor_IoT_Thiet_Ke_Phan_Mem.docx` | dd63d125…f6898 | Có (14 mục, 2 ảnh) | Thiết kế phần mềm chi tiết |
| 3 | Test case | `TestCase_SnapDoor_IoT.xlsx` | 8c41e154…21b96 | Có (1 sheet, 49 TC, 7 cột) | Kịch bản nghiệm thu |
| 4 | Prompt pack | (chỉ lưu cục bộ, không đưa lên git) | 52f9192e…0b10 | Có | Prompt mốc 00–11 |
| 5 | Sơ đồ kiến trúc | `Pics/1.jpg` | 2cff235d…21cb | Có | Sơ đồ hệ thống: nguồn/UPS, thiết bị cửa, Cloud & App (có vẽ dây) |
| 6 | Sơ đồ đấu nối | `Pics/2.jpg` (+ `Pics/1.jpg`) | c5a6d8d0…4b9f | Có | Sơ đồ khối có nhãn đấu nối GPIO/nguồn |
| 7 | Bảng pinout | `Pics/3.jpg` | d0b954f7…17cc | Có | Bảng đấu nối chân chi tiết |
| 8 | Ảnh phân công nhiệm vụ | — | — | **KHÔNG TÌM THẤY** | — |

Bản trích văn bản (sinh lại bằng `python -I scripts/extract_reference.py`):
- `extracted/design_docx.txt`, `extracted/slides_pptx.txt`, `extracted/testcases_xlsx.txt`
- `extracted/slide_png/slideNN.png` — slide 11, 17–22 render bằng PowerPoint (xem nội dung dạng ảnh)
