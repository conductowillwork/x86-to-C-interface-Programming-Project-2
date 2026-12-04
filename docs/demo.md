# Demonstration outline

T13 · Thaeron Conducto and Qinpei Lu · Pending the integrated Windows build and verified runs.

Aim for 5–10 minutes. Record the actual source, compilation and execution of both kernels
on the Windows machine that produced the README results. Link the recording in the README
and confirm that the instructor can open it.

| Time | Presenter | Content |
|---|---|---|
| 0:00–0:45 | Either | The task, the formula and the official four-point example |
| 0:45–1:30 | Either | `distance.h`: one interface, borrowed inputs and the caller-owned output |
| 1:30–2:30 | Thaeron | `distance_c.c`: `dx`, `dy`, squares, `sqrtf` and the scalar loop |
| 2:30–4:30 | Thaeron | `distance_asm.asm`: arguments in `rcx`, `rdx`, `r8`, `r9`, `[rsp + 28h]` and `[rsp + 30h]`, then `movss`, `subss`, `mulss`, `addss`, `sqrtss` and the loop |
| 4:30–5:30 | Qinpei | `main.c`, seeded inputs, warm-ups, 30 timed runs and the full-vector comparison |
| 5:30–6:30 | Qinpei | Rebuild **Release \| x64** in Visual Studio with the build output visible |
| 6:30–8:00 | Qinpei | Run the program and show the sample checks, the first ten distances, the full-vector checks and the timings for each size |
| 8:00–9:00 | Both | The summary, any reduction of the largest size, the measured comparison and the analysis |

Before recording, close other heavy programs, use the same build as the README results
and keep the full program output on screen long enough to read.
