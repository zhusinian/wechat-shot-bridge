set pagination off
set confirm off

set $base = 0x592c6999f000

break *($base+0x4774c00)
commands
silent
printf "\nHIT screenshoter_vfunc_00 0x4774c00\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx
x/48gx $rdi
bt 18
continue
end

break *($base+0x4774ce0)
commands
silent
printf "\nHIT screenshoter_vfunc_01 0x4774ce0\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx
x/48gx $rdi
bt 18
continue
end

break *($base+0x4774d40)
commands
silent
printf "\nHIT screenshoter_method_4774d40\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx
x/64gx $rdi
bt 18
continue
end

break *($base+0x4775140)
commands
silent
printf "\nHIT screenshoter_method_4775140_create_overlay\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx
x/64gx $rdi
bt 18
continue
end

break *($base+0x47757d0)
commands
silent
printf "\nHIT screenshoter_method_47757d0_update\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx
x/64gx $rdi
bt 18
continue
end

break *($base+0x4775950)
commands
silent
printf "\nHIT screenshoter_method_4775950_finish_or_capture\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx
x/64gx $rdi
bt 18
continue
end

break *($base+0x47761c0)
commands
silent
printf "\nHIT screenshoter_method_47761c0_cleanup\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx
x/64gx $rdi
bt 18
continue
end

break *($base+0x47a42f0)
commands
silent
printf "\nHIT screenshoter_meta_trigger_47a42f0\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx
bt 18
continue
end

break *($base+0x47a43f0)
commands
silent
printf "\nHIT screenshoter_meta_trigger_47a43f0\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx
bt 18
continue
end

continue
