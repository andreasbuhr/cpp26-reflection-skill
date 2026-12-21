# Results

One row per task and label (a label is one state of the skill; `baseline` = no skill).
Averages over the runs with that label. `fail-c` = compiler invocations by the agent that failed.

## claude-fable-5-2

| task | label | runs | pass | cost $ | out tok | total tok | turns | compiles | fail-c | time s |
|---|---|---|---|---|---|---|---|---|---|---|
| 01-reflect-operator | baseline | 1 | 1/1 | 0.45 | 4883 | 76541 | 4.0 | 3.0 | 1.0 | 46 |
| 01-reflect-operator | skill-v0 | 1 | 1/1 | 0.48 | 5494 | 78141 | 6.0 | 3.0 | 1.0 | 51 |
| 02-splicers | baseline | 1 | 1/1 | 0.48 | 5467 | 83569 | 4.0 | 6.0 | 4.0 | 50 |
| 02-splicers | skill-v0 | 1 | 1/1 | 0.38 | 4025 | 54019 | 4.0 | 1.0 | 0.0 | 36 |
| 15-json-schema | baseline | 1 | 1/1 | 0.49 | 6286 | 41672 | 2.0 | 1.0 | 0.0 | 59 |
