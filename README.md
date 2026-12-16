# MySweeper

Start here to explore the code:

- [`minewnd.c`](minewnd.c) — Win32 window, drawing, and input.
- [`mine.c`](mine.c) — Board setup, mine placement, and game rules.

In 1994, I wrote a Minesweeper game for 16-bit Windows 3.1 with an early version of Visual C++. By then I had a 20 MHz 486SX with 20 MB of RAM. I was still teaching myself to program, and the game gave me something I could experiment with. More than thirty years later, it had been a long time since I’d written a program just for the fun of it. I picked up that old game again to see if I could write it the way I’d wanted to back then, with the training and experience I have now.

I kept the setup small. I wrote the code in TextMate, built and tested the game logic with Clang on my Mac, cross-compiled the executable with MinGW-w64, and played it on Windows. There’s something wonderfully retro about seeing those same bitmaps on a machine running 64-bit Windows with 32 GB of RAM. I wrote it in plain C89, with a few structs for the state and functions for the rules. For the window code, I took a cue from Raymond Chen’s examples and used Win32 message crackers to route messages to small handlers. I enjoy working that close to the operating system with so little between the code and the window. It’s the same approach I’d enjoy taking for a calculator, a text editor, or a small system utility.

## How to play

The board hides mines. You win by uncovering every safe square or by marking all the mines without flagging any safe squares.

- **Left-click** to uncover a square. A number tells you how many mines touch it, including diagonally. A square with no neighboring mines opens up the surrounding area. Click a mine and you lose.
- **Right-click** to place a flag on a covered square. Right-click it again to remove the flag. A flagged square stays covered when you left-click it.

## Screenshot

<img src="minewnd.png" alt="MySweeper game window on Windows" width="360">
