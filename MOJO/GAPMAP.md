# Gap map | Mojo Maestro Colour 2.2 (DIYRE) = đích, golden không mod | netlist MOJO_R1.net 97aa8f69

Nguồn kiến trúc đích: schematic Rev 2.2 (3/8/23) + sorting 2.1 (`ref/`). Netlist: MOJO_R1 (golden = đích).
Donor gốc của thiết kế: Ethan Winer, "You Can DIY! Build the Mojo Maestro", audioXpress 10/2017 (mạch thụ động). Dùng để hiểu ý đồ, không dùng làm trị số.

| Khối của đích | Ref | So với Winer (gốc) | Gap | Trạng thái |
|---|---|---|---|---|
| Buffer vào | R1 10k, IC1.1 follower | Winer không có (thụ động, nguồn = thiết bị trước) | Không. Zin 10k tải op-amp drive Palette, trở ra buffer ≈ 0 → LPF Mojo xác định chỉ bởi R2·C1 | VERIFIED (schematic) |
| Clipper (soul) | R2 1k, D1/D2 BAT42 đối song, R3 1,6k (GLUE) / R4 150R (MOJO), SW1 SYM/ASYM, SW2 | 1N270 Ge, R 1k / 120 Ω, núm Amount 10k | Model BAT42: card hãng (ST, Diodes) sai ở vùng làm việc → **đã đóng** bằng IS/N/RS fit đường cong typical Vishay Fig.2. Còn lại: hãng BAT42 trong kit không ghi; spread VF từng con; nhiệt độ | VERIFIED nguồn (plot hãng), fit tính tay; spread = UNVERIFIED |
| LPF Mojo | C1 39n (2A393J film) xuống đất qua SW2B | Winer 47 n | Không. fc = 1/(2π·R2·C1) = 4,08 kHz; manual DIYRE "4kHz low-pass" | VERIFIED (schematic + manual) |
| Makeup | IC1.2, R5 22k, R6 10k: +3,25 dB | Winer không có (mất mức) | Swing ra NE5532 ở ±16 V (giả định ±14 V; TI Rev K đã bỏ spec swing) chạm ở ASYM ≥ +20 dBu và mọi mode +22 dBu (drive cao + input nóng) | Giả định, ảnh hưởng chỉ ở biên |
| Coupling ra | C2 100µ, R7 10k, tải Palette slot 3: VR3.2 pot 20k + R10 3k, wiper qua R12 10k + output trim → RL 11,45k (drive 0) … 22,67k (drive max) | — | HPF 0,30–0,23 Hz; ASYM tạo DC → thump/recovery qua C2 | VERIFIED (schematic Palette mkII Rev E, đọc lại 8×), đo SPICE |
| Rail/decoupling, LED | CB1/CB2, LEDR 47k, LEDB 330k | — | Ngoài đường tín hiệu | Bỏ |
| Noise | NE5532 + R | — | Không phải soul | Bỏ ở oracle |

## Thứ tự block đề xuất

Đích = schematic nên không có block mod. Thứ tự cho DSP (theo mức nghe được):
1. Clipper + switch 4 mode (soul): nonlinear 1 node (GLUE: không nhớ; MOJO: 1 state C1).
2. Makeup + buffer: tuyến tính, gain cố định.
3. C2 + tải Palette theo drive: chỉ cần giữ state ở ASYM (DC shift).

## Bằng chứng

| Hạng mục | Trạng thái | Nguồn |
|---|---|---|
| Schematic Mojo Maestro 2.2 | schematic (= đích) | ref/Mojo_Maestro_2.2_Schematic.pdf |
| Trị số (sorting 2.1): R1/R6/R7 10k, R2 1k, R3 1.6k, R4 150R, R5 22k, R 47k, B 330k, C1 .039µ 2A393J, C2 100µ/25V, CB .1µ, D1/D2 BAT42, IC1 NE5532, 2 DPDT slide | số hãng | ref/mojo-sorting-2.1.pdf |
| Manual 2.x: SW1 SYM/ASYM, SW2 GLUE/MOJO, "MOJO mode … 4kHz low-pass filter" | số hãng | manuals.diy.re/mojo-maestro |
| Trang sản phẩm: Glue "gentle saturation", Mojo "intense, guitar-pedal distortion"; SYM "even harmonics… more aggressive", ASYM "odd and even" | hãng (định tính; câu SYM → even sai vật lý, xem REPORT) | diyrecordingequipment.com/products/mojo-maestro-passive-clipping-colour |
| Plot FR/HD của hãng | NOT AVAILABLE (trang sản phẩm không có) | — |
| Bài gốc Winer: 1 diode = odd + even, 2 diode = chủ yếu odd; "even at minimum there's still some effect" | tác giả mạch (định tính) | audioxpress.com/article/you-can-diy-build-the-mojo-maestro |
| Review (11/11 đã đọc, judge.me 2 trang): "Mojo + ASYM… growl and girth" (guitar), "Asym/glue… tube saturation" (bass), Mojo trên vocal "clarity, punch and grit", "Asymmetrical Mojo… juicy" | forum/review (định tính) | judge.me trang sản phẩm |
| Tải Palette tại Mojo OUT | schematic: VR x.2 là pot (wiper → bypass/slot sau), không phải rheostat | schematics/Colour_Palette_mkII_Rev_E_1.0.pdf trang 1–2 |
| BAT42 VF/IR/CD | số hãng: Vishay 85660 Rev 2.2 (VF ≤ 400 mV @10 mA, ≤ 650 @50, ≤ 1000 @200; IR ≤ 0,5 µA @25 V; CD 7 pF), Diodes DS11001 (cùng VF, Cj 10 pF) | ref/vishay_bat42_85660_rev2.2.pdf, ref/diodes_bat42_ds11001.pdf |
| BAT42 đường cong typical IF–VF | plot hãng (vector, đọc toạ độ path) | Vishay 85660 Fig. 2 |
| Card SPICE BAT42 | ST V8 (DO35) và Diodes BAT42W: có, nhưng sai vùng < 10 mA → không dùng | spice/models/ST_SIGNAL_SCHOTTKY_V8_BAT42.lib |
| Capture máy thật | NOT AVAILABLE | — |
