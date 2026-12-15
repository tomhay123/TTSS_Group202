## Lịch sử

### mẫu
- Thời gian:
- Người sử dụng:
- Công cụ/mô hình:
- Mục đích:
- Prompt hoặc tóm tắt prompt:
- Kết quả:
- Phần đã sử dụng:
- Chỉnh sửa của nhóm:
- Kiểm chứng:
- Commit/issue liên quan:

### 1
- Thời gian: 03/12/2026
- Người sử dụng: Huy
- Công cụ/mô hình: Gemini 4 neon
- Mục đích: Hỗ trợ phác thảo thiết kế PCAM cho tích vô hướng 2 vecto và tổng hợp thông số môi trường phần cứng,trình biên dịch
- Prompt: thiết kế pcam cho phần tính tích vô hướng và cách xem môi trường
- Kết quả: Mô tả 4 bước pcam cho bài tính tích vô hướng và cách ghi thông số CPU, RAM, OS, g++ và Python
- Phần đã sử dụng: Toàn bộ khung thiết kế PCAM cho bài A1 và cấu trúc tệp `results/env_info.txt`
- Chỉnh sửa của nhóm: Đọc check thông tin với tài liệu
- Kiểm chứng: Đọc hiểu các bước pcam
- Commit/issue liên quan: Commit thêm `docs/pcam_design.md` và `results/env_info.txt` (nhánh `main`)

### 2
- Thời gian: 05/12/2026
- Người sử dụng: Huy
- Công cụ/mô hình: Gemini 4 neon
- Mục đích: Cải tiến hàm đo thời gian 
- Prompt: check các file xem có gì có thể cải tiến
- Kết quả: dùng chrono thay vì omp.h

### 3
- Thời gian: 03/12/2026
- Người sử dụng: Huy
- Công cụ/mô hình: Gemini 4 neon
- Mục đích: code tạo dữ liệu mẫu
- Prompt: gợi ý cách tạo dữ liệu mẫu lớn
- Kết quả: Gồm hàm generate_histogram_data (4 phân phối, seed = 202) và hàm load_pgm_as_bins hỗ trợ đủ 3 định dạng (P5 8-bit, P5 16-bit dịch bit, P2 ASCII) kèm lambda read_token lọc comment
- Phần đã sử dụng: Bộ sinh 4 phân phôí, rút gọn bớt
- Chỉnh sửa của nhóm: chỉ đọc định dạng 8 bit bằng ifs >> ifs.read()
- Commit/issue liên quan: data_gen

### 4
- Thời gian: 10/12/2026
- Người sử dụng: Huy
- Công cụ/mô hình: Gemini 4 neon
- Mục đích: Hỗ trợ viết script PowerShell tự động biên dịch
- Prompt hoặc tóm tắt prompt: Tạo script `scripts/build.ps1` tự thêm đường dẫn MSYS2, biên dịch với cờ `-O3 -fopenmp -std=c++17 -Wall -Wextra` 
- Kết quả: File `scripts/build.ps1` biên dịch 2 file `build/dot_bench.exe` và `build/hist_bench.exe`
- Phần đã sử dụng: Toàn bộ nội dung `scripts/build.ps1`.
- Chỉnh sửa của nhóm: Rà soát lại danh sách file nguồn khớp với cấu trúc thư mục `src/dot_product` và `src/histogram`
- Kiểm chứng: Chạy `.\scripts\build.ps1` trên PowerShell, chạy thử 2 file `.exe` thành công
- Commit/issue liên quan:


## Tuyên bố
Nhóm chịu trách nhiệm về tính đúng đắn, bản quyền, số liệu thực nghiệm và mọi nội dung đã nộp