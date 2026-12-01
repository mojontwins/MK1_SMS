'' wyz2vgm.bas - WYZTracker songs and effects (CPC/AY) -> SN76489 VGM
'' MK1_SMS tools. Runs the real CPC WYZ player (tools/wyz/wyz_player.asm,
'' assembled with the game's instruments and effects, see
'' games/01_sgt_helmet/mus/wyz_wrap.asm) in a Z80 emulator, 50 times per
'' second, records the AY-3-8912 registers it writes through the CPC PPI, and
'' turns every frame into SN76489 writes. vgm2psg then makes PSGlib data.
''
'' usage: wyz2vgm player.bin song.mus out.vgm [-max seconds]
''        wyz2vgm player.bin -sfx N out.vgm [-ch C]
''
'' player.bin: the wrapper assembled at $4000 (jump table at $4000, see there).
'' Songs loop as the player loops them: the loop point is found when the
'' player's whole state repeats; songs without the loop flag end when the
'' player switches itself off.
''
'' AY -> SN:
''  * tone: period P (AY clock 1 MHz on the CPC) -> N = P * 1.7898 (SN clock
''    3.579545 MHz); notes too low for the SN's 10 bits go up an octave.
''  * volume: the AY's 16 logarithmic levels -> SN 2 dB attenuation steps.
''  * envelopes: fast (audio-rate) envelopes, WYZ's "sawtooth" basses, become
''    a tone at the envelope's pitch; slow ones are simulated frame by frame.
''  * noise: one noise generator on both chips. The SN noise channel takes the
''    loudest AY channel that has noise on; the AY noise period picks the
''    nearest SN shift rate (clock/512, /1024, /2048).
''
'' Build: fbc wyz2vgm.bas

#include once "z80emu.bi"

Const BASE_ADDR = &h4000, SONG_ADDR = &h8C00
Const J_INIT = BASE_ADDR, J_LOAD = BASE_ADDR + 3, J_ISR = BASE_ADDR + 6
Const J_SFX = BASE_ADDR + 9, J_OFF = BASE_ADDR + 12
Const AY_CLOCK = 1000000.0, SN_CLOCK = 3579545.0

'' ------------------------------------------------------------ CPC PPI -> AY
Dim Shared ay(15) As Integer, ay_latch As Integer, ay_sel As Integer, ay_env_trig As Integer

Sub cpc_out (ByVal port As Integer, ByVal v As Integer)
	Select Case port Shr 8
	Case &hF4 : ay_latch = v
	Case &hF6
		Select Case v And &hC0
		Case &hC0 : ay_sel = ay_latch And 15
		Case &h80
			ay(ay_sel) = ay_latch
			If ay_sel = 13 Then ay_env_trig = -1
		End Select
	End Select
End Sub

'' ------------------------------------------------------------ AY -> SN state
Dim Shared env_t As Double, env_shape As Integer

Function env_level (ByVal period As Integer) As Integer
	'' level of a slow envelope env_t seconds after it was triggered
	Dim As Double stp = 16.0 * IIf(period = 0, 1, period) / AY_CLOCK
	Dim As Integer n = Int(env_t / stp), cycle = n \ 16, s = n And 15
	Dim As Integer att = (env_shape Shr 2) And 1, alt = (env_shape Shr 1) And 1
	Dim As Integer hold = env_shape And 1, cont = (env_shape Shr 3) And 1
	If env_shape < 8 Then hold = 1 : alt = att		'' shapes 0-7: one cycle, then 0
	If cycle = 0 Then Return IIf(att, s, 15 - s)
	If hold Then
		If env_shape < 8 Then Return 0
		Return IIf(att Xor alt, 15, 0)
	End If
	If alt AndAlso (cycle And 1) Then att Xor= 1
	Return IIf(att, s, 15 - s)
End Function

'' AY level (0..15) -> SN attenuation (0 = loudest, 15 = off)
Dim Shared ay2sn(15) As Integer = { 15, 15, 15, 15, 14, 12, 11, 9, 8, 6, 5, 3, 2, 2, 1, 0 }

Function sn_period (ByVal f As Double) As Integer
	Dim As Integer n
	If f <= 0 Then Return 0
	n = CInt(SN_CLOCK / (32.0 * f))
	Do While n > 1023 : n \= 2 : Loop
	If n < 1 Then n = 1
	Return n
End Function

'' ------------------------------------------------------------ VGM writer
Dim Shared vgm(4000000) As UByte, vlen As Integer
Dim Shared sn_tone(2) As Integer, sn_vol(3) As Integer, sn_noise As Integer
'' AY channel -> SN channel. AY B goes to SN 2: the CPC plays its effects on
'' B, and PSGlib's SFX take SN channel 2, so the same voice gives way to them.
Dim Shared sn_of(2) As Integer = { 0, 2, 1 }

Sub vput (ByVal b As Integer)
	vgm(vlen) = b And 255 : vlen += 1
End Sub

Sub snw (ByVal b As Integer)
	vput (&h50) : vput (b)
End Sub

Sub sn_invalidate ()
	Dim As Integer i
	For i = 0 To 2 : sn_tone(i) = -1 : Next
	For i = 0 To 3 : sn_vol(i) = -1 : Next
	sn_noise = -1
End Sub

'' frame: one 50 Hz frame of AY registers (ay(), ay_env_trig) -> SN writes
'' chmask: AY channels to convert (bit 0 = A ...)
Sub ay_frame_to_sn (ByVal chmask As Integer)
	Dim As Integer ch, p, v, lvl, tone_on, noise_on, n, att, nlvl = 0, np, rate, sc
	Dim As Integer eper = ay(11) Or (ay(12) Shl 8)
	Dim As Double efreq, f

	If ay_env_trig Then env_t = 0 : env_shape = ay(13) And 15 : ay_env_trig = 0
	efreq = AY_CLOCK / (256.0 * IIf(eper = 0, 1, eper))		'' full envelope cycles per second

	For ch = 0 To 2
		If (chmask Shr ch) And 1 Then
			p = ay(ch * 2) Or ((ay(ch * 2 + 1) And 15) Shl 8)
			v = ay(8 + ch)
			tone_on = ((ay(7) Shr ch) And 1) = 0
			noise_on = ((ay(7) Shr (3 + ch)) And 1) = 0
			f = 0
			If tone_on AndAlso p > 0 Then f = AY_CLOCK / (16.0 * p)
			If v And 16 Then
				If efreq >= 25 Then
					'' audio-rate envelope: a buzzer bass. Its pitch, unless the tone is on
					lvl = 13
					If f = 0 Then
						f = efreq
						If (env_shape And 2) AndAlso (env_shape And 8) AndAlso (env_shape And 1) = 0 Then f /= 2	'' triangles
					End If
				Else
					lvl = env_level (eper)
				End If
			Else
				lvl = v And 15
			End If
			If noise_on AndAlso lvl > nlvl Then nlvl = lvl
			If f = 0 Then lvl = 0

			n = sn_period (f)
			att = ay2sn(lvl)
			sc = sn_of(ch)
			If att < 15 AndAlso n <> sn_tone(sc) Then
				snw (&h80 Or (sc Shl 5) Or (n And 15))
				snw ((n Shr 4) And 63)
				sn_tone(sc) = n
			End If
			If att <> sn_vol(sc) Then snw (&h90 Or (sc Shl 5) Or att) : sn_vol(sc) = att
		End If
	Next

	'' noise
	att = ay2sn(nlvl)
	If nlvl Then
		np = ay(6) And 31 : If np = 0 Then np = 1
		f = AY_CLOCK / (16.0 * np)				'' AY noise shift clock
		'' SN white noise shift clocks: 6991, 3496, 1748 Hz
		If f > 4944 Then
			rate = 0
		ElseIf f > 2472 Then
			rate = 1
		Else
			rate = 2
		End If
		If (4 Or rate) <> sn_noise Then snw (&hE0 Or 4 Or rate) : sn_noise = 4 Or rate
	End If
	If att <> sn_vol(3) Then snw (&hF0 Or att) : sn_vol(3) = att

	vput (&h63)				'' wait 1/50 s
	env_t += 1.0 / 50.0
End Sub

Sub write_vgm (fname As String, ByVal frames As Integer, ByVal loop_pos As Integer, ByVal loop_frames As Integer)
	Dim As Integer hdr = &h40, i, f
	Dim As UByte h(hdr - 1)
	Dim As ULong total = frames * 882
	#macro W32(o, v)
		h(o) = (v) And 255 : h(o + 1) = ((v) Shr 8) And 255 : h(o + 2) = ((v) Shr 16) And 255 : h(o + 3) = ((v) Shr 24) And 255
	#endmacro
	h(0) = Asc("V") : h(1) = Asc("g") : h(2) = Asc("m") : h(3) = Asc(" ")
	W32(&h04, hdr + vlen - 4)
	W32(&h08, &h150)
	W32(&h0C, 3579545)
	W32(&h18, total)
	If loop_pos >= 0 Then
		W32(&h1C, hdr + loop_pos - &h1C)
		W32(&h20, loop_frames * 882)
	End If
	W32(&h24, 50)
	h(&h28) = 9 : h(&h29) = 0 : h(&h2A) = 16
	W32(&h34, hdr - &h34)
	f = FreeFile
	If Open (fname For Binary Access Write As #f) Then Print "Fatal: can't write " & fname : End 1
	Put #f, 1, h()
	Put #f, hdr + 1, vgm(0), vlen
	Close #f
End Sub

'' ------------------------------------------------------------ helpers
Function load_file (fname As String, ByVal addr As Integer) As Integer
	Dim As Integer f = FreeFile, l
	If Open (fname For Binary Access Read As #f) Then Print "Fatal: can't read " & fname : End 1
	l = Lof(f)
	If addr + l > 65536 Then Print "Fatal: " & fname & " doesn't fit at &h" & Hex(addr) : End 1
	Get #f, 1, zmem(addr), l
	Close #f
	Return l
End Function

Function state_hash () As ULongInt
	'' FNV-1a over the player (code + variables), its channel buffers and the AY
	Dim As ULongInt h = 14695981039346656037ULL
	Dim As Integer a
	For a = BASE_ADDR To SONG_ADDR - 1
		h = (h Xor zmem(a)) * 1099511628211ULL
	Next
	For a = &hDF80 To &hE000
		h = (h Xor zmem(a)) * 1099511628211ULL
	Next
	For a = 0 To 13
		h = (h Xor ay(a)) * 1099511628211ULL
	Next
	Return h
End Function

Sub usage ()
	Print "wyz2vgm - WYZTracker (CPC WYZ player) -> SN76489 VGM (MK1_SMS)"
	Print "usage: wyz2vgm player.bin song.mus out.vgm [-max seconds]"
	Print "       wyz2vgm player.bin -sfx N out.vgm [-ch C]"
	Print "  player.bin   the WYZ player + instruments + effects, assembled at $4000"
	Print "  -max S       longest song to look for a loop in (default 600 s)"
	Print "  -sfx N       convert effect N instead of a song"
	Print "  -ch C        AY channel the effect plays on (0..2, default 1)"
	End 1
End Sub

'' ------------------------------------------------------------ main
Dim As String player, song, outf, a
Dim As Integer sfx = -1, sfx_ch = 1, maxs = 600, argi = 1, npos = 0, i

Do While Len(Command(argi))
	a = Command(argi)
	Select Case a
	Case "-sfx" : argi += 1 : sfx = Val(Command(argi))
	Case "-ch" : argi += 1 : sfx_ch = Val(Command(argi))
	Case "-max" : argi += 1 : maxs = Val(Command(argi))
	Case Else
		If Left(a, 1) = "-" Then usage ()
		Select Case npos
		Case 0 : player = a
		Case 1 : If sfx < 0 Then song = a Else outf = a
		Case 2 : outf = a
		End Select
		npos += 1
	End Select
	argi += 1
Loop
If player = "" OrElse outf = "" OrElse (sfx < 0 AndAlso song = "") Then usage ()

z80_reset ()
z80_out = @cpc_out
load_file (player, BASE_ADDR)
If z80_call (J_INIT) Then Print "Fatal: the player's INIT didn't return" : End 1
sn_invalidate ()
env_t = 0 : env_shape = 0

If sfx >= 0 Then
	'' ---------------------------------------------- an effect
	If sfx >= zmem(BASE_ADDR + 17) Then Print "Fatal: there are only " & zmem(BASE_ADDR + 17) & " effects" : End 1
	Dim As Integer interr = zmem(BASE_ADDR + 15) Or (zmem(BASE_ADDR + 16) Shl 8), frames = 0
	z80_call (J_OFF)
	For i = 0 To 13 : ay(i) = 0 : Next : ay(7) = &hB8
	rA = sfx : rB = sfx_ch
	z80_call (J_SFX)
	sn_of(sfx_ch) = 2
	Do
		If z80_call (J_ISR) Then Print "Fatal: the player's ISR didn't return" : End 1
		'' the ISR outputs the previous frame first: record after it
		If frames > 0 Then ay_frame_to_sn (1 Shl sfx_ch)
		frames += 1
		If (zmem(interr) And 8) = 0 AndAlso frames > 1 Then Exit Do
		If frames > 50 * 30 Then Print "Fatal: effect " & sfx & " doesn't end" : End 1
	Loop
	'' the last frame (the player has just restored the mixer) and silence
	z80_call (J_ISR) : ay_frame_to_sn (1 Shl sfx_ch)
	For i = 0 To 3 : If sn_vol(i) <> 15 Then snw (&h90 Or (i Shl 5) Or 15) : sn_vol(i) = 15
	Next
	vput (&h66)
	write_vgm (outf, frames, -1, 0)
	Print "wyz2vgm: effect " & sfx & ": " & frames & " frames"
	End 0
End If

'' -------------------------------------------------- a song
load_file (song, SONG_ADDR)
rA = 0
z80_call (J_LOAD)

Dim As Integer interr = zmem(BASE_ADDR + 15) Or (zmem(BASE_ADDR + 16) Shl 8)
Dim As Integer maxf = maxs * 50, frame, loop_frame = -1, ends = 0
Dim As ULongInt hashes()
ReDim hashes(maxf)
Dim As Integer vpos_at(), audible()
ReDim vpos_at(maxf) : ReDim audible(maxf)

'' The ISR first writes out the frame computed by the previous call (ROUT),
'' so frame k's sound is what the AY holds after call k + 1.
z80_call (J_ISR)
For frame = 0 To maxf - 1
	If z80_call (J_ISR) Then Print "Fatal: the player's ISR didn't return" : End 1
	hashes(frame) = state_hash ()
	'' state already seen: the song loops from there
	For i = frame - 1 To 0 Step -1
		If hashes(i) = hashes(frame) Then loop_frame = i : Exit For
	Next
	If loop_frame >= 0 Then Exit For
	vpos_at(frame) = vlen
	If loop_frame < 0 AndAlso frame = 0 Then sn_invalidate ()
	ay_frame_to_sn (7)
	audible(frame) = (sn_vol(0) < 15) OrElse (sn_vol(1) < 15) OrElse (sn_vol(2) < 15) OrElse (sn_vol(3) < 15)
	If (zmem(interr) And 2) = 0 Then ends = -1 : frame += 1 : Exit For
Next
If loop_frame < 0 AndAlso ends = 0 Then Print "Warning: no loop found in " & maxs & " s; cut there"

Dim As Integer nframes = frame
'' A loop over silence: the song really ends where the silence starts
If loop_frame >= 0 Then
	Dim As Integer silent = -1, last = 0
	For i = loop_frame To nframes - 1 : If audible(i) Then silent = 0
	Next
	If silent Then
		For i = 0 To loop_frame - 1 : If audible(i) Then last = i
		Next
		nframes = last + 2 : vlen = vpos_at(nframes - 1)
		sn_invalidate () : For i = 0 To 3 : sn_vol(i) = 0 : Next
		ends = -1 : loop_frame = -1
	End If
End If
If ends Then
	'' the player switched itself off: silence and stop
	For i = 0 To 3 : If sn_vol(i) <> 15 Then snw (&h90 Or (i Shl 5) Or 15)
	Next
	vput (&h66)
	write_vgm (outf, nframes, -1, 0)
	Print "wyz2vgm: " & song & ": " & nframes & " frames (" & Str(nframes \ 50) & " s), no loop"
ElseIf loop_frame >= 0 Then
	'' frames loop_frame..nframes-1 repeat. vgm2psg re-emits the full state
	'' at the loop point, so the data from there plays the same on every pass.
	vput (&h66)
	write_vgm (outf, nframes, vpos_at(loop_frame), nframes - loop_frame)
	Print "wyz2vgm: " & song & ": " & nframes & " frames (" & Str(nframes \ 50) & " s), loop at frame " & loop_frame
Else
	vput (&h66)
	write_vgm (outf, nframes, -1, 0)
End If
