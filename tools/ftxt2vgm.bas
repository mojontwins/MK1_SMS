'' ftxt2vgm.bas - FamiTracker text export (FamiTone2 subset) -> SN76489 VGM
#include once "string.bi"
'' AGNES-SMS tools.
''
'' Reads the "File > Export text" output of FamiTracker 0.4.x (the same file
'' AGNES' text2data/FamiTone2 workflow uses: ogt/music.txt, sounds.txt) and
'' plays it through a model of the FamiTracker 2A03 sound driver, writing what
'' it plays as SN76489 register writes in a VGM file. Feed the VGM to
'' vgm2psg to get PSGlib data, or open it in any VGM player to listen.
''
'' Channel mapping (default, change with -map):
''   pulse 1 -> tone 0, pulse 2 -> tone 1, triangle -> tone 2, noise -> noise
''   DPCM is ignored.
''
'' Supported: volume/arpeggio/pitch/hi-pitch macros (loop + release points,
'' absolute/fixed/relative arpeggio, relative/absolute pitch), duty macros
'' on noise (mode), volume column, note cut (---), note release (===),
'' effects Bxx Cxx Dxx Fxx 0xy, tempo/speed, NTSC/PAL/custom engine rate.
'' Other effects are reported and ignored.
''
'' Build:  fbc ftxt2vgm.bas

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

'' ---------------------------------------------------------------- sequences
Type SeqState
	id As Integer         '' macro id or -1
	pos As Integer
	running As Integer
	value As Integer      '' last output value
End Type

Sub seq_start(ByRef s As SeqState, ty As Integer, id As Integer)
	s.id = -1 : s.running = 0 : s.pos = 0 : s.value = 0
	If id >= 0 AndAlso id < MAXMAC AndAlso mac(ty, id).used AndAlso mac(ty, id).ln > 0 Then
		s.id = id : s.running = -1
	End If
End Sub

'' returns -1 if a value was produced this tick
Function seq_tick(ByRef s As SeqState, ty As Integer, released As Integer) As Integer
	If s.id < 0 OrElse s.running = 0 Then Return 0
	With mac(ty, s.id)
		s.value = .v(s.pos)
		'' advance
		If released = 0 AndAlso .rel >= 0 AndAlso s.pos = .rel Then
			'' hold at release point (or loop back to the loop point inside it)
			If .lp >= 0 AndAlso .lp < .rel Then s.pos = .lp
		Else
			s.pos += 1
			If s.pos >= .ln Then
				If .lp >= 0 AndAlso (released = 0 OrElse .lp > .rel) Then
					s.pos = .lp
				Else
					s.pos = .ln - 1
					s.running = 0
				End If
			End If
		End If
	End With
	Return -1
End Function

Sub seq_release(ByRef s As SeqState, ty As Integer)
	If s.id < 0 Then Exit Sub
	With mac(ty, s.id)
		If .rel >= 0 Then
			s.pos = .rel + 1
			If s.pos >= .ln Then s.pos = .ln - 1 : s.running = 0 Else s.running = -1
		End If
	End With
End Sub

'' ---------------------------------------------------------------- channel model
Type Chan
	active As Integer      '' note playing
	note As Integer        '' 0-based semitone (C-0 = 0) / noise level 0..15
	inst As Integer
	chvol As Integer       '' volume column 0..15
	released As Integer
	sq(4) As SeqState
	arpnote As Integer     '' current note after arpeggio
	pitch As Integer       '' accumulated relative pitch (period units)
	fxarp As Integer       '' 0xy
	fxarp_ph As Integer
	trigger As Integer     '' new note this tick (noise retrigger)
	octshift As Integer    '' octave folding for low notes
	'' outputs
	out_period As Integer
	out_vol As Integer     '' 0..15 NES-style
	out_duty As Integer
End Type

Dim Shared chn_(3) As Chan
Dim Shared period_tab(95) As Integer
Dim Shared voltab(15) As Integer
Dim Shared tri_att As Integer = 0
Dim Shared fold_warn As Integer

Function nes_period(note As Integer) As Integer
	If note < 0 Then note = 0
	If note > 95 Then note = 95
	Return period_tab(note)
End Function

Sub chan_note_on(c As Integer, note As Integer)
	With chn_(c)
		.active = -1 : .note = note : .released = 0 : .trigger = -1 : .pitch = 0
		Dim i As Integer = .inst
		For t As Integer = 0 To 4
			If i >= 0 AndAlso i < MAXINS AndAlso ins(i).used Then seq_start(.sq(t), t, ins(i).m(t)) Else seq_start(.sq(t), t, -1)
		Next
		'' octave folding: SN76489 tone range is ~109 Hz and up
		.octshift = 0
		If c < 3 Then
			Dim pp As Integer = nes_period(note) + 1
			If c = 2 Then pp *= 2
			Do While pp > 1023 : pp \= 2 : .octshift += 1 : Loop
			If .octshift Then fold_warn += 1
		End If
	End With
End Sub

Sub chan_tick(c As Integer)
	With chn_(c)
		Dim volseq As Integer = 15, arp As Integer = 0, fixedn As Integer = -1, duty As Integer = 0
		If .sq(0).id >= 0 Then seq_tick(.sq(0), 0, .released) : volseq = .sq(0).value
		If .sq(1).id >= 0 Then
			Dim prod As Integer = seq_tick(.sq(1), 1, .released)
			Select Case mac(1, .sq(1).id).setting
			Case 0 : arp = .sq(1).value                          '' absolute
			Case 1 : fixedn = .sq(1).value                       '' fixed
			Case 2 : If prod Then .note += .sq(1).value          '' relative
			End Select
		End If
		If .sq(2).id >= 0 Then
			Dim prod As Integer = seq_tick(.sq(2), 2, .released)
			If mac(2, .sq(2).id).setting = 1 Then
				.pitch = .sq(2).value
			ElseIf prod Then
				.pitch += .sq(2).value
			End If
		End If
		If .sq(3).id >= 0 Then
			Dim prod As Integer = seq_tick(.sq(3), 3, .released)
			If prod Then .pitch += .sq(3).value * 16
		End If
		If .sq(4).id >= 0 Then seq_tick(.sq(4), 4, .released) : duty = .sq(4).value
		'' 0xy arpeggio effect
		Dim fxa As Integer = 0
		If .fxarp Then
			Select Case .fxarp_ph
			Case 1 : fxa = (.fxarp Shr 4) And 15
			Case 2 : fxa = .fxarp And 15
			End Select
			.fxarp_ph = (.fxarp_ph + 1) Mod 3
			If (.fxarp And 15) = 0 AndAlso .fxarp_ph = 2 Then .fxarp_ph = 0
		End If
		If fixedn >= 0 Then .arpnote = fixedn Else .arpnote = .note + arp + fxa
		If c = 3 Then
			.out_period = .arpnote And 15
		Else
			Dim p As Integer = nes_period(.arpnote) + .pitch
			If p < 8 Then p = 8
			If p > 2047 Then p = 2047
			.out_period = p
		End If
		Dim v As Integer = 0
		If .active Then
			v = (volseq * .chvol) \ 15
			If v = 0 AndAlso volseq > 0 AndAlso .chvol > 0 Then v = 1
		End If
		.out_vol = v
		.out_duty = duty
	End With
End Sub

'' ---------------------------------------------------------------- VGM writer
Dim Shared vb() As UByte, vn As Integer
Sub vput(b As Integer)
	If vn > UBound(vb) Then ReDim Preserve vb(vn * 2 + 4096)
	vb(vn) = b And 255 : vn += 1
End Sub
Sub psgw(b As Integer)
	vput(&h50) : vput(b)
End Sub

'' SN shadow (what has been written)
Dim Shared sn_f(3) As Integer, sn_v(3) As Integer

Sub sn_invalidate()
	For i As Integer = 0 To 3 : sn_f(i) = -1 : sn_v(i) = -1 : Next
End Sub

Dim Shared map_(3) As Integer      '' NES channel -> SN channel (-1 none)
Dim Shared noise_periodic As Integer

Sub emit_tick()
	'' resolve target state for the 4 SN channels
	Dim tf(3) As Integer, tv(3) As Integer, owner(3) As Integer, trig As Integer = 0
	For s As Integer = 0 To 3 : tf(s) = -1 : tv(s) = 15 : owner(s) = -1 : Next
	For c As Integer = 0 To 3
		Dim s As Integer = map_(c)
		If s < 0 Then Continue For
		Dim att As Integer = voltab(chn_(c).out_vol)
		If c = 2 Then
			If chn_(c).out_vol > 0 Then att = tri_att Else att = 15
		End If
		'' priority: the first mapped NES channel that is audible
		If owner(s) >= 0 AndAlso tv(s) < 15 Then Continue For
		If owner(s) >= 0 AndAlso att = 15 Then Continue For
		owner(s) = c : tv(s) = att
		If s < 3 Then
			Dim n As Double = CDbl(chn_(c).out_period + 1) * SN_CLOCK / 3579546.0
			If c = 2 Then n *= 2
			n /= 2 ^ chn_(c).octshift
			Dim ni As Integer = CInt(n)
			If ni > 1023 Then ni = 1023
			If ni < 1 Then ni = 1
			tf(s) = ni
		Else
			'' noise: NES level 0..15 (higher = higher pitch) -> SN shift rate
			Dim lvl As Integer = chn_(c).out_period, r As Integer
			If lvl >= 11 Then
				r = 0
			ElseIf lvl >= 6 Then
				r = 1
			Else
				r = 2
			End If
			Dim fb As Integer = 4
			If noise_periodic AndAlso chn_(c).out_duty = 1 Then fb = 0
			tf(s) = fb Or r
			If chn_(c).trigger Then trig = -1
		End If
	Next
	For c As Integer = 0 To 3 : chn_(c).trigger = 0 : Next
	'' write changes
	For s As Integer = 0 To 2
		If tf(s) >= 0 AndAlso tv(s) < 15 AndAlso tf(s) <> sn_f(s) Then
			psgw(&h80 Or (s Shl 5) Or (tf(s) And 15))
			psgw((tf(s) Shr 4) And &h3F)
			sn_f(s) = tf(s)
		End If
		If tv(s) <> sn_v(s) Then psgw(&h90 Or (s Shl 5) Or tv(s)) : sn_v(s) = tv(s)
	Next
	If tf(3) >= 0 AndAlso tv(3) < 15 AndAlso (tf(3) <> sn_f(3) OrElse trig) Then
		psgw(&hE0 Or tf(3)) : sn_f(3) = tf(3)
	End If
	If tv(3) <> sn_v(3) Then psgw(&hF0 Or tv(3)) : sn_v(3) = tv(3)
End Sub

'' ---------------------------------------------------------------- main
Sub usage()
	Print "ftxt2vgm - FamiTracker text export -> SN76489 VGM (AGNES-SMS)"
	Print "usage: ftxt2vgm music.txt out.vgm [options]"
	Print "  -t N        track (subsong) number, default 0"
	Print "  -all        convert every track: out_00.vgm, out_01.vgm..."
	Print "  -list       list tracks and exit"
	Print "  -map ABCD   SN channel for pulse1,pulse2,triangle,noise; '-' = drop"
	Print "              default 0123. Tone channels take 0..2, noise takes 3."
	Print "              e.g. SFX on channels 2+3 from pulse1+noise: -map 2--3"
	Print "  -sfx        no loop: stop at the end (or Cxx) and silence channels"
	Print "  -trivol N   triangle attenuation 0..15 (default 0 = loudest)"
	Print "  -linear     linear volume mapping (15-v) instead of dB-matched"
	Print "  -periodic   noise duty 1 (short mode) -> SN periodic noise"
	Print "  -pal/-ntsc  force the engine rate to 50/60 Hz (FamiTracker keeps the"
	Print "              tempo in BPM, so the song speed stays the same)"
	Print "  -maxmin N   safety limit in minutes (default 20)"
	End 1
End Sub

Dim As String fin, fout, a
Dim As Integer want = 0, doall = 0, dolist = 0, sfx = 0, linear = 0, maxmin = 20, npos = 0, argi = 1
Dim As String mapstr = "0123"
Dim Shared force_rate As Integer
Do While Len(Command(argi))
	a = Command(argi)
	Select Case LCase(a)
	Case "-t" : argi += 1 : want = Val(Command(argi))
	Case "-all" : doall = -1
	Case "-list" : dolist = -1
	Case "-map" : argi += 1 : mapstr = Command(argi)
	Case "-sfx" : sfx = -1
	Case "-trivol" : argi += 1 : tri_att = Val(Command(argi)) And 15
	Case "-linear" : linear = -1
	Case "-periodic" : noise_periodic = -1
	Case "-maxmin" : argi += 1 : maxmin = Val(Command(argi))
	Case "-pal" : force_rate = 50
	Case "-ntsc" : force_rate = 60
	Case Else
		If Left(a, 1) = "-" Then usage()
		If npos = 0 Then fin = a Else fout = a
		npos += 1
	End Select
	argi += 1
Loop
If npos < 1 OrElse (npos < 2 AndAlso dolist = 0) Then usage()
If Len(mapstr) <> 4 Then usage()
For c As Integer = 0 To 3
	Dim m As String = Mid(mapstr, c + 1, 1)
	If m = "-" Then
		map_(c) = -1
	Else
		map_(c) = Val(m)
		If c < 3 AndAlso (map_(c) < 0 OrElse map_(c) > 2) Then Print "Fatal: -map tone channels must be 0..2 or -" : End 1
		If c = 3 AndAlso map_(c) <> 3 Then Print "Fatal: -map noise must be 3 or -" : End 1
	End If
Next

'' tables
For i As Integer = 0 To 95
	Dim fq As Double = 440.0 * 2 ^ ((i - 57) / 12.0)
	Dim p As Integer = Int(1789773.0 / (16.0 * fq) - 0.5)
	If p > 2047 Then p = 2047
	period_tab(i) = p
Next
For v As Integer = 0 To 15
	If linear Then
		voltab(v) = 15 - v
	ElseIf v = 0 Then
		voltab(v) = 15
	Else
		voltab(v) = CInt(-20.0 * Log(v / 15.0) / Log(10.0) / 2.0)
		If voltab(v) > 14 Then voltab(v) = 14
	End If
Next

load_text(fin, -1)
If dolist Then
	For t As Integer = 0 To ntracks - 1 : Print t; ": "; trknames(t) : Next
	End 0
End If
If ntracks = 0 Then Print "Fatal: no TRACK found (is this a FamiTracker text export?)" : End 1
If expansion Then Print "Warning: expansion chips are ignored (2A03 channels only)"

Dim As Integer t0 = want, t1 = want
If doall Then t0 = 0 : t1 = ntracks - 1

For tn As Integer = t0 To t1
	'' reload patterns for this track
	For c As Integer = 0 To 4
		For p As Integer = 0 To MAXPAT - 1
			If pat(c, p) Then Deallocate(pat(c, p)) : pat(c, p) = 0
		Next
	Next
	load_text(fin, tn)
	If trk.nord = 0 Then Print "Fatal: track"; tn; " has no ORDER" : End 1
	For i As Integer = 0 To 255 : unsupported(i) = 0 : Next
	fold_warn = 0

	Dim As Integer rate = framerate
	If rate = 0 Then rate = IIf(machine = 1, 50, 60)
	If force_rate Then rate = force_rate

	'' ------------- pass 1 finds the loop target, pass 2 writes the VGM
	Dim As Integer loop_ord = -1, loop_row = 0
	Dim As LongInt loop_vpos = -1, loop_samples = 0
	For pass As Integer = 1 To 2
		loop_vpos = -1
		vn = 0 : ReDim vb(65535)
		For i As Integer = 0 To &h3F : vput(0) : Next
		sn_invalidate()
		For c As Integer = 0 To 3
			With chn_(c)
				.active = 0 : .inst = -1 : .chvol = 15 : .released = 0 : .fxarp = 0 : .fxarp_ph = 0
				.note = 0 : .pitch = 0 : .octshift = 0 : .out_vol = 0 : .out_period = 0 : .trigger = 0
				For t As Integer = 0 To 4 : .sq(t).id = -1 : Next
			End With
		Next
		'' start silent
		For s As Integer = 0 To 3 : psgw(&h9F Or (s Shl 5)) : sn_v(s) = 15 : Next

		Dim As Integer speed = trk.speed, tempo = trk.tempo
		If speed < 1 Then speed = 6
		If tempo < 1 Then tempo = 150
		Dim As Integer ordp = 0, row = 0, ended = 0, halted = 0
		Dim As LongInt acc, thr, samples = 0, fracacc = 0
		ReDim visited(MAXORD - 1, MAXROW - 1)
		Dim As Integer first_row = -1, ticks = 0, maxticks = maxmin * 60 * rate
		Dim As Integer jump_ord = -1, jump_row = 0
		thr = CLngInt(rate) * 60 * speed
		acc = thr

		Do
			'' row advance?
			If acc >= thr Then
				acc -= thr
				If first_row = 0 Then
					'' next row position
					If jump_ord >= 0 Then
						ordp = jump_ord : row = jump_row : jump_ord = -1
					Else
						row += 1
						If row >= trk.plen Then row = 0 : ordp += 1
					End If
					If ordp >= trk.nord Then
						If sfx Then ended = -1 : Exit Do
						ordp = 0 : row = 0
					End If
				End If
				first_row = 0
				'' loop detection
				If visited(ordp, row) Then
					If sfx = 0 Then
						If pass = 1 Then loop_ord = ordp : loop_row = row
						ended = -1 : Exit Do
					End If
				End If
				visited(ordp, row) = -1
				If ordp = loop_ord AndAlso row = loop_row AndAlso loop_vpos < 0 Then
					loop_vpos = vn : loop_samples = samples
					sn_invalidate()       '' full state rewrite at the loop point
				End If
				'' process row
				For c As Integer = 0 To 3
					Dim pn As Integer = trk.ord(ordp, c)
					If pat(c, pn) = 0 Then Continue For
					Dim ce As Cell = pat(c, pn)[row]
					If ce.ins >= 0 Then chn_(c).inst = ce.ins
					If ce.vol >= 0 Then chn_(c).chvol = ce.vol
					If ce.note > 0 Then
						chan_note_on(c, ce.note - 1)
					ElseIf ce.note = -1 Then
						chn_(c).active = 0
					ElseIf ce.note = -2 Then
						chn_(c).released = -1
						For t As Integer = 0 To 4 : seq_release(chn_(c).sq(t), t) : Next
					End If
					For k As Integer = 0 To ce.nfx - 1
						Select Case Chr(ce.fx(k))
						Case "B" : jump_ord = ce.fp(k) : jump_row = 0
						Case "D"
							If jump_ord < 0 Then jump_ord = ordp + 1
							jump_row = ce.fp(k)
							If jump_ord >= trk.nord Then jump_ord = 0
						Case "C" : halted = -1
						Case "F"
							If ce.fp(k) < &h20 Then
								If ce.fp(k) > 0 Then speed = ce.fp(k)
							Else
								tempo = ce.fp(k)
							End If
							thr = CLngInt(rate) * 60 * speed
						Case "0" : chn_(c).fxarp = ce.fp(k) : chn_(c).fxarp_ph = 0
						Case Else : unsupported(ce.fx(k)) += 1
						End Select
					Next
				Next
				If jump_ord >= trk.nord Then jump_ord = 0
			End If
			'' run channels and write
			For c As Integer = 0 To 3 : chan_tick(c) : Next
			emit_tick()
			'' wait one tick
			fracacc += 44100
			Dim As Integer ns = fracacc \ rate
			fracacc -= CLngInt(ns) * rate
			If ns = 735 Then
				vput(&h62)
			ElseIf ns = 882 Then
				vput(&h63)
			Else
				vput(&h61) : vput(ns And 255) : vput(ns Shr 8)
			End If
			samples += ns
			ticks += 1
			acc += CLngInt(tempo) * 24
			If halted Then ended = -1 : Exit Do
			If ticks > maxticks Then Print "Warning: stopped after"; maxmin; " minutes (no loop found)" : Exit Do
		Loop
		If loop_ord < 0 Then Exit For     '' no loop: one pass is enough
	Next

	'' end of song
	If sfx Then
		For s As Integer = 0 To 3
			If sn_v(s) <> 15 Then psgw(&h9F Or (s Shl 5))
		Next
	End If
	vput(&h66)
	'' header
	Dim As LongInt total = 0
	Scope
		Dim As Integer q = &h40
		Do While q < vn
			Select Case vb(q)
			Case &h50 : q += 2
			Case &h61 : total += vb(q + 1) Or (vb(q + 2) Shl 8) : q += 3
			Case &h62 : total += 735 : q += 1
			Case &h63 : total += 882 : q += 1
			Case Else : q += 1
			End Select
		Loop
	End Scope
	#macro W32(o, v)
		vb(o) = (v) And 255 : vb((o) + 1) = ((v) Shr 8) And 255 : vb((o) + 2) = ((v) Shr 16) And 255 : vb((o) + 3) = ((v) Shr 24) And 255
	#endmacro
	W32(&h00, &h206D6756)
	W32(&h04, vn - 4)
	W32(&h08, &h150)
	W32(&h0C, SN_CLOCK)
	W32(&h18, total)
	If loop_vpos >= 0 Then
		W32(&h1C, loop_vpos - &h1C)
		W32(&h20, total - loop_samples)
	End If
	W32(&h24, IIf(framerate = 0 OrElse force_rate <> 0, rate, 0))
	vb(&h28) = 9 : vb(&h29) = 0 : vb(&h2A) = 16
	W32(&h34, &h0C)

	Print "Track"; tn; " ["; trk.nm; "]:"; Format(total / 44100.0, "0.00"); " s at"; rate; " Hz";
	If loop_vpos >= 0 Then Print ", loops to order"; loop_ord; " row"; loop_row; Else Print ", no loop";
	Print
	If fold_warn Then Print "  Info:"; fold_warn; " notes below the SN76489 range were raised by octaves"
	For i As Integer = 0 To 255
		If unsupported(i) Then Print "  Warning: effect "; Chr(i); "xx ignored ("; unsupported(i); " times)"
	Next

	Dim outname As String = fout
	If doall Then
		Dim dp As Integer = InStrRev(fout, ".")
		If dp = 0 Then dp = Len(fout) + 1
		outname = Left(fout, dp - 1) & "_" & Right("0" & tn, 2) & Mid(fout, dp)
	End If
	Dim f As Integer = FreeFile
	Kill outname
	If Open(outname For Binary Access Write As #f) Then Print "Fatal: can't write "; outname : End 1
	ReDim Preserve vb(vn - 1)
	Put #f, , vb()
	Close #f
Next
End 0
