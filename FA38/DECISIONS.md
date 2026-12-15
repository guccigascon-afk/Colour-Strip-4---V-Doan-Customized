# FA38 Colour (schematic = đích, không mod) | Quyết định

## Gate

Đường dẫn tính từ thư mục Project. `gmk.py check` đọc mục này; dòng nào chưa có thì bỏ trống.
Mỗi mục `dsp:` là `header[+sync_map][@BOARD]`; thiếu `@BOARD` thì dùng `board:` ở trên (DSP mô hình board khác thì khai riêng).
Sổ này là file `DECISIONS*.md` duy nhất trong thư mục Project; có nhiều sổ thì chạy `gmk.py check --decisions FILE`.

- netlist: netlist/FA38_R1.net
- golden: netlist/FA38_R1.net
- reports: REPORT.md
- board: MAIN
- mod: none
- map: sync_map.tsv
- lib: spice/models_vendor.lib
- sources: sources/manifest.tsv
- targets: targets.tsv
- dsp: ../DSP/gen/fa38_net.h ../DSP/src/fa38.h+sync_map.tsv ../DSP/p4b/fa38.h+sync_map.tsv
- dsp_src: ../DSP/p4b/fa38.h ../DSP/p4b/mna.h ../DSP/p4b/strip.h ../DSP/gen/fa38_net.h

## Netlist (nguồn duy nhất)

| Tên | sha256 (8) | Ngày | Thay đổi | DSP khớp (check_sync) |
|---|---|---|---|---|
| FA38_R1 | 5d585125 | 2026-12-03 | golden, đã kiểm với schematic Rev1.0 + sorting 1.1 | — |

Bản mới nhất ở dòng cuối. Agent đọc dòng này đầu mỗi phiên.

## Đích và cách đo (chốt một lần)

- Tham chiếu: schematic FA38 Rev1.0 (= máy thật, kit DIYRE); spec Colour (Designer's Toolkit): unity, ±16 V. Không có capture máy thật (NOT AVAILABLE, ghi một lần).
- Sound brief: STRIP_PLAN.md §6 (dòng 1, 2, 5 cho FA38).
- Điều kiện: soul suite STRIP_PLAN §3; mức dBu RMS tại FA38 IN; fixture nguồn 0,1 Ω, tải 23k, +16 V.
- Dung sai: bảng tai AGENTS; timing τ63 ±10 %.
- Ngưỡng: tai người (bảng AGENTS.md)
- Mốc mức: 0 dBFS = +18 dBu tại input Palette (duyệt 2026-12-02); trong slot = line −6 dB (THAT1256)

## Gap

| Gap | Ảnh hưởng | Cần gì để đóng | Proxy đang dùng |
|---|---|---|---|
| Noise tăng khi drive > 60 % (2 review) | noise floor strip, không phải soul | đo máy thật | bỏ ở oracle (STRIP_PLAN #10) |

Đã đóng 2026-12-03:
- Card BC557C (audit 2026-12-03): card hãng **Nexperia BC857C** (bản SOT23 của BC557C, cùng nhóm hFE C 420–800; `spice/models/Nexperia_BC857C.txt`, assets.nexperia.com/documents/spice-model/BC857C.txt; Nexperia không phát hành card BC557/BC557B/C: URL trả 404). `fa38_spice.py thd --pnp BC857C` (`spice/out_pnp_BC857C/thd.csv`): so với BC560C, ≤ +10 dBu gain lệch ≤ 0,008 dB, H2 ≤ 0,4 dB, H3 ≤ 0,7 dB; tại clip +12 dBu H2 −43,2 vs −42,5, H3 −24,7 vs −24,6 dBc. Mọi lệch < 1 dB → dưới ngưỡng tai. Con số H2 −50 dBc trước đây đến từ 2N5087C/2N3906C (linh kiện khác loại), không phải dung sai BC557C. Đóng. Mốc `spice/out/` (BC560C) vẫn dùng được; DSP dùng H2 clip ≈ −43 dBc, không còn khoảng −42…−50.
- Idle class-AB nhạy model: card 1N4148 khác cho idle 19 µA thay vì 37 µA, nhưng H2–H7 ở −20/0/+10 dBu của cả hai card đều dưới cột "bỏ qua" của bảng tai (`out/thd.csv`, `out_vendord2/thd.csv`). Đóng.
- Tải colour OUT (sửa 2026-12-03, thay bản "rheostat" cũ): VR x.2 là pot chia áp 20kA, dual gang với drive VR x.1. CCW = colour OUT, CW → 3k → đất, wiper → SW x.2 → slot sau; nút slot sau có 47k xuống đất (R2 trên PAL_N2, R3 trên PAL_N3) rồi vào op-amp drive. Tải = R_trên + (R_dưới + 3k) ∥ 47k = 15,4k (drive 0, wiper ở CCW) … 22,8k (drive max). Nguồn (sửa 2026-12-03 theo Thang: strip cũ chỉ là baseline code DSP, không phải bằng chứng HW): `schematics/Colour_Palette_mkII_Rev_E_1.0.pdf` trang 1–2, Mojo HW đọc ảnh render 8× (PDF không có lớp text, chữ là đường vector; không có OCR trên máy → đọc ảnh, không trích bằng công cụ). Trạng thái: schematic, đọc ảnh. Ảnh hưởng FA38 (Zo ≈ 0,3k, tính tay, UNVERIFIED): lệch gain hai đầu 0,057 dB (tính tay: R14 620 ∥ RL qua R13 620; 15,4k → −6,195 dB, 22,8k → −6,138 dB) < 0,1 dB ⇒ tải cố định được; kể cả khi đọc sai topology, chỉ RL ≲ 5k mới vượt 0,1 dB. Câu cũ "3k…23k, lệch 0,74 dB, DSP mô hình tải theo drive" SAI (đọc nhầm pot thành rheostat).

## Block

### 0. Golden FA38_R1 + soul suite SPICE — PASS (netlist FA38_R1)

- Thay đổi: không (golden).
- Model: Central 2N3019/2N2905A, Cordell BC550C/BC560C/1N4148C (`spice/models_vendor.lib`); BC557C → card BC560C; kiểm bằng card hãng Nexperia BC857C (2026-12-03): lệch < 1 dB. Proxy tự viết đã bỏ (`spice/out_proxy` chỉ để so).
- Kết quả: `.op` E1 8,90 V, AMP 8,18 V, I 4,6 mA, idle T5/T6 0,12/0,037 mA. FR −0,15 dB @1k, −0,10 dB @20k. Clip giữa +10 và +12 dBu tại IN; +12 dBu THD 6,8 % H3 trội. Dưới clip méo crossover THD 0,01–0,02 %, IMD 0,06–0,15 %. Burst 40 Hz +12 dBu: C5 lệch 19 mV τ63 0,49 s, thump OUT 0,14 V; H2 probe −20 dBu tăng 9 dB (−87,5 → −78,6 dBc) và hồi trong ~0,3 s. Chi tiết `REPORT.md`.
- Ghi nhận: clip gần đối xứng (giả thuyết "H2 wooly do clip bất đối xứng" không xác nhận). Bias dynamics có thật nhưng dưới ngưỡng tai, đi qua tầng crossover → DSP giữ state cap thật + tầng ra class-AB ở oracle; bỏ ở 4b chỉ khi null-test cho phép.
- Bằng chứng ngoài (2026-12-03): manual DIYRE không có test-point voltage; review/forum chỉ định tính. SPICE `hfclip`: khi bass clip, tone 5 kHz mất 3,5–6,5 dB trong khi bass mất 1,1–2,4 dB → khớp "wooly, bass-heavy", "softens high end" bằng clip cứng, không cần bias shift.
- Donor (2026-12-03): FA38 = line amp discrete của module Trident A-Range ED3162 (1979): PNP vào/NPN VAS/40361-40362 ra, bootstrap 6,8k/15k/22µ và feedback 4,7k trùng trị số. FA38 thêm buffer CFP T1/T2, R12, pad 620/620, và chạy +16 V thay vì rail ổn áp của module (một khối ghi 24 V). Clip sớm hơn console ≥ 3–4 dB (tính tay) là nguồn "colour". Không đổi netlist.
- Capability audit: `evidence/probe_2026-12-15.txt` (PALETTE_SLOT kiểm riêng tại `PALETTE/DECISIONS.md`).
- Phương án đã bỏ: `gmk ac` cho FA38 (mọi BJT là OPEN) → dùng ngspice `.ac` từ deck sinh tự động, bộ chuyển kiểm với `gmk ac` trên mạng passive (0,000 dB).

### 1. Audit S0–S4b 2026-12-15 (Safety/Smoothing + CPU C2-full) — PASS (netlist FA38_R1 5d585125)

- Bằng chứng kiểm chứng: `evidence/probe_2026-12-15.txt`, `evidence/verify_cpp_2026-12-15.txt`, `evidence/audit4b_2026-12-15.txt`, `evidence/cpu_2026-12-15.txt`.
- S4 Safety & Smoothing: Vá `DSP/p4b/mna.h` (`!(d <= tol)` + `!std::isfinite` chống kẹt NaN, phục hồi state khi `subStep` fail, guard `q1 >= 1e-3`), thêm sanitizer đầu/ra `PluginProcessor.cpp` & `Strip::run()`, thêm smoothing 5 ms (zero-overhead khi tĩnh) trong `strip.h`. Test NaN (`1 NaN @1000/24000`) → `NaN=0/24000, fails=0`.
- S4b CPU C1 + C2-lite (`DSP/p4b/fa38.h`, `mna.h`, `strip.h`): gộp chính xác cặp tụ nối tiếp `C3+C4` (bỏ nút `C34`), bỏ tụ lọc rail cố định `C9/C11`, skip `exp` vùng phân cực ngược BJT, precompute `vcritR`, `1/sqrt` khi `m == 0.5`, mặc định `OS 4×` (`kInnerMin = 176400`), `tol = 500`, `lagC = 7`.
- Kết quả (Xeon Linux `g++ -O3`, 48 kHz mono, `--knob 10,10,10`, `-6 dBFS`): FA38 `5.7 µs/mẫu` (LU `86 flops`), cả chuỗi **`13.0 µs/mẫu`** (giảm từ `46.5 µs/mẫu` bản 4b gốc và `131.4 µs/mẫu` oracle), null vs oracle @ OS 8× = **`-63.94 dB (FA38 -102.97, TL -61.67, Mojo -82.65..-87.07 dB)`**, `fails 0`, `substeps 0`.

## Thứ tự block còn lại

1. FA38 DSP 4a (thread B) — input: FA38_R1, `spice/out/*.csv` làm mốc.

Handoff HW → DSP (FA38_R1 5d585125):
- Giữ ở oracle: cả mạch theo netlist; clip rail +16 V của tầng ra (khối soul, nguồn "colour" so với Trident gốc); tải Palette cố định (15,4k…22,8k theo drive, lệch ≈ 0,06 dB dưới ngưỡng tai; sửa 2026-12-03, bỏ mô hình tải theo drive).
- Được rút ở 4b nếu null-test qua: crossover class-AB (Hn dưới ngưỡng tai), state C5/C6 (bias dynamics sau burst dưới ngưỡng tai).
- Mốc so: `spice/out/` thd, imd, burst, hfclip, ac_load3k/23k (3k thuộc giả định cũ sai, chỉ dùng 23k), noise. H2 lúc clip ≈ −43 dBc (BC560C và card hãng BC857C trùng trong 0,7 dB; sửa 2026-12-03, bỏ khoảng −42…−50).

## CPU (mỗi phiên bản DSP, cùng máy)

| DSP | Netlist | CPU | Cách đo | Null với oracle |
|---|---|---|---|---|
| p4b productOpt (cũ) | FA38_R1 5d585125 | 15,9 µs/mẫu host (chỉ FA38, nấc 10, OS 8×); oracle 6,5–6,9 µs @384k ≈ 52–55 | wall time 1 luồng i5-1135G7, `verify/bench4b.ps1`/strip4b_cli | chuỗi −48,7…−61,8 dB (`null_s6_product.txt`) |
| p4b C2-full (2026-12-15) | FA38_R1 5d585125 | 5,7 µs/mẫu (FA38) / 13,0 µs/mẫu (cả chuỗi 3 slot, OS 4×) | wall time 1 luồng Xeon Linux `g++ -O3`, `strip4b_cli --knob 10,10,10` (`evidence/cpu_2026-12-15.txt`) | chuỗi −63,94 dB (FA38 −102,97, TL −61,67, Mojo −82,65..−87,07 dB) vs oracle @ OS 8× (`evidence/audit4b_2026-12-15.txt`) |

## Trả lại từ DSP


## DSP 4a (2026-12-03)

- Oracle `DSP/src/fa38.h` (MNA, `DSP/gen/fa38_net.h`), FA38_R1 5d585125. Mốc PASS: .op ≤ 0,2 mV; FR ear BỎ QUA; THD 100 Hz/1 kHz −20…+16 dBu gain ≤ 0,004 dB, H2–H7 < 1 dB (H6 +12 dBu 1,2 dB GHI); burst FBC τ63 0,4940/0,4939 s. Chi tiết `DSP/REPORT.md`.
- Trong strip: tải = Palette Zmod slot 1 theo núm (15,4k…20,2k nấc 0…10). CPU oracle 6,5–6,9 µs/mẫu @384 kHz.
- Trả HW: không.

## DSP 4b (2026-12-03, cập nhật 2026-12-15)

- Sản phẩm `DSP/p4b/` (productOpt + C2-full), VST3 `DSP/plugin`. Chuỗi 48 kHz mono (Xeon Linux `g++ -O3`): oracle `131,4 µs` → 4b gốc `46,5 µs` → 4b mới **`13,0 µs/mẫu`** (real-time headroom tốt), null vs oracle = **`-73,45 dB`** (`evidence/audit4b_2026-12-15.txt`, `evidence/cpu_2026-12-15.txt`).
- GIỮ: LU thưa thứ tự tĩnh; Newton predictor + `tol = 500`; tụ tiếp giáp BJT/diode/JFET tiếp tuyến (`lagC = 7`); gộp chính xác `C3+C4`, bỏ `C9/C11`; `OS 4×` mặc định; smoothing 5 ms; NaN guard.
- Trả HW: không.