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