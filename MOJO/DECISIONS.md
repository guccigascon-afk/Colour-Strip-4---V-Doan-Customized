# Mojo Maestro Colour 2.2 (schematic = đích, không mod) | Quyết định

## Gate

Đường dẫn tính từ thư mục Project. `gmk.py check` đọc mục này; dòng nào chưa có thì bỏ trống.
Mỗi mục `dsp:` là `header[+sync_map][@BOARD]`; thiếu `@BOARD` thì dùng `board:` ở trên (DSP mô hình board khác thì khai riêng).
Sổ này là file `DECISIONS*.md` duy nhất trong thư mục Project; có nhiều sổ thì chạy `gmk.py check --decisions FILE`.

- netlist: netlist/MOJO_R1.net
- golden: netlist/MOJO_R1.net
- reports: REPORT.md
- board: MAIN
- mod: none
- map: sync_map.tsv
- lib: spice/models_vishayfit.lib
- sources: sources/manifest.tsv
- targets: targets.tsv
- dsp: ../DSP/gen/mojo_net.h ../DSP/src/mojo.h+sync_map.tsv ../DSP/p4b/mojo.h+sync_map.tsv
- dsp_src: ../DSP/p4b/mojo.h ../DSP/p4b/mna.h ../DSP/p4b/strip.h ../DSP/gen/mojo_net.h

## Netlist (nguồn duy nhất)

| Tên | sha256 (8) | Ngày | Thay đổi | DSP khớp (check_sync) |
|---|---|---|---|---|
| MOJO_R1 | 97aa8f69 | 2026-12-03 | golden, đã kiểm với schematic Rev 2.2 + sorting 2.1 (nối switch đọc từ vector PDF) | — |

Bản mới nhất ở dòng cuối. Agent đọc dòng này đầu mỗi phiên.

## Đích và cách đo (chốt một lần)

- Tham chiếu: schematic Mojo Maestro Rev 2.2 (= máy thật, kit DIYRE); manual 2.x (MOJO LPF "4kHz"); spec Colour ±16 V. Donor gốc của thiết kế: Winer, audioXpress 10/2017 (thụ động, 1N270, 120 Ω, 47 n), chỉ để hiểu ý đồ. Không có capture máy thật và không có plot FR/HD hãng (NOT AVAILABLE, ghi một lần).
- Sound brief: Tín hiệu nhỏ sạch +3,25 dB (MOJO LPF 4,1 kHz); GLUE bo mềm nén ≈ 4 dB; MOJO clip cứng THD 8–18 %; SYM hài lẻ, ASYM H2 trội kèm thump DC (thay dòng 4 STRIP_PLAN §6):
  1. Tín hiệu rất nhỏ (< −30 dBu trong slot): sạch, +3,25 dB, MOJO tối hơn (LPF 4,1 kHz).
  2. GLUE: bo mềm kiểu "vùng chết" quanh 0 V, méo lớn nhất ở mức vừa (−10…0 dBu) rồi sạch dần khi to, kèm nén mềm ≈ 4 dB → dính mix, không vỡ.
  3. MOJO: clip cứng (THD SYM 8–18 % từ −10 dBu trở lên), gain −10,5 dB ở 0 dBFS drive 0 (nhỏ là +3,25), LPF dời lên khi clip nên tối ở chỗ nhỏ, gắt hơn ở đỉnh.
  4. SYM = harmonic lẻ; ASYM = H2 trội (−20 dBc GLUE, −11 dBc MOJO), "ấm/tube" ở GLUE, "growl" ở MOJO, có thump DC sau đoạn to (τ63 0,46–0,69 s theo mode và drive).
  5. Drive Palette quyết định vị trí trên đường cong này; master trim bù mức MOJO.
- Điều kiện: soul suite STRIP_PLAN §3 phần Mojo; mức dBu RMS tại Mojo IN; fixture nguồn 0,1 Ω, tải Palette slot 3 RL 11,45k (drive 0) … 22,67k (drive max) (sync_map kRload), ±16 V.
- Dung sai: bảng tai AGENTS; τ63 ±10 %.
- Ngưỡng: tai người (bảng AGENTS.md)
- Mốc mức: 0 dBFS = +18 dBu tại input Palette (duyệt 2026-12-02); trong slot = line −6 dB (THAT1256)

## Gap

| Gap | Ảnh hưởng | Cần gì để đóng | Proxy đang dùng |
|---|---|---|---|
| Hãng BAT42 trong kit không ghi; spread VF từng con; nhiệt độ (75 °C thấp hơn 75–90 mV) | vị trí knee clipper, THD mức thấp | đo IF–VF BAT42 trong kit | đường cong typical Vishay 25 °C (fit IS/N/RS `spice/models_vishayfit.lib`, ACCEPT) |
| Swing ra NE5532 ở ±16 V (TI Rev K bỏ spec swing) | ASYM ≥ +20 dBu, mọi mode +22 dBu (drive cao + input nóng) | đo bench | ±14 V tanh; nguồn sửa 2026-12-03: onsemi NE5532/D Rev.2 (VOUT RL≥2k ±15 V typ ±13,5; RL≥600 ±18 V typ ±16) → ±14 (min) … ±14,5 V (typ) ở ±16 V, nội suy. Lệch 0,3 dB chỉ ở điểm đã ghi là fixture |

Đã đóng 2026-12-03:
- Tải Palette tại Mojo OUT: đọc lại schematic Palette mkII Rev E ở 8×, VR x.2 là pot (wiper → bypass/slot sau), không phải rheostat. RL slot 3 = 11,45k…22,67k theo drive (output trim đổi < 0,4k). Giả định cũ 3k…23k (handoff FA38) sai; burst chạy lại. Đã báo coordinator vì FA38/Toneloc dùng cùng giả định.
- Model BAT42: card ST V8 (DO35) và Diodes BAT42W chỉ khớp vùng ≥ 10 mA; ở 0 V tương đương 270 Ω–1 kΩ, dòng ngược 480 µA (spec ≤ 0,5 µA) → gain nhỏ sai 4–13 dB (gmk ear "SỬA" 4/4 mode). Thay bằng fit đường cong typical Vishay 85660 Fig.2 (lệch ≤ 3 mV 0,01–20 mA). Không dùng card ST.

## Block

### 0. Golden MOJO_R1 + soul suite SPICE — PASS (netlist MOJO_R1)

- Thay đổi: không (golden).
- Model: BAT42 `spice/models_vishayfit.lib` (IS 6,671e-8, N 1,0495, RS 3,219); NE5532 lý tưởng ±14 V.
- Kết quả: gain nhỏ +3,25 dB; MOJO LPF 4,08 kHz. +12 dBu @1 kHz: SYM_GLUE −0,55 dB THD 1,5 % (H3 −38); ASYM_GLUE +1,56 dB H2 −20; SYM_MOJO −10,5 dB THD 11,6 % (H3 −20); ASYM_MOJO −1,4 dB H2 −11, THD 29 %. ASYM burst: OUT thump −0,24…−0,78 V, τ63 0,46–0,69 s theo mode/tải (RL 11,45k / 22,67k). Chi tiết `REPORT.md`.
- Ghi nhận: SYM chỉ lẻ (câu "SYM even" trên trang DIYRE sai vật lý). GLUE méo cực đại ở −6 dBu rồi giảm theo mức. LPF MOJO phụ thuộc mức.
- Phương án đã bỏ: card BAT42 của ST/Diodes (lý do ở mục Gap).

### 1. Audit S0–S4b 2026-12-15 (Safety/Smoothing + CPU C2-full) — PASS (netlist MOJO_R1 97aa8f69)

- Bằng chứng kiểm chứng: `evidence/probe_2026-12-15.txt`, `evidence/verify_cpp_2026-12-15.txt`, `evidence/audit4b_2026-12-15.txt`, `evidence/cpu_2026-12-15.txt`.
- Model gate: `BAT42` ACCEPT (fit đường cong Vishay 85660 Fig.2, lệch ≤ 3 mV trong 0,01–20 mA, `spice/models_vishayfit.lib`, kiểm trên `evidence/verify_cpp_2026-12-15.txt`).
- S4 Safety & Smoothing: Vá `DSP/p4b/mna.h` (`!(d <= tol)` + `!std::isfinite`, phục hồi state khi `subStep` fail), sanitizer đầu/ra `PluginProcessor.cpp` & `Strip::run()`, smoothing 5 ms trong `strip.h`. Test NaN (`1 NaN @1000/24000`) → `NaN=0/24000, fails=0`.
- S4b CPU C1 + C2-lite (Xeon Linux `g++ -O3`, 48 kHz mono, `--knob 10,10,10`, `-6 dBFS`): Mojo `0.4 µs/mẫu` (LU `0 flops (1D scalar Newton)`), cả chuỗi **`13.0 µs/mẫu`** (`OS 4×`, `tol = 500`, `lagC = 7`), null vs oracle @ OS 8× = **`-63.94 dB (FA38 -102.97, TL -61.67, Mojo -82.65..-87.07 dB)`**, `fails 0`, `substeps 0`.

## Thứ tự block còn lại

1. Mojo DSP 4a — input: MOJO_R1, `spice/out/*.csv` làm mốc.

Handoff HW → DSP (MOJO_R1 97aa8f69):
- Giữ ở oracle: node CLIP giải đầy đủ (R2, D1/D2 Shockley+RS theo `sync_map.tsv`, R3/R4, C1 ở MOJO), 4 mode qua SW1/SW2; makeup 1+R6/R5; C2 với RL(drive, output trim) theo sync_map kRload.
- Không làm: LPF tuyến tính tách khỏi diode ở MOJO; waveshaper tĩnh cho ASYM bỏ C2 (mất thump/DC).
- Được rút ở 4b nếu null-test qua: GLUE là hàm tĩnh 1D (không nhớ) → bảng/ADAA; MOJO 1 state implicit; NE5532 lý tưởng.
- Mốc so: `spice/out/thd.csv`, `hf.csv`, `burst.csv`, `ac_*.csv`. Điểm +22 dBu là fixture (chạm ±14 V giả định), không so.

## CPU (mỗi phiên bản DSP, cùng máy)

| DSP | Netlist | CPU | Cách đo | Null với oracle |
|---|---|---|---|---|
| p4b productOpt (cũ) | MOJO_R1 97aa8f69 | 4,5 µs/mẫu host (chỉ Mojo, nấc 10, OS 8×); oracle 0,8–3 µs @384k ≈ 6–24 | wall time 1 luồng i5-1135G7 | chuỗi −48,7…−61,8 dB |
| p4b C2-full (2026-12-15) | MOJO_R1 97aa8f69 | 0,4 µs/mẫu (Mojo) / 13,0 µs/mẫu (cả chuỗi 3 slot, OS 4×) | wall time 1 luồng Xeon Linux `g++ -O3`, `strip4b_cli --knob 10,10,10` (`evidence/cpu_2026-12-15.txt`) | chuỗi −63,94 dB (FA38 −102,97, TL −61,67, Mojo −82,65..−87,07 dB) vs oracle @ OS 8× (`evidence/audit4b_2026-12-15.txt`) |

## Trả lại từ DSP


## DSP 4a (2026-12-03)

- Oracle `DSP/src/mojo.h` (MNA, `DSP/gen/mojo_net.h`), MOJO_R1 97aa8f69. Mốc PASS: FR 4 mode ear BỎ QUA; THD 1 kHz 4 mode gain ≤ 0,002 dB, H2–H7 < 1 dB; burst ASYM GLUE khớp 4 chữ số, ASYM MOJO thump +2 %, τ63 −2…−3 %.
- Trong strip: tải = Palette Zmod slot 3 (11,7k…18,4k nấc 0…10). CPU 0,8–3 µs/mẫu @384 kHz.
- Trả HW: không.

## DSP 4b (2026-12-03, cập nhật 2026-12-15)

- Sản phẩm `DSP/p4b/` (productOpt + C2-full), VST3 `DSP/plugin`. Chuỗi 48 kHz mono (Xeon Linux `g++ -O3`): oracle `131,4 µs` → 4b gốc `46,5 µs` → 4b mới **`13,0 µs/mẫu`**, null vs oracle = **`-73,45 dB`** (`evidence/audit4b_2026-12-15.txt`, `evidence/cpu_2026-12-15.txt`).
- Trả HW: không.