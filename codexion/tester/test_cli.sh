#!/bin/sh

set -u

mode=${1:-normal}
tmp_dir=$(mktemp -d)
trap 'rm -rf "$tmp_dir"' EXIT HUP INT TERM

fail()
{
	printf 'FAIL: %s\n' "$1" >&2
	if [ -f "$tmp_dir/stdout" ]; then
		cat "$tmp_dir/stdout" >&2
	fi
	if [ -f "$tmp_dir/stderr" ]; then
		cat "$tmp_dir/stderr" >&2
	fi
	if [ -f "$tmp_dir/valgrind.log" ]; then
		cat "$tmp_dir/valgrind.log" >&2
	fi
	exit 1
}

run_case()
{
	name=$1
	expected_status=$2
	shift 2
	if [ "$mode" = valgrind ]; then
		if ! command -v valgrind >/dev/null 2>&1; then
			fail "valgrind is required for this test"
		fi
		if timeout 15s valgrind --quiet --leak-check=full \
			--show-leak-kinds=all --errors-for-leak-kinds=all \
			--error-exitcode=99 --log-file="$tmp_dir/valgrind.log" \
			./codexion "$@" >"$tmp_dir/stdout" 2>"$tmp_dir/stderr"
		then
			status=0
		else
			status=$?
		fi
	else
		if timeout 15s ./codexion "$@" \
			>"$tmp_dir/stdout" 2>"$tmp_dir/stderr"
		then
			status=0
		else
			status=$?
		fi
	fi
	if [ "$status" -ne "$expected_status" ]; then
		fail "$name returned $status, expected $expected_status"
	fi
	printf 'PASS: %s\n' "$name"
}

assert_count()
{
	file=$1
	pattern=$2
	expected=$3
	actual=$(grep -F -c "$pattern" "$file" || true)
	if [ "$actual" -ne "$expected" ]; then
		fail "expected $expected occurrences of '$pattern', got $actual"
	fi
}

run_case "FIFO completion" 0 2 5000 1 1 1 1 1 fifo
assert_count "$tmp_dir/stdout" "is compiling" 2
assert_count "$tmp_dir/stdout" "burned out" 0

run_case "EDF work cycles" 0 2 10000 1 1 1 2 1 edf
assert_count "$tmp_dir/stdout" "is compiling" 4
assert_count "$tmp_dir/stdout" "is debugging" 2
assert_count "$tmp_dir/stdout" "is refactoring" 2

run_case "single-coder burnout" 0 1 10 7 4 4 1 1 fifo
assert_count "$tmp_dir/stdout" "burned out" 1
assert_count "$tmp_dir/stdout" "is compiling" 0

run_case "invalid scheduler rejection" 255 1 100 1 1 1 1 1 invalid
if ! grep -Fq "Scheduler must be fifo or edf" "$tmp_dir/stderr"; then
	fail "invalid scheduler error was not reported"
fi
