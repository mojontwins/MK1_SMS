'' ftsfx2vgm.bas - FamiTone2 sound effects -> SN76489 VGM (MK1_SMS)
''
'' Reads the sounds.s that FamiTone2's nsf2data writes for AGNES games (the
'' ca65 source with @sfx_ntsc_N streams) and writes one VGM per effect. The
'' VGM then goes through vgm2psg -sfx 23, like any other effect.
''
'' FamiTone2 effect streams, one byte at a time:
''   $80+r, v   write v to APU register r of the effect's buffer:
''              r = 0 $4000  1 $4002  2 $4003      (pulse 1)
''                  3 $4004  4 $4006  5 $4007      (pulse 2)
''                  6 $4008  7 $400A  8 $400B      (triangle)
''                  9 $400C 10 $400E               (noise)
''   $01..$7F   keep this state for that many frames
''   $00        end
'' The buffer starts silent and keeps its values between frames, as in
'' FamiTone2's FamiToneSfxPlay / FamiToneSfxUpdate.
''
'' SMS channels: PSGlib plays effects on tone 2 and noise. Pulse 1, pulse 2
'' and the triangle share tone 2 (the loudest wins, pulse 1 on a tie); noise
'' goes to the noise channel. Frequencies and volumes are converted as in
'' ftxt2vgm (same volume table, same noise rates, octave folding).
''
'' usage: ftsfx2vgm sounds.s out.vgm         every effect: out_00.vgm, out_01.vgm...
''        ftsfx2vgm sounds.s out.vgm -n N    effect N only, to out.vgm
''        ftsfx2vgm sounds.s -list           list the effects
''        options: -pal (use the @sfx_pal_N streams if the file has them)
''
'' Build: fbc ftsfx2vgm.bas

#include once "string.bi"

Const SN_CLOCK = 3579545
Const MAXFX = 64

Dim Shared fxdata(MAXFX - 1) As String     '' raw bytes per effect
Dim Shared nfx As Integer
Dim Shared voltab(15) As Integer

'' ---------------------------------------------------------------- parser
'' Collect the .byte lines under each "@sfx_<region>_N:" label.
Function parse_num(t As String) As Integer
	Dim s As String = Trim(t)
	If Left(s, 1) = "$" Then Return ValInt("&h" & Mid(s, 2))
	If Left(s, 2) = "0x" Then Return ValInt("&h" & Mid(s, 3))
	Return ValInt(s)
End Function

Sub load_sfx(fname As String, region As String)
	Dim f As Integer = FreeFile
	If Open(fname For Input As #f) Then Print "Fatal: can't open "; fname : End 1
	Dim cur As Integer = -1
	Dim ln As String
	Dim pref As String = "@sfx_" & region & "_"
	Do Until Eof(f)
		Line Input #f, ln
		Dim t As String = Trim(ln, Any Chr(9, 32, 13))
		If Left(t, Len(pref)) = pref AndAlso Right(t, 1) = ":" Then
			cur = ValInt(Mid(t, Len(pref) + 1))
			If cur < 0 OrElse cur >= MAXFX Then Print "Fatal: effect number out of range: "; t : End 1
			If cur + 1 > nfx Then nfx = cur + 1
			fxdata(cur) = ""
		ElseIf Left(t, 1) = "@" OrElse (Len(t) > 0 AndAlso Right(t, 1) = ":") Then
			cur = -1
		ElseIf cur >= 0 AndAlso LCase(Left(t, 5)) = ".byte" Then
			Dim rest As String = Mid(t, 6)
			Dim cp As Integer = InStr(rest, ";")
			If cp Then rest = Left(rest, cp - 1)
			Do While Len(Trim(rest))
				Dim k As Integer = InStr(rest, ",")
				Dim tok As String
				If k Then tok = Left(rest, k - 1) : rest = Mid(rest, k + 1) Else tok = rest : rest = ""
				If Len(Trim(tok)) Then fxdata(cur) &= Chr(parse_num(tok) And 255)
			Loop
		End If
	Loop
	Close #f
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

Dim Shared sn_f(3) As Integer, sn_v(3) As Integer

'' One frame of APU state -> SN writes (tone 2 and noise only)
Sub emit_frame(reg() As Integer, ByRef folds As Integer)
	'' candidates for tone 2: pulse 1, pulse 2, triangle
	Dim bestatt As Integer = 15, bestn As Integer = -1
	For c As Integer = 0 To 2
		Dim vol As Integer, p As Integer
		Select Case c
		Case 0 : vol = reg(0) And 15 : p = reg(1) Or ((reg(2) And 7) Shl 8)
		Case 1 : vol = reg(3) And 15 : p = reg(4) Or ((reg(5) And 7) Shl 8)
		Case 2 : vol = IIf((reg(6) And &h7F) <> 0, 15, 0) : p = reg(7) Or ((reg(8) And 7) Shl 8)
		End Select
		Dim att As Integer = voltab(vol)
		If vol > 0 AndAlso att < bestatt Then
			Dim n As Double = CDbl(p + 1) * SN_CLOCK / 3579546.0
			If c = 2 Then n *= 2
			Dim ni As Integer = CInt(n)
			Do While ni > 1023 : ni \= 2 : folds += 1 : Loop
			If ni < 1 Then ni = 1
			bestatt = att : bestn = ni
		End If
	Next
	If bestn >= 0 AndAlso bestn <> sn_f(2) Then
		psgw(&hC0 Or (bestn And 15))
		psgw((bestn Shr 4) And &h3F)
		sn_f(2) = bestn
	End If
	If bestatt <> sn_v(2) Then psgw(&hD0 Or bestatt) : sn_v(2) = bestatt
	'' noise
	Dim nv As Integer = reg(9) And 15
	Dim natt As Integer = voltab(nv)
	If nv > 0 Then
		Dim lvl As Integer = 15 - (reg(10) And 15)    '' NES period index: 0 = highest pitch
		Dim r As Integer
		If lvl >= 11 Then
			r = 0
		ElseIf lvl >= 6 Then
			r = 1
		Else
			r = 2
		End If
		Dim nf As Integer = 4 Or r
		If nf <> sn_f(3) Then psgw(&hE0 Or nf) : sn_f(3) = nf
	End If
	If natt <> sn_v(3) Then psgw(&hF0 Or natt) : sn_v(3) = natt
End Sub

Sub wait_frame(rate As Integer, ByRef fracacc As Integer, ByRef total As LongInt)
	fracacc += 44100
	Dim ns As Integer = fracacc \ rate
	fracacc -= ns * rate
	If ns = 735 Then
		vput(&h62)
	ElseIf ns = 882 Then
		vput(&h63)
	Else
		vput(&h61) : vput(ns And 255) : vput(ns Shr 8)
	End If
	total += ns
End Sub

Function convert(n As Integer, outname As String, rate As Integer) As Integer
	ReDim vb(4095) : vn = 0
	For i As Integer = 0 To &h3F : vput(0) : Next
	For i As Integer = 0 To 3 : sn_f(i) = -1 : sn_v(i) = -1 : Next
	Dim reg(10) As Integer
	reg(0) = &h30 : reg(3) = &h30 : reg(9) = &h30        '' silent at start
	Dim d As String = fxdata(n)
	Dim q As Integer = 1, frames As Integer = 0, folds As Integer = 0
	Dim fracacc As Integer = 0
	Dim total As LongInt = 0
	Do While q <= Len(d)
		Dim b As Integer = Asc(d, q) : q += 1
		If b = 0 Then Exit Do
		If b >= &h80 Then
			Dim r As Integer = b - &h80
			If q > Len(d) Then Exit Do
			If r <= 10 Then reg(r) = Asc(d, q) Else Print "  Warning: effect"; n; ": unknown register"; r
			q += 1
		Else
			For k As Integer = 1 To b
				emit_frame(reg(), folds)
				wait_frame(rate, fracacc, total)
				frames += 1
			Next
		End If
	Loop
	'' end: silence both channels
	If sn_v(2) <> 15 Then psgw(&hDF)
	If sn_v(3) <> 15 Then psgw(&hFF)
	vput(&h66)
	#macro W32(o, v)
		vb(o) = (v) And 255 : vb((o) + 1) = ((v) Shr 8) And 255 : vb((o) + 2) = ((v) Shr 16) And 255 : vb((o) + 3) = ((v) Shr 24) And 255
	#endmacro
	W32(&h00, &h206D6756)
	W32(&h04, vn - 4)
	W32(&h08, &h150)
	W32(&h0C, SN_CLOCK)
	W32(&h18, total)
	W32(&h24, rate)
	vb(&h28) = 9 : vb(&h29) = 0 : vb(&h2A) = 16
	W32(&h34, &h0C)
	Dim f As Integer = FreeFile
	Kill outname
	If Open(outname For Binary Access Write As #f) Then Print "Fatal: can't write "; outname : End 1
	ReDim Preserve vb(vn - 1)
	Put #f, , vb()
	Close #f
	Print "Effect"; n; ":"; frames; " frames";
	If folds Then Print " ("; folds; " frames raised by octaves)";
	Print
	Return frames
End Function

'' ---------------------------------------------------------------- main
Sub usage()
	Print "ftsfx2vgm - FamiTone2 sound effects (sounds.s) -> SN76489 VGM (MK1_SMS)"
	Print "usage: ftsfx2vgm sounds.s out.vgm         every effect: out_00.vgm, out_01.vgm..."
	Print "       ftsfx2vgm sounds.s out.vgm -n N    effect N only"
	Print "       ftsfx2vgm sounds.s -list           list the effects"
	Print "       -pal                               use the PAL streams (50 Hz)"
	End 1
End Sub

If Command(1) = "" Then usage()
Dim fin As String = Command(1), fout As String = ""
Dim one As Integer = -1, dolist As Integer = 0, region As String = "ntsc", rate As Integer = 60
Dim argi As Integer = 2
Do While Command(argi) <> ""
	Select Case Command(argi)
	Case "-list" : dolist = -1
	Case "-n" : argi += 1 : one = ValInt(Command(argi))
	Case "-pal" : region = "pal" : rate = 50
	Case Else
		If fout = "" AndAlso Left(Command(argi), 1) <> "-" Then fout = Command(argi) Else usage()
	End Select
	argi += 1
Loop

For v As Integer = 0 To 15
	If v = 0 Then
		voltab(v) = 15
	Else
		voltab(v) = CInt(-20.0 * Log(v / 15.0) / Log(10.0) / 2.0)
		If voltab(v) > 14 Then voltab(v) = 14
	End If
Next

load_sfx(fin, region)
If nfx = 0 Then Print "Fatal: no @sfx_"; region; "_N streams in "; fin : End 1
If dolist Then
	For i As Integer = 0 To nfx - 1 : Print "Effect"; i; ":"; Len(fxdata(i)); " bytes" : Next
	End 0
End If
If fout = "" Then usage()
If one >= 0 Then
	If one >= nfx Then Print "Fatal: no effect"; one : End 1
	convert(one, fout, rate)
Else
	Dim dp As Integer = InStrRev(fout, ".")
	If dp = 0 Then dp = Len(fout) + 1
	For i As Integer = 0 To nfx - 1
		convert(i, Left(fout, dp - 1) & "_" & Right("0" & i, 2) & Mid(fout, dp), rate)
	Next
End If
End 0
