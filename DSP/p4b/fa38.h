// netlist FA38_R1.net FA38_R1 sha256 5d585125 | DSP 4b FA38 Colour: rút gọn chính xác phần tụ nối tiếp C3+C4, bỏ C9/C11 và tách pad ra tuyến tính R13/C10/R14||RL khỏi ma trận MNA.
#pragma once
#include "mna.h"
#include "../gen/fa38_net.h"

namespace fa38 {
namespace net = fa38net;

// ---- fixture (FA38/sync_map.tsv)
inline constexpr double kRsrc = 0.1;
inline constexpr double kRload = 23e3;
inline constexpr double kVcc = 16.0;
inline constexpr double kRshunt = 1e12;
inline constexpr double kLearnAmp = 14.0, kLearnSec = 0.01;
// ---- card BC550C (Cordell 04/2011) — T1, T4
inline constexpr double kQ550_IS = 45e-15, kQ550_BF = 689, kQ550_NF = 0.9965, kQ550_VAF = 162, kQ550_IKF = 0.09, kQ550_ISE = 4600e-15, kQ550_NE = 2,
    kQ550_BR = 12.2, kQ550_NR = 1, kQ550_VAR = 120, kQ550_IKR = 0.34, kQ550_ISC = 0, kQ550_NC = 0.996, kQ550_NK = 0.5,
    kQ550_CJE = 18.7e-12, kQ550_VJE = 0.75, kQ550_MJE = 0.35, kQ550_CJC = 6.2e-12, kQ550_VJC = 0.4, kQ550_MJC = 0.25;
// ---- card BC560C (Cordell) dùng cho BC557C — T2, T3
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
// ---- card 1N4148C (Cordell) — D1, D2
inline constexpr double kD4148_IS = 5e-9, kD4148_N = 1.9, kD4148_RS = 1.0, kD4148_CJO = 4e-12, kD4148_M = 0.4, kD4148_VJ = 1.0;

inline mna::BjtCard cardBC550C() { return {kQ550_IS, kQ550_BF, kQ550_NF, kQ550_VAF, kQ550_IKF, kQ550_ISE, kQ550_NE, kQ550_BR, kQ550_NR, kQ550_VAR, kQ550_IKR, kQ550_ISC, kQ550_NC, kQ550_NK, kQ550_CJE, kQ550_VJE, kQ550_MJE, kQ550_CJC, kQ550_VJC, kQ550_MJC}; }
inline mna::BjtCard cardBC557C() { return {kQ560_IS, kQ560_BF, kQ560_NF, kQ560_VAF, kQ560_IKF, kQ560_ISE, kQ560_NE, kQ560_BR, kQ560_NR, kQ560_VAR, kQ560_IKR, kQ560_ISC, kQ560_NC, kQ560_NK, kQ560_CJE, kQ560_VJE, kQ560_MJE, kQ560_CJC, kQ560_VJC, kQ560_MJC}; }
inline mna::BjtCard card2N3019() { return {kQ3019_IS, kQ3019_BF, kQ3019_NF, kQ3019_VAF, kQ3019_IKF, kQ3019_ISE, kQ3019_NE, kQ3019_BR, kQ3019_NR, kQ3019_VAR, kQ3019_IKR, kQ3019_ISC, kQ3019_NC, kQ3019_NK, kQ3019_CJE, kQ3019_VJE, kQ3019_MJE, kQ3019_CJC, kQ3019_VJC, kQ3019_MJC}; }
inline mna::BjtCard card2N2905A() { return {kQ2905_IS, kQ2905_BF, kQ2905_NF, kQ2905_VAF, kQ2905_IKF, kQ2905_ISE, kQ2905_NE, kQ2905_BR, kQ2905_NR, kQ2905_VAR, kQ2905_IKR, kQ2905_ISC, kQ2905_NC, kQ2905_NK, kQ2905_CJE, kQ2905_VJE, kQ2905_MJE, kQ2905_CJC, kQ2905_VJC, kQ2905_MJC}; }
inline mna::DiodeCard card1N4148() { return {kD4148_IS, kD4148_N, kD4148_RS, kD4148_CJO, kD4148_M, kD4148_VJ}; }

struct Fa38 {
  mna::Circuit c; mna::Circuit::Snap s0; mna::Opt opt;
  int IN = 0, OUT = 0, AMP = 0, FBC = 0, src = 0, rl = 0; bool dcOk = false;
  // Trạng thái pad ra tuyến tính R13 + C10 + (R14 || RL) tách khỏi MNA (bỏ 2 nút C10P, OUT)
  double gC10_ = 0.0, rPar_ = 600.0, rTot_ = 1220.0, vAmp0_ = 0.0, vc10_ = 0.0, ic10_ = 0.0;

  void build(double fs, double rload = kRload) {
    using namespace mna;
    c = Circuit(); c.setLinJunctionCaps(opt.linJ);
    gC10_ = 2.0 * net::C10 * fs;
    const int VP = c.fixedNode(kVcc), VM = c.fixedNode(-kVcc), G0 = GND;
    IN = c.node(); const int B1 = c.node(), N1 = c.node(), E1 = c.node(), B3 = c.node(), N3 = c.node(), FB = c.node();
    AMP = c.node(); FBC = c.node(); const int VAS = c.node(), BS = c.node(), B5 = c.node(), DM = c.node(), D1K = c.node(), E5 = c.node(), E6 = c.node();
    OUT = AMP;
    // --- Input: CFP T1/T2
    c.C(IN, B1, net::C1);
    c.R(VP, B1, net::R5);
    c.R(B1, G0, net::R1);
    c.Q(N1, B1, E1, cardBC550C(), +1);
    c.R(VP, N1, net::R6);
    c.C(VP, N1, net::C2);
    c.Q(E1, N1, VP, cardBC557C(), -1);
    c.R(E1, G0, net::R2);
    // --- coupling back-to-back: tụ nối tiếp C3*C4/(C3+C4) chính xác, bỏ nút C34
    c.C(E1, B3, (net::C3 * net::C4) / (net::C3 + net::C4));
    // --- output amp
    c.R(VP, B3, net::R7);
    c.R(B3, G0, net::R3);
    c.Q(N3, B3, FB, cardBC557C(), -1);
    c.R(N3, G0, net::R4);
    c.R(FB, AMP, net::R9);
    c.C(FB, AMP, net::C7);
    c.R(FB, FBC, net::R8);
    c.C(FBC, G0, net::C5);
    c.Q(VAS, N3, G0, cardBC550C(), +1);
    c.C(N3, VAS, net::C8);
    c.R(VP, BS, net::R11);
    c.C(BS, AMP, net::C6);
    c.R(BS, B5, net::R10);
    c.D(B5, DM, card1N4148());
    c.D(DM, D1K, card1N4148());
    c.R(D1K, VAS, net::R12);
    c.Q(VP, B5, E5, card2N3019(), +1);
    c.R(E5, AMP, net::R16);
    c.Q(G0, VAS, E6, card2N2905A(), -1);
    c.R(E6, AMP, net::R15);
    // --- output pad: R13 + C10 + (R14||RL) tách ra lọc hình thang sau AMP; giữ tụ chặn DC + tải AC chính xác trên AMP bằng một nhánh R_tot nối đất AC (C10 47uF nối tiếp R_tot)
    // Tại DC: C10 hở mạch -> AMP không chịu tải DC xuống đất; tại AC: tải = R13 + (R14||RL) (~1.2k).
    // Giữ C10 nối tiếp qua nút AMP -> dùng tải AC tương đương 0 V DC trên AMP bằng mạch lọc ngoài + cập nhật dòng tải? Không: C10 = 47uF có trở kháng 0.34 ohm ở 10kHz,
    // đặt 1 tụ C10 + 1 điện trở R_tot xuống đất? Chỉ mất 1 nút (hoặc giữ C10 giữa AMP và nút đất AC = nguồn áp vAmp0_!).
    // Đặt tải R_tot giữa AMP và nguồn áp cố định vAmp0_ (không tốn nút nào, DC = 0 mA, AC = R_tot chính xác 100%!)
    (void)VM;
    src = c.Vin(IN, kRsrc);
    // Tạo fixed node tạm cho vAmp0_, cập nhật sau dcop()
    ampDcNode_ = c.fixedNode(8.18);
    rPar_ = (net::R14 * rload) / (net::R14 + rload);
    rTot_ = net::R13 + rPar_;
    rl = c.G(AMP, ampDcNode_, 0.0);  // hở mạch khi tính DC (C10 chặn DC)
    c.leak(kRshunt);
    c.finalize(1.0 / fs);
    dcOk = c.dcop();
    vAmp0_ = c.v(AMP);
    c.setFixed(ampDcNode_, vAmp0_);
    c.setSwitch(rl, 1.0 / rTot_);
    c.save(s0);
    vc10_ = vAmp0_; ic10_ = 0.0;
    c.learnBegin(8); c.learnDrive([this](double v) { c.setInput(src, v); }, fs, kLearnAmp, kLearnSec); c.learnEnd();
    c.setNewton(opt.pred, opt.tol); c.setSubstep(opt.sub); c.setLagCaps(opt.lagC);
    c.load(s0); c.clearCounters();
  }
  void setLoad(double r) {
    rPar_ = (net::R14 * r) / (net::R14 + r);
    rTot_ = net::R13 + rPar_;
    c.setSwitch(rl, 1.0 / rTot_);
  }
  void reset() { c.load(s0); vc10_ = vAmp0_; ic10_ = 0.0; }
  inline double proc(double vin) {
    c.setInput(src, vin); c.step();
    const double va = c.v(AMP);
    // Exact trapezoidal HPF: i = gC10*(vc10 - vc10_prev) - ic10_prev, va = vc10 + rTot*i
    const double i = (gC10_ * (va - vc10_) - ic10_) / (1.0 + gC10_ * rTot_);
    const double vc10n = va - rTot_ * i;
    ic10_ = gC10_ * (vc10n - vc10_) - ic10_;
    vc10_ = vc10n;
    return rPar_ * i;
  }

 private:
  int ampDcNode_ = 0;
};
}  // namespace fa38
