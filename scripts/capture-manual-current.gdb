set pagination off
set confirm off

set $base = 0x5de6fa448000

break *($base+0x3ee0cf8)
commands
silent
printf "\nHIT hotkey_candidate_3ee0cf8\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx
bt 18
continue
end

break *($base+0x3ee0e92)
commands
silent
printf "\nHIT hotkey_candidate_3ee0e92\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx
bt 18
continue
end

break *($base+0x434de40)
commands
silent
printf "\nHIT HandleHotkeys_candidate_434de40\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx
bt 18
continue
end

break *($base+0x47a0910)
commands
silent
printf "\nHIT screenshot_getter_47a0910\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx
bt 18
continue
end

break *($base+0x47a09b0)
commands
silent
printf "\nHIT screenshot_init_47a09b0\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx
x/48gx $rdi
bt 18
continue
end

break *($base+0x47a0ab0)
commands
silent
printf "\nHIT screenshot_wrapper_47a0ab0\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx
x/48gx $rdi
bt 18
continue
end

break *($base+0x47a42f0)
commands
silent
printf "\nHIT screenshot_target_47a42f0\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx
x/64gx $rdi
bt 18
continue
end

break *($base+0x47a43f0)
commands
silent
printf "\nHIT screenshot_cleanup_47a43f0\n"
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
printf "\nHIT screenshoter_method_4775140\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx
x/64gx $rdi
bt 18
continue
end

break *($base+0x47757d0)
commands
silent
printf "\nHIT screenshoter_method_47757d0\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx
x/64gx $rdi
bt 18
continue
end

break *($base+0x4775950)
commands
silent
printf "\nHIT screenshoter_method_4775950\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx
x/64gx $rdi
bt 18
continue
end

continue
