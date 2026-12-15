// mna_test.cpp — kiểm đơn vị bộ giải: chia áp, follower NPN, PNP.
#include <cstdio>
#include "../src/mna.h"
#include "../src/fa38.h"
int main() {
  using namespace mna;
  { Circuit c; int vp = c.fixedNode(16); int b = c.node(); c.R(vp, b, 680e3); c.R(b, GND, 1e6); c.leak(1e12); c.finalize(1e-6); bool ok = c.dcop(); std::printf("div %d %.4f (9.5238)\n", ok, c.v(b)); }
  { Circuit c; int vp = c.fixedNode(16); int b = c.node(), e = c.node(); c.R(vp, b, 680e3); c.R(b, GND, 1e6); c.Q(vp, b, e, fa38::cardBC550C(), 1); c.R(e, GND, 2.2e3);
    c.leak(1e12); c.finalize(1e-6); bool ok = c.dcop(); std::printf("npn follower %d b %.4f e %.4f\n", ok, c.v(b), c.v(e)); }
  { Circuit c; int vp = c.fixedNode(16); int b = c.node(), e = c.node(); c.R(vp, b, 1e6); c.R(b, GND, 680e3); c.Q(GND, b, e, fa38::cardBC557C(), -1); c.R(vp, e, 2.2e3);
    c.leak(1e12); c.finalize(1e-6); bool ok = c.dcop(); std::printf("pnp follower %d b %.4f e %.4f (exp e ~ b+0.6)\n", ok, c.v(b), c.v(e)); }
  return 0;
}
