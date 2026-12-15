// mna.h — V-Strip Colour DSP 4a oracle: bộ giải MNA phi tuyến tổng quát (Newton mỗi mẫu, tụ hình thang), double.
// Không chứa trị số linh kiện: mạch (fa38.h, toneloc.h, mojo.h) dựng phần tử bằng net:: (gen_consts.py) và hằng model/fixture (*_consts.h, sync_map.tsv).
// Model thiết bị = ngspice 47 (cách HW chạy SPICE mốc), chỉ phần ảnh hưởng dải audio:
//   BJT  Gummel-Poon DC (IS NF BF ISE NE NR BR ISC NC VAF VAR IKF IKR NK) + tụ tiếp giáp CJE/CJC (FC 0,5). BỎ: RB/RE/RC, TF/TR (khuếch tán), nhiệt.
//   JFET ngspice level 1 (VTO BETA LAMBDA, B = 1) + RD/RS (nút trong) + diode cổng IS N = 1 + CGS/CGD lũy thừa 0,5 (ngspice bỏ qua M của card PSpice).
//   Diode Shockley IS N + RS (nút trong) + CJO M VJ (FC 0,5). BỎ: TT, BV.
//   Op-amp hành vi = deck SPICE HW: out = Vsat·tanh(A·(v+ − v−)/Vsat), nguồn áp lý tưởng.
//   GMIN 1e-12 song song mỗi tiếp giáp (ngspice) + rò kRshunt mỗi nút (fixture SPICE .options rshunt).
// Không cấp phát sau finalize(); step() RT-safe.
#pragma once
#include <cmath>
#include <vector>
#include <cstring>
#include <algorithm>
#define _CRT_SECURE_NO_WARNINGS

namespace mna {

constexpr double kVt = 1.380649e-23 * 300.15 / 1.602176634e-19;   // kT/q ở 27 °C (TNOM ngspice)
constexpr double kGmin = 1e-12;                                  // GMIN ngspice
constexpr int GND = -1;

struct BjtCard { double IS, BF, NF, VAF, IKF, ISE, NE, BR, NR, VAR, IKR, ISC, NC, NK, CJE, VJE, MJE, CJC, VJC, MJC; };
struct JfetCard { double VTO, BETA, LAMBDA, IS, RD, RS, CGS, CGD, PB; };
struct DiodeCard { double IS, N, RS, CJO, M, VJ; };

// SPICE pnjlim
static inline double pnjlim(double vnew, double vold, double vt, double vcrit, bool& lim) {
  if (vnew > vcrit && std::fabs(vnew - vold) > 2.0 * vt) {
    lim = true;
    if (vold > 0) { const double arg = 1.0 + (vnew - vold) / vt; vnew = arg > 0 ? vold + vt * std::log(arg) : vcrit; }
    else vnew = vt * std::log(vnew / vt);
  }
  return vnew;
}
static inline double vcritOf(double nvt, double is) { return nvt * std::log(nvt / (1.4142135623730951 * is)); }
static inline double sexp(double x) { return x > 80.0 ? std::exp(80.0) * (1.0 + x - 80.0) : std::exp(x); }   // chặn tràn số

// Điện tích tiếp giáp suy giảm SPICE (FC = 0,5), trả q và C
static inline void depl(double v, double cj, double vj, double m, double& q, double& c) {
  if (cj <= 0) { q = c = 0; return; }
  const double fc = 0.5, fcv = fc * vj;
  if (v < fcv) {
    const double a = 1.0 - v / vj, s = std::pow(a, -m);
    c = cj * s; q = cj * vj / (1.0 - m) * (1.0 - a * s);
  } else {
    const double f1 = vj / (1.0 - m) * (1.0 - std::pow(1.0 - fc, 1.0 - m)), f2 = std::pow(1.0 - fc, 1.0 + m), f3 = 1.0 - fc * (1.0 + m);
    c = cj / f2 * (f3 + m * v / vj);
    q = cj * f1 + cj / f2 * (f3 * (v - fcv) + m / (2.0 * vj) * (v * v - fcv * fcv));
  }
}

class Circuit {
 public:
  // ---------- dựng mạch (trước finalize) ----------
  int node() { return n_++; }
  int fixedNode(double v) { fv_.push_back(v); return -2 - (int)(fv_.size() - 1); }
  void setFixed(int id, double v) { fv_[(size_t)(-2 - id)] = v; rebuild_ = true; }
  void R(int a, int b, double r) { lin_.push_back({a, b, 1.0 / r}); }
  void C(int a, int b, double c) { caps_.push_back({a, b, c, 0, 0}); }
  int G(int a, int b, double g) { sw_.push_back({a, b, g}); return (int)sw_.size() - 1; }   // dẫn nạp đổi được (công tắc, tải)
  int Vin(int a, double rsrc) { src_.push_back({a, 1.0 / rsrc, 0, 0}); return (int)src_.size() - 1; }   // nguồn áp lý tưởng + rsrc (Norton)
  void D(int a, int k, const DiodeCard& d) {
    Dio x{}; x.c = d; x.k = k; x.a = a;
    if (d.RS > 0) { x.ai = node(); R(a, x.ai, d.RS); } else x.ai = a;
    x.vcrit = vcritOf(d.N * kVt, d.IS); dio_.push_back(x);
  }
  void Q(int c, int b, int e, const BjtCard& m, int pol) { Bjt x{}; x.m = m; x.c = c; x.b = b; x.e = e; x.p = pol; x.vcrit = vcritOf(m.NF * kVt, m.IS); bjt_.push_back(x); }
  void J(int d, int g, int s, const JfetCard& m) {   // N-channel
    Jf x{}; x.m = m; x.g = g;
    x.di = m.RD > 0 ? node() : d; if (m.RD > 0) R(d, x.di, m.RD);
    x.si = m.RS > 0 ? node() : s; if (m.RS > 0) R(s, x.si, m.RS);
    x.vcrit = vcritOf(kVt, m.IS); jf_.push_back(x);
  }
  void OA(int out, int p, int n, double aol, double vsat) { Oa x{}; x.o = out; x.p = p; x.n = n; x.A = aol; x.vs = vsat; x.k = node(); oa_.push_back(x); }
  void leak(double r) { gleak_ = 1.0 / r; }

  void finalize(double h) {
    N_ = n_; A_.assign((size_t)N_ * N_, 0.0); A0_.assign((size_t)N_ * N_, 0.0); b_.assign(N_, 0.0); b0_.assign(N_, 0.0);
    x_.assign(N_, 0.0); xn_.assign(N_, 0.0); piv_.assign(N_, 0); setStep(h);
  }
  void setStep(double h) { h_ = h; rebuild_ = true; }
  void setSwitch(int i, double g) { if (sw_[(size_t)i].g != g) { sw_[(size_t)i].g = g; rebuild_ = true; } }
  void setInput(int i, double v) { src_[(size_t)i].v = v; }
  double v(int id) const { return id >= 0 ? x_[(size_t)id] : (id == GND ? 0.0 : fv_[(size_t)(-2 - id)]); }
  int size() const { return N_; }
  int lastIters() const { return it_; }
  int failCount() const { return fails_; }

  // ---------- điểm làm việc DC: tụ hở, bước nguồn ----------
  bool dcop() {
    std::vector<double> full = fv_;
    bool ok = false;
    std::fill(x_.begin(), x_.end(), 0.0);
    for (auto& d : dio_) d.vl = 0;
    for (auto& q : bjt_) q.vbe = q.vbc = 0;
    for (auto& j : jf_) j.vgs = j.vgd = 0;
    dc_ = true; rebuild_ = true;
    const int S = 40;
    for (int s = 1; s <= S; ++s) {
      for (size_t i = 0; i < fv_.size(); ++i) fv_[i] = full[i] * s / S;
      for (auto& sr : src_) sr.vsave = sr.v, sr.v = sr.v * s / S;
      rebuild_ = true; ok = newton(400);
      for (auto& sr : src_) sr.v = sr.vsave;
      if (!ok && s == S) break;
    }
    fv_ = full; rebuild_ = true; ok = newton(400);
    dc_ = false; rebuild_ = true;
    // khởi tạo trạng thái tụ
    for (auto& c : caps_) { c.vp = v(c.a) - v(c.b); c.ip = 0; }
    for (auto& d : dio_) { initQ(d.qj, d.c.CJO, d.c.VJ, d.c.M, v(d.ai) - v(d.k)); }
    for (auto& q : bjt_) { initQ(q.qbe, q.m.CJE, q.m.VJE, q.m.MJE, q.p * (v(q.b) - v(q.e))); initQ(q.qbc, q.m.CJC, q.m.VJC, q.m.MJC, q.p * (v(q.b) - v(q.c))); }
    for (auto& j : jf_) { initQ(j.qgs, j.m.CGS, j.m.PB, 0.5, v(j.g) - v(j.si)); initQ(j.qgd, j.m.CGD, j.m.PB, 0.5, v(j.g) - v(j.di)); }
    return ok;
  }

  // ---------- một bước thời gian (RT) ----------
  bool step() {
    const bool ok = newton(kMaxIt);
    if (!ok) ++fails_;
    for (auto& c : caps_) { const double vn = v(c.a) - v(c.b), g = 2.0 * c.c / h_; c.ip = g * (vn - c.vp) - c.ip; c.vp = vn; }
    for (auto& d : dio_) acceptQ(d.qj, d.c.CJO, d.c.VJ, d.c.M, v(d.ai) - v(d.k));
    for (auto& q : bjt_) { acceptQ(q.qbe, q.m.CJE, q.m.VJE, q.m.MJE, q.p * (v(q.b) - v(q.e))); acceptQ(q.qbc, q.m.CJC, q.m.VJC, q.m.MJC, q.p * (v(q.b) - v(q.c))); }
    for (auto& j : jf_) { acceptQ(j.qgs, j.m.CGS, j.m.PB, 0.5, v(j.g) - v(j.si)); acceptQ(j.qgd, j.m.CGD, j.m.PB, 0.5, v(j.g) - v(j.di)); }
    return ok;
  }

  // trạng thái (snapshot) để reset RT không cấp phát
  struct Snap { std::vector<double> x, cvp, cip, q; };
  void save(Snap& s) const {
    s.x = x_; s.cvp.clear(); s.cip.clear(); s.q.clear();
    for (auto& c : caps_) { s.cvp.push_back(c.vp); s.cip.push_back(c.ip); }
    auto pq = [&s](const Qs& q) { s.q.push_back(q.q); s.q.push_back(q.i); };
    for (auto& d : dio_) pq(d.qj);
    for (auto& q : bjt_) { pq(q.qbe); pq(q.qbc); }
    for (auto& j : jf_) { pq(j.qgs); pq(j.qgd); }
  }
  void load(const Snap& s) {   // không cấp phát: kích thước đã cố định
    std::copy(s.x.begin(), s.x.end(), x_.begin()); size_t k = 0, m = 0;
    for (auto& c : caps_) { c.vp = s.cvp[k]; c.ip = s.cip[k]; ++k; }
    auto lq = [&s, &m](Qs& q) { q.q = s.q[m]; q.i = s.q[m + 1]; m += 2; };
    for (auto& d : dio_) lq(d.qj);
    for (auto& q : bjt_) { lq(q.qbe); lq(q.qbc); }
    for (auto& j : jf_) { lq(j.qgs); lq(j.qgd); }
    for (auto& d : dio_) d.vl = v(d.ai) - v(d.k);
    for (auto& q : bjt_) { q.vbe = q.p * (v(q.b) - v(q.e)); q.vbc = q.p * (v(q.b) - v(q.c)); }
    for (auto& j : jf_) { j.vgs = v(j.g) - v(j.si); j.vgd = v(j.g) - v(j.di); }
  }

  static constexpr int kMaxIt = 60;

 private:
  struct Lin { int a, b; double g; };
  struct Cap { int a, b; double c, vp, ip; };
  struct Src { int a; double g, v, vsave; };
  struct Qs { double q = 0, i = 0; };
  struct Dio { DiodeCard c; int a, ai, k; double vl, vcrit; Qs qj; };
  struct Bjt { BjtCard m; int c, b, e, p; double vbe, vbc, vcrit; Qs qbe, qbc; };
  struct Jf { JfetCard m; int g, di, si; double vgs, vgd, vcrit; Qs qgs, qgd; };
  struct Oa { int o, p, n, k; double A, vs; };

  // ---- stamp: hàng = KCL "dòng rời nút", A·x = b
  inline void term(int row, int col, double g) {
    if (row < 0) return;
    if (col >= 0) A_[(size_t)row * N_ + col] += g; else b_[(size_t)row] -= g * v(col);
  }
  inline void vccs(int a, int b, int cp, int cn, double g) { term(a, cp, g); term(a, cn, -g); term(b, cp, -g); term(b, cn, g); }
  inline void cond(int a, int b, double g) { vccs(a, b, a, b, g); }
  inline void isrc(int a, int b, double I) { if (a >= 0) b_[(size_t)a] -= I; if (b >= 0) b_[(size_t)b] += I; }

  void initQ(Qs& q, double cj, double vj, double m, double vv) { double c; depl(vv, cj, vj, m, q.q, c); q.i = 0; }
  void acceptQ(Qs& q, double cj, double vj, double m, double vv) {
    if (cj <= 0) return;
    double qn, c; depl(vv, cj, vj, m, qn, c);
    q.i = 2.0 / h_ * (qn - q.q) - q.i; q.q = qn;
  }
  // điện tích phi tuyến hai cực: dòng a->b = p·i(vv), vv = p·(Va − Vb)
  inline void stampQ(const Qs& q, int a, int b, int p, double cj, double vj, double m, double vv) {
    if (dc_ || cj <= 0) return;
    double qn, c; depl(vv, cj, vj, m, qn, c);
    const double g = 2.0 / h_ * c, i = 2.0 / h_ * (qn - q.q) - q.i;
    cond(a, b, g); isrc(a, b, p * (i - g * vv));
  }

  void buildBase() {
    std::fill(A_.begin(), A_.end(), 0.0); std::fill(b_.begin(), b_.end(), 0.0);
    for (int i = 0; i < n_; ++i) A_[(size_t)i * N_ + i] += gleak_;
    for (auto& r : lin_) cond(r.a, r.b, r.g);
    for (auto& s : sw_) cond(s.a, s.b, s.g);
    for (auto& s : src_) cond(s.a, GND, s.g);
    if (!dc_) for (auto& c : caps_) cond(c.a, c.b, 2.0 * c.c / h_);
    A0_ = A_; b0_ = b_; rebuild_ = false;
  }

  void stampDevices() {
    // nguồn vào (Norton) + lịch sử tụ tuyến tính
    for (auto& s : src_) isrc(GND, s.a, s.g * s.v);
    if (!dc_) for (auto& c : caps_) { const double g = 2.0 * c.c / h_; isrc(c.a, c.b, -(g * c.vp + c.ip)); }
    // diode
    for (auto& d : dio_) {
      const double nvt = d.c.N * kVt; double vd = v(d.ai) - v(d.k);
      vd = pnjlim(vd, d.vl, nvt, d.vcrit, lim_); d.vl = vd;
      const double e = sexp(vd / nvt), id = d.c.IS * (e - 1.0) + kGmin * vd, gd = d.c.IS / nvt * e + kGmin;
      cond(d.ai, d.k, gd); isrc(d.ai, d.k, id - gd * vd);
      stampQ(d.qj, d.ai, d.k, 1, d.c.CJO, d.c.VJ, d.c.M, vd);
    }
    // BJT Gummel-Poon (ngspice bjtload)
    for (auto& q : bjt_) {
      const BjtCard& m = q.m; const int p = q.p;
      double vbe = p * (v(q.b) - v(q.e)), vbc = p * (v(q.b) - v(q.c));
      vbe = pnjlim(vbe, q.vbe, m.NF * kVt, q.vcrit, lim_); vbc = pnjlim(vbc, q.vbc, m.NR * kVt, vcritOf(m.NR * kVt, m.IS), lim_);
      q.vbe = vbe; q.vbc = vbc;
      const double ve = m.NF * kVt, vc = m.NR * kVt;
      const double eb = sexp(vbe / ve), ec = sexp(vbc / vc);
      const double cbe = m.IS * (eb - 1.0) + kGmin * vbe, gbe = m.IS / ve * eb + kGmin;
      const double cbc = m.IS * (ec - 1.0) + kGmin * vbc, gbc = m.IS / vc * ec + kGmin;
      double cben = 0, gben = 0, cbcn = 0, gbcn = 0;
      if (m.ISE > 0) { const double t = sexp(vbe / (m.NE * kVt)); cben = m.ISE * (t - 1.0); gben = m.ISE / (m.NE * kVt) * t; }
      if (m.ISC > 0) { const double t = sexp(vbc / (m.NC * kVt)); cbcn = m.ISC * (t - 1.0); gbcn = m.ISC / (m.NC * kVt) * t; }
      const double ivaf = m.VAF > 0 ? 1.0 / m.VAF : 0.0, ivar = m.VAR > 0 ? 1.0 / m.VAR : 0.0;
      const double oik = m.IKF > 0 ? 1.0 / m.IKF : 0.0, oikr = m.IKR > 0 ? 1.0 / m.IKR : 0.0;
      const double q1 = 1.0 / std::max(1e-3, 1.0 - ivaf * vbc - ivar * vbe);
      double qb, dqbdve, dqbdvc;
      if (oik == 0 && oikr == 0) { qb = q1; dqbdve = q1 * qb * ivar; dqbdvc = q1 * qb * ivaf; }
      else {
        const double q2 = oik * cbe + oikr * cbc, arg = std::max(0.0, 1.0 + 4.0 * q2);
        const double nk = m.NK > 0 ? m.NK : 0.5;
        const double sq = arg != 0 ? std::pow(arg, nk) : 1.0;
        qb = q1 * (1.0 + sq) / 2.0;
        const double dsq = arg != 0 ? 4.0 * nk * std::pow(arg, nk - 1.0) : 0.0;   // d sq / d q2
        dqbdve = q1 * (qb * ivar + 0.5 * dsq * oik * gbe);
        dqbdvc = q1 * (qb * ivaf + 0.5 * dsq * oikr * gbc);
      }
      const double cc = (cbe - cbc) / qb - cbc / m.BR - cbcn;
      const double cb = cbe / m.BF + cben + cbc / m.BR + cbcn;
      const double gmve = gbe / qb - (cbe - cbc) / (qb * qb) * dqbdve;            // dIc/dvbe
      const double gmvc = -gbc / qb - (cbe - cbc) / (qb * qb) * dqbdvc - gbc / m.BR - gbcn;   // dIc/dvbc
      const double gpve = gbe / m.BF + gben, gpvc = gbc / m.BR + gbcn;           // dIb/dvbe, dIb/dvbc
      // nhánh C->E mang p·Ic ; nhánh B->E mang p·Ib  (vbe = p(Vb−Ve), vbc = p(Vb−Vc), p² = 1)
      vccs(q.c, q.e, q.b, q.e, gmve); vccs(q.c, q.e, q.b, q.c, gmvc); isrc(q.c, q.e, p * (cc - gmve * vbe - gmvc * vbc));
      vccs(q.b, q.e, q.b, q.e, gpve); vccs(q.b, q.e, q.b, q.c, gpvc); isrc(q.b, q.e, p * (cb - gpve * vbe - gpvc * vbc));
      stampQ(q.qbe, q.b, q.e, p, m.CJE, m.VJE, m.MJE, vbe);
      stampQ(q.qbc, q.b, q.c, p, m.CJC, m.VJC, m.MJC, vbc);
    }
    // JFET N kênh, ngspice level 1
    for (auto& j : jf_) {
      const JfetCard& m = j.m;
      double vgs = v(j.g) - v(j.si), vgd = v(j.g) - v(j.di);
      vgs = pnjlim(vgs, j.vgs, kVt, j.vcrit, lim_); vgd = pnjlim(vgd, j.vgd, kVt, j.vcrit, lim_);
      j.vgs = vgs; j.vgd = vgd;
      const double vds = vgs - vgd;
      // diode cổng
      { const double e = sexp(vgs / kVt), i = m.IS * (e - 1.0) + kGmin * vgs, g = m.IS / kVt * e + kGmin; cond(j.g, j.si, g); isrc(j.g, j.si, i - g * vgs); }
      { const double e = sexp(vgd / kVt), i = m.IS * (e - 1.0) + kGmin * vgd, g = m.IS / kVt * e + kGmin; cond(j.g, j.di, g); isrc(j.g, j.di, i - g * vgd); }
      // kênh: id (di->si), đạo hàm theo vgs, vds
      auto f = [&m](double vg, double vd, double& gmg, double& gdd) {   // vd >= 0
        const double vt = vg - m.VTO;
        if (vt <= 0) { gmg = gdd = 0; return 0.0; }
        const double l = 1.0 + m.LAMBDA * vd;
        if (vd < vt) { gmg = 2.0 * m.BETA * vd * l; gdd = m.BETA * (2.0 * vt - 2.0 * vd) * l + m.BETA * vd * (2.0 * vt - vd) * m.LAMBDA; return m.BETA * vd * (2.0 * vt - vd) * l; }
        gmg = 2.0 * m.BETA * vt * l; gdd = m.BETA * vt * vt * m.LAMBDA; return m.BETA * vt * vt * l;
      };
      double id, gm, gds;
      if (vds >= 0) { double a, b; id = f(vgs, vds, a, b); gm = a; gds = b; }
      else { double a, b; const double fr = f(vgd, -vds, a, b); id = -fr; gm = -a; gds = a + b; }   // đảo D/S: id = −f(vgd, −vds)
      vccs(j.di, j.si, j.g, j.si, gm); vccs(j.di, j.si, j.di, j.si, gds); isrc(j.di, j.si, id - gm * vgs - gds * vds);
      stampQ(j.qgs, j.g, j.si, 1, m.CGS, m.PB, 0.5, vgs);
      stampQ(j.qgd, j.g, j.di, 1, m.CGD, m.PB, 0.5, vgd);
    }
    // op-amp: biến nhánh k = dòng ra; hàng k: Vo − f(vp, vn) = 0
    for (auto& o : oa_) {
      const double vd = v(o.p) - v(o.n), t = std::tanh(o.A * vd / o.vs), f0 = o.vs * t, gp = o.A * (1.0 - t * t);
      if (o.o >= 0) A_[(size_t)o.o * N_ + o.k] -= 1.0;   // dòng nhánh đi vào nút ra
      const size_t r = (size_t)o.k * N_;
      // Vo
      if (o.o >= 0) A_[r + o.o] += 1.0; else b_[(size_t)o.k] -= v(o.o);
      // −gp·Vp + gp·Vn
      if (o.p >= 0) A_[r + o.p] -= gp; else b_[(size_t)o.k] += gp * v(o.p);
      if (o.n >= 0) A_[r + o.n] += gp; else b_[(size_t)o.k] -= gp * v(o.n);
      b_[(size_t)o.k] += f0 - gp * vd;
    }
  }

  bool solve() {   // LU chọn trụ từng phần, ghi nghiệm vào xn_
    const int n = N_; double* a = A_.data(); double* b = b_.data();
    for (int k = 0; k < n; ++k) {
      int pr = k; double mx = std::fabs(a[(size_t)k * n + k]);
      for (int i = k + 1; i < n; ++i) { const double t = std::fabs(a[(size_t)i * n + k]); if (t > mx) { mx = t; pr = i; } }
      if (mx < 1e-300) return false;
      if (pr != k) { for (int j = k; j < n; ++j) std::swap(a[(size_t)k * n + j], a[(size_t)pr * n + j]); std::swap(b[k], b[pr]); }
      const double inv = 1.0 / a[(size_t)k * n + k];
      for (int i = k + 1; i < n; ++i) {
        double* ri = a + (size_t)i * n; const double f = ri[k] * inv; if (f == 0.0) continue;
        const double* rk = a + (size_t)k * n;
        for (int j = k + 1; j < n; ++j) ri[j] -= f * rk[j];
        b[i] -= f * b[k];
      }
    }
    for (int i = n - 1; i >= 0; --i) { double s = b[i]; const double* ri = a + (size_t)i * n; for (int j = i + 1; j < n; ++j) s -= ri[j] * xn_[(size_t)j]; xn_[(size_t)i] = s / ri[i]; }
    return true;
  }

  bool newton(int maxIt) {
    if (rebuild_) buildBase();
    for (it_ = 1; it_ <= maxIt; ++it_) {
      std::memcpy(A_.data(), A0_.data(), sizeof(double) * A_.size()); std::memcpy(b_.data(), b0_.data(), sizeof(double) * b_.size());
      lim_ = false; stampDevices();
      if (!solve()) return false;
      bool conv = true;
      for (int i = 0; i < N_; ++i) {
        const double vni = xn_[(size_t)i];
        if (!std::isfinite(vni)) return false;
        const double d = std::fabs(vni - x_[(size_t)i]);
        if (!(d <= 1e-9 + 1e-6 * std::fabs(vni))) conv = false;
      }
      std::swap(x_, xn_);
      if (conv && !lim_) return true;
    }
    return false;
  }

  int n_ = 0, N_ = 0, it_ = 0, fails_ = 0; double h_ = 1e-6, gleak_ = 0; bool dc_ = false, rebuild_ = true, lim_ = false;
  std::vector<double> fv_, A_, A0_, b_, b0_, x_, xn_; std::vector<int> piv_;
  std::vector<Lin> lin_; std::vector<Cap> caps_; std::vector<Lin> sw_; std::vector<Src> src_;
  std::vector<Dio> dio_; std::vector<Bjt> bjt_; std::vector<Jf> jf_; std::vector<Oa> oa_;
};

}  // namespace mna
