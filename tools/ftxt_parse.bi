'' ftxt_parse.bi - FamiTracker text export parser, shared by ftxt2vgm and ftxt2dmf.
'' Reads one TRACK of a "File > Export text" file (FamiTracker 0.4.x): macros,
'' 2A03 instruments, orders and patterns. load_text (file, track).
''   Cell.note: 0 none, -1 cut (---), -2 release (===), else 1 + semitone (C-0 = 1);
''              on the noise channel 1 + the noise index (0..F).
#pragma once

Const MAXMAC = 128, MAXINS = 64, MAXPAT = 256, MAXORD = 256, MAXROW = 256
Const SN_CLOCK = 3579545

Type Macro
	used As Integer
	ln As Integer
	lp As Integer
	rel As Integer
	setting As Integer
	v(255) As Integer
End Type

Type InstDef
	used As Integer
	m(4) As Integer        '' macro ids per type (vol, arp, pitch, hipitch, duty), -1 none
	nm As String
End Type

Type Cell
	note As Integer        '' 0 none, -1 cut, -2 release, else 1+semitone index (C-0 = 1)
	ins As Integer         '' -1 none
	vol As Integer         '' -1 none
	nfx As Integer
	fx(3) As Integer       '' effect letter (ASCII)
	fp(3) As Integer       '' parameter
End Type

Type Track
	nm As String
	plen As Integer
	speed As Integer
	tempo As Integer
	nord As Integer
	ord(MAXORD - 1, 4) As Integer
End Type

Dim Shared mac(4, MAXMAC - 1) As Macro
Dim Shared ins(MAXINS - 1) As InstDef
Dim Shared trk As Track
Dim Shared pat(4, MAXPAT - 1) As Cell Ptr     '' [chan, pattern] -> array of MAXROW cells
Dim Shared machine As Integer, framerate As Integer, expansion As Integer
Dim Shared unsupported(255) As Integer
Dim Shared visited() As Byte

'' ---------------------------------------------------------------- text helpers
Function hexv(s As String) As Integer
	Dim v As Integer = 0, c As Integer
	For i As Integer = 1 To Len(s)
		c = Asc(UCase(Mid(s, i, 1)))
		If c >= 48 AndAlso c <= 57 Then
			v = v * 16 + c - 48
		ElseIf c >= 65 AndAlso c <= 70 Then
			v = v * 16 + c - 55
		Else
			Return -1
		End If
	Next
	Return v
End Function

'' split on whitespace
Function words(s As String, w() As String) As Integer
	Dim n As Integer = 0, i As Integer = 1, l As Integer = Len(s), st As Integer
	ReDim w(63)
	Do While i <= l
		Do While i <= l AndAlso (Mid(s, i, 1) = " " OrElse Mid(s, i, 1) = Chr(9)) : i += 1 : Loop
		If i > l Then Exit Do
		st = i
		If Mid(s, i, 1) = """" Then
			i += 1
			Do While i <= l AndAlso Mid(s, i, 1) <> """" : i += 1 : Loop
			w(n) = Mid(s, st + 1, i - st - 1) : i += 1
		Else
			Do While i <= l AndAlso Mid(s, i, 1) <> " " AndAlso Mid(s, i, 1) <> Chr(9) : i += 1 : Loop
			w(n) = Mid(s, st, i - st)
		End If
		n += 1
		If n > 63 Then Exit Do
	Loop
	Return n
End Function

Function parse_note(s As String, chn As Integer) As Integer
	If Left(s, 1) = "." Then Return 0
	If s = "---" Then Return -1
	If s = "===" Then Return -2
	If chn = 3 Then
		'' noise: "X-#", X = 0..F
		Dim v As Integer = hexv(Left(s, 1))
		If v < 0 Then Return 0
		Return 1 + v
	End If
	Dim nn As Integer
	Select Case Left(s, 1)
	Case "C" : nn = 0
	Case "D" : nn = 2
	Case "E" : nn = 4
	Case "F" : nn = 5
	Case "G" : nn = 7
	Case "A" : nn = 9
	Case "B" : nn = 11
	Case Else : Return 0
	End Select
	If Mid(s, 2, 1) = "#" Then nn += 1
	Return 1 + nn + 12 * Val(Mid(s, 3, 1))
End Function

'' ---------------------------------------------------------------- loading
Dim Shared trknames(63) As String, ntracks As Integer

Sub load_text(fn As String, want As Integer)
	Dim f As Integer = FreeFile, ln As String, w() As String, n As Integer
	Dim cur_trk As Integer = -1, cur_pat As Integer = -1, ncols(4) As Integer
	If Open(fn For Input As #f) Then Print "Fatal: can't open "; fn : End 1
	For t As Integer = 0 To 4
		For m As Integer = 0 To MAXMAC - 1 : mac(t, m).used = 0 : Next
	Next
	For i As Integer = 0 To MAXINS - 1 : ins(i).used = 0 : Next
	Do Until EOF(f)
		Line Input #f, ln
		n = words(ln, w())
		If n = 0 Then Continue Do
		Select Case w(0)
		Case "MACHINE" : machine = Val(w(1))
		Case "FRAMERATE" : framerate = Val(w(1))
		Case "EXPANSION" : expansion = Val(w(1))
		Case "MACRO"
			'' MACRO type id loop release setting : values
			Dim As Integer ty = Val(w(1)), id = Val(w(2))
			If ty >= 0 AndAlso ty <= 4 AndAlso id >= 0 AndAlso id < MAXMAC Then
				With mac(ty, id)
					.used = -1 : .lp = Val(w(3)) : .rel = Val(w(4)) : .setting = Val(w(5))
					.ln = 0
					For k As Integer = 7 To n - 1
						If .ln < 256 Then .v(.ln) = Val(w(k)) : .ln += 1
					Next
				End With
			End If
		Case "INST2A03"
			'' INST2A03 id vol arp pitch hipitch duty "name"
			Dim id As Integer = Val(w(1))
			If id >= 0 AndAlso id < MAXINS Then
				With ins(id)
					.used = -1
					For k As Integer = 0 To 4 : .m(k) = Val(w(2 + k)) : Next
					If n > 7 Then .nm = w(7)
				End With
			End If
		Case "INSTVRC6", "INSTVRC7", "INSTFDS", "INSTN163", "INSTS5B"
			'' expansion instruments: ignored
		Case "TRACK"
			cur_trk += 1
			If cur_trk < 64 Then trknames(cur_trk) = w(4)
			ntracks = cur_trk + 1
			If cur_trk = want Then
				trk.plen = Val(w(1)) : trk.speed = Val(w(2)) : trk.tempo = Val(w(3)) : trk.nm = w(4)
				trk.nord = 0
			End If
			cur_pat = -1
		Case "ORDER"
			If cur_trk = want AndAlso trk.nord < MAXORD Then
				For c As Integer = 0 To 4
					If 3 + c < n Then trk.ord(trk.nord, c) = hexv(w(3 + c)) Else trk.ord(trk.nord, c) = 0
				Next
				trk.nord += 1
			End If
		Case "PATTERN"
			cur_pat = hexv(w(1))
			If cur_trk = want AndAlso cur_pat >= 0 AndAlso cur_pat < MAXPAT Then
				For c As Integer = 0 To 4
					If pat(c, cur_pat) = 0 Then pat(c, cur_pat) = CAllocate(MAXROW, SizeOf(Cell))
				Next
			End If
		Case "ROW"
			If cur_trk = want AndAlso cur_pat >= 0 AndAlso cur_pat < MAXPAT Then
				Dim row As Integer = hexv(w(1))
				If row >= 0 AndAlso row < MAXROW Then
					'' fields after "ROW rr" are separated by ':'
					Dim rest As String = Mid(ln, InStr(ln, Chr(58)) + 1)
					Dim c As Integer = 0, p As Integer
					Do While c < 5 AndAlso Len(rest)
						p = InStr(rest, Chr(58))
						Dim cellt As String
						If p Then cellt = Left(rest, p - 1) : rest = Mid(rest, p + 1) Else cellt = rest : rest = ""
						Dim cw() As String, cn As Integer = words(cellt, cw())
						Dim ce As Cell Ptr = @(pat(c, cur_pat)[row])
						If cn >= 3 Then
							ce->note = parse_note(cw(0), c)
							ce->ins = hexv(cw(1))
							ce->vol = hexv(cw(2))
							ce->nfx = 0
							For k As Integer = 3 To cn - 1
								If Left(cw(k), 1) <> "." AndAlso ce->nfx < 4 Then
									ce->fx(ce->nfx) = Asc(cw(k))
									ce->fp(ce->nfx) = hexv(Mid(cw(k), 2))
									ce->nfx += 1
								End If
							Next
						End If
						c += 1
					Loop
				End If
			End If
		End Select
	Loop
	Close #f
End Sub

