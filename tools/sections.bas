' sections.bas - MK1_SMS scroll sections
' Copyleft 2026 The Mojon Twins
'
' sections in=sections.txt maps=data/maps.txt out=assets/sections.h
'
' sections.txt paints each map's room grid with letters: rooms with the same
' letter form one scroll section, which must be a straight run of rooms (a
' row: horizontal; a column: vertical). "." or a letter used once: a room on
' its own (flick-screen). Blocks start with "map <file>", <file> as in
' maps.txt (path and letter case ignored). "#" lines are comments.
'
' maps.txt gives each map's size and its prefix (file,w,h,...,prefix=NAME).
' Output, for each map in sections.txt:
'   const unsigned char NAME_sec_room [w * h];  section of each room
'   const unsigned char NAME_sec_info [];       first room, length, axis
'                                               (0 vertical, 1 horizontal)
'                                               for each section

#include "cmdlineparser.bi"

Const MAXMAPS = 32
Const MAXROOMS = 256

Type MapDef
	fileName As String
	prefix As String
	w As Integer
	h As Integer
End Type

Dim Shared maps (MAXMAPS) As MapDef
Dim Shared nMaps As Integer

Sub fail (msg As String)
	Print "sections: " & msg
	End 1
End Sub

Function baseName (s As String) As String
	Dim As Integer i
	Dim As String r = s
	For i = Len (r) To 1 Step -1
		If Mid (r, i, 1) = "/" Or Mid (r, i, 1) = "\" Then Return LCase (Mid (r, i + 1))
	Next i
	Return LCase (r)
End Function

Function csvField (s As String, n As Integer) As String
	' n-th comma separated csvField (0 based)
	Dim As Integer i, k = 0, st = 1
	For i = 1 To Len (s) + 1
		If i > Len (s) OrElse Mid (s, i, 1) = "," Then
			If k = n Then Return Trim (Mid (s, st, i - st))
			k += 1: st = i + 1
		End If
	Next i
	Return ""
End Function

Sub readMaps (fn As String)
	Dim As Integer f = FreeFile, i
	Dim As String l, p
	If Open (fn For Input As #f) Then fail "can't open " & fn
	While Not Eof (f)
		Line Input #f, l
		l = Trim (l)
		If l = "" OrElse Left (l, 1) = "#" Then Continue While
		maps (nMaps).fileName = baseName (csvField (l, 0))
		maps (nMaps).w = Val (csvField (l, 1))
		maps (nMaps).h = Val (csvField (l, 2))
		maps (nMaps).prefix = ""
		i = 3
		Do
			p = csvField (l, i)
			If p = "" Then Exit Do
			If LCase (Left (p, 7)) = "prefix=" Then maps (nMaps).prefix = Mid (p, 8)
			i += 1
		Loop
		If maps (nMaps).prefix = "" Then fail fn & ": no prefix= for " & maps (nMaps).fileName
		nMaps += 1
	Wend
	Close #f
End Sub

' One map's grid -> its two arrays
Sub emitMap (fo As Integer, m As Integer, grid () As String, mapLine As Integer)
	Dim As Integer w = maps (m).w, h = maps (m).h
	Dim As Integer x, y, i, n, x0, y0, x1, y1, cnt, nsec
	Dim As String c, letters
	Dim As Integer secOf (MAXROOMS), secFirst (MAXROOMS), secLen (MAXROOMS), secAxis (MAXROOMS)

	For i = 0 To w * h - 1: secOf (i) = -1: Next i
	nsec = 0

	' Lettered sections
	For y = 0 To h - 1
		For x = 0 To w - 1
			c = Mid (grid (y), x + 1, 1)
			If c = "." OrElse secOf (y * w + x) >= 0 Then Continue For
			' Bounding box and count of this letter
			x0 = w: y0 = h: x1 = -1: y1 = -1: cnt = 0
			For i = 0 To w * h - 1
				If Mid (grid (i \ w), (i Mod w) + 1, 1) = c Then
					cnt += 1
					If (i Mod w) < x0 Then x0 = i Mod w
					If (i Mod w) > x1 Then x1 = i Mod w
					If (i \ w) < y0 Then y0 = i \ w
					If (i \ w) > y1 Then y1 = i \ w
				End If
			Next i
			If x0 <> x1 AndAlso y0 <> y1 Then
				fail maps (m).fileName & ": section " & c & " is not a straight line of rooms (line " & mapLine & ")"
			End If
			If cnt <> (x1 - x0 + 1) * (y1 - y0 + 1) Then
				fail maps (m).fileName & ": section " & c & " has a gap (line " & mapLine & ")"
			End If
			secFirst (nsec) = y0 * w + x0
			secLen (nsec) = cnt
			secAxis (nsec) = IIf (x0 <> x1, 1, 0)
			For i = 0 To w * h - 1
				If Mid (grid (i \ w), (i Mod w) + 1, 1) = c Then secOf (i) = nsec
			Next i
			nsec += 1
		Next x
	Next y

	' "." rooms: a section each
	For i = 0 To w * h - 1
		If secOf (i) < 0 Then
			secOf (i) = nsec
			secFirst (nsec) = i: secLen (nsec) = 1: secAxis (nsec) = 0
			nsec += 1
		End If
	Next i
	If nsec > 255 Then fail maps (m).fileName & ": too many sections"

	Print #fo, "// " & maps (m).fileName & " (" & w & " x " & h & " rooms, " & nsec & " sections)"
	Print #fo, "const unsigned char " & maps (m).prefix & "_sec_room [] = {"
	For y = 0 To h - 1
		Print #fo, Chr (9);
		For x = 0 To w - 1
			Print #fo, Str (secOf (y * w + x));
			If y < h - 1 OrElse x < w - 1 Then Print #fo, ", ";
		Next x
		Print #fo, ""
	Next y
	Print #fo, "};"
	Print #fo, "const unsigned char " & maps (m).prefix & "_sec_info [] = {"
	Print #fo, Chr (9) & "// first room, rooms, axis (0 vertical, 1 horizontal)"
	For i = 0 To nsec - 1
		Print #fo, Chr (9) & secFirst (i) & ", " & secLen (i) & ", " & secAxis (i);
		If i < nsec - 1 Then Print #fo, ",";
		Print #fo, ""
	Next i
	Print #fo, "};"
	Print #fo, ""
End Sub

Dim As Integer f, fo, m, nl, lineNo, mapLine, i
Dim As String l, inFn, outFn
Dim As String grid (MAXROOMS)
Dim As Integer done (MAXMAPS)

sclpParseAttrs
inFn = sclpGetValue ("in"): outFn = sclpGetValue ("out")
If inFn = "" OrElse outFn = "" OrElse sclpGetValue ("maps") = "" Then
	Print "usage: sections in=sections.txt maps=maps.txt out=sections.h"
	End 1
End If
readMaps sclpGetValue ("maps")

f = FreeFile
If Open (inFn For Input As #f) Then fail "can't open " & inFn
fo = FreeFile
If Open (outFn For Output As #fo) Then fail "can't write " & outFn
Print #fo, "// Generated by sections.bas from " & baseName (inFn) & ". Don't edit."
Print #fo, ""

Dim As String lines_ (4096)
Dim As Integer nLines = 0
While Not Eof (f)
	Line Input #f, lines_ (nLines)
	nLines += 1
Wend
lines_ (nLines) = "map": nLines += 1		' closes the last block

m = -1: nl = 0
For lineNo = 1 To nLines
	l = Trim (lines_ (lineNo - 1))
	If l = "" OrElse Left (l, 1) = "#" Then Continue For
	If LCase (Left (l, 4)) = "map " OrElse LCase (l) = "map" Then
		' Close the previous block
		If m >= 0 Then
			If nl <> maps (m).h Then fail maps (m).fileName & ": " & nl & " rows, the map has " & maps (m).h & " (line " & mapLine & ")"
			emitMap fo, m, grid (), mapLine
			done (m) = 1
		End If
		If LCase (l) = "map" Then Exit For
		m = -1
		For i = 0 To nMaps - 1
			If maps (i).fileName = baseName (Trim (Mid (l, 5))) Then m = i
		Next i
		If m < 0 Then fail "line " & lineNo & ": " & Trim (Mid (l, 5)) & " is not in the maps list"
		If done (m) Then fail "line " & lineNo & ": " & maps (m).fileName & " twice"
		nl = 0: mapLine = lineNo
	Else
		If m < 0 Then fail "line " & lineNo & ": rows before any ""map"" line"
		If Len (l) <> maps (m).w Then fail "line " & lineNo & ": " & Len (l) & " rooms, " & maps (m).fileName & " is " & maps (m).w & " wide"
		If nl >= maps (m).h Then fail "line " & lineNo & ": " & maps (m).fileName & " is " & maps (m).h & " rooms tall"
		grid (nl) = l: nl += 1
	End If
Next lineNo
Close #f
Close #fo

For i = 0 To nMaps - 1
	If done (i) = 0 Then Print "sections: note: " & maps (i).fileName & " has no sections (all flick-screen)"
Next i
