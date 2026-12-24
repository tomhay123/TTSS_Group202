## Lịch sử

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

### 5
- Thời gian: 18/12/2026
- Người sử dụng: Huy
- Công cụ/mô hình: Gemini 4 neon
- Mục đích: Hỗ trợ unit test và stress test phát hiện race condition 
- Prompt hoặc tóm tắt prompt: Gợi ý các ca kiểm thử biên (N = 0, 1, lẻ, lớn), kiểm tra sai số dấu phẩy động cho A1 và kiểm tra khớp tuyệt đối từng bin kèm stress test đa luồng cho A2
- Kết quả:  `tests/test_dot.cpp`, `tests/test_hist.cpp` và  `src/common/stats.hpp`, tích hợp biên dịch tự động vào `scripts/build.ps1`
- Phần đã sử dụng: Toàn bộ các ca kiểm thử biên, kiểm thử 4 phân phối × 5 mức bin và vòng stress test 30 lần ở 8 luồng
- Chỉnh sửa của nhóm: Rà soát lại điều kiện ngưỡng sai số tương đối (`1e-9`) cho A1 và đối chiếu khớp tuyệt đối tổng bin == N cho A2
- Kiểm chứng: Biên dịch sạch `-Wall -Wextra` và chạy trực tiếp `build/test_dot.exe`, `build/test_hist.exe` đạt 

### 6
- Thời gian:18/12/2026
- Người sử dụng: Huy
- Công cụ/mô hình: Gemini 4 neon
- Mục đích: script Python sinh ảnh mức xám định dạng PGM nhị phân (`P5` 8-bit) phục vụ dữ liệu mẫu nhỏ và đo tách biệt I/O
- Prompt hoặc tóm tắt prompt: Viết script Python không dùng thư viện ngoài để tạo ảnh mẫu nhỏ `data/sample_small.pgm` (256x256) và tùy chọn `--large` (8000x8000) để đo thời gian I/O
- Kết quả: File `scripts/generate_sample_pgm.py` sinh ảnh PGM `P5` hỗ trợ chế độ `mixed` và `hotspot`
- Phần đã sử dụng: Toàn bộ script `scripts/generate_sample_pgm.py` và chạy sinh `data/sample_small.pgm`
- Chỉnh sửa của nhóm: Kiểm tra dung lượng ảnh mẫu nhỏ đưa vào repo Git, ảnh lớn chỉ sinh cục bộ khi chạy benchmark
- Kiểm chứng: Chạy trực tiếp `hist_bench.exe --image data/sample_small.pgm`, xác nhận đọc đúng 65,536 pixel, tách riêng `io_ms` và `verified = 1`

### 7
- Thời gian: 18/12/2026
- Người sử dụng: Huy
- Công cụ/mô hình: Gemini 4 neon
- Mục đích: Hỗ trợ viết script PowerShell tự động chạy ma trận thực nghiệm lặp >=5 lần và xuất CSV chuẩn
- Prompt hoặc tóm tắt prompt: Viết `scripts/run_bench_a1.ps1` và `scripts/run_bench_a2.ps1` chạy đủ kích thước dữ liệu, số luồng, 4 phân phối, số bin thay đổi, so sánh `OMP_SCHEDULE` và ghim lõi CPU
- Kết quả: 2 script PowerShell tự gọi `build.ps1`, bật `OMP_PROC_BIND=true`, `OMP_PLACES=cores`, lưu kết quả thô có cột `cost_ms` vào `results/bench_a1.csv` và `results/bench_a2.csv`
- Phần đã sử dụng: Toàn bộ khung vòng lặp benchmark và cấu hình biến môi trường OpenMP
- Chỉnh sửa của nhóm: Điều chỉnh lại tham số truyền chế độ `--image` và phân bổ mức `fast`/`all` để không bị treo khi chạy `omp_critical` trên dữ liệu lớn
- Kiểm chứng: Chạy smoke-test trên máy phát triển, kiểm tra định dạng từng cột CSV đầu ra khớp hoàn toàn

### 8
- Thời gian: 18/12/2026
- Người sử dụng: Huy
- Công cụ/mô hình: Gemini 4 neon
- Mục đích: Hỗ trợ viết script Python tính toán thống kê (Median, Min-Max, IQR, Std, Speedup, Efficiency, Cost) và tự động vẽ biểu đồ từ CSV thật
- Prompt hoặc tóm tắt prompt: Viết `scripts/plot_results.py` dùng `pandas` và `matplotlib` tổng hợp bảng `summary_*.csv` và xuất các biểu đồ vào `results/figures/`
- Kết quả: Script `scripts/plot_results.py` xử lý đầy đủ 3 tệp CSV (`bench_a1.csv`, `bench_a2.csv`, `bench_a2_image.csv`)
- Phần đã sử dụng: Khung gom nhóm thống kê và các hàm vẽ biểu đồ đường/cột
- Chỉnh sửa của nhóm: Kiểm tra lại công thức Speedup (`t_seq_ms / median_ms`), Efficiency (`speedup / threads`) và bố cục trục log2 cho số bin
- Kiểm chứng: Kiểm tra cú pháp bằng `python -m py_compile scripts/plot_results.py`
 

### 9
- Thời gian: 24/12/2026
- Người sử dụng: Hoàng (PiscesTran2005)
- Công cụ/mô hình: Google Gemini
- Mục đích: Tạo script Python kiểm toán dữ liệu benchmark CSV, tính thống kê (Median, IQR, độ lệch chuẩn tổng thể `ddof=0`), rà soát outlier và đánh giá Định luật Amdahl

- Prompt: file analyze sẽ làm gì, đưa thành 1 commit
- Kết quả: Tệp `scripts/analyze_stats.py` tự vá in-memory trường `dynamic,<chunk>`, kiểm tra null/trùng khóa/`libgomp`/`rel_err`/`verified`, tính Median/IQR/`ddof=0`, rà soát outlier theo `1.5 × IQR` và tính trần Amdahl từ `bench_a2_image.csv`
- Phần đã sử dụng: Toàn bộ mã nguồn `scripts/analyze_stats.py`
- Chỉnh sửa của nhóm: Lưu riêng vào `scripts/` trên nhánh tách biệt và không sửa các tệp CSV hay script gốc của nhóm
- Kiểm chứng: Công thức `ddof=0` và nội suy tuyến tính được thiết kế cho khớp với `src/common/stats.hpp` có sẵn của Huy; chờ chạy xác nhận trên bộ CSV chính thức tại máy cá nhân
- Commit/issue liên quan: Commit `feat(scripts): add analyze_stats.py for CSV audit, IQR outliers and Amdahl summary` trên nhánh `feat/analyze-stats`

## Tuyên bố
Nhóm chịu trách nhiệm về tính đúng đắn, bản quyền, số liệu thực nghiệm và mọi nội dung đã nộp