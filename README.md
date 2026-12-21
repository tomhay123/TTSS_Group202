# Tính toán Song song

- **Tính tích vô hướng của 2 vecto**  
- **Histogram song song cho dữ liệu lớn**

## 1. Môi trường phát triển
- **Hệ điều hành:** Windows 11
- **Trình biên dịch:** `g++` (MSYS2 UCRT64 / MinGW-w64) với cờ `-O3 -fopenmp -std=c++17`
- **Thống kê & Biểu đồ:** Python 3 (`pandas`, `matplotlib`)
- Chi tiết phần cứng & phiên bản thư viện được lưu tại `results/env_info.txt`.

## 2. Cấu trúc thư mục
```text
.
├── src/
│   ├── common/          # Timer, bộ sinh dữ liệu, đọc/ghi PGM, ghi log CSV
│   ├── dot_product/     # Tích vô hướng
│   └── histogram/       # Histogram
├── tests/               # Kiểm thử & kiểm tra OpenMP
├── scripts/             # Script build, chạy thí nghiệm
├── data/                # Dữ liệu
├── results/             # Kết quả đo 
├── docs/                # slide, báo cáo,...
├── AI_USAGE.md          # Công khai việc sử dụng AI
└── CONTRIBUTIONS.md     # Đóng góp 
```

## 3. Hướng dẫn biên dịch, kiểm thử và tái lập thí nghiệm

### 3.1. Cài đặt môi trường
- Cài đặt MSYS2 và các gói biên dịch OpenMP:
  ```bash
  pacman -S mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-libgomp mingw-w64-ucrt-x86_64-libatomic
  ```
- Thêm `C:\msys64\ucrt64\bin` vào biến môi trường `PATH` (hoặc script `build.ps1` sẽ tự nạp).
- Cài thư viện Python để vẽ biểu đồ:
  ```powershell
  pip install pandas matplotlib
  ```

### 3.2. Biên dịch toàn bộ chương trình và bộ kiểm thử
```powershell
powershell -ExecutionPolicy Bypass -File scripts\build.ps1
```
Lệnh trên biên dịch với cờ `-O3 -fopenmp -std=c++17 -Wall -Wextra` ra 4 tệp thực thi trong `build/`: `dot_bench.exe`, `hist_bench.exe`, `test_dot.exe`, `test_hist.exe`.

### 3.3. Chạy kiểm thử đúng đắn (Unit Test & Stress Test)
```powershell
.\build\test_dot.exe
.\build\test_hist.exe
```

### 3.4. Sinh dữ liệu ảnh lớn, chạy benchmark và vẽ biểu đồ
```powershell
# (Tùy chọn) Sinh ảnh PGM lớn 8000x8000 (~64 MB) để đo tách biệt I/O và Compute
python scripts\generate_sample_pgm.py --large

# Chạy toàn bộ ma trận benchmark A1 và A2 (>= 5 lần/cấu hình, xuất CSV vào results/)
powershell -ExecutionPolicy Bypass -File scripts\run_bench_a1.ps1
powershell -ExecutionPolicy Bypass -File scripts\run_bench_a2.ps1

# Tính thống kê (Median, Min-Max, IQR, Std, Speedup, Efficiency, Cost) và xuất biểu đồ
python scripts\plot_results.py
```
Kết quả tổng hợp được lưu tại `results/summary_a1.csv`, `results/summary_a2.csv` và thư mục `results/figures/`.

## 4. Tài liệu tham khảo
- Bài giảng học phần Tính toán song song (MI4364)
- [alectois/Histogram-Parallel](https://github.com/alectois/Histogram-Parallel)
- [MulticoreComputing/OpenMP](https://github.com/MulticoreComputing/OpenMP) 
