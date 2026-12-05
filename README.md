# Freedox (Free the Spider)

A terminal-based C visualization of **Depth-First Search (DFS)** and **Backtracking** using a **Stack** data structure.

## Features
- Live animated spider (`@`) navigating a 7x7 maze from Start (`A`) to Exit (`B`).
- Real-time side panel displaying `PUSH` and `POP` stack operations.
- Color-coded path (`*`) and popped dead ends (`X`).
- Final summary showing total moves, dead ends popped, and the exact escape path.

## How to Compile & Run

```bash
gcc main.c stack.c -o freedox
./freedox