# Memory Maps

> Addresses come from one run per program. They change on every run (ASLR); only the differences between them are stable.

---

## 1. stack_example.c

No `malloc` in this file, so every variable lives on the **stack**.

### Lifetimes

| Variable | Where | Created | Ends |
|---|---|---|---|
| `depth`, `max_depth`, `marker` (in `walk_stack`) | stack | entering that call of `walk_stack` | when that call returns |
| `label`, `depth`, `local_int`, `local_buf`, `p_local` (in `dump_frame`) | stack | entering `dump_frame` | when `dump_frame` returns |

Each recursive call of `walk_stack` has its own frame and its own `marker`.

### Call sequence

Each level calls `dump_frame("enter")`, then recurses if `depth < max_depth`, then calls `dump_frame("exit")` after returning. So `dump_frame` runs twice per level, 8 times in total.

```
main
 └─ walk_stack(0)  marker=0
     └─ walk_stack(1)  marker=10
         └─ walk_stack(2)  marker=20
             └─ walk_stack(3)  marker=30   (3 < 3 is false, no deeper call)
```

Frames end in LIFO order: depth 3, 2, 1, 0.

### Real addresses (my run)

| depth | &marker | &local_int (inside dump_frame) |
|---|---|---|
| 0 | 0x7ff7bc4d3704 | 0x7ff7bc4d36c0 |
| 1 | 0x7ff7bc4d36e4 | 0x7ff7bc4d36a0 |
| 2 | 0x7ff7bc4d36c4 | 0x7ff7bc4d3680 |
| 3 | 0x7ff7bc4d36a4 | 0x7ff7bc4d3660 |

### Observations

- Each deeper level is 0x20 (32 bytes) lower, so the stack grows toward **lower addresses** on my machine.
- `&marker` is the same at `enter` and `exit` of the same depth, because that frame is still alive.
- `&local_int` repeats for the same depth but differs between depths, because `dump_frame` is called from a different `walk_stack` frame each time.
- `local_buf` is 0x10 (16 bytes) above `local_int`, matching `char local_buf[16]`.
- `p_local == &local_int` in every printed line. It points to a variable in its own frame, and both end when `dump_frame` returns, so it is safe.
- `marker` is not affected when `dump_frame` ends, because it belongs to `walk_stack`.

---

## 2. aliasing_example.c

### Lifetimes

| Object | Where | Created | Ends |
|---|---|---|---|
| `n`, `a`, `b` | stack (`main`) | line 22 | line 47 (`return 0`) |
| `i`, `arr`, parameter `n` | stack (`make_numbers`) | line 4 | line 19 (`return arr`) |
| 20 bytes (5 ints: 0, 11, 22, 33, 44) | **heap** | line 12 (`malloc`) | line 38 (`free(a)`) |

### Pointer tracking

| Line | Event |
|---|---|
| 12 | `arr` points to a new 20-byte heap block |
| 19 | `arr` dies with its frame, but its **value** (the address) is returned. Ownership moves from `make_numbers` to `main` |
| 30 | `a` receives the address and is the only owner |
| 34 | `b = a;` aliasing: `a` and `b` both hold 0x6000010b91a0 (normal run) |
| 38 | `free(a)`: the block returns to the allocator. `a` and `b` keep the same address value but are both dangling |
| 40 | prints the value of `b` only. No memory access, so not an invalid read |
| 42 | `b[2]`: invalid read of 4 bytes in the block freed at line 38 (confirmed by ASan and Valgrind) |
| 44 | `b[3] = 1234`: invalid write in the freed block (confirmed by Valgrind, see valgrind_analysis.md)