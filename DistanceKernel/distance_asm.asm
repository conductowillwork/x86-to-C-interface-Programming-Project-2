; Windows x64 entry: rcx = vector_length, rdx = x1, r8 = x2, r9 = y1.
; This leaf function leaves rsp unchanged and uses only volatile registers.

.code
public calculate_distances_asm

calculate_distances_asm proc
    test rcx, rcx
    jz distance_done

    ; The return address and 32 bytes of shadow space precede arguments 5 and 6.
    mov r10, qword ptr [rsp + 28h]    ; y2
    mov r11, qword ptr [rsp + 30h]    ; distances
    xor eax, eax                      ; rax = index i, starting at zero

distance_loop:
    ; Each float occupies 4 bytes. Compute dx in xmm0 and dy in xmm1.
    movss xmm0, dword ptr [r8 + rax*4]
    subss xmm0, dword ptr [rdx + rax*4]
    movss xmm1, dword ptr [r10 + rax*4]
    subss xmm1, dword ptr [r9 + rax*4]

    ; distances[i] = sqrt(dx*dx + dy*dy) in scalar single precision.
    mulss xmm0, xmm0
    mulss xmm1, xmm1
    addss xmm0, xmm1
    sqrtss xmm0, xmm0
    movss dword ptr [r11 + rax*4], xmm0

    inc rax
    cmp rax, rcx
    jb distance_loop                  ; unsigned i < vector_length

distance_done:
    ret
calculate_distances_asm endp
end
