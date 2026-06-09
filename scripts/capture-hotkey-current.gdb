set pagination off
set confirm off

set $base = 0x592c6999f000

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

break *($base+0x37e1200)
commands
silent
printf "\nHIT ScreenShoter_moc_slot_37e1200\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx
bt 18
continue
end

break *($base+0x37e12f0)
commands
silent
printf "\nHIT ScreenShoter_moc_slot_37e12f0\n"
info registers rdi rsi rdx rcx r8 r9 rax rbx
bt 18
continue
end

continue
