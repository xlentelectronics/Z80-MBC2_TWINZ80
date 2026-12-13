program TWIN;
{
  TWIN - Two-panel file manager for TP 3.0A and CP/M-80(Z80)
  Copyright (c) 2026 Ralf Kammel
  SPDX-License-Identifier: MIT
  See LICENSE for the full license text.

  Version v1.0 : Original version by Ralf Kammel

  Version v2.0 : by X-Lent Electronics, December 2026
  - Start up screen showing Copyright
  - Improved drawing of the panels, no complete redraws of the panels
    by executing a Command
  - Improved file selection with Up/down keys
    No redraws of the panels, just scrolls file up or down
  - Start up switch /S or /s option to enter terminal Columns and Rows
    Default settings is 90x40
  - Solved bug. When file name is 12 characters error cannot open file.
    Now it opens file names of 12 characters long correctly
  - S Show, you must press a key to return to TWIN when EOF is reached
  - Added status message COM/CMD with tokenized files cannot be displayed
  - Added H Help procedure. Help screen in new window
  - Change Commandline look and feel

  Version 2.1 (Z80-MBC2 / CP/M 2.2, QP/M 2.71 & CP/M 3.0 port) :
  - Adapted BDOS calls from CP/M-86 (8086) to CP/M-80 (Z80)
  - Full CP/M 3.0 free disk space display enabled
  - Added CP/M 2.2 and QP/M 2.71 detection and compatibility
  - Flicker-free initial panel loading
}

const
  MaxFiles = 240;
  BufRecs = 8;
  ESC = #27;

type
  FileName = string[12];
  FreeString = string[16];
  LineString = string[80];

var
  Files: array[1..2, 1..MaxFiles] of FileName;
  FileSizes: array[1..2, 1..MaxFiles] of Integer;
  FileCount: array[1..2] of Integer;
  DriveNo: array[1..2] of Integer;
  Selected: array[1..2] of Integer;
  FirstLine: array[1..2] of Integer;
  Truncated: array[1..2] of Boolean;
  SearchFCB: array[0..35] of Byte;
  RenameFCB: array[0..35] of Byte;
  DirDMA: array[0..127] of Byte;
  ScreenRows: Integer;
  ScreenCols: Integer;
  Rows: Integer;
  PanelWidth: Integer;
  InnerWidth: Integer;
  ColSep1: Integer;
  ColSize: Integer;
  Active: Integer;
  Key, Key2, Key3: Char;
  StatusText: string[78];
  Quit: Boolean;
  CPM3: Boolean;
  QPM: Boolean;
  Redraw: Boolean;
  AskSize: Boolean;
  ParamIndex: Integer;

{$I TWINUI.INC}
{$I TWINOPS.INC}

procedure DetectOS;
var
  Ver, BdosAddr, ScanAddr: Integer;
  SigFound: Boolean;
begin
  Ver := BdosHL(12);
  CPM3 := Lo(Ver) >= $30;
  QPM := False;

  if not CPM3 then
  begin
    { QP/M 2.71 returns $0022 on BDOS 12, but contains 'QPM' / 'QDOS' }
    { signature bytes in the resident BDOS/QDOS page near the address  }
    { pointed to by the warm-boot / BDOS vector at $0006-$0007.        }
    BdosAddr := Mem[$0007] shl 8;
    SigFound := False;
    ScanAddr := BdosAddr - $0800;
    while (ScanAddr <= BdosAddr + $0400) and (not SigFound) do
    begin
      if ((Mem[ScanAddr] = Ord('Q')) and
          (Mem[ScanAddr + 1] = Ord('P')) and
          (Mem[ScanAddr + 2] = Ord('M'))) or
         ((Mem[ScanAddr] = Ord('Q')) and
          (Mem[ScanAddr + 1] = Ord('D')) and
          (Mem[ScanAddr + 2] = Ord('O')) and
          (Mem[ScanAddr + 3] = Ord('S'))) then
        SigFound := True;
      ScanAddr := ScanAddr + 1;
    end;
    QPM := SigFound;
  end;
end;

{ Main program }
begin
  Active := 1;
  Quit := False;
  AskSize := False;

  for ParamIndex := 1 to ParamCount do
  begin
    if (ParamStr(ParamIndex) = '/s') or
       (ParamStr(ParamIndex) = '/S') then
      AskSize := True;
  end;

  DetectOS;

  ShowBanner;
  SetupScreen;

  if CPM3 then
    ParamIndex := Bdos(45, 255);

  DriveNo[1] := 1;
  DriveNo[2] := 2;
  FileCount[1] := 0;
  FileCount[2] := 0;
  Selected[1] := 0;
  Selected[2] := 0;
  FirstLine[1] := 1;
  FirstLine[2] := 1;
  Truncated[1] := False;
  Truncated[2] := False;

  StatusText := 'Loading drive A...';
  DrawScreen;
  LoadDirectory(1);
  DrawPanelHeader(1);
  DrawPanelFiles(1);

  SetStatus('Loading drive B...');
  LoadDirectory(2);
  DrawPanelHeader(2);
  DrawPanelFiles(2);

  SetStatus('Arrow keys: Up/Down select, Left/Right switch panel');

  repeat
    Read(Kbd, Key);
    Redraw := False;
    if Key = #27 then
    begin
      Read(Kbd, Key2);
      if (Key2 = '[') or (Key2 = 'O') then
        Read(Kbd, Key3)
      else
        Key3 := Key2;
      if Key3 = 'A' then
        MoveSelection(Active, -1)
      else if Key3 = 'B' then
        MoveSelection(Active, 1)
      else if Key3 = 'C' then
      begin
        if Active <> 2 then
        begin
          Active := 2;
          if FileCount[1] > 0 then
            DrawFileRow(1, Selected[1]);
          if FileCount[2] > 0 then
            DrawFileRow(2, Selected[2]);
          DrawPanelHeader(1);
          DrawPanelHeader(2);
          SetStatus('');
        end;
      end
      else if Key3 = 'D' then
      begin
        if Active <> 1 then
        begin
          Active := 1;
          if FileCount[2] > 0 then
            DrawFileRow(2, Selected[2]);
          if FileCount[1] > 0 then
            DrawFileRow(1, Selected[1]);
          DrawPanelHeader(1);
          DrawPanelHeader(2);
          SetStatus('');
        end;
      end;
    end
    else if (Key = 'l') or (Key = 'L') then
      ChangeDrive(Active)
    else if (Key = 'c') or (Key = 'C') then
      CopySelected
    else if (Key = 'd') or (Key = 'D') then
      DeleteSelected
    else if (Key = 'r') or (Key = 'R') then
      RenameSelected
    else if (Key = 's') or (Key = 'S') then
    begin
      ShowSelected;
      Redraw := True;
    end
    else if (Key = 'h') or (Key = 'H') then
    begin
      ShowHelp;
      Redraw := True;
    end
    else if (Key = 'q') or (Key = 'Q') then
      Quit := True;
    if not Quit and Redraw then
      DrawScreen;
  until Quit;

  Bdos(26, $0080);
  if CPM3 then
    ParamIndex := Bdos(45, 0);

  Write(ESC, '[0;37;40m');
{ NormVideo;
}
  ClrScr;
end.
