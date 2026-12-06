/**************************************************
  *	macro : mc_mulsu16x16_32
  *	description : Signed with Unsigned multiply of two 16bits numbers with 32bits result.
  * usage: int32_t c3|c2|c1|c0 = (Signed int16_t a1|a0) * (UnSigned int16_t b1|b0)
  * register usage : 11 registers
  ***************************************************/

 .macro mc_mulsu16x16_32 a0, a1, b0, b1, c0, c1, c2, c3, carry, fixed_r0, fixed_r1

	//clr	\carry
	mulsu	\a1, \b1		; (signed)ah * (Unsigned)bh
	movw	\c2, \fixed_r0
	mul	\a0, \b0			; al * bl
	movw	\c0, \fixed_r0
	mulsu	\a1, \b0		; (signed)ah * bl
	sbc	\c3, \carry
	add	\c1, \fixed_r0
	adc	\c2, \fixed_r1
	adc	\c3, \carry
	mul	\b1, \a0			; (Unsigned)bh * al
	add	\c1, \fixed_r0
	adc	\c2, \fixed_r1
	adc	\c3, \carry

.endm

; multiply 16-bit a and b, and store the result in c (4 bytes)
.macro  mc_muls16x16_32 m_a0, m_a1, m_b0, m_b1, m_c0, m_c1, m_c2, m_c3, m_zero
	muls    \m_a1,   \m_b1        ;   (signed)ah * (signed)
	movw	\m_c2,   r0
	mul     \m_a0,   \m_b0        ;   al * bl
	movw	\m_c0,   r0
	mulsu	\m_a1,   \m_b0        ;   (signed)ah * bl
	sbc     \m_c3,   \m_zero
	add     \m_c1,   r0
	adc     \m_c2,   r1
	adc     \m_c3,   \m_zero
	mulsu	\m_b1,   \m_a0        ;   (signed)bh * al
	sbc     \m_c3,   \m_zero
	add     \m_c1,   r0
	adc     \m_c2,   r1
	adc     \m_c3,   \m_zero
.endm

.macro mc_769_montmul_opt m_b0, m_b1, m_z0, m_z1, m_lo0, m_lo1, m_hi0, m_hi1, m_mont0, m_mont1, m_cst_q, m_zero


    ; Multiply the 16-bit inputs b and z to get a 32-bit product
    ; Output: low 16 bits -> m_lo0|m_lo1, high 16 bits -> m_hi0|m_hi1
    mc_muls16x16_32 \m_b0, \m_b1, \m_z0, \m_z1, \m_lo0, \m_lo1, \m_hi0, \m_hi1, \m_zero

    ; Compute low-byte multiplication of Montgomery factor
    ; r0 will hold the high byte of the 8x8 multiplication result
    mulsu   \m_lo0, \m_cst_q

    ; Add the high byte from mulsu to the next low byte
    add     \m_lo1,      r0

    ; Multiply the Montgomery factor t by the modulus q
    ; Output intermediate 32-bit result into m_mont0..m_mont3
    ldi     \m_b0,    0x03
    muls    \m_b0,    \m_lo1
    movw    \m_mont0,    r0
    mulsu   \m_b0,    \m_lo0
    
    add     r0,          \m_lo1
	adc     \m_mont0,    r1
	adc     \m_mont1,    \m_zero

    lsl     \m_lo1      
    sbc     \m_mont0,    \m_zero
    sbc     \m_mont1,    \m_zero

    ; Subtract the high 16-bit part of (t * q) from the original high 16-bit product
    ; This completes the Montgomery reduction: (a * R^-1) mod 769
    sub    \m_hi0,      \m_mont0
    sbc    \m_hi1,      \m_mont1       

.endm


.macro	mc_ntt_ct_hi	m_a0, m_a1, m_b0, m_b1
	ld      \m_a0,   X+
    ld      \m_a1,   X
    ldd     \m_b0,   Y+0
    ldd     \m_b1,   Y+1
.endm

.macro	mc_ntt_ct_lo	m_a0, m_a1, m_b0, m_b1, m_tmp0, m_tmp1
	movw    \m_tmp0, \m_a0
    add     \m_a0,   \m_b0
    adc     \m_a1,   \m_b1
    sub     \m_tmp0, \m_b0
    sbc     \m_tmp1, \m_b1

    st      X,      \m_a1
    st      -X,     \m_a0
    std     Y+0,    \m_tmp0
    std     Y+1,    \m_tmp1
    adiw    r26,    2
    adiw    r28,    2
.endm

.macro	mc_ntt_gs_hi_sram	m_a0, m_a1, m_b0, m_b1, m_tmp0, m_tmp1
	ld      \m_a0,   Y+
    ld      \m_a1,   Y
    ldd     \m_b0,   Z+0
    ldd     \m_b1,   Z+1

    movw    \m_tmp0, \m_a0
    add     \m_a0,   \m_b0
    adc     \m_a1,   \m_b1
    sub     \m_b0,   \m_tmp0
    sbc     \m_b1,   \m_tmp1
.endm


.macro mc_ntt_gs_lo_sram    m_a0, m_a1, m_b0, m_b1
	st      Y,      \m_a1
    st      -Y,     \m_a0
    std     Z+0,    \m_b0
    std     Z+1,    \m_b1    
    adiw    r28,    2
    adiw    r30,    2
.endm