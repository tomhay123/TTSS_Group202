# Thuật toán Song song theo Quy trình PCAM
## 1. Tính tích vô hướng của 2 vectơ 

**Bài toán:** Cho 2 vectơ số thực `double` độ dài $N$: $A = (a_0, a_1, \dots, a_{N-1})$ và $B = (b_0, b_1, \dots, b_{N-1})$. Tính tổng:
$$S = \sum_{i=0}^{N-1} a_i \cdot b_i$$

### Bước 1: Partitioning
- Tạo $N$ tác vụ độc lập $T_0, T_1, \dots, T_{N-1}$, trong đó tác vụ $T_i$ chỉ đọc đúng 2 phần tử $a[i], b[i]$ và tính tích cục bộ $p_i = a[i] \times b[i]$.
- Các phép nhân $a[i] \times b[i]$ hoàn toàn độc lập với nhau, không có phụ thuộc dữ liệu giữa các chỉ số $i$.

### Bước 2: Communication 
- Sau khi có $N$ tích cục bộ $p_i$, cần cộng dồn toàn bộ về một giá trị tổng duy nhất $S$.
- **Mô hình giao tiếp:** Phép gom tập thể (**Global Reduction** với toán tử `+`).
- **Điểm cần tránh:** Nếu mọi tác vụ cùng cộng trực tiếp vào một biến chung `sum` (dùng `atomic` hoặc `critical`), sẽ phát sinh tranh chấp ghi cực lớn (tuần tự hóa toàn bộ quá trình). Giải pháp là dùng cây cộng gộp (reduction) hoặc tổng cục bộ riêng cho từng nhóm.

### Bước 3: Agglomeration 
- Với $N$ lớn (hàng chục đến hàng trăm triệu phần tử), tạo $N$ luồng riêng là bất khả thi do chi phí tạo/quản lý luồng quá lớn.
- **Chiến lược gộp:** Gộp $N$ tác vụ nhỏ thành $P$ khối liên tiếp (tương ứng $P$ luồng OpenMP), mỗi khối xử lý khoảng $\approx N / P$ phần tử liền kề (`schedule(static)`).
- **Lợi ích:**
  - Mỗi luồng cộng dồn tuần tự trên 1 biến cục bộ `local_sum` nằm trên thanh ghi CPU (không giao tiếp trong suốt vòng lặp).
  - Truy cập bộ nhớ liên tiếp tận dụng tối đa **spatial locality** (cache prefetch của CPU).
  - Sau khi duyệt xong khối của mình, chỉ còn đúng $P$ giá trị `local_sum` cần cộng gộp ở bước cuối (giảm giao tiếp từ $O(N)$ xuống $O(P)$).
- **Lưu ý tránh False Sharing:** Nếu lưu $P$ tổng cục bộ vào mảng `partial[tid]`, cần đệm căn lề 64 byte (1 cache line) để các luồng không vô tình ghi đè cùng cache line.

### Bước 4: Mapping 
- Ánh xạ $P$ khối tác vụ lên $P$ luồng OpenMP trên CPU đa lõi (`omp_set_num_threads(P)`), thử nghiệm với $P \in \{1, 2, 4, 6, 8\}$ trên CPU 4 lõi vật lý / 8 luồng logic (Intel Core i5-1145G7).
- Vì khối lượng tính toán ở mỗi phần tử hoàn toàn giống nhau (1 phép nhân + 1 phép cộng), ánh xạ tĩnh (`schedule(static)`) đảm bảo cân bằng tải đều mà không tốn chi phí điều phối động.
- Không vượt quá số luồng phần cứng ($P \le 8$) để tránh quá tải chuyển ngữ cảnh (oversubscription).

---

## 2. Histogram song song cho dữ liệu lớn
