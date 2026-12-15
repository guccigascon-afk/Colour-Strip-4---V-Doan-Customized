# HANDOFF — DK rewrite of Toneloc + FA38 (V Strip Colour 4, vcolour4.0.1)

Ngày: 2026-12-15 (NZ). Người nhận: agent kiểm toán độc lập. **Mọi số dưới đây tôi vừa chạy lại từ file nguồn hiện tại bằng `r/verify_all.sh` và `r/d.py` ngay trước khi viết**; nhưng đó vẫn là *tuyên bố của tác giả* — hãy chạy lại, đừng tin chữ.

## 0. Việc phải làm trước tiên (không bỏ bước)
0. Đọc `AUDIT_START.md` ở gốc repo (branch `dk-rewrite-2026-12-15`). Môi trường dựng bằng `DSP/verify/dk_rewrite/setup.sh` (tự trỏ đường dẫn vào repo; đã thử trên thư mục sạch: ra đúng số trong mục 2).
1. (Hoặc) giải gói `gmk_dk_handoff.tar.gz` vào thư mục mới. **Không sửa repo của người dùng, không commit/push** trừ khi người dùng yêu cầu.
2. `md5sum` 3 file nguồn phải khớp mục 7.
3. Dựng lại từ đầu: `r/verify_all.sh` (cần `/tmp/v2/tree` = zip `vstrip_vcolour4.0.1_daw_ready_1.zip` giải trên branch vcolour4.0.1, và `/tmp/a/br/DSP/verify/out4b/in.f64` = nhạc 6 s; đường dẫn cứng trong script — sửa nếu khác).
4. Tấn công (mục 5), rồi mới kết luận. Không dùng nhãn PASS nào chưa tự chạy.

## 1. Phạm vi thay đổi (so với zip, đã `diff -ruN`; xem `p4b_dk.patch`)
Chỉ 3 file trong `DSP/p4b/`:
- `dkr.h` (MỚI) — bộ rút gọn DK/Schur dùng chung: `Net` (R, C, BJT, JFET, diode, nguồn Norton, DC op bằng replay vào `mna::Circuit`), `RedT<NC,NP,NI,NU,NO,ND,NN>` (Newton trên cổng phi tuyến, `NN<NP` = cổng BC trễ 1 mẫu).
- `toneloc.h` — viết lại: stage A (audio, JFET) + stage B (sidechain, Q4–Q7). Bản hand-fit của zip còn ở `toneloc_handfit_v2.h.bak`.
- `fa38.h` — viết lại từ netlist (6 BJT + 2 diode) + bypass tuyến tính theo mức. Bản hand-fit ở `fa38_handfit_v2.h.bak`.
Không động tới: `mojo.h`, `palette.h`, `strip.h`, plugin, DECISIONS/evidence/targets.tsv, kit.

## 2. Kết quả đã đo (so Oracle `DSP/src/*`, cùng OS, module ở 192 kHz = 4x@48k)
**Toneloc** (SLO tắt trừ khi ghi khác)
- Null nhạc 0,5 V: −45,6 dB, level −0,01 dB. 0,655 µs/solve.
- Gain sine 3 mV/30 mV, 10/20/40/100/1000 Hz: lệch 0,00 dB. Ở 0,3 V/10 Hz (gain −38 dB, nén cực mạnh) lệch +1,35 dB.
- Attack/release 1 kHz −18→+2 dBV: FST 1,2/576 ms, SLO 4,2/3190 ms, khớp. **Lệch**: bước −30→−10 dBV FST attack 21,0 ms vs Oracle 2,2 ms (ngưỡng đo 2 dB), GR-trace tối đa 1,4 dB (>0,5 dB ngưỡng sửa của kit). Chưa tìm nguyên nhân.
- Burst 40/80 Hz: level khớp ≤0,01 dB; **null trong burst −29,1 / −31,4 dB (FST), −38,1 (SLO 80 Hz)**; đuôi −59…−60 (FST), −42,3 (SLO 80 Hz).
- Không NaN ở 4 V/1 kHz và 2 V/10 kHz.
- **`tl FR (N-O)` của `d.py` cho −14,77 dB @10 Hz là ARTIFACT của phép đo impulse (compressor phi tuyến). Phép đo đúng là sine steady-state (`r/fr_sine.py`): lệch 0,00 dB.** Báo cáo audit trước (hand-fit: "+1,3 dB @20 Hz, +3,7 dB @10 Hz") dùng đúng phép impulse này → **cần đo lại bằng sine**, kết luận LF cũ có thể sai.

**FA38**
- Gain tĩnh 100 Hz/1 k/10 kHz, −20…+20 dBu: lệch ≤0,00 dB, ngoại lệ 10 kHz +20 dBu: +0,09 dB. H2/H3 khớp trong ~1 dB (10 kHz +20 dBu H2 −17,7 vs −18,7). Ở −20 dBu bản DK sạch hơn Oracle (Oracle chạm sàn số), không phải lỗi.
- Null nhạc: 0,5 V −65,1; 2 V −60,5; 5 V −60,2; 10 V (peak 7,4 V) **−48,6 dB** (cửa sổ clip nặng −40…−42 dB). Bypass vs DK-only ở 10 V: −67,8 dB → lỗi đó là của DK ở vùng clip, không do bypass.
- Burst 40/80 Hz +8…+16 dBu: null −74…−84 dB, DC drift khớp 4 chữ số. +0 dBu: burst −58,6, đuôi −46…−48 dB.
- FR impulse (FA38 gần tuyến tính nên impulse hợp lệ): ≤0,04 dB, ngoại lệ 10 Hz +0,13 dB.
- Bypass tuyến tính: so Oracle −56…−63 dB tới 3 V peak (+8,8 dBu); sụp ở 4 V (−27 dB). Ngưỡng `FA_VTH`=2,5 V peak, thoát sau `FA_QUIET`=4800 mẫu yên.

**CPU chuỗi đủ 3 slot knob 10, MOJO, 4x OS@48k, 1 kênh (µs/sample; 20,8 µs = 100% một core mono) — sandbox 2 core, máy ồn, CHƯA phải máy người dùng:**
- 1 kHz −12 dBFS: 4,1 | nhạc 40 Hz+3 kHz −18: 4,3 | −6: 12,8 | 0 dBFS: 34,4 | sine 1 kHz 0 dBFS: 30,1.
- Noise 0 dBFS (lần đo trước): 125–175 µs/sample và 1 lần Newton không hội tụ. **Không dùng được.**
- Stereo = 2× (chưa đo thật).

## 3. Chưa kiểm / chưa làm (đừng coi là PASS)
- Toneloc: `--nofit`, 44,1/96/192 kHz, SLO bật trên nhạc, SLO toggle khi chạy, đầu vào NaN/Inf/±100 V, `fails_` vẫn không nối trung thực với mọi đường lỗi.
- FA38: `setLoad` chỉ nhân hệ số phẳng (ước lượng <0,01 dB, chưa đo ở 15,4 k và 22,8 kΩ); tụ tiếp giáp bị bỏ (`FA_DROPJ=1`, `dropJcaps` cho Q4–Q7 Toneloc: null không đổi/ tốt hơn nhẹ nhưng chưa kiểm ở mọi mức); 44,1/96/192 kHz; NaN/Inf torture.
- Tích hợp `strip.h` chạy được (đã biên dịch & chạy), nhưng **chưa chạy `gmk check`, `selftest`, `audit-4b`, plugin/JUCE build, pluginval**.
- Chưa có ABX. Chưa kiểm RT-safety (alloc/lock) cho đường mới: `dkr.h` dùng mảng tĩnh trong `step()`, nhưng `build()` cấp phát (vector) — `setLoad` không dựng lại nên an toàn, cần xác minh.
- Hai lệch Toneloc ở mục 2 chưa tìm nguyên nhân.

## 4. Lỗi đã gặp và cách xử lý (để verifier biết chỗ mong manh)
- `std::max` nuốt NaN trong tiêu chí hội tụ Newton → "hội tụ" giả (ảnh hưởng cả Toneloc). Đã sửa (`!(ad<=mx)`).
- BC trễ 1 mẫu: nổ ở ≥1,2 V (sidechain Toneloc) và sai hiệu ứng Early ở FA38 hot 10 kHz → thêm fallback Newton đủ cổng khi BC không phân cực ngược mạnh hoặc |ΔVBC|>0,3 V (FA38; 1,0 V Toneloc). Ngưỡng 0,3/1,0 chọn bằng thử, **không có chứng minh**.
- Dự báo ngoại suy cả cổng BC trễ → mất ổn định (đã bỏ).
- Chuyển lin→DK: khởi tạo cổng từ dòng của mô hình tuyến tính (khởi tạo bằng P không đủ → NaN). Đã sửa.
- Ma trận thưa CSR không nhanh hơn dày (giữ, vô hại). tol Newton 1e-3/1e-4 cho FA38: sai H2 hot 2–9 dB → giữ 1e-5 (Toneloc B: 1e-4).
- Kẹt hiệu năng bão hoà: Newton hội tụ bình thường (3–5 lần lặp, bậc hai) nhưng 14 cổng ≈1,2 µs/lần lặp. Chord/giới hạn lặp không giúp.

## 5. Đòn đối kháng đề nghị (verifier tự thực hiện, bản sao mới mỗi đòn)
1. Sweep mức × tần số × OS (44,1/48/96/192) cho từng module, so Oracle: tìm điểm null tệ hơn −40 dB hoặc H2/H3 lệch >6 dB (kit AGENTS).
2. Biên của ngưỡng bypass: sine 2,0–3,2 V peak, burst có DC offset, nhạc chuyển liên tục quanh 2,5 V; tìm click/bước khi `linMode` đổi. Thử tần số rất thấp (5–20 Hz) vì điều kiện chuyển dựa trên |vin| tức thời, không dựa trạng thái bên trong.
3. NaN/Inf/1e300/±100 V, đổi SLO/fit/load giữa chừng, `reset()` giữa chừng; kiểm không cấp phát (LD_PRELOAD malloc hook hoặc valgrind) trong `proc`.
4. Hot sustained: sine/noise 0 dBFS, stereo — đo CPU thật và tìm đường chết (fails, timeout).
5. Kiểm cặp mutate: đổi một hằng bất kỳ trong netlist/card → null phải xấu đi (chứng minh test có độ nhạy); nới `tol`/ngưỡng lagOk cho thấy test bắt được.
6. Chạy `gmk check`, `check --release`, `selftest` trên cây có 3 file mới; **các FAIL đã biết trong audit trước (grade targets.tsv, search_log, evidence format, ô `<…>`) vẫn còn nguyên — việc sửa chúng cần số đo thật + chấp thuận của người dùng, không relabel.**
7. So `DECISIONS.md`/evidence với thực tế: các file đó vẫn mô tả bản hand-fit.

## 6. Đề xuất bước tiếp theo (theo thứ tự)
1. Sửa/giải thích 2 lệch Toneloc + đo lại LF bằng sine cho cả bản hand-fit cũ (cải chính báo cáo audit).
2. Hiệu năng bão hoà FA38: AVX2 LU (runtime dispatch), biến thể Newton trung gian (T4/T5/T6 đủ BC, T1–T3 trễ), rồi SIMD stereo. Ngân sách cần người dùng chốt: stereo 0 dBFS tối đa bao nhiêu % core.
3. Tuỳ chọn 2x OS cho Toneloc: DK@96k vs Oracle@192k −38,5 dB (Oracle@96k vs Oracle@192k −41,2; DK@96k vs Oracle@96k −42,5) — cần ABX của người dùng.
4. Cập nhật docs/evidence từ lần chạy công cụ thật, rồi `gmk check --release`.

## 7. Kiểm tra nguyên vẹn
md5 (`md5sum` tại thời điểm viết):
- `DSP/p4b/dkr.h` ab23fb491c91829993291aa88138d5fe
- `DSP/p4b/fa38.h` e54a3bd97f5d80faa5ef63ab24ca943b
- `DSP/p4b/toneloc.h` 8b02387066435d87667c11ccf071b68d

Macro cấu hình: `FA_VTH`(2,5) `FA_QUIET`(4800) `FA_TOL`(1e-5) `FA_MAXIT`(12) `FA_HOLD`(16) `FA_NC`(9) `FA_DROPJ`(1) `TL_DROPJ`(bật khi biên dịch harness; mặc định trong header đã `dropJB=true`) `DKR_EG`(1,0).
Harness: `r/{prof3,nn,hot,pf,pf96,sp,sp2,tr}.cpp` + `m.py d.py nfa.py mfa.py dfa.py lin.py cmp.py fr_sine.py verify_all.sh`. Oracle driver: `/tmp/v2/r/drv.cpp` + `drvO` (từ `DSP/src`).
Báo cáo audit trước: `AUDIT_REPORT_vcolour4.0.1_daw_ready.md` (trong Project: `claude/AUDIT_REPORT_vcolour4.0.1_daw_ready_2026-12-15.md`).
