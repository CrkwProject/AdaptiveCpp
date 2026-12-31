#!/bin/bash
# Usage: run.sh <visibility mask> <output directory> <test>...
mask=$1; out=$2; shift 2
mkdir -p "$out"
export ACPP_VISIBILITY_MASK="$mask"
result=0
/opt/acpp/install/bin/acpp-info -l > "$out/acpp-info.txt" 2>&1
cat "$out/acpp-info.txt"
if [[ "$mask" == *cuda* ]] && ! grep -qiE 'nvidia|tesla' "$out/acpp-info.txt"; then
  echo "SUMMARY no NVIDIA device found"; exit 3
fi
cd /opt/acpp/tests
for t in "$@"; do
  start=$(date +%s)
  timeout -k 10 900 "./$t" > "$out/$t.txt" 2>&1
  code=$?
  echo "SUMMARY $t exit=$code seconds=$(($(date +%s) - start))"
  grep -aE 'Running [0-9]+ test|No errors detected|failures? (is|are) detected|error: in |All instances|fatal error' "$out/$t.txt" | head -40
  if [ $code -ne 0 ]; then result=1; tail -n 25 "$out/$t.txt" | cut -c1-400; fi
done
exit $result
