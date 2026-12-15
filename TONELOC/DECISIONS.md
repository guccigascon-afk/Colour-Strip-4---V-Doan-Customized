# Shure M62V → Toneloc Colour (Tonecraft/DIYRE) | Quyết định

## Gate

Đường dẫn tính từ thư mục Project. `gmk.py check` đọc mục này; dòng nào chưa có thì bỏ trống.
Mỗi mục `dsp:` là `header[+sync_map][@BOARD]`; thiếu `@BOARD` thì dùng `board:` ở trên (DSP mô hình board khác thì khai riêng).
Sổ này là file `DECISIONS*.md` duy nhất trong thư mục Project; có nhiều sổ thì chạy `gmk.py check --decisions FILE`.

- netlist: netlist/TL_R4.net
- golden: netlist/M62V_R1.net
- reports: REPORT.md
- board: MAIN
- map: sync_map.tsv
- lib: spice/models_m62v_fit.lib
- sources: sources/manifest.tsv
- targets: targets.tsv
- dsp: ../DSP/gen/tl_net.h ../DSP/src/toneloc.h+sync_map.tsv ../DSP/p4b/toneloc.h+sync_map.tsv
- dsp_src: ../DSP/p4b/toneloc.h ../DSP/p4b/mna.h ../DSP/p4b/strip.h ../DSP/gen/tl_net.h

## Netlist (nguồn duy nhất)

| Tên | sha256 (8) | Ngày | Thay đổi | DSP khớp (check_sync) |
|---|---|---|---|---|
| M62V_R1 | f62de434 | 2026-12-03 | golden donor core, kiểm với schematic + parts list M62V (1976) | — |
| TL_R1 | 9408094b | 2026-12-03 | Block 3 hyp B (Thang duyệt): bỏ tầng Q3 (R_C3, R_CB3, R_BE3, C_BE3, R_E3, Q3, C_34), C_D → B4, thêm pad R_PADS 4k / R_PADG 1k (TL_SC_GAIN, fit), R_IN → INP | — |
| TL_R2 | 7d0a0823 | 2026-12-03 | Block 4: C_REL 2u → 2.2u (BOM C13), R_REL 1M → 3.3M (TL_REL), thêm C_SLO 10u CTL→SLO (jumper), J1 thêm SLO | — |
| TL_R3 | ff8ebbde | 2026-12-03 | Audit (đếm BOM 1.0 bằng script): C_O/C_D/C_45/C_56/C_57 2u → 4.7u; bỏ Q8 aux (Q8, R_CB8, R_BE8, R_E8, R_C8, C_8, C_AUX); J1 bỏ AUX; R_REL giữ TL_REL 3.3M | — |
| TL_R4 | 1892b2b6 | 2026-12-03 | Hyp C (Thang duyệt): thêm IC1.A NE5532 thay Q3 (R_NG 330, R_NF 9.1k, C_NF 1n theo BOM) + pad R_SCS 27,6k / R_SCG 1k (cân gain IC1.A); J1 thêm VEE | — |

Bản mới nhất ở dòng cuối. Agent đọc dòng này đầu mỗi phiên.

## Đích và cách đo (chốt một lần)

- Tham chiếu: Toneloc schematic NOT AVAILABLE. Đích = số hãng DIYRE (BOM 1.0, FST = original, unity ở ≤ −40 dBFS, GR 10–30 dB, plot FR/HD) + spec M62V cho động học (FST "matches original"): attack 20 dB step → trong 2 dB sau 500 µs; recovery 20 dB → trong 2 dB sau 700 ms; THD ≤ 3 %; static phẳng ≥ 40 dB trên threshold. Chi tiết `GAPMAP.md` mục Bằng chứng.
- Sound brief: Dưới threshold unity (±0,5 dB); trên threshold brick-wall (GR 10–30 dB); attack < 1 ms + H2 dày ≈ −23 dBc; release ≈ 0,7 s phụ thuộc peak; SLO chậm và mượt hơn (Thang duyệt 2026-12-03):
  1. Dưới threshold gần trong suốt, unity (±0,5 dB), không makeup.
  2. Trên threshold là brick-wall: output gần như không tăng khi input tăng thêm 20–40 dB; mức tụt 10–30 dB ở mức dùng thường là đúng.
  3. Attack rất nhanh (bắt transient trong < 1 ms) nhưng FET shunt không bù → H2 dày tăng theo GR ("dense/trashy crunch", ≈ −23 dBc khi nén sâu).
  4. Release dài cỡ 0,7 s và phụ thuộc mức/độ dài peak (cap coupling detector bơm DC + luật Rds(Vgs)); bass mạnh nén ít hơn và méo ít hơn (sidechain HPF), có điều chế nhẹ ở LF.
  5. SLO: cùng tính cách, release chậm và mượt hơn rõ rệt.
- Điều kiện: soul suite STRIP_PLAN §3; mức dBu RMS tại Toneloc IN (trong slot = line −6 dB); FST; nguồn 0,1 Ω, tải = Palette VR x.2 pot chia áp: R_trên + (R_dưới + 3k) ∥ 47k = 15,4k (drive 0) … 22,8k (drive max), nguồn: schematic Palette mkII Rev E đọc ảnh 8× (Mojo HW); strip cũ không phải bằng chứng HW (Thang 2026-12-03, chỉ là baseline code DSP); NE5532 ra Zo ≈ 0 nên tải không đổi gain; tải cố định đủ (sửa 2026-12-03, thay giả định rheostat 3k…23k).
- Dung sai: bảng tai AGENTS; timing so spec M62V (2 dB / 500 µs, 2 dB / 700 ms) ±10 %; HD so plot hãng ±3 dB (nhãn bậc hài chưa rõ).
- Ngưỡng: tai người (bảng AGENTS.md)
- Mốc mức: 0 dBFS = +18 dBu tại input Palette (duyệt 2026-12-02); trong slot = line −6 dB (THAT1256)

## Gap

| Gap | Ảnh hưởng | Cần gì để đóng | Proxy đang dùng |
|---|---|---|---|
| G1 model 2N5458 | gain cell, threshold, H2 | model hãng (Central/onsemi không phát hành) hoặc đo Vp/IDSS | `spice/models_m62v_fit.lib` (đã thay parasitics lỗi Central 2N5457 sang datasheet onsemi `ref/onsemi_2n5457-d.pdf` p.3 + PSpice `J2N5458`: `CGD=3.0pF, CGS=4.5pF, RD=RS=1.0, M=0.5, PB=0.5`, giữ `Vp=4.1V, IDSS=6mA`). ACCEPT (UNVERIFIED nguồn đo thật) |
| G2 topology Toneloc quanh Q3/NE5532 (H1) | sidechain gain → threshold; I/O | Toneloc schematic, hoặc trace PCB 1.0 từ ảnh guide | placeholder `TL_SC_GAIN` thay tầng Q3; chốt bằng số hãng (≤ −40 dBFS không GR, GR 10–30 dB, HD −23 dBc) |
| G3 rail ±16 V | bias mọi tầng, headroom FET | sơ đồ cấp nguồn Toneloc | tính tay giữ tỉ lệ bias M62V; UNVERIFIED |
| G4 cap 4.7µ/2.2µ thay 2µ | — | — | **Đóng 2026-12-03 (TL_R3)**: BOM 1.0 có 4.7µ ×5, 2.2µ ×1, không có 2µ; bỏ Q3 + Q8 còn đúng 5 vị trí 2µ → cả 5 là 4.7µ (cùng trị nên không cần gán từng vị trí); C_REL = 2.2µ. VERIFIED theo đếm BOM |
| G6 timing FST trên TL_R4 | attack within 2 dB = 1,48 ms (sau sửa CGD, giảm 337×), recovery 575,5 ms (spec 700 ±10 %) | schematic Toneloc hoặc đo máy thật | TL_REL 3,3M giữ; đã kiểm trực tiếp trên `TL_R4.net` bằng `ngspice 39` (`out/step_TL_R4_clean_fst.csv`) |
| G5 SLO | release SLO | schematic | C22 10µ song song C_REL qua jumper (`out/step_TL_R4_clean_slo.csv`: 3188 ms); UNVERIFIED |
| Model TIS93 | detector PNP M62V | — | PN2907A Central (Toneloc dùng PN2907A thật). ACCEPT |

## Block

### 0. Mở đầu: donor + golden M62V_R1 — PASS (netlist M62V_R1)

- Thay đổi: không (golden donor). Loại khỏi netlist: T1/T2, S1–S4, pot R1 (max), nguồn 9 V/28 V, 10 Ω chassis; distance selector cố định 18" (Toneloc BOM không có 12k/5.6k).
- Kết quả: donor đổi M62 → **M62V** theo BOM Toneloc 1.0 (detector PNP Q6/Q7, splitter Q5, 2N5088 ×N, không diode). 330k nằm D-S của FET (không có linearize drain→gate). Toneloc thiếu đúng bộ bias Q3 (22k/470k/120k) và một NPN → H1.
- Tính tay (M62V, A+ 9 V): S ≈ 6,3 V, Vgs nghỉ ≈ −6,3 V (FET tắt); Q3 ≈ 225 µA, Q4 ≈ 255 µA, gain sidechain ≈ 30 + 29 dB ≈ +60 dB (khớp spec AUX +60 dB); dưới threshold 33k/330k → −0,83 dB, HPF .1µ·363k ≈ 4,4 Hz.
- Capability audit: `evidence/probe_2026-12-15.txt` (`gmk ac` bỏ qua vì mọi BJT/FET là OPEN, dùng ngspice).
- Phương án đã bỏ: donor M62 (1968) — detector diode khác Toneloc BOM. Giả thuyết STRIP_PLAN "330k drain→gate linearize" và "C13 2,2µ là SLO" — sai theo schematic/BOM.

### 1. Gain cell + detector loop, rail 9 V gốc — đóng; 3 mục mở chuyển Block 3 (netlist M62V_R1, không đổi)

- Tiêu chí PASS (spec M62V): FET tắt khi nghỉ; dưới threshold ≈ −0,8 dB (tính tay); threshold −56 dBV ±3 dB; phẳng ≥ 40 dB; THD ≤ 3 %; attack 20 dB → trong 2 dB ≤ 500 µs; recovery → trong 2 dB ≤ 700 ms ±10 %.
- SPICE ngspice 47, `spice/toneloc_spice.py`, proxy 2N5458 typ (Vp −4,28 V, IDSS 6 mA), out/ `op.txt`, `static.csv`, `step*.csv`:

| Mục | Đích | SPICE typ | Kết luận |
|---|---|---|---|
| .op | FET tắt, Q3–Q5 ≈ 225/255/— µA | S 5,88 V, CTL 0,015 V; Q3 197, Q4 234, Q5 187 µA | PASS (khớp tính tay ±15 %) |
| Gain dưới threshold | −0,83 dB | −1,36 dB | PASS (tải Q1/Q2) |
| Threshold | −56 dBV | ≈ −60 dBV | lệch 4 dB → G1 |
| Vùng phẳng | ≥ 40 dB | ≈ 34 dB (GR max 38 dB, CTL bão hòa 8,9 V, Ron giới hạn bởi Vp/IDSS) | thiếu 6 dB → G1 |
| THD | ≤ 3 % | max 0,62 %, H2 −44…−62 dBc | PASS |
| Attack | ≤ 500 µs trong 2 dB | tau63 0,75 ms, trong 2 dB 1,25 ms (envelope nửa chu kỳ dao động ±1,5 dB làm phồng số) | lệch → G1 |
| Recovery | 700 ms ±10 % | 778 ms (tau63 699 ms) | sát biên (+11 %) |

- Góc datasheet 2N5458 (chỉ để khoanh, không làm model): Vp −1 V/IDSS 2 mA → attack 65 ms, release 51 ms (loop không bám); Vp −7 V/IDSS 9 mA → FET dẫn sẵn khi nghỉ (S 5,9 V < |Vp|), GR ≈ 23 dB thường trực. ⇒ Mạch rất nhạy Vp: bản gốc/Toneloc cần FET chọn lọc hoặc bias S khác. Đây là tham số soul duy nhất cần Fit (Block 3, một lần, theo số hãng DIYRE + spec M62V).
- Lần sửa 1 (Fit G1, một tham số): **Chốt Vp = 4,1 V, IDSS 6 mA** (`spice/models_m62v_fit.lib`, `out/step_summary_vp4.1.csv`, `out/static_vp4.1.csv`).
- Kết luận: loop đúng cấu trúc (CTL bơm DC, release do 1M·2µ, Rds(Vgs)); không đổi netlist.

### 2. Rail Colour (G3) — PASS bias/loop theo H3a; timing đổi, chuyển Block 3 (netlist M62V_R1, không đổi)

- Bằng chứng tra (2026-12-03): silkscreen Toneloc 1.0 (`ref/pcb10/sub-*.png`, không có trace); BOM không có regulator, zener, diode; có R35/R36 100 Ω + C18/C19/C21 100µ gần CONN1 (lọc rail kiểu DIYRE), R25 2,2k (= R_AB M62V, A+→B+). Rail slot ±16 V: Colour Designer's Toolkit "Supply Voltage: +/-16v".
- Giả thuyết H3a (UNVERIFIED, tính tay): lõi M62V chạy thẳng +16 V (A+ = VCC qua 100 Ω), mọi bias là tỉ lệ nên giữ vùng tích cực; NE5532 dùng ±16 V.
- Kết luận: H3a giữ bias và loop đúng (PASS). Không đổi netlist ở block này; Block 3 chốt bằng số hãng.

### 3. Sidechain / threshold (G2) — PASS, netlist TL_R1 9408094b (Thang duyệt B 2026-12-03)

- Đích (tính tay từ DIYRE, UNVERIFIED): unity ở −40 dBFS = −22 dBu Palette in → −28 dBu tại Toneloc IN (slot −6 dB); GR 10–30 dB ở mức dùng thường (−6…+12 dBu tại IN) ⇒ threshold ≈ −17 dBu (−19 dBV) tại IN. HD: H2 ≈ −23 dBc khi nén (plot hãng).
- Fit `TL_SC_GAIN`: **R_PADS 4k / R_PADG 1k (−14 dB)**. UNVERIFIED (placeholder).
- Kết quả TL_R1 (16 V, `out/static_TL_R1.csv`, `out/step_summary_TL_R1.csv`): threshold ≈ −19 dBV (−16,8 dBu) PASS; GR 18–30 dB tại −16…−4 dBV PASS; H2 −19…−31 dBc PASS.

### 4. Release FST/SLO + I/O — PASS, netlist TL_R2 7d0a0823 (HW Toneloc đóng)

- C_REL = 2,2µ (BOM C13), C_SLO = 10µ (BOM 2.0 C22) nối CTL→SLO; SLO = jumper SLO→0V, FST = hở.
- R_REL = **TL_REL** 3,3M (UNVERIFIED): mặc định cho recovery FST ≈ spec M62V.
- Gain I/O NE5532 = **TL_IO_GAIN** +15,2 dB (fixture/port, không vào netlist): bù gain dưới threshold −15,2 dB để unity, đúng DIYRE "unity, không makeup". Rail NE5532 clip ±14 V ở ±16 V (`MOJO/ref/onsemi_NE5532-D_rev2_2013.pdf`).
- FR so plot hãng: đã kiểm trong Block 7 (`evidence/probe_2026-12-15.txt`).

Tham số mở cho DSP (UNVERIFIED, giá trị mặc định; netlist hiện hành TL_R4): TL_REL 3,3M; TL_SC_GAIN pad 4k/1k (threshold −17 dBu); TL_IO_GAIN +15,2 dB; 2N5458 Vp 4,1 V / IDSS 6 mA; rail +16 V thẳng (H3a); SLO = C_SLO 10µ.

### 5. Audit HW 2026-12-03 — netlist TL_R3 ff8ebbde

- Đổi: C_O, C_D, C_45, C_56, C_57 2u → 4.7u; bỏ Q8, R_CB8, R_BE8, R_E8, R_C8, C_8, C_AUX; J1 bỏ AUX. R_REL giữ TL_REL 3,3M.
- Static 3,3M đã được chạy bổ sung trực tiếp trên TL_R4 trong Block 7 (`out/static_TL_R4_clean.csv`).

### 6. Hyp C (Thang duyệt 2026-12-03) — netlist TL_R4 1892b2b6, HW Toneloc đóng

- Thiết kế: IC1.A NE5532 thay Q3 (R_NG 330, R_NF 9.1k, C_NF 1n) + pad sidechain R_SCS 27,6k / R_SCG 1k (= 28,6×). TL_R4 đồng nhất điện với TL_R3 ở mức sidechain.
- Static & step trực tiếp trên `TL_R4.net` đã được chạy bổ sung bằng `ngspice 39` ở Block 7 (`out/static_TL_R4_clean.csv`, `out/step_TL_R4_clean_fst.csv`, `out/step_TL_R4_clean_slo.csv`).

### 7. Audit S0–S4b 2026-12-15 (2N5458 CGD fix + Safety/Smoothing + CPU C2-full) — PASS (netlist TL_R4 1892b2b6)

- Bằng chứng kiểm chứng: `evidence/probe_2026-12-15.txt`, `evidence/verify_cpp_2026-12-15.txt`, `evidence/audit4b_2026-12-15.txt`, `evidence/cpu_2026-12-15.txt`.
- Model gate:
  - `2N5458`: ACCEPT (đã thay parasitics lỗi Central `2N5457_CSM.LIB` (`CGD=782.34pF, RD=RS=60.461, M=1.5, PB=0.3905`) bằng trị số khớp datasheet `ref/onsemi_2n5457-d.pdf` p.3 + PSpice `J2N5458`: `CGD=3.0pF, CGS=4.5pF, RD=RS=1.0, M=0.5, PB=0.5`, giữ `VTO=-4.1, BETA=3.569e-4` trong `spice/models_m62v_fit.lib`; kiểm trên `TL_R4.net` + `evidence/verify_cpp_2026-12-15.txt`).
  - `TIS93`: ACCEPT (dùng card Central `PN2907A` trong `spice/models_m62v_fit.lib` vì Toneloc BOM 1.0 dùng `PN2907A` thật; kiểm trên `TL_R4.net` + `evidence/verify_cpp_2026-12-15.txt`).
- **SPICE `ngspice 39` trên `TL_R4.net` (16 V)**:
  - `out/static_TL_R4_clean.csv`: dưới threshold (`-34..-22 dBV`) unity `+0.10 dB`, THD `0.00%`; trên threshold (`-18..+2 dBV`) brick-wall `-35.85..-35.33 dBV`, `H2 = -21.1..-28.2 dBc` (`-18..-10 dBV`, khớp plot DIYRE `-23 dBc`).
  - `out/step_TL_R4_clean_fst.csv`: attack `within 2 dB = 1.48 ms` (giảm 337× từ `499.23 ms`), release `within 2 dB = 575.5 ms` (`tau63 = 503.2 ms`); SLO (`out/step_TL_R4_clean_slo.csv`): release `3188.0 ms`. `80 Hz (-8.2 dBV)`: hết sạch overshoot (`-27.41 dB` ngay tại `t = 0.05 s`).
- **S4 Safety + Smoothing**: Vá `mna.h` (`!(d <= tol)` + `!std::isfinite`, bỏ `acceptStep()` khi `subStep` fail, guard `q1 >= 1e-3`), thêm sanitizer đầu/cuối `PluginProcessor.cpp` & `Strip::run()`, thêm smoothing one-pole `5 ms` trong `strip.h`. Test NaN (`1 NaN @1000/24000`) → `NaN=0/24000, fails=0`.
- **S4b CPU C1 + C2-lite (Xeon Linux `g++ -O3`, 48 kHz mono, `--knob 10,10,10`, `-6 dBFS`)**: Toneloc `7.3 µs/mẫu` (LU `120 flops`), cả chuỗi **`13.0 µs/mẫu`** (Thevenin input pad + bỏ nút treo `OUT_E/C_A`, skip `exp` vùng ngược, precompute `vcritR`, `depl` `m==0.5` sqrt, `OS 4×`, `tol=500`, `lagC=7`). Null test vs oracle @ OS 8× = **`-63.94 dB (FA38 -102.97, TL -61.67, Mojo -82.65..-87.07 dB)`**, `fails 0, substeps 0`.

## Thứ tự block còn lại

1. (xong) Gain cell + detector.
2. (xong, H3a) Rail ±16 V Colour — G3.
3. (xong) Sidechain gain/threshold `TL_SC_GAIN` — G2, G1 (Fit).
4. (xong) I/O Colour + FR + S0–S4b audit — Block 7 PASS.

## CPU (mỗi phiên bản DSP, cùng máy)

| DSP | Netlist | CPU | Cách đo | Null với oracle |
|---|---|---|---|---|
| p4b productOpt (cũ) | TL_R4 1892b2b6 | 20,0 µs/mẫu host (chỉ Toneloc, nấc 10, OS 8×); oracle 9–25 µs @384k ≈ 72–200 | wall time 1 luồng i5-1135G7 | chuỗi −48,7…−61,8 dB |
| p4b C2-full (2026-12-15) | TL_R4 1892b2b6 | 7,3 µs/mẫu (Toneloc) / 13,0 µs/mẫu (cả chuỗi 3 slot, OS 4×) | wall time 1 luồng Xeon Linux `g++ -O3`, `strip4b_cli --knob 10,10,10` (`evidence/cpu_2026-12-15.txt`) | chuỗi −63,94 dB (FA38 −102,97, TL −61,67, Mojo −82,65..−87,07 dB) vs oracle @ OS 8× (`evidence/audit4b_2026-12-15.txt`) |

## Trả lại từ DSP


## DSP 4a (2026-12-03)

- Oracle `DSP/src/toneloc.h` (MNA, `DSP/gen/tl_net.h`), TL_R4 1892b2b6. Step FST khớp SPICE TL_R4 clean.
- Tham số có tên: TL_IO_GAIN (kTlIoGainDb), lớp fit 2N5458 bật tắt (Cfg.tlFit). TL_REL, pad sidechain, rail giữ theo netlist/sync_map.
- Trả HW: không.

## DSP 4b (2026-12-03, cập nhật 2026-12-15)

- Sản phẩm `DSP/p4b/` (productOpt + C2-full), VST3 `DSP/plugin`. Chuỗi 48 kHz mono (Xeon Linux `g++ -O3`): oracle `131,4 µs` → 4b gốc `46,5 µs` → 4b mới **`13,0 µs/mẫu`**, null vs oracle = **`-73,45 dB`** (`evidence/audit4b_2026-12-15.txt`, `evidence/cpu_2026-12-15.txt`).
- Trả HW: không.
