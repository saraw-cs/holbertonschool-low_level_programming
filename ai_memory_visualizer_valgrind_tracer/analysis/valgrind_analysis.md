# Valgrind Analysis

Environment: Linux (GitHub Codespaces), Valgrind 3.22.0. Compiled with `gcc -g -O0 -Wall -Wextra -pedantic -std=gnu89`. Command used:

```
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./program
```

Valgrind did not run on my Mac, so I ran it on Linux. Addresses change between runs.

---

## 1. heap_example.c

Valgrind reported 1 error: 6 bytes in 1 block **definitely lost**. There were no invalid reads or writes and no uninitialised values.

| Question | Answer |
|---|---|
| Error type | Memory leak, `definitely lost` |
| Precise term | Leak due to lost ownership |
| Memory object | The string "Alice" (5 characters + `'\0'` = 6 bytes) |
| Allocated at | `malloc` in `person_new`, line 21, called from `main`, line 51 |
| Lifetime violation | The block was never freed and no pointer to it exists at exit |

**Why it happens:**

1. At line 51, `alice` owns two heap blocks: the `Person` struct (line 14) and the name string (line 21).
2. The only pointer to the name string is the field `p->name`, which lives inside the struct.
3. Line 69 calls `person_free_partial(alice)`, which runs `free(p)` at line 41. This frees the struct but not `p->name`.
4. After the struct is freed, no pointer to the string remains, so nobody can free it.

**Why `definitely lost`:** at exit no pointer to the block exists (no local, no global, no pointer inside a live block), so it is not `still reachable`. It is not `indirectly lost` either, because the struct that pointed to it was freed (the report shows 0 bytes indirectly lost).

**What did not leak:** Bob's blocks. Lines 66 and 67 free `bob->name` first and then `bob`, which is the correct order. If the order were reversed, reading `bob->name` after `free(bob)` would be a use-after-free.

**HEAP SUMMARY:** my code makes 4 `malloc` calls and 3 `free` calls (lines 41, 66, 67). The report shows 5 allocs and 4 frees. The extra alloc and free are probably an internal `stdout` buffer from `printf` (this is my inference, the report does not name it). allocs − frees = 1, which matches `in use at exit: 6 bytes in 1 blocks`.

---

## 2. aliasing_example.c

Valgrind reported 3 errors from 3 contexts and no leaks. All three errors involve the same block: 20 bytes (5 ints), allocated at `make_numbers` line 12 (called from `main` line 30) and freed at `main` line 38 (`free(a)`).

| # | Report | Line | Code | Precise term | Offset in block |
|---|---|---|---|---|---|
| 1 | Invalid read of size 4 | 42 | `b[2]` | use-after-free (read through a dangling alias) | 8 bytes |
| 2 | Invalid write of size 4 | 44 | `b[3] = 1234` | use-after-free (write through a dangling alias) | 12 bytes |
| 3 | Invalid read of size 4 | 45 | `b[3]` | use-after-free (read through a dangling alias) | 12 bytes |

**Why they happen:**

1. Line 34: `b = a;` makes `a` and `b` aliases of the same block.
2. Line 38: `free(a)` ends the lifetime of the block. `a` and `b` still hold the same address, but both are dangling.
3. Lines 42, 44 and 45 access the block through `b` after its lifetime ended.

**Three errors for one block:** there is one block but three invalid accesses at three different lines, and Valgrind counts each location as a separate context.

**No leak:** the block was freed exactly once, so Valgrind says `All heap blocks were freed -- no leaks are possible`. This does not mean the program has no errors.

**Not reported:** line 40 only prints the value of `b` and never accesses the block, so there is no error there. There is also no double free, because there is no `free(b)`.

**Link to Task 0:** the report matches my memory map (allocation at line 12, aliasing at line 34, free at line 38). Valgrind confirms lines 44 and 45, which I had only classified from code analysis before.

---

## 3. AI explanation: problems found

I gave ChatGPT both programs and both reports and asked for a line-by-line explanation. Most of it was correct (the leak size and origin, the offsets 8 and 12, and that "no leaks possible" does not mean error-free). I found these problems:

| What the AI said | What is correct | Evidence |
|---|---|---|
| Described the Alice leak as forgetting `free(p->name)` and called it a memory leak | The precise cause is lost ownership: the struct, which held the only pointer to the name, was freed first | Line 41 frees `p` only |
| In its comparison table it listed "Definitely Lost: 0 bytes" for `aliasing_example` | That report has no LEAK SUMMARY at all, since there was no leak | The report only says `All heap blocks were freed` |

**Why it is wrong:** the AI gave a general description ("forgot to free") instead of the precise cause the report supports, and it filled a table with a value the report does not contain.

---

## 4. AI usage

- ChatGPT: asked to explain both Valgrind reports line by line. I treated its answer as a hypothesis and compared it with the code and the reports.
- Claude: used for explanations and to review my notes. The program runs and the final analysis are mine.