PUBLIC getsgdt
PUBLIC getsidt
PUBLIC getstr
PUBLIC getsldt
PUBLIC RunVm
EXTERN AsmHandleVmExit:PROC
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
 
  lea rax,vmstart
  mov [rcx + 578h],rax
  mov rax,rdx	

  clgi
  vmload rax
  vmrun rax
  vmstart:
  mov rax, [rsp + 58h]  
  vmsave rax
  mov rcx, [rsp + 60h]
  mov rdx, [rsp + 58h]
  call AsmHandleVmExit

  test rax ,rax
  jnz devirtualize
  mov rax,[rsp + 58h]
  vmload rax  
  vmrun rax


  devirtualize:
  stgi   
  pop r15
  pop r14
  pop r13
  pop r12
  pop r11
  pop r10
  pop r9
  pop r8
  pop rbp
  pop rdi
  pop rsi
  pop rdx
  pop rcx
  pop rbx
  pop rax
  ret


RunVm ENDP

END