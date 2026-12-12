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

## 3. Hướng dẫn nhanh 
- Cài đặt MSYS2 và gói `mingw-w64-ucrt-x86_64-gcc`.
- Thêm `C:\msys64\ucrt64\bin` vào biến môi trường `PATH`.
- Chạy thử OpenMP:
  ```powershell
  C:\msys64\ucrt64\bin\g++.exe -O3 -fopenmp tests/hello_omp.cpp -o build/hello_omp.exe
  .\build\hello_omp.exe
  ```

## 4. Tài liệu tham khảo
- Bài giảng học phần Tính toán song song (MI4364)
- [alectois/Histogram-Parallel](https://github.com/alectois/Histogram-Parallel)
- [MulticoreComputing/OpenMP](https://github.com/MulticoreComputing/OpenMP) 
