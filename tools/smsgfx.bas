'' smsgfx.bas - graphics converter for MK1_SMS (Sega Master System, mode 4)
''
'' Reads PNG images and a small script, and writes:
''   * background patterns  (.bin, 4bpp planar, 32 bytes per 8x8 tile)
''   * sprite patterns      (.bin, loaded at VRAM $2000 = tiles 256..511)
''   * a C header with the two palettes, the metatile maps and the metasprites
''
'' Colours are snapped to the SMS's 64 (2 bits per channel). Palette 1 is the
'' sprite palette (index 0 = transparent). Background tiles use palette 0 or,
'' when all their colours are in it, palette 1 - so the sprite colours don't
'' cost background slots. If palette 0 still needs more than 16 colours, the
'' least used ones are merged into their nearest neighbours (with a report).
'' Background tiles are deduplicated with H/V flips (the name table can flip);
'' sprite tiles only exactly (SMS sprites can't flip).
''
'' Script (one command per line, # = comment, coordinates in pixels):
''   TRANSPARENT r, g, b         sprite backdrop colour (default: pixel 0,0 of
''                               the first image used with SPRITES)
''   SPRPAL r,g,b r,g,b ...      fixed order for sprite palette colours 1..15
''   OPEN file.png
''   CHARSET label, x, y, cols, rows       8x8 chars, in order, no dedupe,
''                                         always palette 0 (text is printed
''                                         with attribute 0) (#define label_FIRST)
''   METATILES label, x, y, cols, rows     16x16 metatiles -> label_tmaps[]:
''                                         8 bytes each = 4 name-table words
''                                         TL TR BL BR (lo = tile, hi = flags)
''   SPRCHARSET label, x, y, cols, rows    8x8 sprite tiles, in order, no
''                                         dedupe (#define LABEL_FIRST = first
''                                         sprite tile), e.g. HUD digits
''   SPRITES label, x, y, w, h, cols, rows, dx, dy
''                                         metasprites of w x h chars each,
''                                         cols x rows cells -> label_NN[] =
''                                         {dx, dy, tile, ...} 0x80
''   PALVARIANT name, remap.png            extra palette pair: remap.png has
''                                         base colours in row 0 and their
''                                         replacements in row 1 (one column
''                                         per colour; unlisted colours stay).
''                                         -> sms_pal_bg_name, sms_pal_spr_name
''   OUTPUT bg.bin, spr.bin, out.h
''
'' Build: fbc smsgfx.bas pnginterface.bas
'' (Linux: pnginterface.bas picks libpng 1.6, see FINDINGS.md)

#include once "fbgfx.bi"
#include once "pnginterface.bi"
#include once "string.bi"

Const MAXT = 1024

'' ---------------------------------------------------------------- image
Dim Shared img As FB.IMAGE Ptr
Dim Shared imgname As String

Function pix(x As Integer, y As Integer) As ULong
	Dim p As UByte Ptr = CPtr(UByte Ptr, img) + SizeOf(FB.IMAGE) + y * img->pitch + x * 4
	Return (CULng(p[2]) Shl 16) Or (CULng(p[1]) Shl 8) Or p[0]     '' RGB (FB is BGRA)
End Function

Function snap(c As ULong) As Integer       '' -> SMS colour byte --BBGGRR
	Dim As Integer r = (c Shr 16) And 255, g = (c Shr 8) And 255, b = c And 255
	Return ((r + 42) \ 85) Or (((g + 42) \ 85) Shl 2) Or (((b + 42) \ 85) Shl 4)
End Function

Function smsrgb(s As Integer) As String
	Return "(" & (s And 3) * 85 & "," & ((s Shr 2) And 3) * 85 & "," & ((s Shr 4) And 3) * 85 & ")"
End Function

Function dist(a As Integer, b As Integer) As Integer
	Dim As Integer dr = (a And 3) - (b And 3), dg = ((a Shr 2) And 3) - ((b Shr 2) And 3), db = ((a Shr 4) And 3) - ((b Shr 4) And 3)
	Return dr * dr * 3 + dg * dg * 4 + db * db * 2
End Function

'' ---------------------------------------------------------------- raw cuts
'' Every 8x8 cut is stored as 64 SMS colours first; palettes are decided once
'' all cuts are known, then tiles are encoded.
Type Cut
	c(63) As Integer      '' SMS colour, or -1 = transparent (sprites)
	isspr As Integer
	pal As Integer        '' 0/1 chosen palette
	idx(63) As Integer    '' palette indices after assignment
	tile As Integer       '' final tile number
	flags As Integer      '' NT flags (bg): bit1 hflip, bit2 vflip
	empty As Integer      '' sprites: fully transparent
	force0 As Integer     '' charsets: always palette 0 (printed with a fixed attribute)
End Type
Dim Shared cuts(4095) As Cut
Dim Shared ncuts As Integer

Dim Shared transp As Integer = -1, transp_set As Integer
Dim Shared varname(15) As String, varfrom(15, 63) As Integer, varto(15, 63) As Integer, varn(15) As Integer, nvar As Integer
Dim Shared sprpal_fixed(15) As Integer, nsprfixed As Integer

Function make_cut(x0 As Integer, y0 As Integer, isspr As Integer) As Integer
	Dim As Integer i = ncuts, x, y
	ncuts += 1
	With cuts(i)
		.isspr = isspr : .empty = -1
		For y = 0 To 7
			For x = 0 To 7
				Dim As ULong p = pix(x0 + x, y0 + y)
				If isspr AndAlso p = transp Then
					.c(y * 8 + x) = -1
				Else
					.c(y * 8 + x) = snap(p)
					.empty = 0
				End If
			Next
		Next
	End With
	Return i
End Function

'' ---------------------------------------------------------------- script items
Type Item
	kind As Integer       '' 1 charset, 2 metatiles, 3 sprites, 4 sprite charset
	label As String
	first As Integer      '' first cut index
	n As Integer          '' cells
	w As Integer          '' sprite cell size (chars)
	h As Integer
	dx As Integer
	dy As Integer
End Type
Dim Shared items(255) As Item, nitems As Integer

'' ---------------------------------------------------------------- palettes
Dim Shared pal(1, 15) As Integer, npal(1) As Integer
Dim Shared remap0(63) As Integer       '' colour merges for palette 0

Function pal_find(p As Integer, c As Integer) As Integer
	For i As Integer = 0 To npal(p) - 1
		If pal(p, i) = c Then Return i
	Next
	Return -1
End Function

Sub build_palettes()
	Dim As Integer i, k, c, cnt1(63), cnt0(63)
	'' palette 1: transparent slot + sprite colours (fixed order first)
	npal(1) = 1 : pal(1, 0) = snap(transp)
	For k = 0 To nsprfixed - 1
		If pal_find(1, sprpal_fixed(k)) < 0 Then pal(1, npal(1)) = sprpal_fixed(k) : npal(1) += 1
	Next
	For i = 0 To ncuts - 1
		If cuts(i).isspr Then
			For k = 0 To 63
				c = cuts(i).c(k)
				If c >= 0 Then cnt1(c) += 1
			Next
		End If
	Next
	For c = 0 To 63
		If cnt1(c) AndAlso pal_find(1, c) < 0 Then
			If npal(1) >= 16 Then Print #99, "Fatal: sprites use more than 15 colours" : End 1
			pal(1, npal(1)) = c : npal(1) += 1
		End If
	Next
	'' background: tiles whose colours are all in palette 1 use it
	For i = 0 To ncuts - 1
		If cuts(i).isspr = 0 Then
			Dim ok As Integer = Not cuts(i).force0
			If ok Then
				For k = 0 To 63
					If pal_find(1, cuts(i).c(k)) < 0 Then ok = 0 : Exit For
				Next
			End If
			cuts(i).pal = IIf(ok, 1, 0)
			If ok = 0 Then
				For k = 0 To 63 : cnt0(cuts(i).c(k)) += 1 : Next
			End If
		End If
	Next
	'' palette 0, most used first; merge the rest if > 16
	For c = 0 To 63 : remap0(c) = c : Next
	Dim As Integer used(63), nused = 0
	For c = 0 To 63
		If cnt0(c) Then used(nused) = c : nused += 1
	Next
	'' sort by count desc
	For i = 0 To nused - 2
		For k = i + 1 To nused - 1
			If cnt0(used(k)) > cnt0(used(i)) Then Swap used(i), used(k)
		Next
	Next
	'' black first if present (tile 0 backdrop look)
	For i = 0 To nused - 1
		If used(i) = 0 Then
			For k = i To 1 Step -1 : used(k) = used(k - 1) : Next
			used(0) = 0
			Exit For
		End If
	Next
	npal(0) = 0
	For i = 0 To nused - 1
		If npal(0) < 16 Then
			pal(0, npal(0)) = used(i) : npal(0) += 1
		Else
			Dim As Integer best = 0, bd = 999
			For k = 0 To 15
				If dist(used(i), pal(0, k)) < bd Then bd = dist(used(i), pal(0, k)) : best = k
			Next
			remap0(used(i)) = pal(0, best)
			Print #99, "Warning: background palette full: "; smsrgb(used(i)); " ("; cnt0(used(i)); " px) -> "; smsrgb(pal(0, best))
		End If
	Next
	If npal(0) = 0 Then npal(0) = 1 : pal(0, 0) = 0
End Sub

'' ---------------------------------------------------------------- tile pool
Dim Shared bgpat(MAXT - 1, 31) As UByte, nbg As Integer
Dim Shared sppat(255, 31) As UByte, nsp As Integer

Sub encode(cu As Cut, p() As Integer, fl As Integer)
	'' p(0..63) = palette index per pixel with flips applied
	Dim As Integer x, y, sx, sy
	For y = 0 To 7
		For x = 0 To 7
			sx = IIf(fl And 2, 7 - x, x) : sy = IIf(fl And 4, 7 - y, y)
			p(y * 8 + x) = cu.idx(sy * 8 + sx)
		Next
	Next
End Sub

Sub pack(p() As Integer, b() As UByte)
	For y As Integer = 0 To 7
		For pl As Integer = 0 To 3
			Dim v As Integer = 0
			For x As Integer = 0 To 7
				If (p(y * 8 + x) Shr pl) And 1 Then v Or= &h80 Shr x
			Next
			b(y * 4 + pl) = v
		Next
	Next
End Sub

Function bg_add(i As Integer, dedupe As Integer) As Integer
	Dim As Integer p(63), f, t, k
	Dim b(31) As UByte
	With cuts(i)
		For k = 0 To 63
			If .pal = 0 Then .idx(k) = pal_find(0, remap0(.c(k))) Else .idx(k) = pal_find(1, .c(k))
		Next
		If dedupe Then
			For f = 0 To 6 Step 2
				encode(cuts(i), p(), f)
				pack(p(), b())
				For t = 0 To nbg - 1
					Dim same As Integer = -1
					For k = 0 To 31
						If bgpat(t, k) <> b(k) Then same = 0 : Exit For
					Next
					If same Then .tile = t : .flags = f : Return t
				Next
			Next
		End If
		encode(cuts(i), p(), 0)
		pack(p(), b())
		If nbg >= MAXT Then Print #99, "Fatal: too many background tiles" : End 1
		For k = 0 To 31 : bgpat(nbg, k) = b(k) : Next
		.tile = nbg : .flags = 0 : nbg += 1
		Return .tile
	End With
End Function

Function sp_add(i As Integer, dedupe As Integer = -1) As Integer
	Dim As Integer p(63), t, k
	Dim b(31) As UByte
	With cuts(i)
		For k = 0 To 63
			If .c(k) < 0 Then .idx(k) = 0 Else .idx(k) = pal_find(1, .c(k))
		Next
		encode(cuts(i), p(), 0)
		pack(p(), b())
		For t = 0 To IIf(dedupe, nsp - 1, -1)
			Dim same As Integer = -1
			For k = 0 To 31
				If sppat(t, k) <> b(k) Then same = 0 : Exit For
			Next
			If same Then .tile = t : Return t
		Next
		If nsp >= 256 Then Print #99, "Fatal: more than 256 sprite tiles" : End 1
		For k = 0 To 31 : sppat(nsp, k) = b(k) : Next
		.tile = nsp : nsp += 1
		Return .tile
	End With
End Function

'' ---------------------------------------------------------------- script
Function args(s As String, a() As String) As Integer
	Dim As Integer n = 0, i
	Dim t As String = ""
	s = s & ","
	For i = 1 To Len(s)
		Dim ch As String = Mid(s, i, 1)
		If ch = "," OrElse ch = Chr(9) OrElse ch = " " Then
			If Len(t) Then a(n) = t : n += 1 : t = ""
		Else
			t &= ch
		End If
	Next
	Return n
End Function

Function rgbval(r As String, g As String, b As String) As ULong
	Return (CULng(Val(r)) Shl 16) Or (CULng(Val(g)) Shl 8) Or CULng(Val(b))
End Function

ScreenRes 640, 480, 32, , -1     '' GFX_NULL: no window, but image buffers work
Open Cons For Output As #99      '' console output (Print would go to the null screen)
If Command(1) = "" Then
	Print #99, "smsgfx - SMS graphics converter (MK1_SMS)"
	Print #99, "usage: smsgfx script.spt     (see the comments in smsgfx.bas)"
	End 1
End If

Dim As String scr = Command(1), ln, outbg, outsp, outh, a(63)
Dim As Integer f = FreeFile, n, i, k, x, y, cx, cy
Dim As String basedir = ""
If InStrRev(scr, "/") Then basedir = Left(scr, InStrRev(scr, "/"))
If InStrRev(scr, "\") Then basedir = Left(scr, InStrRev(scr, "\"))
If Open(scr For Input As #f) Then Print #99, "Fatal: can't open "; scr : End 1
Do Until EOF(f)
	Line Input #f, ln
	ln = Trim(ln, Any " " & Chr(9) & Chr(13))
	If Len(ln) = 0 OrElse Left(ln, 1) = "#" Then Continue Do
	Dim cmd As String = UCase(Left(ln, InStr(ln & " ", " ") - 1))
	n = args(Mid(ln, Len(cmd) + 1), a())
	Select Case cmd
	Case "OPEN"
		If img Then ImageDestroy img
		imgname = basedir & a(0)
		img = imageread_png(imgname, 32)
		If img = 0 Then Print #99, "Fatal: can't read "; imgname : End 1
	Case "TRANSPARENT"
		transp = rgbval(a(0), a(1), a(2)) : transp_set = -1
	Case "SPRPAL"
		For k = 0 To n - 1 Step 3
			sprpal_fixed(nsprfixed) = snap(rgbval(a(k), a(k + 1), a(k + 2))) : nsprfixed += 1
		Next
	Case "CHARSET", "METATILES"
		With items(nitems)
			.kind = IIf(cmd = "CHARSET", 1, 2) : .label = a(0) : .first = ncuts
			Dim As Integer x0 = Val(a(1)), y0 = Val(a(2)), cols = Val(a(3)), rows = Val(a(4))
			If .kind = 1 Then
				For cy = 0 To rows - 1 : For cx = 0 To cols - 1
					cuts(make_cut(x0 + cx * 8, y0 + cy * 8, 0)).force0 = -1
				Next : Next
				.n = cols * rows
			Else
				For cy = 0 To rows - 1 : For cx = 0 To cols - 1
					make_cut(x0 + cx * 16, y0 + cy * 16, 0)
					make_cut(x0 + cx * 16 + 8, y0 + cy * 16, 0)
					make_cut(x0 + cx * 16, y0 + cy * 16 + 8, 0)
					make_cut(x0 + cx * 16 + 8, y0 + cy * 16 + 8, 0)
				Next : Next
				.n = cols * rows
			End If
		End With
		nitems += 1
	Case "SPRCHARSET"
		If transp_set = 0 Then transp = pix(0, 0) : transp_set = -1
		With items(nitems)
			.kind = 4 : .label = a(0) : .first = ncuts
			Dim As Integer x0 = Val(a(1)), y0 = Val(a(2)), cols = Val(a(3)), rows = Val(a(4))
			For cy = 0 To rows - 1 : For cx = 0 To cols - 1
				make_cut(x0 + cx * 8, y0 + cy * 8, -1)
			Next : Next
			.n = cols * rows
		End With
		nitems += 1
	Case "SPRITES"
		If transp_set = 0 Then transp = pix(0, 0) : transp_set = -1
		With items(nitems)
			.kind = 3 : .label = a(0) : .first = ncuts
			Dim As Integer x0 = Val(a(1)), y0 = Val(a(2)), cols = Val(a(5)), rows = Val(a(6))
			.w = Val(a(3)) : .h = Val(a(4)) : .dx = Val(a(7)) : .dy = Val(a(8))
			For cy = 0 To rows - 1 : For cx = 0 To cols - 1
				For y = 0 To .h - 1 : For x = 0 To .w - 1
					make_cut(x0 + (cx * .w + x) * 8, y0 + (cy * .h + y) * 8, -1)
				Next : Next
			Next : Next
			.n = cols * rows
		End With
		nitems += 1
	Case "PALVARIANT"
		Dim vimg As FB.IMAGE Ptr = imageread_png(basedir & a(1), 32)
		If vimg = 0 Then Print #99, "Fatal: can't read "; basedir & a(1) : End 1
		Dim keep As FB.IMAGE Ptr = img
		img = vimg
		varname(nvar) = a(0) : varn(nvar) = 0
		For x = 0 To img->width - 1
			varfrom(nvar, varn(nvar)) = snap(pix(x, 0))
			varto(nvar, varn(nvar)) = snap(pix(x, 1))
			varn(nvar) += 1
		Next
		nvar += 1
		ImageDestroy vimg
		img = keep
	Case "OUTPUT"
		outbg = basedir & a(0) : outsp = basedir & a(1) : outh = basedir & a(2)
	Case Else
		Print #99, "Fatal: unknown command "; cmd : End 1
	End Select
Loop
Close #f
If outh = "" Then Print #99, "Fatal: no OUTPUT" : End 1

build_palettes()

'' encode: charsets first, in order (fixed indices), then metatiles
For i = 0 To nitems - 1
	If items(i).kind = 1 Then
		For k = 0 To items(i).n - 1 : bg_add(items(i).first + k, 0) : Next
	End If
Next
For i = 0 To nitems - 1
	If items(i).kind = 2 Then
		For k = 0 To items(i).n * 4 - 1 : bg_add(items(i).first + k, -1) : Next
	ElseIf items(i).kind = 4 Then
		For k = 0 To items(i).n - 1 : sp_add(items(i).first + k, 0) : Next
	ElseIf items(i).kind = 3 Then
		For k = 0 To items(i).n * items(i).w * items(i).h - 1
			If cuts(items(i).first + k).empty = 0 Then sp_add(items(i).first + k)
		Next
	End If
Next
If nbg > 256 Then Print #99, "Warning: "; nbg; " background tiles: tiles 256+ share VRAM with sprite tiles"

'' ---------------------------------------------------------------- write
Sub wbin(fn As String, p() As UByte, cnt As Integer)
	Dim g As Integer = FreeFile
	Kill fn
	If Open(fn For Binary Access Write As #g) Then Print #99, "Fatal: can't write "; fn : End 1
	For t As Integer = 0 To cnt - 1
		For k As Integer = 0 To 31 : Put #g, , p(t, k) : Next
	Next
	Close #g
End Sub
wbin(outbg, bgpat(), nbg)
wbin(outsp, sppat(), nsp)

f = FreeFile
Kill outh
Open outh For Output As #f
Print #f, "// Generated by smsgfx (MK1_SMS) from "; scr
Print #f, "// background tiles: "; nbg; "  sprite tiles: "; nsp
Print #f, ""
Print #f, "#define BG_TILES "; nbg
Print #f, "#define SPR_TILES "; nsp
Print #f, ""
For p As Integer = 0 To 1
	Print #f, "const unsigned char "; IIf(p = 0, "sms_pal_bg", "sms_pal_spr"); " [16] = {";
	For k = 0 To 15
		Print #f, " 0x"; Hex(IIf(k < npal(p), pal(p, k), 0), 2); IIf(k < 15, ",", "");
	Next
	Print #f, " };"
Next
Print #f, ""
For k = 0 To nvar - 1
	Print #f, "// palette variant "; varname(k)
	For p As Integer = 0 To 1
		Print #f, "const unsigned char "; IIf(p = 0, "sms_pal_bg_", "sms_pal_spr_"); varname(k); " [16] = {";
		For x = 0 To 15
			Dim c As Integer = IIf(x < npal(p), pal(p, x), 0)
			For y = 0 To varn(k) - 1
				If varfrom(k, y) = c Then c = varto(k, y) : Exit For
			Next
			Print #f, " 0x"; Hex(c, 2); IIf(x < 15, ",", "");
		Next
		Print #f, " };"
	Next
Next
Print #f, ""
For i = 0 To nitems - 1
	With items(i)
		Select Case .kind
		Case 1, 4
			Print #f, "#define "; UCase(.label); "_FIRST "; cuts(.first).tile
		Case 2
			Print #f, "// "; .label; ": "; .n; " metatiles, 4 name-table words each (TL TR BL BR)"
			Print #f, "const unsigned char "; .label; "_tmaps [] = {"
			For k = 0 To .n - 1
				Print #f, Chr(9);
				For x = 0 To 3
					With cuts(items(i).first + k * 4 + x)
						Dim As Integer hi = .flags Or (IIf(.pal = 1, 8, 0)) Or ((.tile Shr 8) And 1)
						Print #f, "0x"; Hex(.tile And 255, 2); ", 0x"; Hex(hi, 2); IIf(k = items(i).n - 1 AndAlso x = 3, "", ", ");
					End With
				Next
				Print #f, "   // "; k
			Next
			Print #f, "};"
			Print #f, ""
		Case 3
			For k = 0 To .n - 1
				Print #f, "const unsigned char "; .label; "_"; Right("0" & k, 2); " [] = {";
				Dim cnt As Integer = 0
				For y = 0 To .h - 1
					For x = 0 To .w - 1
						Dim ci As Integer = .first + (k * .h + y) * .w + x
						If cuts(ci).empty = 0 Then
							Print #f, " "; (x * 8 + .dx) And 255; ", "; (y * 8 + .dy) And 255; ", "; cuts(ci).tile; ",";
							cnt += 1
						End If
					Next
				Next
				Print #f, " 0x80 };"
			Next
			Print #f, ""
		End Select
	End With
Next
Close #f

Print #99, "smsgfx: "; nbg; " bg tiles, "; nsp; " sprite tiles; palette 0: "; npal(0); " colours, palette 1: "; npal(1); " colours"
End 0
