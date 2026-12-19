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
''   BGPAL r,g,b r,g,b ...       fixed order for background palette colours
''                               0.., e.g. the font's, so a font converted on
''                               its own fits any tileset converted with the
''                               same BGPAL
''   BGEFFECT r,g,b r,g,b ...    colours that palette effects change (cycles,
''                               flashes): they get the entries right after
''                               BGPAL's (with BGPAL black, white: 2, 3...),
''                               in this order, so the game finds them by
''                               index. Pixels of these colours in METATILES
''                               and SCREEN use them even if the colour is
''                               also a BGPAL one (CHARSET pixels don't), and
''                               those tiles never use the sprite palette.
''   BGSKIP n                    don't write the first n background tiles to
''                               the .bin (they are loaded from elsewhere, e.g.
''                               a shared font); numbering is the same
''   BACKDROP r, g, b            colour 0 of the sprite palette (the border),
''                               if not the TRANSPARENT colour
''   OPEN file.png
''   CHARSET label, x, y, cols, rows       8x8 chars, in order, no dedupe,
''                                         always palette 0 (text is printed
''                                         with attribute 0) (#define label_FIRST)
''   METATILES label, x, y, cols, rows     16x16 metatiles -> label_tmaps[]:
''                                         8 bytes each = 4 name-table words
''                                         TL TR BL BR (lo = tile, hi = flags)
''   PRIORITY label, n, n-m, ...           these metatiles of METATILES label
''                                         (numbers from 0, ranges too) go in
''                                         front of sprites (name-table bit 12).
''                                         Only their pixels not of colour 0 hide
''                                         sprites; the player goes behind too.
''   SPRCHARSET label, x, y, cols, rows    8x8 sprite tiles, in order, no
''                                         dedupe (#define LABEL_FIRST = first
''                                         sprite tile), e.g. HUD digits
''   SPRITES label, x, y, w, h, cols, rows, dx, dy
''                                         metasprites of w x h chars each,
''                                         cols x rows cells -> label_NN[] =
''                                         {dx, dy, tile, ...} 0x80
''   SPRITES ... dx, dy FLIPPED             also a mirrored copy of every cell:
''                                         label_NN_a (as drawn), label_NN_b
''   SPRITES ... dx, dy STREAM              cells are not kept in VRAM: one slot
''                                         of w x h tiles is reserved, every
''                                         cell's tiles go to the STREAMOUT file,
''                                         and each metasprite ends 0x81, slot,
''                                         w*h, offset lo, offset hi (the engine
''                                         uploads a cell before drawing it).
''                                         FLIPPED and STREAM can go together.
''   SPRITES ... dx, dy BASE n              number the cells from n (default: after
''                                         the cells of earlier SPRITES lines with
''                                         the same label, as mkts does). Cells of
''                                         one label share its STREAM slot.
''                                         A label may appear in several SPRSETs
''                                         if it gets the same tiles in each (put
''                                         it first in the set): it's written once.
''   SPRSET name, file.bin                 from here on, sprites belong to a set
''                                         of their own: its tiles are numbered
''                                         after the common ones (those before
''                                         the first SPRSET) and written to
''                                         file.bin. Load one set at a time.
''                                         (#define NAME_SPR_FIRST, NAME_SPR_TILES)
''   STREAMOUT file.bin                    where STREAM cells go
''   BGBASE n                              first background tile number
''                                         (e.g. 256 when sprites use 0..255)
''   PREFIX name                           palettes become name_pal_bg..., and
''                                         NAME_BG_TILES / NAME_SPR_TILES
''   NAMES HEX                             cell numbers in hex, as mkts: _0A
''   TMAPSOUT file.bin                     the metatiles go to file.bin (8 bytes
''                                         each, as label_tmaps) instead of the
''                                         header, to keep them in a data bank
''   SCREEN label, x, y, cols, rows, nt.bin
''                                         a picture: cols x rows 8x8 cells, as
''                                         background tiles (deduplicated, flips
''                                         too), and its name table (2 bytes a
''                                         cell, row after row) in nt.bin
''   SCREEN ... nt.bin RLE                  the name table RLE'd for unrle_vram
''                                         (tag byte, then data; tag n = the
''                                         last byte n more times; tag 0 = end)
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
	prio As Integer       '' metatiles: in front of sprites (PRIORITY)
End Type
Dim Shared cuts(4095) As Cut
Dim Shared ncuts As Integer

Dim Shared transp As Integer = -1, transp_set As Integer, backdrop As Integer = -1
Dim Shared varname(15) As String, varfrom(15, 63) As Integer, varto(15, 63) As Integer, varn(15) As Integer, nvar As Integer
Dim Shared sprpal_fixed(15) As Integer, nsprfixed As Integer
Dim Shared bgpal_fixed(15) As Integer, nbgfixed As Integer, bgskip As Integer
Dim Shared bgfx(15) As Integer, nbgfx As Integer

Function make_cut(x0 As Integer, y0 As Integer, isspr As Integer, mirror As Integer = 0) As Integer
	Dim As Integer i = ncuts, x, y
	ncuts += 1
	With cuts(i)
		.isspr = isspr : .empty = -1
		For y = 0 To 7
			For x = 0 To 7
				Dim As ULong p = pix(x0 + IIf(mirror, 7 - x, x), y0 + y)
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
	nf As Integer         '' 1, or 2 with FLIPPED
	stream As Integer     '' STREAM: slot tile (after encoding)
	sset As Integer       '' sprite set, -1 = common
	soffs(255) As Integer '' STREAM: offset of each cell (k * nf + f)
	base As Integer       '' number of the first cell
	ntfile As String      '' SCREEN: where its name table goes
	ntrle As Integer      '' SCREEN: RLE it
End Type
Dim Shared items(255) As Item, nitems As Integer
Dim Shared As String prefix, defpre
Dim Shared As Integer bgbase, hexnames
Dim Shared setname(31) As String, setfile(31) As String, nsets As Integer, cursset As Integer = -1
Dim Shared setfirst(31) As Integer, settiles(31) As Integer, ncommon As Integer = -1
Dim Shared streamfile As String, sbuf() As UByte, nsbuf As Integer, tmapsfile As String

Dim Shared emname(2047) As String, emline(2047) As String, nemitted As Integer

Function cellname(k As Integer) As String
	If hexnames Then Return Right("0" & Hex(k), 2)
	Return Right("0" & k, 2)
End Function

'' ---------------------------------------------------------------- palettes
Dim Shared pal(1, 15) As Integer, npal(1) As Integer
Dim Shared remap0(63) As Integer       '' colour merges for palette 0

Function bgfx_find(c As Integer) As Integer
	For j As Integer = 0 To nbgfx - 1
		If bgfx(j) = c Then Return j
	Next
	Return -1
End Function

Function pal_find(p As Integer, c As Integer) As Integer
	'' with a BACKDROP, sprite colour 0 is only the border: never a pixel's
	For i As Integer = IIf(p = 1 AndAlso backdrop >= 0, 1, 0) To npal(p) - 1
		If pal(p, i) = c Then Return i
	Next
	Return -1
End Function

Sub build_palettes()
	Dim As Integer i, k, c, cnt1(63), cnt0(63)
	'' palette 1: transparent slot + sprite colours (fixed order first)
	npal(1) = 1 : pal(1, 0) = IIf(backdrop >= 0, backdrop, snap(transp))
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
					If pal_find(1, cuts(i).c(k)) < 0 OrElse bgfx_find(cuts(i).c(k)) >= 0 Then ok = 0 : Exit For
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
	'' BGPAL: these first, in this order (used or not), then BGEFFECT's
	If nbgfixed OrElse nbgfx Then
		Dim As Integer rest(63), nrest = 0, j
		For i = 0 To nused - 1
			Dim fx As Integer = 0
			For j = 0 To nbgfixed - 1
				If bgpal_fixed(j) = used(i) Then fx = -1
			Next
			If bgfx_find(used(i)) >= 0 Then fx = -1
			If fx = 0 Then rest(nrest) = used(i) : nrest += 1
		Next
		For i = 0 To nbgfixed - 1 : used(i) = bgpal_fixed(i) : Next
		For i = 0 To nbgfx - 1 : used(nbgfixed + i) = bgfx(i) : Next
		For i = 0 To nrest - 1 : used(nbgfixed + nbgfx + i) = rest(i) : Next
		nused = nbgfixed + nbgfx + nrest
	End If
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
	For i = 0 To nbgfx - 1
		If cnt0(bgfx(i)) = 0 Then Print #99, "Warning: BGEFFECT colour "; smsrgb(bgfx(i)); " is not in the pictures"
	Next
	If nbgfixed + nbgfx > 16 Then Print #99, "Fatal: BGPAL + BGEFFECT: more than 16 colours" : End 1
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
			If .pal = 0 Then
				'' BGEFFECT colours: their own entries (not in charsets)
				If .force0 = 0 AndAlso bgfx_find(.c(k)) >= 0 Then
					.idx(k) = nbgfixed + bgfx_find(.c(k))
				Else
					.idx(k) = pal_find(0, remap0(.c(k)))
				End If
			Else
				.idx(k) = pal_find(1, .c(k))
			End If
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
					If same Then .tile = t + bgbase : .flags = f : Return .tile
				Next
			Next
		End If
		encode(cuts(i), p(), 0)
		pack(p(), b())
		If nbg >= MAXT Then Print #99, "Fatal: too many background tiles" : End 1
		'' tiles 448..511 would be the name table ($3800) and the sprite table
		If nbg + bgbase >= 448 Then Print #99, "Fatal: background tiles past 447 (the name table is at $3800): "; nbg - bgskip; " tiles from "; bgbase + bgskip : End 1
		For k = 0 To 31 : bgpat(nbg, k) = b(k) : Next
		.tile = nbg + bgbase : .flags = 0 : nbg += 1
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

prefix = "sms"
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
	Case "BGPAL"
		For k = 0 To n - 1 Step 3
			bgpal_fixed(nbgfixed) = snap(rgbval(a(k), a(k + 1), a(k + 2))) : nbgfixed += 1
		Next
	Case "BGEFFECT"
		For k = 0 To n - 1 Step 3
			bgfx(nbgfx) = snap(rgbval(a(k), a(k + 1), a(k + 2))) : nbgfx += 1
		Next
	Case "BGSKIP"
		bgskip = Val(a(0))
	Case "BACKDROP"
		backdrop = snap(rgbval(a(0), a(1), a(2)))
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
	Case "PRIORITY"
		Dim As Integer it_ = -1
		For k = 0 To nitems - 1
			If items(k).kind = 2 AndAlso items(k).label = a(0) Then it_ = k
		Next
		If it_ < 0 Then Print #99, "Fatal: PRIORITY: no METATILES "; a(0); " before it" : End 1
		For k = 1 To n - 1
			Dim As Integer d_ = InStr(a(k), "-"), m0, m1
			If d_ Then m0 = Val(Left(a(k), d_ - 1)) : m1 = Val(Mid(a(k), d_ + 1)) Else m0 = Val(a(k)) : m1 = m0
			If m0 < 0 OrElse m1 >= items(it_).n OrElse m1 < m0 Then Print #99, "Fatal: PRIORITY "; a(0); ": no metatile "; a(k) : End 1
			For m As Integer = m0 To m1
				For x = 0 To 3 : cuts(items(it_).first + m * 4 + x).prio = -1 : Next
			Next
		Next
	Case "SCREEN"
		With items(nitems)
			.kind = 5 : .label = a(0) : .first = ncuts : .ntfile = basedir & a(5)
			.ntrle = (n > 6 AndAlso UCase(a(6)) = "RLE")
			Dim As Integer x0 = Val(a(1)), y0 = Val(a(2)), cols = Val(a(3)), rows = Val(a(4))
			For cy = 0 To rows - 1 : For cx = 0 To cols - 1
				make_cut(x0 + cx * 8, y0 + cy * 8, 0)
			Next : Next
			.n = cols * rows : .w = cols : .h = rows
		End With
		nitems += 1
	Case "SPRCHARSET"
		If transp_set = 0 Then transp = pix(0, 0) : transp_set = -1
		With items(nitems)
			.kind = 4 : .label = a(0) : .first = ncuts : .sset = cursset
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
			.nf = 1 : .stream = -1 : .sset = cursset : .base = 0
			For k = 0 To nitems - 1
				If items(k).kind = 3 AndAlso items(k).label = .label AndAlso items(k).sset = .sset Then .base = items(k).base + items(k).n
			Next
			k = 9
			Do While k < n
				Select Case UCase(a(k))
				Case "FLIPPED" : .nf = 2
				Case "STREAM" : .stream = 0
				Case "BASE" : k += 1 : .base = Val(a(k))
				Case Else : Print #99, "Fatal: SPRITES: unknown option "; a(k) : End 1
				End Select
				k += 1
			Loop
			For cy = 0 To rows - 1 : For cx = 0 To cols - 1
				For fl As Integer = 0 To .nf - 1
					For y = 0 To .h - 1 : For x = 0 To .w - 1
						If fl Then
							make_cut(x0 + (cx * .w + .w - 1 - x) * 8, y0 + (cy * .h + y) * 8, -1, -1)
						Else
							make_cut(x0 + (cx * .w + x) * 8, y0 + (cy * .h + y) * 8, -1)
						End If
					Next : Next
				Next
			Next : Next
			.n = cols * rows
		End With
		nitems += 1
	Case "SPRSET"
		setname(nsets) = a(0) : setfile(nsets) = basedir & a(1) : cursset = nsets : nsets += 1
	Case "STREAMOUT"
		streamfile = basedir & a(0)
	Case "TMAPSOUT"
		tmapsfile = basedir & a(0)
	Case "BGBASE"
		bgbase = Val(a(0))
	Case "PREFIX"
		prefix = a(0) : defpre = UCase(a(0)) & "_"
	Case "NAMES"
		hexnames = (UCase(a(0)) = "HEX")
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
Sub wbin_range(fn As String, t0 As Integer, t1 As Integer)
	Dim g As Integer = FreeFile
	Kill fn
	If Open(fn For Binary Access Write As #g) Then Print #99, "Fatal: can't write "; fn : End 1
	For t As Integer = t0 To t1 - 1
		For k As Integer = 0 To 31 : Put #g, , sppat(t, k) : Next
	Next
	Close #g
End Sub

Sub sbuf_put(b As UByte)
	If nsbuf > UBound(sbuf) Then ReDim Preserve sbuf(nsbuf * 2 + 4096)
	sbuf(nsbuf) = b : nsbuf += 1
End Sub

'' Sprite sets: the common tiles come first; each set is numbered from there.
Dim As Integer setnow = -1
ReDim sbuf(4095)
For i = 0 To nitems - 1
	If (items(i).kind = 3 OrElse items(i).kind = 4) AndAlso items(i).sset <> setnow Then
		If setnow < 0 Then
			ncommon = nsp
		Else
			setfirst(setnow) = ncommon : settiles(setnow) = nsp - ncommon
			wbin_range(setfile(setnow), ncommon, nsp)
			nsp = ncommon
		End If
		setnow = items(i).sset
	End If
	If items(i).kind = 5 Then
		Dim g As Integer = FreeFile
		Kill items(i).ntfile
		If Open(items(i).ntfile For Binary Access Write As #g) Then Print #99, "Fatal: can't write "; items(i).ntfile : End 1
		Dim ntb(4095) As UByte, nn As Integer = 0
		For k = 0 To items(i).n - 1
			bg_add(items(i).first + k, -1)
			With cuts(items(i).first + k)
				ntb(nn) = .tile And 255
				ntb(nn + 1) = .flags Or (IIf(.pal = 1, 8, 0)) Or ((.tile Shr 8) And 1)
				nn += 2
			End With
		Next
		If items(i).ntrle Then
			'' tag: the least used byte value
			Dim As Integer cnt(255), tg = 0, q, rl
			For q = 0 To nn - 1 : cnt(ntb(q)) += 1 : Next
			For q = 1 To 255
				If cnt(q) < cnt(tg) Then tg = q
			Next
			If cnt(tg) Then Print #99, "Fatal: "; items(i).label; ": no free byte value for the RLE tag" : End 1
			Dim As UByte ub = tg
			Put #g, , ub
			q = 0
			Do While q < nn
				ub = ntb(q) : Put #g, , ub
				rl = 1
				Do While q + rl < nn AndAlso ntb(q + rl) = ntb(q) : rl += 1 : Loop
				q += rl : rl -= 1
				If rl = 1 Then
					Put #g, , ub
				Else
					Do While rl > 0
						Dim As UByte c = IIf(rl > 255, 255, rl)
						Dim As UByte t = tg
						Put #g, , t
						Put #g, , c
						rl -= c
					Loop
				End If
			Loop
			ub = tg : Put #g, , ub
			ub = 0 : Put #g, , ub
		Else
			For q As Integer = 0 To nn - 1 : Put #g, , ntb(q) : Next
		End If
		Close #g
	ElseIf items(i).kind = 2 Then
		For k = 0 To items(i).n * 4 - 1 : bg_add(items(i).first + k, -1) : Next
	ElseIf items(i).kind = 4 Then
		For k = 0 To items(i).n - 1 : sp_add(items(i).first + k, 0) : Next
	ElseIf items(i).kind = 3 AndAlso items(i).stream >= 0 Then
		'' STREAM: a slot of w * h tiles; every cell's tiles go to the stream file
		Dim As Integer wh = items(i).w * items(i).h, p(63), q, shared_ = -1
		Dim bb(31) As UByte
		For k = 0 To i - 1
			If items(k).kind = 3 AndAlso items(k).stream >= 0 AndAlso items(k).label = items(i).label AndAlso items(k).sset = items(i).sset Then shared_ = k
		Next
		If shared_ >= 0 Then
			If items(shared_).w * items(shared_).h <> wh Then Print #99, "Fatal: "; items(i).label; ": STREAM cells of one label must be the same size" : End 1
			items(i).stream = items(shared_).stream
		Else
			If nsp + wh > 256 Then Print #99, "Fatal: more than 256 sprite tiles" : End 1
			items(i).stream = nsp
			For k = 0 To wh - 1
				For q = 0 To 31 : sppat(nsp, q) = 0 : Next
				nsp += 1
			Next
		End If
		For k = 0 To items(i).n * items(i).nf - 1
			items(i).soffs(k) = nsbuf
			For q = 0 To wh - 1
				Dim ci As Integer = items(i).first + k * wh + q
				For x = 0 To 63
					If cuts(ci).c(x) < 0 Then cuts(ci).idx(x) = 0 Else cuts(ci).idx(x) = pal_find(1, cuts(ci).c(x))
				Next
				cuts(ci).tile = items(i).stream + q
				encode(cuts(ci), p(), 0)
				pack(p(), bb())
				For x = 0 To 31 : sbuf_put(bb(x)) : Next
			Next
		Next
	ElseIf items(i).kind = 3 Then
		For k = 0 To items(i).n * items(i).nf * items(i).w * items(i).h - 1
			If cuts(items(i).first + k).empty = 0 Then sp_add(items(i).first + k)
		Next
	End If
Next
If setnow >= 0 Then
	setfirst(setnow) = ncommon : settiles(setnow) = nsp - ncommon
	wbin_range(setfile(setnow), ncommon, nsp)
	nsp = ncommon
End If
If nsbuf Then
	If streamfile = "" Then Print #99, "Fatal: STREAM sprites need STREAMOUT" : End 1
	Dim g As Integer = FreeFile
	Kill streamfile
	If Open(streamfile For Binary Access Write As #g) Then Print #99, "Fatal: can't write "; streamfile : End 1
	For k = 0 To nsbuf - 1 : Put #g, , sbuf(k) : Next
	Close #g
End If
If bgbase = 0 AndAlso nbg > 256 Then Print #99, "Warning: "; nbg; " background tiles: tiles 256+ share VRAM with sprite tiles"
'' Background at tile 0, so the sprites go from 256, and the name table is at 448
If bgbase = 0 AndAlso nbg > 0 AndAlso nsp > 192 Then Print #99, "Warning: "; nsp; " sprite tiles: only 192 fit from tile 256 (the rest would be written over the screen)"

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
Scope
	Dim g As Integer = FreeFile
	Kill outbg
	If Open(outbg For Binary Access Write As #g) Then Print #99, "Fatal: can't write "; outbg : End 1
	For t As Integer = bgskip To nbg - 1
		For k As Integer = 0 To 31 : Put #g, , bgpat(t, k) : Next
	Next
	Close #g
End Scope
wbin(outsp, sppat(), nsp)

f = FreeFile
Kill outh
Open outh For Output As #f
Print #f, "// Generated by smsgfx (MK1_SMS) from "; scr
Print #f, "// background tiles: "; nbg; "  sprite tiles: "; nsp
Print #f, ""
Print #f, "#define "; defpre; "BG_TILES "; nbg
Print #f, "#define "; defpre; "SPR_TILES "; nsp
If bgbase Then Print #f, "#define "; defpre; "BG_FIRST "; bgbase
For k = 0 To nsets - 1
	Print #f, "#define "; UCase(setname(k)); "_SPR_FIRST "; setfirst(k)
	Print #f, "#define "; UCase(setname(k)); "_SPR_TILES "; settiles(k)
Next
Print #f, ""
For p As Integer = 0 To 1
	Print #f, "const unsigned char "; prefix; IIf(p = 0, "_pal_bg", "_pal_spr"); " [16] = {";
	For k = 0 To 15
		Print #f, " 0x"; Hex(IIf(k < npal(p), pal(p, k), 0), 2); IIf(k < 15, ",", "");
	Next
	Print #f, " };"
Next
Print #f, ""
For k = 0 To nvar - 1
	Print #f, "// palette variant "; varname(k)
	For p As Integer = 0 To 1
		Print #f, "const unsigned char "; prefix; IIf(p = 0, "_pal_bg_", "_pal_spr_"); varname(k); " [16] = {";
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
		Case 5
			Print #f, "// "; .label; ": "; .w; " x "; .h; " cells, name table in "; .ntfile
		Case 2
		  If tmapsfile <> "" Then
			Dim g As Integer = FreeFile
			Kill tmapsfile
			If Open(tmapsfile For Binary Access Write As #g) Then Print #99, "Fatal: can't write "; tmapsfile : End 1
			For k = 0 To .n - 1
				For x = 0 To 3
					With cuts(items(i).first + k * 4 + x)
						Dim As UByte lo = .tile And 255, hi = .flags Or (IIf(.pal = 1, 8, 0)) Or ((.tile Shr 8) And 1) Or IIf(.prio, &h10, 0)
						Put #g, , lo
						Put #g, , hi
					End With
				Next
			Next
			Close #g
			Print #f, "// "; .label; ": "; .n; " metatiles in "; tmapsfile; " (8 bytes each)"
			Print #f, "#define "; UCase(.label); "_TMAPS_SIZE "; .n * 8
			Print #f, ""
		  Else
			Print #f, "// "; .label; ": "; .n; " metatiles, 4 name-table words each (TL TR BL BR)"
			Print #f, "const unsigned char "; .label; "_tmaps [] = {"
			For k = 0 To .n - 1
				Print #f, Chr(9);
				For x = 0 To 3
					With cuts(items(i).first + k * 4 + x)
						Dim As Integer hi = .flags Or (IIf(.pal = 1, 8, 0)) Or ((.tile Shr 8) And 1) Or IIf(.prio, &h10, 0)
						Print #f, "0x"; Hex(.tile And 255, 2); ", 0x"; Hex(hi, 2); IIf(k = items(i).n - 1 AndAlso x = 3, "", ", ");
					End With
				Next
				Print #f, "   // "; k
			Next
			Print #f, "};"
			Print #f, ""
		  End If
		Case 3
			If .stream >= 0 AndAlso .base = 0 Then
				Print #f, "#define "; UCase(.label); "_SLOT "; .stream
				Print #f, "#define "; UCase(.label); "_SLOT_TILES "; .w * .h
			End If
			For k = 0 To .n - 1
				For fl As Integer = 0 To .nf - 1
					Dim As String nm = .label & "_" & cellname(.base + k) & IIf(.nf = 2, IIf(fl, "_b", "_a"), "")
					Dim As String ln_ = "const unsigned char " & nm & " [] = {"
					Dim cnt As Integer = 0
					For y = 0 To .h - 1
						For x = 0 To .w - 1
							Dim ci As Integer = .first + ((k * .nf + fl) * .h + y) * .w + x
							If cuts(ci).empty = 0 Then
								ln_ &= " " & ((x * 8 + .dx) And 255) & ", " & ((y * 8 + .dy) And 255) & ", " & cuts(ci).tile & ","
								cnt += 1
							End If
						Next
					Next
					If .stream >= 0 Then
						Dim so As Integer = .soffs(k * .nf + fl)
						ln_ &= " 0x81, " & .stream & ", " & (.w * .h) & ", " & (so And 255) & ", " & ((so Shr 8) And 255) & " };"
					Else
						ln_ &= " 0x80 };"
					End If
					'' a label repeated in another sprite set: once, and it must match
					Dim As Integer seen = -1
					For q As Integer = 0 To nemitted - 1
						If emname(q) = nm Then seen = q : Exit For
					Next
					If seen >= 0 Then
						If emline(seen) <> ln_ Then Print #99, "Fatal: "; nm; " gets different tiles in two sprite sets (put it first in each set)" : End 1
					Else
						emname(nemitted) = nm : emline(nemitted) = ln_ : nemitted += 1
						Print #f, ln_
					End If
				Next
			Next
			Print #f, ""
		End Select
	End With
Next
Close #f

Print #99, "smsgfx: "; nbg; " bg tiles, "; nsp; " sprite tiles; palette 0: "; npal(0); " colours, palette 1: "; npal(1); " colours"
End 0
