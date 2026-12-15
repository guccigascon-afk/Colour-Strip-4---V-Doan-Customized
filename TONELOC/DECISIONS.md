# Shure M62V → Toneloc Colour (Tonecraft/DIYRE) | Quyết định

## Gate

Đường dẫn tính từ thư mục Project. `gmk.py check` đọc mục này; dòng nào chưa có thì bỏ trống.
Mỗi mục `dsp:` là `header[+sync_map][@BOARD]`; thiếu `@BOARD` thì dùng `board:` ở trên (DSP mô hình board khác thì khai riêng).
Sổ này là file `DECISIONS*.md` duy nhất trong thư mục Project; có nhiều sổ thì chạy `gmk.py check --decisions FILE`.

- netlist: netlist/TL_R4.net
- golden: netlist/M62V_R1.net
- reports: REPORT.md
- board: MAIN
- dsp: ../DSP/gen/tl_net.h ../DSP/src/toneloc.h+sync_map.tsv ../DSP/p4b/toneloc.h+sync_map.tsv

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
- Sound brief (Thang duyệt 2026-12-03):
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
| G1 model 2N5458 | gain cell, threshold, H2 | model hãng (Central/onsemi không phát hành) hoặc đo Vp/IDSS | Central 2N5457 card (`spice/models/2N5457_CSM.LIB`, cùng họ), VTO/BETA đưa về datasheet 2N5458 (Vgs(off) −1…−7 V, IDSS 2–9 mA); **Fit Block 1: Vp 4,1 V, IDSS 6 mA** theo recovery spec M62V (`spice/models_m62v_fit.lib`); mạch rất nhạy Vp (góc datasheet: loop không bám ↔ nén thường trực). UNVERIFIED |
| G2 topology Toneloc quanh Q3/NE5532 (H1) | sidechain gain → threshold; I/O | Toneloc schematic, hoặc trace PCB 1.0 từ ảnh guide | placeholder `TL_SC_GAIN` thay tầng Q3; chốt bằng số hãng (≤ −40 dBFS không GR, GR 10–30 dB, HD −23 dBc) |
| G3 rail ±16 V | bias mọi tầng, headroom FET | sơ đồ cấp nguồn Toneloc | tính tay giữ tỉ lệ bias M62V; UNVERIFIED |
| G4 cap 4.7µ/2.2µ thay 2µ | — | — | **Đóng 2026-12-03 (TL_R3)**: BOM 1.0 có 4.7µ ×5, 2.2µ ×1, không có 2µ; bỏ Q3 + Q8 còn đúng 5 vị trí 2µ → cả 5 là 4.7µ (cùng trị nên không cần gán từng vị trí); C_REL = 2.2µ. VERIFIED theo đếm BOM |
| G6 timing FST trên TL_R3 | attack τ63 1,1 ms (spec M62V 0,5 ms; TL_R2 2µ: 0,61), recovery 611 ms (700 ±10 %) | schematic Toneloc hoặc đo máy thật | TL_REL 3,3M giữ; không fit lần 3 (cần Thang duyệt). Nguyên nhân khả dĩ nằm ở G2/G3 (cách cấp rail, tầng sidechain), không ở trị số cap đã có bằng chứng |
| G5 SLO | release SLO | schematic | C22 10µ song song C_REL qua jumper; UNVERIFIED |
| Model TIS93 | detector PNP M62V | — | PN2907A Central (Toneloc dùng PN2907A thật) |

## Block

### 0. Mở đầu: donor + golden M62V_R1 — PASS (netlist M62V_R1)

- Thay đổi: không (golden donor). Loại khỏi netlist: T1/T2, S1–S4, pot R1 (max), nguồn 9 V/28 V, 10 Ω chassis; distance selector cố định 18" (Toneloc BOM không có 12k/5.6k).
- Kết quả: donor đổi M62 → **M62V** theo BOM Toneloc 1.0 (detector PNP Q6/Q7, splitter Q5, 2N5088 ×N, không diode). 330k nằm D-S của FET (không có linearize drain→gate). Toneloc thiếu đúng bộ bias Q3 (22k/470k/120k) và một NPN → H1.
- Tính tay (M62V, A+ 9 V): S ≈ 6,3 V, Vgs nghỉ ≈ −6,3 V (FET tắt); Q3 ≈ 225 µA, Q4 ≈ 255 µA, gain sidechain ≈ 30 + 29 dB ≈ +60 dB (khớp spec AUX +60 dB); dưới threshold 33k/330k → −0,83 dB, HPF .1µ·363k ≈ 4,4 Hz.
- NOT RUN: `gmk ac` (mọi BJT/FET OPEN, không ra số có nghĩa); SPICE (Thang: chỉ khi thật cần; Mở đầu không cần).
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
- Lần sửa 1 (Fit G1, một tham số): envelope đo đổi sang fit sin 1 kHz + DC theo cửa sổ (bỏ dao động ±1,5 dB nửa chu kỳ), timestamp = cuối cửa sổ (thận trọng). Sweep Vp 3,0/3,5/3,75/4,0/4,1/4,28/5,0/5,5 V, IDSS 6 mA giữ typ:
  - Recovery (trong 2 dB): 245 / 390 / 487 / 607 / **663** / 778 / 1514 / 2649 ms. Vp ≤ 3,5 V: step gây vọt CTL (gain tụt −33…−38 dB rồi hồi chậm) → không giống spec.
  - Attack (cửa sổ 0,5 ms): Vp 4,1 → trong 2 dB sau 1,1 ms (tau63 0,99 ms); thật ≈ 0,6–0,9 ms do trễ cửa sổ.
  - IDSS 7,5 mA: phẳng chỉ thêm 0,7 dB, recovery tụt 551 ms → bỏ.
  - Phần dùng fit: recovery (spec M62V 700 ms). Phần giữ lại kiểm: attack, static (threshold, phẳng, THD). Biên: dải datasheet. Fit một lần.
  - **Chốt Vp = 4,1 V, IDSS 6 mA** (`spice/models_m62v_fit.lib`, `out/step_summary_vp4.1.csv`, `out/static_vp4.1.csv`). UNVERIFIED (proxy + fit theo spec hãng M62V, trong dải datasheet).
- Kết quả sau fit: recovery 663 ms PASS (−5 %); THD ≤ 0,8 % PASS; attack ≈ 1 ms FAIL (spec 0,5 ms); phẳng −60…−22 dBV = 38 dB (±1 dB) FAIL (spec 40, sàn GR 39,5 dB do CTL bão hòa ~8,9 V); threshold −60 dBV (không phụ thuộc Vp, do gain sidechain).
- Mục mở chuyển Block 3 (không fit lần 3 ở đây): threshold + phẳng + attack đều do gain/drive sidechain (Q3/Q4 → TL_SC_GAIN) và Toneloc thay tầng này (G2); đích Toneloc là số DIYRE, không phải mức mic M62V.
- Phát hiện cho Block 3/4: H2 **giảm** theo GR ở mức mic (−42 dBc ở 4 dB GR → −79 dBc ở 39 dB GR) vì áp trên FET chỉ ≈ 1 mV. H2 dày −23 dBc của plot hãng chỉ có khi output mức line (Toneloc) → HD phụ thuộc mức ra, kiểm ở Block 4.
- Kết luận: loop đúng cấu trúc (CTL bơm DC, release do 1M·2µ, Rds(Vgs)); không đổi netlist.

### 2. Rail Colour (G3) — PASS bias/loop theo H3a; timing đổi, chuyển Block 3 (netlist M62V_R1, không đổi)

- Bằng chứng tra (2026-12-03): silkscreen Toneloc 1.0 (`ref/pcb10/sub-*.png`, không có trace); BOM không có regulator, zener, diode; có R35/R36 100 Ω + C18/C19/C21 100µ gần CONN1 (lọc rail kiểu DIYRE), R25 2,2k (= R_AB M62V, A+→B+). Tonecraft, Reverb, forum: không có schematic hay số rail. Rail slot ±16 V: Colour Designer's Toolkit "Supply Voltage: +/-16v" (số hãng, trích bằng pdfplumber 2026-12-03). Strip cũ không dùng làm bằng chứng (Thang 2026-12-03).
- Giả thuyết H3a (UNVERIFIED, tính tay): lõi M62V chạy thẳng +16 V (A+ = VCC qua 100 Ω), mọi bias là tỉ lệ nên giữ vùng tích cực; NE5532 dùng ±16 V. H3b (lõi giữa ±16 V, 32 V): bỏ, FET S nối đất AC qua C_S và 2N5088 Vceo 25 V không đủ.
- Tiêu chí PASS (ghi trước, A+ 16 V, Vp fit): mọi BJT Vce ≥ 2 V và dòng trong ±50 % tỉ lệ 16/9 × trị 9 V; FET tắt khi nghỉ (Vgs < −Vp − 1 V); loop vẫn nén phẳng (≥ 30 dB); ghi dịch threshold, attack, recovery làm input Block 3.
- SPICE (`--va 16`, Vp fit; `out/op_16v.txt`, `static_16v.csv`, `step_summary_16v.csv`):

| Mục | 9 V (Block 1) | 16 V (H3a) | Tiêu chí |
|---|---|---|---|
| Vce min | — | 3,25 V (Q3); Q1 3,5, Q2 4,2, Q4 4,2, Q5 8,5 | PASS |
| Dòng Q2/Q3/Q4/Q5 | 423/197/234/187 µA | 1044/412/517/375 µA (×2,0–2,5; 16/9 = 1,78) | PASS (±50 %) |
| FET nghỉ | Vgs −5,9 V | Vgs −9,9 V, S 9,87 V | PASS |
| Threshold | −60 dBV | ≈ −61 dBV | ghi |
| Phẳng / GR max | 38 / 39,5 dB | ≈ 36 / 38,2 dB | PASS (≥ 30) |
| THD max | 0,8 % | 1,35 % (H2 −37,7 dBc ngay trên threshold) | ghi |
| Recovery trong 2 dB | 663 ms | **272 ms** (tau63 282) | ghi → Block 3 |
| Attack (−56 → −36 dBV) | ≈ 1 ms, không vọt | tau63 1,4 ms rồi **vọt ≈ 26 dB** (gain −52 dB), hồi về −26,6 dB sau ≈ 0,56 s | ghi → Block 3 |

- Ghi nhận phương pháp: static 16 V với cửa sổ 1,2 s cho "CTL kẹt 8,5 V, GR −34,6 dB cố định" — là transient onset (CTL phải lên ≈ 5,8 V thay vì 1,8 V, detector vọt rồi xả qua 1M), không phải latch: 0 V vào thì CTL 0,02 V; 6–8 s thì nén bình thường. Static 16 V dùng `--T 6`.
- Kết luận: H3a giữ bias và loop đúng (PASS). Nhưng recovery 663 → 272 ms và vọt onset là thay đổi nghe được so với DIYRE "FST = original" ⇒ nếu Toneloc chạy +16 V thì phải có đổi trị số quanh bias S / mạng release mà BOM cho thấy (R6 120k, R16 470k, R13 2,7M, C13 2,2µ, C4/C7 10µ). Không đổi netlist ở block này (chưa có bằng chứng ref nào); Block 3 chốt bằng số hãng.

### 3. Sidechain / threshold (G2) — PASS, netlist TL_R1 9408094b (Thang duyệt B 2026-12-03)

- Đích (tính tay từ DIYRE, UNVERIFIED): unity ở −40 dBFS = −22 dBu Palette in → −28 dBu tại Toneloc IN (slot −6 dB); GR 10–30 dB ở mức dùng thường (−6…+12 dBu tại IN) ⇒ threshold ≈ −17 dBu (−19 dBV) tại IN. HD: H2 ≈ −23 dBc khi nén (plot hãng).
- BOM vs M62V_R1 (đối chiếu script): Toneloc thiếu 22k/470k/120k (bias Q3) và 680k/150k/2.2k/10k (Q8 aux); giữ đủ Q4 (22k, 1M, 220k, 680) và Q5–Q7.
- Hai giả thuyết, cùng rail 16 V, Vp fit, cùng grid (`spice/hyp/TL_A.net` be20b60c, `TL_B.net` acf6ee39; `out/static_hypA.csv`, `static_hypB.csv`):
  - A: giữ sidechain M62V, pad −42 dB (R_PADS 125k / R_PADG 1k). Threshold ≈ −19 dBV; H2 khi nén −39…−63 dBc → lệch plot hãng 16–40 dB. **Bác bỏ** bằng HD.
  - B: bỏ tầng Q3 (R_C3, R_CB3, R_BE3, C_BE3, R_E3, Q3, C_34; C_D nối thẳng B4), pad −11 dB (R_PADS 2,5k / R_PADG 1k = `TL_SC_GAIN`, placeholder). Threshold ≈ −22 dBV (−20 dBu); GR 14–30 dB tại −20…−4 dBV; H2 −20…−34 dBc trong vùng GR 14–30 dB → **khớp plot −23 dBc**. Gain dưới threshold −12,1 dB (bù ở I/O, Block 4).
  - Step B (−18 → +2 dBV, `out/step_summary_hypB.csv`): attack tau63 0,49 ms (spec M62V 0,5 ms) nhưng đuôi CTL bò, trong 2 dB sau 129 ms; recovery 201 ms (spec M62V 700 ms) → mục mở: mạng release (C_REL/R_REL) cho FST, SLO (C22 10µ).
- Fit `TL_SC_GAIN` (một tham số; phần fit: threshold −17 dBu; phần kiểm: GR 10–30 dB, H2): lượt 1 R_PADS 1,5k sai chiều (threshold −25 dBV), sửa một lần → **R_PADS 4k / R_PADG 1k (−14 dB)**. UNVERIFIED (placeholder).
- Kết quả TL_R1 (16 V, `out/static_TL_R1.csv`, `out/step_summary_TL_R1.csv`): threshold ≈ −19 dBV (−16,8 dBu) PASS; GR 18–30 dB tại −16…−4 dBV PASS; H2 −19…−31 dBc trong vùng đó (plot −23 ±3 dBc) PASS; attack tau63 0,49 ms PASS (spec 0,5 ms; đuôi CTL trong 2 dB sau 130 ms, ghi nhận); recovery 198 ms (spec M62V 700 ms) FAIL → Block 4 (mạng release, FST/SLO). Gain dưới threshold −15,2 dB → bù ở I/O Block 4.
- Đóng mục mở Block 1: threshold, phẳng, attack giờ đo trên TL_R1 (đích Toneloc, không phải mức mic M62V).

### 4. Release FST/SLO + I/O — PASS, netlist TL_R2 7d0a0823 (HW Toneloc đóng)

- Một lượt, không tìm thêm nguồn (Thang 2026-12-03). Gap không có bằng chứng → tham số có tên, mặc định hợp lý nhất, UNVERIFIED.
- C_REL = 2,2µ (BOM C13), C_SLO = 10µ (BOM 2.0 C22) nối CTL→SLO; SLO = jumper SLO→0V, FST = hở.
- R_REL = **TL_REL** 3,3M (UNVERIFIED): mặc định cho recovery FST ≈ spec M62V. SPICE (16 V, `out/step_summary_TL_R2_fst.csv`): recovery trong 2 dB 766 ms (tau63 755 ms, spec 700 ±10 %) PASS; attack tau63 0,62 ms.
- Gain I/O NE5532 = **TL_IO_GAIN** +15,2 dB (fixture/port, không vào netlist): bù gain dưới threshold −15,2 dB của TL_R2 để unity, đúng DIYRE "unity, không makeup". Rail NE5532 clip ±14 V ở ±16 V (onsemi NE5532/D Rev.2: RL ≥ 2k @±15 V typ ±13,5; RL ≥ 600 @±18 V typ ±16 → khoảng hở 1,5–2 V; `MOJO/ref/onsemi_NE5532-D_rev2_2013.pdf`).
- FR so plot hãng: NOT RUN (chỉnh ở DSP bằng tai nếu cần).

Tham số mở cho DSP (UNVERIFIED, giá trị mặc định; netlist hiện hành TL_R3): TL_REL 3,3M; TL_SC_GAIN pad 4k/1k (threshold −17 dBu); TL_IO_GAIN +15,2 dB; 2N5458 Vp 4,1 V / IDSS 6 mA; rail +16 V thẳng (H3a); SLO = C_SLO 10µ.

### 5. Audit HW 2026-12-03 — netlist TL_R3 ff8ebbde

- Lý do (bằng chứng mới, đếm bằng script `R/C` của BOM 1.0 so TL_R2): BOM không có 2 µF nào nhưng có 4.7 µF ×5; không có 680k, 150k, 5 µF và chỉ 4 NPN → Q8 aux không có trong Toneloc; không có 3.3M (TL_REL là trị số fit).
- Đổi: C_O, C_D, C_45, C_56, C_57 2u → 4.7u; bỏ Q8, R_CB8, R_BE8, R_E8, R_C8, C_8, C_AUX; J1 bỏ AUX. R_REL giữ TL_REL 3,3M.
- SPICE (16 V, Vp fit, cùng fixture/grid Block 3–4; chạy vì timing là tiêu chí soul và quyết định mặc định TL_REL cho DSP):
  - R_REL 1M (BOM/donor, `spice/hyp/TL_R3_bom1M.net` a786e45c; file out ghi tên TL_R3.net a786e45c): recovery trong 2 dB 174 ms, τ63 153 ms (tính lại bỏ cửa sổ vắt qua bước) → FAIL spec 700 ms. Static (`out/static_TL_R3_bom1M.csv`): threshold ≈ −20 dBV như TL_R1, GR 3,8/9,7/15,6/21,6 dB tại −16/−10/−4/+2 dBV, H2 −21/−27/−33/−40 dBc, mức ra trần −34,8 dBV (TL_R1 −33,7: bỏ tải Q8).
  - R_REL 3,3M (= netlist TL_R3, `out/step_summary_TL_R3_rel3M3.csv`): recovery trong 2 dB 611 ms, τ63 537 ms (spec 700 ±10 % → −13 %, sát biên); attack τ63 1,1 ms (spec 0,5; TL_R2 0,61) → G6.
- Ghi nhận: BOM 1.0 còn 330 Ω (R37) và 1 nF film (C5) = đúng R_E3 và C_BE3 của tầng Q3 mà hyp B đã bỏ; và 9.1k/330 = +29 dB ≈ gain tầng Q3. Gợi ý một hyp C (NE5532 thay transistor Q3, giữ 330/1n). Đổi topology → cần Thang duyệt; chưa chạy.
- Sửa công cụ: `toneloc_spice.py` lấy "gain_first" của release từ cửa sổ vắt qua bước → τ63 release của TL_R1/TL_R2 (195/755 ms) đo từ điểm đầu sai; số "trong 2 dB" không bị ảnh hưởng.
- Static với 3,3M: NOT RUN (TL_R2 cũng chỉ có static 1M); R_REL chỉ đổi điểm cân bằng CTL, ghi là giới hạn.

### 6. Hyp C (Thang duyệt 2026-12-03) — netlist TL_R4 1892b2b6, HW Toneloc đóng

- Thiết kế (tính tay, bằng chứng BOM): BOM 1.0 còn 330 Ω (R37), 1 nF (C5), 9.1k (R28), đúng hai linh kiện của tầng Q3 (R_E3, C_BE3) và gain 1+9.1k/330 = 28,6 (+29,1 dB) ≈ gain Q3 (~+29 dB); BOM chỉ có 4 NPN (không có Q3) và có NE5532 → IC1.A thay Q3. R_NG 330 NFB→0V, R_NF 9.1k + C_NF 1n NFB→SC1 (vị trí 1 nF = giả định), IC1.A đọc DS, ra qua R_D 4.7k → C_D → Q4. Nửa IC1.B: đỗ (I/O = TL_IO_GAIN, cổng). J1 thêm VEE (IC1 cần −16 V).
- Phát hiện khi thiết kế (tính tay trên số đã đo của TL_R3, không mô phỏng): H2 −23 dBc của plot hãng ràng mức tín hiệu qua FET (DS ≈ −35 dBV khi nén, đo ở TL_R3); mức đó cố định, nên thêm +29 dB vào sidechain mà không bù sẽ dời threshold xuống 29 dB (hoặc, nếu bù bằng pad ở đường chính, trở lại hyp A đã bị bác). Nếu thay bằng pad sidechain 44 dB cho threshold −19 dBV mà không pad đường chính, FET chịu thêm ≈ +15 dB tín hiệu → H2 ≈ −8…−19 dBc, trượt plot > 6 dB. Vì vậy cách duy nhất giữ các số đã đo (threshold −19 dBV, GR, H2, attack) là pad sidechain cân đúng gain IC1.A: R_SCS 27,6k / R_SCG 1k = 28,6 lần. TL_R4 do đó **đồng nhất điện với TL_R3 ở mức sidechain** (IC1.A + pad = hệ số 1; khác ở băng thông: 1 nF // 9.1k = LPF 17,5 kHz và nguồn/impedance). Hyp C chỉ thay "đúng cấu trúc BOM", không đổi hành vi nghe; 4b có thể gộp IC1.A với pad thành một hệ số + LPF 17,5 kHz.
- Không chạy SPICE (Thang 2026-12-03: không chạy task nặng; chỉ một lượt .op rẻ trên bản nháp (pad 70k) cho thấy FET tắt khi nghỉ, CTL 0,015 V, Q4 Vce ≈ 4,2 V, IC1 ra 0 V DC → sidechain AC-coupled không đổi bias). Kết quả mốc cho DSP vẫn là `out/*TL_R3*` (static_TL_R3_bom1M ghi R_REL 1M; step_TL_R3_rel3M3 ghi 3,3M). NOT RUN: static/step trên TL_R4; DSP 4a kiểm lại bằng solver của chính nó.
- Fit: không fit thêm (không có số công bố mới). Gap G6 (attack τ63 1,1 ms vs 0,5; recovery 611 ms vs 700 ±10 % ở 3,3M) ghi, không lần thứ ba.
- Phương án đã bỏ: pad sidechain 44 dB không pad đường chính (H2 trượt, tính tay); giữ pad ở input kèm +29 dB không bù (threshold −48 dBV, mất unity).

## Thứ tự block còn lại

1. (xong) Gain cell + detector.
2. (xong, H3a)  Rail ±16 V Colour — G3.
3. Sidechain gain/threshold `TL_SC_GAIN` — G2, G1 (Fit).
4. I/O Colour + FR, so plot hãng — G2.

## CPU (mỗi phiên bản DSP, cùng máy)

| DSP | Netlist | CPU | Cách đo | Null với oracle |
|---|---|---|---|---|
| p4b productOpt | TL_R4 1892b2b6 | 20,0 µs/mẫu host (chỉ Toneloc, nấc 10, OS 8×); oracle 9–25 µs @384k ≈ 72–200 | wall time 1 luồng i5-1135G7 | chuỗi −48,7…−61,8 dB |

## Trả lại từ DSP


## DSP 4a (2026-12-03)

- Oracle `DSP/src/toneloc.h` (MNA, `DSP/gen/tl_net.h`), TL_R4 1892b2b6, mốc SPICE TL_R3 (Block 6: C ≡ TL_R3 ở sidechain). Step FST: attack τ63 1,122/1,115 ms, release τ63 536/537 ms, recovery 610/611 ms, GR cuối lệch 0,02 dB → PASS (khớp SPICE; G6 so spec M62V giữ nguyên, không refit). Gain dưới threshold −15,21/−15,2 dB.
- Tham số có tên: TL_IO_GAIN (kTlIoGainDb), lớp fit 2N5458 bật tắt (Cfg.tlFit). TL_REL, pad sidechain, rail giữ theo netlist/sync_map. CPU 9–25 µs/mẫu @384 kHz (tăng khi nén).
- Trả HW: không.

## DSP 4b (2026-12-03)

- Sản phẩm `DSP/p4b/` (productOpt), VST3 `DSP/plugin` pluginval s10 SUCCESS. Chuỗi 48 kHz mono: oracle 125–162 → 40–53 µs/mẫu (≈ 3×), chưa real-time. Ngưỡng null ghi trước: ≤ −40 dB + ear BỎ QUA.
- GIỮ: LU thưa thứ tự tĩnh (lệch làm tròn); Newton predictor + tol ×100; tụ tiếp giáp BJT/diode = tiếp tuyến mẫu trước (JFET giữ chính xác); bỏ module ngoài đường ra (trùng bit, bật lại về điểm DC).
- BỎ: tụ tiếp giáp tuyến tính tại DC (drive max null −25 dB, diode NaN). Dừng (< 5 %): AVX2, nghịch đảo trụ.
- CHỜ THANG: OS 8× → 4× (null fail do pha lọc OS, FR GHI ≤ 0,41 dB, cần ABX); 2× loại (FR 0,81 dB @ 20 kHz SỬA). Chia bước khi Newton fail (oracle FA38 fail 11 mẫu ở drive max → glitch).
- Trả HW: không (glitch là lỗi số của bộ giải, không phải mạch).