# rishi_alloc

Okay, so I’ve always been curious about how memory allocation works in C, especially because it’s such a low-level language. I knew how to call `malloc` and `free`, but I had no idea how `malloc` decided where to put things or how `free` knew which chunk of memory I was giving back. So I decided to build a small allocator from scratch and figure it out as I went.

The demo starts by using standard `malloc` once to get a 16 KiB chunk of memory. From there, `rishi_alloc` decides where each allocation goes, how to reuse freed space, and when two free blocks can become one.

Also, I built this in the Ubuntu terminal and used Neovim to edit the C files. Honestly, it was a huge pain trying to nav and understand how nvim works but I got used to it after a while. I wanted to get comfortable with the whole workflow myself too so. Like from writing the code to building it with CMake and stepping into GDB when it crashed. Keeping it all in the terminal made it easier to see what each tool was doing. It also looked cooler...

## Build and run

You’ll need a C11 compiler and CMake 3.16 or newer. From the project folder, run:

```bash
cmake -S . -B build
cmake --build build
./build/demo
```

## The part I wanted to see for myself

I wanted to see how an allocator could have enough memory free and still say an allocation couldn’t fit. So I filled the arena with three allocations and freed the first and last ones. Here’s what the heap looked like:

```text
offset: 0 size:4096 free=1
offset: 4096 size:4096 free=0
offset: 8192 size:8192 free=1
```

There were **12,288 bytes of free block space**, but the biggest free block was only **8,192 bytes**. The **10,000-byte request failed** because it needed one continuous chunk. Then I freed the middle block and tried the exact same request again. **It worked.**

The demo also checks that a freed address gets reused, that an allocation can fill the whole arena, and that the heap checker catches a block whose size would take it past the end.

## How I built it

Each block starts with a small header that remembers how big the block is and whether it’s free. The rest is where the caller’s data goes. To find the next block, I take the current offset and add the size written in its header.

- `rishi_malloc` walks through the blocks and takes the first free one big enough. If there’s enough room left over, it splits off another free block.
- `rishi_free` finds the block that owns the pointer, marks it free, and joins it with any free neighbors.
- `check_heap` walks the layout and checks that each jump stays inside the arena and lands on a 16-byte boundary.

The allocator and demo are both in `allocator.c`. `demo.c` is the little program I wrote at the start to measure alignment.

## What I learned

I got a segfault the first time I tried to split a block. GDB showed me the exact line where I was writing the new header. I’d worked out that it belonged **48 bytes into the arena**, but I’d used **48 as the address**. Once I added the arena’s starting address, the write landed where I meant it to. That made the difference between an offset and a pointer stick for me.

Merging blocks took me a bit too. What made it click was tracing the heap walk on paper. If the left block says it’s 48 bytes long, the walk jumps 48 bytes and reads another header. If I grow that left block’s size to cover both blocks, the next walk skips the old header entirely. That was the moment I could look at the heap dump and predict what the allocator would do next.
