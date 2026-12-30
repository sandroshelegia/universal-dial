-- Called only for the local Music library. No track names are executable code.
on cleanText(t)
 if t is missing value then return ""
 set oldDelim to AppleScript's text item delimiters
 set AppleScript's text item delimiters to {tab, return, linefeed}
 set parts to text items of (t as text)
 set AppleScript's text item delimiters to " "
 set v to parts as text
 set AppleScript's text item delimiters to oldDelim
 return v
end cleanText

on run argv
 set op to item 1 of argv
 if op is in {"star", "unstar", "read", "upcoming", "preload", "cover", "art"} and not (application id "com.apple.Music" is running) then return ""
 tell application id "com.apple.Music"
  if op is "star" or op is "unstar" then
   set wanted to item 2 of argv
   if length of wanted is not 16 then return ""
   set t to current track
   if (persistent ID of t as text) is not wanted then return ""
   set favorited of t to (op is "star")
   return (favorited of t) as text
  else if op is "toggle" then
   playpause
  else if op is "next" then
   next track
  else if op is "previous" then
   previous track
  else if op is "read" then
   set plid to ""
   try
    set plid to persistent ID of current playlist
   end try
   try
    set t to current track
    set tid to ""
    try
     set tid to my cleanText(persistent ID of t)
    end try
    set starState to ""
    try
     set starState to (favorited of t) as text
    end try
    return (my cleanText(name of t)) & tab & (my cleanText(artist of t)) & tab & ((player state is playing) as string) & tab & plid & tab & tid & tab & starState
   on error
    return ""
   end try
  else if op is "catalog" or op is "preload" then
   set rows to ""
   repeat with p in user playlists
    try
     if (class of p is not folder playlist) and (count tracks of p) > 0 then
      set fav to false
      try
       set fav to favorited of p
      end try
      set rows to rows & (persistent ID of p) & tab & (my cleanText(name of p)) & tab & (fav as text) & linefeed
     end if
    end try
   end repeat
   return rows
  else if op is in {"list", "cover", "art", "upcoming"} then
   set wanted to item 2 of argv
   set metadata to ""
   if op is "upcoming" then
    -- Do not advance playback or change the user's indexing and shuffle options.
    try
     if song repeat is one or (shuffle enabled and fixed indexing) then return ""
     set p to current playlist
     set n to index of current track
     if n < 1 or persistent ID of track n of p is not wanted then return ""
     set nextIndex to n + 1
     if nextIndex > (count tracks of p) then
      if song repeat is not all then return ""
      set nextIndex to 1
     end if
     set t to track nextIndex of p
     set metadata to (persistent ID of t) & tab & (my cleanText(name of t)) & tab & (my cleanText(artist of t))
    on error
     return ""
    end try
   else if op is "art" then
    set t to current track
    if persistent ID of t is not wanted then return ""
   else
    set p to first user playlist whose persistent ID is wanted
    if op is "list" then
     play p
     return ""
    end if
    set total to count tracks of p
    if total > 4 then set total to 4
    set img to missing value
    repeat with n from 1 to total
     set t to track n of p
     try
      set img to raw data of artwork 1 of t
      if img is not missing value then exit repeat
     end try
    end repeat
    if img is missing value then return ""
   end if
   if op is not "cover" then set img to raw data of artwork 1 of t
   set fh to open for access (POSIX file (item 3 of argv)) with write permission
   try
    set eof of fh to 0
    write img to fh
   on error
    close access fh
    return ""
   end try
   close access fh
   return metadata
  end if
 end tell
 return ""
end run
