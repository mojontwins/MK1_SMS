'' z80emu.bi - a small Z80 interpreter for the MK1_SMS FreeBASIC tools.
'' Used by wyz2vgm to run the CPC WYZ player and record what it sends to the
'' AY. Documented instruction set plus the usual undocumented bits that real
'' code uses (IXH/IXL/IYH/IYL, SLL, DDCB writing back to a register, OUT (C),0).
'' Not cycle exact: no timing, no interrupts. Flags are exact, X/Y included.
''
'' Usage:
''   z80_out = @my_out_sub        ' Sub (ByVal port As Integer, ByVal v As Integer)
''   z80_in  = @my_in_function    ' optional, Function (ByVal port As Integer) As Integer
''   zmem(...) = program
''   z80_call (address)           ' runs until it returns, Return 0 if ok

#pragma once

Dim Shared zmem(65535) As UByte
Dim Shared As Integer rA, rF, rB, rC, rD, rE, rH, rL
Dim Shared As Integer rA_, rF_, rB_, rC_, rD_, rE_, rH_, rL_
Dim Shared As Integer rIX, rIY, zSP, rPC, rI, rR, iff1, iff2, imode, zhalted
Dim Shared z80_out As Sub (ByVal port As Integer, ByVal v As Integer)
Dim Shared z80_in As Function (ByVal port As Integer) As Integer

Const FC = 1, FN = 2, FPV = 4, FX = 8, FH = 16, FY = 32, FZ = 64, FS = 128

Dim Shared z_sz(255) As Integer, z_szp(255) As Integer

Sub z80_init_tables ()
	Dim As Integer i, p, b
	For i = 0 To 255
		z_sz(i) = (i And (FS Or FY Or FX)) Or IIf(i = 0, FZ, 0)
		p = 0 : For b = 0 To 7 : p Xor= (i Shr b) And 1 : Next
		z_szp(i) = z_sz(i) Or IIf(p = 0, FPV, 0)
	Next
End Sub

'' ------------------------------------------------------------ memory, stack
#define ZRD(a) zmem((a) And 65535)
#define ZWR(a, v) zmem((a) And 65535) = (v) And 255

Function zfetch () As Integer
	Function = zmem(rPC) : rPC = (rPC + 1) And 65535
End Function

Function zfetchd () As Integer
	Dim As Integer d = zfetch ()
	If d >= 128 Then d -= 256
	Return d
End Function

Function zfetch16 () As Integer
	Dim As Integer lo = zfetch ()
	Return lo Or (zfetch () Shl 8)
End Function

Function zrd16 (ByVal a As Integer) As Integer
	Return ZRD(a) Or (ZRD(a + 1) Shl 8)
End Function

Sub zwr16 (ByVal a As Integer, ByVal v As Integer)
	ZWR(a, v) : ZWR(a + 1, v Shr 8)
End Sub

Sub zpush (ByVal v As Integer)
	zSP = (zSP - 2) And 65535 : zwr16 (zSP, v)
End Sub

Function zpop () As Integer
	Function = zrd16 (zSP) : zSP = (zSP + 2) And 65535
End Function

Sub zout (ByVal port As Integer, ByVal v As Integer)
	If z80_out Then z80_out (port And 65535, v And 255)
End Sub

Function zin (ByVal port As Integer) As Integer
	If z80_in Then Return z80_in (port And 65535) And 255
	Return 255
End Function

'' ------------------------------------------------------------ register access
'' idx: 0 = HL, 1 = IX, 2 = IY (current prefix). zaddr = (HL) / (IX+d) address.
Dim Shared As Integer zidx, zaddr

Function zgetHL () As Integer
	Select Case zidx
	Case 1 : Return rIX
	Case 2 : Return rIY
	End Select
	Return (rH Shl 8) Or rL
End Function

Sub zsetHL (ByVal v As Integer)
	v And= 65535
	Select Case zidx
	Case 1 : rIX = v
	Case 2 : rIY = v
	Case Else : rH = v Shr 8 : rL = v And 255
	End Select
End Sub

'' r: 0 B 1 C 2 D 3 E 4 H 5 L 6 (HL) 7 A. useidx: H/L mean IXH/IXL when prefixed
Function zgetr (ByVal r As Integer, ByVal useidx As Integer = -1) As Integer
	Select Case r
	Case 0 : Return rB
	Case 1 : Return rC
	Case 2 : Return rD
	Case 3 : Return rE
	Case 4
		If useidx AndAlso zidx = 1 Then Return rIX Shr 8
		If useidx AndAlso zidx = 2 Then Return rIY Shr 8
		Return rH
	Case 5
		If useidx AndAlso zidx = 1 Then Return rIX And 255
		If useidx AndAlso zidx = 2 Then Return rIY And 255
		Return rL
	Case 6 : Return ZRD(zaddr)
	End Select
	Return rA
End Function

Sub zsetr (ByVal r As Integer, ByVal v As Integer, ByVal useidx As Integer = -1)
	v And= 255
	Select Case r
	Case 0 : rB = v
	Case 1 : rC = v
	Case 2 : rD = v
	Case 3 : rE = v
	Case 4
		If useidx AndAlso zidx = 1 Then
			rIX = (rIX And 255) Or (v Shl 8)
		ElseIf useidx AndAlso zidx = 2 Then
			rIY = (rIY And 255) Or (v Shl 8)
		Else
			rH = v
		End If
	Case 5
		If useidx AndAlso zidx = 1 Then
			rIX = (rIX And &hFF00) Or v
		ElseIf useidx AndAlso zidx = 2 Then
			rIY = (rIY And &hFF00) Or v
		Else
			rL = v
		End If
	Case 6 : ZWR(zaddr, v)
	Case 7 : rA = v
	End Select
End Sub

'' rp: 0 BC 1 DE 2 HL/IX/IY 3 SP (af = -1: 3 means AF)
Function zgetrp (ByVal p As Integer, ByVal af As Integer = 0) As Integer
	Select Case p
	Case 0 : Return (rB Shl 8) Or rC
	Case 1 : Return (rD Shl 8) Or rE
	Case 2 : Return zgetHL ()
	End Select
	If af Then Return (rA Shl 8) Or rF
	Return zSP
End Function

Sub zsetrp (ByVal p As Integer, ByVal v As Integer, ByVal af As Integer = 0)
	v And= 65535
	Select Case p
	Case 0 : rB = v Shr 8 : rC = v And 255
	Case 1 : rD = v Shr 8 : rE = v And 255
	Case 2 : zsetHL (v)
	Case Else
		If af Then rA = v Shr 8 : rF = v And 255 Else zSP = v
	End Select
End Sub

Function zcond (ByVal y As Integer) As Integer
	Select Case y
	Case 0 : Return (rF And FZ) = 0
	Case 1 : Return (rF And FZ) <> 0
	Case 2 : Return (rF And FC) = 0
	Case 3 : Return (rF And FC) <> 0
	Case 4 : Return (rF And FPV) = 0
	Case 5 : Return (rF And FPV) <> 0
	Case 6 : Return (rF And FS) = 0
	End Select
	Return (rF And FS) <> 0
End Function

'' ------------------------------------------------------------ ALU
Sub zalu (ByVal op As Integer, ByVal v As Integer)
	Dim As Integer res, c
	Select Case op
	Case 0, 1		'' ADD, ADC
		c = IIf(op = 1, rF And FC, 0)
		res = rA + v + c
		rF = z_sz(res And 255) Or ((res Shr 8) And FC) Or ((rA Xor v Xor res) And FH) _
			Or ((((rA Xor v) Xor &hFF) And (rA Xor res) And &h80) Shr 5)
		rA = res And 255
	Case 2, 3, 7	'' SUB, SBC, CP
		c = IIf(op = 3, rF And FC, 0)
		res = rA - v - c
		rF = z_sz(res And 255) Or ((res Shr 8) And FC) Or FN Or ((rA Xor v Xor res) And FH) _
			Or (((rA Xor v) And (rA Xor res) And &h80) Shr 5)
		If op = 7 Then
			rF = (rF And Not (FX Or FY)) Or (v And (FX Or FY))
		Else
			rA = res And 255
		End If
	Case 4 : rA = rA And v : rF = z_szp(rA) Or FH
	Case 5 : rA = (rA Xor v) And 255 : rF = z_szp(rA)
	Case 6 : rA = (rA Or v) And 255 : rF = z_szp(rA)
	End Select
End Sub

Function zinc8 (ByVal v As Integer) As Integer
	Dim As Integer res = (v + 1) And 255
	rF = (rF And FC) Or z_sz(res) Or IIf((res And 15) = 0, FH, 0) Or IIf(res = &h80, FPV, 0)
	Return res
End Function

Function zdec8 (ByVal v As Integer) As Integer
	Dim As Integer res = (v - 1) And 255
	rF = (rF And FC) Or z_sz(res) Or FN Or IIf((v And 15) = 0, FH, 0) Or IIf(v = &h80, FPV, 0)
	Return res
End Function

'' CB rotations/shifts: 0 RLC 1 RRC 2 RL 3 RR 4 SLA 5 SRA 6 SLL 7 SRL
Function zrot (ByVal op As Integer, ByVal v As Integer) As Integer
	Dim As Integer res, c
	Select Case op
	Case 0 : c = v Shr 7 : res = ((v Shl 1) Or c) And 255
	Case 1 : c = v And 1 : res = (v Shr 1) Or (c Shl 7)
	Case 2 : c = v Shr 7 : res = ((v Shl 1) Or (rF And FC)) And 255
	Case 3 : c = v And 1 : res = (v Shr 1) Or ((rF And FC) Shl 7)
	Case 4 : c = v Shr 7 : res = (v Shl 1) And 255
	Case 5 : c = v And 1 : res = (v Shr 1) Or (v And &h80)
	Case 6 : c = v Shr 7 : res = ((v Shl 1) Or 1) And 255
	Case 7 : c = v And 1 : res = v Shr 1
	End Select
	rF = z_szp(res) Or c
	Return res
End Function

Sub zadd16 (ByVal v As Integer)
	Dim As Integer hl = zgetHL (), res = hl + v
	rF = (rF And (FS Or FZ Or FPV)) Or ((res Shr 16) And FC) Or (((hl Xor v Xor res) Shr 8) And FH) _
		Or ((res Shr 8) And (FX Or FY))
	zsetHL (res)
End Sub

Sub zadc16 (ByVal v As Integer)
	Dim As Integer hl = zgetHL (), res = hl + v + (rF And FC)
	rF = ((res Shr 16) And FC) Or (((hl Xor v Xor res) Shr 8) And FH) Or ((res Shr 8) And (FS Or FX Or FY)) _
		Or IIf((res And 65535) = 0, FZ, 0) Or (((((hl Xor v) Xor &hFFFF) And (hl Xor res)) Shr 13) And FPV)
	zsetHL (res)
End Sub

Sub zsbc16 (ByVal v As Integer)
	Dim As Integer hl = zgetHL (), res = hl - v - (rF And FC)
	rF = ((res Shr 16) And FC) Or FN Or (((hl Xor v Xor res) Shr 8) And FH) Or ((res Shr 8) And (FS Or FX Or FY)) _
		Or IIf((res And 65535) = 0, FZ, 0) Or ((((hl Xor v) And (hl Xor res)) Shr 13) And FPV)
	zsetHL (res)
End Sub

Sub zdaa ()
	Dim As Integer a = rA, corr = 0, c = rF And FC
	If (rF And FH) OrElse (a And 15) > 9 Then corr = 6
	If c OrElse a > &h99 Then corr Or= &h60 : c = FC
	If rF And FN Then
		rA = (a - corr) And 255
		rF = z_szp(rA) Or c Or FN Or IIf((rF And FH) AndAlso (a And 15) < 6, FH, 0)
	Else
		rA = (a + corr) And 255
		rF = z_szp(rA) Or c Or IIf((a And 15) > 9, FH, 0)
	End If
End Sub

'' ------------------------------------------------------------ prefixes
Sub zexec_cb ()
	'' zidx <> 0: DD CB d op (zaddr already set from d)
	Dim As Integer op = zfetch (), x = op Shr 6, y = (op Shr 3) And 7, z = op And 7, v, res
	If zidx = 0 AndAlso z = 6 Then zaddr = zgetHL ()
	If zidx Then v = ZRD(zaddr) Else v = zgetr (z, 0)
	Select Case x
	Case 0
		res = zrot (y, v)
	Case 1
		res = v And (1 Shl y)
		rF = (rF And FC) Or FH Or IIf(res = 0, FZ Or FPV, 0) Or (res And FS)
		If zidx OrElse z = 6 Then
			rF Or= (zaddr Shr 8) And (FX Or FY)
		Else
			rF Or= v And (FX Or FY)
		End If
		Exit Sub
	Case 2 : res = v And Not (1 Shl y)
	Case 3 : res = v Or (1 Shl y)
	End Select
	If zidx Then
		ZWR(zaddr, res)
		If z <> 6 Then zsetr (z, res, 0)
	Else
		zsetr (z, res, 0)
	End If
End Sub

Sub zblock (ByVal y As Integer, ByVal z As Integer)
	Dim As Integer hl = (rH Shl 8) Or rL, de = (rD Shl 8) Or rE, bc = (rB Shl 8) Or rC, v, d, n
	d = IIf(y And 1, -1, 1)		'' y 4/6 increment, 5/7 decrement
	Select Case z
	Case 0		'' LDI/LDD/LDIR/LDDR
		v = ZRD(hl) : ZWR(de, v)
		hl = (hl + d) And 65535 : de = (de + d) And 65535 : bc = (bc - 1) And 65535
		n = (v + rA) And 255
		rF = (rF And (FS Or FZ Or FC)) Or IIf(bc, FPV, 0) Or (n And FX) Or ((n Shl 4) And FY)
		rH = hl Shr 8 : rL = hl And 255 : rD = de Shr 8 : rE = de And 255 : rB = bc Shr 8 : rC = bc And 255
		If y >= 6 AndAlso bc Then rPC = (rPC - 2) And 65535
	Case 1		'' CPI/CPD/CPIR/CPDR
		v = ZRD(hl)
		n = (rA - v) And 255
		hl = (hl + d) And 65535 : bc = (bc - 1) And 65535
		rF = (rF And FC) Or FN Or z_sz(n) Or ((rA Xor v Xor n) And FH) Or IIf(bc, FPV, 0)
		rF And= Not (FX Or FY)
		If rF And FH Then n = (n - 1) And 255
		rF Or= (n And FX) Or ((n Shl 4) And FY)
		rH = hl Shr 8 : rL = hl And 255 : rB = bc Shr 8 : rC = bc And 255
		If y >= 6 AndAlso bc <> 0 AndAlso (rF And FZ) = 0 Then rPC = (rPC - 2) And 65535
	Case 2		'' INI/IND/INIR/INDR
		v = zin (bc)
		ZWR(hl, v)
		hl = (hl + d) And 65535
		rB = (rB - 1) And 255
		rF = z_sz(rB) Or FN
		rH = hl Shr 8 : rL = hl And 255
		If y >= 6 AndAlso rB Then rPC = (rPC - 2) And 65535
	Case 3		'' OUTI/OUTD/OTIR/OTDR: B is decremented before the port goes out
		v = ZRD(hl)
		rB = (rB - 1) And 255
		zout ((rB Shl 8) Or rC, v)
		hl = (hl + d) And 65535
		rF = z_sz(rB) Or FN
		rH = hl Shr 8 : rL = hl And 255
		If y >= 6 AndAlso rB Then rPC = (rPC - 2) And 65535
	End Select
End Sub

Sub zexec_ed ()
	Dim As Integer op = zfetch (), x = op Shr 6, y = (op Shr 3) And 7, z = op And 7
	Dim As Integer p = y Shr 1, q = y And 1, v, nn
	zidx = 0
	If x = 1 Then
		Select Case z
		Case 0
			v = zin ((rB Shl 8) Or rC)
			If y <> 6 Then zsetr (y, v)
			rF = (rF And FC) Or z_szp(v)
		Case 1
			zout ((rB Shl 8) Or rC, IIf(y = 6, 0, zgetr (y)))
		Case 2
			If q = 0 Then zsbc16 (zgetrp (p)) Else zadc16 (zgetrp (p))
		Case 3
			nn = zfetch16 ()
			If q = 0 Then zwr16 (nn, zgetrp (p)) Else zsetrp (p, zrd16 (nn))
		Case 4
			v = rA : rA = 0 : zalu (2, v)
		Case 5
			rPC = zpop () : iff1 = iff2
		Case 6
			imode = IIf(y And 2, IIf(y And 1, 2, 1), 0)
		Case 7
			Select Case y
			Case 0 : rI = rA
			Case 1 : rR = rA
			Case 2 : rA = rI : rF = (rF And FC) Or z_sz(rA) Or IIf(iff2, FPV, 0)
			Case 3 : rA = rR And 255 : rF = (rF And FC) Or z_sz(rA) Or IIf(iff2, FPV, 0)
			Case 4		'' RRD
				nn = (rH Shl 8) Or rL : v = ZRD(nn)
				ZWR(nn, (v Shr 4) Or ((rA And 15) Shl 4))
				rA = (rA And &hF0) Or (v And 15)
				rF = (rF And FC) Or z_szp(rA)
			Case 5		'' RLD
				nn = (rH Shl 8) Or rL : v = ZRD(nn)
				ZWR(nn, ((v Shl 4) And &hF0) Or (rA And 15))
				rA = (rA And &hF0) Or (v Shr 4)
				rF = (rF And FC) Or z_szp(rA)
			End Select
		End Select
	ElseIf x = 2 AndAlso y >= 4 AndAlso z <= 3 Then
		zblock (y, z)
	End If
	'' anything else: NOP (NONI)
End Sub

'' ------------------------------------------------------------ one instruction
Sub z80_step ()
	Dim As Integer op, x, y, z, p, q, v, nn, d, t
	zidx = 0
	op = zfetch ()
	rR = (rR And &h80) Or ((rR + 1) And &h7F)
	Do While op = &hDD OrElse op = &hFD
		zidx = IIf(op = &hDD, 1, 2)
		op = zfetch ()
	Loop
	If op = &hED Then zexec_ed () : Exit Sub
	If op = &hCB Then
		If zidx Then zaddr = (zgetHL () + zfetchd ()) And 65535
		zexec_cb ()
		Exit Sub
	End If

	x = op Shr 6 : y = (op Shr 3) And 7 : z = op And 7 : p = y Shr 1 : q = y And 1

	'' (HL) operand: compute the address (fetching d when indexed)
	If (x = 1 AndAlso (y = 6 OrElse z = 6) AndAlso op <> &h76) OrElse (x = 2 AndAlso z = 6) _
		OrElse (x = 0 AndAlso y = 6 AndAlso z >= 4 AndAlso z <= 6) Then
		If zidx Then zaddr = (zgetHL () + zfetchd ()) And 65535 Else zaddr = (rH Shl 8) Or rL
	End If

	Select Case x
	Case 0
		Select Case z
		Case 0
			Select Case y
			Case 0
			Case 1
				Swap rA, rA_ : Swap rF, rF_
			Case 2
				d = zfetchd () : rB = (rB - 1) And 255
				If rB Then rPC = (rPC + d) And 65535
			Case 3
				d = zfetchd () : rPC = (rPC + d) And 65535
			Case Else
				d = zfetchd ()
				If zcond (y - 4) Then rPC = (rPC + d) And 65535
			End Select
		Case 1
			If q = 0 Then zsetrp (p, zfetch16 ()) Else zadd16 (zgetrp (p))
		Case 2
			Select Case y
			Case 0 : ZWR((rB Shl 8) Or rC, rA)
			Case 1 : rA = ZRD((rB Shl 8) Or rC)
			Case 2 : ZWR((rD Shl 8) Or rE, rA)
			Case 3 : rA = ZRD((rD Shl 8) Or rE)
			Case 4 : zwr16 (zfetch16 (), zgetHL ())
			Case 5 : zsetHL (zrd16 (zfetch16 ()))
			Case 6 : ZWR(zfetch16 (), rA)
			Case 7 : rA = ZRD(zfetch16 ())
			End Select
		Case 3
			If q = 0 Then zsetrp (p, zgetrp (p) + 1) Else zsetrp (p, zgetrp (p) - 1)
		Case 4 : zsetr (y, zinc8 (zgetr (y)))
		Case 5 : zsetr (y, zdec8 (zgetr (y)))
		Case 6
			v = zfetch () : zsetr (y, v)
		Case 7
			Select Case y
			Case 0 : t = rA Shr 7 : rA = ((rA Shl 1) Or t) And 255
				rF = (rF And (FS Or FZ Or FPV)) Or t Or (rA And (FX Or FY))
			Case 1 : t = rA And 1 : rA = (rA Shr 1) Or (t Shl 7)
				rF = (rF And (FS Or FZ Or FPV)) Or t Or (rA And (FX Or FY))
			Case 2 : t = rA Shr 7 : rA = ((rA Shl 1) Or (rF And FC)) And 255
				rF = (rF And (FS Or FZ Or FPV)) Or t Or (rA And (FX Or FY))
			Case 3 : t = rA And 1 : rA = (rA Shr 1) Or ((rF And FC) Shl 7)
				rF = (rF And (FS Or FZ Or FPV)) Or t Or (rA And (FX Or FY))
			Case 4 : zdaa ()
			Case 5 : rA = rA Xor 255
				rF = (rF And (FS Or FZ Or FPV Or FC)) Or FH Or FN Or (rA And (FX Or FY))
			Case 6 : rF = (rF And (FS Or FZ Or FPV)) Or FC Or (rA And (FX Or FY))
			Case 7 : rF = ((rF And (FS Or FZ Or FPV Or FC)) Or ((rF And FC) Shl 4) Or (rA And (FX Or FY))) Xor FC
			End Select
		End Select
	Case 1
		If op = &h76 Then
			zhalted = -1 : rPC = (rPC - 1) And 65535
		ElseIf y = 6 Then
			ZWR(zaddr, zgetr (z, 0))
		ElseIf z = 6 Then
			zsetr (y, ZRD(zaddr), 0)
		Else
			zsetr (y, zgetr (z))
		End If
	Case 2
		zalu (y, zgetr (z))
	Case 3
		Select Case z
		Case 0
			If zcond (y) Then rPC = zpop ()
		Case 1
			If q = 0 Then
				zsetrp (p, zpop (), -1)
			Else
				Select Case p
				Case 0 : rPC = zpop ()
				Case 1 : Swap rB, rB_ : Swap rC, rC_ : Swap rD, rD_ : Swap rE, rE_ : Swap rH, rH_ : Swap rL, rL_
				Case 2 : rPC = zgetHL ()
				Case 3 : zSP = zgetHL ()
				End Select
			End If
		Case 2
			nn = zfetch16 () : If zcond (y) Then rPC = nn
		Case 3
			Select Case y
			Case 0 : rPC = zfetch16 ()
			Case 2 : v = zfetch () : zout ((rA Shl 8) Or v, rA)
			Case 3 : v = zfetch () : rA = zin ((rA Shl 8) Or v)
			Case 4 : nn = zrd16 (zSP) : zwr16 (zSP, zgetHL ()) : zsetHL (nn)
			Case 5 : Swap rD, rH : Swap rE, rL
			Case 6 : iff1 = 0 : iff2 = 0
			Case 7 : iff1 = 1 : iff2 = 1
			End Select
		Case 4
			nn = zfetch16 ()
			If zcond (y) Then zpush (rPC) : rPC = nn
		Case 5
			If q = 0 Then
				zpush (zgetrp (p, -1))
			ElseIf p = 0 Then
				nn = zfetch16 () : zpush (rPC) : rPC = nn
			End If
		Case 6
			zalu (y, zfetch ())
		Case 7
			zpush (rPC) : rPC = y * 8
		End Select
	End Select
End Sub

'' Call a routine: runs until it returns to the sentinel address. Returns 0 when
'' it returned, -1 when it ran too long (maxsteps).
Const Z80_SENTINEL = &hFFFF

Function z80_call (ByVal addr As Integer, ByVal maxsteps As Integer = 2000000) As Integer
	zpush (Z80_SENTINEL)
	rPC = addr And 65535
	zhalted = 0
	Do While rPC <> Z80_SENTINEL
		z80_step ()
		maxsteps -= 1
		If maxsteps <= 0 OrElse zhalted Then Return -1
	Loop
	Return 0
End Function

Sub z80_reset ()
	z80_init_tables ()
	rA = &hFF : rF = &hFF : rB = 0 : rC = 0 : rD = 0 : rE = 0 : rH = 0 : rL = 0
	rIX = 0 : rIY = 0 : zSP = &hFFF0 : rPC = 0 : rI = 0 : rR = 0 : iff1 = 0 : iff2 = 0 : imode = 0
End Sub
