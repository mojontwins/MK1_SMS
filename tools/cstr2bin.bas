'' cstr2bin.bas - move the strings of a C header to a data bank (MK1_SMS)
''
'' Reads a C header like an AGNES custom_texts.h and writes:
''   * out.bin: every string of the form
''         const unsigned char NAME [] = "..." "..." ... ;
''     one after the other, each ending in a 0 byte;
''   * out.h: the header again, with each of those declarations replaced by
''         #define NAME ((const unsigned char *) (BASE + offset))
''     and everything else as it was (pointer tables, other arrays...).
''
'' out.bin goes in the librarian list (e.g. "texts data/texts.bin"), and BASE
'' is its address in the bank (LIB_TEXTS_ADDR). The game must map the bank
'' (bankswitch (LIB_TEXTS_BANK)) before reading the strings.
''
'' #ifdef / #ifndef / #else / #endif are resolved with the -D names given, so
'' only one language goes to the bank (other preprocessor lines are kept).
''
'' usage: cstr2bin in.h out.bin out.h BASE [-D NAME ...]
''
'' Build: fbc cstr2bin.bas

#include once "string.bi"

Sub usage()
	Print "cstr2bin - C header strings -> data bank binary + header (MK1_SMS)"
	Print "usage: cstr2bin in.h out.bin out.h BASE [-D NAME ...]"
	End 1
End Sub

If Command(4) = "" Then usage()
Dim As String fin = Command(1), fbin = Command(2), fh = Command(3), base_ = Command(4)
Dim Shared defs(63) As String, ndefs As Integer
Dim As Integer argi = 5
Do While Command(argi) <> ""
	If Command(argi) = "-D" Then
		argi += 1 : defs(ndefs) = Command(argi) : ndefs += 1
	ElseIf Left(Command(argi), 2) = "-D" Then
		defs(ndefs) = Mid(Command(argi), 3) : ndefs += 1
	Else
		usage()
	End If
	argi += 1
Loop

Function isdef(n As String) As Integer
	For i As Integer = 0 To ndefs - 1
		If defs(i) = n Then Return -1
	Next
	Return 0
End Function

'' ---------------------------------------------------------------- read
Dim As String src = "", ln
Dim As Integer f = FreeFile
If Open(fin For Input As #f) Then Print "Fatal: can't open "; fin : End 1
'' preprocessor conditionals first, line by line
Dim As Integer active(63), depth = 0, taken(63)
active(0) = -1
Do Until Eof(f)
	Line Input #f, ln
	Dim t As String = Trim(ln, Any Chr(9, 32, 13))
	If Left(t, 1) = "#" Then
		Dim d As String = Trim(Mid(t, 2), Any Chr(9, 32))
		Dim w As String = d, rest As String = ""
		Dim sp As Integer = InStr(d, Any Chr(9, 32))
		If sp Then w = Left(d, sp - 1) : rest = Trim(Mid(d, sp + 1), Any Chr(9, 32))
		Select Case w
		Case "ifdef", "ifndef"
			Dim c As Integer = isdef(rest)
			If w = "ifndef" Then c = Not c
			depth += 1 : active(depth) = active(depth - 1) AndAlso c : taken(depth) = c
			Continue Do
		Case "else"
			active(depth) = active(depth - 1) AndAlso (Not taken(depth))
			Continue Do
		Case "endif"
			depth -= 1
			Continue Do
		End Select
	End If
	If active(depth) Then src &= ln & Chr(10)
Loop
Close #f

'' ---------------------------------------------------------------- scan
Dim Shared bin_() As UByte, nb As Integer
ReDim bin_(4095)
Sub bput(b As Integer)
	If nb > UBound(bin_) Then ReDim Preserve bin_(nb * 2 + 4096)
	bin_(nb) = b And 255 : nb += 1
End Sub

Dim As String outs = ""
Dim As Integer p = 1, nstr = 0
Const DECL = "const unsigned char "
Do
	Dim q As Integer = InStr(p, src, DECL)
	If q = 0 Then outs &= Mid(src, p) : Exit Do
	'' NAME [] = "
	Dim r As Integer = q + Len(DECL)
	Dim nm As String = ""
	Do While r <= Len(src) AndAlso InStr("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_", Mid(src, r, 1))
		nm &= Mid(src, r, 1) : r += 1
	Loop
	Dim s As Integer = r
	Do While Mid(src, s, 1) = " " OrElse Mid(src, s, 1) = Chr(9) : s += 1 : Loop
	Dim isstr As Integer = 0
	If Mid(src, s, 1) = "[" Then
		Dim e As Integer = InStr(s, src, "]")
		If e AndAlso Trim(Mid(src, s + 1, e - s - 1)) = "" Then
			s = e + 1
			Do While InStr(" " & Chr(9, 10, 13), Mid(src, s, 1)) : s += 1 : Loop
			If Mid(src, s, 1) = "=" Then
				s += 1
				Do While InStr(" " & Chr(9, 10, 13), Mid(src, s, 1)) : s += 1 : Loop
				If Mid(src, s, 1) = Chr(34) Then isstr = -1
			End If
		End If
	End If
	If isstr = 0 OrElse nm = "" Then
		outs &= Mid(src, p, r - p) : p = r
		Continue Do
	End If
	'' string literals up to ';'
	Dim offs As Integer = nb
	Do
		Dim ch As String = Mid(src, s, 1)
		If ch = ";" Then s += 1 : Exit Do
		If s > Len(src) Then Print "Fatal: "; nm; ": no ; at the end" : End 1
		If ch = Chr(34) Then
			s += 1
			Do
				ch = Mid(src, s, 1)
				If ch = Chr(34) Then s += 1 : Exit Do
				If ch = "\" Then
					s += 1 : ch = Mid(src, s, 1)
					Select Case ch
					Case "n" : bput(10)
					Case "t" : bput(9)
					Case "0" : bput(0)
					Case "x"
						Dim hx As String = ""
						Do While InStr("0123456789abcdefABCDEF", Mid(src, s + 1, 1)) AndAlso Len(hx) < 2
							s += 1 : hx &= Mid(src, s, 1)
						Loop
						bput(ValInt("&h" & hx))
					Case Else : bput(Asc(ch))
					End Select
				ElseIf ch = Chr(10) OrElse s > Len(src) Then
					Print "Fatal: "; nm; ": string not closed" : End 1
				Else
					bput(Asc(ch))
				End If
				s += 1
			Loop
		ElseIf InStr(" " & Chr(9, 10, 13), ch) Then
			s += 1
		ElseIf Mid(src, s, 2) = "//" Then
			Do While s <= Len(src) AndAlso Mid(src, s, 1) <> Chr(10) : s += 1 : Loop
		Else
			Print "Fatal: "; nm; ": unexpected "; ch : End 1
		End If
	Loop
	bput(0)
	nstr += 1
	outs &= Mid(src, p, q - p) & "#define " & nm & " ((const unsigned char *) (" & base_ & " + " & offs & "))"
	p = s
Loop

'' ---------------------------------------------------------------- write
f = FreeFile
Kill fbin
If Open(fbin For Binary Access Write As #f) Then Print "Fatal: can't write "; fbin : End 1
If nb Then
	ReDim Preserve bin_(nb - 1)
	Put #f, , bin_()
End If
Close #f

f = FreeFile
Kill fh
If Open(fh For Output As #f) Then Print "Fatal: can't write "; fh : End 1
Print #f, "// Generated by cstr2bin from "; fin; " - edit that file, not this one."
Print #f, "// The strings are in "; fbin; " (a data bank), at "; base_; " + offset."
Print #f, outs;
Close #f

Print "cstr2bin: "; nstr; " strings, "; nb; " bytes"
End 0
