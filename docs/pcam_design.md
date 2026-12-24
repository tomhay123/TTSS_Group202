# Thiết kế song song theo mô hình PCAM (Bài A1 & A2)

Tài liệu này trình bày quy trình phân tích và thiết kế song song bằng OpenMP theo 4 pha **PCAM** (**P**artitioning, **C**ommunication, **A**gglomeration, **M**apping) cho hai bài toán của nhóm.

---

## 1. Bài A1 — Tích vô hướng (Dot Product)

Tệp đối chiếu: `src/dot_product/dot_omp_reduction.cpp`.

Bài toán tính:

$$s = \sum_{i=0}^{N-1} a[i] \cdot b[i]$$

với hai mảng `double` đầu vào `a` và `b` cùng kích thước `N` (chương trình kiểm tra `a.size() != b.size()` và chuẩn hóa `num_threads <= 0` về `1`).

### 1.1. Phân tích 4 pha PCAM

| Pha PCAM | Thiết kế cho bài A1 |
| --- | --- |
| **Partitioning** (Phân rã) | Phân rã dữ liệu mức mịn: tách thành `N` tác vụ nhân độc lập $p_i = a[i] \cdot b[i]$ ($i = 0, \dots, N-1$) và pha cộng dồn toàn bộ các tích $p_i$ thành một giá trị vô hướng `sum`. |
| **Communication** (Giao tiếp) | Không có giao tiếp ngang giữa các phần tử khi tính $a[i] \cdot b[i]$. Giao tiếp chỉ xảy ra ở bước tổng hợp (mẫu **reduction** toàn cục phép cộng `+`) để gộp các tổng cục bộ về biến `sum`. |
| **Agglomeration** (Kết tụ) | Gộp các cặp phần tử liền kề thành từng khối lớn có kích thước $\approx N / P$ cho mỗi luồng nhằm giảm chi phí tạo/đồng bộ luồng và tận dụng truy cập bộ nhớ liên tiếp (spatial locality). Mỗi luồng cộng dồn vào bản sao cục bộ trước khi gộp một lần ở cuối vùng song song. |
| **Mapping** (Ánh xạ) | Dùng `#pragma omp parallel for num_threads(num_threads) schedule(static) reduction(+:sum)`. Vì khối lượng công việc trên mỗi phần tử đồng nhất, `schedule(static)` chia đều và tránh chi phí điều phối động. |

### 1.2. Cân bằng bộ nhớ & cường độ tính toán

Mỗi phần tử cần đọc 2 số `double` (`16 byte`) và thực hiện 2 phép toán dấu phẩy động (1 phép nhân + 1 phép cộng), nên cường độ tính toán chỉ là **`2 / 16 = 0.125 FLOP/byte`** — bài toán mang đặc tính **memory-bound** khi dữ liệu vượt khỏi bộ nhớ đệm CPU.

| Kích thước `N` | Dung lượng 2 mảng `double` (`a`, `b`) | Nhận xét cache / băng thông |
| ---: | ---: | --- |
| `10,000` | `160,000 B` (`0.16 MB`) | Rất nhỏ, chi phí khởi tạo luồng dễ lớn hơn thời gian tính |
| `1,000,000` | `16,000,000 B` (`16.00 MB`) | Gần cỡ bộ nhớ đệm L3 trên nhiều CPU |
| `20,000,000` | `320,000,000 B` (`320.00 MB`) | Vượt xa L3, phụ thuộc băng thông RAM |
| `100,000,000` | `1,600,000,000 B` (`1.60 GB`) | Đọc thuần từ RAM, dễ chạm trần băng thông bộ nhớ |

### 1.3. Lưu ý độ chính xác số học

Phép cộng số thực dấu phẩy động (`double`) không có tính kết hợp tuyệt đối, nên việc cộng theo cây/từng luồng ở bản song song có thể tạo sai lệch rất nhỏ so với bản tuần tự; chương trình kiểm chứng dựa trên sai số lai với ngưỡng `1e-9`.

---

## 2. Bài A2 — Histogram song song (Parallel Histogram)

Tệp đối chiếu chính: `src/histogram/hist_omp_atomic.cpp` và `src/histogram/hist_omp_par_reduce.cpp` (ngoài ra benchmark còn đối chiếu với các biến thể `omp_critical`, `omp_local_unpadded`, `omp_local_padded`, `omp_reduction`).

Bài toán nhận mảng `data` gồm `N` giá trị thuộc khoảng `[0, num_bins - 1]` và đếm tần suất xuất hiện của từng bin vào mảng `hist[0..num_bins-1]`. Cả hai cài đặt đều kiểm tra `num_bins == 0` và chuẩn hóa `num_threads <= 0` về `1`.

### 2.1. Phân tích 4 pha PCAM

| Pha PCAM | `hist_omp_atomic.cpp` | `hist_omp_par_reduce.cpp` |
| --- | --- | --- |
| **Partitioning** (Phân rã) | Phân rã dữ liệu theo từng phần tử `data[i]`, mỗi phần tử tăng thêm `1` vào `hist[data[i]]`. | Chia thành 2 pha: pha 1 đếm từng phần tử `data[i]` vào bảng đếm cục bộ của luồng; pha 2 gộp theo từng bin `b` trên `P` luồng. |
| **Communication** (Giao tiếp) | Cập nhật gián tiếp không biết trước vị trí ghi trên mảng `hist` dùng chung, bắt buộc dùng `#pragma omp atomic` để tránh race condition. | Pha 1 không có giao tiếp giữa các luồng (mỗi luồng ghi vùng nhớ riêng). Barrier ngầm cuối `#pragma omp for` đầu tiên đảm bảo pha 1 xong hẳn trước khi pha 2 đọc chéo qua các luồng để cộng dồn `hist[b]`. |
| **Agglomeration** (Kết tụ) | Gộp các phần tử liên tiếp bằng `schedule(static)`. Do ghi thẳng vào mảng chung, khi dữ liệu dồn vào ít bin (ví dụ `hotspot` hoặc `skewed`) sẽ phát sinh tranh chấp cache line nặng. | Mỗi luồng giữ một mảng cục bộ riêng căn lề 64 byte bằng `struct alignas(64) CacheLineBlock` (`8` phần tử `uint64_t` = `64 byte`). Công thức `blocks_per_thread = (bins + 7) / 8 + 1` chèn thêm `1` cache line đệm (`64 byte`) giữa hai luồng liên tiếp để triệt tiêu **false sharing**. |
| **Mapping** (Ánh xạ) | `#pragma omp parallel for num_threads(num_threads) schedule(static)` ánh xạ dải chỉ số `i` đều lên `P` luồng. | Pha 1 ánh xạ dải phần tử `i` lên `P` luồng theo `tid = omp_get_thread_num()`; pha 2 ánh xạ dải bin `b` (`0..bins-1`) lên `P` luồng để song song hóa phép reduction. |

### 2.2. Dung lượng vùng đệm căn lề 64 byte (`hist_omp_par_reduce.cpp`)

Mỗi `CacheLineBlock` chứa `8 × 8 = 64 byte` (vừa 1 cache line). Với **`8` luồng OpenMP**, tổng kích thước mảng `storage` thay đổi theo `num_bins` như sau:

| `num_bins` | `blocks_per_thread` | Bộ nhớ mỗi luồng (`B`) | Tổng bộ nhớ 8 luồng |
| ---: | ---: | ---: | ---: |
| `4` | `2` | `128 B` | `1,024 B` (`1.00 KiB`) |
| `16` | `3` | `192 B` | `1,536 B` (`1.50 KiB`) |
| `256` | `33` | `2,112 B` | `16,896 B` (`16.50 KiB`) |
| `4,096` | `513` | `32,832 B` | `262,656 B` (`256.50 KiB`) |
| `65,536` | `8,193` | `524,352 B` | `4,194,816 B` (`4.00 MiB`) |

Ở mốc `256` bins × `8` luồng, phần đệm cách ly giữa các luồng chỉ tốn thêm `512 B` (`8` cache line đệm) so với mảng liền kề không đệm (`16,384 B`). Tuy nhiên ở `65,536` bins, tổng vùng đệm tăng lên `4.00 MiB`, làm tăng áp lực lên bộ nhớ đệm L2/L3 ở pha đếm và pha gộp.

### 2.3. Ảnh hưởng của phân phối dữ liệu và lập lịch (`OMP_SCHEDULE`)

* **Phân phối dữ liệu (`uniform`, `normal`, `skewed`, `hotspot`):** `uniform` phân tán đều nên giảm đụng độ nguyên tử, trong khi `skewed` và đặc biệt là `hotspot` dồn phần lớn ghi vào một số ít bin, làm bản `omp_atomic` bị **cache-line bouncing** nghiêm trọng còn bản dùng bộ đệm cục bộ (`omp_par_reduce`) giữ thời gian ổn định hơn.
* **Lập lịch (`static`, `dynamic,4096`, `guided`):** vì chi phí xử lý mỗi phần tử `data[i]` là như nhau, `schedule(static)` thường hiệu quả nhất nhờ ít chi phí điều phối và locality tốt; `dynamic,4096` và `guided` được đưa vào benchmark để kiểm chứng thực nghiệm.