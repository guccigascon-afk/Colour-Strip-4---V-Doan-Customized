#!/bin/bash
# Chạy lại toàn bộ số đo trích dẫn trong HANDOFF từ file nguồn hiện tại. Không tin số cũ.
set -u; cd "$(dirname "$0")"; P=/tmp/v3/tree/DSP/p4b
F="-DFA=\"$P/fa38.h\" -DTLH=\"$P/toneloc.h\""
echo "== build"; g++ -O3 -std=c++17 -DFA="\"$P/fa38.h\"" -DTLH="\"$P/toneloc.h\"" /tmp/v2/r/drv.cpp -o drvN || exit 1
g++ -O3 -std=c++17 -DTL_DROPJ prof3.cpp -o prof3 && g++ -O2 -std=c++17 nn.cpp -o nnF && g++ -O3 -std=c++17 -DTL_DROPJ sp2.cpp -o sp2 && g++ -O2 -std=c++17 hot.cpp -o hot || exit 1
echo "== TL null music 0.5V (kỳ vọng ~ -45 dB)"; ./prof3 0.5 0 12 1e-4 1 | tail -1; python3 cmp.py 2>&1 | head -2
echo "== TL hot no-NaN"; ./nnF 4 1000; ./nnF 2 10000
echo "== FA static (O vs N)"; timeout 600 python3 mfa.py 2>&1 | grep -E "\+8|\+16|\+20|-20" | grep -E " 100 | 1000 | 10000 "
echo "== FA music null"; timeout 600 python3 nfa.py
echo "== FA burst + FR"; timeout 900 python3 dfa.py
echo "== chain CPU (mono, us/sample @48k 4x)"; for l in -18 -6 0; do ./sp2 2 $l 0.3 2>/dev/null | head -1; done; timeout 60 ./sp2 1 0 0.3; timeout 60 ./sp2 1 -12 0.3
echo '== TL FR steady-state sine (thay cho impulse FR của d.py: impulse không hợp lệ cho compressor)'; timeout 600 python3 fr_sine.py
