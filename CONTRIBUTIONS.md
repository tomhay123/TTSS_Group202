## Danh sách thành viên
| Họ và tên - MSSV | Vai trò | Tài khoản GitHub |
| --- | --- | --- |
| Nguyễn Công Huy - 202418914 | Nhóm trưởng (Lead) | `tomhay123` |
| Trần Ngọc Bảo Hoàng - 20237338 | Thành viên | `PiscesTran2005` |

## Đóng góp

### Nguyễn Công Huy (`tomhay123`)

| Hạng mục | Nhánh / Tệp | Commit / Trạng thái | Chi tiết đóng góp |
| --- | --- | --- | --- |
| Khởi tạo kho Git, môi trường & tài liệu nền | `main` — `.gitignore`, `README.md`, `AI_USAGE.md`, `results/env_info.txt` | `c0cf350`, `2a69ca0`, `e68f0a0` (Hoàn thành) | Khởi tạo cấu trúc thư mục dự án, thiết lập môi trường MSYS2 UCRT64 (`g++ 16.2.0 -O3 -fopenmp`), ghi nhận thông số phần cứng, soạn hướng dẫn biên dịch & tái lập `README.md` và duy trì nhật ký `AI_USAGE.md`. |
| Hạ tầng đo thời gian, sinh dữ liệu & kiểm chứng | `src/common/timer.hpp`, `data_gen.hpp`, `stats.hpp` | `2a69ca0`, `896e913`, `97c5d0a` (Hoàn thành) | Cài đặt đồng hồ `std::chrono::steady_clock` (khắc phục độ phân giải ~1 ms của `omp_get_wtime()` trên MinGW Windows), bộ sinh 4 phân phối (`uniform`, `normal`, `skewed`, `hotspot`, `seed = 202`), bộ đọc ảnh PGM `P5` 8-bit và tiện ích kiểm chứng/thống kê `stats.hpp`. |
| Bài A1: Tích vô hướng 2 vectơ | `src/dot_product/` (`dot_product.hpp`, `dot_seq.cpp`, `dot_omp_manual.cpp`, `dot_omp_reduction.cpp`, `main_dot.cpp`) | `65854d9`, `b5dc0fd` (Hoàn thành) | Cài đặt bản tuần tự cơ sở, bản OpenMP cộng cục bộ căn lề 64 byte (`alignas(64)`) chống False Sharing, bản OpenMP `reduction(+:sum)` và chương trình đo tách biệt `init_ms` / `compute_ms` / `cost_ms` xuất CSV. |
| Bài A2: Histogram song song (Chủ đề 4) | `src/histogram/` (`histogram.hpp`, `hist_seq.cpp`, `hist_omp_critical.cpp`, `hist_omp_atomic.cpp`, `hist_omp_local.cpp`, `hist_omp_reduction.cpp`, `hist_omp_par_reduce.cpp`, `main_hist.cpp`) | `ddb425f`, `0cba175`, `769550a`, `460007a`, `b7d7059`, `55fda7d`, `f17deda` (Hoàn thành) | Cài đặt đầy đủ 7 phương án (`seq`, `critical`, `atomic`, `local_unpadded`, `local_padded` dùng `CacheLineBlock` 64B, `omp_reduction` mảng, `par_reduce` song song pha reduction theo bin), xử lý tránh lỗi chậm `schedule(runtime)` trên `libgomp`, tách biệt `init_ms` / `io_ms` / `compute_ms`. |
| Bộ kiểm thử & dữ liệu mẫu | `tests/test_dot.cpp`, `tests/test_hist.cpp`, `data/sample_small.pgm`, `scripts/generate_sample_pgm.py` | `09717d8`, `a794b17`, `fb95de0`, `3bdf76b` (Hoàn thành) | Viết unit test kiểm tra biên (`N = 0, 1`, lẻ, lớn), sai số tương đối `1e-9` cho A1, khớp tuyệt đối 100% từng bin + stress test 30 vòng ở 8 luồng (0 race condition) cho A2, và script sinh ảnh PGM nhỏ/lớn. |
| Script build, chạy thực nghiệm & vẽ biểu đồ | `scripts/build.ps1`, `run_bench_a1.ps1`, `run_bench_a2.ps1`, `plot_results.py` | `7436d9c`, `ccfef84`, `bada4d6`, `392f35d`, `cd8da83` (Hoàn thành) | Tự động hóa biên dịch (`-Wall -Wextra`, 0 cảnh báo), tự động chạy ma trận benchmark ≥5 lần có ghim lõi (`OMP_PROC_BIND=true`, `OMP_PLACES=cores`) xuất CSV và script Python vẽ biểu đồ Speedup / Efficiency / Contention / Số bin / I/O. |
| Thực nghiệm chính thức & Báo cáo | `results/`, Báo cáo & Bảo vệ | Đang hoàn thiện | Chạy thực nghiệm chính thức trên PC `i5-12600KF`, tổng hợp số liệu/biểu đồ vào báo cáo và chuẩn bị thuyết trình ngày `26/12/2026`. |

### Trần Ngọc Bảo Hoàng (`PiscesTran2005`)

| Hạng mục | Nhánh / Tệp | Commit / Trạng thái | Chi tiết đóng góp |
| --- | --- | --- | --- |
| Rà soát mã nguồn & dữ liệu thực nghiệm | `src/common/`, `src/dot_product/`, `src/histogram/`, `results/` | Hoàn thành | Đọc hiểu cài đặt OpenMP A1 (`dot_omp_reduction.cpp`) và A2 (`hist_omp_atomic.cpp`, `hist_omp_par_reduce.cpp`), các tiện ích `timer.hpp`, `stats.hpp`, `data_gen.hpp`; xác định nguyên nhân lỗi phân tách cột ở giá trị `dynamic,4096` trong `bench_a2.csv`, giả định đọc ảnh P5 8-bit và sai khác chuẩn `ddof = 0` khi đối chiếu giữa C++ và Python. |
| Thiết kế song song PCAM (A1) | Nhánh `docs/pcam-design` — `docs/pcam_design.md` | `4f28b4a` (đã commit) | Phân tích 4 pha Partitioning / Communication / Agglomeration / Mapping cho bài tích vô hướng, cường độ tính toán `0.125 FLOP/byte` (*memory-bound*) và dung lượng 2 mảng `double` theo từng mức `N`. |
| Thiết kế song song PCAM (A2) | Nhánh `docs/pcam-design` — `docs/pcam_design.md` | `2cba7e0` (đã commit) | Phân tích 4 pha PCAM so sánh `hist_omp_atomic.cpp` và `hist_omp_par_reduce.cpp`; tính toán dung lượng vùng đệm `CacheLineBlock` căn lề 64 byte ở 8 luồng theo số lượng bin (`4 → 65,536`) và ảnh hưởng phân phối dữ liệu / `OMP_SCHEDULE`. |
| Công cụ kiểm toán & thống kê CSV | Nhánh `feat/analyze-stats` — `scripts/analyze_stats.py` | Đã tách nhánh và commit riêng | Viết script Python đọc CSV an toàn (xử lý BOM UTF-8, bọc ngoặc kép in-memory cho `dynamic,<chunk>`), kiểm toán dữ liệu (null, trùng khóa, rò `libgomp`, sai số `rel_err`, `verified`), tính thống kê khớp `src/common/stats.hpp` (`ddof=0`, nội suy tuyến tính), rà soát outlier theo `1.5 × IQR` và tính trần Định luật Amdahl cho ảnh PGM. |
| Tài liệu theo dõi đóng góp & sử dụng AI | Nhánh `docs/slides-and-tracking` — `CONTRIBUTIONS.md`, `AI_USAGE.md` | Đang commit | Ghi nhận trung thực phân công và phạm vi hỗ trợ của công cụ AI. |
| Slide bảo vệ | Nhánh `docs/slides-and-tracking` — `docs/slides.pptx` | Đang hoàn thiện | Dựng slide bảo vệ (12 trang) bám sát thiết kế PCAM và số liệu thực nghiệm trước ngày bảo vệ `26/12/2026`. |
