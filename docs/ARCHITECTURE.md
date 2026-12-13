# Kiến trúc Tiko

Mục tiêu theo thứ tự: hiệu năng, tương thích/hiển thị, tính năng và khả năng sử dụng. Tiko là một tiến trình Windows native, một message loop, không backend, trình duyệt nhúng hay service.

```mermaid
flowchart LR
    Main[Composition root / main] --> App[Application orchestration]
    App --> Domain[Domain: timers, alarms, widget models, catalog]
    App --> Studio[Studio window]
    App --> Widget[Widget windows]
    Studio --> Drawing[Direct2D / DirectWrite renderer]
    Widget --> Drawing
    Drawing --> Domain
    App --> Platform[Windows settings, time, monitor adapter]
    Platform --> Domain
    Platform --> Existing[desktop-clock modules]
```

## Các module và interface

| Vị trí | Trách nhiệm |
| --- | --- |
| `src/domain/model.*` | Model cấu hình, catalog ID ổn định, máy trạng thái timer/Pomodoro, định dạng khoảng thời gian, chữ Word Clock, quy tắc báo thức |
| `src/domain/flip_clock.h` | Timeline lật dùng chung cho giờ/phút/giây; nhận snapshot thời gian và monotonic tick, bỏ qua nhảy giờ/resume |
| `src/platform/settings.*` | INI Unicode và kiểm tra dữ liệu; save nguyên tử; Windows timezone, tự đồng bộ đường dẫn startup và khôi phục vị trí qua danh sách màn hình thật |
| `src/platform/desktop.h`, `icons.h` | Adapter desktop Explorer (`desktopHost`), tính vùng hiển thị không ghi đè tọa độ đã lưu (`visibleWidgetRect`), cache icon theo DPI |
| `src/application.*` | Composition, vòng đời widget, single instance, tray, hotkey, hòa giải shell khi khởi động sớm, phát thông báo và điều phối tick |
| `src/presentation/drawing.*` | Vector renderer dùng chung cho preview và widget, cache định dạng chữ, nét bo tròn dùng chung, hệ tọa độ thiết kế cố định |
| `src/presentation/nav_icons.h` | Bộ icon vector Direct2D đồng nhất trên khung `24×24` cho thanh điều hướng Studio |
| `src/presentation/flip_renderer.*` | Ba thẻ đồng đều khi có giây; cache hai mặt số mỗi thẻ, chiếu phối cảnh lá lật và bóng đổ bằng Direct2D 1.0 |
| `src/presentation/widget_window.*` | Layered window alpha theo pixel, sự kiện chuột/DPI, lịch vẽ lại, gắn kết desktop owner |
| `src/presentation/manager_*` | Bố cục studio responsive, form native, điều hướng và chỉnh sửa |
| `src/presentation/layout.h` | Geometry dùng chung cho renderer, form và vùng bấm; breakpoint, một/hai cột và footer cố định |
| `third_party/desktop-clock` | Các module upstream được cố định revision, đầy đủ giấy phép và nhật ký sửa |

Domain nhận timestamp số nguyên từ caller; không tự lấy giờ hoặc tạo HWND. Các test đi qua cùng interface `Timer`/`alarmDue` mà app sử dụng. `Application` là nơi kết hợp OS adapter với domain. Renderer nhận snapshot/widget model thay vì tự quản lý timer, lưu file hoặc đăng ký tray.

`Application::widget(id)` tra cứu theo ID; window không giữ con trỏ vào phần tử vector có thể bị di chuyển khi thêm widget. Lệnh xóa/nhân bản từ menu widget được post về controller để tránh hủy window object ngay khi message procedure của chính nó vẫn nằm trên stack.

## Ngân sách tài nguyên

- Widget đồng hồ cập nhật theo phút nếu ẩn giây; theo giây nếu bật giây. Lịch được căn theo đồng hồ Windows để không tích lũy trôi.
- Riêng Flip bật timer khung hình trong tối đa 420 ms khi số đổi, rồi hủy timer. Giờ/phút/giây dùng chung progress, chỉ các trường đổi số chuyển động. Windows tắt client-area animation thì cập nhật tĩnh; Remote Desktop giảm tần suất khung hình. Không thay đổi timer resolution toàn hệ thống.
- Mỗi widget Flip giữ tối đa sáu bitmap số, rasterize theo kích thước thực tế. Khung hình chỉ chiếu các dải ảnh đã cache; giải phóng cache khi đổi mẫu/font/kích thước hoặc render target. Timestamp và chữ số lấy từ cùng snapshot để tránh lệch giây ở ranh giới; đổi giờ/DST hoặc resume nhảy thẳng đến giờ hiện tại.
- Timer đang chạy cập nhật theo giây. Timer tạm dừng không tự kích hoạt repaint.
- Controller chỉ bật timer 1 giây khi có timer chạy hoặc báo thức đang bật/snooze.
- Preview thư viện tĩnh. Studio không có animation loop và giải phóng render target khi ẩn.
- Khởi động `--background` chưa tạo HWND hoặc form của studio; chỉ tạo khi người dùng mở Tiko.
- Widget vẽ bằng Direct2D software vào DIB BGRA premultiplied, rồi `UpdateLayeredWindow`. Alpha theo pixel, không dùng chroma key có viền màu.
- Hệ tọa độ thiết kế 360×220 scale đồng nhất; không tạo font mới theo từng pixel resize. Cache `IDWriteTextFormat` dùng lại giữa các cửa sổ.
- Windows timezone cache tăng lên 64 mục để không liên tục quét registry khi hiển thị 32 múi giờ.
- Di chuyển/resize gộp lưu cấu hình sau 350 ms, tránh ghi file theo mỗi mouse move. Không quét thư mục hoặc polling mạng.

## Tính bền vững

Cấu hình có schema version, giới hạn số lượng/độ dài/range. Theme không hợp lệ quay về mẫu mặc định; timezone không hợp lệ dùng giờ Windows. Phiên bản cấu hình không hỗ trợ bị từ chối và không tự ghi đè. Import kiểm tra trước, hỏi thay thế cấu hình hiện tại rồi tạo `.bak`.

Lưu ra file `.tmp` UTF-16 với BOM, flush Windows profile cache, sau đó `MoveFileEx` replace/write-through. Hỏng ghi không thay file cũ. Lỗi lưu từ thao tác lưu có thông báo; không hiện hộp thoại lặp trong quá trình kéo cửa sổ.

Timer trong phiên dùng `GetTickCount64` để không bị người dùng chỉnh đồng hồ hệ thống. Snapshot lưu giá trị hiện tại, thời gian UTC và trạng thái chạy; khi mở app lại điều chỉnh theo thời gian đã trôi. Thay đổi giờ hệ thống lúc app đang đóng có thể ảnh hưởng thời gian khôi phục; chặn delta âm và giới hạn delta tối đa một năm. Không có backend để xác minh giờ từ xa.

## Tích hợp desktop

DPI awareness được khai báo trong manifest, có fallback `true/pm` cho Windows cũ. Helper DPI mới được resolve qua `GetProcAddress`, tránh import cứng làm app không nạp được trên Windows 10 đời đầu. Microsoft ghi `GetDpiForWindow` cần [Windows 10 1607 trở lên](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-getdpiforwindow); trên bản cũ adapter dùng effective monitor DPI của [GetDpiForMonitor](https://learn.microsoft.com/en-us/windows/win32/api/shellscalingapi/nf-shellscalingapi-getdpiformonitor). Nhánh fallback đã chuẩn bị nhưng cần máy Windows cũ để xác minh thực tế.

Widget luôn giữ `WS_POPUP` và `WS_EX_LAYERED`. Khi tìm được desktop host chứa `SHELLDLL_DefView`, popup dùng host làm **owner**, không gọi `SetParent` để biến thành child của Explorer. Z-order mặc định ở lớp desktop; Always on top gỡ owner và đặt `HWND_TOPMOST`. Tọa độ luôn là pixel màn hình, kể cả màn hình có gốc âm. Explorer restart được nhận qua `TaskbarCreated`; sau đó tạo lại tray/widget từ model.

Bản đầu dùng child window trong Progman: trên máy Windows 11 thử nghiệm, `IsWindowVisible` và `UpdateLayeredWindow` đều thành công nhưng không có pixel widget trên màn hình. Popup độc lập có owner desktop khắc phục đường compositing này và tránh reset DPI do `SetParent` khác tiến trình. Vì vậy kiểm thử phải so sánh điểm ảnh desktop thật, không chỉ assert HWND tồn tại.

Studio dùng `StudioLayout` cho vị trí preview, control và viewport. Vùng bấm được xét từ lớp vẽ cuối cùng trở về trước, để card bên dưới không nhận nhầm click của footer. Native class name được so sánh không phân biệt hoa/thường khi giữ bản nháp; Windows trả `Edit`, `Button`, `ComboBox` dù lúc tạo dùng tên viết hoa. Resize gộp cập nhật form sau 60 ms, giữ text/checkbox/combo và caret thay vì reset theo model đã lưu.

Cấu trúc cửa sổ Explorer là chi tiết triển khai Windows, có thể thay đổi giữa các phiên bản/shell thay thế. Nếu không tìm được host, Tiko dùng floating tool window. Các tình huống Win+D/Explorer restart/virtual desktop cần kiểm thử trên từng hệ điều hành thật; không xem build thành công là bằng chứng đã hỗ trợ mọi shell.

## Giới hạn hiện tại

- Native form control có thể truy cập bằng bàn phím và expose qua Windows; thư viện/card tự vẽ có focus ring và Tab/Enter nhưng chưa có UI Automation provider chuyên dụng cho screen reader.
- Preview Flip tĩnh; animation chỉ chạy trên widget đồng hồ đang hiển thị khi đổi số.
- Nền trong suốt áp dụng vào panel ngoài; các mặt số, tube và thẻ flip vẫn giữ hình dạng riêng.
- Chưa có plugin/skin scripting hoặc tải mẫu qua mạng. Thêm mẫu bằng catalog và renderer có kiểm thử.
