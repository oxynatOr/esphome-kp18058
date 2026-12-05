#!/bin/sh
# Runs inside the esphome container. /src is the read-only checkout, work happens on a copy in /work.
# tests/esphome/ok_*.yaml must validate, fail_*.yaml must fail with the text of their "# expect:" line.
set -u
rm -rf /work && mkdir -p /work && cp -r /src/components /src/tests/esphome/*.yaml /work/
cd /work
export ESPHOME_DATA_DIR=/cache/data
status=0
for f in ok_*.yaml; do
  if esphome config "$f" >/tmp/out.log 2>&1; then echo "PASS config $f"; else echo "FAIL config $f (should validate)"; tail -15 /tmp/out.log; status=1; fi
done
for f in fail_*.yaml; do
  want=$(sed -n '1s/^# expect: //p' "$f")
  if esphome config "$f" >/tmp/out.log 2>&1; then echo "FAIL config $f (should be rejected)"; status=1
  elif grep -q -F -- "$want" /tmp/out.log; then echo "PASS config $f ($want)"
  else echo "FAIL config $f: rejected, but without '$want'"; tail -15 /tmp/out.log; status=1; fi
done
if [ "${SKIP_COMPILE:-0}" != "1" ]; then
  for f in ok_ct_table ok_hub_only; do
    if esphome compile "$f.yaml" 2>&1 | tr '\r' '\n' | grep -E 'rror|Successfully compiled' | grep -v Building | tail -5 | tee /tmp/c.log | grep -q 'Successfully compiled'; then
      echo "PASS compile $f"
    else echo "FAIL compile $f"; cat /tmp/c.log; status=1; fi
  done
fi
exit $status
