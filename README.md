# MySweeper

Start here to explore the code:

- [`minewnd.c`](minewnd.c) — Win32 window, drawing, and input.
- [`mine.c`](mine.c) — Board setup, mine placement, and game rules.

I first wrote this Minesweeper game in 1994 for 16-bit Windows. More than thirty years later, I wanted to see how I’d write it today, with everything I’ve learned since then and the tools I knew back then.

So I rebuilt it for 64-bit Windows in plain C89, using the native Windows API and the bitmap graphics from my original game. A few structs hold the game state, and functions handle the rules, draw the board, and respond to input. For a program this size, that’s all the structure I need. An object-oriented design would mostly add syntax.

I like how directly the native Windows API lets a program work with the operating system. It’s a good fit for a calculator, a text editor, or a small system utility.

## Screenshot

<img src="minewnd.png" alt="MySweeper game window on Windows" width="360">
