extern printf
extern scanf
global main

section .data
    fmt_in  db "%d", 0
    fmt_out db "%d", 10, 0
    a dd 0
    b dd 0
    rez dd 0
    t1 dd 0
    t2 dd 0
    t3 dd 0
    t4 dd 0
    t5 dd 0

section .text
main:
    sub rsp, 40

    ; citeste a
    lea rcx, [rel fmt_in]
    lea rdx, [rel a]
    call scanf

    ; citeste b
    lea rcx, [rel fmt_in]
    lea rdx, [rel b]
    call scanf

    mov eax, dword [rel a]
    add eax, dword [rel b]
    mov dword [rel t1], eax
    mov eax, dword [rel t1]
    imul eax, 3
    mov dword [rel t2], eax
    mov eax, dword [rel a]
    imul eax, 2
    mov dword [rel t3], eax
    mov eax, dword [rel t2]
    sub eax, dword [rel t3]
    mov dword [rel t4], eax
    mov eax, dword [rel t4]
    add eax, 10
    mov dword [rel t5], eax
    ; rez <- t5
    mov eax, dword [rel t5]
    mov dword [rel rez], eax

    ; afiseaza rez
    lea rcx, [rel fmt_out]
    mov edx, dword [rel rez]
    call printf

    xor eax, eax
    add rsp, 40
    ret
