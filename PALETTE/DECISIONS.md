# Palette mkII (3 slot) | Gate DSP

Netlist chép nguyên từ baseline colourstrip3 (`netlist/colour70s_G0.net` b14ea21c, Palette dùng y như bản hiện có, coordinator 2026-12-03). Không mod. Sổ này chỉ giữ Gate cho phần DSP của Palette (check_sync / SHADOW).

## Gate

- netlist: netlist/colour70s_G0.net
- golden: netlist/colour70s_G0.net
- reports: ../DSP/REPORT.md
- board: PAL
- mod: none
- map: sync_map.tsv
- lib: spice/models_passive.lib
- sources: sources/manifest.tsv
- targets: targets.tsv
- dsp: ../DSP/gen/pal_net.h ../DSP/src/palette.h+sync_map.tsv ../DSP/p4b/palette.h+sync_map.tsv
- dsp_src: ../DSP/p4b/palette.h ../DSP/p4b/strip.h ../DSP/gen/pal_net.h

## Netlist (nguồn duy nhất)

| Tên | sha256 (8) | Ngày | Thay đổi | DSP khớp (check_sync) |
|---|---|---|---|---|
| colour70s_G0 | b14ea21c | 2026-12-03 | chép nguyên baseline (Palette G0) | DSP 4a |

## Đích và cách đo (chốt một lần)

- Tham chiếu: schematic DIYRE Colour Palette mkII Rev E 1.0 (`schematics/Colour_Palette_mkII_Rev_E_1.0.pdf`); THAT1256 input −6 dB, 3 slot Colour nối tiếp qua dual-gang pot 20kA (drive + blend), output trim.
- Sound brief: Nền trong suốt (linear passive/op-amp bus), đúng đường cong drive/blend và trở kháng tải từng slot (15,4k–22,8k cho slot 1–2; 11,45k–22,67k cho slot 3), mốc mức 0 dBFS = +18 dBu tại input Palette (slot = line −6 dB).
- Điều kiện: 48 kHz host, `OS 4×` nội bộ (`kInnerMin = 176400`), kiểm trong chuỗi 3 slot `FA38 -> Toneloc -> Mojo`.
- Ngưỡng: bảng tai AGENTS.md; null chuỗi ≤ −40 dB.

## Block

### 0. Palette G0 + Audit S4–S4b 2026-12-15 — PASS (netlist colour70s_G0 b14ea21c)

- Bằng chứng kiểm chứng: `evidence/probe_2026-12-15.txt`, `evidence/verify_cpp_2026-12-15.txt`, `evidence/audit4b_2026-12-15.txt`, `evidence/cpu_2026-12-15.txt`.
- Kết quả: Khớp netlist `colour70s_G0` (`b14ea21c`), `sync_map.tsv` đồng bộ giữa `DSP/src/palette.h` và `DSP/p4b/palette.h`. Smoothing 5 ms (drive/wet/trim/engage) hoạt động sạch không click, NaN torture test `0/24000`, null cả chuỗi vs oracle @ OS 8× = **`-63.94 dB (FA38 -102.97, TL -61.67, Mojo -82.65..-87.07 dB)`**, tổng CPU 3 slot = **`13.0 µs/mẫu`** (Xeon Linux `g++ -O3`, 48 kHz mono).

## CPU (mỗi phiên bản DSP, cùng máy)

| DSP | Netlist | CPU | Cách đo | Null với oracle |
|---|---|---|---|---|
| p4b C2-full (2026-12-15) | colour70s_G0 b14ea21c | 13,0 µs/mẫu (toàn chuỗi Palette + 3 slot, OS 4×) | wall time 1 luồng Xeon Linux `g++ -O3`, `strip4b_cli --knob 10,10,10` (`evidence/cpu_2026-12-15.txt`) | chuỗi −63,94 dB (FA38 −102,97, TL −61,67, Mojo −82,65..−87,07 dB) vs oracle @ OS 8× (`evidence/audit4b_2026-12-15.txt`) |