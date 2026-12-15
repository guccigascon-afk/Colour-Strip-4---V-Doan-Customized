# Ledger rà soát HW | FA38_R1 5d585125 · TL_R3 ff8ebbde (golden M62V_R1 f62de434) · MOJO_R1 97aa8f69 | 2026-12-03

Một lượt, kit 0.4.1. Công cụ: pdfplumber (text PDF), script đếm/so netlist (`audit_netlist.read`), ngspice 47 portable. Không có OCR trên máy (không pytesseract/easyocr/tesseract), nên PDF chỉ có chữ dạng đường vector (schematic FA38, Mojo, Palette) không trích được bằng công cụ: chỗ nào dựa vào đọc ảnh thì ghi "đọc ảnh".

## Gate (gmk check, sau audit)

| Module | netlist | audit | yêu cầu | Gate |
|---|---|---|---|---|
| FA38 | FA38_R1 5d585125 | PASS, 39 row | 16 row, 2 không PASS (PALETTE_SLOT NOT RUN theo Thang; số đo máy thật NOT AVAILABLE) | **PASS** |
| TONELOC | TL_R3 ff8ebbde (mới) | PASS, 26 ref đổi so golden, REPORT liệt kê đủ | 29 row; 1 FAIL: timing FST TL_R3 lệch spec M62V (gap G6) | **FAIL (1)**: cố ý để FAIL, không đổi nhãn |
| MOJO | MOJO_R1 97aa8f69 | PASS, 21 row | 14 row, 2 không PASS (plot hãng NOT AVAILABLE, IMD NOT RUN) | **PASS** |

## Cập nhật sau duyệt hyp C (2026-12-03): Toneloc cuối = TL_R4 1892b2b6

TL_R4 = TL_R3 + IC1.A NE5532 thay Q3 (330 / 9.1k / 1 nF theo BOM) + pad sidechain 27,6k/1k cân gain IC1.A. Gate Toneloc: audit PASS, còn đúng 1 FAIL là dòng "timing FST so spec M62V" (gap G6: recovery 611 ms vs 700, attack τ63 1,1 ms vs 0,5; không fit lần ba). Không chạy SPICE trên TL_R4 (Thang: tiết kiệm); tính tay cho thấy C ≡ TL_R3 ở sidechain (nếu không cân pad thì threshold lệch 29 dB hoặc H2 trượt plot > 6 dB), nên mốc DSP vẫn là `out/*TL_R3*`. Các dòng ledger Toneloc phía dưới ghi theo TL_R3 vẫn đúng, thêm: IC1/R_NG/R_NF/C_NF = BOM (VERIFIED đếm), vị trí C_NF và pad R_SCS/R_SCG = UNVERIFIED (giả định/tính tay), TL_IO_GAIN +15,2 dB PLACEHOLDER (BOM còn 8.8k ×2, 1.2k, 1k chưa gán, có thể là tầng I/O NE5532.B).

## Ngưỡng tai dùng ở đây và nguồn của nó

| Đại lượng | Bỏ qua | Sửa | Nguồn định nghĩa |
|---|---|---|---|
| Gain/FR rộng băng | < 0,1 dB | > 0,5 dB | AGENTS.md kit 0.4.1 (bảng của kit, không dẫn tài liệu) |
| Đỉnh hẹp / dip hẹp | < 0,3 / < 0,6 dB | > 1 / > 2 dB | AGENTS kit; dip dẫn Bücklein (1981) |
| Harmonic bậc n | < −60 − 20·log(n²/4) dBc hoặc lệch < 1 dB | lệch dấu, đổi chẵn/lẻ trội, > 6 dB | AGENTS kit (không dẫn tài liệu) |
| Pha | < 5° | ảnh hưởng Blend | AGENTS kit |
| Timing (attack/release τ63, "trong 2 dB") | ±10 % | ngoài ±10 % | quyết định Project (STRIP_PLAN §3, DECISIONS), không phải tài liệu tâm lý âm học |
| Vùng giữa | — | — | ABX mù ≥ 12/16 (AGENTS) |

Nói thẳng: chỉ ngưỡng dip có trích nguồn ngoài; các ngưỡng còn lại là quy ước của kit/Project. Khối soul luôn ghi lệch nhỏ.

## Trả lời 6 câu

1. **Linh kiện thay thế có model hãng:** BC557C → **Nexperia BC857C** (bản SOT23 cùng họ, hFE C 420–800; Nexperia không phát hành BC557/BC557B/C, URL 404). Chạy THD một lượt: lệch so card BC560C < 1 dB mọi mức → đóng gap. TIS93 → PN2907A Central (card trong lib trùng từng tham số với file Central; Toneloc BOM dùng PN2907A thật). NE5532 swing → số onsemi NE5532/D Rev.2. 2N5458 → không có (2 lượt tìm: Central bảng model chỉ 2N5457; onsemi trang obsolete, mục "CAD Model" không rõ là SPICE; tìm chung chỉ ra model 2N5457 forum). Có sẵn nhưng không dùng vì không đổi kết luận: Nexperia BC850C (cho BC550C).
2. **Fit:** xem ledger mục Fit. Tóm tắt: BAT42 (Mojo) đúng luật (một lần, đường cong hãng của chính linh kiện, 13 điểm, least squares). Vp 2N5458 (Toneloc) fit trên mạch M62V 9 V, rồi mạch đổi (16 V, bỏ Q3), sau đó TL_REL lại fit vào **cùng** con số 700 ms → hai tham số cho một đích, trái tinh thần "fit một lần". TL_SC_GAIN fit vào threshold −17 dBu là số tự tính tay từ "GR 10–30 dB", không phải số công bố trực tiếp.
3. **Internet:** bảng "Nguồn đã thử" cuối file.
4. **Placeholder/proxy:** ledger cột trạng thái. Đã thay bằng số có nguồn: BC557C card, NE5532 swing, 5 cap Toneloc 4.7µ, bỏ Q8 Toneloc. Còn lại không có nguồn: TL_REL, TL_SC_GAIN, TL_IO_GAIN, Vp/IDSS 2N5458, rail feed Toneloc (G3), topology sidechain (G2).
5. **Gap đã đóng:** xem cột hành động. Hai chỗ đóng sai đã sửa: tải Palette (FA38 REPORT còn ghi "3k…23k PASS"), H2 @clip FA38 (−42…−50 là do đổi loại transistor, không phải dung sai BC557C).
6. **Ngưỡng tai:** mục trên; mỗi dòng ledger có cột trên/dưới.

## Ledger

Trạng thái: VERIFIED (có nguồn, đã kiểm bằng công cụ), VERIFIED-ảnh (có nguồn, đọc ảnh), UNVERIFIED (có nguồn gián tiếp/suy luận), PLACEHOLDER (không có nguồn, trị số đặt/fit).

| Module | Mục | Giá trị | Nguồn | Trạng thái | Ngưỡng tai | Hành động |
|---|---|---|---|---|---|---|
| FA38 | Trị số R (16 R + 2 R LED) | khớp 18/18 | fa38-sorting-1.1.pdf, tách tự động bằng pdfplumber + script | VERIFIED | — | không |
| FA38 | Trị số C, D, T | khớp 19/19 | sorting 1.1 (text trích bằng pdfplumber, em chép bảng từ text ra) | VERIFIED | — | không |
| FA38 | Topology | FA38_R1 | FA38_1.0_Schematic.pdf (không có lớp text) | VERIFIED-ảnh | — | không (không có OCR) |
| FA38 | 2N3019, 2N2905A | card Central rev A | central.aeminc.com | VERIFIED | — | không |
| FA38 | BC557C (T2, T3) | card BC560C Cordell → kiểm bằng Nexperia BC857C | assets.nexperia.com BC857C.txt | VERIFIED (card hãng cùng họ) | dưới: gain ≤ 0,008 dB, H2 ≤ 0,4, H3 ≤ 0,7 dB; @clip H2 −43,2 vs −42,5 | **đóng gap**, sửa DECISIONS/REPORT |
| FA38 | BC550C (T1, T4) | Cordell (gốc Fairchild) | cordellaudio.com | UNVERIFIED (card công bố, không phải hãng) | dưới (dưới clip méo crossover do tầng ra; clip do rail) | không chạy; Nexperia BC850C có sẵn nếu cần |
| FA38 | 1N4148 | Cordell 1N4148C; card khác: idle 37 → 19 µA | Cordell | UNVERIFIED | dưới (Hn dưới cột bỏ qua cả hai card) | không |
| FA38 | Tải Palette kRload | 23k (thật 15,4k…22,8k) | Palette mkII Rev E PDF | VERIFIED-ảnh (trước ghi theo strip cũ, đã gỡ) | dưới: 0,057 dB tính tay | sửa sync_map, DECISIONS, REPORT (REPORT còn ghi 3k…23k PASS) |
| FA38 | kRsrc | 0,1 Ω | onsemi NE5532 ROUT 0,3 Ω closed-loop @30 dB | UNVERIFIED | dưới (Zin FA38 ≈ 400k) | không |
| FA38 | Rail | +16 V | Designer's Toolkit "+/-16v" (pdfplumber) | VERIFIED | — | không |
| FA38 | kRshunt | 1e12 Ω | fixture | PLACEHOLDER | dưới | không |
| FA38 | Noise > 60 % drive | không mô hình | 2 review | UNVERIFIED | ngoài soul | giữ gap |
| FA38 | H2 lúc clip | −43 dBc | SPICE 2 card | VERIFIED (SPICE) | lệch 0,7 dB → dưới | thay khoảng −42…−50 trong handoff |
| TONELOC | M62V_R1 vs parts list | 60 row | M62V PDF scan CCITT (giải mã) | VERIFIED-ảnh | — | không |
| TONELOC | Đếm R/C TL_R2 vs BOM 1.0 | lệch: 2µ ×6 (BOM 0), 4.7µ (BOM 5, netlist 0), Q8 (BOM không có), 3.3M, 4k | script đếm BOM | VERIFIED | — | → TL_R3 |
| TONELOC | C_O, C_D, C_45, C_56, C_57 | 2u → **4.7u** | BOM 4.7µ ×5, đúng 5 vị trí sau khi bỏ Q3, Q8; cùng trị nên không cần gán vị trí | VERIFIED (đếm) | trên: attack 0,61 → 1,1 ms | **TL_R3**, đóng G4 |
| TONELOC | Q8 aux + C_8, C_AUX, 4 R | bỏ | BOM không có 680k/150k/5µ; 4 NPN | VERIFIED (đếm) | trên: mức ra lúc nén −33,7 → −34,8 dBV (1,1 dB); gain dưới threshold không đổi (−15,2 dB) | **TL_R3** |
| TONELOC | R_REL = TL_REL | 3,3M (BOM-only 1M → recovery 174 ms) | fit vào spec M62V 700 ms | PLACEHOLDER | trên (174 vs 611 ms) | giữ 3,3M; TL_R3: recovery 611 ms (−13 %) |
| TONELOC | Attack TL_R3 | τ63 1,1 ms (spec 0,5) | SPICE | — | trên (×2,2) | gap **G6** mới, không fit lần 3 |
| TONELOC | R_PADS/R_PADG = TL_SC_GAIN | 4k/1k (4k không có trong BOM) | fit threshold −17 dBu (tính tay từ "GR 10–30 dB") | PLACEHOLDER | trên (đặt threshold) | giữ; BOM còn 8.8k ×2, 9.1k, 1k, 1.2k, 330, 1 nF chưa có vị trí |
| TONELOC | Topology sidechain (G2, hyp B đã duyệt) | bỏ Q3 | BOM thiếu 22k/470k/120k | UNVERIFIED | trên | **ghi nhận:** BOM vẫn có 330 Ω + 1 nF = R_E3, C_BE3 của Q3; 9.1k/330 = +29 dB ≈ gain Q3 → hyp C (NE5532 thay transistor Q3). Đổi topology, cần Thang duyệt, chưa chạy |
| TONELOC | TL_IO_GAIN | +15,2 dB | tính để unity ("roughly unity" DIYRE) | PLACEHOLDER | trên nếu sai | giữ (phụ thuộc G2) |
| TONELOC | 2N5458 | Central 2N5457 card, VTO/BETA theo typ onsemi (IDSS 6 mA, VGS −3,5 V @200 µA: trích bằng pdfplumber, khớp); fit Vp 4,1 V | onsemi 2N5457/D Rev 6 | PLACEHOLDER (proxy+fit) | trên (mạch rất nhạy Vp) | giữ; kiểm biên: gm0 = 2,93 mS trong dải |Yfs| 1,5–5,5 mS (typ 4,0) |
| TONELOC | TIS93 → PN2907A | Central PN2907A rev A | trùng từng tham số với file Central; BOM dùng PN2907A | VERIFIED | — | không |
| TONELOC | 2N5088 | Central rev A | BOM "CEN 2N5088" | VERIFIED | — | không |
| TONELOC | Rail ±16 V | slot | Designer's Toolkit (trước dẫn strip cũ, đã gỡ) | VERIFIED | — | sửa DECISIONS, REPORT |
| TONELOC | Lõi chạy thẳng +16 V (H3a, G3) | A+ = 16 V | tính tay | UNVERIFIED | trên (recovery 663 → 272 ms khi đổi 9 → 16 V) | giữ gap G3; nhiều khả năng là gốc của G6 |
| TONELOC | NE5532 clip | ±13,5 → ±14 V | onsemi NE5532/D Rev.2 (trước dẫn strip cũ/±15 V) | UNVERIFIED (nội suy ±16 V) | dưới (0,3 dB ở biên) | sửa DECISIONS |
| TONELOC | Tải Palette | 15,4k…22,8k | Palette PDF (trước dẫn strip cũ) | VERIFIED-ảnh | dưới (NE5532 ra) | sửa DECISIONS |
| TONELOC | "Chỉnh bằng tai/ABX so strip cũ" | — | — | — | — | bỏ: strip cũ không phải mốc (Thang) |
| TONELOC | τ63 release TL_R1/TL_R2 | 195/755 ms | script lấy điểm đầu từ cửa sổ vắt qua bước | sai số đo | — | sửa script; số "trong 2 dB" không bị ảnh hưởng |
| TONELOC | static_TL_R1.csv | header ghi TL_B2 933d3723 | so bằng script: mạch trùng TL_R1 (0 row khác) | VERIFIED | — | ghi nhận |
| TONELOC | FR so plot hãng | NOT RUN | plot hãng (không ghi mức/núm) | — | có thể trên (plot −3,7 dB @1k so ~80 Hz) | giữ NOT RUN |
| MOJO | Trị số R | khớp 7/7 nhóm | mojo-sorting-2.1.pdf, tách tự động | VERIFIED | — | không |
| MOJO | C, D, IC | khớp | sorting 2.1 (text pdfplumber) | VERIFIED | — | không |
| MOJO | Nối switch | MOJO_R1 | toạ độ vector PDF (phiên trước) | VERIFIED | — | không |
| MOJO | BAT42 IS/N/RS | 6,671e-8 / 1,0495 / 3,219 Ω | Vishay 85660 Fig.2 (path vector), chạy lại `bat42_fit.py` ra cùng số | VERIFIED nguồn | kiểm giữ lại: VF 10 mA 356 mV ≤ 400 max, 50 mA 528 ≤ 650; 200 mA 1049 > 1000 (ngoài vùng dùng, Imax ≈ 14 mA) | không |
| MOJO | BAT42 CJO/M/VJ | card ST | ST V8 | VERIFIED nguồn | dưới (7 pF·1k → 23 MHz) | không |
| MOJO | BAT42 hãng trong kit, spread, nhiệt | typ 25 °C | — | UNVERIFIED | giữa: VF typ 354 vs max 400 mV @10 mA ≈ dời knee ~1 dB mức | giữ gap |
| MOJO | kVsat NE5532 | ±14 V | onsemi NE5532/D Rev.2 (trước: giả định) | UNVERIFIED (nội suy) | dưới (chỉ điểm đã ghi là fixture) | sửa sync_map, DECISIONS |
| MOJO | kRload | 11,45k…22,67k | Palette PDF | VERIFIED-ảnh | dưới cho FR; thump τ63 0,46–0,69 s theo drive (đã mô hình theo drive) | không |
| MOJO | Plot FR/HD hãng | NOT AVAILABLE | — | — | — | không |

## Fit: phương pháp và luật

| Tham số | Fit bằng gì | Điểm | Đích | Đúng luật Fit? |
|---|---|---|---|---|
| BAT42 IS/N/RS | least squares Shockley+RS trên path vector Fig.2 | 13 (0,01–100 mA) | đường cong typical hãng của chính BAT42 | Có. Phần kiểm giữ lại (bảng VF max) chưa ghi trước, ghi ở audit này |
| 2N5458 Vp | sweep 8 giá trị Vp, IDSS giữ typ | recovery 1 số | spec M62V 700 ms (donor, Toneloc "FST = original") | Một phần: fit trên mạch 9 V M62V, mạch sau đó đổi |
| TL_SC_GAIN | 2 lượt (1,5k sai chiều, 4k) | threshold 1 số | −17 dBu tính tay từ "GR 10–30 dB" | Một phần: đích không phải số công bố trực tiếp |
| TL_REL | 1 trị số đặt (3,3M) | recovery 1 số | spec M62V 700 ms (cùng đích với Vp) | Không: tham số thứ hai cho cùng một đích |

## Nguồn đã thử (đếm theo vấn đề, tối đa 2 lượt/vấn đề)

| Vấn đề | Đã thử | Kết quả |
|---|---|---|
| BC557C | Cordell (phiên trước); Nexperia BC557/B/C (404); Nexperia BC857C | **có card hãng BC857C** |
| 2N5458 | Central model list, onsemi (phiên trước); tìm ".model 2N5458", Central 2N5458 SPICE (audit) | không có; dừng |
| NE5532 swing | TI SLOS075K (bỏ swing); onsemi NE5532/D Rev.2 | **có** |
| BAT42 | ST V8, Diodes BAT42W, Vishay Fig.2 (phiên trước) | đủ |
| Toneloc schematic | DIYRE 1.0/2.0, Tonecraft, Reverb, GroupDIY, manualmachine (Cloudflare) (phiên trước) | không có; không thử lại |
| Chưa thử | LTspice/KiCad libs (không cài trên máy, tải cần duyệt); onsemi "CAD Model" 2N5458 (modal động, không lấy được link); OCR cho PDF vector (cần cài gói) | — |

## Sửa file trong lượt này

- FA38: DECISIONS (BC557C đóng; tải Palette gỡ strip cũ, số 0,057 dB), REPORT (Ghi nhận 4, 2 dòng Yêu cầu), sync_map kRload; `spice/models/Nexperia_BC857C.txt`, `models_vendor.lib`, `fa38_spice.py` (hỗ trợ card .SUBCKT); `spice/out_pnp_BC857C/`.
- TONELOC: `netlist/TL_R3.net` ff8ebbde; DECISIONS (gate → TL_R3, Block 5, G4 đóng, G6 mới, gỡ strip cũ, NE5532 ±14 V); REPORT (header, Thay đổi, Yêu cầu); `toneloc_spice.py` (sửa τ63 release); `spice/hyp/TL_R3_bom1M.net`, `TL_R3_rel3M3.net`; `out/*TL_R3*`.
- MOJO: sync_map kVsat, DECISIONS gap swing; `ref/onsemi_NE5532-D_rev2_2013.pdf`.
- SPICE đã chạy (lý do nêu trước): FA38 THD với BC857C (quyết định đóng gap BC557C); Toneloc TL_R3 step + static với R_REL 1M và step với 3,3M (quyết định cap theo BOM có giữ timing không, và mặc định TL_REL cho DSP).
