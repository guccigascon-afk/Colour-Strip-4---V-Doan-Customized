# <Donor> → <Gear đích> | Quyết định

## Gate

Đường dẫn tính từ thư mục Project. `gmk.py check` đọc mục này; dòng nào chưa có thì bỏ trống.
Mỗi mục `dsp:` là `header[+sync_map][@BOARD]`; thiếu `@BOARD` thì dùng `board:` ở trên (DSP mô hình board khác thì khai riêng).
Sổ này là file `DECISIONS*.md` duy nhất trong thư mục Project; có nhiều sổ thì chạy `gmk.py check --decisions FILE`.

- netlist: <netlist/MÁY_R2.net>
- golden: <netlist/MÁY_R1.net, bản đã chốt trước đó>
- reports: <REPORT_BLOCK.md ..., mọi report từ bản golden>
- board: <MAIN>
- dsp: <Source/net_consts.h> <Source/ModelData.h+sync_map.tsv@BOARD>

## Netlist (nguồn duy nhất)

| Tên | sha256 (8) | Ngày | Thay đổi | DSP khớp (check_sync) |
|---|---|---|---|---|
| <golden> | <…> | <…> | golden, đã kiểm với schematic | — |

Bản mới nhất ở dòng cuối. Agent đọc dòng này đầu mỗi phiên.

## Đích và cách đo (chốt một lần)

- Tham chiếu: <manual, bản, trang; bảng spec hay plot>
- Sound brief: <5 dòng, máy phải làm gì với âm nhạc>
- Điều kiện: <mức vào, các núm ở vị trí nào>
- Dung sai: <gain ±… dB, …>
- Ngưỡng: tai người (bảng AGENTS.md), ghi chỗ đổi nếu có
- Mốc mức của donor: <tài liệu hiệu chỉnh, test point, trị số>

## Gap

| Gap | Ảnh hưởng | Cần gì để đóng | Proxy đang dùng |
|---|---|---|---|
| <linh kiện/thông số> | <block> | <số đo, datasheet> | <giả định> |

## Block

### <n>. <Tên block> — <PASS / FAIL / GAP> (netlist <tên>)

- Thay đổi: <ref cũ → mới>
- Kết quả: <số chính theo tiêu chí>
- Ghi nhận / NOT RUN: <…>
- Phương án đã bỏ: <phiên bản, lý do một dòng>

## Thứ tự block còn lại

1. <block> — <móc; bị chặn bởi gap nào>

## CPU (mỗi phiên bản DSP, cùng máy)

| DSP | Netlist | CPU | Cách đo | Null với oracle |
|---|---|---|---|---|
| <0.x.y> | <tên> | <% hoặc M lệnh> | <callgrind / thread time> | <bit-identical / dBFS> |

## Trả lại từ DSP

- <ngày> · <block> · <hành vi nghe hoặc sai lệch truy về mạch>
