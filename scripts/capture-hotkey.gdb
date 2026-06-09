set pagination off
set confirm off

break *0x5e5200233000+0x3ee0cf8
commands
silent
printf "\nHIT nativeShortcutInvoked-meta\n"
bt 16
continue
end

break *0x5e5200233000+0x3ee0e92
commands
silent
printf "\nHIT addShortcutInvoked-meta\n"
bt 16
continue
end

break *0x5e5200233000+0x434de40
commands
silent
printf "\nHIT HandleHotkeys-connect-area\n"
bt 16
continue
end

continue
