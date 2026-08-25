PUBLIC getsgdt
PUBLIC getsidt
PUBLIC getstr
PUBLIC getsldt
PUBLIC RunVm
EXTERN RtlCaptureContext:PROC
.code 

getsgdt PROC

sgdt [rcx]
ret

getsgdt ENDP

getsidt PROC

sidt [rcx]
ret

getsidt ENDP

getstr PROC

str WORD PTR[rcx] 
ret

getstr ENDP

getsldt PROC

sldt WORD PTR[rcx] 
ret

getsldt ENDP


RunVm PROC
  push rax
  push rbx
  push rcx
  push rdx
  push rsi
  push rdi
  push rbp
  push r8
  push r9
  push r10
  push r11
  push r12
  push r13
  push r14
  push r15
  sub rsp,4F0h  
  mov rcx,rsp
  call RtlCaptureContext
  mov rax, [rsp + 550h]
  mov  [rsp + 80h] ,rax
  lea rax,label1
  mov [rsp + 0F8h] ,rax


  label1:


RunVm ENDP

END