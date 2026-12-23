; qnx0.asm - the start of a program and the kernel calls, for Archaic on
; QNX 2 (C86 Plus, large model). C86 Plus's own library (cliblfd) is not
; on the disk, so Archaic brings a small one: this file and qnxlib.c.
;	nasm -f obj -o qnx0.obj qnx0.asm
;
; The kernel is int 70h, AX = the call. It takes its parameters from the
; stack, as a near function's: so each stub takes the offset of the far
; return address away first.
	cpu 286

; magic memory: the kernel keeps this task's numbers at the start of its
; data segment (magic.h of the C compiler has the names)
	group DGROUP MAGIC STACK
	segment MAGIC align=16 public class=DATA use16
%macro magic 3
	resb	%2 - ($ - $$)
	global	%1
%1:	resb	%3
%endmacro
	magic _Exc_allow, 8, 4
	magic _Exc_pending, 0ch, 4
	magic _Exc_permit, 14h, 4
	magic _Exit_status, 18h, 2
	magic _Error_status, 1ah, 2
	magic _My_tid, 1ch, 2
	magic _My_tty, 21h, 1
	magic _Cmd_flags, 24h, 1
	magic _Argc, 32h, 2
	magic _Argv, 34h, 2
	magic _My_nid, 65h, 2
	magic _My_tty_nid, 69h, 2
	magic _My_cd_nid, 6bh, 2
	magic _Data_selector, 0d2h, 2
	magic _Model_flags, 0d4h, 2
	resb	0e0h - ($ - $$)

	segment qnx0_TEXT align=2 public class=CODE use16
	extern _main, _qstart, _exit
; for carole: the memory model (large, SS = DS), and what to add to a
; selector for the next 64 KB of a huge array (1 << 3)
	global __Memory_model, __AHSHIFT
__Memory_model equ 9
__AHSHIFT equ 3
	global __acrtused, _sendm, _receivem, _creceivem, _replym, _vc_create
	global _ker_vc_destroy, _set_exception, _task_info, _detach, _attach
	global _read_port, _get_ticks, _await
	global _memcpy, _memset
	global lsdividel, ludividel, lsmodulol, lumodulol
	global __stkoverl

; the loader makes argv, of far pointers, on the stack; its address is in
; magic memory, and near
__acrtused:
..start:
	cld
	mov	[ss:0d2h], ds
	mov	word [ss:0d4h], 9
	push	ds
	push	word [ss:34h]
	push	word [ss:32h]
	call far _qstart
	add	sp, 6
	push	dx
	push	ax
	push	word [ss:32h]
	call far _main
	push	ax
	call far _exit
	hlt

%macro kcall 2
%1:	pop	bx
	mov	ax, %2
	int	70h
	push	bx
	retf
%endmacro
	kcall _attach, 4
	kcall _detach, 5
	kcall _await, 6
	kcall _set_exception, 7
	kcall _task_info, 0eh
	kcall _get_ticks, 12h
	kcall _read_port, 18h
	kcall _vc_create, 24h
	kcall _ker_vc_destroy, 27h
	kcall _sendm, 2dh
	kcall _receivem, 2eh
	kcall _replym, 2fh
	kcall _creceivem, 30h

; char *memcpy(char *d, char *s, unsigned n)
_memcpy:
	push	bp
	mov	bp, sp
	push	ds
	push	es
	push	si
	push	di
	les	di, [bp+6]
	lds	si, [bp+10]
	mov	cx, [bp+14]
	cld
	shr	cx, 1
	rep movsw
	adc	cx, cx
	rep movsb
	mov	ax, [bp+6]
	mov	dx, [bp+8]
	pop	di
	pop	si
	pop	es
	pop	ds
	pop	bp
	retf

; char *memset(char *d, int c, unsigned n)
_memset:
	push	bp
	mov	bp, sp
	push	es
	push	di
	les	di, [bp+6]
	mov	al, [bp+10]
	mov	ah, al
	mov	cx, [bp+12]
	cld
	shr	cx, 1
	rep stosw
	adc	cx, cx
	rep stosb
	mov	ax, [bp+6]
	mov	dx, [bp+8]
	pop	di
	pop	es
	pop	bp
	retf

; long division: DX:AX by BX:CX, the answer in DX:AX. C86 Plus calls
; these itself; SI, DI and BP stay
ludividel:
	call	udiv32
	retf
lumodulol:
	call	udiv32
	mov	ax, cx
	mov	dx, bx
	retf
lsdividel:
	push	bp
	mov	bp, dx
	xor	bp, bx			; the sign of the quotient
	call	absboth
	call	udiv32
	or	bp, bp
	jns	.pos
	neg	dx
	neg	ax
	sbb	dx, 0
.pos:	pop	bp
	retf
lsmodulol:
	push	bp
	mov	bp, dx			; the remainder has the dividend's
	call	absboth
	call	udiv32
	mov	ax, cx
	mov	dx, bx
	or	bp, bp
	jns	.pos
	neg	dx
	neg	ax
	sbb	dx, 0
.pos:	pop	bp
	retf

absboth:
	or	dx, dx
	jns	.a
	neg	dx
	neg	ax
	sbb	dx, 0
.a:	or	bx, bx
	jns	.b
	neg	bx
	neg	cx
	sbb	bx, 0
.b:	ret

; DX:AX / BX:CX: the quotient in DX:AX, the remainder in BX:CX
udiv32:	or	bx, bx
	jnz	.big
	mov	bx, ax			; a 16-bit divisor: two DIVs
	mov	ax, dx
	xor	dx, dx
	div	cx
	xchg	ax, bx
	div	cx
	mov	cx, dx
	mov	dx, bx
	xor	bx, bx
	ret
.big:	push	si
	push	di
	push	bp
	mov	di, bx			; DI:SI the divisor
	mov	si, cx
	xor	bx, bx
	xor	cx, cx			; BX:CX the remainder
	mov	bp, 32
.bit:	shl	ax, 1
	rcl	dx, 1
	rcl	cx, 1
	rcl	bx, 1
	cmp	bx, di
	jb	.less
	ja	.sub
	cmp	cx, si
	jb	.less
.sub:	sub	cx, si
	sbb	bx, di
	inc	ax
.less:	dec	bp
	jnz	.bit
	pop	bp
	pop	di
	pop	si
	ret

; the stack is full (cq -Gs has no check)
__stkoverl:
	push	word 0ffh
	call far _exit
	hlt

	segment STACK stack class=STACK align=16 use16
	resb	8192
