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



## Tuyên bố
Nhóm chịu trách nhiệm về tính đúng đắn, bản quyền, số liệu thực nghiệm và mọi nội dung đã nộp.