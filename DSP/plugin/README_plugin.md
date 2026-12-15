FA38_R1 5d585125 · TL_R4 1892b2b6 · MOJO_R1 97aa8f69 · colour70s_G0 b14ea21c · V-Strip Colour VST3 0.1.0 · engine DSP/p4b (4b, productOpt) · GUI skin v7-70s (mặt Palette mkII 3 slot)

Build (Windows, MSVC VS 18, PowerShell, trong DSP\plugin):
  cmake -B build -G "Visual Studio 18 2026" -A x64 -DVDL_JUCE_DIR=C:/JUCE
  cmake --build build --config Release
  Ra: build\VStripColour_artefacts\Release\VST3\V-Strip Colour.vst3 (+ Standalone)
pluginval: pluginval --strictness-level 10 --validate "build\VStripColour_artefacts\Release\VST3\V-Strip Colour.vst3"

Chuỗi: XLR vào -> Palette 3 slot: slot 1 FA38 -> slot 2 Toneloc -> slot 3 Mojo -> trim -> XLR ra. 0 dBFS = +18 dBu.
Tham số (ID ổn định): drive1..3 (0–20 nấc, gang drive/trim), in1..3, master, trim (nấc unity 10), tlslo (jumper SLO), tlfit (lớp target-fit 2N5458, BẬT),
  mojosym (SW1, tắt = ASYM), mojomode (SW2, tắt = GLUE), bypass (host, trộn 1 block khi đổi). Bốn công tắc board = host-only (không có trên mặt Palette).
Engine: MNA đầy đủ từng module (Newton/mẫu), OS 8× ở 44,1/48 kHz (tốc độ trong ≥ 352,8 kHz), trễ 0 mẫu. Module không nằm trên đường ra thì không chạy
  (bật lại: về điểm DC). Đổi núm/công tắc: RT, không cấp phát. prepareToPlay: dựng mạch + điểm DC + học thứ tự trụ LU (~0,1–0,3 s mỗi kênh).
CPU: xem DSP/REPORT.md mục 4b (chưa real-time trên i5-1135G7 ở 48 kHz stereo; dùng render/bounce, hoặc chờ quyết định OS).
