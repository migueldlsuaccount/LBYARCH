; ============================================================================
; dot_asm.asm  -  x86-64 (MASM, Microsoft x64 calling convention)
;
; Kernel:  sdot = sum_{i=0}^{n-1} A[i] * B[i]
; ============================================================================

.code

dot_asm PROC
        xorpd   xmm0, xmm0              ; xmm0 = sum = 0.0
        test    rcx, rcx                ; if (n <= 0) skip the loop
        jle     store_result

dot_loop:
        movsd   xmm1, qword ptr [rdx]   ; xmm1 = A[i]
        mulsd   xmm1, qword ptr [r8]    ; xmm1 = A[i] * B[i]
        addsd   xmm0, xmm1              ; sum += A[i] * B[i]
        add     rdx, 8                  ; &A[i+1]  (8 bytes per double)
        add     r8, 8                   ; &B[i+1]
        dec     rcx                     ; n--
        jnz     dot_loop                ; repeat until n == 0

store_result:
        movsd   qword ptr [r9], xmm0    ; *sdot = sum
        ret
dot_asm ENDP

END
