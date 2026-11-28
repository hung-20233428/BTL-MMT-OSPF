#!/bin/sh
set -eu
tmpdir=$(mktemp -d)
trap 'rm -rf "$tmpdir"' EXIT
./ospf_sim configs/topology_base.txt >"$tmpdir/out"
grep -Fx 'Round 0 | routers=5 | links=7' "$tmpdir/out" >/dev/null
grep -Fx 'R3 | seq=1 | links: R1(5) R2(1) R4(2) R5(5) | LSDB=1/5' "$tmpdir/out" >/dev/null
./ospf_sim configs/chain3.txt >"$tmpdir/out"
grep -Fx 'R3 | seq=1 | links: R2(1) | LSDB=1/3' "$tmpdir/out" >/dev/null
printf '1 0\n' >"$tmpdir/single"
./ospf_sim "$tmpdir/single" | grep -Fx 'R1 | seq=1 | links: none | LSDB=1/1' >/dev/null
expect_failure() {
    if ./ospf_sim "$1" >"$tmpdir/out" 2>"$tmpdir/err"; then
        echo "Expected input to be rejected: $1" >&2
        exit 1
    fi
    test -s "$tmpdir/err"
    test ! -s "$tmpdir/out"
}
expect_failure "$tmpdir/missing"
for content in '3 2|1 2 2|2 1 3' '3 1|1 2 0' '3 2|1 2 1' '3 1|2 2 3' '3 1|1 4 1' '3 1|1 2 4294967296'; do
    printf '%s\n' "$content" | tr '|' '\n' >"$tmpdir/bad"
    expect_failure "$tmpdir/bad"
done
echo 'PASS: topology input, round 0 output and invalid configurations'
