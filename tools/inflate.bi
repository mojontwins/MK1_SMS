'' inflate.bi - minimal raw DEFLATE / gzip decoder for FreeBASIC (no zlib needed)
'' Used by vgm2psg.bas to read .vgz files. Public domain style, written for AGNES-SMS.
''
'' Function gunzip(src() As UByte, dst() As UByte) As Integer
''   src: whole .gz file. dst: resized to the decompressed size. Returns 0 if OK.

Type InflState
	src As UByte Ptr
	srclen As Integer
	pos As Integer
	bitbuf As ULong
	bitcnt As Integer
	outp As UByte Ptr
	outlen As Integer
	outcap As Integer
	err As Integer
End Type

Type HuffT
	counts(15) As Short
	symbols(287) As Short
End Type

Private Sub inf_put(ByRef s As InflState, b As UByte)
	If s.outlen >= s.outcap Then
		s.outcap = s.outcap * 2 + 65536
		s.outp = Reallocate(s.outp, s.outcap)
	End If
	s.outp[s.outlen] = b
	s.outlen += 1
End Sub

Private Function inf_bits(ByRef s As InflState, n As Integer) As Integer
	Dim v As ULong
	Do While s.bitcnt < n
		If s.pos >= s.srclen Then s.err = 1 : Return 0
		s.bitbuf Or= CULng(s.src[s.pos]) Shl s.bitcnt
		s.pos += 1
		s.bitcnt += 8
	Loop
	v = s.bitbuf And ((1UL Shl n) - 1)
	s.bitbuf Shr= n
	s.bitcnt -= n
	Return v
End Function

Private Sub huff_build(ByRef h As HuffT, lengths() As Short, n As Integer)
	Dim offs(15) As Short, i As Integer
	For i = 0 To 15 : h.counts(i) = 0 : Next
	For i = 0 To n - 1 : h.counts(lengths(i)) += 1 : Next
	h.counts(0) = 0
	offs(1) = 0
	For i = 1 To 14 : offs(i + 1) = offs(i) + h.counts(i) : Next
	For i = 0 To n - 1
		If lengths(i) Then h.symbols(offs(lengths(i))) = i : offs(lengths(i)) += 1
	Next
End Sub

Private Function huff_decode(ByRef s As InflState, ByRef h As HuffT) As Integer
	Dim code As Integer = 0, first As Integer = 0, index As Integer = 0, l As Integer, cnt As Integer
	For l = 1 To 15
		code Or= inf_bits(s, 1)
		cnt = h.counts(l)
		If code - cnt < first Then Return h.symbols(index + (code - first))
		index += cnt
		first += cnt
		first Shl= 1
		code Shl= 1
	Next
	s.err = 2
	Return 0
End Function

Private Function inf_block(ByRef s As InflState, ByRef lit As HuffT, ByRef dist As HuffT) As Integer
	Static lbase(28) As Short = {3,4,5,6,7,8,9,10,11,13,15,17,19,23,27,31,35,43,51,59,67,83,99,115,131,163,195,227,258}
	Static lext(28) As Short = {0,0,0,0,0,0,0,0,1,1,1,1,2,2,2,2,3,3,3,3,4,4,4,4,5,5,5,5,0}
	Static dbase(29) As Long = {1,2,3,4,5,7,9,13,17,25,33,49,65,97,129,193,257,385,513,769,1025,1537,2049,3073,4097,6145,8193,12289,16385,24577}
	Static dext(29) As Short = {0,0,0,0,1,1,2,2,3,3,4,4,5,5,6,6,7,7,8,8,9,9,10,10,11,11,12,12,13,13}
	Dim sym As Integer, ln As Integer, d As Integer, i As Integer
	Do
		sym = huff_decode(s, lit)
		If s.err Then Return 1
		If sym < 256 Then
			inf_put(s, sym)
		ElseIf sym = 256 Then
			Return 0
		Else
			sym -= 257
			If sym > 28 Then s.err = 3 : Return 1
			ln = lbase(sym) + inf_bits(s, lext(sym))
			sym = huff_decode(s, dist)
			If sym > 29 Then s.err = 3 : Return 1
			d = dbase(sym) + inf_bits(s, dext(sym))
			If d > s.outlen Then s.err = 4 : Return 1
			For i = 1 To ln : inf_put(s, s.outp[s.outlen - d]) : Next
		End If
	Loop
End Function

Private Function inf_raw(ByRef s As InflState) As Integer
	Dim final As Integer, btype As Integer, i As Integer
	Dim lit As HuffT, dist As HuffT
	Dim lens(319) As Short
	Static clorder(18) As Short = {16,17,18,0,8,7,9,6,10,5,11,4,12,3,13,2,14,1,15}
	Do
		final = inf_bits(s, 1)
		btype = inf_bits(s, 2)
		If s.err Then Return 1
		Select Case btype
		Case 0
			s.bitbuf = 0 : s.bitcnt = 0
			If s.pos + 4 > s.srclen Then Return 1
			Dim ln As Integer = s.src[s.pos] Or (s.src[s.pos + 1] Shl 8)
			s.pos += 4
			If s.pos + ln > s.srclen Then Return 1
			For i = 0 To ln - 1 : inf_put(s, s.src[s.pos + i]) : Next
			s.pos += ln
		Case 1
			Dim fl(287) As Short, fd(29) As Short
			For i = 0 To 143 : fl(i) = 8 : Next
			For i = 144 To 255 : fl(i) = 9 : Next
			For i = 256 To 279 : fl(i) = 7 : Next
			For i = 280 To 287 : fl(i) = 8 : Next
			For i = 0 To 29 : fd(i) = 5 : Next
			huff_build(lit, fl(), 288)
			huff_build(dist, fd(), 30)
			If inf_block(s, lit, dist) Then Return 1
		Case 2
			Dim hlit As Integer = inf_bits(s, 5) + 257
			Dim hdist As Integer = inf_bits(s, 5) + 1
			Dim hclen As Integer = inf_bits(s, 4) + 4
			Dim cl(18) As Short, clh As HuffT
			For i = 0 To 18 : cl(i) = 0 : Next
			For i = 0 To hclen - 1 : cl(clorder(i)) = inf_bits(s, 3) : Next
			huff_build(clh, cl(), 19)
			Dim n As Integer = 0, sym As Integer, prev As Integer, rep As Integer
			For i = 0 To 319 : lens(i) = 0 : Next
			Do While n < hlit + hdist
				sym = huff_decode(s, clh)
				If s.err Then Return 1
				If sym < 16 Then
					lens(n) = sym : n += 1
				Else
					prev = 0
					If sym = 16 Then
						If n = 0 Then Return 1
						prev = lens(n - 1) : rep = 3 + inf_bits(s, 2)
					ElseIf sym = 17 Then
						rep = 3 + inf_bits(s, 3)
					Else
						rep = 11 + inf_bits(s, 7)
					End If
					Do While rep > 0 And n < 320 : lens(n) = prev : n += 1 : rep -= 1 : Loop
				End If
			Loop
			Dim ll(287) As Short, dl(29) As Short
			For i = 0 To 287 : ll(i) = 0 : Next
			For i = 0 To hlit - 1 : ll(i) = lens(i) : Next
			For i = 0 To 29 : dl(i) = 0 : Next
			For i = 0 To hdist - 1 : dl(i) = lens(hlit + i) : Next
			huff_build(lit, ll(), 288)
			huff_build(dist, dl(), 30)
			If inf_block(s, lit, dist) Then Return 1
		Case Else
			Return 1
		End Select
	Loop Until final
	Return 0
End Function

Function gunzip(src() As UByte, dst() As UByte) As Integer
	Dim s As InflState
	Dim n As Integer = UBound(src) + 1
	If n < 18 OrElse src(0) <> &h1F OrElse src(1) <> &h8B OrElse src(2) <> 8 Then Return 1
	Dim flg As Integer = src(3)
	s.src = @src(0) : s.srclen = n : s.pos = 10
	If flg And 4 Then s.pos += 2 + (src(s.pos) Or (src(s.pos + 1) Shl 8))
	If flg And 8 Then Do While src(s.pos) : s.pos += 1 : Loop : s.pos += 1
	If flg And 16 Then Do While src(s.pos) : s.pos += 1 : Loop : s.pos += 1
	If flg And 2 Then s.pos += 2
	If inf_raw(s) Or s.err Then Deallocate(s.outp) : Return 2
	ReDim dst(s.outlen - 1)
	For i As Integer = 0 To s.outlen - 1 : dst(i) = s.outp[i] : Next
	Deallocate(s.outp)
	Return 0
End Function
