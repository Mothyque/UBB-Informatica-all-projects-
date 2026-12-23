extern printf
extern scanf
global main

section .data
    fmt_in  db "%d", 0
    fmt_out db "%d", 10, 0
    x dd 0
    y dd 0
    z dd 0
    t1 dd 0
    t2 dd 0
    t3 dd 0
    t4 dd 0
    t5 dd 0
    t6 dd 0

section .text
main:
    sub rsp, 40

    ; x <- 5
    mov eax, 5
    mov dword [rel x], eax

    ; citeste y
    lea rcx, [rel fmt_in]
    lea rdx, [rel y]
    call scanf

    mov eax, dword [rel x]
    imul eax, dword [rel y]
    mov dword [rel t1], eax
    mov eax, 4
    imul eax, 2
    mov dword [rel t2], eax
    mov eax, dword [rel t1]
    add eax, dword [rel t2]
    mov dword [rel t3], eax
    mov eax, dword [rel t3]
    sub eax, 1
    mov dword [rel t4], eax
    ; z <- t4
    mov eax, dword [rel t4]
    mov dword [rel z], eax

    mov eax, dword [rel x]
    imul eax, 3
    mov dword [rel t5], eax
    mov eax, dword [rel z]
    sub eax, dword [rel t5]
    mov dword [rel t6], eax
    ; x <- t6
    mov eax, dword [rel t6]
    mov dword [rel x], eax

    ; afiseaza x
    lea rcx, [rel fmt_out]
    mov edx, dword [rel x]
    call printf

    ; afiseaza z
    lea rcx, [rel fmt_out]
    mov edx, dword [rel z]
    call printf

    xor eax, eax
    add rsp, 40
    ret
