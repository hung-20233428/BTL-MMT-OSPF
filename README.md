# Khởi động bài tập lớn OSPF bằng C11

Bản đầu mô phỏng **vòng 0** của một area. Chương trình đọc topology, tạo một LSA cho mỗi router rồi lưu LSA đó vào LSDB riêng của router phát. Nhóm dùng trạng thái ban đầu này để phát triển flooding và SPF. Giả định mỗi link đang hoạt động đã có adjacency hai chiều.

## Chạy lần đầu trên Linux hoặc WSL

Mở terminal trong thư mục chứa Makefile. Máy cần GCC, Make và shell POSIX. Đã kiểm tra với GCC 14.2.0 và GNU Make 4.4.1.

```sh
make
./ospf_sim configs/topology_base.txt
make test
```

Với file mạng mẫu, tìm dòng sau trong kết quả.

```text
R3 | seq=1 | links: R1(5) R2(1) R4(2) R5(5) | LSDB=1/5
```

R3 đang quảng bá thông tin về bốn link trực tiếp. Số trong ngoặc là cost. Cả bốn link nằm trong **một** LSA do R3 phát, có số phiên bản 1. LSDB=1/5 nghĩa là R3 hiện biết LSA của một trong năm router. Để xem ví dụ nhỏ hơn, chạy `./ospf_sim configs/chain3.txt`.

## Lần theo mã nguồn

1. Mở `include/ospf.h`. `Topology` mô tả mạng vật lý, `Lsa` lưu bản chụp các link cục bộ của một router và `Lsdb` lưu một LSA mới nhất cho mỗi router phát. ID router bắt đầu từ 1, vị trí 0 được để trống.
2. Đọc `src/main.c` từ hàm `main`. Mở file cấu hình bằng `topology_load`, sau đó với từng router lần lượt gọi `lsa_originate` và `lsdb_install`. Mảng `databases[id]` là LSDB riêng của router có ID đó.
3. Mở `src/topology.c` để xem một dòng cấu hình tạo hai chiều của cùng một link. Mở `src/lsa.c` để xem vì sao một LSA cũ hoặc trùng phiên bản bị bỏ qua. Hàm cài LSA có thể dùng lại khi router nhận LSA từ láng giềng.
4. Mở `tests/test_lsa.c` và `tests/check_round0.sh`. Bộ kiểm thử kiểm tra kết quả vòng 0, bản sao LSA, phiên bản cũ/trùng, LSDB riêng và các file đầu vào sai. Chạy lại bằng `make test`.

## File cấu hình

Dòng đầu là `N M` với N router và M link. Mỗi dòng tiếp theo chứa `u v cost`. Mỗi link xuất hiện một lần và có cùng cost ở hai hướng. File văn bản có thể có dòng trống. Giới hạn ban đầu là 32 router và cost từ 1 đến 4294967295. Trường `up` trong `Link` giúp mô phỏng ngắt link mà vẫn giữ được cost cấu hình. Các cấu hình quá giới hạn, link tự nối, link lặp, cost 0 và số dòng link sai sẽ báo lỗi.

## Việc đầu tiên của từng bạn

| Thành viên | Phần bắt đầu | Dấu hiệu đã ghép đúng |
|---|---|---|
| Hùng | Đọc luồng vòng 0 trong main.c và thống nhất ospf.h cùng nhóm. Khi Cường giao flooding, thêm vòng lặp nhận/chuyển LSA rồi gọi SPF ở các router có LSDB đổi. | Chạy được mạng chuỗi từ cùng Makefile, in được LSDB qua từng vòng. |
| Trung | Kiểm tra bộ đọc trong topology.c. Bổ sung hàm đổi trạng thái/cost cho cả hai hướng và một topology có hơn 5 router. | Ngắt R3–R4 làm cả hai đầu thấy link down, các link khác giữ nguyên. |
| Cường | Dùng lại lsa_originate và lsdb_install. Tạo src/flooding.c với danh sách bản tin đến trong vòng hiện tại và danh sách cho vòng kế tiếp. | Lọc theo LSA của R1 trên mạng chuỗi. R2 nhận ở vòng 1, R3 nhận ở vòng 2. |
| Dũng | Tạo src/spf.c. Có thể dựng LSDB mẫu cho test bằng cách tạo rồi cài 5 LSA vào một LSDB dành riêng cho test. Hàm SPF nhận LSDB của router nguồn, ID nguồn và N. | Từ R1 đến R5 trong mạng gốc, bảng tuyến có next-hop R2 và tổng cost 6. |
| Khánh | Chốt với Cường chỗ đếm mỗi lượt gửi. Tạo src/events.c và src/metrics.c. Tách bộ đếm khởi tạo với bộ đếm sau sự kiện. | Theo riêng một LSA của R1 trên chuỗi, đối chiếu được hai lượt gửi với hai dòng log chuyển tiếp. |

Makefile tự đưa các file `.c` mới trong `src/` vào chương trình. Đặt hàm main dành cho kiểm thử vào `tests/` để chương trình chính chỉ có một hàm main.

## Mốc kiểm tra sau khi ghép flooding và SPF

Chạy riêng từng kịch bản từ mạng gốc. Các số dưới đây là đáp án đối chiếu cho giai đoạn tiếp theo. Bản vòng 0 hiện chỉ in LSA và mức độ đầy đủ của LSDB.

| Kịch bản | Next-hop từ R1 đến R5 | Tổng cost dự kiến |
|---|---|---|
| Mạng gốc | R2 | 6 |
| Ngắt R3–R4 sau hội tụ | R2 | 7 |
| Giảm cost R1–R3 từ 5 xuống 1 sau hội tụ | R3 | 4 |

Ở kịch bản ngắt link, kiểm tra thêm bảng R2. Next-hop của R2 đến R5 phải đổi từ R3 sang R4.
