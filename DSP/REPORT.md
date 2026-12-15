# DSP 4a/4b: Oracle + sản phẩm V-Strip Colour | FA38_R1 5d585125 · TL_R4 1892b2b6 (mốc SPICE TL_R3 ff8ebbde) · MOJO_R1 97aa8f69 · Palette colour70s_G0 b14ea21c

Chuỗi: Palette mkII 3 slot, slot 1 = FA38, slot 2 = Toneloc, slot 3 = Mojo. Mức: 0 dBFS = +18 dBu. Kit 0.4.1. Ngày 2026-12-03.

## Yêu cầu

| Yêu cầu | Bằng chứng | Trạng thái |
|---|---|---|
| Dịch netlist 1:1, header sinh bằng gen_consts, không gõ tay trị số (SHADOW) | `gen/fa38_net.h` 29, `gen/tl_net.h` 46, `gen/mojo_net.h` 13, `gen/pal_net.h` 37 hằng; `gmk.py check` từng module: check_sync PASS, 0 shadow | PASS |
| Hằng ngoài netlist khai sync_map (`-`, nguồn, UNVERIFIED) | `FA38/`, `TONELOC/`, `MOJO/`, `PALETTE/sync_map.tsv` (fixture, card, NE5532 behavioural, proxy Palette) | PASS |
| Lõi mạch: MNA phi tuyến tổng quát (Newton/mẫu, trapezoid, GP BJT + CJE/CJC, JFET lv1, diode RS/CJO) | `src/mna.h`; `tools/mna_test.cpp` (chia áp, follower NPN/PNP) | PASS |
| Điểm làm việc DC so SPICE .op | FA38: AMP 8,17544 / 8,175605, B1 9,43603 / 9,435895 V (≤ 0,2 mV); Toneloc, Mojo hội tụ | PASS |
| FR tín hiệu nhỏ (impulse) vs SPICE ac, `gmk.py ear` | `verify/out/fr_*.csv`: FA38 RL 23k và Mojo 4 mode → BỎ QUA (≤ 0,053 dB, pha ≤ 0,1°) | PASS |
| FR Toneloc | TL không có `.ac` SPICE; gain dưới threshold DSP −15,21 dB tại DS vs SPICE −15,2 dB (static, cũng có trong step); chỉ một điểm, không có đường FR để so | PASS |
| Phi tuyến FA38 vs SPICE (100 Hz/1 kHz, −20…+16 dBu) | `verify/out/thd_fa38.csv`: gain lệch ≤ 0,004 dB; H2–H7 BỎ QUA, H6 @ +12 dBu lệch 1,0–1,2 dB → GHI | PASS |
| Phi tuyến Mojo vs SPICE (1 kHz, 4 mode, −30…+18 dBu) | `verify/out/thd_mojo.csv`: gain lệch ≤ 0,002 dB; H2–H7 lệch < 1 dB. SYM: H chẵn DSP −120…−235 vs SPICE −90…−149 dBc, cả hai là sàn số (mạch đối xứng), dưới ngưỡng tai | PASS |
| Burst / thump vs SPICE | FA38 40 Hz +12 dBu: OUT thump 0,1437 / 0,1431 V, FBC τ63 0,4940 / 0,4939 s. Mojo ASYM GLUE: thump, τ63 khớp 4 chữ số; ASYM MOJO: thump +1,9 %…+2,3 %, τ63 −2…−3 % | PASS |
| Timing Toneloc vs SPICE (step 1 kHz −18 → +2 dBV) | `verify/out/step_tl_fst.csv`: attack τ63 1,122 / 1,115 ms (+0,7 %); release τ63 536 / 537 ms; recovery 2 dB 610 / 611 ms; GR cuối lệch 0,02 dB. Attack "trong 2 dB" 489 / 389 ms → GHI (đuôi chậm, τ63 khớp) | PASS |
| Lớp target-fit tách, bật tắt được | 2N5458 fit (VTO −4,1, BETA 3,569e-4) mặc định; `--nofit` / `Cfg.tlFit=false` = typ | PASS |
| Palette dùng y bản hiện có | `src/palette.h` = baseline Engine70 `solve()` (trị số từ `pal_net.h`); chuỗi `src/strip.h` = baseline `run()`; tải module = Zmod theo núm | PASS |
| Render A/B | `verify/renders/*.wav` 9 file (README.txt), `verify/render_ab.log`: 0 fail Newton; cặp fit/typ 2N5458 (02/08) `gmk.py ear` null −29,7 dB, FR 0,26 dB → GHI, cần ABX của Thang | PASS |
| ABX nghe | cần Thang nghe (02 vs 08, và theo sound brief) | NOT RUN |
| VST3 vặn knob (4b) | `DSP/plugin` (JUCE, skin Palette 3 slot, engine `DSP/p4b` productOpt), build MSVC VS 18 Release: `V-Strip Colour.vst3` sha256 AC447ACC | PASS |
| pluginval (4b) | v1.0.4 (Thang duyệt tải 2026-12-03), `--strictness-level 10 --validate-in-process`: SUCCESS, `verify/out4b/pluginval_s10.log` | PASS |
| 4b rút gọn CPU, null-test từng bước | ngưỡng ghi trước: null ≤ −40 dB re oracle RMS + `gmk ear` BỎ QUA, 4 cấu hình nhạc 6 s (`verify/null4b.py`, `verify/out4b/null_*.txt`). Giữ: LU thưa (−146…−162 dB), Newton predictor + tol ×100 (−78…−109), tụ BJT/diode tiếp tuyến (−49…−62), bỏ module ngoài đường ra (trùng bit). Bỏ: tụ tuyến tính tại DC (−25 dB, NaN). Dừng: AVX2, nghịch đảo trụ (< 5 %) | PASS |
| 4b: OS 8× → 4×/2× | null −12…−24 dB (4×), −6…−15 dB (2×), chủ yếu pha lọc OS (60° @ 20 kHz); FR 4× GHI 0,16–0,41 dB ở drive max/nofit, 2× SỬA 0,81 dB @ 20 kHz → bậc "nghe ra", chờ Thang | NOT RUN |
| 4b: chia bước khi Newton fail | oracle FA38 fail 11–12 mẫu ở drive max (glitch); sản phẩm chia đôi bước → 0 fail; lệch oracle chỉ quanh các mẫu đó (null −35,6 dB cấu hình C, `null_s3_sub_vs_oracle.txt`); bước sau so với tham chiếu oracle + chia bước. Chờ Thang xác nhận | NOT RUN |
| 4b CPU đo | wall time 1 luồng, cùng máy (i5-1135G7), chuỗi nấc 10, 48 kHz mono: oracle 125–162, sản phẩm 40–53 µs/mẫu (≈ 3×). Theo module: FA38 15,9, Toneloc 20,0, Mojo 4,5. Stereo 48 kHz cần ≤ 20,8 µs/mẫu cho cả hai kênh | PASS |
| Real-time stereo 48 kHz | cần ≤ 20,8 µs/mẫu cho hai kênh; sản phẩm ≈ 80–106 → chậm ≈ 4–5× (render/bounce dùng được). Hướng: OS 4× và/hoặc rút gọn cấu trúc, chờ Thang | FAIL |
| Aliasing mức dùng thường | sine 9,1 kHz chuỗi nấc 10: −12 dBFS (+6 dBu) alias −100,6 dBc; −2 dBFS −54,5 dBc (= oracle −53,1), `verify/out4b/alias4b.txt` | PASS |

## Ghi nhận

- Toneloc là compressor threshold cố định ≈ −20 dBV tại Toneloc IN (static TL_R4: −20 dBV −0,02 dB, −18 dBV −2,3 dB, −14 dBV −6,2 dB ở OUT, sau TL_IO_GAIN). Trong strip ở nấc 0: ≈ −32 dBFS ở XLR vào. Nhạc ở mức line nén sâu, đúng mạch. Khởi động lạnh (CTL ≈ 0) thì attack vượt rồi hồi theo release ~0,5 s. Hành vi mạch, khớp mốc SPICE, không phải lỗi dịch.
- CPU oracle (384 kHz, MSVC /O2, 1 luồng): FA38 6,5–6,9 µs/mẫu (Newton 2,0 lần), Toneloc 9–25 µs (2,0–2,9 lần, tăng khi nén), Mojo 0,8–3 µs. Chuỗi 120–125 µs/mẫu host @48k.
- Đo tại: FA38/Mojo OUT/AMP với RL 23k (fixture SPICE); Toneloc DS (chưa TL_IO_GAIN) như SPICE. Script `verify/verify_modules.py`, log `verify/out/verify_*.txt`.

## 4b (2026-12-03)

- Sản phẩm `DSP/p4b/` (bản sao oracle + tuỳ chọn `mna::Opt`; `strip::productOpt()`), CLI `tools/strip4b_cli.cpp`, plugin `DSP/plugin/`. Oracle `DSP/src/` không đổi.
- LU thưa: thứ tự trụ tĩnh (Markowitz + ngưỡng 0,01 trên mọi ma trận học), học khi dựng mạch bằng sine 997+61 Hz tới 14 V, 10 ms mỗi chế độ; dự phòng LU đặc (0 lần trong mọi phép thử). LU: FA38 ~90, Toneloc 168, Mojo 42 phép nhân-cộng.
- Cấu hình null: A chuỗi nấc 0; B nấc 10; C nấc 20 SLO MOJO SYM; D nấc 10 nofit MOJO. Excerpt `00_dry` 2–8 s trả về mức gốc.
- Chưa real-time. Hướng tiếp theo (cần Thang chọn): OS 4× (≈ 2×, ABX) và/hoặc rút gọn cấu trúc theo STRIP_PLAN §4 (FA38 NL tĩnh trong vòng tụ, Toneloc amp → waveshaper, Mojo WDF), mỗi bước null-test.