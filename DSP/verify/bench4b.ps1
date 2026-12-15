# bench4b.ps1 — CPU (wall time 1 luồng, máy rảnh, cùng máy) µs/mẫu host @48k, mono, excerpt out4b\in.f64 (6 s), lấy min của N lần. 4b.
# usage: .\bench4b.ps1 <exe> [N] [args...]   (mặc định cấu hình B_chain_n10)
param([string]$exe, [int]$n = 3, [Parameter(ValueFromRemainingArguments = $true)][string[]]$extra)
$here = Split-Path -Parent $MyInvocation.MyCommand.Path
$cfg = @('--eng', '111', '--knob', '10,10,10') + $extra
$best = 1e9
for ($i = 0; $i -lt $n; $i++) {
  $o = cmd /c "`"$exe`" 48000 `"$here\out4b\in.f64`" `"$here\out4b\bench.f64`" $($cfg -join ' ') 2>&1"
  if ($o -match '([\d\.]+) us/sample host') { $v = [double]$Matches[1]; if ($v -lt $best) { $best = $v } }
}
"{0} {1} : {2} us/sample host (min of {3})" -f (Split-Path -Leaf $exe), ($extra -join ' '), $best, $n
