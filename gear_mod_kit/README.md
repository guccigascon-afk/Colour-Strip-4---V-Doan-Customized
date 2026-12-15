# Gear Mod Kit

Phiên bản: file `VERSION` (nguồn duy nhất; `AGENTS.md` dòng 1 phải trùng, `gmk.py check` kiểm). Chưa đóng băng: chỉ đóng khi người dùng nói "đóng".

Làm plugin giống dream gear nhất khi không có hardware: mod một mạch donor có schematic theo bằng chứng về đích, dịch đúng netlist sang DSP, rút gọn CPU có kiểm. Cần Python 3 + numpy (scipy chỉ cho WAV).

## Dựng Project (một lần mỗi gear)

1. Project instructions: `Follow AGENTS.md`. Project docs: `AGENTS.md`, `DECISIONS.md` (từ `templates/`), thư mục kit (`VERSION`, `MANIFEST`, `tools/`).
2. Thêm: schematic, setup guide (điện áp test point), Parts List gốc của donor (chỉ để đối chiếu golden netlist), manual của gear đích, capture máy thật nếu có (Access Analog, NAT).
3. Điền mục `## Gate` trong `DECISIONS.md` khi có netlist.

## Mở mỗi chat bằng một dòng

| Gõ | Agent làm | Bạn làm |
|---|---|---|
| `ROLE: HW · Mở đầu · đích X, donor Y` | Golden netlist, gap map, sound brief, đích đo | Duyệt một lần |
| `ROLE: HW · <block>` | Tính tay → netlist mới → `gmk ac` trước/sau mod → `gmk ear`; transient chỉ cho phần phi tuyến | Duyệt chỉ khi đổi cấu trúc |
| `ROLE: DSP · 4a` | Dịch netlist (`net::`), FR DSP vs `gmk ac`, render | Nghe (ABX) |
| `ROLE: DSP · 4b` | Rút gọn CPU: trùng bit → dưới ngưỡng (`gmk ear --null`) → xin duyệt | Duyệt bậc "nghe ra" |

## Lệnh

```
python3 tools/gmk.py check [--decisions FILE]  # gate "xong": kit, netlist sha, audit, check_sync, bảng Yêu cầu. FAIL = chưa xong
python3 tools/gmk.py ac <net> --in A --out B --set SW1=HI,P1=0.5 [--close Q1:B-E] [--csv f.csv]   # FR từ netlist
python3 tools/gmk.py ear a.csv b.csv | a.wav b.wav [--null -90] | --thd a.wav b.wav             # xếp lệch theo ngưỡng tai
python3 tools/gen_consts.py <net> <out.h> --board MAIN --name R2   # header net:: từ netlist, không sửa tay
python3 tools/gmk.py selftest                  # kiểm kit sau khi sửa tool
```

`audit_netlist.py` và `check_sync.py` vẫn chạy riêng được; `gmk.py check` gọi chúng theo `## Gate`.

- Sổ: `--decisions FILE`, hoặc file `DECISIONS*.md` duy nhất trong thư mục Project (không có hoặc có từ hai file trở lên mà không chỉ định = FAIL, không đoán).
- `dsp:` trong Gate: `header[+sync_map][@BOARD]`. Thiếu `@BOARD` thì dùng `board:` của Gate.
- `check_sync` bỏ qua thân hàm và lambda (R3, C1, G... cục bộ không phải trị số gõ tay); namespace, struct và `{...}` khởi tạo mảng vẫn được quét.
- Mảng sinh bằng script riêng: bọc bằng `// gmk:off <lý do>` … `// gmk:on` (mỗi dấu một dòng riêng, bắt buộc có lý do). Gate in từng vùng (`SKIPPED lines a-b`) và tổng số dòng bị bỏ qua ở dòng kết quả; dấu thiếu lý do hoặc không đóng = FAIL.

## Migrate project cũ (v0.3.x / v0.4.0 → v0.4.1)

1. Thay thư mục kit (`VERSION`, `MANIFEST`, `tools/`) và `AGENTS.md` trong Project bằng bản mới; dòng 1 `AGENTS.md` phải khớp `VERSION`.
2. `python3 tools/gmk.py selftest` trong thư mục kit: phải PASS trước khi tin `check`.
3. Sổ có tên `DECISIONS_<gì đó>.md`: giữ tên, bỏ `--decisions` khi chỉ có một sổ; nhiều sổ thì luôn truyền `--decisions FILE`.
4. Sổ chưa có mục `## Gate`: thêm theo `templates/DECISIONS.md` (`netlist:`, `board:`, `dsp:`, `reports:`, `golden:`). Netlist nhiều board và header DSP mô hình board khác: ghi `@BOARD` cho từng header.
5. `python3 tools/gmk.py check --root <Project>` rồi đọc từng dòng FAIL:
   - `SHADOW`: trị số linh kiện gõ tay. Đổi sang `net::REF` (`gen_consts.py`), hoặc khai tên đó trong `sync_map.tsv` với biểu thức `-` kèm lý do (hằng fixture/fit không thuộc netlist), hoặc nếu là mảng do script riêng sinh thì bọc `gmk:off`.
   - `UNREADABLE declaration`: khai báo dạng `#define`, mảng hoặc kiểu mà tool không đọc; đổi sang `constexpr double NAME = số;`.
   - `AMBIGUOUS`: ref trùng giữa các board; thêm vào `sync_map.tsv` hoặc chỉ rõ `@BOARD`.
6. Kết quả `check` v0.4.x thường nhiều FAIL hơn v0.3.x (SHADOW, gang `P3`): đó là lỗi có từ trước mà bản cũ không thấy, không phải lỗi do migrate.

## Khi agent báo xong, bạn chỉ cần nhìn

- Khối `== gmk … check` ở đầu câu trả lời, dòng cuối `=> PASS`.
- Dòng `CHƯA LÀM / KHÁC YÊU CẦU` (nếu có).

Vướng gì ghi một dòng (chat nào, câu nào, hậu quả) vào `HANDOFF.md`; gom đến hết block rồi mới sửa kit. Sửa tool thì chạy `gmk.py selftest`, rồi `gmk.py version --write` để cập nhật `MANIFEST`, đổi `VERSION` và dòng 1 của `AGENTS.md`.

## File

| File | Dùng khi |
|---|---|
| `AGENTS.md` | Luật chung cho mọi gear |
| `templates/DECISIONS.md` | Sổ Project: Gate, netlist, đích đo, gap, block, CPU |
| `templates/GAPMAP.md` | Giai đoạn 2 |
| `templates/REPORT.md` | Báo cáo mỗi block, có bảng Thay đổi và Yêu cầu |
| `templates/sync_map.tsv` | Hằng DSP suy ra từ nhiều ref, hoặc không thuộc netlist (`-`) |
| `tools/gmk.py` | check, ac, ear, version, selftest |
| `tools/audit_netlist.py`, `gen_consts.py`, `check_sync.py` | Audit netlist, sinh header, kiểm netlist ↔ DSP (có SHADOW) |
