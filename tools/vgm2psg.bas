'' vgm2psg.bas - VGM/VGZ (DefleMask, ftxt2vgm, any SN76489 VGM) -> PSGlib .psg
'' AGNES-SMS tools. FreeBASIC port of sverx's vgm2psg.c + raphnet's psgcomp_ng
'' compressor, with extras for the AGNES-SMS sound driver:
''
''  * 1-byte rate header (50 or 60) in front of the PSG stream, so the driver
''    can play a tune at its authored speed on both PAL and NTSC machines.
''  * Drift-free timing: waits are accumulated in samples and snapped to the
''    frame grid cumulatively (sverx rounds every wait separately, which drifts
''    when a tracker uses a tick rate that is not exactly 50/60 Hz).
''  * Any tick rate can be re-gridded to 50 or 60 Hz frames (-rate).
''  * Full channel state is re-emitted right after the loop marker, so the
''    loop sounds the same as the first pass (sverx dedups against the
''    pre-loop state, which can leave stale volumes/notes after looping).
''  * .vgz is decompressed internally (no zlib needed).
''  * Built-in compression (same algorithm and output as psgcomp_ng).
''
'' -compat reproduces sverx's vgm2psg byte-for-byte (no header, no extras).
''
'' Build:  fbc vgm2psg.bas

#include once "inflate.bi"

Const VGM_GGSTEREO = &h4F, VGM_PSG = &h50, VGM_FM = &h51
Const VGM_WAIT = &h61, VGM_NTSC = &h62, VGM_PAL = &h63, VGM_END = &h66
Const PSG_END = &h00, PSG_LOOP = &h01, PSG_WAIT = &h38, MAX_WAIT = 7

'' ---------------------------------------------------------------- input
Dim Shared vgm() As UByte
Dim Shared vlen As Integer
Dim Shared vpos As Integer

Function rd8() As Integer
	If vpos >= vlen Then vpos += 1 : Return -1
	Function = vgm(vpos) : vpos += 1
End Function

Function rd32(p As Integer) As ULong
	If p + 3 >= vlen Then Return 0
	Return vgm(p) Or (CULng(vgm(p+1)) Shl 8) Or (CULng(vgm(p+2)) Shl 16) Or (CULng(vgm(p+3)) Shl 24)
End Function

'' ---------------------------------------------------------------- output
Dim Shared outb() As UByte
Dim Shared olen As Integer

Sub emit(b As Integer)
	If olen > UBound(outb) Then ReDim Preserve outb(olen * 2 + 1024)
	outb(olen) = b And 255 : olen += 1
End Sub

'' ---------------------------------------------------------------- converter state (as sverx)
Dim Shared volume(3) As Integer, freq(3) As Integer
Dim Shared volume_change(3) As Integer, freq_change(3) As Integer, hi_freq_change(3) As Integer
Dim Shared frame_started As Integer = -1, pause_started As Integer, pause_len As Integer
Dim Shared lastlatch As Integer = &h9F
Dim Shared active(3) As Integer, is_sfx As Integer, warn32 As Integer
Dim Shared compat As Integer, quiet As Integer
Dim Shared loop_offset As LongInt
Dim Shared nwarn_sync As Integer, nwarn_fm As Integer, nwarn_gg As Integer

Sub init_frame(st As Integer)
	For i As Integer = 0 To 3 : volume_change(i) = 0 : freq_change(i) = 0 : hi_freq_change(i) = 0 : Next
	frame_started = st
End Sub

Sub add_command(c As Integer)
	Dim chn As Integer, typ As Integer
	If c And &h80 Then
		chn = (c And &h60) Shr 5 : typ = (c And &h10) Shr 4
		If typ Then
			If volume(chn) <> (c And 15) Then volume(chn) = c And 15 : volume_change(chn) = -1
		Else
			If chn = 3 OrElse (freq(chn) And 15) <> (c And 15) Then
				freq(chn) = (freq(chn) And &hFFF0) Or (c And 15) : freq_change(chn) = -1
			End If
			If chn = 3 AndAlso is_sfx AndAlso active(3) AndAlso active(2) = 0 AndAlso (c And 3) = 3 AndAlso warn32 = 0 Then
				Print "Warning: the noise channel uses channel 2 tone; include channel 2 in the SFX channel list."
				warn32 = -1
			End If
		End If
	Else
		chn = (lastlatch And &h60) Shr 5 : typ = (lastlatch And &h10) Shr 4
		If typ Then
			If volume(chn) <> (c And 15) Then volume(chn) = c And 15 : volume_change(chn) = -1
		Else
			If (c And &h3F) <> (freq(chn) Shr 4) Then
				freq(chn) = (freq(chn) And 15) Or ((c And &h3F) Shl 4)
				hi_freq_change(chn) = -1 : freq_change(chn) = -1
			End If
		End If
	End If
End Sub

Sub dump_frame()
	For i As Integer = 0 To 2
		If freq_change(i) Then
			emit((freq(i) And 15) Or (i Shl 5) Or &h80)
			If hi_freq_change(i) Then emit(((freq(i) Shr 4) And &h3F) Or &h40)
		End If
		If volume_change(i) Then emit(&h90 Or (i Shl 5) Or (volume(i) And 15))
	Next
	If freq_change(3) Then emit((freq(3) And 7) Or &hE0)
	If volume_change(3) Then emit(&hF0 Or (volume(3) And 15))
End Sub

Sub dump_pause()
	If pause_len > 0 Then
		Do While pause_len > MAX_WAIT : emit(PSG_WAIT + MAX_WAIT) : pause_len -= MAX_WAIT + 1 : Loop
		If pause_len > 0 Then emit(PSG_WAIT + pause_len - 1)
	End If
End Sub

Sub found_pause()
	If frame_started Then dump_frame() : init_frame(0)
	pause_started = -1
End Sub

Sub found_frame()
	If pause_started Then dump_pause()
	frame_started = -1 : pause_started = 0 : pause_len = 0
End Sub

Sub empty_data()
	If pause_started Then
		dump_pause() : pause_len = 0 : pause_started = 0
	ElseIf frame_started Then
		dump_frame() : init_frame(0)
	End If
End Sub

Sub write_loop_marker()
	empty_data()
	emit(PSG_LOOP)
	If compat = 0 Then
		'' Re-emit the whole known PSG state in the first frame after the loop
		'' point, so every pass through the loop starts from the same state.
		For i As Integer = 0 To 3
			If is_sfx = 0 OrElse active(i) Then
				If freq(i) <> &hFFFF Then
					freq_change(i) = -1
					If i < 3 Then hi_freq_change(i) = -1
				End If
				If volume(i) <> &hFF Then volume_change(i) = -1
			End If
		Next
		frame_started = -1
	End If
End Sub

'' sverx loop bookkeeping (compat mode): countdown in bytes
Sub dec_loop(n As Integer)
	loop_offset -= n
End Sub
Function loop_hit() As Integer
	Return loop_offset = 0
End Function

'' ---------------------------------------------------------------- compression (psgcomp_ng)
Const COMP_MAXLEN = 51, COMP_MIN = 4

Function search_past(outp() As UByte, outn As Integer, dat() As UByte, dpos As Integer, maxlen As Integer, minlen As Integer, ByRef moff As Integer) As Integer
	Dim tl As Integer, so As Integer, best As Integer = 0, bestoff As Integer = 0, found As Integer, k As Integer, ok As Integer
	tl = minlen
	Do While tl < COMP_MAXLEN AndAlso tl < outn AndAlso tl < maxlen
		'' a block can't contain the loop marker
		For k = 0 To tl - 1
			If dat(dpos + k) = PSG_LOOP Then Exit Do
		Next
		found = 0
		so = 0
		Do While so + tl < outn
			ok = -1
			For k = 0 To tl - 1
				If outp(so + k) <> dat(dpos + k) Then ok = 0 : Exit For
			Next
			If ok Then best = tl : bestoff = so : found = -1 : Exit Do
			so += 1
		Loop
		If found = 0 Then Exit Do
		tl += 1
	Loop
	moff = bestoff
	Return best
End Function

Function compress_min(dat() As UByte, n As Integer, minlen As Integer, res() As UByte) As Integer
	Dim rn As Integer = 0, p As Integer = 0, ln As Integer, mo As Integer
	ReDim res(n + 16)
	Do While p < n
		If p < COMP_MIN Then
			res(rn) = dat(p) : rn += 1
		Else
			ln = search_past(res(), rn, dat(), p, n - p, minlen, mo)
			If ln < minlen Then
				res(rn) = dat(p) : rn += 1
			Else
				res(rn) = &h08 + ln - COMP_MIN : res(rn + 1) = mo And 255 : res(rn + 2) = (mo Shr 8) And 255
				rn += 3
				p += ln - 1
			End If
		End If
		p += 1
	Loop
	Return rn
End Function

Function compress_best(dat() As UByte, n As Integer, res() As UByte) As Integer
	Dim bestn As Integer = -1, i As Integer, tn As Integer
	Dim tmp() As UByte
	For i = COMP_MIN To COMP_MAXLEN - 1
		tn = compress_min(dat(), n, i, tmp())
		If bestn < 0 OrElse tn < bestn Then
			bestn = tn
			ReDim res(tn - 1)
			For k As Integer = 0 To tn - 1 : res(k) = tmp(k) : Next
		Else
			Exit For
		End If
	Next
	Return bestn
End Function

'' ---------------------------------------------------------------- main
Sub usage()
	Print "vgm2psg - VGM/VGZ to PSGlib converter (AGNES-SMS)"
	Print "usage: vgm2psg in.vgm out.psg [options]"
	Print "  -sfx CH    SFX: keep only channels CH (e.g. 2, 3, 23, 123)"
	Print "  -rate R    frame grid 50 or 60 Hz (default: VGM header rate, else 60)"
	Print "  -raw       don't write the 1-byte rate header (stock PSGlib data)"
	Print "  -nocomp    don't compress"
	Print "  -compat    sverx vgm2psg identical output (implies -raw -nocomp)"
	Print "  -q         quiet"
	End 1
End Sub

Dim As String fin, fout, a
Dim As Integer rate = 0, raw = 0, nocomp = 0, i
Dim As Integer argi = 1, npos = 0
Do While Len(Command(argi))
	a = Command(argi)
	Select Case LCase(a)
	Case "-sfx"
		argi += 1 : a = Command(argi)
		For i = 0 To 3 : active(i) = 0 : Next
		For i = 1 To Len(a)
			Dim ch As Integer = Asc(Mid(a, i, 1)) - 48
			If ch < 0 Or ch > 3 Then Print "Fatal: -sfx takes digits 0..3" : End 1
			active(ch) = -1
		Next
		is_sfx = -1
		If active(0) AndAlso active(1) AndAlso active(2) AndAlso active(3) Then is_sfx = 0
	Case "-rate" : argi += 1 : rate = Val(Command(argi))
	Case "-raw" : raw = -1
	Case "-nocomp" : nocomp = -1
	Case "-comp" : nocomp = 0          '' (after -compat: compat stream + compression)
	Case "-compat" : compat = -1 : raw = -1 : nocomp = -1
	Case "-q" : quiet = -1
	Case Else
		If Left(a, 1) = "-" Then usage()
		If npos = 0 Then fin = a Else fout = a
		npos += 1
	End Select
	argi += 1
Loop
If npos < 2 Then usage()
'' sverx-style 3rd positional parameter isn't supported; use -sfx

'' load file
Dim f As Integer = FreeFile
If Open(fin For Binary Access Read As #f) Then Print "Fatal: can't open "; fin : End 1
Dim fl As Integer = Lof(f)
If fl < 64 Then Print "Fatal: file too short" : End 1
Dim raw_in(fl - 1) As UByte
Get #f, , raw_in()
Close #f
If raw_in(0) = &h1F AndAlso raw_in(1) = &h8B Then
	If gunzip(raw_in(), vgm()) Then Print "Fatal: bad .vgz (gzip) data" : End 1
Else
	ReDim vgm(fl - 1)
	For i = 0 To fl - 1 : vgm(i) = raw_in(i) : Next
End If
vlen = UBound(vgm) + 1
If rd32(0) <> &h206D6756 Then Print "Fatal: not a VGM file" : End 1

Dim As ULong version = rd32(8), hdr_rate = rd32(&h24), lp = rd32(&h1C), dofs = rd32(&h34)
Dim As ULong fmclk = 0
If version >= &h110 Then fmclk = rd32(&h10)
Dim As Integer src_rate = 60, data_start
If hdr_rate = 50 Then src_rate = 50
If hdr_rate <> 50 AndAlso hdr_rate <> 60 AndAlso quiet = 0 Then Print "Info: header rate is "; hdr_rate; ", using 60 Hz grid"
If rate = 0 Then rate = src_rate
If rate <> 50 AndAlso rate <> 60 Then Print "Fatal: -rate must be 50 or 60" : End 1
If compat AndAlso rate <> src_rate Then Print "Fatal: -compat can't change rate" : End 1
If fmclk AndAlso quiet = 0 Then Print "Warning: VGM has YM2413 (FM) data; it will be discarded (PSG only)"

If dofs <> 0 AndAlso version >= &h150 Then
	data_start = &h34 + dofs
ElseIf dofs <> 0 AndAlso compat Then
	data_start = &h34 + dofs
Else
	data_start = &h40
	If compat AndAlso vgm(&h40) = 0 Then data_start = &h100
End If

Dim As LongInt loop_abs = -1
If lp <> 0 Then loop_abs = lp + &h1C
If compat Then
	If lp <> 0 Then loop_offset = loop_abs - data_start Else loop_offset = -1
End If

For i = 0 To 3 : volume(i) = &hFF : freq(i) = &hFFFF : Next
If is_sfx = 0 Then For i = 0 To 3 : active(i) = -1 : Next
init_frame(-1)
ReDim outb(4095)

Dim As Integer sdiv = IIf(rate = 50, 882, 735)
Dim As Integer leave = 0, fatal = 0, c, ss, fs, latched_chn = 0, first_byte = -1
Dim As LongInt tsamples = 0, cur_frame = 0, newf
Dim As Integer loop_done = 0, cmdpos

vpos = data_start
Do While leave = 0 AndAlso vpos < vlen
	cmdpos = vpos
	If compat = 0 AndAlso loop_done = 0 AndAlso loop_abs >= 0 AndAlso cmdpos >= loop_abs Then
		write_loop_marker() : loop_done = -1
	End If
	c = rd8()
	If compat Then dec_loop(1) : If loop_hit() Then write_loop_marker()
	Select Case c
	Case VGM_GGSTEREO
		rd8() : nwarn_gg += 1
		If compat Then dec_loop(1) : If loop_hit() Then write_loop_marker()
	Case VGM_FM, &h52 To &h5F, &hA0, &hB0 To &hBF
		rd8() : rd8() : nwarn_fm += 1
		If compat Then dec_loop(2) : If loop_hit() Then write_loop_marker()
	Case &h30 To &h3F
		rd8() '' second PSG chip etc. (ignored)
	Case &hC0 To &hDF
		rd8() : rd8() : rd8()
	Case &hE0 To &hFF
		rd8() : rd8() : rd8() : rd8()
	Case &h90, &h91, &h95
		vpos += 4          '' DAC stream control (Mega Drive VGMs)
	Case &h92
		vpos += 5
	Case &h93
		vpos += 10
	Case &h94
		vpos += 1
	Case &h67
		'' data block: 0x67 0x66 tt ss ss ss ss
		rd8() : rd8()
		Dim As ULong bl = rd32(vpos)
		vpos += 4 + bl
	Case VGM_PSG
		c = rd8()
		If c And &h80 Then
			lastlatch = c : latched_chn = (c And &h60) Shr 5
		Else
			c Or= &h40
		End If
		If is_sfx = 0 OrElse active(latched_chn) Then
			found_frame()
			If first_byte AndAlso (c And &h80) = 0 Then
				add_command(lastlatch)
				If quiet = 0 Then Print "Warning: added missing latch command in frame start"
			End If
			add_command(c)
			first_byte = 0
		End If
		If compat Then dec_loop(1) : If loop_hit() Then write_loop_marker()
	Case VGM_NTSC, VGM_PAL, VGM_WAIT, &h70 To &h8F
		If compat Then
			If c = VGM_WAIT Then
				found_pause()
				ss = rd8() : ss += rd8() * 256
				fs = ss \ sdiv
				If ss Mod sdiv Then
					nwarn_sync += 1
					If (ss Mod sdiv) > sdiv \ 2 Then fs += 1
				End If
				pause_len += fs
				dec_loop(2) : If loop_hit() Then write_loop_marker()
				first_byte = -1
			ElseIf c >= &h70 Then
				nwarn_sync += 1
			Else
				found_pause()
				fs = 1
				Do
					c = rd8()
					If c = VGM_NTSC OrElse c = VGM_PAL Then fs += 1
					dec_loop(1)
				Loop While fs < MAX_WAIT AndAlso (c = VGM_NTSC OrElse c = VGM_PAL) AndAlso loop_hit() = 0
				If c <> VGM_NTSC AndAlso c <> VGM_PAL Then
					vpos -= 1 : loop_offset += 1
				ElseIf loop_hit() Then
					write_loop_marker()
				End If
				pause_len += fs
				first_byte = -1
			End If
		Else
			Select Case c
			Case VGM_NTSC : ss = 735
			Case VGM_PAL : ss = 882
			Case VGM_WAIT : ss = rd8() : ss += rd8() * 256
			Case &h70 To &h7F : ss = (c And 15) + 1
			Case Else : ss = c And 15      '' 0x8n: YM2612 DAC write + wait n
			End Select
			tsamples += ss
			newf = (tsamples + sdiv \ 2) \ sdiv
			If newf > cur_frame Then
				found_pause()
				pause_len += newf - cur_frame
				cur_frame = newf
				first_byte = -1
			End If
		End If
	Case VGM_END
		leave = -1
		If compat Then dec_loop(1) : If loop_hit() Then write_loop_marker()
		empty_data()
		emit(PSG_END)
	Case -1
		Exit Do
	Case Else
		Print "Fatal: unknown VGM command &h"; Hex(c, 2); " at &h"; Hex(cmdpos)
		leave = -1 : fatal = -1
	End Select
Loop
If leave = 0 Then empty_data() : emit(PSG_END)
If fatal Then End 1

If quiet = 0 Then
	If nwarn_fm Then Print "Warning:"; nwarn_fm; " FM (YM2413/other chip) writes discarded"
	If nwarn_gg Then Print "Warning:"; nwarn_gg; " GameGear stereo writes discarded"
	If nwarn_sync AndAlso compat Then Print "Warning:"; nwarn_sync; " waits not frame-synced (rounded)"
	If lp = 0 Then Print "Info: no loop point (song stops at the end)"
End If

'' compress
Dim fin_data() As UByte, fn As Integer
If nocomp Then
	fn = olen
	ReDim fin_data(fn - 1)
	For i = 0 To fn - 1 : fin_data(i) = outb(i) : Next
Else
	fn = compress_best(outb(), olen, fin_data())
End If

'' write
Kill fout
f = FreeFile
If Open(fout For Binary Access Write As #f) Then Print "Fatal: can't write "; fout : End 1
If raw = 0 Then Put #f, , CUByte(rate)
Put #f, , fin_data()
Close #f
If quiet = 0 Then
	Print "OK: "; fout; " -"; IIf(raw, 0, 1) + fn; " bytes ("; rate; " Hz"; IIf(raw, ", raw", ", rate header"); _
		IIf(nocomp, "", ", compressed from " & olen); ")"
End If
End 0
