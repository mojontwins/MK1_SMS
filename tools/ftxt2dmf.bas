'' ftxt2dmf.bas - FamiTracker text export -> DefleMask module (.dmf), Sega Master System
'' MK1_SMS tools.
''
'' Turns the NES songs into DefleMask SMS modules the musician can open and
'' edit in DefleMask (1.0 or legacy) or Furnace, and export as VGM for the
'' game (vgm2psg). It is a translation of the module, not a recording: the
'' patterns, orders, instruments and most effects stay editable.
''
'' Input: the "File > Export text" file of FamiTracker 0.4.x (ogt/music.txt).
'' Output: one .dmf per track (DefleMask format 24 = 0x18, zlib "stored").
''
'' Channels: pulse 1 -> Square 1, pulse 2 -> Square 2, triangle -> Square 3,
'' noise -> Noise. DPCM and expansion chips are dropped.
''
'' What is translated, and how:
''  * Orders, patterns (same length), speed. FamiTracker's tempo becomes
''    DefleMask's custom clock: Hz = tempo * 2 / 5 (tempo 150 = 60 Hz).
''  * Notes. Notes below A-2 can't sound on the SN76489 (its lowest is
''    ~109 Hz); they are raised by octaves, and counted in the report.
''    Noise notes 0-F become C (low), C# or D (high): the SN's three
''    noise rates. Each song starts its noise channel with 20 01 (white
''    noise, fixed rates).
''  * Volume column 0-F, instrument column, note cut (---), release (=== -> off).
''  * Instruments: volume macro (0-15, loop), arpeggio macro (absolute,
''    relative -> absolute, fixed), duty macro on instruments the noise
''    channel uses (FamiTracker duty 0 = white noise, 1 = periodic).
''    Lost: pitch and hi-pitch macros, release points (reported).
''  * Effects: 0xy arp, 1xx/2xx/3xx porta, 4xy vibrato, Axy volume slide,
''    Bxx jump, Dxx break, Fxx speed (below 20), Pxx fine pitch -> E5xx,
''    Qxy/Rxy note slide -> E1xy/E2xy, Gxx delay -> EDxx, Sxx cut -> ECxx,
''    Vxx on the noise channel -> 20 0y. Others are dropped and counted.
''
'' usage: ftxt2dmf music.txt out.dmf [-t N | -all] [-author "name"]
''
'' Build: fbc ftxt2dmf.bas

#include once "ftxt_parse.bi"

Const SN_LOWEST_SEMI = 2 * 12 + 9	'' A-2: the lowest note the SN76489 plays (3.58 MHz)

Dim Shared buf() As UByte, blen As Integer
Dim Shared dropped(255) As Integer, raised As Integer, lostpitch As String, lostrel As Integer

Sub b1 (ByVal v As Integer)
	If blen > UBound(buf) Then ReDim Preserve buf(UBound(buf) * 2 + 1)
	buf(blen) = v And 255 : blen += 1
End Sub
Sub b2 (ByVal v As Integer)
	b1 v : b1 v Shr 8
End Sub
Sub b4 (ByVal v As Integer)
	b1 v : b1 v Shr 8 : b1 v Shr 16 : b1 v Shr 24
End Sub
Sub bstr (s As String)
	Dim As Integer i, l = Len(s)
	If l > 255 Then l = 255
	b1 l
	For i = 1 To l : b1 Asc(Mid(s, i, 1)) : Next
End Sub

'' zlib stream with "stored" (uncompressed) deflate blocks: no library needed
Sub write_zlib (fname As String)
	Dim As Integer f = FreeFile, p = 0, n, i
	Dim As ULong a = 1, bb = 0
	Dim z() As UByte, zl As Integer
	ReDim z(blen + (blen \ 65535 + 1) * 5 + 16)
	z(0) = &h78 : z(1) = &h01 : zl = 2
	Do
		n = blen - p : If n > 65535 Then n = 65535
		z(zl) = IIf(p + n >= blen, 1, 0) : zl += 1
		z(zl) = n And 255 : z(zl + 1) = n Shr 8
		z(zl + 2) = (Not n) And 255 : z(zl + 3) = ((Not n) Shr 8) And 255 : zl += 4
		For i = 0 To n - 1 : z(zl) = buf(p + i) : zl += 1 : Next
		p += n
	Loop While p < blen
	For i = 0 To blen - 1
		a = (a + buf(i)) Mod 65521 : bb = (bb + a) Mod 65521
	Next
	a = (bb Shl 16) Or a
	z(zl) = (a Shr 24) And 255 : z(zl + 1) = (a Shr 16) And 255 : z(zl + 2) = (a Shr 8) And 255 : z(zl + 3) = a And 255 : zl += 4
	If Open (fname For Binary Access Write As #f) Then Print "Fatal: can't write " & fname : End 1
	Put #f, 1, z(0), zl
	Close #f
End Sub

'' FamiTracker note (1 + semitone from C-0) -> DMF note / octave
Sub dmf_note (ByVal n As Integer, ByRef dn As Integer, ByRef dock As Integer)
	Dim As Integer s = (n - 1) Mod 12, o = (n - 1) \ 12
	If s = 0 Then dn = 12 : dock = o - 1 Else dn = s : dock = o
End Sub

Function map_fx (ByVal c As Integer, ByVal letter As Integer, ByVal v As Integer, ByRef code As Integer, ByRef value As Integer) As Integer
	value = v
	Select Case Chr(letter)
	Case "0" : code = &h00
	Case "1" : code = &h01
	Case "2" : code = &h02
	Case "3" : code = &h03
	Case "4" : code = &h04
	Case "A" : code = &h0A
	Case "B" : code = &h0B
	Case "D" : code = &h0D
	Case "F"
		If v >= &h20 Then dropped(letter) += 1 : Return 0	'' tempo: no per-row equivalent
		code = &h0F
	Case "P" : code = &hE5
	Case "Q" : code = &hE1
	Case "R" : code = &hE2
	Case "G" : code = &hED
	Case "S" : code = &hEC
	Case "V"
		If c <> 3 Then dropped(letter) += 1 : Return 0
		code = &h20 : value = IIf(v And 1, 0, 1)		'' FT 1 = periodic; DMF y 1 = white
	Case Else
		dropped(letter) += 1 : Return 0
	End Select
	Return -1
End Function

Sub put_macro_vals (ByVal ty As Integer, ByVal id As Integer, ByVal kind As Integer)
	'' kind: 0 volume, 1 arpeggio, 2 duty for noise
	If id < 0 OrElse id >= MAXMAC OrElse mac(ty, id).used = 0 Then
		b1 0					'' empty macro
		If kind = 1 Then b1 0	'' arpeggio mode
		Exit Sub
	End If
	Dim As Integer i, l = mac(ty, id).ln, acc = 0
	If l > 127 Then l = 127
	If mac(ty, id).rel >= 0 Then lostrel += 1
	b1 l
	For i = 0 To l - 1
		Select Case kind
		Case 0 : b4 mac(ty, id).v(i)
		Case 1
			Select Case mac(ty, id).setting
			Case 1 : b4 mac(ty, id).v(i)						'' fixed: note number
			Case 2 : acc += mac(ty, id).v(i) : b4 acc + 12		'' relative -> absolute
			Case Else : b4 mac(ty, id).v(i) + 12				'' absolute (offset 12 in .dmf)
			End Select
		Case 2 : b4 IIf(mac(ty, id).v(i) And 1, 0, 1)
		End Select
	Next
	If l > 0 Then b1 IIf(mac(ty, id).lp < 0 OrElse mac(ty, id).lp >= l, 255, mac(ty, id).lp)
	If kind = 1 Then b1 IIf(mac(ty, id).setting = 1, 1, 0)
End Sub

Sub convert (src As String, outf As String, ByVal t As Integer, author As String)
	Dim As Integer c, o, r, k, i, ncols(3), used_noise(MAXINS - 1), hz, p, code, value, nfx
	Dim As Integer dn, dock, n
	blen = 0 : ReDim buf(65535)
	For i = 0 To 255 : dropped(i) = 0 : Next
	raised = 0 : lostpitch = "" : lostrel = 0
	For c = 0 To 4
		For i = 0 To MAXPAT - 1
			If pat(c, i) Then Deallocate pat(c, i) : pat(c, i) = 0
		Next
	Next
	load_text (src, t)
	If trk.nord = 0 Then Print "Fatal: track " & t & " not found" : End 1
	If trk.nord > 127 Then Print "Warning: only the first 127 orders fit in a .dmf" : trk.nord = 127

	'' effect columns, and which instruments play on the noise channel
	For c = 0 To 3 : ncols(c) = 1 : Next
	For c = 0 To 3
		For o = 0 To trk.nord - 1
			p = trk.ord(o, c)
			If pat(c, p) Then
				For r = 0 To trk.plen - 1
					With pat(c, p)[r]
						If .nfx > ncols(c) Then ncols(c) = .nfx
						If c = 3 AndAlso .ins >= 0 AndAlso .ins < MAXINS Then used_noise(.ins) = -1
					End With
				Next
			End If
		Next
		If ncols(c) > 4 Then ncols(c) = 4
	Next
	If ncols(3) < 2 Then ncols(3) = 2		'' room for the 20xx at the start

	'' ---- header
	For i = 1 To 16 : b1 Asc(Mid(".DelekDefleMask.", i, 1)) : Next
	b1 24					'' format version (DefleMask 0.12 - 1.0)
	b1 &h03					'' system: Sega Master System (SN76489)
	bstr trk.nm
	bstr author
	b1 4 : b1 16			'' row highlights
	b1 0					'' time obase
	b1 trk.speed : b1 trk.speed
	hz = (trk.tempo * 2 + 2) \ 5
	If trk.tempo = 150 AndAlso framerate > 0 Then hz = framerate
	'' base rate byte: 0 = 50 Hz, 1 = 60 Hz; custom Hz when the tempo asks for another rate
	b1 IIf(hz = 50, 0, 1)
	b1 IIf(hz <> 60 AndAlso hz <> 50, 1, 0)
	Dim hs As String = Left(Str(hz) & Chr(0, 0, 0), 3)
	For i = 1 To 3 : b1 Asc(Mid(hs, i, 1)) : Next
	b4 trk.plen
	b1 trk.nord
	For c = 0 To 3
		For o = 0 To trk.nord - 1 : b1 trk.ord(o, c) And 127 : Next
	Next

	'' ---- instruments (kept at their FamiTracker numbers)
	Dim As Integer nins = 0
	For i = 0 To MAXINS - 1 : If ins(i).used Then nins = i + 1
	Next
	b1 nins
	For i = 0 To nins - 1
		With ins(i)
			bstr IIf(.used, .nm, "-")
			b1 0				'' standard (not FM)
			If .used = 0 Then
				b1 0 : b1 0 : b1 0 : b1 0 : b1 0
			Else
				put_macro_vals 0, .m(0), 0
				put_macro_vals 1, .m(1), 1
				If (.m(2) >= 0 AndAlso mac(2, .m(2)).used) OrElse (.m(3) >= 0 AndAlso mac(3, .m(3)).used) Then lostpitch &= " " & Hex(i, 2)
				If used_noise(i) Then put_macro_vals 4, .m(4), 2 Else b1 0
				b1 0			'' wave macro
			End If
		End With
	Next
	b1 0						'' wavetables

	'' ---- patterns, one per order row and channel
	For c = 0 To 3
		b1 ncols(c)
		For o = 0 To trk.nord - 1
			p = trk.ord(o, c)
			For r = 0 To trk.plen - 1
				Dim ce As Cell
				If pat(c, p) Then ce = pat(c, p)[r] Else ce.note = 0 : ce.ins = -1 : ce.vol = -1 : ce.nfx = 0
				'' note
				Select Case ce.note
				Case 0 : b2 0 : b2 0
				Case -1, -2 : b2 100 : b2 0
				Case Else
					If c = 3 Then
						n = ce.note - 1
						If n >= 11 Then
							b2 2 : b2 4			'' D: the highest noise rate
						ElseIf n >= 6 Then
							b2 1 : b2 4			'' C#
						Else
							b2 12 : b2 3		'' C (written as octave 3, note 12)
						End If
					Else
						n = ce.note
						Do While n - 1 < SN_LOWEST_SEMI : n += 12 : raised += 1 : Loop
						dmf_note n, dn, dock
						b2 dn : b2 dock
					End If
				End Select
				b2 IIf(ce.vol >= 0 AndAlso ce.vol <= 15, ce.vol, -1)
				'' effects
				nfx = 0
				If c = 3 AndAlso o = 0 AndAlso r = 0 Then b2 &h20 : b2 &h01 : nfx = 1
				For k = 0 To ce.nfx - 1
					If nfx < ncols(c) AndAlso map_fx (c, ce.fx(k), ce.fp(k), code, value) Then
						b2 code : b2 value : nfx += 1
					End If
				Next
				Do While nfx < ncols(c) : b2 -1 : b2 -1 : nfx += 1 : Loop
				b2 IIf(ce.ins >= 0 AndAlso ce.ins < MAXINS, ce.ins, -1)
			Next
		Next
	Next
	b1 0						'' samples

	write_zlib outf
	Print "ftxt2dmf: track " & t & " """ & trk.nm & """ -> " & outf & ": " & trk.nord & " orders x " & trk.plen & " rows, " & nins & " instruments, " & hz & " Hz, speed " & trk.speed
	If raised Then Print "  " & raised & " notes below A-2 raised by octaves (the SN76489 can't go lower)"
	If Len(lostpitch) Then Print "  pitch macros dropped (no pitch macro in .dmf for SMS) in instruments:" & lostpitch
	If lostrel Then Print "  " & lostrel & " macro release points dropped"
	For i = 0 To 255
		If dropped(i) Then Print "  effect " & Chr(i) & "xx dropped " & dropped(i) & " times"
	Next
End Sub

Sub usage ()
	Print "ftxt2dmf - FamiTracker text export -> DefleMask module, Sega Master System (MK1_SMS)"
	Print "usage: ftxt2dmf music.txt out.dmf [-t N | -all] [-author ""name""]"
	Print "  -t N     track (subsong) number, default 0"
	Print "  -all     every track: out_00.dmf, out_01.dmf..."
	Print "  -list    list the tracks"
	End 1
End Sub

Dim As String src = Command(1), outf = Command(2), author = "", obase
Dim As Integer t = 0, doall = 0, a = 3, i
If src = "" Then usage ()
If outf = "-list" Then
	load_text (src, 0)
	For i = 0 To ntracks - 1 : Print i & ": " & trknames(i) : Next
	End 0
End If
If outf = "" Then usage ()
Do While Len(Command(a))
	Select Case Command(a)
	Case "-t" : a += 1 : t = Val(Command(a))
	Case "-all" : doall = -1
	Case "-author" : a += 1 : author = Command(a)
	Case "-list"
		load_text (src, 0)
		For i = 0 To ntracks - 1 : Print i & ": " & trknames(i) : Next
		End 0
	Case Else : usage ()
	End Select
	a += 1
Loop

If doall Then
	load_text (src, 0)
	Dim As Integer nt = ntracks
	obase = outf
	If LCase(Right(obase, 4)) = ".dmf" Then obase = Left(obase, Len(obase) - 4)
	For i = 0 To nt - 1
		convert (src, obase & "_" & Right("0" & i, 2) & ".dmf", i, author)
	Next
Else
	convert (src, outf, t, author)
End If
