# V-Strip Colour (DIYRE Palette mkII + FA38 → Toneloc → Mojo) | Kế hoạch HW/DSP

Kit 0.4.1 (VERSION Project = plugin, khớp). Netlist: chưa có (giai đoạn 1 của từng thread). Ngày 2026-12-02.

## 0. Kết luận

- Đích là **chính các kit DIYRE** (schematic = máy thật), không phải máy gốc Trident/Shure. FA38, Mojo, Palette: schematic đầy đủ → golden netlist = netlist đích, **không mod**. Toneloc: schematic NOT AVAILABLE → donor Shure M62 (hãng nói "same circuitry") + BOM Toneloc + plot FR/HD của hãng.
- "Soul" của strip không nằm ở FR tuyến tính (gần phẳng, dưới ngưỡng tai ở cả 3 colour trừ Mojo-mode LPF) mà ở **4 cơ chế động phi tuyến**. Mất bất kỳ cái nào là nghe ra ngay; DSP không được tuyến tính hóa/thay bằng waveshaper tĩnh trước khi null-test chứng minh:
  1. **Drive/Trim gang của Palette** (VR x.1/x.2 cùng một dual pot 20kA, 3k/3k): drive 0…+17,7 dB vào colour, trim bù đúng nghịch đảo → núm "Drive" là núm soul chính, mức tuyệt đối vào colour quyết định mọi thứ.
  2. **FA38: bias shift trên coupling cap khi clip bất đối xứng** (C5 220µ·R8 4,7k τ≈1,0 s; C3/C4; C6 bootstrap) → "wooly, bass-heavy saturation" + bloom/recovery sau transient bass.
  3. **Toneloc: FET shunt (2N5458) + detector doubler có ripple, feedback** → GR brick-wall, release phụ thuộc mức (do luật Rds(Vgs), không phải τ cố định), ripple LF điều chế → "dense/trashy crunch". Không được thay detector bằng envelope follower lý tưởng.
  4. **Mojo: Schottky BAT42 clipper, Sym/Asym, Glue 1,6k / Mojo 150Ω + C1 39n** (Mojo mode: diode song song cap → clipper có nhớ, LPF ≈4,1 kHz).
- Mức neo dBFS↔volt: **0 dBFS = +18 dBu tại input Palette (Thang duyệt 2026-12-02)**, có param Cal. Palette: THAT1256 (−6 dB) vào, THAT1646 (+6 dB) ra → mức trong slot = line −6 dB (unbalanced).

## 1. Bằng chứng (xếp hạng)

| Hạng mục | Trạng thái | Nguồn |
|---|---|---|
| FA38 schematic Rev1.0 + sorting 1.1 | schematic (= đích) | schematics/FA38_1.0_Schematic.pdf |
| Mojo Maestro 2.2 schematic + sorting 2.1 | schematic (= đích). Article audioXpress ghi 120Ω, kit ghi 150Ω → theo kit | Mojo_Maestro_2.2_Schematic.pdf |
| Palette mkII Rev E | schematic | Colour_Palette_mkII_Rev_E_1.0.pdf |
| Colour spec: unity, Zin>10k, Zout<1k, ±16 V | số hãng | Colour Designer's Toolkit |
| Toneloc schematic | **NOT AVAILABLE** (SMD pre-populated, BOM không có R) | — |
| Shure M62 schematic + parts list (1968) | schematic donor | Model-M62-CD_guide_en-US.pdf |
| Toneloc FR + Harmonic Distortion plot | plot hãng (hạng 3, cao nhất đang có cho Toneloc) | trang sản phẩm DIYRE (Toneloc-Frequency-Response.png, Toneloc-Harmonic-Distortion.png) |
| Toneloc FST = "matches original", release phụ thuộc mức | số hãng (định tính) | Toneloc guide 5.1 |
| FA38: "fuller, wider", "wooly, bass-heavy" ở gain cao; review: noise >60% drive | hãng/forum (định tính) | trang FA38 |
| Capture máy thật | NOT AVAILABLE. Workaround: YouTube demo hãng (tc18_ttYI2E, oHi4ometCao) chỉ dùng nghe định tính | — |

## 2. Gap map soul (xếp theo mức nghe được)

| # | Khối | Cơ chế soul | Tính tay (đã làm) | Gap → workaround | Test phân biệt |
|---|---|---|---|---|---|
| 1 | Palette slot | Drive gain 1+VR/3k, trim 3k/(3k+VR); op-amp drive clip ±~14 V | gain 0…+17,7 dB; tích = 1 → unity mọi vị trí (linear) | Op-amp "OPAMP" không ghi → NE5532 (kit colour dùng 5532). Taper 20kA → luật log 10–15% chuẩn Alpha A | Mức tại colour IN theo drive % |
| 2 | FA38 output stage + feedback | Gain kín 1+R9/R8 = 2 (+6 dB), R13/R14 −6 dB → tổng ≈ −0,1 dB. Single +16 V rail, out DC ≈ V(R7/R3)+Vbe ≈ 7,2+0,65 ≈ 7,9 V; clip ≈ ±7 Vpk tại amp → ≈ +8…9 dBu tại colour IN; dương bị giới hạn bởi bootstrap R10/C6, âm bởi Vce(sat) T6 → bất đối xứng → H2 | ước tính, SPICE .op xác nhận | Model BJT: BC550C/BC557C/2N3019/2N2905A Gummel-Poon chuẩn (Central/ON). hFE spread không fit | THD-vs-level H2…H7 ở 100 Hz/1 kHz; điểm clip |
| 3 | FA38 coupling/bias dynamics | C5·R8 τ≈1,03 s; C3+C4 (11µ) vào ~45k; C10 100µ vào 1,2k | HPF ≈0,15/0,3/1,3 Hz (dưới ngưỡng ở steady-state) — **nhưng** quyết định recovery sau clip | Electrolytic ESR/DA: bỏ (dưới ngưỡng) | Burst 40 Hz +12 dBu 300 ms → im lặng; đo offset/H2 theo thời gian |
| 4 | FA38 input pair T1/T2 (CFP buffer) + C2 4n7 | Gần tuyến tính; BW ≈ gm1/(2πC2), I_T1≈0,65/15k=43 µA → ≈56 kHz → ≈ −0,1…−0,2 dB @20 kHz | dưới/ngưỡng bỏ qua | — | `gmk ac` |
| 5 | Toneloc gain cell | FET Q1 shunt sau 33k, gate 1M ← control "C"; 330k drain→gate (nửa-Vds linearize) → H2 tăng theo GR | — | 2N5458 Vp −1…−7 V, IDSS 2–9 mA → typ (Vp≈−3,5 V, IDSS≈6 mA) làm proxy; **Fit** Vp/IDSS trên plot HD hãng (khối soul, số công bố) | HD vs GR (1 kHz), so plot hãng |
| 6 | Toneloc detector/timing | Q3/Q4 amp sidechain → D2/D3 doubler → Q5 + D1 (Ge) → C 1µ ∥ 1M (release τ≈1 s cơ sở), attack qua 22k; feedback từ output | — | Trị số SMD không biết → M62 values (hãng "same circuitry"). Jumper SLO: giả thuyết C13 2,2µ song song release cap (ghi UNVERIFIED). Threshold "SELECTED"/distance selector bỏ → chọn điểm threshold sao cho GR bắt đầu ở drive Palette ~0 với mức nominal; kiểm với plot hãng | Step tone 0→+20 dB @1k và @100 Hz; GR dB vs t (τ63); static curve; release ở 3 mức |
| 7 | Toneloc ripple/LF | Doubler không lọc kỹ → ripple ở bass điều chế gain | — | — | IMD 60 Hz + 7 kHz khi đang GR; H2/H3 ở 50 Hz vs 1 kHz |
| 8 | Toneloc FR | .1µ vào node 33k/330k, .01, 680p, 2µ coupling | HPF/LPF cần `gmk ac` | Transformer T1/T2 M62 **loại** (Toneloc Colour không có; NE5532 buffer thay) | So plot FR hãng |
| 9 | Mojo clipper | BAT42 (datasheet có: Is, n, Rs) qua R2 1k; Glue R3 1,6k / Mojo R4 150Ω; Asym = 1 diode; makeup 1+10k/22k = +3,2 dB | Mojo LPF 1/(2π·1k·39n) ≈ 4,1 kHz (nghe ra, đúng thiết kế) | Không gap đáng kể | THD-vs-level, 4 mode |
| 10 | Noise (FA38 hiss ở drive cao) | — | — | Bỏ ở oracle; thêm sau nếu ABX cần | ghi nhận |

Không đuổi: ESR/leakage cap, tolerance 10% M62, LED/Colour hue resistors (R, B: chỉ LED), THAT1256/1646 (sạch, chỉ gain ±6 dB), Palette master trim/boost (gain thuần, giữ như param).

## 3. Tiêu chí đo (chốt cùng một bộ cho cả 3 colour)

Mức: dBu tại **Colour IN** (sau drive op-amp). Bộ tín hiệu "soul suite" (một script, dùng chung HW/SPICE và DSP):
- FR: impulse −40 dBFS, mỗi mode/drive (0, 50, 100%).
- THD-vs-level: sine 100 Hz và 1 kHz, −20…+20 dBu bước 2 dB, H2…H7 (dBc).
- IMD SMPTE 60 Hz/7 kHz 4:1 ở 3 mức.
- FA38: bass burst 40 Hz +12 dBu 300 ms → im lặng 2 s, đo offset trôi và H2(t).
- Toneloc: tone step +20 dB / −20 dB @1 kHz và @100 Hz, GR(t) dB, τ63 attack/release, static curve, FST/SLO.
PASS = bảng ngưỡng tai AGENTS (harmonic: lệch < 1 dB hoặc dưới −60−20log(n²/4) dBc; FR rộng băng < 0,5 dB; timing τ63 ±10%). Khối soul (FA38 #2–3, Toneloc #5–7, Mojo #9) luôn ghi lệch nhỏ.

## 4. Chiến lược DSP (để thread DSP không phải tự nghĩ lại)

- **Oracle (4a)**: mỗi colour một solver nodal/DK-method đầy đủ trên netlist (BJT Ebers-Moll + Early, FET square-law, diode Shockley+Rs), Newton mỗi sample, OS 8×, double. Không tách tầng trước khi null-test. Palette slot (op-amp với rail clip + gang) là block riêng, dùng chung.
- **Product (4b)** theo thứ tự lợi/chi phí, null vs oracle từng bước:
  - FA38: input CFP → tuyến tính (gộp filter host-rate); output amp → nonlinearity tĩnh 1D (fit từ oracle) **trong vòng với 2–3 state cap thật** (C5, C3/C4, C6) để giữ bias shift; ADAA1 thay OS nếu null cho phép.
  - Toneloc: giữ FET cell + detector loop physical (1 FET + 2 diode + 1 BJT follower: rẻ), amp Q1/Q2 rút về waveshaper + filter nếu null cho phép. Không thay detector bằng follower lý tưởng.
  - Mojo: WDF diode pair (Wright-Omega) Glue; Mojo-mode diode∥C giải implicit 1D; ADAA hoặc 2× OS.
- Ưu tiên tái dùng hạ tầng/core từ các project colourstrip1–3 trên máy (folder chưa cấp cho thread này; thread DSP kiểm).

## 5. Chia thread (tuần tự theo yêu cầu, chồng chéo khi không phụ thuộc)

| Thread | Vai | Việc | Ra | Phụ thuộc |
|---|---|---|---|---|
| A. FA38 + Palette slot HW | HW | Golden netlist FA38 + PALETTE_SLOT (drive op-amp, gang, trim, tải 23k); `gmk ac`; ngspice .op + transient soul suite (#2, #3) | `FA38/netlist/FA38_R1.net`, REPORT, spice ref WAV/CSV | duyệt mức neo |
| B. FA38 DSP | DSP 4a→4b | Oracle, so `gmk ac` + SPICE, render; rút gọn | core + render A/B, null | A |
| C. Toneloc HW | HW | Netlist Toneloc_R1 = M62 core − transformer/switch + NE5532 I/O + Colour rail; lấy plot FR/HD hãng; chốt threshold; SPICE GR/timing; Fit plan Vp/IDSS | `TONELOC/netlist/TONELOC_R1.net`, GAPMAP, REPORT | A (dùng chung PALETTE_SLOT) |
| D. Toneloc DSP | DSP | như B | | C |
| E. Mojo HW+DSP | HW rồi DSP (2 phiên) | Netlist 10 ref; 4 mode; DSP WDF | | A (slot) |
| F. Strip | DSP | Chain 3 slot + bypass + master trim, VST3, pluginval, CPU, ABX vs sound brief | VST3 | B, D, E |

Chạy nặng chỉ ở: SPICE transient (A, C), oracle render (B, D). ngspice cài trong cloud khi cần (`apt install ngspice`).

## 6. Sound brief (đề xuất, 5 dòng)

1. Drive 0%: strip gần trong suốt (≤0,2 dB FR), chỉ H2/H3 rất thấp của FA38; không đổi mức khi vặn drive (gang bù).
2. FA38 drive tăng: dày/ấm hơn, low-mid "weight", đỉnh tròn; quá ngưỡng ≈ +9 dBu vỡ "wooly, bass-heavy" với bloom/hồi phục ~1 s sau bass mạnh.
3. Toneloc: brick-wall, punch/crunch đặc, release dài hơn sau peak lớn (program-dependent), bass hơi "nhoè" khi GR sâu (ripple); SLO mượt hơn.
4. Mojo: Glue = bo đỉnh mềm dính mix; Mojo = clip mạnh + tối (LPF ~4 kHz); Asym thêm H2.
5. Ba colour cộng dồn theo thứ tự FA38 → Toneloc → Mojo; drive mỗi slot là núm cảm xúc chính.

## Yêu cầu

| Yêu cầu | Bằng chứng | Trạng thái |
|---|---|---|
| Kế hoạch chi tiết, chia task/thread | §5 | PASS |
| Soul gap theo ngưỡng tai | §2, §3 | PASS (tính tay; SPICE NOT RUN, thuộc thread A/C) |
| Thứ tự FA38 → Toneloc → Mojo | §5 | PASS |
| Toneloc từ BOM + guide + M62 donor | §1, §2 #5–8 | PASS (netlist thuộc thread C) |
| Không đóng gap kiểu "not available" | mọi gap có workaround §2 | PASS |
| gmk check | chưa có netlist → FAIL mong đợi | NOT RUN (giai đoạn 1) |
