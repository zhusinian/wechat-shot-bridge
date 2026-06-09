set pagination off
set confirm off

break *0x592c6d146930
commands
silent
printf "\nHIT service_vfunc_00 0x592c6d146930\n"
info registers rdi rsi rdx rcx r8 r9
bt 12
continue
end

break *0x592c6d146950
commands
silent
printf "\nHIT service_vfunc_01 0x592c6d146950\n"
info registers rdi rsi rdx rcx r8 r9
bt 12
continue
end

break *0x592c6d1469b0
commands
silent
printf "\nHIT service_vfunc_02 0x592c6d1469b0\n"
info registers rdi rsi rdx rcx r8 r9
bt 12
continue
end

break *0x592c6d1901c0
commands
silent
printf "\nHIT service_vfunc_03 0x592c6d1901c0\n"
info registers rdi rsi rdx rcx r8 r9
bt 12
continue
end

break *0x592c6d190230
commands
silent
printf "\nHIT service_vfunc_04 0x592c6d190230\n"
info registers rdi rsi rdx rcx r8 r9
bt 12
continue
end

break *0x592c71a4a7f0
commands
silent
printf "\nHIT service_vfunc_05 0x592c71a4a7f0\n"
info registers rdi rsi rdx rcx r8 r9
bt 12
continue
end

break *0x592c71a4ae20
commands
silent
printf "\nHIT service_vfunc_06 0x592c71a4ae20\n"
info registers rdi rsi rdx rcx r8 r9
bt 12
continue
end

break *0x592c71a4adf0
commands
silent
printf "\nHIT service_vfunc_07 0x592c71a4adf0\n"
info registers rdi rsi rdx rcx r8 r9
bt 12
continue
end

break *0x592c71a4ae00
commands
silent
printf "\nHIT service_vfunc_08 0x592c71a4ae00\n"
info registers rdi rsi rdx rcx r8 r9
bt 12
continue
end

break *0x592c71a4ae10
commands
silent
printf "\nHIT service_vfunc_09 0x592c71a4ae10\n"
info registers rdi rsi rdx rcx r8 r9
bt 12
continue
end

continue
