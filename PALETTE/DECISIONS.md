# Palette mkII (3 slot) | Gate DSP

Netlist chép nguyên từ baseline colourstrip3 (`netlist/colour70s_G0.net` b14ea21c, Palette dùng y như bản hiện có, coordinator 2026-12-03). Không mod. Sổ này chỉ giữ Gate cho phần DSP của Palette (check_sync / SHADOW).

## Gate

- netlist: netlist/colour70s_G0.net
- golden: netlist/colour70s_G0.net
- reports: ../DSP/REPORT.md
- board: PAL
- dsp: ../DSP/gen/pal_net.h ../DSP/src/palette.h+sync_map.tsv ../DSP/p4b/palette.h+sync_map.tsv

## Netlist (nguồn duy nhất)

| Tên | sha256 (8) | Ngày | Thay đổi | DSP khớp (check_sync) |
|---|---|---|---|---|
| colour70s_G0 | b14ea21c | 2026-12-03 | chép nguyên baseline (Palette G0) | DSP 4a |