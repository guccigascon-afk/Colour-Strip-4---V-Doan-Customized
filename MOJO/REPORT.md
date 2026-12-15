# Mojo Maestro Colour 2.2 (golden = đích, không mod) | Mở đầu HW | netlist MOJO_R1.net 97aa8f69

Netlist trước: không có (bản đầu). Tool: `gmk.py ac` 0.4.1, ngspice 47 portable (`FA38/tools/ngspice`, `ngbehavior=psa`).
Phạm vi: golden netlist, gap map, model BAT42 từ nguồn hãng, `gmk ac` 4 mode, SPICE soul suite của clipper (khối soul STRIP_PLAN #9).

## Thay đổi

Không có (golden = schematic Rev 2.2).

| Ref | Cũ → mới | Node | Lý do / nguồn |
|---|---|---|---|

## Golden netlist

- Topology từ `ref/Mojo_Maestro_2.2_Schematic.pdf`. Nối switch đọc từ **toạ độ path vector** trong PDF, không chỉ nhìn ảnh:
  SW1.2 chung = anode D2, pin 4 = CLIP (SYM), pin 6 nối về chính chân chung (ASYM: D2 hở). SW2.1 chung = 0V, pin 1 = R4 150R (MOJO), pin 3 = R3 1,6k (GLUE). SW2.2 chung = 0V, pin 4 = C1 (MOJO: C1 xuống đất), pin 6 = 0V (GLUE: C1 hở). SW1.1 không dùng (mọi chân về 0V). Vị trí vẽ = SYM + MOJO.
- Trị số đối chiếu một lần với `ref/mojo-sorting-2.1.pdf`: khớp toàn bộ 7 R tín hiệu, 2 R LED (R 47k, B 330k), C1 .039µ 2A393J, C2 100µ/25V, CB1/CB2 .1µ, D1/D2 BAT42, IC1 NE5532, 2 DPDT.
- Không có tụ vào: IN DC-coupled, R1 10k xuống đất.
- `audit_netlist.py`: 21 rows, 16 nets, 0 lỗi, PASS.

## Model linh kiện

| Linh kiện | Dùng | Nguồn | Trạng thái |
|---|---|---|---|
| BAT42 | IS 6,671e-8 A, N 1,0495, RS 3,219 Ω (`spice/models_vishayfit.lib`) | fit 3 tham số trên đường cong typical 25 °C, **Vishay 85660 Rev 2.2 Fig. 2**; curve lấy thẳng từ path vector trong PDF (`spice/bat42_fit.py`, `spice/bat42_vishay_curve.csv`): lệch ≤ 3,0 mV từ 0,01 đến 20 mA, 13 mV ở 50 mA. Thoả spec max VF 400 mV @10 mA, 650 @50 mA (Vishay, Diodes DS11001) | VERIFIED nguồn (plot hãng), fit tính tay |
| BAT42 card ST (`spice/models/ST_SIGNAL_SCHOTTKY_V8_BAT42.lib`, chép nguyên văn từ zip ST V8) | **không dùng** | IS 481 µA, N 5,0: chỉ khớp vùng ≥ 10 mA. Ở 1 mA cho VF 0,145 V (đường cong hãng 0,262 V); ở 0 V là điện dẫn 3,7 mS (≈ 270 Ω), dòng ngược 480 µA so với spec ≤ 0,5 µA | Bỏ, lý do đo bên dưới |
| BAT42W card Diodes Inc (IS 87,5 µA, N 3,51) | không dùng | cùng lỗi (≈ 1 kΩ ở 0 V); lại là gói SOD-123 | Bỏ |
| NE5532 | op-amp lý tưởng hành vi, A 1e5, ra giới hạn ±14 V (tanh) | TI SLOS075K (12/2025): A_VD 100 V/mV typ, unity-gain BW 12 MHz typ → IC1.2 (noise gain 1,45) còn ≈ 52 dB vòng ở 20 kHz, sai gain < 0,02 dB; I_OS 38 mA typ, dòng ra tối đa ≈ 12 mA (MOJO, drive max); abs max ±18 V (rail ±16 V OK); V_ICR ±13 V typ. Rev K **đã bỏ** spec swing ra, nên ±14 V ở ±16 V là giả định (UNVERIFIED) | Giả định; chạm ở ASYM ≥ +20 dBu và mọi mode +22 dBu |
| C1, C2, R | như netlist | schematic | VERIFIED |

Vì sao phải chạy SPICE: chọn card BAT42 đổi kết quả tới 10 dB gain và 1 bậc độ lớn THD (bảng dưới); cần mốc phi tuyến 4 mode cho DSP (khối soul); ASYM tạo DC đi qua C2 (có nhớ) không tính tay gọn được.

## Kết quả

Fixture (`sync_map.tsv`): nguồn + 0,1 Ω (op-amp drive Palette), RL 23 kΩ tại OUT cho thd/hf/ac (RL chỉ đổi HPF C2 dưới 0,3 Hz, op-amp ra ≈ 0 Ω nên gain băng audio không phụ thuộc RL); burst chạy RL 11,45k và 22,67k (tải thật slot 3, xem Ghi nhận 9), ±16 V. Mức dBu sine RMS tại Mojo IN. Neo: 0 dBFS = +18 dBu ở input Palette → +12 dBu trong slot ở drive 0. Phân tích harmonic tại AMP (trước C2).

| Tiêu chí (ghi trước) | Đo | Trạng thái |
|---|---|---|
| Tính tay gain nhỏ 1 + R6/R5 = +3,254 dB, phẳng ở GLUE | `gmk ac` +3,255 dB, phẳng 10 Hz–40 kHz ±0,002 dB (`spice/out/gmkac_*.csv`) | PASS |
| LPF MOJO 1/(2π·R2·C1) = 4,08 kHz (manual: "4kHz") | −3 dB so LF ở 4,07 kHz (`gmk ac`, diode hở) / 4,09 kHz (ngspice, diode ở 0 V); mức tuyệt đối −0,71 dB @4,99 kHz (LF +3,25 dB) | PASS |
| Deck ngspice sinh từ netlist khớp `gmk ac` (4 mode) | lệch 0,022–0,043 dB rộng băng, pha < 0,33° (do điện dẫn diode ở 0 V + RL) → BỎ QUA (`spice/out/checkac_ear.txt`) | PASS |
| Phép thử phân biệt card BAT42 | card ST: gain nhỏ −0,70 dB (SYM_GLUE) và −9,85 dB (SYM_MOJO) thay vì +3,2 → gmk ear "SỬA" 4/4 mode (`spice/out_st/checkac_ear.txt`); THD SYM_GLUE +12 dBu 0,14 % thay vì 1,54 % | PASS (loại card ST) |
| THD-vs-level 4 mode, 100 Hz / 1 kHz, −40…+22 dBu | `spice/out/thd.csv`, trích bên dưới | PASS (đã đo) |
| Mojo LPF theo mức (bass 100 Hz + 5 kHz −20 dB) | 5 kHz so bass: −4,0 dB ở −60 dBu → −2,1 dB ở +12 dBu (`spice/out/hf.csv`) | PASS (đã đo) |
| ASYM DC qua C2: burst 100 Hz +12 dBu 300 ms → im lặng | DC tại AMP trong burst +0,71 V (GLUE) / +1,58 V (MOJO). Sau burst OUT thump GLUE −0,30 V (RL 11,45k, drive 0) / −0,24 V (22,67k, drive max); MOJO −0,78 / −0,65 V; τ63 GLUE 0,534 / 0,694 s (tính tay C2·(R7∥RL) 0,534 / 0,694), MOJO 0,46 / 0,58 s (`spice/out/burst.csv`) | PASS (đã đo) |

Trích THD @1 kHz (gain dB / H2 / H3 dBc / THD %). GLUE không nhớ nên 100 Hz trùng 1 kHz; MOJO lệch < 0,3 dB do C1.

| In dBu | SYM_GLUE | ASYM_GLUE | SYM_MOJO | ASYM_MOJO |
|---|---|---|---|---|
| −30 | +3,20 / — / −69 / 0,03 | +3,23 / −61 / −75 / 0,09 | +2,95 / — / −71 / 0,03 | +2,98 / −62 / −77 / 0,08 |
| −20 | +3,08 / — / −45 / 0,60 | +3,17 / −44 / −51 / 0,71 | +2,83 / — / −45 / 0,54 | +2,91 / −44 / −51 / 0,67 |
| −10 | +1,85 / — / −28 / 4,3 | +2,58 / −26 / −34 / 5,4 | +0,19 / — / −20 / 10,3 | +1,70 / −20 / −27 / 11,1 |
| 0 | +0,32 / — / −29 / 3,9 | +1,91 / −21 / −37 / 8,8 | −5,34 / — / −16 / 16,9 | −0,21 / −13 / −27 / 23,1 |
| +12 (drive 0, 0 dBFS) | −0,55 / — / −38 / 1,5 | +1,56 / −20 / −46 / 9,9 | −10,52 / — / −20 / 11,6 | −1,36 / −11 / −33 / 29,1 |
| +18 | −0,73 / — / −43 / 0,9 | +1,49 / −20 / −51 / 10,1 | −12,06 / — / −24 / 7,8 | −1,61 / −11 / −35 / 30,3 |

"—" = H2 dưới −88 dBc (chỉ nhiễu số). Biên fixture: ASYM từ +20 dBu IC1.2 chạm ±14 V giả định (nửa dương không qua bộ chia: 10,96 Vpk × 1,45 = 15,9 V), thấy ở H2/H3 nhảy bậc trong `thd.csv`; +22 dBu mọi mode: IC1.1 nhận 14,1 Vpk, vượt V_ICR ±13 V typ. Các điểm này không dùng so đích; trong strip chúng chỉ tới được khi drive cao và input nóng.

Audit netlist: PASS (`python ..\gear_mod_kit\tools\audit_netlist.py netlist\MOJO_R1.net`).

### Ghi nhận (khối soul, luôn ghi)

1. **GLUE không phải "càng drive càng bẩn"**: R3 1,6k nối tiếp diode làm tầng là bộ chia 1k/1,6k khi diode dẫn, nên méo là kiểu "vùng chết" quanh 0 V (≈ VF 0,2–0,3 V). THD đỉnh 4,7 % ở −6 dBu rồi **giảm** khi tăng mức (1,5 % ở +12, 0,9 % ở +18), còn gain nén từ +3,2 xuống −0,7 dB (≈ 4 dB nén mềm). Nhạc nhỏ và đuôi nốt bị méo tương đối nhiều hơn đỉnh. Bài gốc của Winer cũng nói vẫn có hiệu ứng khi Amount ở min, trừ khi tín hiệu rất nhỏ.
2. **SYM chỉ cho harmonic lẻ** (H2 < −88 dBc mọi mức), **ASYM cho H2 trội** (≈ −20 dBc GLUE, −11 dBc MOJO, gần như không đổi trên 0 dBu). Câu trên trang sản phẩm DIYRE ("SYM generates even harmonics") sai về vật lý; bài Winer viết đúng (một diode = chẵn + lẻ, hai diode = chủ yếu lẻ). DSP theo mạch, không theo câu marketing.
3. **ASYM_GLUE gần như là "gain lệch nửa chu kỳ"**: nửa dương đi thẳng (+3,25 dB), nửa âm qua bộ chia (−0,96 dB). Khớp review "Asym/glue trên bass = tube saturation" (H2 trội).
4. **MOJO mất mức lớn**: −10,5 dB ở +12 dBu (SYM), cần master trim Palette bù. Câu "Mojo pumps up the gain" của hãng là nói về méo, không phải mức ra.
5. **LPF MOJO phụ thuộc mức**: khi diode dẫn, node CLIP thấy R4 150 Ω song song nên góc LPF dời lên (5 kHz chỉ còn −2,1 dB so bass ở +12 dBu, so với −4,0 dB tín hiệu nhỏ). DSP phải giải C1 cùng diode (1 state), không đặt LPF tuyến tính trước/sau waveshaper.
6. **ASYM tạo DC, C2 nhớ**: DC tại AMP +0,7…+1,6 V khi đang clip; dừng tín hiệu thì OUT bật ngược tới −0,78 V (MOJO, drive 0) rồi hồi với τ63 0,46–0,69 s tuỳ mode và tải Palette (tức tuỳ drive). Đây là "thump"/bias recovery thật, có thể nghe ở bass. DSP giữ state C2 với RL(drive) ở Ghi nhận 9.
7. Bộ đệm vào DC-coupled: DC từ Palette đi thẳng vào clipper (lệch điểm clip). Palette đã mô hình ở strip cũ; kiểm khi ghép strip.
8. Nhiệt độ: đường 75 °C của Vishay thấp hơn 25 °C khoảng 75–90 mV ở 0,01–1 mA. Model dùng 25 °C. Spread VF từng con và hãng BAT42 trong kit (không ghi trong sorting) là dung sai, không fit.
9. **Tải Palette tại Mojo OUT (sửa giả định cũ "3k + VR x.2 = 3k…23k")**: đọc lại `schematics/Colour_Palette_mkII_Rev_E_1.0.pdf` trang 2 render 8×: VR x.2 có đủ 3 chân, đầu trên = colour OUT, đầu dưới → R6/R8/R10 3k → đất, **wiper** → SW x.2 (bypass) → slot sau. Tức VR x.2 là pot chia áp, không phải rheostat; nút giữa VR và 3k không đi đâu khác. Mojo ngồi slot 3 (thứ tự FA38 → Toneloc → Mojo), wiper VR3.2 → SW3.2 → Colour Out → trang 1: R12 10k → VR4.1∥VR4.2 (hai 20kA song song, wiper chung = pot 10k) → R14 4,7k xuống đất, wiper → U4.1+ và R13 100k.
   Tính tay: RL = R_trên + (R_dưới + 3k) ∥ Zw, Zw = 10k + R_trên4 + (R_dưới4 + 4,7k) ∥ 100k = 22,8k…24,5k (theo output trim). Drive 0 (wiper ở đầu OUT, trim = 1): RL = 23k ∥ Zw = 11,45k…11,86k. Drive max: RL = 20k + 3k ∥ Zw = 22,65k…22,67k. Slot 1/2 (wiper vào R2/R3 47k của slot sau): 15,4k…22,8k.
   Ảnh hưởng Mojo: chỉ τ của C2 (0,534…0,694 s, ngoài dung sai ±10 % nên DSP giữ RL theo drive); gain băng audio không đổi. Giả định cũ (3k ở drive 0) cho τ 0,23 s, sai 2,3×. Giả định này đến từ FA38/DECISIONS.md (handoff dùng chung) nên ảnh hưởng FA38 và Toneloc; em không sửa file của thread khác, đã báo coordinator.

### Đối chiếu bằng chứng ngoài

| Nhận xét (nguồn, hạng) | SPICE | Khớp? |
|---|---|---|
| MOJO có LPF "4kHz" (manual DIYRE, hãng) | 4,08 kHz tín hiệu nhỏ, dời lên khi clip | Khớp |
| Glue "gentle saturation", Mojo "intense, guitar-pedal distortion" (hãng) | THD SYM_GLUE ≤ 4,7 %, ASYM_GLUE ≤ 10 %, MOJO tới 18 % (SYM) / 32 % (ASYM, 100 Hz) | Khớp |
| SYM "even harmonics" (hãng) | SYM chỉ lẻ | **Không khớp**, câu hãng sai vật lý |
| Một diode = chẵn + lẻ, hai diode = chủ yếu lẻ (Winer) | đúng | Khớp |
| "Mojo + ASYM… growl and girth" (review guitar), "Asym/glue… tube saturation" (review bass), "Asymmetrical Mojo… juicy" (review 2019) | ASYM: H2 −11 / −20 dBc trội | Khớp định tính |
| "blend control from the Colour rack" (review 2024) | Palette mkII Rev E không có blend (schematic 2 trang) | Không áp dụng: rack khác, không đổi mạch Mojo |
| Plot FR/HD hãng | không có | NOT AVAILABLE |

NOT RUN: IMD SMPTE (STRIP_PLAN §3) cho Mojo: không đổi quyết định nào (clipper 1 node đã có THD-vs-level + hf), để DSP so trực tiếp với oracle nếu cần. Noise: không phải soul.

## Audit (2026-12-03, theo yêu cầu "rà soát, verify, audit rồi audit bản audit")

Vòng 1, kiểm lại mọi nguồn và số:

| Hạng mục | Cách kiểm | Kết quả |
|---|---|---|
| Schematic Mojo 2.2 | render 6× (pypdfium2) đọc bằng mắt, đối chiếu toạ độ path vector; sha file local = bản online (cf62d358…) | khớp netlist, switch đúng |
| Trị số | sorting 2.1 đọc lại (pdfplumber) | khớp mọi trị số (9 R, C1 .039µ, C2 100µ/25V, CB .1µ, BAT42, NE5532, 2 DPDT) |
| Đường cong BAT42 | số hoá 2 cách độc lập: path vector và pixel trên ảnh render | lệch < 3 mV, fit không đổi |
| Bài Winer, manual DIYRE, datasheet TI NE5532 | đọc text bằng pdfplumber/trang web, trích lại từng câu đang dẫn | đúng; datasheet TI là Rev K (12/2025), đã bỏ spec swing → sửa bảng Model |
| Review | judge.me 2 trang, đủ 11/11 | thêm 2 dòng đối chiếu |
| Bảng THD | sinh lại từ `thd.csv` | sửa 3 ô làm tròn (ASYM_GLUE +12 THD 9,9; ASYM_MOJO H3 −51 @−20, −35 @+18) |
| LPF | đọc lại `gmkac_SYM_MOJO.csv`, `ac_SYM_MOJO.csv` | sửa: −3 dB 4,07 / 4,09 kHz; −0,71 dB tuyệt đối @5 kHz (trước ghi −0,76) |
| Biên fixture | đọc H2/H3 theo mức trong `thd.csv` | sửa: ASYM chạm op-amp từ +20 dBu, không phải chỉ +22 |
| Tính tay chéo | H2/H1 ASYM, makeup 1+R6/R5, LPF, τ C2, mức tiệm cận GLUE/MOJO | khớp SPICE |

Vòng 2, audit bản audit (giả định nào ở vòng 1 chưa ai kiểm?):

| Giả định vòng 1 dựa vào | Kiểm | Kết quả |
|---|---|---|
| Tải Palette "3k…23k theo drive" (lấy từ handoff FA38, chưa đọc lại schematic) | render Palette mkII Rev E 2 trang ở 8×, đọc VR x.2, VR4 | **sai**: VR x.2 là pot; RL Mojo 11,45k…22,67k (Ghi nhận 9); burst chạy lại |
| "−0,76 dB @5 kHz" ở vòng 1 lấy từ log, không từ CSV | đọc CSV | −0,71 dB (đã sửa) |
| ±14 V swing "từ datasheet" | grep datasheet Rev K, mục Revision History | spec đã bị xoá ở Rev K → ghi giả định, sửa `sync_map.tsv` |
| Các file `ac_*.csv`, `thd.csv` chạy RL 23k | RL chỉ vào sau C2, op-amp lý tưởng | không cần chạy lại; ghi rõ ở dòng Fixture |

## Yêu cầu

| Yêu cầu | Bằng chứng | Trạng thái |
|---|---|---|
| Golden netlist Mojo không mod | netlist/MOJO_R1.net 97aa8f69, audit PASS, đối chiếu sorting 2.1 | PASS |
| Kiểm nối switch 4 mode trên schematic | toạ độ path vector PDF, mục Golden netlist | PASS |
| Soul: clipper BAT42 Schottky | spice/out/thd.csv, Ghi nhận 1–3 | PASS |
| Soul: mode Mojo diode song song C1, LPF ~4,1 kHz | gmk ac + spice/out/hf.csv, Ghi nhận 5 | PASS |
| Model linh kiện từ nguồn thật, đúng hãng | BAT42 từ Vishay Fig.2 (spice/bat42_fit.py); card ST/Diodes có nhưng sai vùng làm việc, lý do đo được | PASS |
| Tra donor gốc, hãng, review trước khi kết luận gap | bài Winer audioXpress, manual 2.x + 1.x, trang sản phẩm + 11/11 review (judge.me 2 trang), datasheet Vishay/Diodes/ST | PASS |
| VERIFIED/UNVERIFIED | bảng Model linh kiện, GAPMAP.md, sync_map.tsv | PASS |
| SPICE chỉ khi cần, có lý do | mục Model linh kiện "Vì sao phải chạy SPICE" | PASS |
| Gap map | GAPMAP.md | PASS |
| gmk ac | spice/out/gmkac_*.csv | PASS |
| Tải Palette thật tại Mojo OUT | schematic Palette mkII Rev E đọc lại ở 8×: VR3.2 là pot (không phải rheostat), RL 11,45k…22,67k; burst chạy lại; HPF C2 0,23–0,30 Hz (Ghi nhận 9) | PASS |
| Rà soát + audit + audit bản audit | mục Audit | PASS |
| Plot FR/HD hãng | trang sản phẩm không có | NOT AVAILABLE |
| IMD SMPTE | không đổi quyết định | NOT RUN |

## Tái chạy

Từ `MOJO/`: `python spice\bat42_fit.py`; `python spice\mojo_spice.py checkac|thd|hf|burst [--models vishayfit|st]` (kết quả `spice/out/`, `spice/out_st/`). Mỗi thư mục out cần `.spiceinit` với `set ngbehavior=psa`. Toàn bộ ≈ 5 phút.
