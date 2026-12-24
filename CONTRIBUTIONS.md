## Danh sách thành viên
| Nguyễn Công Huy - 202418914  (Lead) | `tomhay123` | 
| Trần Ngọc Bảo Hoàng - 20237338 | `PiscesTran2005` |

## Đóng góp
### Trần Ngọc Bảo Hoàng (`PiscesTran2005`)

| Hạng mục | Nhánh / Tệp | Commit / Trạng thái | Chi tiết đóng góp |
| --- | --- | --- | --- |
| Rà soát mã nguồn & dữ liệu thực nghiệm | `src/common/`, `src/dot_product/`, `src/histogram/`, `results/` | Hoàn thành | Đọc hiểu cài đặt OpenMP A1 (`dot_omp_reduction.cpp`) và A2 (`hist_omp_atomic.cpp`, `hist_omp_par_reduce.cpp`), các tiện ích `timer.hpp`, `stats.hpp`, `data_gen.hpp`; xác định nguyên nhân lỗi phân tách cột ở giá trị `dynamic,4096` trong `bench_a2.csv`, giả định đọc ảnh P5 8-bit và sai khác chuẩn `ddof = 0` khi đối chiếu giữa C++ và Python. |
| Thiết kế song song PCAM (A1) | Nhánh `docs/pcam-design` — `docs/pcam_design.md` | `4f28b4a` (đã commit) | Phân tích 4 pha Partitioning / Communication / Agglomeration / Mapping cho bài tích vô hướng, cường độ tính toán `0.125 FLOP/byte` (*memory-bound*) và dung lượng 2 mảng `double` theo từng mức `N`. |
| Thiết kế song song PCAM (A2) | Nhánh `docs/pcam-design` — `docs/pcam_design.md` | `2cba7e0` (đã commit) | Phân tích 4 pha PCAM so sánh `hist_omp_atomic.cpp` và `hist_omp_par_reduce.cpp`; tính toán dung lượng vùng đệm `CacheLineBlock` căn lề 64 byte ở 8 luồng theo số lượng bin (`4 → 65,536`) và ảnh hưởng phân phối dữ liệu / `OMP_SCHEDULE`. |
| Công cụ kiểm toán & thống kê CSV | Nhánh `feat/analyze-stats` — `scripts/analyze_stats.py` | Đã tách nhánh và commit riêng | Viết script Python đọc CSV an toàn (xử lý BOM UTF-8, bọc ngoặc kép in-memory cho `dynamic,<chunk>`), kiểm toán dữ liệu (null, trùng khóa, rò `libgomp`, sai số `rel_err`, `verified`), tính thống kê khớp `src/common/stats.hpp` (`ddof=0`, nội suy tuyến tính), rà soát outlier theo `1.5 × IQR` và tính trần Định luật Amdahl cho ảnh PGM. |
| Tài liệu theo dõi đóng góp & sử dụng AI | Nhánh `docs/slides-and-tracking` — `CONTRIBUTIONS.md`, `AI_USAGE.md` | Đang commit | Ghi nhận trung thực phân công và phạm vi hỗ trợ của công cụ AI. |
| Slide bảo vệ | Nhánh `docs/slides-and-tracking` — `docs/slides.pptx` | Đang hoàn thiện | Dựng slide bảo vệ (12 trang) bám sát thiết kế PCAM và số liệu thực nghiệm trước ngày bảo vệ `26/12/2026`. |