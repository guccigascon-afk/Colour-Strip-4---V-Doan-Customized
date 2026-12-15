// netlist FA38_R1.net FA38_R1 sha256 5d585125 | DSP 4a oracle FA38 Colour: dịch 1:1 từng dòng netlist sang mna::Circuit. Trị số linh kiện = net:: (gen/fa38_net.h).
// Hằng ngoài netlist (fixture + card model SPICE mốc spice/models_vendor.lib) khai ở đây, mỗi tên có dòng trong FA38/sync_map.tsv (biểu thức "-").
#pragma once
#include "mna.h"
#include "../gen/fa38_net.h"

namespace fa38 {
namespace net = fa38net;

// ---- fixture (FA38/sync_map.tsv)
inline constexpr double kRsrc = 0.1;      // trở ra op-amp drive Palette [S] UNVERIFIED
inline constexpr double kRload = 23e3;    // tải SPICE mốc; trong strip thay bằng Zmod của Palette (15,4k..22,8k)
inline constexpr double kVcc = 16.0;      // rail +16 V [hãng]
inline constexpr double kRshunt = 1e12;   // rò mỗi nút (.options rshunt) [S]
inline constexpr double kLearnAmp = 14.0, kLearnSec = 0.01;   // 4b: biên độ/độ dài tín hiệu học thứ tự trụ (thuật toán, không phải linh kiện)
// ---- card BC550C (Cordell 04/2011) — T1, T4
inline constexpr double kQ550_IS = 45e-15, kQ550_BF = 689, kQ550_NF = 0.9965, kQ550_VAF = 162, kQ550_IKF = 0.09, kQ550_ISE = 4600e-15, kQ550_NE = 2,
    kQ550_BR = 12.2, kQ550_NR = 1, kQ550_VAR = 120, kQ550_IKR = 0.34, kQ550_ISC = 0, kQ550_NC = 0.996, kQ550_NK = 0.5,
    kQ550_CJE = 18.7e-12, kQ550_VJE = 0.75, kQ550_MJE = 0.35, kQ550_CJC = 6.2e-12, kQ550_VJC = 0.4, kQ550_MJC = 0.25;
// ---- card BC560C (Cordell) dùng cho BC557C — T2, T3 (= SPICE mốc spice/out; card hãng BC857C lệch < 1 dB, DECISIONS)
inline constexpr double kQ560_IS = 60e-15, kQ560_BF = 900, kQ560_NF = 1, kQ560_VAF = 160, kQ560_IKF = 0.10, kQ560_ISE = 70e-15, kQ560_NE = 1.42,
    kQ560_BR = 3, kQ560_NR = 1, kQ560_VAR = 0, kQ560_IKR = 0, kQ560_ISC = 0, kQ560_NC = 2, kQ560_NK = 0.5,
    kQ560_CJE = 19e-12, kQ560_VJE = 0.75, kQ560_MJE = 0.3, kQ560_CJC = 3.9e-12, kQ560_VJC = 0.75, kQ560_MJC = 0.3;
// ---- card 2N3019 (Central rev A) — T5
inline constexpr double kQ3019_IS = 101e-15, kQ3019_BF = 154, kQ3019_NF = 1, kQ3019_VAF = 161, kQ3019_IKF = 0.5, kQ3019_ISE = 117e-12, kQ3019_NE = 2,
    kQ3019_BR = 4, kQ3019_NR = 1, kQ3019_VAR = 28, kQ3019_IKR = 1.27, kQ3019_ISC = 0, kQ3019_NC = 2, kQ3019_NK = 0.5,
    kQ3019_CJE = 62.2e-12, kQ3019_VJE = 1.1, kQ3019_MJE = 0.5, kQ3019_CJC = 26e-12, kQ3019_VJC = 0.3, kQ3019_MJC = 0.3;
// ---- card 2N2905A (Central rev A) — T6
inline constexpr double kQ2905_IS = 15.294e-15, kQ2905_BF = 297.85, kQ2905_NF = 1, kQ2905_VAF = 100, kQ2905_IKF = 1.6607, kQ2905_ISE = 29.577e-15,
    kQ2905_NE = 1.5507, kQ2905_BR = 476, kQ2905_NR = 1, kQ2905_VAR = 100, kQ2905_IKR = 2.227, kQ2905_ISC = 7.6418e-9, kQ2905_NC = 2.1591,
    kQ2905_NK = 0.97918, kQ2905_CJE = 33.186e-12, kQ2905_VJE = 0.8716, kQ2905_MJE = 0.40799, kQ2905_CJC = 15.649e-12, kQ2905_VJC = 0.56868,
    kQ2905_MJC = 0.3619;
// ---- card 1N4148C (Cordell) — D1, D2 (VJ mặc định SPICE 1 V)
inline constexpr double kD4148_IS = 5e-9, kD4148_N = 1.9, kD4148_RS = 1.0, kD4148_CJO = 4e-12, kD4148_M = 0.4, kD4148_VJ = 1.0;

inline mna::BjtCard cardBC550C() { return {kQ550_IS, kQ550_BF, kQ550_NF, kQ550_VAF, kQ550_IKF, kQ550_ISE, kQ550_NE, kQ550_BR, kQ550_NR, kQ550_VAR, kQ550_IKR, kQ550_ISC, kQ550_NC, kQ550_NK, kQ550_CJE, kQ550_VJE, kQ550_MJE, kQ550_CJC, kQ550_VJC, kQ550_MJC}; }
inline mna::BjtCard cardBC557C() { return {kQ560_IS, kQ560_BF, kQ560_NF, kQ560_VAF, kQ560_IKF, kQ560_ISE, kQ560_NE, kQ560_BR, kQ560_NR, kQ560_VAR, kQ560_IKR, kQ560_ISC, kQ560_NC, kQ560_NK, kQ560_CJE, kQ560_VJE, kQ560_MJE, kQ560_CJC, kQ560_VJC, kQ560_MJC}; }
inline mna::BjtCard card2N3019() { return {kQ3019_IS, kQ3019_BF, kQ3019_NF, kQ3019_VAF, kQ3019_IKF, kQ3019_ISE, kQ3019_NE, kQ3019_BR, kQ3019_NR, kQ3019_VAR, kQ3019_IKR, kQ3019_ISC, kQ3019_NC, kQ3019_NK, kQ3019_CJE, kQ3019_VJE, kQ3019_MJE, kQ3019_CJC, kQ3019_VJC, kQ3019_MJC}; }
inline mna::BjtCard card2N2905A() { return {kQ2905_IS, kQ2905_BF, kQ2905_NF, kQ2905_VAF, kQ2905_IKF, kQ2905_ISE, kQ2905_NE, kQ2905_BR, kQ2905_NR, kQ2905_VAR, kQ2905_IKR, kQ2905_ISC, kQ2905_NC, kQ2905_NK, kQ2905_CJE, kQ2905_VJE, kQ2905_MJE, kQ2905_CJC, kQ2905_VJC, kQ2905_MJC}; }
inline mna::DiodeCard card1N4148() { return {kD4148_IS, kD4148_N, kD4148_RS, kD4148_CJO, kD4148_M, kD4148_VJ}; }

struct Fa38 {
  mna::Circuit c; mna::Circuit::Snap s0; mna::Opt opt;
  int IN = 0, OUT = 0, AMP = 0, FBC = 0, src = 0, rl = 0; bool dcOk = false;

  void build(double fs, double rload = kRload) {
    using namespace mna;
    c = Circuit(); c.setLinJunctionCaps(opt.linJ);
    const int VP = c.fixedNode(kVcc), VM = c.fixedNode(-kVcc), G0 = GND;
    IN = c.node(); const int B1 = c.node(), N1 = c.node(), E1 = c.node(), C34 = c.node(), B3 = c.node(), N3 = c.node(), FB = c.node();
    AMP = c.node(); FBC = c.node(); const int VAS = c.node(), BS = c.node(), B5 = c.node(), DM = c.node(), D1K = c.node(), E5 = c.node(), E6 = c.node();
    const int C10P = c.node(); OUT = c.node();
    // --- Input: CFP T1/T2
    c.C(IN, B1, net::C1);
    c.R(VP, B1, net::R5);
    c.R(B1, G0, net::R1);
    c.Q(N1, B1, E1, cardBC550C(), +1);          // T1 NPN B=B1 C=N1 E=E1
    c.R(VP, N1, net::R6);
    c.C(VP, N1, net::C2);
    c.Q(E1, N1, VP, cardBC557C(), -1);          // T2 PNP B=N1 C=E1 E=V+
    c.R(E1, G0, net::R2);
    // --- coupling back-to-back
    c.C(E1, C34, net::C3);
    c.C(C34, B3, net::C4);
    // --- output amp
    c.R(VP, B3, net::R7);
    c.R(B3, G0, net::R3);
    c.Q(N3, B3, FB, cardBC557C(), -1);          // T3 PNP B=B3 C=N3 E=FB
    c.R(N3, G0, net::R4);
    c.R(FB, AMP, net::R9);
    c.C(FB, AMP, net::C7);
    c.R(FB, FBC, net::R8);
    c.C(FBC, G0, net::C5);
    c.Q(VAS, N3, G0, cardBC550C(), +1);         // T4 NPN B=N3 C=VAS E=0V
    c.C(N3, VAS, net::C8);
    c.R(VP, BS, net::R11);
    c.C(BS, AMP, net::C6);
    c.R(BS, B5, net::R10);
    c.D(B5, DM, card1N4148());                  // D2 A=B5 K=DM
    c.D(DM, D1K, card1N4148());                 // D1 A=DM K=D1K
    c.R(D1K, VAS, net::R12);
    c.Q(VP, B5, E5, card2N3019(), +1);          // T5 NPN B=B5 C=V+ E=E5
    c.R(E5, AMP, net::R16);
    c.Q(G0, VAS, E6, card2N2905A(), -1);        // T6 PNP B=VAS C=0V E=E6
    c.R(E6, AMP, net::R15);
    // --- output pad
    c.R(AMP, C10P, net::R13);
    c.C(C10P, OUT, net::C10);
    c.R(OUT, G0, net::R14);
    // --- rail decoupling: hai đầu là nút cố định -> không ảnh hưởng (giữ để đủ dòng netlist)
    c.C(VP, G0, net::C9);
    c.C(G0, VM, net::C11);
    // LEDR/LEDB/CON1: chỉ LED, ngoài đường tín hiệu (không dịch). J1: cổng.
    // --- fixture
    src = c.Vin(IN, kRsrc);
    rl = c.G(OUT, G0, 1.0 / rload);
    c.leak(kRshunt);
    c.finalize(1.0 / fs);
    dcOk = c.dcop();
    c.save(s0);
    // 4b: học thứ tự trụ LU thưa (tín hiệu tới rail kẹp Palette), rồi trả về điểm làm việc DC
    c.learnBegin(8); c.learnDrive([this](double v) { c.setInput(src, v); }, fs, kLearnAmp, kLearnSec); c.learnEnd(); c.setNewton(opt.pred, opt.tol); c.setSubstep(opt.sub); c.setLagCaps(opt.lagC);
    c.load(s0); c.clearCounters();
  }
  void setLoad(double r) { c.setSwitch(rl, 1.0 / r); }
  void reset() { c.load(s0); }
  inline double proc(double vin) { c.setInput(src, vin); c.step(); return c.v(OUT); }
};
}  // namespace fa38
