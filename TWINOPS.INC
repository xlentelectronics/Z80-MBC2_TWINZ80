procedure ChangeDrive(P: Integer);
var
  Ch, MaxDrive: Char;
  D: Integer;
begin
  if CPM3 then
    MaxDrive := 'P'
  else
    MaxDrive := 'H';
  AnsiGotoXY(1, ScreenRows - 1);
  Write(ESC, '[1;32;40m');
  Write('Drive A-', MaxDrive, ' (ESC cancels): ');
  ClrEol;
  Read(Kbd, Ch);
  Write(ESC, '[0m', ESC, '[37;40m');
  if (Ch >= 'a') and (Ch <= 'z') then
    Ch := Chr(Ord(Ch) - Ord('a') + Ord('A'));
  if (Ch >= 'A') and (Ch <= MaxDrive) then
  begin
    D := Ord(Ch) - Ord('A') + 1;
    DriveNo[P] := D;
    Selected[P] := 1;
    LoadDirectory(P);
    DrawPanelHeader(P);
    DrawPanelFiles(P);
    StatusText := 'Drive ' + DriveLetter(D) + ': loaded.';
  end
  else
    StatusText := 'Drive change cancelled.';
  SetStatus(StatusText);
end;

procedure CopySelected;
var
  SrcPanel, DstPanel, I, RecsRead, Err: Integer;
  SrcName, DstName: string[16];
  SourceFile, DestFile: file;
  Buffer: array[0..1023] of Byte;
  Ch: Char;
  SourceOpen, DestOpen, Proceed, CopyOK: Boolean;
begin
  SourceOpen := False;
  DestOpen := False;
  Proceed := False;
  CopyOK := False;
  if FileCount[Active] = 0 then
    StatusText := 'No file selected in active panel.'
  else
  begin
    SrcPanel := Active;
    if SrcPanel = 1 then
      DstPanel := 2
    else
      DstPanel := 1;
    SrcName := DriveLetter(DriveNo[SrcPanel]) + ':' +
      Files[SrcPanel, Selected[SrcPanel]];
    DstName := DriveLetter(DriveNo[DstPanel]) + ':' +
      Files[SrcPanel, Selected[SrcPanel]];
    if SrcName = DstName then
      StatusText := 'Source and destination are identical.'
    else
    begin
      Assign(SourceFile, SrcName);
      {$I-}
      Reset(SourceFile);
      {$I+}
      Err := IOresult;
      if Err <> 0 then
        StatusText := 'Cannot open source file.'
      else
      begin
        SourceOpen := True;
        Assign(DestFile, DstName);
        {$I-}
        Reset(DestFile);
        {$I+}
        Err := IOresult;
        if Err = 0 then
        begin
          {$I-}
          Close(DestFile);
          {$I+}
          Err := IOresult;
          if Err <> 0 then
            StatusText := 'Cannot check destination file.'
          else
          begin
            AnsiGotoXY(1, ScreenRows - 1);
            Write(ESC, '[1;32;40m');
            Write('Destination exists. Overwrite (Y/N)? ');
            ClrEol;
            Read(Kbd, Ch);
            Write(ESC, '[0m', ESC, '[37;40m');
            if (Ch = 'Y') or (Ch = 'y') then
              Proceed := True
            else
              StatusText := 'Copy cancelled.';
          end;
        end
        else
          Proceed := True;
        if Proceed then
        begin
          Assign(DestFile, DstName);
          {$I-}
          Rewrite(DestFile);
          {$I+}
          Err := IOresult;
          if Err <> 0 then
            StatusText := 'Cannot create destination file.'
          else
          begin
            DestOpen := True;
            CopyOK := True;
            repeat
              RecsRead := 0;
              {$I-}
              BlockRead(SourceFile, Buffer, BufRecs, RecsRead);
              {$I+}
              Err := IOresult;
              if Err <> 0 then
              begin
                CopyOK := False;
                StatusText := 'Error reading source file.';
              end
              else if RecsRead > 0 then
              begin
                {$I-}
                BlockWrite(DestFile, Buffer, RecsRead);
                {$I+}
                Err := IOresult;
                if Err <> 0 then
                begin
                  CopyOK := False;
                  StatusText := 'Error writing destination file.';
                end;
              end;
            until (not CopyOK) or (RecsRead < BufRecs);
          end;
        end;
      end;
    end;
    if SourceOpen then
    begin
      {$I-}
      Close(SourceFile);
      {$I+}
      Err := IOresult;
      if Err <> 0 then
      begin
        CopyOK := False;
        StatusText := 'Error closing source file.';
      end;
    end;
    if DestOpen then
    begin
      {$I-}
      Close(DestFile);
      {$I+}
      Err := IOresult;
      if Err <> 0 then
      begin
        CopyOK := False;
        StatusText := 'Error closing destination file.';
      end;
    end;
    if CopyOK then
    begin
      LoadDirectory(DstPanel);
      for I := 1 to FileCount[DstPanel] do
        if Files[DstPanel, I] = Files[SrcPanel, Selected[SrcPanel]] then
          Selected[DstPanel] := I;
      EnsureVisible(DstPanel);
      DrawPanelHeader(DstPanel);
      DrawPanelFiles(DstPanel);
      StatusText := 'File copied to ' + DriveLetter(DriveNo[DstPanel]) + ':';
    end;
  end;
  SetStatus(StatusText);
end;

procedure DeleteSelected;
var
  P, OldIndex, Err: Integer;
  DeleteName: FileName;
  DeleteSpec: string[16];
  DeleteFile: file;
  Ch: Char;
begin
  if FileCount[Active] = 0 then
    SetStatus('No file selected in active panel.')
  else
  begin
    P := Active;
    OldIndex := Selected[P];
    DeleteName := Files[P, OldIndex];
    DeleteSpec := DriveLetter(DriveNo[P]) + ':' + DeleteName;
    AnsiGotoXY(1, ScreenRows - 1);
    Write(ESC, '[1;32;40m');
    Write('Delete file ', DeleteName, ' (Y/N)? ');
    ClrEol;
    Read(Kbd, Ch);
    Write(ESC, '[0m', ESC, '[37;40m');
    if (Ch = 'Y') or (Ch = 'y') then
    begin
      Assign(DeleteFile, DeleteSpec);
      {$I-}
      Erase(DeleteFile);
      {$I+}
      Err := IOresult;
      if Err <> 0 then
        StatusText := 'Cannot delete file.'
      else
      begin
        LoadDirectory(P);
        if FileCount[P] > 0 then
        begin
          if OldIndex > FileCount[P] then
            OldIndex := FileCount[P];
          Selected[P] := OldIndex;
          EnsureVisible(P);
        end;
        DrawPanelHeader(P);
        DrawPanelFiles(P);
        StatusText := 'Deleted: ' + DeleteName;
      end;
    end
    else
      StatusText := 'Delete cancelled.';
    SetStatus(StatusText);
  end;
end;

procedure DrawViewerPage(Name: FileName);
begin
  ClrScr;
  AnsiGotoXY(1, 1);
  Write(ESC, '[7m', 'File: ', Name);
  ClrEol;
  Write(ESC, '[0m', ESC, '[37;44m');
  AnsiGotoXY(1, ScreenRows - 1);
  Write(ESC, '[1;32;40m');
  Write('Any key: next page  Q or ESC: quit');
  ClrEol;
  Write(ESC, '[0m', ESC, '[37;40m');
  DrawCommandLine;
end;

procedure AdvanceViewerLine(var Row, Col: Integer;
  var StopView: Boolean; Name: FileName);
begin
  Row := Row + 1;
  Col := 1;
  if Row > ScreenRows - 2 then
  begin
    AnsiGotoXY(1, ScreenRows - 1);
    Write(ESC, '[1;32;40m');
    Write('Any key: next page  Q or ESC: quit');
    ClrEol;
    Read(Kbd, Key);
    Write(ESC, '[0m', ESC, '[37;40m');
    if (Key = 'q') or (Key = 'Q') or (Key = ESC) then
      StopView := True
    else
    begin
      DrawViewerPage(Name);
      Row := 2;
      Col := 1;
    end;
  end;
end;

procedure ShowSelected;
var
  P, I, Err, RecsRead, Code, Row, Col: Integer;
  Name: FileName;
  ViewSpec: string[16];
  ViewFile: file;
  ViewBuffer: array[0..127] of Byte;
  StopView, ReadError, LastCR, EOFSeen, FirstBlock: Boolean;
begin
  if FileCount[Active] = 0 then
    StatusText := 'No file selected in active panel.'
  else
  begin
    P := Active;
    Name := Files[P, Selected[P]];
    if (Length(Name) >= 4) and
      ((Copy(Name, Length(Name) - 3, 4) = '.COM') or
       (Copy(Name, Length(Name) - 3, 4) = '.CMD')) then
      StatusText := 'COM, CMD or tokenized files cannot be displayed.'
    else
    begin
      ViewSpec := DriveLetter(DriveNo[P]) + ':' + Name;
      Assign(ViewFile, ViewSpec);
      {$I-}
      Reset(ViewFile);
      {$I+}
      Err := IOresult;
      if Err <> 0 then
        StatusText := 'Cannot open file.'
      else
      begin
        StopView := False;
        ReadError := False;
        LastCR := False;
        EOFSeen := False;
        FirstBlock := True;
        Row := 2;
        Col := 1;
        repeat
          RecsRead := 0;
          {$I-}
          BlockRead(ViewFile, ViewBuffer, 1, RecsRead);
          {$I+}
          Err := IOresult;
          if Err <> 0 then
          begin
            ReadError := True;
            StopView := True;
          end
          else if RecsRead > 0 then
          begin
            if FirstBlock then
            begin
              FirstBlock := False;
              if (Length(Name) >= 4) and
                 (Copy(Name, Length(Name) - 3, 4) = '.BAS') and
                 (ViewBuffer[0] = 255) then
              begin
                StopView := True;
                StatusText := 'COM, CMD or tokenized files cannot be displayed.';
              end
              else
                DrawViewerPage(Name);
            end;
            if not StopView then
            begin
              for I := 0 to 127 do
              begin
                if not EOFSeen and not StopView then
                begin
                  Code := ViewBuffer[I];
                  if Code = 26 then
                    EOFSeen := True
                  else if Code = 13 then
                  begin
                    LastCR := True;
                    AdvanceViewerLine(Row, Col, StopView, Name);
                  end
                  else if Code = 10 then
                  begin
                    if not LastCR then
                      AdvanceViewerLine(Row, Col, StopView, Name);
                    LastCR := False;
                  end
                  else
                  begin
                    LastCR := False;
                    if Col > ScreenCols then
                      AdvanceViewerLine(Row, Col, StopView, Name);
                    if not StopView then
                    begin
                      AnsiGotoXY(Col, Row);
                      if (Code >= 32) and (Code <> 127) then
                        Write(Chr(Code))
                      else if Code = 9 then
                        Write(' ')
                      else
                        Write('.');
                      Col := Col + 1;
                    end;
                  end;
                end;
              end;
            end;
          end;
        until (RecsRead = 0) or EOFSeen or StopView;
        {$I-}
        Close(ViewFile);
        {$I+}
        Err := IOresult;
        if ReadError then
          StatusText := 'Error reading file.'
        else if Err <> 0 then
          StatusText := 'Error closing file.'
        else
        begin
          if not StopView then
          begin
            AnsiGotoXY(1, ScreenRows - 1);
            Write(ESC, '[1;32;40m');
            Write('End of file. Press any key to return...');
            ClrEol;
            Read(Kbd, Key);
            Write(ESC, '[0m', ESC, '[37;40m');
          end;
          if StatusText <> 'COM, CMD or tokenized files cannot be displayed.' then
            StatusText := 'View finished.';
        end;
      end;
    end;
  end;
end;

procedure PutFCBName(Offset: Integer; Name: FileName);
var
  I, BasePos, ExtPos: Integer;
  InExtension: Boolean;
begin
  for I := 1 to 11 do
    RenameFCB[Offset + I] := Ord(' ');
  BasePos := 1;
  ExtPos := 9;
  InExtension := False;
  for I := 1 to Length(Name) do
  begin
    if Name[I] = '.' then
      InExtension := True
    else if InExtension then
    begin
      RenameFCB[Offset + ExtPos] := Ord(Name[I]);
      ExtPos := ExtPos + 1;
    end
    else
    begin
      RenameFCB[Offset + BasePos] := Ord(Name[I]);
      BasePos := BasePos + 1;
    end;
  end;
end;

procedure RenameSelected;
var
  P, I, Err, BaseLen, ExtLen: Integer;
  NewName: FileName;
  Ch: Char;
  Cancelled, InExtension, ValidName: Boolean;
begin
  if FileCount[Active] = 0 then
    SetStatus('No file selected in active panel.')
  else
  begin
    P := Active;
    NewName := '';
    Cancelled := False;
    AnsiGotoXY(1, ScreenRows - 1);
    Write(ESC, '[1;32;40m');
    Write('New name 8.3, ESC cancels: ');
    ClrEol;
    Write(ESC, '[0m', ESC, '[37;40m');
    repeat
      Read(Kbd, Ch);
      if Ch = ESC then
        Cancelled := True
      else if Ch = #13 then
      begin
      end
      else if (Ch = #8) or (Ch = #127) then
      begin
        if Length(NewName) > 0 then
        begin
          NewName := Copy(NewName, 1, Length(NewName) - 1);
          Write(#8, ' ', #8);
        end;
      end
      else if Length(NewName) < 12 then
      begin
        if (Ch >= 'a') and (Ch <= 'z') then
          Ch := Chr(Ord(Ch) - Ord('a') + Ord('A'));
        NewName := NewName + Ch;
        Write(Ch);
      end;
    until (Ch = #13) or Cancelled;
    if Cancelled then
      StatusText := 'Rename cancelled.'
    else if Length(NewName) = 0 then
      StatusText := 'No new name entered.'
    else
    begin
      BaseLen := 0;
      ExtLen := 0;
      InExtension := False;
      ValidName := True;
      for I := 1 to Length(NewName) do
      begin
        Ch := NewName[I];
        if Ch = '.' then
        begin
          if InExtension or (BaseLen = 0) then
            ValidName := False;
          InExtension := True;
        end
        else
        begin
          if (Ch <= ' ') or (Ch = ':') or (Ch = '*') or
             (Ch = '?') or (Ch = ';') or (Ch = ',') or
             (Ch = '=') or (Ch = '[') or (Ch = ']') or
             (Ch = '<') or (Ch = '>') or (Ch = '/') or
             (Ch = '\') or (Ch = '|') then
            ValidName := False;
          if InExtension then
            ExtLen := ExtLen + 1
          else
            BaseLen := BaseLen + 1;
        end;
      end;
      if (BaseLen > 8) or (ExtLen > 3) then
        ValidName := False;
      if InExtension and (ExtLen = 0) then
        ValidName := False;
      if not ValidName then
        StatusText := 'Invalid file name (8.3).'
      else if NewName = Files[P, Selected[P]] then
        StatusText := 'The name is unchanged.'
      else
      begin
        for I := 0 to 35 do
          RenameFCB[I] := 0;
        RenameFCB[0] := DriveNo[P];
        RenameFCB[16] := DriveNo[P];
        PutFCBName(0, Files[P, Selected[P]]);
        PutFCBName(16, NewName);
        Err := Bdos(23, Addr(RenameFCB));
        if Err <> 0 then
          StatusText := 'Rename failed.'
        else
        begin
          LoadDirectory(P);
          for I := 1 to FileCount[P] do
            if Files[P, I] = NewName then
              Selected[P] := I;
          EnsureVisible(P);
          DrawPanelFiles(P);
          StatusText := 'Renamed to ' + NewName;
        end;
      end;
    end;
    SetStatus(StatusText);
  end;
end;

procedure ShowHelp;
begin
  Write(ESC, '[0m');
  NormVideo;
  ClrScr;
  WriteLn('===========================================================');
  WriteLn(ESC, '[1;32m', '               TWIN File Manager - HELP', ESC, '[0m');
  WriteLn('===========================================================');
  WriteLn;
  WriteLn('                 (c) 2026, Ralf Kammel');
  WriteLn;
  if CPM3 then
    WriteLn('           Ported to CP/M 3.0 for the Z80-MBC2')
  else if QPM then
    WriteLn('           Ported to QP/M 2.71 for the Z80-MBC2')
  else
    WriteLn('           Ported to CP/M 2.2 for the Z80-MBC2');
  WriteLn('                   Running Z80 mode');
  WriteLn;
  WriteLn('                 by X-Lent Electronics');
  WriteLn('                      Version v2.1');
  WriteLn;
  WriteLn(ESC, '[1m', 'Command line options:', ESC, '[0m');
  WriteLn('  /S            Terminal setup: choose Columns (80..132)');
  WriteLn('                and Rows (15..60). Default is 90x40.');
  WriteLn;
  WriteLn(ESC, '[1m', 'Navigation & Commands:', ESC, '[0m');
  WriteLn('  Up / Down     Arrows move file selection bar');
  WriteLn('  Left / Right  Arrows switch active panel (Left / Right)');
  WriteLn('  C             Copy selected file to the other panel');
  WriteLn('  D             Delete selected file');
  WriteLn('  R             Rename selected file (8.3 format)');
  WriteLn('  S             Show contents of Text or ASCII files');
  WriteLn('                COM, CMD or tokenized files not supported');
  if CPM3 then
    WriteLn('  L             Log / Change drive (A-P) for active panel')
  else
    WriteLn('  L             Log / Change drive (A-H) for active panel');
  WriteLn('  H             Show this help screen');
  WriteLn('  Q             Quit TWIN and return to CP/M');
  WriteLn;
  WriteLn('===========================================================');
  AnsiGotoXY(1, ScreenRows - 1);
  Write(ESC, '[1;32;40m');
  Write('Press any key to return to TWIN...');
  ClrEol;
  Read(Kbd, Key);
  Write(ESC, '[0m', ESC, '[37;40m');
  StatusText := 'Help closed.';
end;
