# AUDIT_START — đọc file này trước

**Branch cần kiểm: `dk-rewrite-2026-12-15`** (so với `vcolour4.0.1`). Hai branch còn lại không cần đọc:
- `main`: nền gmk 0.16.10, bỏ qua.
- `vcolour4.0.1`: baseline (Toneloc/FA38 bản MNA). Dùng làm chuẩn so sánh, không audit lại.

**Phạm vi thay đổi = đúng 3 file + thư mục harness** (xem tab *Files changed* của PR, hoặc `git diff origin/vcolour4.0.1 --stat`):
`DSP/p4b/dkr.h` (mới), `DSP/p4b/toneloc.h`, `DSP/p4b/fa38.h`, `DSP/verify/dk_rewrite/*`. Mọi thứ khác (kit, mojo, palette, strip, DECISIONS, evidence) KHÔNG đổi — và vẫn mô tả bản cũ.

**Thứ tự đọc**
1. `DSP/verify/dk_rewrite/HANDOFF.md` — số đo, việc chưa kiểm, đòn đối kháng cần thử (mục 5).
2. `bash DSP/verify/dk_rewrite/setup.sh /tmp/dkaudit && cd /tmp/dkaudit/r && ./verify_all.sh` — tự chạy lại mọi số (không ghi vào repo, ~10 phút).
3. Chạy các đòn ở HANDOFF mục 5 trên bản sao mới; chạy `gmk check`, `check --release`, `selftest` (kit tại `gearmodkit/`).

**Quy tắc**: số trong HANDOFF là tuyên bố của tác giả, phải tự chạy lại. Không sửa repo, không merge, không relabel PASS; chỉ báo lỗi đã tự tái hiện.
