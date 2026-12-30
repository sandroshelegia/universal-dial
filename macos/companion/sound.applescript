on run argv
 set op to item 1 of argv
 if op is "level" then
  set v to (item 2 of argv) as integer
  if v < 0 or v > 100 then error "Invalid level"
 end if
 -- DisplayPort and HDMI can have no adjustable system output. Never
 -- launch Music or change a paused player's volume for another app.
 if (output volume of (get volume settings)) is missing value then
  if application "Music" is not running then return "-1" & tab & "false"
  tell application "Music"
   if player state is not playing then return "-1" & tab & "false"
   if op is "level" then
    set sound volume to v
    if v > 0 then set mute to false
   else if op is "mute" then
    set mute to (item 2 of argv is "1")
   end if
   return (sound volume as text) & tab & (mute as text)
  end tell
 end if
 if op is "level" then
  set volume output volume v without output muted
 else if op is "mute" then
  if item 2 of argv is "1" then
   set volume with output muted
  else
   set volume without output muted
  end if
 end if
 set v to get volume settings
 return ((output volume of v) as text) & tab & ((output muted of v) as text)
end run
