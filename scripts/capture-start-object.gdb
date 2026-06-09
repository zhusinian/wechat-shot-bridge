set pagination off
set confirm off

break *0x592c6999f000+0x47a5797
commands
silent
printf "\nHIT call_start_gnome_screenshot\n"
info registers rbx rdi rsi rdx rcx r8 r9
x/32gx $rbx
bt 16
continue
end

break *0x592c6999f000+0x47a1060
commands
silent
printf "\nHIT start_gnome_screenshot_func\n"
info registers rbx rdi rsi rdx rcx r8 r9
x/32gx $rdi
bt 16
continue
end

continue
