// netlist MOJO_R1.net MOJO_R1 sha256 97aa8f69 | DSP 4a oracle Mojo Maestro Colour 2.2: dịch 1:1 netlist sang mna::Circuit. Trị số linh kiện = net:: (gen/mojo_net.h).
// Hằng ngoài netlist (fixture, card BAT42 fit Vishay) khai ở đây, mỗi tên có dòng trong MOJO/sync_map.tsv (biểu thức "-").
// Công tắc: SW1 HI = SYM / LO = ASYM; SW2 HI = MOJO / LO = GLUE (quy ước netlist). Tải OUT = RL theo drive (handoff HW: giữ RL(drive)).
#pragma once
#include "mna.h"
#include "../gen/mojo_net.h"

namespace mojo {
namespace net = mojonet;

// ---- fixture (MOJO/sync_map.tsv)
inline constexpr double kRsrc = 0.1;      // trở ra op-amp drive Palette [S] UNVERIFIED
inline constexpr double kRload = 23e3;    // tải SPICE mốc thd/hf/ac; trong strip = Zmod slot 3 của Palette (11,45k..22,67k)
inline constexpr double kVcc = 16.0;      // rail +/-16 V [hãng]
inline constexpr double kVsat = 14.0;     // swing NE5532 +/-14 V tanh (onsemi nội suy) UNVERIFIED
inline constexpr double kAol = 1e5;       // NE5532 hành vi = deck SPICE HW
inline constexpr double kRshunt = 1e12;   // rò mỗi nút (nút hở khi công tắc ở vị trí khác) [S]
inline constexpr double kLearnAmp = 14.0, kLearnSec = 0.01;   // 4b: tín hiệu học thứ tự trụ (thuật toán)
inline constexpr double kRswOn = 1e-3;    // tiếp điểm công tắc đóng
// ---- BAT42: IS N RS fit Vishay 85660 Fig.2 (kIsBAT42 kNBAT42 kRsBAT42 trong sync_map), CJO M VJ card ST
inline constexpr double kIsBAT42 = 6.6710e-08, kNBAT42 = 1.0495, kRsBAT42 = 3.219, kCjoBAT42 = 13.698e-12, kMBAT42 = 0.50005, kVjBAT42 = 0.38464;

inline mna::DiodeCard cardBAT42() { return {kIsBAT42, kNBAT42, kRsBAT42, kCjoBAT42, kMBAT42, kVjBAT42}; }

struct Mojo {
  mna::Circuit c; mna::Circuit::Snap s0[4]; mna::Opt opt;
  int IN = 0, AMP = 0, OUT = 0, CLIP = 0, src = 0, rl = 0, sw1 = 0, sw2m = 0, sw2g = 0, sw2b = 0; bool dcOk = false, sym = true, mojoMode = false;

  void build(double fs, double rload = kRload) {
    using namespace mna;
    c = Circuit(); c.setLinJunctionCaps(opt.linJ);
    const int VP = c.fixedNode(kVcc), VM = c.fixedNode(-kVcc), G0 = GND;
    IN = c.node(); const int BUF = c.node(); CLIP = c.node(); const int DJ = c.node(), D2A = c.node(), SWG = c.node(), SWM = c.node(), C1B = c.node();
    const int FB2 = c.node(); AMP = c.node(); OUT = c.node();
    // --- buffer vào IC1.1 follower
    c.R(IN, G0, net::R1);
    c.OA(BUF, IN, BUF, kAol, kVsat);           // IC1 1=BUF 2=BUF 3=IN
    // --- clipper
    c.R(BUF, CLIP, net::R2);
    c.D(DJ, CLIP, cardBAT42());                // D1 A=DJ K=CLIP
    c.D(D2A, DJ, cardBAT42());                 // D2 A=D2A K=DJ
    sw1 = c.G(D2A, CLIP, 1.0 / kRswOn);        // SW1B: C=D2A, HI=CLIP (SYM), LO=D2A (ASYM: D2 hở)
    c.R(DJ, SWG, net::R3);
    c.R(DJ, SWM, net::R4);
    sw2m = c.G(SWM, G0, 1.0 / kRshunt);        // SW2A: C=0V, HI=SWM (MOJO)
    sw2g = c.G(SWG, G0, 1.0 / kRswOn);         //        LO=SWG (GLUE)
    c.C(CLIP, C1B, net::C1);
    sw2b = c.G(C1B, G0, 1.0 / kRshunt);        // SW2B: C=0V, HI=C1B (MOJO: C1 xuống đất), LO=0V
    // --- tầng ra IC1.2 non-inverting
    c.R(FB2, G0, net::R5);
    c.R(FB2, AMP, net::R6);
    c.OA(AMP, CLIP, FB2, kAol, kVsat);         // IC1 7=AMP 5=CLIP 6=FB2
    c.C(AMP, OUT, net::C2);
    c.R(OUT, G0, net::R7);
    // --- decoupling: hai đầu cố định -> không ảnh hưởng
    c.C(VP, G0, net::CB2);
    c.C(G0, VM, net::CB1);
    // LEDR/LEDB/CON1: chỉ LED. J1: cổng.
    // --- fixture
    src = c.Vin(IN, kRsrc);
    rl = c.G(OUT, G0, 1.0 / rload);
    c.leak(kRshunt);
    c.finalize(1.0 / fs);
    bool ok = true;
    for (int m = 0; m < 4; ++m) { setModeRaw(m & 1, m & 2); ok = c.dcop() && ok; c.save(s0[m]); }
    // 4b: học thứ tự trụ LU thưa trên 4 mode
    c.learnBegin(8);
    for (int m = 0; m < 4; ++m) { setModeRaw(m & 1, m & 2); c.load(s0[m]); c.learnDrive([this](double v) { c.setInput(src, v); }, fs, kLearnAmp, kLearnSec); }
    c.learnEnd(); c.setNewton(opt.pred, opt.tol); c.setSubstep(opt.sub); c.setLagCaps(opt.lagC); c.clearCounters();
    setModeRaw(true, false); c.load(s0[1]); sym = true; mojoMode = false;
    dcOk = ok;
  }
  // m: bit0 = SYM, bit1 = MOJO
  void setModeRaw(bool s, bool mj) {
    c.setSwitch(sw1, s ? 1.0 / kRswOn : 1.0 / kRshunt);
    c.setSwitch(sw2m, mj ? 1.0 / kRswOn : 1.0 / kRshunt); c.setSwitch(sw2g, mj ? 1.0 / kRshunt : 1.0 / kRswOn);
    c.setSwitch(sw2b, mj ? 1.0 / kRswOn : 1.0 / kRshunt);
  }
  void setMode(bool s, bool mj) { if (s != sym || mj != mojoMode) { sym = s; mojoMode = mj; setModeRaw(s, mj); } }
  void setLoad(double r) { c.setSwitch(rl, 1.0 / r); }
  void reset() { c.load(s0[(sym ? 1 : 0) | (mojoMode ? 2 : 0)]); }
  inline double proc(double vin) { c.setInput(src, vin); c.step(); return c.v(OUT); }
};
}  // namespace mojo
