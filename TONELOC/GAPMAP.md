# Gap map | Shure M62V (donor) → Toneloc Colour (Tonecraft/DIYRE) | netlist M62V_R1.net f62de434

Toneloc schematic: NOT AVAILABLE (ghi một lần). Kiến trúc đích suy từ: BOM đầy đủ Toneloc 1.0 (`ref/toneloc_1.0_bom.txt`, có trị số R), trang sản phẩm + guide 2.0 + troubleshooting DIYRE, plot FR/HD hãng (`ref/Toneloc-*.png`).

## Đổi donor: M62 (1968) → M62V (1976)

STRIP_PLAN chọn M62 (1968). Bằng chứng mới cho thấy Toneloc chép **M62V**, không phải M62:

| Điểm | M62 (1968) | M62V (1976) | Toneloc 1.0 BOM |
|---|---|---|---|
| Detector | Diode doubler D2/D3 + Ge D1 + Q5 | PNP full-wave Q6/Q7 (39 Ω, 47k) + splitter Q5 (470k/180k, 10k/10k), **không diode** | **không có diode**; PN2907A ×2; 39 ×2, 47k ×2, 470k, 180k, 10k ×2 |
| Transistor | 4 NPN + Q5 + FET | NPN "similar to 2N5088" ×6, PNP ×2, 2N5458 | 2N5088 ×4, PN2907A ×2, 2N5458 |
| Gain cell / main amp | 33k, .1, 330k, 1M, 2.7M, .01, 680p | giống + 33k/120k bias, 100k, 4.7k | 33k ×2, .1, 330k, 1M, 120k, 2.7M, 100k, .01, 680p, 4.7k ×2 |

Kết luận: donor = M62V (VERIFIED theo BOM: 11 trị số detector/splitter khớp, loại transistor khớp). Giả thuyết "detector doubler có ripple" trong STRIP_PLAN thuộc M62, **không áp cho Toneloc**: ripple LF vẫn có, nhưng đến từ chỉnh lưu toàn sóng PNP + 2 cap coupling bơm DC (xem #3).

## Đối chiếu BOM (một lần, sau đó không dùng BOM)

37 R mạch (R38–R40 là LED hue). So với lõi M62V_R1 (30 R, không tính aux Q8):

- Khớp số lượng và trị số: 39 ×2, 47k ×2, 10k ×2, 180k, 220k, 330, 4.7k ×2, 2.7M, 330k, 33k ×2, 2.2k.
- M62V có mà Toneloc thiếu: **22k, 470k, 120k** (đúng bộ bias Q3: R_C3, R_CB3, R_BE3), 3.3k (R_E, nối tiếp ra T2 mic). Cùng lúc Toneloc có 4 NPN thay vì 5 → **thiếu đúng Q3** (tầng sidechain đầu, ≈30 dB).
- Toneloc có thêm: 8.8k ×2, 9.1k, 1k, 1.2k, 100 ×2, 680 (+1), 100k (+1), 1M (+2), 100p, .1 ceramic ×2, NE5532.
- Cap 2 µF ×7 (M62V) → 4.7 µF ×5 + 2.2 µF ×1 (Toneloc): thiếu một, khớp với việc bỏ tầng Q3 (C_D hoặc C_34).

**H1 (UNVERIFIED, khớp BOM):** Toneloc = lõi M62V − tầng Q3 − 3.3k mic-out; NE5532 thay Q3 bằng tầng khuếch đại sidechain gain thấp hơn (mức line thay vì mic, M62V threshold −56 dBV) và/hoặc làm buffer I/O Colour (100 Ω ×2 nối tiếp ra, 100p bù). C13 2.2 µF có khả năng là cap release (C_REL 2 µF), 2.0 thêm C22 10 µF qua jumper SLO.

## Khối

| # | Khối của đích | Donor có gì (M62V_R1) | Khoảng cách | Móc sẵn có | Phụ thuộc gap |
|---|---|---|---|---|---|
| 1 | Gain cell FET shunt (soul: H2 tăng theo GR) | R_IN 33k → C_IN .1 → IN2; Q9 D-S ∥ R_DS 330k về S; S = B+·120/153, C_S 10µ; gate ← 1M ← CTL | trị số khớp BOM; **không có** linearize drain→gate (STRIP_PLAN ghi sai: 330k là D-S) → H2 không bù, khớp plot hãng H2 ≈ −23 dBc | R_SB/R_SG đặt Vgs nghỉ ≈ −6 V; threshold FET = Vp | G1 (model 2N5458), G3 (rail) |
| 2 | Main amp (follower) | Q1/Q2 Darlington, bootstrap R_FB 1M ∥ C_FB 680p, R_E2 4.7k, R_B1 2.7M | trị số khớp; Toneloc có thể dùng NE5532 ở I/O | OUT1 | G2 (H1), G3 |
| 3 | Detector: splitter + PNP full-wave + release (soul: release phụ thuộc mức, ripple LF) | Q5 (10k/10k), C_56/C_57 2µ → Q6/Q7 PNP (39 Ω, base 47k → A+), CTL = 1M ∥ C_REL 2µ | trị số R khớp; cap 2µ → 4.7µ/2.2µ (gán từng vị trí UNVERIFIED). Cơ chế: B-E PNP kẹp cap coupling → DC bơm, τ ≈ 47k·C (94 ms với 2µ, 221 ms với 4.7µ) chồng lên τ release 1M·C_REL (2,0–2,2 s); FET Rds(Vgs) phi tuyến → release đo được ngắn hơn nhiều (hãng: 700 ms tới 2 dB) | C_56, C_57, C_REL; 2.0: C22 | G4 (gán cap), G5 (SLO) |
| 4 | Sidechain gain + threshold | Q3 (−470k/4.7k, ≈30 dB) + Q4 (≈29 dB) = ≈ +60 dB tới C4 (khớp spec AUX +60 dB) | Toneloc bỏ Q3 (H1) → gain sidechain và threshold khác, chưa biết | Q4, C_45 | **G2** (chặn), placeholder `TL_SC_GAIN` |
| 5 | Nguồn/mức Colour | A+ 9 V pin, B+ qua 2.2k | Toneloc chạy ±16 V Colour (100µ ×3, 47µ ×3) — bias mọi tầng đổi | R_AB 2.2k (có trong BOM) | G3 |
| 6 | I/O Colour (unity ≤ −40 dBFS, Zin > 10k, Zout < 1k) | IN qua 33k; OUT_E qua 3.3k + T2 | bỏ T1/T2/S1–S4/pot (Toneloc không có); NE5532 buffer (H1) | IN2, OUT1 | G2 |
| 7 | Aux Q8 | Q8 follower từ C4 | không cần cho Toneloc | — | — (loại ở bước mod) |

## Thứ tự block đề xuất (theo mức nghe được, block có móc và không phụ thuộc gap đi trước)

1. Gain cell + detector loop (#1, #3) trên rail M62V gốc 9 V — đủ trị số, chạy được ngay để kiểm spec M62V (attack 500 µs / recovery 700 ms tới 2 dB, THD ≤ 3 %, static phẳng ≥ 40 dB). Đây là phép kiểm donor, không cần SPICE nếu DSP oracle tự đo được.
2. Rail ±16 V Colour (#5) — tính tay bias mới, giữ tỉ lệ R_SB/R_SG.
3. Sidechain gain/threshold (#4) — placeholder `TL_SC_GAIN`, chốt bằng số hãng: không GR ở ≤ −40 dBFS, GR 10–30 dB ở mức dùng thường, plot HD H2 ≈ −23 dBc.
4. I/O Colour + FR (#6) — so plot FR hãng.

## Bằng chứng

| Hạng mục | Trạng thái | Nguồn |
|---|---|---|
| Toneloc schematic | NOT AVAILABLE | — |
| Toneloc 1.0 BOM đầy đủ (40 R, C, Q, IC) | số hãng | diyrecordingequipment.com/pages/tone-loc-assembly-guide → `ref/toneloc_1.0_bom.txt` |
| Toneloc 2.0: "exact same circuitry", FST = original, SLO chậm hơn, release phụ thuộc mức, C22 10µ mới | số hãng (định tính) | trang sản phẩm DIYRE, manuals.diy.re/toneloc |
| Unity ở ≤ −40 dBFS, GR 10–30 dB khi nén, không makeup | số hãng | troubleshooting DIYRE (2026-08-27) |
| Plot FR (1/12 oct): −3,7 dB @1k–2k, −3,0 @200, −1,6 @100, đỉnh −0,7 @80 Hz, sập dưới ~65 Hz (−2,1 @70), −3,3 @10k, −2,9 @15k. Mức đo, núm, GR **không ghi** | plot hãng | `ref/Toneloc-Frequency-Response.png` (số đọc pixel) |
| Plot HD: đường đậm ≈ −23 dBc 200 Hz–10 kHz, đỉnh −20 @80 Hz, −39…−41 @25–40 Hz; đường gạch −35…−46; đường mảnh ≈ −55…−60. Nhãn bậc hài **không ghi** | plot hãng | `ref/Toneloc-Harmonic-Distortion.png` |
| M62V schematic + parts list | schematic donor (VERIFIED) | pubs.shure.com/guide/M62V/en-US.pdf → `schematics/Shure_M62V_guide_en-US.pdf`, `ref/M62V_schematic_p6.png` |
| M62V spec: attack 20 dB step → 2 dB trong 500 µs; recovery 20 dB → 2 dB trong 700 ms; THD ≤ 3 %; static phẳng ≥ 40 dB, threshold −56 dBV (18"); FR ±2 dB 40–20k; AUX +60 dB | số hãng (donor) | M62V datasheet tr. 1–3 |
| M62 (1968) | schematic, không phải donor | `schematics/Model-M62-CD_guide_en-US.pdf` |
| Model 2N5088, PN2907A | file model Central Semiconductor (rev A 2010) | central.aeminc.com …/CSM/2N5088.LIB, PN2907A.LIB (link từ bảng Spice Models Central) → `spice/models/` |
| Model 2N5458 | **không có model hãng**: Central không phát hành (bảng JFET chỉ có 2N5457, 2N5460, 2N5486…), onsemi trang 2N5458 (Obsolete) không có SPICE | datasheet onsemi 2n5457-d: Vgs(off) −1,0…−7,0 V, IDSS 2–9 mA |
| Model TIS93 (PNP gốc M62V) | không tìm; Toneloc dùng PN2907A → dùng PN2907A Central | — |
| GroupDIY (Drewtronics M62V clone: R30 Q8 2.2k vs 22k; aux ra line, main ra mic) | forum | groupdiy.com/threads/drewtronics-sherlock-found-an-error.11939 |
| manualmachine M62V | không đọc được (Cloudflare bot check) | — |
