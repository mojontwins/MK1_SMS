'' cpcmap2sms.bas - expand MK1 (ZX/CPC) 15x10 rooms to AGNES/SMS 16x12 rooms
'' MK1_SMS tools.
''
'' Each room gets:
''   * a copy of its top row above it and a copy of its bottom row below it
''     (rooms above/below get the same treatment, so vertical openings match);
''   * one extra column, inserted at a column index C: the new column is a
''     copy of column C-1 (so tiles at x >= C move one to the right).
''     C is the preferred column (-prefer, default 12: where the NES maps had
''     the column the ZX/CPC versions dropped) unless that splits a declared
''     pair; then the column whose copy best continues runs. It can be forced
''     per room with -cols.
'' Enemy and hotspot files (.ene, ponedor format) are transformed the same
'' way: y' = y + 1, x' = x + (x >= C). A header with the chosen columns lets
'' game code move hand-written coordinates with the same rule.
''
'' usage: cpcmap2sms in.map out.map map_w map_h [options]
''   -ene in.ene out.ene     transform an enemies/hotspots file (repeatable)
''   -cols file.txt          forced columns: lines "room column" (# comments)
''   -pair a b               tile a followed by tile b is one object: never
''                           insert between them (repeatable; tile numbers as
''                           stored in the .map)
''   -prefer C               preferred column when scores tie (default 12)
''   -h out.h prefix         write #define <PREFIX>_XCOL_<room> C, and the
''                           macro <PREFIX>_XT(room, x)
''
'' Build: fbc cpcmap2sms.bas

Const SW = 15, SH = 10, NW = 16, NH = 12

Dim Shared As UByte inmap(), outmap()
Dim Shared As Integer mapw, maph, rooms
Dim Shared As Integer xcol(1023), forced(1023)
Dim Shared As Integer pa(63), pb(63), npairs, prefer = 12

Function cell(r As Integer, x As Integer, y As Integer) As Integer
	Return inmap(r * SW * SH + y * SW + x)
End Function

Sub usage()
	Print "cpcmap2sms - MK1 15x10 rooms -> AGNES/SMS 16x12 rooms (MK1_SMS)"
	Print "usage: cpcmap2sms in.map out.map map_w map_h [-ene in.ene out.ene]... [-cols f.txt]"
	Print "                  [-pair a b]... [-prefer C] [-h out.h prefix] [-base0]"
	Print "  -base0  write tile numbers from 0 (the input is Mappy-style, from 1), as Aportador does"
	End 1
End Sub

'' ------------------------------------------------------------ arguments
Dim As String fin = Command(1), fout = Command(2), hfile, hprefix, colsfile
Dim As String enein(15), eneout(15)
Dim As Integer nene, i, r, x, y, a, base0
If Len(Command(4)) = 0 Then usage()
mapw = Val(Command(3)) : maph = Val(Command(4)) : rooms = mapw * maph
a = 5
Do While Len(Command(a))
	Select Case LCase(Command(a))
	Case "-ene" : enein(nene) = Command(a + 1) : eneout(nene) = Command(a + 2) : nene += 1 : a += 2
	Case "-cols" : colsfile = Command(a + 1) : a += 1
	Case "-pair" : pa(npairs) = Val(Command(a + 1)) : pb(npairs) = Val(Command(a + 2)) : npairs += 1 : a += 2
	Case "-prefer" : prefer = Val(Command(a + 1)) : a += 1
	Case "-h" : hfile = Command(a + 1) : hprefix = Command(a + 2) : a += 2
	Case "-base0" : base0 = -1
	Case Else : usage()
	End Select
	a += 1
Loop

'' ------------------------------------------------------------ load map
Dim f As Integer = FreeFile
If Open(fin For Binary Access Read As #f) Then Print "Fatal: can't open "; fin : End 1
If Lof(f) <> rooms * SW * SH Then
	Print "Fatal: "; fin; " is"; Lof(f); " bytes, expected"; rooms * SW * SH; " ("; mapw; "x"; maph; " rooms of 15x10)"
	End 1
End If
ReDim inmap(rooms * SW * SH - 1)
Get #f, , inmap()
Close #f

'' forced columns
For r = 0 To rooms - 1 : forced(r) = -1 : Next
If Len(colsfile) Then
	f = FreeFile
	If Open(colsfile For Input As #f) Then Print "Fatal: can't open "; colsfile : End 1
	Dim ln As String
	Do Until EOF(f)
		Line Input #f, ln
		ln = Trim(ln)
		If Len(ln) = 0 OrElse Left(ln, 1) = "#" Then Continue Do
		Dim sp As Integer = InStr(ln, " ")
		If sp Then forced(Val(Left(ln, sp - 1))) = Val(Mid(ln, sp + 1))
	Loop
	Close #f
End If

'' ------------------------------------------------------------ choose columns
'' Inserting at C (1..14) copies column C-1 into the gap. A row is "safe"
'' when columns C-1 and C hold the same tile (the run just gets longer);
'' a row is "broken" when (C-1, C) is a declared pair.
For r = 0 To rooms - 1
	Dim As Integer best = prefer, bestscore = -999, c, sc
	For c = 1 To SW - 1
		sc = 0
		For y = 0 To SH - 1
			Dim As Integer l = cell(r, c - 1, y), rr = cell(r, c, y)
			If l = rr Then sc += 2
			For i = 0 To npairs - 1
				If l = pa(i) AndAlso rr = pb(i) Then sc -= 100
			Next
		Next
		If c = prefer AndAlso sc > -100 Then sc += 1000   '' the preferred column wins unless it splits a pair
		If sc > bestscore Then bestscore = sc : best = c
	Next
	If forced(r) >= 1 AndAlso forced(r) <= SW - 1 Then best = forced(r)
	xcol(r) = best
Next

'' ------------------------------------------------------------ build map
ReDim outmap(rooms * NW * NH - 1)
For r = 0 To rooms - 1
	For y = 0 To NH - 1
		Dim sy As Integer = y - 1
		If sy < 0 Then sy = 0
		If sy > SH - 1 Then sy = SH - 1
		For x = 0 To NW - 1
			Dim sx As Integer = x
			If x >= xcol(r) Then sx = x - 1
			outmap(r * NW * NH + y * NW + x) = cell(r, sx, sy)
		Next
	Next
Next
If base0 Then
	For i = 0 To UBound(outmap) : If outmap(i) Then outmap(i) -= 1
	Next
End If
Kill fout
f = FreeFile
Open fout For Binary Access Write As #f
Put #f, , outmap()
Close #f

'' ------------------------------------------------------------ enemies / hotspots
Function tx(r As Integer, x As Integer) As Integer
	If x >= xcol(r) Then Return x + 1 Else Return x
End Function

For i = 0 To nene - 1
	f = FreeFile
	If Open(enein(i) For Binary Access Read As #f) Then Print "Fatal: can't open "; enein(i) : End 1
	Dim As Integer n = Lof(f)
	Dim e(n - 1) As UByte
	Get #f, , e()
	Close #f
	Dim As Integer ew = e(256), eh = e(257), ne = e(260), p = 261
	If ew * eh <> rooms Then Print "Fatal: "; enein(i); " is for"; ew; "x"; eh; " rooms" : End 1
	e(258) = NW : e(259) = NH
	For r = 0 To rooms - 1
		For a = 0 To ne - 1
			If e(p) Then
				e(p + 1) = tx(r, e(p + 1)) : e(p + 2) += 1
				e(p + 3) = tx(r, e(p + 3)) : e(p + 4) += 1
			End If
			p += 8
		Next
	Next
	For r = 0 To rooms - 1
		If e(p + 2) Then e(p) = tx(r, e(p)) : e(p + 1) += 1
		p += 3
	Next
	Kill eneout(i)
	f = FreeFile
	Open eneout(i) For Binary Access Write As #f
	Put #f, , e()
	Close #f
Next

'' ------------------------------------------------------------ header
If Len(hfile) Then
	f = FreeFile
	Kill hfile
	Open hfile For Output As #f
	Print #f, "// Generated by cpcmap2sms from "; fin
	Print #f, "// Rooms were expanded from 15x10 to 16x12: a copy of the top row above,"
	Print #f, "// a copy of the bottom row below (y' = y + 1), and a column inserted at"
	Print #f, "// <PREFIX>_XCOL_<room> (x' = x + 1 for x >= that column)."
	Print #f, ""
	For r = 0 To rooms - 1
		Print #f, "#define " & UCase(hprefix) & "_XCOL_" & LTrim(Str(r)) & " " & LTrim(Str(xcol(r)))
	Next
	Print #f, ""
	Print #f, "// Transform CPC tile coordinates (room must be a constant)"
	Print #f, "#define "; UCase(hprefix); "_XT(room, x) ((x) + ((x) >= "; UCase(hprefix); "_XCOL_ ## room ? 1 : 0))"
	Print #f, "#define "; UCase(hprefix); "_YT(y) ((y) + 1)"
	Close #f
End If

Print "cpcmap2sms: "; rooms; " rooms -> "; fout; ". Columns:";
For r = 0 To rooms - 1 : Print " "; xcol(r); : Next
Print
End 0
