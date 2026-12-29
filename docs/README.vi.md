# ARW Preview Tools

[English](../README.md) · [Tải bản Windows x64](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest/download/ARW-Preview-Setup-x64.exe) · [Bản phát hành mới nhất và mã SHA-256](https://github.com/naritai-pro/ARW-Preview-Tools/releases/latest)

Xem ảnh thu nhỏ của các tệp ARW từ máy ảnh Sony ngay trong File Explorer. Bấm đúp vào ảnh để mở trong Microsoft Photos và phóng to từng chi tiết. Công cụ đọc ảnh JPEG mà máy ảnh đã nhúng vào tệp ARW, không xử lý dữ liệu RAW hay thay đổi tệp ARW gốc.

**Yêu cầu hệ thống**　Windows 11 x64 và Microsoft Photos. Khi thử nghiệm với Sony α7R VI (ILCE-7RM6), công cụ hiển thị được ảnh có độ phân giải lên đến 9.984 × 6.656 điểm ảnh. Độ phân giải thực tế tùy thuộc vào thiết lập khi chụp. Với các mẫu máy Sony khác, khả năng xem trước còn phụ thuộc vào định dạng JPEG được nhúng.

## Cài đặt

1. Tải `ARW-Preview-Setup-x64.exe`. Trình cài đặt chưa có chữ ký số. Mở PowerShell trong thư mục chứa tệp vừa tải, chạy lệnh bên dưới và kiểm tra xem mã SHA-256 có khớp với mã trên trang phát hành hay không.

   ```powershell
   Get-FileHash -LiteralPath .\ARW-Preview-Setup-x64.exe -Algorithm SHA256
   ```

2. Chạy trình cài đặt. Công cụ chỉ được cài cho tài khoản Windows đang sử dụng.
3. Mở **Cài đặt → Ứng dụng → Ứng dụng mặc định**, tìm `.arw` và chọn **ARW High Resolution Preview**. Từ giờ, khi bạn bấm đúp vào tệp ARW, Photos sẽ mở ảnh ở độ phân giải cao.

## Xem ảnh

| Thao tác | Cách thực hiện |
| --- | --- |
| Hiển thị ảnh thu nhỏ | Trong File Explorer, chọn **Xem → Biểu tượng lớn**. |
| Mở ngăn xem trước bên phải | Chọn ảnh rồi nhấn `Alt + P`. |
| Phóng to | Bấm đúp vào tệp ARW rồi cuộn con lăn chuột trong Photos. |
| Xem ảnh trước hoặc ảnh tiếp theo | Nhấn `←` hoặc `→`, hoặc đưa con trỏ đến mép trái hay phải của ảnh rồi bấm vào mũi tên hiện ra. |

Công cụ tải trước tối đa 22 ảnh phía trước và 22 ảnh phía sau ảnh hiện tại trong cùng thư mục. Hãy giữ thẻ nhớ kết nối với máy tính khi xem ảnh. Nếu chuyển ảnh liên tục, bạn có thể phải chờ vài giây để ảnh tiếp theo xuất hiện.

Mỗi cửa sổ có thể tạm chiếm vài trăm MB trên ổ đĩa máy tính. Khi bạn đóng cửa sổ, công cụ sẽ xóa các bản JPEG tạm chưa bị chỉnh sửa. **Để giữ lại ảnh đã chỉnh sửa, hãy lưu một bản sao vào thư mục khác.**

## Gỡ cài đặt

Đặt lại ứng dụng mặc định cho `.arw` thành **Photos**. Đóng các cửa sổ Photos đã mở từ tệp ARW và ngăn xem trước của File Explorer. Vào **Cài đặt → Ứng dụng → Ứng dụng đã cài đặt** rồi gỡ **ARW Preview Tools**.

[0BSD](../LICENSE)
