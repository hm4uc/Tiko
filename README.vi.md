<p align="center">
  <img src="docs/assets/tiko.png" width="88" height="88" alt="Biểu tượng Tiko">
</p>
<h1 align="center">Tiko</h1>
<p align="center"><strong>A little time. A lot of you.</strong><br>Đồng hồ desktop native cho Windows, gọn nhẹ và vừa mắt.</p>
<p align="center">
  <a href="https://github.com/hm4uc/Tiko/actions/workflows/build.yml"><img src="https://github.com/hm4uc/Tiko/actions/workflows/build.yml/badge.svg" alt="Windows builds"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/license-MIT-B6F36A?labelColor=20311D" alt="License: MIT"></a>
  <a href="docs/VALIDATION.md"><img src="https://img.shields.io/badge/Windows-10%20%2F%2011-0078D4" alt="Hỗ trợ Windows 10 và 11"></a>
  <img src="https://img.shields.io/badge/C%2B%2B-17-20311D" alt="C++17">
</p>
<p align="center"><a href="README.md">English</a> · <strong>Tiếng Việt</strong></p>
<p align="center"><a href="#chạy-ngay">Chạy ngay</a> · <a href="#tính-năng">Tính năng</a> · <a href="#build-và-kiểm-thử">Build</a> · <a href="CONTRIBUTING.md">Đóng góp</a></p>

Đồng hồ desktop native cho Windows. Nhẹ, riêng tư, hoạt động offline; giao diện tiếng Việt và English. C++17, Win32, Direct2D và DirectWrite. Mã Tiko dùng giấy phép MIT; các module bên thứ ba giữ giấy phép riêng.

![Sáu mẫu đồng hồ được render trực tiếp bằng Tiko](docs/assets/gallery.png)

## Chạy ngay

Chọn bản portable theo kiến trúc Windows, giải nén và mở **Tiko.exe**. Không cần cài .NET, trình duyệt hoặc Visual C++ Redistributable.

Tiko đang ở giai đoạn preview, chưa có release chính thức. Vào [Windows builds](https://github.com/hm4uc/Tiko/actions/workflows/build.yml), chọn lượt build thành công và tải artifact `tiko-windows-x64`, `x86` hoặc `arm64` (cần đăng nhập GitHub). Giải nén artifact, rồi giải nén ZIP portable bên trong. Bạn cũng có thể build từ mã nguồn theo hướng dẫn bên dưới.

| Windows | Bản cần dùng |
| --- | --- |
| Windows 10/11 trên Intel/AMD 64-bit | `tiko-0.1.0-windows-x64.zip` |
| Windows 10 32-bit hoặc chế độ tương thích x86 | `tiko-0.1.0-windows-x86.zip` |
| Windows 10/11 trên ARM64 | `tiko-0.1.0-windows-arm64.zip` |

Các bản build nằm trong `dist/`; file EXE chưa ký số. Tình trạng kiểm thử và số đo thực tế: [docs/VALIDATION.md](docs/VALIDATION.md). Windows 11 không có bản hệ điều hành x86; EXE x86 có thể chạy qua WOW64 trên Windows x64. Không hỗ trợ Windows 7/8.

## Tính năng

- **24 mẫu**, 10 kiểu render: Flip, Analog, Minimal Digital, Word Clock, Nixie, Cyberpunk, Orbit, Terminal, Stack và Day Progress. Đây là 10 kiểu bố cục với 24 phối màu/biến thể, không phải 24 engine riêng.
- Flip lật xuống quanh bản lề giữa như lịch lật, có phối cảnh và bóng đổ. Bật giây sẽ dùng ba thẻ giờ/phút/giây bằng nhau trên cùng hàng; các số thay đổi cùng mốc dùng chung một nhịp lật. Tôn trọng tùy chọn tắt animation của Windows.
- Thư viện có preview, tìm kiếm, bộ lọc, chế độ sáng/tối. Bố cục đổi số cột theo cửa sổ; trình chỉnh sửa chuyển thành một cột khi hẹp, nút Lưu/Áp dụng luôn ở cuối cửa sổ. Nội dung chưa lưu được giữ khi resize/cuộn. Preview tĩnh, không chạy 24 đồng hồ nền trong thư viện.
- Tối đa **32 widget** đồng thời; múi giờ Windows có chuyển giờ mùa hè; mỗi widget có cấu hình riêng.
- Màu nhấn, font đã cài trên máy, độ rõ, nền trong suốt (cắt khe lịch lật thật, không lộ thanh nền), ngày, **9 định dạng ngày** theo ngôn ngữ, giây, 12/24 giờ, tên riêng (chỉnh trong Studio hoặc menu chuột phải trên widget).
- Kéo để di chuyển, kéo mép để resize; hỗ trợ DPI và nhiều màn hình, khóa vị trí, xuyên chuột, luôn ở trên cùng.
- Đồng hồ hiển thị trên wallpaper hiện tại, không thay đổi wallpaper. Widget mới tìm vị trí trống trên màn hình đang dùng; chế độ luôn ở trên cùng là tùy chọn riêng. Có lệnh khôi phục khi đổi màn hình hoặc bật xuyên chuột.
- Countdown, stopwatch với lịch sử vòng trong phiên, Pomodoro tùy chỉnh tập trung/nghỉ/nghỉ dài; nghỉ dài mỗi 4 vòng. Không chạy vòng lặp render 60 FPS.
- Tối đa **32 báo thức** hằng ngày hoặc một lần; âm thanh hệ thống, thông báo khay, nhắc lại sau 5 phút, tùy chọn tắt âm.
- Khay hệ thống, tự chạy cùng Windows theo lựa chọn; không tự bật startup khi mở app lần đầu.
- Cấu hình Unicode cục bộ, ghi nguyên tử; xuất/nhập với bản sao `.bak` trước khi nhập. Không account, mạng hoặc telemetry.

### Flip đồng bộ

<p align="center"><img src="docs/assets/flip.gif" width="600" height="450" alt="Hiệu ứng lật đồng bộ khi 12:59:59 chuyển sang 13:00:00"></p>

Ảnh gallery và GIF dùng renderer của ứng dụng với thời gian mẫu cố định. GIF minh họa rollover giờ/phút/giây, không chứa desktop cá nhân.

<details>
<summary><strong>Xem giao diện Studio</strong></summary>

![Giao diện Tiko Studio với cấu hình demo riêng](docs/assets/studio.png)

</details>

## Sử dụng

1. Trong **Thư viện / Discover**, chọn mẫu → **Thêm vào desktop / Add to desktop** → **Xem desktop / View desktop**. Đồng hồ xuất hiện trên wallpaper hiện tại. Các ứng dụng khác có thể che đồng hồ nếu chưa bật “Luôn trên cùng”.
2. Vào **Widget của tôi / My widgets** để sửa → **Lưu thay đổi / Save changes**. Thay đổi màu/font áp dụng ngay; các tùy chọn khác áp dụng khi lưu.
3. Kéo thân widget để di chuyển, mép/góc để đổi kích thước. Nhấp phải để mở menu; nhấp đúp đồng hồ để mở tùy chỉnh.
4. Trong **Tập trung / Focus & timers**, chọn **+ Tập trung**, chọn chế độ, áp dụng thời lượng và bắt đầu. Nhấp đúp widget hẹn giờ để bắt đầu/tạm dừng.
5. Thêm báo thức bằng `HH:mm`, lời nhắc và chế độ lặp. Nhấp vào giờ của báo thức để sửa. Nhắc lại bằng nút trên báo thức hoặc menu khay sau khi báo thức đã phát.

Đóng cửa sổ quản lý sẽ giữ app ở khay. Để thoát hẳn, nhấp phải biểu tượng Tiko → **Thoát / Quit**.

| Phím | Tác dụng |
| --- | --- |
| Ctrl+Alt+T | Mở Tiko từ bất kỳ ứng dụng nào, nếu đăng ký hotkey thành công |
| Ctrl+Alt+L | Mở khóa và tắt xuyên chuột cho mọi widget; mở Tiko |
| Tab, Enter/Space | Duyệt/chọn các mục đang hiển thị trong cửa sổ quản lý |
| F1 | Hướng dẫn nhanh |
| Ctrl+N | Thêm đồng hồ với mẫu đang chọn |
| Ctrl+, | Cài đặt |
| Ctrl+S | Lưu trình chỉnh sửa khi cửa sổ chính có focus |
| Ctrl+Space | Bắt đầu/tạm dừng timer trong trang Tập trung khi cửa sổ chính có focus |
| Ctrl+Enter | Thêm báo thức trên trang Báo thức khi cửa sổ chính có focus |
| Ctrl+F | Focus ô tìm kiếm trong Thư viện |
| Escape | Ẩn cửa sổ chính xuống khay khi cửa sổ chính có focus |

Menu khay luôn là cách dự phòng nếu ứng dụng khác đang chiếm hotkey.

### Lưu trữ và tùy chọn dòng lệnh

Mặc định: `%LOCALAPPDATA%\Tiko\settings.ini`. Không có database. Xóa file này khi app đã thoát để reset. Startup dùng `HKCU\Software\Microsoft\Windows\CurrentVersion\Run\Tiko` và chỉ thay đổi khi người dùng bật/tắt tùy chọn.

```powershell
.\Tiko.exe --background               # Chỉ widget và khay
.\Tiko.exe --portable                 # settings.ini cạnh EXE, cần quyền ghi
.\Tiko.exe --config "D:\my-setup.ini" # File cấu hình khác
.\Tiko.exe --quit                     # Thoát phiên Tiko đang chạy
```

Một phiên Tiko cho mỗi Windows session. Timer đang chạy được khôi phục từ snapshot thời gian khi mở lại; stopwatch tính cả thời gian app đóng, countdown tiếp tục theo thời gian đã trôi. Pomodoro sau sleep/đóng app chuyển tối đa một phiên khi hết giờ, tránh dồn hàng loạt thông báo. Lịch sử lap chỉ giữ trong phiên chạy hiện tại.

Báo thức dùng giờ hệ thống Windows, không dùng múi giờ của từng widget. Máy phải thức và Tiko phải đang chạy để phát báo; app không đánh thức máy hoặc phát bù các báo thức đã lỡ. Thông báo có thể bị Windows Do Not Disturb chặn. Word Clock hiển thị chữ tiếng Anh, lượng tử theo 5 phút; bốn chấm bên dưới thể hiện phút lẻ. Nixie là minh họa vector, không phải ảnh chụp bóng đèn. Hiệu ứng Flip kéo dài 420 ms khi đổi số, sau đó dừng timer animation; preview thư viện vẫn tĩnh.

## Build và kiểm thử

PowerShell 5.1+ trên Windows x64, Git để quản lý mã nguồn. Bộ build mặc định là llvm-mingw UCRT portable, được cố định phiên bản và SHA-256, hỗ trợ cả ba target. Toolchain chỉ cần trên máy phát triển.

```powershell
# Từ thư mục gốc tiko
powershell -ExecutionPolicy Bypass -File scripts/bootstrap.ps1
powershell -ExecutionPolicy Bypass -File scripts/build.ps1 -Architecture all -Test -Package
```

Có thể đặt `TIKO_TOOLCHAIN` hoặc truyền `-Toolchain` với đường dẫn llvm-mingw đã giải nén. Bản debug: thêm `-DebugBuild`. Kết quả ở `build/<architecture>/Tiko.exe` và `dist/`. Test ARM64 được cross-compile trên x64 và cần chạy trên máy ARM64 để xác nhận runtime.

```powershell
# Đóng Tiko trước khi chạy kiểm tra UI tự động; dùng cấu hình test riêng
powershell -ExecutionPolicy Bypass -File scripts/verify-ui.ps1 -Screenshots
powershell -ExecutionPolicy Bypass -File scripts/verify-recovery.ps1

# Test responsive và so sánh điểm ảnh widget trên desktop thật
# Tạm hiện desktop rồi khôi phục các cửa sổ; ảnh local nằm trong build/
powershell -ExecutionPolicy Bypass -File scripts/verify-responsive.ps1 -Capture
powershell -ExecutionPolicy Bypass -File scripts/verify-desktop.ps1 -Capture
powershell -ExecutionPolicy Bypass -File scripts/verify-flip.ps1 -Capture -Seconds 20

# Benchmark chạy nền riêng, không thay đổi cấu hình cá nhân
powershell -ExecutionPolicy Bypass -File scripts/benchmark.ps1 -Seconds 60
```

Ngoài ra có `CMakeLists.txt` cho MSVC hoặc toolchain CMake tương ứng:

```powershell
cmake -S . -B build/msvc-x64 -A x64
cmake --build build/msvc-x64 --config Release
ctest --test-dir build/msvc-x64 -C Release --output-on-failure
```

Dùng `-A Win32` hoặc `-A ARM64` với bộ Visual Studio có toolset tương ứng. Lộ trình MSVC có cấu hình sẵn nhưng chưa xác nhận trên môi trường phát triển hiện tại; báo cáo kiểm thử phân biệt rõ với đường build llvm-mingw đã chạy.

## Kiến trúc

Xem [docs/ARCHITECTURE.md](docs/ARCHITECTURE.md). Module domain không phụ thuộc Windows. Các tích hợp hệ điều hành, điều phối vòng đời và render có vị trí riêng. Không có một interface trừu tượng cho mỗi class; chỉ tạo seam khi cần tách hành vi hoặc thay thế adapter thực tế.

Nguồn được tái sử dụng và giấy phép: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md). GitHub Actions tạo artifact cho cả ba kiến trúc; workflow không tự xuất bản release.

## Đóng góp

Xem [CONTRIBUTING.md](CONTRIBUTING.md) để báo lỗi, kiểm tra tương thích Windows, thêm mẫu hoặc gửi pull request. Logo vector, bộ icon và cách tạo lại ảnh/GIF được mô tả trong [docs/BRAND.md](docs/BRAND.md).
