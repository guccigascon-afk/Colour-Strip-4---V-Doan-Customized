# Toneloc Colour | Mở đầu + Block 1–6 HW | netlist TL_R4.net 1892b2b6 (golden M62V_R1 f62de434)

Netlist trước: không có (bản đầu). Tool: `audit_netlist.py` 0.4.1. SPICE: ngspice 47 (Block 1, proxy 2N5458 UNVERIFIED).

Block 1 (gain cell + detector, 9 V): loop đúng cấu trúc, .op khớp tính tay. Fit Vp 2N5458 = 4,1 V → recovery 663 ms (spec 700). Còn mở, chuyển Block 3 (sidechain): attack ≈ 1 ms (spec 0,5), threshold −60 dBV (−56), phẳng 38 dB (40). H2 giảm theo GR ở mức mic; H2 dày của plot hãng là hiệu ứng mức line → kiểm Block 4. Chi tiết DECISIONS Block 1.

## Kết quả chính

1. **Donor đổi M62 → M62V (1976).** Toneloc 1.0 BOM (có đủ 40 R) khớp M62V: detector PNP Q6/Q7 (39 Ω, 47k), splitter Q5 (470k/180k, 10k/10k), 2N5088 + PN2907A + 2N5458, không diode. M62 (1968) dùng diode doubler → không phải mạch Toneloc.
2. **Golden `netlist/M62V_R1.net`** (60 row, 33 net, audit PASS), trace từ ảnh gốc trang 6 datasheet M62V (giải mã CCITT G4, `ref/M62V_schematic_p6.png`).
3. **Hai giả định STRIP_PLAN sai:** 330k nằm D-S của FET (không có linearize drain→gate) → H2 không bù, khớp plot HD hãng (≈ −23 dBc); C13 2,2 µF có cả ở bản 1.0 (không có jumper) → SLO là C22 10 µF mới ở 2.0.
4. **Gap chính (G2):** Toneloc thiếu đúng bộ bias Q3 (22k/470k/120k) và một NPN so với lõi M62V → tầng sidechain đầu (≈ 30 dB, mức mic) đã đổi, nhiều khả năng sang NE5532 cho mức line. Threshold Toneloc chưa có số; chốt bằng số hãng (unity ở ≤ −40 dBFS, GR 10–30 dB, HD).
5. Model: 2N5088, PN2907A = file Central (VERIFIED nguồn). 2N5458: không hãng nào còn phát hành (Central chỉ 2N5457; onsemi Obsolete, không SPICE) → proxy 2N5457 Central + Fit, UNVERIFIED.

Chi tiết: `GAPMAP.md`, `DECISIONS.md`, `ref/toneloc_1.0_bom.txt`.

## Yêu cầu

| Yêu cầu | Bằng chứng | Trạng thái |
|---|---|---|
| Invoke gmk-hw, Mở đầu Toneloc trong TONELOC/ | DECISIONS.md, GAPMAP.md, REPORT.md | PASS |
| Toneloc schematic | không có (SMD 2.0; 1.0 chỉ BOM) | NOT AVAILABLE |
| Donor Shure, đối chiếu BOM Toneloc | GAPMAP "Đổi donor", "Đối chiếu BOM"; donor = M62V | PASS |
| Plot FR/HD hãng làm bằng chứng | `ref/Toneloc-*.png`, số đọc pixel trong GAPMAP; mức đo và nhãn bậc hài hãng không ghi | PASS |
| Soul: FET 2N5458, detector, release phụ thuộc mức | GAPMAP #1, #3 (tính tay); detector là PNP full-wave + cap bơm DC, không phải doubler | PASS |
| Golden netlist donor | `netlist/M62V_R1.net` f62de434, audit PASS | PASS |
| Model linh kiện từ nguồn thật | `spice/models/` Central 2N5088, PN2907A, 2N5457; 2N5458 không có model hãng (đã kiểm Central, onsemi) → gap G1 | PASS |
| Tự tra donor gốc, forum, review trước khi kết luận gap | Shure pubs (M62, M62V), DIYRE 1.0/2.0/troubleshooting, Central, onsemi, GroupDIY; manualmachine bị Cloudflare chặn | PASS |
| VERIFIED/UNVERIFIED | GAPMAP Bằng chứng, DECISIONS Gap | PASS |
| 0 dBFS = +18 dBu; Palette dùng lại; tải Palette 15,4k…22,8k (VR x.2 pot chia áp, sửa 2026-12-03) | DECISIONS Đích và cách đo | PASS |
| Sound brief + đích đo | DECISIONS Đích và cách đo; chờ Thang duyệt một lần | PASS |
| SPICE Block 1 .op/static/THD | DECISIONS Block 1, `spice/out/` | PASS |
| Block 2 tra bằng chứng rail (PCB, forum, Tonecraft, Reverb) | silkscreen 1.0 không trace; không regulator/zener; DECISIONS Block 2 | PASS |
| Block 2 rail slot ±16 V | Colour Designer's Toolkit "Supply Voltage: +/-16v" (số hãng; strip cũ không còn là bằng chứng, Thang 2026-12-03) | PASS |
| Block 2 bias +16 V (Vce ≥ 2 V, dòng ±50 %, FET tắt) | `out/op_16v.txt`: Vce min 3,25 V, Vgs −9,9 V | PASS |
| Block 2 loop nén phẳng ≥ 30 dB ở 16 V | `out/static_16v.csv`: ≈ 36 dB, threshold −61 dBV | PASS |
| Block 1 Fit G1 Vp (một tham số, trong dải datasheet) | Vp 4,1 V / IDSS 6 mA, sweep 8 điểm, DECISIONS Block 1 | PASS |
| Block 1 recovery 700 ms ±10 % | 663 ms (`out/step_summary_vp4.1.csv`) | PASS |
| Block 1→3 attack ≤ 500 µs | TL_R1 tau63 0,49 ms (out/step_summary_TL_R1.csv) | PASS |
| Block 1→3 threshold đích Toneloc −17 dBu | TL_R1 −16,8 dBu (out/static_TL_R1.csv) | PASS |
| Block 3 A vs B phân biệt bằng H2 | A −39…−63 dBc (bác bỏ), B −20…−34 dBc; DECISIONS Block 3 | PASS |
| Block 3 Thang duyệt cấu trúc B | tin nhắn 2026-12-03 | PASS |
| Block 3 GR 10–30 dB, H2 ≈ −23 dBc | GR 18–30 dB, H2 −19…−31 dBc | PASS |
| Block 3→4 recovery 700 ms ±10 % | TL_R2 TL_REL 3,3M: 766 ms (`out/step_summary_TL_R2_fst.csv`) | PASS |
| Block 4 SLO, I/O gain | C_SLO 10µ jumper; TL_IO_GAIN +15,2 dB (tham số) | PASS |
| Block 4 FR so plot hãng | chỉnh bằng tai ở DSP | NOT RUN |
| Audit 2026-12-03: TL_R3 theo BOM (cap 4.7µ, bỏ Q8), đếm BOM bằng script | DECISIONS Block 5, netlist/TL_R3.net ff8ebbde, audit PASS | PASS |
| Audit 2026-12-03: timing FST trên TL_R3 so spec M62V | `out/step_summary_TL_R3_rel3M3.csv`: recovery 611 ms (700 ±10 %), attack τ63 1,1 ms (0,5) → gap G6 | FAIL |
| Hyp C: NE5532 thay Q3, netlist TL_R4, audit | netlist/TL_R4.net 1892b2b6, audit PASS 55 row; DECISIONS Block 6 (tính tay: C ≡ TL_R3 ở sidechain) | PASS |
| Hyp C: SPICE static/step trên TL_R4 | Thang 2026-12-03 không chạy task nặng; mốc dùng `out/*TL_R3*` | NOT RUN |
| gmk check | `gmk.py check --root TONELOC` | PASS |

## Thay đổi

| Ref | Cũ | Mới | Lý do | Nguồn |
|---|---|---|---|---|
| R_C3, R_CB3, R_BE3, C_BE3, R_E3, Q3, C_34 | tầng Q3 M62V | bỏ | BOM Toneloc thiếu 22k/470k/120k + 1 NPN; SPICE H2 khớp plot | BOM 1.0, Block 3 |
| C_D | 1=B3 | 1=B4 | nối thẳng vào Q4 khi bỏ Q3 | Block 3 |
| R_PADS, R_PADG | — | 4k / 1k | TL_SC_GAIN placeholder, fit threshold −17 dBu | DIYRE troubleshooting, UNVERIFIED |
| R_IN | 1=IN | 1=INP | sau pad | Block 3 |
| C_REL | 2u | 2.2u | BOM C13 | BOM 1.0 |
| R_REL | 1M | 3.3M | TL_REL, recovery ≈ 700 ms | spec M62V, UNVERIFIED |
| C_SLO | — | 10u CTL→SLO | SLO jumper | BOM 2.0 C22 |
| J1 | — | thêm cổng SLO | jumper SLO | Block 4 |
| C_O, C_45, C_56, C_57 | 2u | 4.7u | BOM 1.0: 4.7 µF ×5, không có 2 µF (đếm bằng script) | BOM 1.0, audit 2026-12-03 |
| C_D | 2u | 4.7u | như trên | BOM 1.0 |
| Q8, R_CB8, R_BE8, R_E8, R_C8, C_8, C_AUX | aux Q8 M62V | bỏ | BOM không có 680k/150k/5 µF, chỉ 4 NPN | BOM 1.0 |
| J1 | m62v (có AUX) | toneloc (bỏ AUX) | theo bỏ Q8 | audit |
| R_D | 1=DS | 1=SC1 | đầu vào chuyển sang ra IC1.A (sidechain qua NE5532) | hyp C, Block 6 |
| IC1 | — | NE5532 dual (A thay Q3) | hyp C Thang duyệt; BOM có NE5532, 4 NPN | BOM 1.0, DECISIONS Block 6 |
| R_NG | — | 330 | BOM R37 | BOM 1.0 |
| R_NF | — | 9.1k | BOM R28, gain 1+9.1k/330 = 29,1 dB | BOM 1.0 |
| C_NF | — | 1n | BOM C5; vị trí song song R_NF là giả định | BOM 1.0, UNVERIFIED |
| R_SCS | — | 27.6k | pad sidechain cân gain IC1.A (28,6×) | tính tay, UNVERIFIED |
| R_SCG | — | 1k | như trên | tính tay, UNVERIFIED |
