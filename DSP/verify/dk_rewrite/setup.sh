#!/bin/bash
# Dựng môi trường kiểm trong thư mục làm việc sạch (mặc định /tmp/dkaudit), KHÔNG ghi vào repo.
# Dùng: bash DSP/verify/dk_rewrite/setup.sh [WORKDIR]  rồi  cd WORKDIR/r && ./verify_all.sh
set -e
REPO="$(cd "$(dirname "$0")/../../.." && pwd)"; W="${1:-/tmp/dkaudit}"
mkdir -p "$W/r"; cp "$REPO"/DSP/verify/dk_rewrite/* "$W/r/"
for f in "$W"/r/*.py "$W"/r/*.cpp "$W"/r/*.sh; do
  sed -i -e "s#/tmp/v3/tree#$REPO#g" -e "s#/tmp/v2/tree#$REPO#g" -e "s#/tmp/a/br#$REPO#g" \
         -e "s#/tmp/v3/r#$W/r#g" -e "s#/tmp/v2/r/drv.cpp#$W/r/drv_oracle_driver.cpp#g" -e "s#/tmp/v2/r#$W/r#g" "$f"
done
cd "$W/r"
# Oracle driver = cùng harness, biên dịch với DSP/src (full MNA)
g++ -O3 -std=c++17 -DFA="\"$REPO/DSP/src/fa38.h\"" -DTLH="\"$REPO/DSP/src/toneloc.h\"" drv_oracle_driver.cpp -o drvO
sed -i 's#^echo "== TL null music#g++ -O3 -std=c++17 prof2o.cpp -o prof2o \&\& ./prof2o 0.5 0 12 1e-4 1 >/dev/null\necho "== TL null music#' verify_all.sh
echo "OK: $W/r  (repo=$REPO). Chạy: cd $W/r && ./verify_all.sh"
