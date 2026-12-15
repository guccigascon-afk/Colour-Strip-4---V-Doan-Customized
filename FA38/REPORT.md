# FA38 Colour (golden = đích, không mod) | Mở đầu HW | netlist FA38_R1.net 5d585125

Netlist trước: không có (bản đầu). Tool: `gmk.py ac` 0.4.1, ngspice 47 (portable, `FA38/tools/ngspice`, chạy với `ngbehavior=psa` để đọc card PSpice).
Model (`spice/models_vendor.lib`, file gốc không sửa trong `spice/models/`):
- 2N3019, 2N2905A: **file model của Central Semiconductor** (rev A 2010, link "Spice Model" trên trang sản phẩm Central).
- BC550C, BC560C, 1N4148C: **thư viện Cordell Audio 04/2011** (card công bố, không phải hãng; Cordell ghi là dựa trên linh kiện Fairchild).
- BC557C: không tìm thấy card công bố nào → dùng card BC560C (BC560 là bản low-noise cùng họ BC557). **Giả định.**
- Kết quả chạy trước bằng model proxy tự viết (tham số điển hình từ trí nhớ, không có nguồn) giữ ở `spice/out_proxy/` chỉ để so; không dùng.

Phạm vi: golden netlist FA38_R1, `.op`, `.ac`, transient soul suite (STRIP_PLAN §2 #2–4, §3). PALETTE_SLOT bỏ theo Thang (2026-12-02: tái dùng Palette của các strip đã chạy).

## Thay đổi

Không có (golden = schematic Rev1.0).

| Ref | Cũ → mới | Node | Lý do / nguồn |
|---|---|---|---|

## Golden netlist

- Topology từ `schematics/FA38_1.0_Schematic.pdf` (render vector, phóng to). Hai điểm đã kiểm: D1/D2 nối tiếp, điểm giữa **không** nối OUT_AMP (không có chấm); R8 nối FB, dây T3C cắt ngang không nối.
- Trị số đối chiếu một lần với `fa38-sorting-1.1.pdf`: khớp toàn bộ 16 R, 11 C, 6 BJT (BC550C ×2, BC557C ×2, 2N3019, 2N2905A), 2 × 1N4148. LED "R" 82k / "B" 270k chỉ cho LED, ghi là LEDR/LEDB.
- `audit_netlist.py`: 39 rows, 24 nets, 0 lỗi, PASS.

## Kết quả

Điều kiện chung (fixture, `sync_map.tsv`): nguồn lý tưởng + 0,1 Ω (op-amp drive Palette), RL = 23 kΩ tại OUT, V+ = +16 V, rshunt 1e12. Mức dBu sine RMS tại FA38 IN (= Colour IN, sau drive). Neo: 0 dBFS = +18 dBu ở input Palette → +12 dBu trong slot ở drive 0.

| Tiêu chí (ghi trước) | Đo (SPICE, model hãng/Cordell) | So proxy cũ | Trạng thái |
|---|---|---|---|
| Bộ chuyển netlist → deck khớp `gmk ac` (mạng passive AMP→OUT, BJT/diode open) | lệch 0,000 dB, pha 0,001° (`out/checkac_ear.txt`) | — | PASS |
| `gmk ac` IN→OUT trên FA38 | mọi transistor là OPEN trong `gmk ac` → không có đường tín hiệu; FR lấy từ ngspice `.ac` | — | NOT AVAILABLE |
| `.op` khớp tính tay STRIP_PLAN (E1 ≈ 8,87 V, AMP ≈ 7,9 V) | B1 9,44; E1 8,90; B3 7,22; FB 7,77; AMP 8,18 V; VAS 7,62 V; I(V+) 4,60 mA; **idle T5 0,12 mA / T6 0,037 mA** (`out/op.txt`) | idle 0,34 / 0,25 mA | PASS |
| FR IN→OUT, RL 23k | 1 kHz −0,15 dB; 20 Hz −0,02, 20 kHz −0,10 dB so 1 kHz | `gmk ear` vs proxy: 0,009 dB, BỎ QUA | PASS |
| THD-vs-level 100 Hz / 1 kHz, −20…+20 dBu, H2…H7 | **Mức thấp có méo crossover**: −20 dBu THD 0,007–0,008 %, H3 −83…−84 dBc; −10…+10 dBu THD 0,014–0,019 %, H2 ≈ −77…−79, H3 −78…−90 dBc. +12 dBu: THD 6,8 %, H3 −25 dBc trội, H2 −42. +14: H2 −40 / H3 −17. +16: H2 −29 / H3 −14; tầng vào CFP clip từ +16 dBu. 100 Hz ≈ 1 kHz (`out/thd.csv`) | proxy: mức thấp sạch hơn ~10–20 dB, vùng clip gần như trùng | PASS (đã đo) |
| Điểm clip | giữa +10 và +12 dBu tại IN (0,78 dB nén ở +12) | trùng | PASS (STRIP_PLAN ước +8…9) |
| IMD SMPTE 60 Hz + 7 kHz 4:1, 3 mức | −10: 0,061 %; 0: 0,070 %; +8: 0,149 % (`out/imd.csv`) | proxy 0,0035 / 0,047 / 0,049 % | PASS (đã đo) |
| Bass burst 40 Hz +12 dBu 300 ms → im lặng: offset trôi, H2(t) | C5 node lệch −18,6 mV, τ63 0,49 s; OUT DC thump 0,143 V đỉnh, 23 mV ở 0,5 s, < 2 mV sau 1,3 s. Probe 1 kHz −20 dBu: **H2 −78,6 dBc ngay sau burst → −87,5 dBc sau ~0,3 s** (H3 −101 → −83), gain probe lệch < 0,002 dB (`out/burst_*.csv`) | proxy: H2 probe gần như không đổi | PASS (đã đo) |
| Ảnh hưởng tải Palette (23k vs 3k) | 3k: −0,88 dB vs −0,15 dB, 0,74 dB rộng băng → SỬA nếu tải thật là 3k | trùng | GHI (Ghi nhận 3) |

Audit netlist: PASS (`python ..\gear_mod_kit\tools\audit_netlist.py netlist\FA38_R1.net`).

### Ghi nhận (ngoài tiêu chí, khối soul luôn ghi)

1. **Clip (#2)**: gần đối xứng, H3 trội ở +12 dBu, H2 lên ở clip sâu (≥ +14). Kết luận này giống nhau giữa hai bộ model, vì clip do rail và bootstrap quyết định. Giả thuyết "clip bất đối xứng → H2 wooly" của STRIP_PLAN vẫn không được SPICE xác nhận.
2. **Bias dynamics (#3) có thật nhưng nhỏ**: sau bass burst, C5 lệch ~19 mV và H2 của tín hiệu nhỏ tăng ~9 dB rồi hồi trong ~0,3 s. Vẫn dưới ngưỡng tai trong bảng (H2 −79 dBc < −60). Đây là "bloom" duy nhất SPICE thấy; nó đi qua tầng crossover, nên DSP phải giữ state cap thật và tầng ra class-AB, không thay bằng waveshaper tĩnh.
3. **Crossover là đặc tính mức thấp**: với model hãng, idle T6 chỉ 37 µA (bias 2 × 1N4148 + 33 Ω), nên méo crossover ≈ 0,01–0,02 % ở mọi mức dưới clip, IMD tới 0,15 %. Con số này nhạy với model (proxy cho kết quả sạch hơn hàng chục dB), nên đây là phần ít chắc nhất. Card BC560C thay BC557C ảnh hưởng T2/T3 (tầng vào và tầng so sánh), ít ảnh hưởng idle tầng ra. Kiểm độ nhạy (`spice/out_vendord2`, đổi card 1N4148 sang IS 2,52n N 1,752): idle T6 37 → 19 µA; THD @1 kHz 0 và +10 dBu vẫn ≈ 0,01–0,02 %; H3 @−20 dBu −83 → −78 dBc; IMD 0,061/0,070/0,149 % → 0,083/0,123/0,037 % (đổi tới 4×, không đơn điệu); clip +12 dBu trùng tới 0,01 dB. Vậy: có méo crossover cỡ 0,01–0,02 % là chắc theo cả hai card; con số IMD và H2/H3 mức thấp chỉ đúng cỡ ±5 dB.
4. **Tải FA38 (sửa 2026-12-03):** VR x.2 là pot chia áp, không phải rheostat → tải 15,4k…22,8k theo drive; gain lệch 0,057 dB giữa hai đầu (dưới ngưỡng tai). Giả định "3k + Rf, lệch 0,74 dB" trước đây SAI. Fixture 23k giữ nguyên.
5. Node C34 (giữa C3/C4) không có đường DC; fixture cần rshunt 1e12 để `.op` hội tụ. DSP cũng cần cho node này điều kiện đầu (0 V như SPICE).
6. Sửa lại báo cáo trước: lần đầu em ghi "model hãng tải bị 403". Thực tế lúc đó em chỉ thử vài URL Nexperia tự đoán, sai nhà sản xuất; model Central và Cordell lấy được bình thường.

### Đối chiếu với bằng chứng ngoài (2026-12-03)

Nguồn đã đọc: manual + troubleshooting FA38 (manuals.diy.re: **không có test-point voltage**, chỉ hướng dẫn lắp); trang sản phẩm DIYRE (mô tả hãng + 17 review, đọc trang 1); Gearspace "DIYRE Colour Modules… Who's Got them" trang 16–19 (lọc FA38); GroupDIY Trident A-Range threads (không có số đo cho tầng này). Không tìm được số đo FR/THD/bias nào của FA38 thật. FA38 = mạch channel strip Trident A-Range ("Aubergine"), thiết kế Ken Pearsall (Fetish Audio).

| Nhận xét (nguồn, hạng) | SPICE nói gì | Khớp? |
|---|---|---|
| "class-A transistor circuit" (hãng) | các tầng khuếch đại T1–T4 class A; tầng ra T5/T6 class AB idle 0,02–0,12 mA (model), không thể class A với tải 1,24 kΩ ở mức clip | Một phần: đúng cho tầng khuếch đại, không cho tầng ra |
| "wooly, bass-heavy saturation" ở gain cao (hãng); "pushes low end", "fat" (Gearspace); "breaks up well on guitars and bass" (review) | `hfclip`: bass 60 Hz + tone 5 kHz thấp hơn 12 dB. Khi bass clip, tone 5 kHz mất 3,5 dB ở +12 dBu, 6,5 dB ở +14, trong khi bass chỉ mất 1,1 / 2,4 dB; sideband quanh 5 kHz lên −6 dBc ở +12 (`out/hfclip.csv`). Tức là khi clip, phần cao bị cắt/nhoè mạnh hơn phần trầm → cân bằng nghiêng về bass | **Khớp** về cơ chế (clip cứng, gần đối xứng). Không cần giả thuyết bias shift |
| "softens high end, tames brightness" (review) | FR tuyến tính phẳng (−0,1 dB @20 kHz) → không phải do EQ; chỉ giải thích được bằng cơ chế trên khi peak chạm clip | Khớp có điều kiện (chỉ khi peak ≥ +10 dBu tại slot) |
| "weight and grit 350–2K at lower levels" (review) | dưới +10 dBu méo chỉ 0,01–0,02 % (crossover), dưới ngưỡng tai | Chưa khớp nếu "lower levels" thật sự dưới clip. Với neo 0 dBFS = +18 dBu, peak −8 dBFS ở drive 0 đã tới +10 dBu, nên có thể peak đang clip nhẹ |
| "a bit noisy past ~60% drive", ồn hơn các colour khác (review, 2 module) | `noise`: FA38 riêng ồn ra −116 dBu (20 Hz–20 kHz, không weight) → rất thấp; model không có flicker noise (KF = 0) | **Không giải thích được** bằng FA38 riêng. Có thể do tương tác gang trim Palette (xem Ghi nhận 4) hoặc flicker/popcorn noise của transistor thật. Gap |

### Donor Trident A-Range ("Aubergine") so với FA38 (2026-12-03)

Nguồn: schematic module kênh Trident ED3162, ngày 3-4-79 (Waltzing Bear, waltzingbear.com/Schematics/Trident.html; bản scan 2103×1556, trị số đọc được nhưng mờ, crop ở `ref/`). Spec bản reissue: user guide Trident Audio Developments / PMI (a_range_user_guide_4.pdf).

Module A-Range có ba line amp discrete cùng một kiểu mạch: INPUT LINE AMPLIFIER (Q29/Q30/Q24/Q25), EQ OUTPUT LINE AMP và CHANNEL OUTPUT LINE AMPLIFIER (Q4/Q5/Q3/Q6). FA38 chép đúng kiểu mạch này:

| Phần mạch | Trident A-Range (schematic, đọc từ scan) | FA38 (netlist) | Nhận xét |
|---|---|---|---|
| Tầng vào | PNP BC416, feedback vào emitter | T3 BC557C, feedback vào emitter | Giống. BC416 → BC557C là bản thay hiện đại cùng loại PNP low-noise |
| VAS | NPN BC413, Miller C 27 pF | T4 BC550C, C8 47 pF (+ C7 220 pF quanh R9) | Giống kiểu; FA38 bù tần cao mạnh hơn |
| Tầng ra | RCA 40361 / 40362 (TO-39), R emitter 27 Ω | 2N3019 / 2N2905A (TO-39), 33 Ω | Giống kiểu. 2N3019/2N2905A là bản thay hợp lý của 40361/40362 |
| Bias tầng ra | 2 diode nối tiếp | D1, D2 + R12 33 Ω | FA38 thêm R12 |
| Bootstrap | 6,8k + 15k + 22 µF | R11 6,8k, R10 15k, C6 22 µF | **Trùng trị số** |
| Feedback | 4,7k từ ra về emitter | R9 4,7k | Trùng. Nhánh xuống đất Trident: 6,8k + 220 µF (input line amp, đọc mờ) và trimmer ở channel output amp; FA38 R8 4,7k + C5 220 µF → gain 2 |
| Buffer CFP T1/T2 phía trước | không có trong 3 line amp | có | FA38 thêm |
| Pad 620 Ω / 620 Ω ở ra | không | có | FA38 thêm để về unity trong slot |
| Nguồn | module tự ổn áp từ rail console, hai khối "REGULATED SUPPLY", một khối ghi 24 V (khối kia đọc giống 44 V, không chắc) | +16 V một rail (slot Colour) | **Khác lớn nhất** |

Headroom (tính tay, giả định swing tỉ lệ với rail; rail nào nuôi line amp trên scan chưa đọc chắc):

| | Rail | Clip tại AMP (ra line amp) | Nguồn |
|---|---|---|---|
| FA38 | +16 V | khoảng +17 dBu (clip +10…+12 dBu tại IN, gain 2) | SPICE |
| Trident nếu line amp chạy 24 V | +24 V | khoảng +20,5 dBu | tính tay, UNVERIFIED |
| Reissue | không công bố | max vào +24 dBu, THD < 0,05 % ở +4 dBu, peak LED +15 dBu | hãng |

Kết luận: FA38 dùng đúng mạch line amp discrete của Trident (topology và trị số bootstrap/feedback trùng), nên FR phẳng và THD thấp dưới clip là đúng chất máy gốc. Phần "colour" bão hoà mà review mô tả đến từ việc chạy mạch đó trên +16 V: FA38 clip sớm hơn máy gốc ít nhất 3–4 dB. Trên console, mạch này hiếm khi clip. FA38 cố tình (hoặc do slot) đẩy nó vào vùng clip. Không cần mod: đích là FA38, không phải console.

Plugin và clone DIY khác: chưa tra (plugin là model, không phải bằng chứng về máy thật).

NOT RUN: FR impulse −40 dBFS theo drive 0/50/100 % (thuộc Palette + DSP). NOT AVAILABLE: capture máy thật. (BC557C: card hãng Nexperia BC857C, audit 2026-12-03.)

## Yêu cầu

| Yêu cầu | Bằng chứng | Trạng thái |
|---|---|---|
| Golden netlist FA38_R1 từ schematic | netlist/FA38_R1.net 5d585125, audit PASS, đối chiếu sorting 1.1 | PASS |
| Golden netlist PALETTE_SLOT | bỏ theo Thang 2026-12-02 (tái dùng Palette các strip cũ) | NOT RUN |
| gmk ac | `gmk.py ac` chạy; BJT là OPEN nên chỉ dùng để kiểm bộ chuyển deck (0,000 dB) | PASS |
| ngspice .op | spice/out/op.txt | PASS |
| ngspice .ac (thay gmk ac cho mạch BJT) | spice/out/ac_load23k.csv, ac_load3k.csv | PASS |
| Transient soul suite §2 #2 (clip, THD-vs-level) | spice/out/thd.csv | PASS |
| Transient soul suite §2 #3 (bass burst, bias recovery) | spice/out/burst_summary.csv, burst_probe_h2.csv | PASS |
| §2 #4 input CFP BW | .ac −0,10 dB @20 kHz (cả mạch) | PASS |
| IMD SMPTE §3 | spice/out/imd.csv | PASS |
| Model linh kiện hãng | Central 2N3019/2N2905A, Cordell BC550C/BC560C/1N4148C (spice/models/) | PASS |
| Card BC557C | card hãng Nexperia BC857C (SOT23 BC557C) thay BC560C: `spice/out_pnp_BC857C/thd.csv`, lệch < 1 dB mọi mức (audit 2026-12-03) | PASS |
| Bằng chứng ngoài (manual, review, forum) đối chiếu SPICE | mục "Đối chiếu với bằng chứng ngoài", out/hfclip.csv, out/noise.csv | PASS |
| Donor Trident A-Range: schematic gốc, spec reissue, so topology | mục "Donor Trident A-Range", `ref/trident_arange_ED3162_*.png` | PASS |
| Độ nhạy card BC557C (2N5087C, 2N3906C thay BC560C) | `spice/out_pnp_2N5087C/`, `out_pnp_2N3906C/` thd/imd/noise/op: dưới clip lệch dưới ngưỡng tai; tại clip H2 −50 thay −42 dBc | PASS |
| Đóng gap tải Palette | schematic Palette mkII Rev E (đọc ảnh 8×): VR x.2 pot chia áp, tải 15,4k…22,8k, lệch 0,057 dB (sửa 2026-12-03; bản "3k…23k" cũ sai) | PASS |
| Số đo máy thật FA38 (FR, THD, bias) | manual không có test point; review/forum chỉ định tính | NOT AVAILABLE |

## Tái chạy

Từ `FA38/`: `python spice\fa38_spice.py op|ac|checkac|thd|imd|burst` (tùy chọn `--models vendor|proxy`, `--load`, `--levels`, `--freqs`). Deck sinh từ netlist: `spice/out/*.cir`; `spice/out/.spiceinit` đặt `ngbehavior=psa`. Toàn bộ suite ≈ 8 phút.
