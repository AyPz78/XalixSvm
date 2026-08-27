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
  mov rax, [rsp + 78h]     ; return addr RunVm
  mov [rcx + 578h], rax    ; write in rip
  mov rax,rdx	; rdx is the physical address

  clgi ; GIF need to be disable to avoid atomic  interruption issue 
  vmload rax ; load some specific register extended guest state
  vmrun rax ; run the virtual machine 
  vmstart:
  mov rax, [rsp + 58h]  ; guetting the physical address of vmcb 
  vmsave rax ; save extended guest state from cpu registers to vmcb
  mov rcx, [rsp + 60h] ; getting va of vmcb
  mov rdx, [rsp + 58h] ; getting pa of vmcb
  call AsmHandleVmExit

  test rax ,rax ; Handler return true = devirtualize
  jnz devirtualize
  mov rax,[rsp + 58h] ; here just the loop we getting pa of vmcb and do the same step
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