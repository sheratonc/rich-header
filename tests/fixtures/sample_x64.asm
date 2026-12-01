; sample_x64.asm: the assembly part of the x64 test fixture (ml64).
; The linker records it under the assembler's product id (Masm1400).

.code
sample_add PROC
    lea     rax, [rcx + rdx]
    ret
sample_add ENDP
END
