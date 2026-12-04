# Day 9 integration checks

Grammar baseline: Shima v10, commit `794186c`.
The scanner accepted 9 of the 11 inputs and rejected 2.

| File | Expected parser result | Expected semantic result |
|---|---|---|
| array_valid.mc | Accept array declarations, initialization and indexed access | Accept |
| array_missing_bracket.mc | Report missing closing bracket on line 2 | Skip after syntax error |
| array_bad_index.mc | Accept indexed access | Reject boolean index on line 3 |
| function_valid.mc | Accept recursion, two-argument call and both return forms | Accept |
| function_bad_return.mc | Accept return with expression | Reject bool returned from an int function on line 2 |
| loops_v10.mc | Accept prefix steps, indexed step and empty header. Attach else to the inner if | Accept |
| for_bad_step.mc | Reject 42 on line 2 | Skip after syntax error |
| demo_valid.mc | Accept | Accept |
| demo_type_error.mc | Accept | Reject assignment of an int expression to a bool variable at 2:16 |
| bad_character.mc | Skip after lexical error at 1:9 | Skip |
| unclosed_comment.mc | Skip after lexical error at 1:12 | Skip |

Parsing-table review with Shima is pending.

Scanner + parser v10 smoke test: `demo_valid.mc` produced the expected AST.


## Scanner + parser v10 results on Windows

- AST built successfully: `demo_valid.mc`, `array_valid.mc`,
  `function_valid.mc`, `loops_v10.mc`, `demo_type_error.mc`,
  `array_bad_index.mc`, `function_bad_return.mc`.
- Scanner rejected `bad_character.mc` at 1:9 and `unclosed_comment.mc`
  at 1:12.
- Parser rejected `array_missing_bracket.mc` at 2:12 and
  `for_bad_step.mc` at 2:13. Error recovery emitted a second diagnostic
  for `for_bad_step.mc` at 3:1.
- The AST for `loops_v10.mc` attaches `else` to the inner `if`.
- This Windows run covered the scanner and parser.

## Scanner, parser and semantic analysis

Tested Sara's commit `fe1f199` with C++17 on Linux.
All 11 integration inputs produced the expected results.
Four valid programs passed. The scanner rejected two inputs,
the parser rejected two, and the semantic analyzer rejected three.