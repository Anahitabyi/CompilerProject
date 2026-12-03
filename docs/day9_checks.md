# Day 9 integration checks

Grammar baseline: Shima v10, commit `794186c`.
Scanner result: all seven input files reached EOF.

| File | Expected parser result | Expected semantic result |
|---|---|---|
| array_valid.mc | Accept array declarations, initialization and indexed access | Accept |
| array_missing_bracket.mc | Report missing closing bracket on line 2 | Skip after syntax error |
| array_bad_index.mc | Accept indexed access | Reject boolean index on line 3 |
| function_valid.mc | Accept recursion, two-argument call and both return forms | Accept |
| function_bad_return.mc | Accept return with expression | Reject bool returned from an int function on line 2 |
| loops_v10.mc | Accept prefix steps, indexed step and empty header. Attach else to the inner if | Accept |
| for_bad_step.mc | Reject 42 on line 2 | Skip after syntax error |

Parser and semantic results are pending integration.
Parsing-table review with Shima is pending.
