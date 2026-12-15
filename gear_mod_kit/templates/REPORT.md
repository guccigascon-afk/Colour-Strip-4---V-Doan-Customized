# <Donor> → <Gear đích> | Block <n> <Tên> | netlist <tên> <sha256 8 ký tự>

Netlist trước: <tên, sha>. Tool: `gmk.py ac` / ngspice <bản>. Tiêu chí ghi trước khi chạy.

## Thay đổi

| Ref | Cũ → mới | Node | Lý do / nguồn |
|---|---|---|---|
| <ref> | <cũ> → <mới> | <node A ↔ node B> | <tính tay, tài liệu> |

## Kết quả

Điều kiện: <tần số, mức, núm, mode, proxy cho gap>.

| Tiêu chí (ghi trước) | Đo | Trạng thái |
|---|---|---|
| <tiêu chí> | <số> | PASS / FAIL |

Audit netlist: <PASS / FAIL, lệnh>. Ghi nhận: <ngoài tiêu chí>. NOT RUN / NOT AVAILABLE: <…>.

## Yêu cầu

Mỗi ý của yêu cầu gốc một dòng. `gmk.py check` FAIL khi thiếu bằng chứng hoặc trạng thái.

| Yêu cầu | Bằng chứng | Trạng thái |
|---|---|---|
| <ý 1> | <file, số, lệnh> | <PASS / FAIL / NOT RUN / NOT AVAILABLE> |

## Tái chạy

<lệnh, thư mục, file kết quả>.
