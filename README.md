# Custom Memory Allocator

A small `malloc` / `free` replacement written in C, backed by a single fixed
`static char heap[64 KB]` array — no calls to the real `malloc` and no OS
memory calls. Written as a systems-programming exercise; the whole allocator
plus its test harness lives in [alloc.c](alloc.c).

## Build & run

```bash
gcc -Wall -Wextra -g alloc.c -o alloc
./alloc
```

`main` runs a scripted sequence (init → allocate → write/read → free →
coalesce → reuse → exhaust) and prints a `heap_dump` after each step so the
allocator's state is visible.

## Design

- **Implicit free list.** Every block — free or used — sits contiguously in
  the arena and starts with a small header (`size` + `free` flag). There is
  no `next` pointer; the next block is found by arithmetic
  (`cur + HEADER_SIZE + cur->size`). This makes coalescing reduce to a
  physical-adjacency check.
- **First-fit allocation.** `my_malloc` walks blocks front to back and takes
  the first free block large enough.
- **Splitting.** If the chosen block is big enough to hold the request *and*
  another header plus a usable payload
  (`b->size >= size + HEADER_SIZE + ALIGN`), the leftover is carved off into
  a new free block so space isn't wasted.
- **Coalescing.** `my_free` flips the header's flag and then runs a single
  forward sweep that merges any run of adjacent free blocks. The sweep does
  not advance after a merge, so runs of three-or-more free blocks collapse
  fully in one pass.
- **8-byte alignment.** Requests are rounded up to a multiple of 8.
- **Header vs payload.** `my_malloc` returns `header + HEADER_SIZE`;
  `my_free` subtracts `HEADER_SIZE` to recover the header.

## Invariant

Blocks always tile the arena with no gaps:

```
next_block_addr == cur_block_addr + HEADER_SIZE + cur_block_size
```

Every traversal (`heap_dump`, `my_malloc`, `coalesce`) relies on this.

## Limitations

- Single fixed 64 KB arena; not resizable.
- No `realloc` / `calloc`.
- Not thread-safe (no locking around the arena).
- First-fit, not best-fit — simple and predictable, but not the tightest
  possible packing.
