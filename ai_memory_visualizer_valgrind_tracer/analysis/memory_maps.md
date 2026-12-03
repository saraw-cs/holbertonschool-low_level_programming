# Memory Maps

> These addresses are from one run. They may change between runs because of ASLR.

---

## 1. stack_example.c

There is no `malloc` in this file. All local variables are stored in stack frames.

### Lifetimes

| Variable | Where | Created | Ends |
|---|---|---|---|
| `depth`, `max_depth`, `marker` in `walk_stack` | Stack | When the function is called | When it returns |
| `label`, `depth`, `local_int`, `local_buf`, `p_local` in `dump_frame` | Stack | When the function is called | When it returns |

Each recursive call has its own stack frame and its own `marker`.

### Call sequence

Each level calls `dump_frame("enter")`, then calls itself again if `depth < max_depth`.

After the recursive call returns, it calls `dump_frame("exit")`.

This means `dump_frame` runs 8 times in total.

```text
main
 └─ walk_stack(0)  marker=0
     └─ walk_stack(1)  marker=10
         └─ walk_stack(2)  marker=20
             └─ walk_stack(3)  marker=30
                 (3 < 3 is false, so recursion stops)
```

The calls return in LIFO order: depth 3, 2, 1, then 0.

### Real addresses (my run)

| depth | &marker | &local_int |
|---|---|---|
| 0 | 0x7ff7bc4d3704 | 0x7ff7bc4d36c0 |
| 1 | 0x7ff7bc4d36e4 | 0x7ff7bc4d36a0 |
| 2 | 0x7ff7bc4d36c4 | 0x7ff7bc4d3680 |
| 3 | 0x7ff7bc4d36a4 | 0x7ff7bc4d3660 |

### Observations

- Each deeper level has a `marker` address 32 bytes lower. This shows that the stack grows toward lower addresses on my machine.
- `&marker` stays the same during enter and exit at the same depth because the frame is still active.
- `&local_int` is the same for both calls at the same depth, but changes at different depths.
- `local_buf` is 16 bytes above `local_int` in my run.
- `p_local` points to `local_int`. Both belong to the same function call and end together, so it is safe.
- When `dump_frame` returns, its local variables stop existing.
- `marker` stays alive because it belongs to `walk_stack`.

---

## 2. aliasing_example.c

### Lifetimes

| Object | Where | Created | Ends |
|---|---|---|---|
| `n`, `a`, `b` | Stack (`main`) | Line 22 | Line 47 (`return 0`) |
| `i`, `arr`, parameter `n` | Stack (`make_numbers`) | Line 4 | Line 19 (`return arr`) |
| 20 bytes (5 integers: 0, 11, 22, 33, 44) | Heap | Line 12 (`malloc`) | Line 38 (`free(a)`) |

### Pointer tracking

| Line | Event |
|---|---|
| 12 | `arr` points to a new 20-byte heap block. |
| 19 | `make_numbers` returns the address. The local pointer `arr` stops existing, but the heap block stays allocated. Ownership moves from `make_numbers` to `main`. |
| 30 | `a` receives the address of the block. `a` is the only owner, so `main` must free it. |
| 34 | `b = a` copies the address, so both pointers refer to the same block (aliasing). |
| 38 | `free(a)` releases the block. `a` and `b` still hold the same address, but both are now dangling pointers and must not be used again. |
| 40 | The program prints `b`. No memory inside the block is read here, and neither ASan nor Valgrind reported an error on this line. |
| 42 | `b[2]`: invalid read of 4 bytes, use-after-free (confirmed by ASan and Valgrind). |
| 44 | `b[3] = 1234`: invalid write of 4 bytes, use-after-free (confirmed by Valgrind). |
| 45 | `b[3]`: invalid read of 4 bytes, use-after-free (confirmed by Valgrind). |

### Notes

- There is no memory leak because the block is freed once.
- Calling `free(b)` would cause a double free because `b` refers to the same allocation.
- Before `free`, `b[2]` printed 22. After `free`, it printed 2043 in my run. This value is not reliable because reading freed memory is undefined behavior.
- The program did not crash in the normal run, but the memory access is still invalid.

### AddressSanitizer check (separate run)

- Line 40 produced no ASan error.
- The first error was `heap-use-after-free` at line 42.
- It was an invalid read of 4 bytes, 8 bytes inside the 20-byte block.
- The block was freed at line 38 and allocated at line 12.
- ASan stopped at line 42, so lines 44 and 45 were checked later with Valgrind on Linux.

---

## 3. Corrections to the AI-generated maps

I asked an AI tool to explain the memory maps. After checking the code and output, I found these issues:

| Type | What the AI said | What is correct | Evidence |
|---|---|---|---|
| Incomplete | Used example addresses like `0x1000` and `0x1010`. | I used the real addresses from my program. The stack moved 32 bytes lower at each level in my run. | `&marker` addresses |
| Incorrect | Showed only `dump_frame("exit", 3)` at depth 3. | The program calls both enter and exit at depth 3. | Program output |
| Misleading | Treated line 40 as an invalid memory access. | Neither ASan nor Valgrind reported an invalid memory access on this line. | ASan and Valgrind reports |
| Incomplete | Showed the original array values after `free` without explaining that reading freed memory is undefined behavior. | `b[2]` printed 2043 instead of 22 after `free` in my run. | Program output |

**Why the AI was wrong:**

The AI did not fully explain the difference between C memory rules and errors reported by memory tools. A tool may not report every unsafe use of a pointer.

**How I corrected it:**

I checked the code and program output, then used AddressSanitizer and Valgrind to check the memory accesses.

**What I kept from the AI because it was correct:**

- Local variables have their own lifetimes.
- The pointer `arr` and the heap block are different things.
- `b = a` copies the address.
- Both pointers refer to the same heap block.
- Recursive calls return in LIFO order.

---

## 4. AI usage

- Tool used: ChatGPT.
- Prompt: "Give me a step-by-step memory map after each line: stack frames, heap, pointer values and aliases, and when each object ends."
- I used the AI answer as a starting point and checked it against my code and program output.
- Also used Claude to review the file against the code and output.