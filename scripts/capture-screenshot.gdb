set pagination off
set confirm off

# mmui::ScreenshotView type/cast helper
break *0x592c6999f000+0x379b120
commands
silent
printf "\nHIT ScreenshotView type helper\n"
bt 20
continue
end

# mmui::ScreenShotClientService type/cast helper
break *0x592c6999f000+0x37a7950
commands
silent
printf "\nHIT ScreenShotClientService type helper\n"
bt 20
continue
end

# Candidate vtable methods around ScreenShotClientService address point
break *0x592c6999f000+0x37a69d0
commands
silent
printf "\nHIT service candidate 37a69d0\n"
bt 20
continue
end

break *0x592c6999f000+0x37a69f0
commands
silent
printf "\nHIT service candidate 37a69f0\n"
bt 20
continue
end

break *0x592c6999f000+0x37a6a50
commands
silent
printf "\nHIT service candidate 37a6a50\n"
bt 20
continue
end

continue
