## TWINZ80 - Z80-MBC2 File Manager

`TWINZ80.COM` is a two-panel file managers for the Z80-MBC2 running CP/M 2.2, QP/M 2.71 or CP/M 3.0. The layout and keyboard-driven workflow are inspired by the classic Norton Commander file manager.

## Remarks

The `TWINZ80` application is written in Borland Turbo Pascal 3.01A with the Z80-MBC running in CP/M 2.2, QP/M 2.71 or CP/M 3.0. During startup the application detects which OS is running and shows in the startup screen and richt panel the OS type.  The application feature a two-panel interface to browse drives and perform common file operations without leaving the program.

## Main screen

The screens for all versions are designed for Tera Term with terminal settings of 90 columns by 40 rows (90 x 40). However, you can use the `/S` parameter at startup to specify different values for the number of columns and rows. `TWINZ80` has been developed to provide an optimal view when using terminal settings from 80 x 24 up to 132 x 43.

- The left and right panels show the contents of two drives.
- At startup, the panels show drives `A:` and `B:`.
- The panel heading shows the drive letter along with the number of files.
- File names appear on the left of each row. File sizes appear on the right, in KB rounded to whole numbers.
- The selected file is highlighted. The active panel is identified by an arrow (`>`) in its heading.
- The command bar at the bottom lists the available keyboard commands.
- Status messages appear on the last line above the command bar.

The panels use different heading colors to distinguish the active panel from the inactive one. The file lists use a blue background with bold white text, and the selected file name is shown in inverse video. The interface uses ANSI/VT escape sequences for colors and highlighting.

<p align="center">
<img src="Z80-MBC2_TWINZ80/Images/TWINZ80_MAIN_CPM2.jpg" width="300" />
<img src="Z80-MBC2_TWINZ80/Images/TWINZ80_MAIN_CPM3.jpg" width="300" />
<img src="Z80-MBC2_TWINZ80/Images/TWINZ80_MAIN_QPM.jpg" width="300" />
</p>

## Keyboard commands

### TWINZ80 generic commands

- `Up/Dn Select`: Up / Down arrows move the highlight through the active panel's file list. The list scrolls up or down when the selection reaches the visible panel edge.
- `Lt/Rt Panel`: Left / Right arrows switching between the panels. 
- `Copy`: Copies the selected file to the same drive-independent filename on the other panel's drive.
- `Del`: Asks for confirmation, then deletes the selected file from the active drive.
- `Ren(ame)`: Prompts for a new 8.3 filename, such as `NOTES.TXT`.
- `Show`: Opens the selected non-`.COM`/`.CMD` file in the text viewer.
- `Log Drive`: Prompts for a drive letter from `A:` to `P:` and reloads the active panel. Press `ESC` to cancel.
- `Help`: Shows the Help screen.
- `Quit`: Leaves TWIN and returns to CP/M 2.2, QP/M 2.71 oor CP/M 3.0.

The arrow keys are read as ANSI/VT escape sequences.  
Their behavior therefore depends on the terminal sending the expected cursor-key sequences.

## Usage

At startup, you can use the `/S` (or `/s`) switch (`TWINZ80.COM /S``) to enter the terminal columns and rows. By default, the setting is 90 x 40.

<p align="center">
<img src="Z80-MBC2_TWINZ80/Images/TWINZ80_START.jpg" width="300" />
</p>

## File lists

Each panel displays up to 240 file names. The file names use the standard 8.3 format: up to eight characters for the name and three for the extension, separated by a period.

`TWINZ80` use a flat CP/M directory structure; they do not provide subdirectory navigation. 

## Text viewer

Press `S` to display the selected file as text. `.COM`, `.CMD`, or tokenized files (like `.BAS`) are not supported by the viewer. The viewer shows one page at a time and waits for a key when the screen is full. Press `Q` or `ESC` at the page prompt to leave the viewer. At the EOF (end of file), you have to press a key to return to the TWIN main screen.

The viewer is intended for text files. Non-printing control characters may appear as dots or spaces.

<p align="center">
<img src="Z80-MBC2_TWINZ80/Images/TWINZ80_SHOW.jpg" width="450" />
</p>

## Help

When you type `H`, the Help screen will open. On the Help screen, the various switches and commands are explained.

<p align="center">
<img src="Z80-MBC2_TWINZ80/Images/TWINZ80_HELP.jpg" width="335" />
</p>

## Requirements

### Generic
- Z80-MBC2
- Tera Term or an 80 × 24 ANSI/VT-compatible terminal

### TWINZ80.COM
- CP/M 2.2, QP/M 2.71 or CP/M 3.0
- Borland Turbo Pascal 3.01A for Z80 CP/M 3.0

Compile `TWINZ80.PAS` as a `.COM` file in Turbo Pascal v3.01A.

## Build Environment

No modern cross-compilers or emulators were used in the making of these binaries. The source code is compiled natively on a genuine vintage Z80.  
Z80-MBC2 running the original Turbo Pascal 3.01A compiler to compile `TWINZ80.PAS` with the `TWINUI.INC` and `TWINOPS.INC` as the include files.

#### How to compile
First start the Z80-MBC2 in CP/M 2.2 mode. Go to drive `B` and start Turbo Pascal. When Turbo Pascal has started follow the next steps;
- `Include error messages (Y/N)?` -> `Y`
- Go to the `Compiler options`,  -> `O`
- Select the `Compile option Com file`, -> `C`
- Write down the hex number at `End address: ` (_e.g. D742_)
- Switch of the Z80-MBC, remove SD card.
- Place SD card in your PC and copy via `CpmtoolsGui` on disk DS2N01.DSK the `TWINZ80.PAS`, `TWINUI.INC` and `TWINOPS.INC` files. Exit `CmptoolsGUI`. 
- Place SD card back into the Z80-MBC2 and powerup to enter the `User menu`
- Select CP/M 3.0 as OS 
- Switch to drive B and type `TURBO`
- `Include error messages (Y/N)?` -> `Y`
- Go to the `Compiler options`,  -> `O`
- Select the `Compile option Com file`, -> `C`
- Set the End address. Type ->`E` and enter the `End address` _(e.q. End address: D7642_)
- Quit the compiler options -> `Q`
- Select `Working file` ->`W` and enter `TWINz80.PAS` (_Work file name: TWINz80.PAS_)
- To compile, enter -> `C`  

When compiling is finished, you see something like this;
Compiling  --> B:TWINZ80.COM
  1325 lines

Code: 18677 bytes (20E3-69D8)
Free: 17784 bytes (69D9-AF51)
Data: 10224 bytes (AF52-D742)

`TWINZ80.COM` can now be used on the Z80-MBC2 by typing at the prompt TWINZ80.

## History

The original idea for a Norton Commander look-alike file manager for CP/M came from Ralf Kammel, who developed TWIN for Z80-based CP/M systems (https://github.com). While TWIN works well with CP/M 3 on the Z80-MBC2, it did not work with CP/M 2.2 and QP/M 2.71 and some other improvements could be done as well. The final result is available on GitHub, and the behavior TWIN file managers is identical under the different OS and self-explanatory.

## License

These projects are licensed under the [MIT License](LICENSE) - see the `LICENSE` file for details.

## Version history

### TWINZ80

**Version v1.0** : Original TWIN for Z80 CP/M-based systems.

**Version v2.0** : by X-Lent Electronics, December 2026
- Start up screen showing Copyright
- Improved drawing of the panels, no complete redraws of the panels by executing a Command
- Improved file selection with Up/down keys. No redraws of the panels, just scrolls file up or down
- Start up switch /S or /s option to enter terminal Columns and Rows. Default settings is 90x40
- Solved bug. When file name is 12 characters error cannot open file. Now it opens file names of 12 characters long correctly.
- S Show, you must press a key to return to TWIN when EOF is reached
- Added status message COM/CMD with tokenized files cannot be displayed
- Added H Help procedure. Help screen in new window
- Change Commandline look and feel

** Version 2.1** (December 2026) :
-  Solved the not Enough memory message at startup with CP/M 2.2 and QP/M 2.71 
- Adapted BDOS calls from CP/M-86 (8086) to CP/M-80 (Z80)
- Full CP/M 3.0 free disk space display enabled
- Added CP/M 2.2 and QP/M 2.71 detection and compatibility
- Flicker-free initial panel loading

