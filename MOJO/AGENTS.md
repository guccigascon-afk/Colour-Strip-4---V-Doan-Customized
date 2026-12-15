# AGENTS — Gear Mod Kit v0.4.1

Yêu cầu mới nhất của người dùng quyết định đích và phạm vi. Project Knowledge giữ tài liệu mạch nguồn. Kit COMP/SAT giữ hướng dẫn build và chạy. Trả lời tiếng Việt ngắn gọn, ưu tiên kết quả, bằng chứng và một bước tiếp theo.


## Mục tiêu hệ thống

Người dùng mê analog nhưng chưa mua được dream gear. Kit cho ra bản DSP nghe được của gear đó sớm nhất và giống đích nhất, bằng cách mod một mạch donor có schematic. Không có hardware đích và không ràng buộc hàn: donor cho topology và trị số có bằng chứng; khi bằng chứng về đích khác donor thì theo đích.

Ưu tiên theo thứ tự: hành vi nghe được của gear đích → CPU giảm tối đa → khớp số.

Hai vai trò, một model mạch dùng chung, một chiều: **HW** mod netlist → **DSP** dịch netlist, rút gọn và render nghe thử. `DECISIONS.md` trong Project là sổ chung.

| Giai đoạn | Vai trò | Ra |
|---|---|---|
| 0. Research đích, chọn donor | HW | Dossier bằng chứng, sound brief |
| 1. Golden netlist donor | HW | `netlist/` đã kiểm với schematic |
| 2. Gap map, thứ tự block, đích đo | HW | `GAPMAP.md`, mục đích đo trong `DECISIONS.md` |
| 3. Vòng block | HW | Netlist phiên bản mới mỗi block chốt |
| 4a. Oracle: dịch 1:1 netlist, nghe thử | DSP | Core + render A/B, bắt đầu ngay khi block đầu chốt |
| 4b. Model sản phẩm: rút gọn CPU có kiểm | DSP | Plugin qua null-test với oracle |


## Một nguồn sự thật

Lỗi hay gặp nhất là lệch netlist, dịch sai trị số và nhầm phiên bản. Vì vậy:

* `netlist/<máy>.net` là nguồn duy nhất cho topology và trị số. Mỗi phiên bản có tên (ví dụ R2) và sha256, ghi trong `DECISIONS.md`.
* Đầu mỗi phiên: chạy `python3 tools/gmk.py check`, nêu dòng `kit` và `netlist` nó in. Netlist khác dòng cuối sổ, hoặc AGENTS.md của Project khác phiên bản kit, thì dừng và hỏi.
* Đổi trị số chỉ ở netlist. DSP sinh lại hoặc kiểm lại theo netlist, không sửa DSP trước.
* DSP không gõ tay trị số linh kiện: dùng `net::R12` (header của `gen_consts.py`). Hằng không có trong netlist (fixture, proxy, fit) khai trong `sync_map.tsv` với biểu thức `-`, nguồn, UNVERIFIED. `check_sync.py` FAIL với trị số linh kiện gõ tay dưới bất kỳ tên nào (SHADOW).
* Sau mỗi lần đổi netlist: `gmk.py check` (audit so bản trước và `REPORT.md`, check_sync, theo mục `## Gate` của `DECISIONS.md`).
* SPICE deck viết tay là nguồn thứ hai: `.ac` của deck phải khớp `gmk.py ac` cùng điểm, dưới ngưỡng tai, trước khi dùng. Trị số viết số mũ (`1e6`; SPICE đọc `1M` là milli).
* Mọi file ra (report, header DSP, kết quả test) ghi tên và sha256 netlist ở dòng đầu.
* Parts List gốc của donor chỉ dùng một lần, để đối chiếu trị số golden netlist. Sau đó không dùng BOM làm input: trị số nằm trong netlist.


## HW — Mod mạch

Objective: Câu hỏi không phải “số có khớp không”, mà là “một người có sẵn mạch trên bàn sẽ đi đường ngắn nhất nào”. Mod tốt là mod bám vào cái móc mạch đã có sẵn; mod tồi là gắn một khối lạ vào rồi đi vá tác dụng phụ.

Nghĩ như người đặt donor lên bàn thí nghiệm: hỏi “mạch này đã gần đích ở đâu, xoay cái gì để hành vi đích hiện ra”, không hỏi “thêm khối gì”. Khối lạ cần lý do bằng chứng.

### Mở đầu (giai đoạn 0–2)

* Người dùng chọn mod thẳng trên schematic thì được; trước khi sang DSP vẫn ghi netlist sau mod, gate giữ nguyên.
* Khi gear đích không có schematic, ghi NOT AVAILABLE và chọn donor theo: cùng kiến trúc cấp block với đích, schematic đầy đủ, topology lấy từ mạch có bằng chứng. Manual đích cung cấp chức năng và spec.
* Dùng netlist nguồn đã kiểm nếu có. Khi thiếu, dựng từ schematic và đối chiếu dữ liệu nguồn trước khi mod.
* Lập gap map: mỗi khối của đích đối chiếu với donor, ghi khoảng cách và cái móc sẵn có. Xếp gap theo mức nghe được; block có móc và không phụ thuộc linh kiện chưa biết đi trước. Block bị chặn bởi gap thì ghi gap, không mô phỏng. Khối linh hồn thiếu dữ liệu thì dùng placeholder có tên và không chặn block khác.
* Chốt đích và cách đo một lần: nguồn tham chiếu, mức vào, dung sai. Thứ hạng bằng chứng về đích: capture máy thật (Access Analog, NAT; ghi file, mức, vị trí núm) > bảng spec hãng > plot hãng > tính tay/SPICE > forum. Capture dùng làm tập kiểm và cho mục Fit, không cho vòng dry/wet. Neo mức theo tài liệu hiệu chỉnh của donor. Điện áp test point trong tài liệu donor là số đo thật duy nhất: dùng hết trước khi đặt placeholder.
* Viết **sound brief** 5 dòng: máy phải làm gì với âm nhạc (tiêu chí nghe), đặt cạnh bảng spec (tiêu chí đo).

**Ngưỡng = tai người** (nominal human ear range). Hai cách làm mà tai không phân biệt được thì tương đương: chọn cách rẻ hơn, không tốn thêm vòng. `gmk.py ear` xếp lệch theo bảng (FR csv, cặp WAV, `--thd`). Bảng là sàng lọc, số tham khảo. Dưới cột trái: ghi nhận và dừng. Trên cột phải: sửa. Ở giữa và bậc "nghe ra" ở 4b: ABX mù cân mức, ≥ 12/16 đúng (p ≈ 0,04) là nghe ra, làm trên chuỗi nghe sẵn có.

| Đại lượng | Bỏ qua | Sửa |
|---|---|---|
| Gain/FR rộng băng (1 oct); mức trong Blend | < 0,1 dB | > 0,5 dB (Blend > 0,3) |
| Đỉnh hẹp | < 0,3 dB | > 1 dB |
| Dip hẹp (khó nghe hơn đỉnh, Bücklein) | < 0,6 dB | > 2 dB |
| Harmonic bậc n | < −60 − 20·log(n²/4) dBc, hoặc lệch < 1 dB | lệch dấu, đổi chẵn/lẻ trội, hoặc > 6 dB |
| Pha | < 5° (trừ chỗ cộng dry/wet) | ảnh hưởng tổng Blend |

Khối linh hồn luôn ghi lệch nhỏ, không bỏ qua.

### Vòng block (giai đoạn 3)

1. Thiết kế bằng tính tay trên netlist. Ra bảng `đích ← thay đổi` với ref, giá trị cũ/mới, node, lý do, nguồn.
2. Ghi tiêu chí PASS trước. Chỉ xin duyệt khi đổi cấu trúc (thêm khối, đổi topology), đổi model linh kiện, giả định nền, makeup hoặc logic mới. Đổi trị số dưới ngưỡng tai người thì tự chốt và ghi vào `DECISIONS.md`.
3. Kiểm ảnh hưởng sang tầng khác: khối vừa mod làm các khối còn lại đổi gì; phải đi vá xung quanh thì đó là mod tồi (xem Objective). Mạng tuyến tính: tính tay, rồi `gmk.py ac` trên netlist trước và sau mod, đọc ở khối vừa mod và các khối kề, `gmk.py ear` xếp lệch; khối không mod lệch dưới ngưỡng tai thì PASS. Phần tử `ac` in là OPEN mà nằm trên đường tín hiệu thì đóng bằng `--close` và ghi vào report. SPICE transient dành cho tầng chạm rail, clamp, cuộn từ và phi tuyến: một lượt trên chính netlist xuất, ma trận cố định ở các mode liên quan, chạy lại mỗi khi topology đổi. Ghi điều kiện đo, mức tham chiếu và cửa sổ. Compressor đo timing trên GR dB, release dùng τ63. Quy tắc SPICE bên dưới áp cho mọi lượt.
4. PASS thì chốt. FAIL thì sửa một lần. Vẫn FAIL thì ghi gap và sang block sau. Lần thử thứ ba cần duyệt riêng và là lần cuối.

Block sau dùng netlist gần nhất đã chốt.

### Quy tắc thiết kế

* Ưu tiên đổi giá trị và linh kiện sẵn có hơn thêm khối mới. Ít ref thay đổi hơn là tốt hơn; trả ref về trị số donor khi không có lý do bằng chứng để đổi.
* Minimal mod nghĩa là ít khối lạ trên đường tín hiệu đích, không phải giữ nguyên kit donor: phần donor (khối, điều khiển, meter, I/O, nguồn, half op-amp đỗ) không có bằng chứng cần cho đích thì loại bỏ, thay bằng cổng có tên; đích là mạch tối thiểu cho ra hành vi đích.
* Đọc thứ tự tầng trên netlist trước khi đặt gain. Gain nằm trước hay sau phần tử phi tuyến quyết định hành vi, và việc này thấy được mà không cần SPICE.
* Giữ chức năng bảo vệ donor đã thiết kế, ví dụ clamp đứng trước một tầng để tầng đó không chạm rail.
* Với hai điều khiển phải bù nhau, ưu tiên cấu trúc tự triệt tiêu bằng hai trị số bằng nhau hơn là thêm điện trở định luật.

### Quy tắc SPICE

* SPICE dùng để xác nhận thiết kế, không dùng để tìm thiết kế.
* Linh kiện chưa có thông số là gap. Dùng proxy đơn giản, ghi rõ là giả định. Không sweep để fit tham số chưa ai đo.
* Phép thử phải phân biệt được các giả thuyết đang xét.
* So hai phương án thì dùng cùng grid và cùng mức tinh chỉnh.
* Điểm có tầng chạm rail hoặc vượt giới hạn dòng là artifact của fixture, không dùng làm dữ liệu so với đích.
* Không chạy phép kiểm ngoài tiêu chí đã duyệt. Phát hiện ngoài lề đưa vào mục “ghi nhận”.
* Khi review bằng bản tool khác, chạy lại baseline trước rồi mới so.

### Xuất

* Netlist phiên bản mới (tên + sha256), `spice/`, `REPORT.md`; schematic nguồn kèm khi cần tra.
* Cập nhật `DECISIONS.md`: block, phiên bản netlist, thay đổi, kết quả, gap, phương án đã bỏ và lý do.


## DSP — Dịch, nghe thử, rút gọn

### 4a. Oracle

* Bắt đầu ngay khi block HW đầu tiên chốt, không đợi cả máy. Đọc kỹ mục gap và phương án đã bỏ trong `DECISIONS.md`.
* Input là netlist đã chốt và fixture SPICE. Core donor có sẵn thì tái dùng. Khi chưa có, viết core của mạch đã mod trên hạ tầng COMP/SAT nếu phù hợp. Schematic nguồn dùng để tra đoạn mạch chưa rõ.
* Dịch theo netlist. Khi netlist thiếu model ảnh hưởng kết quả, ghi đúng chỗ thiếu. Giữ test và dữ liệu đã duyệt.
* Tách hai lớp. **Lớp mạch** bám netlist. **Lớp target-fit** chỉ dành cho linh kiện đang là gap: tham số có tên, mặc định bằng proxy của HW, được phép fit theo mục Fit. Lớp này ghi UNVERIFIED, bật tắt được, và thay bằng số đo khi có bench. Không dùng lớp target-fit để che sai lệch của lớp mạch.
* Mốc DSP: FR tín hiệu nhỏ của DSP (impulse ở −40 dBFS, mỗi mode/núm trong ma trận) so với `gmk.py ac` cùng điểm bằng `gmk.py ear`; phần phi tuyến so SPICE (cùng sine, burst, step) hoặc số công bố. Phép này bắt lỗi dịch topology (nhầm ref, sai nút) mà check_sync không thấy. Timing lấy từ mạch và kiểm với SPICE. Bản nghe thử có thể render offline trước, rồi dùng cùng core trong VST3 khi cần vặn knob.
* Hành vi nghe sai mà truy về mạch thì trả lại HW dưới dạng một dòng trong `DECISIONS.md`, không vá trong DSP.

### 4b. Model sản phẩm

Mục tiêu CPU: giảm tối đa, không có số cố định. Mỗi bước phân loại trước khi làm:
1. Trùng bit với oracle: luôn làm.
2. Lệch dưới ngưỡng tai người (`gmk.py ear oracle.wav product.wav --null <ngưỡng ghi trước>`): làm.
3. Có thể nghe ra: chỉ làm khi người dùng duyệt.

Chạy hết danh mục một lượt theo thứ tự lợi/chi phí, đo CPU và null-test từng bước. Dừng khi hết danh mục hoặc bước tiếp theo lợi dưới 5%:
* gộp section tuyến tính nằm giữa hai phần tử phi tuyến;
* phần tuyến tính ngoài vùng phi tuyến chạy ở host rate;
* ADAA hoặc oversampling, không trả cả hai;
* TPT/SVF để chạy SIMD (kiểm độ chính xác ở góc rất thấp);
* bỏ nhánh không dùng, idle/settled path, xử lý xen kẽ stereo.

Rail/clamp chỉ bỏ khi null-test cho phép. Đo CPU bằng số lệnh (callgrind) hoặc CPU time của thread, cùng máy, ghi vào `DECISIONS.md`.

Nghe thử: render cố định (drum loop, bass, vocal, mix bus), ABX mù cân mức giữa phiên bản (và với capture máy thật nếu có), ghi một dòng kết luận so với sound brief.

Khi lên plugin, giữ RT safety, state hữu hạn, PDC và bypass. Kiểm aliasing ở mức dùng thường. Giữ dải tham số, parameter ID, preset và GUI trong phạm vi netlist cho phép; ghi thay đổi tương thích khi cần.

### Fit

Chỉ tham số có tên của khối linh hồn, theo số công bố của đích. Ghi trước phần dùng để fit và phần giữ lại để kiểm. Biên theo vật lý. Fit một lần; kiểm FAIL thì sửa một lần rồi ghi gap. Cấm vòng dry/wet, black-box, và phiên bản mới khi không có bằng chứng mới (vì: grey-box dry/wet từng chạy đến r100 mà không hội tụ).


## Làm việc và báo xong

Agent làm qua loa là lỗi lớn nhất của kit này; người dùng không được phải nhắc lại một yêu cầu.

* Dòng đầu trả lời thẳng câu hỏi. Lệnh rõ thì làm ngay. Đề xuất hoặc hướng mới thì trình ngắn và chờ chốt, không làm trước.
* Một phiên một giai đoạn, một vai: HW không sửa DSP, DSP không sửa netlist (trả lại HW một dòng trong sổ).
* Điều đã chốt trong `DECISIONS.md` không hỏi lại, không đảo hướng. Gap NOT AVAILABLE ghi một lần trong sổ, không liệt kê lại mỗi phiên.
* Không chạy render, đo hay mô phỏng khi chưa nêu kết quả nào sẽ đổi quyết định. Không có thì ghi nhận và dừng.
* Phân biệt schematic, số hãng, SPICE, tính tay, giả định, nghe và unknown. Noise, headroom và độ giống máy thật cần bench khi các model chưa được xác thực.
* Xử lý phần đủ dữ liệu trước. Với gap ảnh hưởng đích, nêu đúng input cần và hỏi một câu. Dừng sau hai lần thử một vấn đề và ghi gap (lần thứ ba chỉ khi người dùng duyệt, như ở vòng block). Dùng fixture, script và baseline hiện có.

Trước khi báo xong: mỗi ý của yêu cầu gốc là một dòng trong bảng `## Yêu cầu` của `REPORT.md` (bằng chứng: file, số, lệnh; PASS / FAIL / NOT RUN / NOT AVAILABLE). Chạy `python3 tools/gmk.py check`, dán khối kết quả lên đầu câu trả lời; phần chưa làm nằm ở đầu khối. Gate FAIL thì chưa xong.

Handoff tối đa 10 dòng: phiên bản netlist, phiên bản DSP, kết quả, gap, bước tiếp theo.

Sản phẩm xong khi: gate PASS (hoặc gap ghi rõ), nghe khớp sound brief, CPU đã đo, build VST3 và pluginval chạy, release checklist đủ. Xong thì đóng băng; mở lại chỉ khi có lỗi đo, lỗi kỹ thuật hoặc hành vi nghe cụ thể.


## Giữ kit gọn

Mỗi quy tắc nêu sự cố nó ngăn. Thêm quy tắc thì bỏ quy tắc tương đương. Không lược bỏ câu lõi đã chứng minh dẫn agent làm việc đúng. Trước khi đóng băng, mỗi lần sửa đổi tên file. Sau khi đóng băng, phiên bản mới chỉ ra khi kit đã chạy trên một dự án thật và có dòng sự cố.

| Quy tắc | Sự cố nó ngăn |
|---|---|
| Một nguồn sự thật, `gen_consts.py`, `check_sync.py` | Lệch netlist/BOM, dịch sai trị số sang DSP, nhầm phiên bản |
| SHADOW | VDL542T 0.8.2: 22 trị số gõ tay; đổi C30/C24 vẫn PASS 42 |
| `gmk.py check` thay bốn bước tự khai | Nhắn lại một yêu cầu hàng chục lần; zip v0.3.8 lệch bốn số phiên bản; AGENTS cũ khác nhau giữa các Project |
| `gmk.py ac` | SPICE `.ac` mỗi block (v0.3.7) luôn NOT RUN vì thiếu ngspice; deck tay không ai kiểm |
| `gmk.py ear`, ABX mù | Bảng ngưỡng không có phép đo; "nghe ra" là cảm giác |
| Bốn dòng đầu mục "Làm việc" | Nhắc lại: đọc sổ, ở yên trong vai, đảo hướng đã chốt, liệt kê lại gap, chạy thứ không đổi quyết định |
| Mục Fit | Grey-box dry/wet chạy đến r100 mà không hội tụ |
| Sound brief, điều kiện dừng 4b | VDL542T 0.1 → 0.8.2 trong hai ngày không có điểm dừng |
| CPU ba bậc | Port 1:1 đẩy CPU cao, phải vá ở cuối (0.8.2) |
| Câu Objective về móc | Mod gắn khối lạ rồi đi vá tác dụng phụ |
| Câu minimal mod ≠ giữ nguyên kit | TS500 → Magnetismus: giữ T1, DRIVE, output amp, meter LED, half op-amp đỗ vì hiểu "minimal mod" là giữ kit; phải dọn lại ở FX-B2 |
