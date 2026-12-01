; Sgt. Helmet: the CPC WYZ player with this game's instruments and effects,
; for tools/wyz2vgm (run in its Z80 emulator; nothing here goes into the ROM).
; Assembled by build.sh: z88dk-z80asm -b -o=wyz.bin wyz_wrap.asm

		org		$4000

		defc	WYZ_SONG_BUFFER = $8C00		; wyz2vgm loads the .mus here
		defc	BASE_WYZ = $DF80			; channel buffers

; wyz2vgm's interface: fixed addresses at $4000
		jp		WYZPLAYER_INIT		; +0
		jp		CARGA_CANCION		; +3  A = 0
		jp		WYZ_PLAYER_ISR		; +6  once per 50 Hz frame
		jp		INICIA_EFECTO		; +9  A = effect, B = channel
		jp		PLAYER_OFF			; +12
		defw	INTERR				; +15 player state flags
		defb	15					; +17 number of effects

		include	"../../../tools/wyz/wyz_player.asm"
		include	"instrumentos.asm"
		include	"efectos.asm"

	.TABLA_SONG
		defw	WYZ_SONG_BUFFER

	.TABLA_EFECTOS
		defw	EFECTO0, EFECTO1, EFECTO2, EFECTO3, EFECTO4, EFECTO5, EFECTO6, EFECTO7
		defw	EFECTO8, EFECTO9, EFECTO10, EFECTO11, EFECTO12, EFECTO13, EFECTO14
