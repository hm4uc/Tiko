# Báo cáo xác minh

Ngày: **13/12/2026**, múi giờ Asia/Saigon. Bản `0.1.0` đã sửa hiển thị desktop và responsive, chưa ký số.

## Môi trường

- Windows 11 Home x64, `10.0.26300`.
- AMD Ryzen 7 5800H, 16 logical processors.
- Nhiều màn hình, có tọa độ âm; UI đã xem trực tiếp ở DPI 125% và kiểm tra cửa sổ hẹp.
- Toolchain llvm-mingw UCRT `20261202`, Clang `23.1.7`. SHA-256 archive đã đối chiếu digest GitHub: `89853ceeae5863c9e69b13576d0da910b586aff5b250a3a4c2951cd71b497158`.

## Build và test đã chạy

| Hạng mục | x64 | x86 | ARM64 |
| --- | --- | --- | --- |
| Release executable | Đạt | Đạt | Đạt, cross-compile |
| Test executable | Đạt | Đạt | Đã cross-compile |
| Core/layout/placement: 26.399 assertions | Đạt | Đạt qua WOW64 | Chưa chạy trên máy ARM64 |
| Render: 768 kịch bản | Đạt | Đạt qua WOW64 | Chưa chạy trên máy ARM64 |
| UI end-to-end: 21 mục | Đạt | Đạt qua WOW64 | Chưa chạy trên máy ARM64 |
| Bảo vệ cấu hình version không hỗ trợ khi recovery/đổi màn hình/thoát | Đạt | Đạt qua WOW64 | Chưa chạy trên máy ARM64 |
| Responsive: 5 tab × 4 kích thước, giữ bản nháp khi resize, bấm Thêm/Lưu thật | Đạt | Đạt qua WOW64 | Chưa chạy trên máy ARM64 |
| View desktop và Show Desktop: so sánh điểm ảnh thực tế của 5 widget | Đạt | Đạt qua WOW64 | Chưa chạy trên máy ARM64 |

Core kiểm tra timer pause/resume/restart, chuyển phiên Pomodoro và sleep overshoot, stopwatch/laps, báo thức một lần/hằng ngày/snooze, mọi phút trên Word Clock, theme ID, helper upstream, timezone Windows, lưu Unicode, ghi thay thế nhiều lần, schema không hợp lệ và lỗi ghi.

Render chạy Direct2D software thực tế: 24 theme × 4 mode × 4 size (160×100, 360×220, 960×220, 220×960) × 2 trạng thái nền. Kiểm tra `EndDraw`, có pixel hiển thị, alpha premultiplied hợp lệ và vùng trong suốt. Đây là kiểm tra render/alpha, không thay thế đánh giá thẩm mỹ bằng mắt.

UI end-to-end dùng cấu hình test riêng: startup; tạo widget đầu; trình chỉnh sửa; lưu form và Unicode; bật xuyên chuột/khôi phục; nhiều widget; Pomodoro start/pause; đổi timer về đồng hồ; thêm/sửa báo thức; nhân bản/xóa widget; đổi Việt/Anh; sáng/tối; resize hẹp; đóng xuống khay; mở lại qua recovery.

Responsive thử cửa sổ 600×480, 720×540, 900×640 và 1280×820 tại DPI thực tế. Kiểm tra bounds của control native, cuộn tới trường cuối, sửa tên chưa lưu → resize → xác nhận giữ bản nháp → bấm nút Lưu cố định. Màn hình hẹp dùng một cột cho editor, lưới mẫu và footer được tính từ cùng `StudioLayout`.

## Lỗi desktop đã tái hiện và khắc phục

Trên cấu hình thật ban đầu có 4 widget ở cả màn hình chính và màn hình có gốc âm. Cửa sổ child của Progman có `Visible=true`, không bị DWM cloak, và `UpdateLayeredWindow` báo thành công, nhưng so sánh ảnh khi bật/tắt từng widget cho **0 pixel thay đổi**. Cửa sổ top-level tạo mới ở cùng vị trí hiển thị bình thường. Giữ widget là popup có owner desktop, thay vì `SetParent` vào Explorer, khắc phục đường compositing này.

Phép thử desktop dùng GDI `BitBlt` với `CAPTUREBLT` để thu cả layered windows, so sánh từng widget riêng với ảnh wallpaper khi widget ẩn, rồi khôi phục trạng thái cửa sổ. Bản sửa cho 4 widget thật ghi nhận **2.196 điểm mẫu thay đổi trên mỗi widget**. Thử tiếp với 5 widget tại các vị trí trống: nút View desktop và lệnh shell Show Desktop đều hiển thị đủ; kết quả kiểm tra đạt trên x64 và x86.

Show Desktop là thao tác toggle, nên kiểm thử phải bắt đầu từ một cửa sổ Studio đã thực sự được kích hoạt. Harness xác nhận foreground trước khi toggle, tránh nhầm thao tác “khôi phục cửa sổ” thành “hiện desktop”. Ảnh desktop thật chỉ lưu trong `build/`, không đưa lên GitHub. Các giá trị cấu hình 4 widget của người dùng được giữ nguyên, ngoại trừ timestamp lưu.

Lỗi responsive được tái hiện riêng: tại 900×640, bấm Thêm không tăng số widget do card bên dưới nhận click trước footer. Vùng bấm giờ xét từ lớp trên cùng và được cắt theo viewport. Lỗi mất bản nháp khi resize do so sánh tên class native có phân biệt hoa/thường cũng đã có phép thử hồi quy và được sửa.

## Hiệu năng đo thực tế

Chạy bản Release x64, khởi động `--background`, không mở thư viện, cấu hình benchmark riêng. Không trim working set, không ép GC, không ép ưu tiên tiến trình. Số đo lấy từ tiến trình Tiko; không gồm Explorer/DWM của Windows. Máy phát triển có tác vụ khác, vì vậy số liệu là một lần đo tham khảo, chưa phải benchmark phòng lab.

| Kịch bản | Thời gian | CPU một core | CPU toàn máy, 16 luồng | Working set trung bình | Private bytes trung bình |
| --- | --- | --- | --- | --- | --- |
| 1 Flip, ẩn giây | 60,799 giây | 0% theo bộ đếm* | 0% theo bộ đếm* | 23,897 MiB | 8,735 MiB |
| 6 mẫu khác nhau, hiện giây | 30,371 giây | 1,0804% | 0,0675% | 32,553 MiB | 16,699 MiB |

Working set đỉnh trong lượt một widget: **23,930 MiB**. Handle đầu/cuối: **209/209**. *CPU total delta không tăng ở độ phân giải bộ đếm trong lượt này; điều đó không có nghĩa app tuyệt đối không dùng CPU. Số phần trăm rất nhỏ có sai số tương đối đáng kể.

Lượt 6 widget dùng Flip, Analog, Digital, Word, Nixie và Cyber cùng lúc. Working set đỉnh **33,395 MiB**, handle đầu/cuối **216/214**; CPU total delta **0,328125 giây**. CPU một core của lượt này cao hơn 0,5%; CPU theo toàn máy vẫn dưới 0,5%. Cần nêu rõ cách tính khi đối chiếu ngân sách CPU.

Hai lượt trên dùng bản đã sửa desktop, Release x64 SHA-256 `431366f1baa24be98107cbd70ca4629a28967e27ece28c86f1c6fb34c1d42ed6`. Không dùng lại số đo của bản widget chưa hiển thị được. Dữ liệu không chứa đường dẫn cá nhân: [benchmarks.json](benchmarks.json).

Mục tiêu ban đầu RAM dưới 15 MB **chưa đạt nếu dùng working set**. Private memory dưới 15 MiB trong lượt đo này; hai khái niệm không được đánh đồng. Mục tiêu CPU dưới 0,5% và EXE dưới 10 MB đạt trên cấu hình thử đã nêu. Khi mở studio thư viện, working set đã quan sát khoảng 44–49 MiB; app giải phóng render target studio khi ẩn nhưng không cam kết working set lập tức về như lần khởi động nền.

Kích thước EXE Release ở bản đo trên:

| Kiến trúc | Bytes | KiB |
| --- | --- | --- |
| x64 | 577.024 | 563,5 |
| x86 | 635.904 | 621 |
| ARM64 | 511.488 | 499,5 |

Import table đã kiểm tra: chỉ Windows system DLL/UCRT, không yêu cầu DLL runtime C++ bên ngoài. Các notice cho runtime được kèm trong gói portable.

Chạy lại bằng `scripts/benchmark.ps1`; JSON thô được tạo trong `build/benchmark-<widgets>-<seconds>.json`, không đưa thông tin riêng của máy vào Git.

## Chưa xác nhận trên thiết bị thật

- Windows 10 x64/x86/ARM64 và Windows 11 ARM64. Build thành công không đồng nghĩa đã thử runtime trên các nền tảng đó.
- DPI 100/150/200%, chuyển màn hình có DPI khác nhau trong lúc kéo/resize.
- Explorer restart, đổi virtual desktop, shell thay thế trên toàn bộ phiên bản Windows mục tiêu. Show Desktop đã thử trên máy Windows 11 hiện tại, không suy rộng thành mọi phiên bản Windows.
- Máy ngủ dài, thay đổi DST thực tế, Do Not Disturb và các chính sách doanh nghiệp chặn startup/hotkey.
- UI Automation provider đầy đủ cho các card tự vẽ; native controls đã dùng Win32, nhưng chưa qua audit screen reader.
- Bộ build MSVC/CMake và workflow GitHub Actions đã chuẩn bị, chưa chạy trên CI cho tới khi repo GitHub được tạo/đẩy lên.

## Giới hạn sản phẩm được công bố

Flip hiện là kiểu số chia đôi, không có chuyển động lật. Nixie là vector. Word Clock bằng tiếng Anh và chia theo 5 phút. Lap history chỉ trong phiên chạy. Báo thức không đánh thức máy, không phát bù giờ đã lỡ. Pomodoro sau gián đoạn dài chuyển tối đa một phiên, tránh chuỗi thông báo dồn. Xem README và ARCHITECTURE để biết hành vi chi tiết.
