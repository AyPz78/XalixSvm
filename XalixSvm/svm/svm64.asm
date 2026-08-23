PUBLIC getsgdt
PUBLIC getsidt

.code 

getsgdt PROC

sgdt [rcx]
ret

getsgdt ENDP

getsidt PROC

sidt [rcx]
ret

getsidt ENDP

END