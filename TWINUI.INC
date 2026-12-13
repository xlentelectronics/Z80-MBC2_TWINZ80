procedure AnsiGotoXY(X, Y: Integer);
begin
  Write(ESC, '[', Y, ';', X, 'H');
end;

function ReadIntDefault(Prompt: LineString; DefaultVal, MinVal, MaxVal: Integer): Integer;
var
  InputStr: string[10];
  ValNum, Code: Integer;
begin
  Write(Prompt, ' [', DefaultVal, ']: ');
  ReadLn(InputStr);
  if Length(InputStr) = 0 then
    ReadIntDefault := DefaultVal
  else
  begin
    Val(InputStr, ValNum, Code);
    if (Code <> 0) or (ValNum < MinVal) or (ValNum > MaxVal) then
      ReadIntDefault := DefaultVal
    else
      ReadIntDefault := ValNum;
  end;
end;

procedure ShowBanner;
begin
  Write(ESC, '[0;37;40m');
{  NormVideo;
}
  ClrScr;
  WriteLn;
  WriteLn('----- *** TWIN - File Manager *** -----');
  WriteLn('|                                     |');
  WriteLn('|        (c) 2026, Ralf Kammel        |');
  WriteLn('|                                     |');
  if CPM3 then
    WriteLn('| Ported to CP/M 3.0 for the Z80-MBC2 |')
  else if QPM then
    WriteLn('| Ported to QP/M 2.71 for Z80-MBC2    |')
  else
    WriteLn('| Ported to CP/M 2.2 for the Z80-MBC2 |');
  WriteLn('|          Running Z80 mode           |');
  WriteLn('|                                     |');
  WriteLn('|        by X-Lent Electronics        |');
  WriteLn('|            Version v2.1             |');
  WriteLn('|                                     |');
  WriteLn('---------------------------------------');
  WriteLn;
end;

procedure SetupScreen;
var
  Extra: Integer;
begin
  if AskSize then
  begin
    WriteLn('---------------------------------------');
    WriteLn(ESC, '[1;32m', '  TWIN File Manager - Terminal Setup', ESC, '[0m');
    WriteLn('---------------------------------------');
    ScreenCols := ReadIntDefault(' How many Columns (80..132)', 90, 80, 132);
    ScreenRows := ReadIntDefault(' How many Rows (15..60)', 40, 15, 60);
  end
  else
  begin
    ScreenRows := 40;
    ScreenCols := 90;
    Delay(750);
  end;

  Rows := ScreenRows - 6;
  PanelWidth := ScreenCols div 2;
  InnerWidth := PanelWidth - 2;
  if InnerWidth > 64 then
    InnerWidth := 64;

  Extra := InnerWidth - 38;
  if Extra < 0 then
    Extra := 0;

  ColSize := InnerWidth - 9;
  ColSep1 := ColSize - 2;
end;

function DriveLetter(D: Integer): Char;
begin
  DriveLetter := Chr(Ord('A') + D - 1);
end;

function MakeName(Slot: Integer): FileName;
var
  BaseName, ExtName: string[8];
  ResultName: FileName;
  PosDMA, I, C: Integer;
begin
  BaseName := '';
  ExtName := '';
  PosDMA := Slot * 32;
  for I := 1 to 8 do
  begin
    C := DirDMA[PosDMA + I] and $7F;
    if C <> Ord(' ') then
      BaseName := BaseName + Chr(C);
  end;
  for I := 9 to 11 do
  begin
    C := DirDMA[PosDMA + I] and $7F;
    if C <> Ord(' ') then
      ExtName := ExtName + Chr(C);
  end;
  ResultName := BaseName;
  if Length(ExtName) > 0 then
    ResultName := ResultName + '.' + ExtName;
  MakeName := ResultName;
end;

function EntrySizeKB(Slot: Integer): Integer;
var
  PosDMA: Integer;
  ExtentNo: Real;
  Records, SizeKB: Real;
begin
  PosDMA := Slot * 32;
  ExtentNo := (DirDMA[PosDMA + 14] and $3F) * 32 + DirDMA[PosDMA + 12];
  Records := ExtentNo * 128.0 + DirDMA[PosDMA + 15];
  SizeKB := Records / 8.0;
  if CPM3 and (DirDMA[PosDMA + 13] > 0) and (Records > 0) then
    SizeKB := SizeKB - (128 - DirDMA[PosDMA + 13]) / 1024.0;
  if SizeKB > 32767.0 then
    EntrySizeKB := -1
  else
    EntrySizeKB := Round(SizeKB);
end;

procedure LoadDirectory(P: Integer);
var
  N, Slot, K, I, Index: Integer;
  ThisName: FileName;
  ThisSize: Integer;
begin
  FileCount[P] := 0;
  Truncated[P] := False;
  for K := 0 to 35 do
    SearchFCB[K] := 0;
  SearchFCB[0] := DriveNo[P];
  for K := 1 to 11 do
    SearchFCB[K] := Ord('?');
  Bdos(26, Addr(DirDMA));
  N := Bdos(17, Addr(SearchFCB));
  while (N <> 255) and (FileCount[P] < MaxFiles) do
  begin
    Slot := N;
    ThisName := MakeName(Slot);
    ThisSize := EntrySizeKB(Slot);
    Index := 0;
    for I := 1 to FileCount[P] do
      if Files[P, I] = ThisName then
        Index := I;
    if Index = 0 then
    begin
      FileCount[P] := FileCount[P] + 1;
      Index := FileCount[P];
      Files[P, Index] := ThisName;
      FileSizes[P, Index] := ThisSize;
    end
    else if (FileSizes[P, Index] >= 0) and
      ((ThisSize < 0) or (ThisSize > FileSizes[P, Index])) then
      FileSizes[P, Index] := ThisSize;
    N := Bdos(18, 0);
  end;
  if (FileCount[P] = MaxFiles) and (N <> 255) then
    Truncated[P] := True;
  if FileCount[P] = 0 then
  begin
    Selected[P] := 0;
    FirstLine[P] := 1;
  end
  else
  begin
    if Selected[P] < 1 then
      Selected[P] := 1;
    if Selected[P] > FileCount[P] then
      Selected[P] := FileCount[P];
    FirstLine[P] := 1;
  end;
end;

procedure EnsureVisible(P: Integer);
var
  MaxFirst: Integer;
begin
  if FileCount[P] = 0 then
  begin
    FirstLine[P] := 1;
    Selected[P] := 0;
  end
  else
  begin
    if Selected[P] < 1 then
      Selected[P] := 1;
    if Selected[P] > FileCount[P] then
      Selected[P] := FileCount[P];
    if Selected[P] < FirstLine[P] then
      FirstLine[P] := Selected[P];
    if Selected[P] >= FirstLine[P] + Rows then
      FirstLine[P] := Selected[P] - Rows + 1;
    MaxFirst := FileCount[P] - Rows + 1;
    if MaxFirst < 1 then
      MaxFirst := 1;
    if FirstLine[P] > MaxFirst then
      FirstLine[P] := MaxFirst;
  end;
end;

procedure GetFreeSpace(P: Integer; var Text: FreeString);
var
  Err: Integer;
  FreeKB: Real;
begin
  Text := '';
  Bdos(26, Addr(DirDMA));
  Err := Bdos(46, DriveNo[P] - 1);
  if Err = 0 then
  begin
    FreeKB := DirDMA[2] * 8192.0 + DirDMA[1] * 32.0 + DirDMA[0] / 8.0;
    Str(FreeKB:7:0, Text);
    while (Length(Text) > 0) and (Text[1] = ' ') do
      Text := Copy(Text, 2, Length(Text) - 1);
  end
  else
    Text := 'n/a';
end;

procedure DrawBorderLine(X, Y: Integer; Title: LineString);
var
  K, SideLeft, SideRight: Integer;
begin
  AnsiGotoXY(X, Y);
  if Length(Title) = 0 then
  begin
    Write('+');
    for K := 1 to InnerWidth do
      Write('=');
    Write('+');
  end
  else
  begin
    SideLeft := (InnerWidth - Length(Title)) div 2;
    SideRight := InnerWidth - Length(Title) - SideLeft;
    Write('+');
    for K := 1 to SideLeft do
      Write('=');
    Write(ESC, '[1;37;44m', Title);
    Write(ESC, '[0m', ESC, '[37;44m');
    for K := 1 to SideRight do
      Write('=');
    Write('+');
  end;
end;

procedure BuildRowText(P, N: Integer; var RowText: LineString);
var
  K: Integer;
  NameText: FileName;
  SizeText: string[8];
  FreeText: FreeString;
begin
  RowText := '';
  for K := 1 to InnerWidth do
    RowText := RowText + ' ';
  RowText[ColSep1] := '|';
  NameText := Files[P, N];
  for K := 1 to Length(NameText) do
    RowText[K] := NameText[K];
  if FileSizes[P, N] < 0 then
    SizeText := '>32767KB'
  else
  begin
    Str(FileSizes[P, N]:5, FreeText);
    SizeText := Copy(FreeText, 1, 5) + ' KB';
  end;
  for K := 1 to 8 do
    RowText[ColSize + K - 1] := SizeText[K];
end;

procedure DrawPanelHeader(P: Integer);
var
  X, K, TitleLen: Integer;
  FreeText: FreeString;
begin
  if P = 1 then
    X := 1
  else
    X := PanelWidth + 1;
  AnsiGotoXY(X + 1, 2);
  Write(ESC, '[0m');
  if P = Active then
    Write(ESC, '[1;37;42m')
  else
    Write(ESC, '[1;37;43m');
  if P = Active then
    Write('>')
  else
    Write(' ');
  Write(DriveLetter(DriveNo[P]), ': ');
  Write(FileCount[P]:3);
  Write(' Files');
  TitleLen := 13;
  if CPM3 then
  begin
    GetFreeSpace(P, FreeText);
    Write(' ', FreeText, ' KB free');
    TitleLen := TitleLen + 1 + Length(FreeText) + 8;
  end;
  if Truncated[P] then
  begin
    Write('+');
    TitleLen := TitleLen + 1;
  end;
  for K := TitleLen + 1 to InnerWidth do
    Write(' ');
  Write(ESC, '[0m', ESC, '[37;44m');
end;

procedure DrawPanelFiles(P: Integer);
var
  X, Y, N, K: Integer;
  RowText: LineString;
begin
  if P = 1 then
    X := 1
  else
    X := PanelWidth + 1;
  for Y := 1 to Rows do
  begin
    N := FirstLine[P] + Y - 1;
    AnsiGotoXY(X + 1, Y + 3);
    if (N <= FileCount[P]) and (N >= 1) then
    begin
      Write(ESC, '[1;37;44m');
      if (P = Active) and (N = Selected[P]) then
        Write(ESC, '[7m');
      BuildRowText(P, N, RowText);
      Write(RowText);
      Write(ESC, '[0m', ESC, '[37;44m');
    end
    else
    begin
      Write(ESC, '[0m', ESC, '[37;44m');
      for K := 1 to InnerWidth do
        Write(' ');
    end;
  end;
end;

procedure DrawPanel(P: Integer);
var
  X, Y, K: Integer;
  RowText: LineString;
begin
  if P = 1 then
    X := 1
  else
    X := PanelWidth + 1;
  Write(ESC, '[0m', ESC, '[37;44m');
  if P = 1 then
    DrawBorderLine(X, 1, ' TWIN v2.1 ')
  else if CPM3 then
    DrawBorderLine(X, 1, ' Z80-MBC2 CP/M 3.0 ')
  else if QPM then
    DrawBorderLine(X, 1, ' Z80-MBC2 QP/M 2.71 ')
  else
    DrawBorderLine(X, 1, ' Z80-MBC2 CP/M 2.2 ');
  for Y := 2 to ScreenRows - 3 do
  begin
    AnsiGotoXY(X, Y);
    Write('|');
    for K := 1 to InnerWidth do
      Write(' ');
    Write('|');
  end;
  DrawBorderLine(X, ScreenRows - 2, '');

  DrawPanelHeader(P);

  AnsiGotoXY(X + 1, 3);
  RowText := '';
  for K := 1 to InnerWidth do
    RowText := RowText + ' ';
  RowText[1] := 'N';
  RowText[2] := 'a';
  RowText[3] := 'm';
  RowText[4] := 'e';
  RowText[ColSep1] := '|';
  RowText[ColSize] := 'S';
  RowText[ColSize + 1] := 'i';
  RowText[ColSize + 2] := 'z';
  RowText[ColSize + 3] := 'e';
  Write(ESC, '[1;33;44m');
  Write(RowText);
  Write(ESC, '[0m', ESC, '[37;44m');

  DrawPanelFiles(P);
end;

procedure DrawCommandLine;
begin
  AnsiGotoXY(1, ScreenRows);
  Write(ESC, '[0;30;47m');
  Write('Up/Dn Select | ');
  Write('Lt/Rt Panel | ');
  Write(ESC, '[1;4m', 'C', ESC, '[0;30;47m', 'opy | ');
  Write(ESC, '[1;4m', 'D', ESC, '[0;30;47m', 'el | ');
  Write(ESC, '[1;4m', 'R', ESC, '[0;30;47m', 'en | ');
  Write(ESC, '[1;4m', 'S', ESC, '[0;30;47m', 'how | ');
  Write(ESC, '[1;4m', 'L', ESC, '[0;30;47m', 'og Drive | ');
  Write(ESC, '[1;4m', 'H', ESC, '[0;30;47m', 'elp | ');
  Write(ESC, '[1;4m', 'Q', ESC, '[0;30;47m', 'uit');
  ClrEol;
  Write(ESC, '[0m', ESC, '[37;40m');
end;

procedure DrawScreen;
begin
  NormVideo;
  Write(ESC, '[0m', ESC, '[37;44m');
  ClrScr;
  AnsiGotoXY(1, ScreenRows - 1);
  Write(ESC, '[0m', ESC, '[37;40m');
  Write(StatusText);
  ClrEol;
  DrawCommandLine;
  DrawPanel(1);
  DrawPanel(2);
end;

procedure DrawFileRow(P, N: Integer);
var
  X, Y: Integer;
  RowText: LineString;
begin
  if (N >= FirstLine[P]) and (N < FirstLine[P] + Rows) then
  begin
    if P = 1 then
      X := 1
    else
      X := PanelWidth + 1;
    Y := N - FirstLine[P] + 4;
    if (N >= 1) and (N <= FileCount[P]) then
      BuildRowText(P, N, RowText)
    else
    begin
      RowText := '';
      for X := 1 to InnerWidth do
        RowText := RowText + ' ';
      if P = 1 then
        X := 1
      else
        X := PanelWidth + 1;
    end;
    AnsiGotoXY(X + 1, Y);
    Write(ESC, '[1;37;44m');
    if (P = Active) and (N = Selected[P]) then
      Write(ESC, '[7m');
    Write(RowText);
    Write(ESC, '[0m', ESC, '[37;44m');
  end;
end;

procedure MoveSelection(P, Direction: Integer);
var
  OldSelected, OldFirst: Integer;
begin
  OldSelected := Selected[P];
  OldFirst := FirstLine[P];
  if FileCount[P] > 0 then
  begin
    if Selected[P] = 0 then
      Selected[P] := 1
    else
      Selected[P] := Selected[P] + Direction;
    if Selected[P] < 1 then
      Selected[P] := 1;
    if Selected[P] > FileCount[P] then
      Selected[P] := FileCount[P];
    EnsureVisible(P);
    if FirstLine[P] <> OldFirst then
      DrawPanelFiles(P)
    else
    begin
      if OldSelected > 0 then
        DrawFileRow(P, OldSelected);
      DrawFileRow(P, Selected[P]);
    end;
  end;
  AnsiGotoXY(1, ScreenRows - 1);
  Write(ESC, '[37;40m');
  ClrEol;
end;

procedure SetStatus(Msg: LineString);
begin
  StatusText := Msg;
  AnsiGotoXY(1, ScreenRows - 1);
  Write(ESC, '[0m', ESC, '[37;40m');
  Write(StatusText);
  ClrEol;
end;
