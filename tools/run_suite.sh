#!/usr/bin/env bash
# Runs every .mc file in tests/suite/<category>/ through semantic_demo and checks the STAGE
# of the first error against the folder name (no Python needed).
#
#   valid/            expects  "Semantic analysis OK"
#   syntax_errors/    expects  a syntax error
#   lexical_errors/   expects  a lexical error (or a syntax error, e.g. test 13)
#   semantic_errors/  expects  a semantic error
#
# Usage (Git Bash, from the repository root):
#   bash tools/run_suite.sh                         # uses ./semantic_demo.exe and tests/suite
#   bash tools/run_suite.sh ./semantic_demo.exe tests/suite
#   SHOW=1 bash tools/run_suite.sh                  # also print the full output of failing tests
EXE=${1:-./semantic_demo.exe}
DIR=${2:-tests/suite}

if [ ! -x "$EXE" ] && [ ! -f "$EXE" ]; then
  echo "Cannot find $EXE. Build it first (see README)."; exit 2
fi

pass=0; fail=0
printf "%-62s %-10s %-9s %s\n" "FILE" "EXPECTED" "GOT" "FIRST ERROR"
echo "--------------------------------------------------------------------------------------------------------------"
for f in "$DIR"/*/*.mc; do
  [ -f "$f" ] || continue
  category=$(basename "$(dirname "$f")")
  case "$category" in
    valid)           expect="OK" ;;
    syntax_errors)   expect="SYNTAX" ;;
    lexical_errors)  expect="LEXICAL|SYNTAX" ;;
    semantic_errors) expect="SEMANTIC" ;;
    *)               expect="?" ;;
  esac

  out=$("$EXE" "$f" 2>&1 | tr -d '\r')
  first=""
  if echo "$out" | grep -q "Semantic analysis OK"; then
    got="OK"
  else
    first=$(echo "$out" | grep -i -m1 -E "(lexical|syntax|semantic) error")
    case "$first" in
      *[Ll]exical*)  got="LEXICAL" ;;
      *[Ss]yntax*)   got="SYNTAX" ;;
      *[Ss]emantic*) got="SEMANTIC" ;;
      *)             got="UNKNOWN" ;;
    esac
  fi

  if echo "$got" | grep -qE "^($expect)$"; then
    res="PASS"; pass=$((pass+1))
  else
    res="FAIL"; fail=$((fail+1))
  fi
  printf "%-62s %-10s %-9s %s\n" "$(basename "$f")" "$expect" "$got ($res)" "$first"
  if [ "$res" = "FAIL" ] && [ -n "$SHOW" ]; then
    echo "$out" | sed 's/^/      | /'
  fi
done
echo "--------------------------------------------------------------------------------------------------------------"
echo "PASS: $pass   FAIL: $fail"
[ "$fail" -eq 0 ]
