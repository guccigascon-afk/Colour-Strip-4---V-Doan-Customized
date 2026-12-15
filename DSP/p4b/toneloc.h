// netlist TL_R4.net TL_R4 sha256 1892b2b6 | DSP 4a oracle Toneloc Colour: dịch 1:1 netlist TL_R4 sang mna::Circuit. Trị số linh kiện = net:: (gen/tl_net.h).
// Hằng ngoài netlist (fixture, proxy, tham số có tên UNVERIFIED) khai ở đây, mỗi tên có dòng trong TONELOC/sync_map.tsv (biểu thức "-").
// Lớp target-fit (UNVERIFIED, bật/tắt được qua Params): Vp/IDSS 2N5458 (G1), TL_IO_GAIN. TL_REL (R_REL), pad sidechain R_SCS/R_SCG và
// TL_SC_GAIN (R_PADS/R_PADG) là ref trong netlist nên đi qua net:: như mọi linh kiện; gap G6 timing đã ghi ở HW, không fit lại.
#pragma once
#include <cmath>
#include "mna.h"
#include "../gen/tl_net.h"

namespace toneloc {
namespace net = tlnet;

// ---- fixture (TONELOC/sync_map.tsv)
inline constexpr double kRsrc = 0.1;      // trở ra op-amp drive Palette [S] UNVERIFIED
inline constexpr double kVa = 16.0;       // A+ = +16 V Colour, lõi chạy thẳng (H3a, G3) UNVERIFIED
inline constexpr double kVee = 16.0;      // V- = -16 V (IC1) [hãng]
inline constexpr double kRshunt = 1e12;   // rò mỗi nút [S]
inline constexpr double kLearnAmp = 14.0, kLearnSec = 0.01;   // 4b: tín hiệu học thứ tự trụ (thuật toán)
inline constexpr double kRswOn = 1e-3;    // jumper SLO đóng (dây)
inline constexpr double kAol = 1e5;       // NE5532 hành vi = deck SPICE HW
inline constexpr double kVsat = 14.0;     // swing NE5532 ở +/-16 V (onsemi NE5532/D Rev.2 nội suy) UNVERIFIED
inline constexpr double kTlIoGainDb = 15.2;   // TL_IO_GAIN: makeup I/O NE5532 cho unity dưới threshold, PLACEHOLDER (DECISIONS Block 4)
// ---- card 2N5088 (Central rev A) — Q1 Q2 Q4 Q5
inline constexpr double kQ5088_IS = 38.116e-15, kQ5088_BF = 599.06, kQ5088_NF = 1, kQ5088_VAF = 100, kQ5088_IKF = 0.76234, kQ5088_ISE = 38.128e-15,
    kQ5088_NE = 1.9979, kQ5088_BR = 10.364, kQ5088_NR = 1, kQ5088_VAR = 100, kQ5088_IKR = 1.581, kQ5088_ISC = 803.76e-15, kQ5088_NC = 1.5928,
    kQ5088_NK = 1.2265, kQ5088_CJE = 11.658e-12, kQ5088_VJE = 1.2545, kQ5088_MJE = 0.46406, kQ5088_CJC = 5.3208e-12, kQ5088_VJC = 0.42236,
    kQ5088_MJC = 0.29245;
// ---- card TIS93 -> PN2907A (Central rev A; Toneloc BOM dùng PN2907A) — Q6 Q7
inline constexpr double kQ2907_IS = 15.294e-15, kQ2907_BF = 297.85, kQ2907_NF = 1, kQ2907_VAF = 100, kQ2907_IKF = 1.6607, kQ2907_ISE = 29.577e-15,
    kQ2907_NE = 1.5507, kQ2907_BR = 476, kQ2907_NR = 1, kQ2907_VAR = 100, kQ2907_IKR = 2.227, kQ2907_ISC = 7.6418e-9, kQ2907_NC = 2.1591,
    kQ2907_NK = 0.97918, kQ2907_CJE = 33.186e-12, kQ2907_VJE = 0.8716, kQ2907_MJE = 0.40799, kQ2907_CJC = 15.649e-12, kQ2907_VJC = 0.56868,
    kQ2907_MJC = 0.3619;
// ---- 2N5458 PROXY (card Central 2N5457) + FIT Block 1 (spice/models_m62v_fit.lib): G1 UNVERIFIED, lớp target-fit
inline constexpr double kJ5458_VTO = -4.1, kJ5458_BETA = 3.569e-4, kJ5458_LAMBDA = 883.30e-6, kJ5458_IS = 783.14e-18, kJ5458_RD = 1.0,
    kJ5458_RS = 1.0, kJ5458_CGS = 4.5e-12, kJ5458_CGD = 3.0e-12, kJ5458_PB = 0.5;
// ---- 2N5458 proxy chưa fit (typ datasheet, models_m62v.lib): giá trị khi TẮT lớp target-fit
inline constexpr double kJ5458typ_VTO = -4.282, kJ5458typ_BETA = 3.272e-4;

inline mna::BjtCard card2N5088() { return {kQ5088_IS, kQ5088_BF, kQ5088_NF, kQ5088_VAF, kQ5088_IKF, kQ5088_ISE, kQ5088_NE, kQ5088_BR, kQ5088_NR, kQ5088_VAR, kQ5088_IKR, kQ5088_ISC, kQ5088_NC, kQ5088_NK, kQ5088_CJE, kQ5088_VJE, kQ5088_MJE, kQ5088_CJC, kQ5088_VJC, kQ5088_MJC}; }
inline mna::BjtCard cardTIS93() { return {kQ2907_IS, kQ2907_BF, kQ2907_NF, kQ2907_VAF, kQ2907_IKF, kQ2907_ISE, kQ2907_NE, kQ2907_BR, kQ2907_NR, kQ2907_VAR, kQ2907_IKR, kQ2907_ISC, kQ2907_NC, kQ2907_NK, kQ2907_CJE, kQ2907_VJE, kQ2907_MJE, kQ2907_CJC, kQ2907_VJC, kQ2907_MJC}; }
inline mna::JfetCard card2N5458(bool fit) {
  return {fit ? kJ5458_VTO : kJ5458typ_VTO, fit ? kJ5458_BETA : kJ5458typ_BETA, kJ5458_LAMBDA, kJ5458_IS, kJ5458_RD, kJ5458_RS, kJ5458_CGS, kJ5458_CGD, kJ5458_PB};
}

struct Toneloc {
  mna::Circuit c; mna::Circuit::Snap s0[2]; mna::Opt opt;
  int IN = 0, DS = 0, OUT_E = 0, CTL = 0, src = 0, slo = 0; bool dcOk = false, sloOn = false; double gio = 1.0, padScale = 1.0;

  // fit: lớp target-fit 2N5458 (Vp 4,1 V fit) bật; ioGain: TL_IO_GAIN bật (tắt = 0 dB, thấy gain thô của lõi)
  void build(double fs, bool fit = true, bool ioGain = true) {
    using namespace mna;
    c = Circuit(); c.setLinJunctionCaps(opt.linJ);
    gio = ioGain ? std::pow(10.0, kTlIoGainDb / 20.0) : 1.0;
    const int AP = c.fixedNode(kVa), VM = c.fixedNode(-kVee), G0 = GND;
    const int BP = c.node(), NA = c.node(), IN2 = c.node(), G9 = c.node(), S = c.node();
    const int NC1 = c.node(), B1 = c.node(), B2 = c.node(), OUT1 = c.node(); DS = c.node(); OUT_E = DS;
    const int SCI = c.node(), SC1 = c.node(), NFB = c.node(), N3 = c.node(), B4 = c.node(), C4 = c.node(), E4 = c.node();
    const int B5 = c.node(), C5 = c.node(), E5 = c.node(), B6 = c.node(), E6 = c.node(), B7 = c.node(), E7 = c.node(); CTL = c.node();
    const int SLO = c.node();
    IN = NA;
    // --- nguồn nội bộ (C_A giữa AP và G0 cố định -> bỏ)
    c.R(AP, BP, net::R_AB);
    c.C(BP, G0, net::C_B);
    // --- gain cell: Thevenin tương đương chính xác cho kRsrc + R_PADS + R_PADG + R_IN -> NA (bỏ 2 nút tuyến tính IN, INP)
    const double rSrcPad = kRsrc + net::R_PADS;
    padScale = net::R_PADG / (rSrcPad + net::R_PADG);
    const double rThIn = net::R_IN + (rSrcPad * net::R_PADG) / (rSrcPad + net::R_PADG);
    c.C(NA, IN2, net::C_IN);
    c.J(IN2, G9, S, card2N5458(fit));           // Q9 NJF D=IN2 G=G9 S=S
    c.R(IN2, S, net::R_DS);
    c.R(CTL, G9, net::R_G);
    c.R(BP, S, net::R_SB);
    c.R(S, G0, net::R_SG);
    c.C(S, G0, net::C_S);
    // --- main amp Q1/Q2 (OUT_E hở mạch = DS, bỏ nút treo OUT_E)
    c.C(IN2, B1, net::C_C1);
    c.R(BP, NC1, net::R_CC);
    c.R(NC1, B1, net::R_B1);
    c.Q(NC1, B1, B2, card2N5088(), +1);         // Q1 B=B1 C=NC1 E=B2
    c.Q(NC1, B2, OUT1, card2N5088(), +1);       // Q2 B=B2 C=NC1 E=OUT1
    c.R(B2, OUT1, net::R_BE2);
    c.R(OUT1, B1, net::R_FB);
    c.C(OUT1, B1, net::C_FB);
    c.R(OUT1, G0, net::R_E2);
    c.C(OUT1, DS, net::C_O);
    // --- sidechain: pad + IC1.A (hyp C)
    c.R(DS, SCI, net::R_SCS);
    c.R(SCI, G0, net::R_SCG);
    c.OA(SC1, SCI, NFB, kAol, kVsat);           // IC1.A: 1=SC1 out, 3=SCI +, 2=NFB −
    // IC1.B: 5=0V +, 6=7=PK follower đỗ -> ra 0 V, không nối đi đâu: không dịch (không ảnh hưởng)
    c.R(NFB, G0, net::R_NG);
    c.R(NFB, SC1, net::R_NF);
    c.C(NFB, SC1, net::C_NF);
    c.R(SC1, N3, net::R_D);
    c.C(B4, N3, net::C_D);
    c.R(AP, C4, net::R_C4);
    c.R(C4, B4, net::R_CB4);
    c.R(B4, E4, net::R_BE4);
    c.R(E4, G0, net::R_E4);
    c.Q(C4, B4, E4, card2N5088(), +1);          // Q4
    // --- phase splitter Q5 + PNP rectifier Q6/Q7
    c.C(C4, B5, net::C_45);
    c.R(AP, B5, net::R_B5A);
    c.R(B5, G0, net::R_B5B);
    c.R(AP, C5, net::R_C5);
    c.R(E5, G0, net::R_E5);
    c.Q(C5, B5, E5, card2N5088(), +1);          // Q5
    c.C(B6, C5, net::C_56);
    c.R(AP, B6, net::R_B6);
    c.R(AP, E6, net::R_E6);
    c.Q(CTL, B6, E6, cardTIS93(), -1);          // Q6 PNP B=B6 C=CTL E=E6
    c.C(B7, E5, net::C_57);
    c.R(AP, B7, net::R_B7);
    c.R(AP, E7, net::R_E7);
    c.Q(CTL, B7, E7, cardTIS93(), -1);          // Q7 PNP B=B7 C=CTL E=E7
    c.R(CTL, G0, net::R_REL);
    c.C(CTL, G0, net::C_REL);
    c.C(CTL, SLO, net::C_SLO);
    // --- fixture
    src = c.Vin(IN, rThIn);
    slo = c.G(SLO, G0, 1.0 / kRshunt);          // jumper SLO->0V: hở (FST) mặc định
    c.leak(kRshunt);
    (void)VM;
    c.finalize(1.0 / fs);
    // DC cho cả hai vị trí jumper (đổi FST/SLO không cấp phát)
    c.setSwitch(slo, 1.0 / kRswOn); bool ok1 = c.dcop(); c.save(s0[1]);
    c.setSwitch(slo, 1.0 / kRshunt); bool ok0 = c.dcop(); c.save(s0[0]);
    dcOk = ok0 && ok1; sloOn = false;
    // 4b: học thứ tự trụ LU thưa trên cả hai vị trí jumper, rồi trả về điểm làm việc DC (FST)
    c.learnBegin(8);
    for (int m = 1; m >= 0; --m) { c.setSwitch(slo, m ? 1.0 / kRswOn : 1.0 / kRshunt); c.load(s0[m]);
      c.learnDrive([this](double v) { c.setInput(src, v * padScale); }, fs, kLearnAmp, kLearnSec); }
    c.learnEnd(); c.setNewton(opt.pred, opt.tol); c.setSubstep(opt.sub); c.setLagCaps(opt.lagC); c.load(s0[0]); c.clearCounters();
  }
  void setSlo(bool on) { if (on != sloOn) { sloOn = on; c.setSwitch(slo, on ? 1.0 / kRswOn : 1.0 / kRshunt); } }
  void reset() { c.load(s0[sloOn ? 1 : 0]); }
  void setFit(bool fit) { c.setJfetCard(0, card2N5458(fit)); }   // 4b: lớp target-fit bật/tắt RT (điểm DC giữ theo lúc build)
  inline double proc(double vin) {
    c.setInput(src, vin * padScale); c.step();
    const double y = gio * c.v(OUT_E);
    return y > kVsat ? kVsat : (y < -kVsat ? -kVsat : y);   // I/O NE5532 (TL_IO_GAIN) swing
  }
};
}  // namespace toneloc
