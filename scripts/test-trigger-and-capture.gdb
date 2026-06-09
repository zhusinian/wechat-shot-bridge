set pagination off
set confirm off

set $base = 0x592c6999f000
set $controller = 0x592c9ba0b5e0

break *($base+0x4774d40)
commands
silent
printf "\nHIT after_call screenshoter_method_4774d40\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx
x/64gx $rdi
bt 18
continue
end

break *($base+0x4775140)
commands
silent
printf "\nHIT after_call screenshoter_method_4775140\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx
x/64gx $rdi
bt 18
continue
end

break *($base+0x47a42f0)
commands
silent
printf "\nHIT trigger_target_47a42f0\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx
bt 12
continue
end

call ((void (*)(void*, void*, int))($base+0x47a42f0))((void*)$controller, (void*)0, 0)
continue
