; sample_x86.asm: the assembly part of the x86 test fixture (ml).

.686
.model flat, c
.code
sample_add PROC a:DWORD, b:DWORD
    mov     eax, a
    add     eax, b
    ret
sample_add ENDP
END
