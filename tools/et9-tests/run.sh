#!/usr/bin/env bash
set -euo pipefail
repo=$(cd "$(dirname "$0")/../.." && pwd)
tests="$repo/tools/et9-tests"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
flags=(-Wall -Wextra -Werror -fsanitize=address,undefined)
if [[ ${1:-} != --fit-only ]]; then
  cp "$repo/release/src/router/rc/et8pro_rf.c" "$repo/release/src/router/rc/et8pro_envram.c" "$work/"
  cc "${flags[@]}" -Dsystem=fake_system -Dsync=fake_sync -I "$tests" "$work/et8pro_rf.c" "$tests/rf-test.c" -o "$work/rf"
  "$work/rf"
  for usb in yes no; do
    extra=()
    [[ $usb != yes ]] || extra=(-DRTCONFIG_USB)
    cc "${flags[@]}" "${extra[@]}" -Dsystem=fake_system -Dsleep=fake_sleep -I "$tests" "$work/et8pro_envram.c" "$tests/envram-test.c" -o "$work/envram"
    "$work/envram"
  done
  cc "${flags[@]}" -I "$tests" "$repo/release/src/router/shared/et8pro_cled.c" "$tests/cled-test.c" -o "$work/cled"
  "$work/cled"
  cc "${flags[@]}" -Dpopen=fake_popen -Dpclose=fake_pclose -I "$tests" "$repo/release/src/router/rc/et8pro_diagnostics.c" "$tests/diagnostics-test.c" -o "$work/diagnostics"
  "$work/diagnostics"
fi
if [[ ${1:-} == --fit-only ]]; then
  image=$2
  cc "${flags[@]}" -I "$repo/release/src/router/shared" "$repo/release/src/router/shared/et8pro_fit.c" "$tests/fit-test.c" -o "$work/fit"
  "$work/fit" "$image"
  cc -Wall -Wextra -Werror -fPIC -shared "$repo/release/src/router/shared/et8pro_fit.c" -o "$work/validator.so"
  python3 "$tests/fit_cases.py" "$image" "$work/validator.so"
fi
