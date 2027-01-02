// Universal Dial · Home Assistant dashboard card. All edits stay local until Save.
(() => {
  "use strict";
  const TAG = "unified-dial";
  if (customElements.get(TAG)) return;

  // Generated from modules.json by tools/catalog.py.
  const screens = {
    "lights": {"title": "Lights", "noun": "light", "domain": "light", "limit": 14, "icons": ["lamp", "pendant", "ceiling", "yard", "picture", "ac", "arrow-split-horizontal", "auto", "back", "cameras", "check", "chevron-down", "chevron-up", "clear-night", "cloudy", "cool", "delete-outline", "desk", "door", "download", "exceptional", "fast-forward-15", "fire", "fireplace", "fog", "gate", "gate-open", "hail", "home", "lightning", "lightning-rainy", "lights", "mac", "media", "next", "night", "partlycloudy", "pause", "play", "playlist", "plus", "pouring", "power", "previous", "radiator", "rainy", "refresh", "rewind-15", "scenes", "scores", "settings", "signal", "snowy", "snowy-rainy", "star", "star-outline", "sunny", "swing-off", "thermometer", "unknown", "upload", "water", "weather-sunset-up", "windy", "windy-variant"], "color": "#ffc107"},
    "climate": {"title": "Climate", "noun": "unit", "domain": "climate", "limit": 11, "icons": ["ac", "radiator", "fire"], "color": "#2196f3"},
    "weather": {"title": "Weather", "noun": "source", "domain": "weather", "limit": 1, "icons": ["weather"], "color": "#ff9815"},
    "media": {"title": "Media", "noun": "player", "domain": "media_player", "limit": 1, "icons": ["music"], "color": "#ff405e"},
    "mac": {"title": "Computer", "noun": "Mac", "domain": "local", "limit": 1, "icons": ["mac"], "color": "#cf5070"},
    "scenes": {"title": "Scenes", "noun": "scene", "domain": "scene", "limit": 6, "icons": ["scene"], "color": "#a870ed"},
    "cameras": {"title": "Cameras", "noun": "camera", "domain": "camera", "limit": 10, "icons": ["cameras"], "color": "#00d3a6"},
    "gate": {"title": "Gate", "noun": "control", "domain": "button", "limit": 5, "icons": ["gate", "door", "snapshot", "bell", "call_guard"], "color": "#a870ed"},
    "desk": {"title": "Desk", "noun": "timer", "domain": "local", "limit": 1, "icons": ["desk"], "color": "#26dff5"},
    "routines": {"title": "Routines", "noun": "routine", "domain": "scene", "limit": 2, "icons": ["morning", "night"], "color": "#4b91e6"},
    "scores": {"title": "Scores", "noun": "team", "domain": "sensor", "limit": 6, "icons": ["scores"], "color": "#40bb86"}
  };
  const artwork = {
    "ac": [["path", {"transform": "translate(12 12) scale(0.90909091) translate(-12 -12.508)", "fill": "none", "stroke": "currentColor", "stroke-width": "2", "stroke-linecap": "round", "stroke-linejoin": "round", "d": "M18 17.5a2.5 2.5 0 1 1-4 2.03V12M6 12H4a2 2 0 0 1-2-2V5a2 2 0 0 1 2-2h16a2 2 0 0 1 2 2v5a2 2 0 0 1-2 2h-2M6 8h12M6.6 15.572A2 2 0 1 0 10 17v-5"}]],
    "arrow-split-horizontal": [["path", {"fill": "currentColor", "d": "M8,18H11V15H2V13H22V15H13V18H16L12,22L8,18M12,2L8,6H11V9H2V11H22V9H13V6H16L12,2Z"}]],
    "auto": [["path", {"d": "M256 320V256L341 341L256 427V363Q210 363 170.5 340.0Q131 317 108.0 277.5Q85 238 85 192Q85 143 112 101L143 132Q128 160 128 192Q128 227 145.0 256.5Q162 286 191.5 303.0Q221 320 256 320ZM400 283 369 252Q384 223 384 192Q384 157 367.0 127.5Q350 98 320.5 81.0Q291 64 256 64V128L171 43L256 -43V21Q302 21 341.5 44.0Q381 67 404.0 106.5Q427 146 427 192Q427 241 400 283Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-256 -192)", "fill": "currentColor"}]],
    "back": [["path", {"d": "M427 213V171H171L288 53L258 23L89 192L258 361L288 331L171 213Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-258 -192)", "fill": "currentColor"}]],
    "cameras": [["path", {"d": "M363 224V299Q363 308 356.5 314.0Q350 320 341 320H85Q76 320 70.0 314.0Q64 308 64 299V85Q64 76 70.0 70.0Q76 64 85 64H341Q350 64 356.5 70.0Q363 76 363 85V160L448 75V309Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-256 -192)", "fill": "currentColor"}]],
    "ceiling": [["path", {"d": "M315 213 358 128H154L197 213ZM277 363H235V256H171L85 85H427L341 256H277ZM299 64H213Q213 46 225.5 33.5Q238 21 256.0 21.0Q274 21 286.5 33.5Q299 46 299 64Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-256 -192)", "fill": "currentColor"}]],
    "check": [["path", {"d": "M448 299 192 43 75 160 105 190 192 103 418 329Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-261.5 -186)", "fill": "currentColor"}]],
    "chevron-down": [["path", {"fill": "currentColor", "d": "M7.41,8.58L12,13.17L16.59,8.58L18,10L12,16L6,10L7.41,8.58Z"}]],
    "chevron-up": [["path", {"fill": "currentColor", "d": "M7.41,15.41L12,10.83L16.59,15.41L18,14L12,8L6,14L7.41,15.41Z"}]],
    "clear-night": [["path", {"fill": "#81d4fa", "d": "M17.75,4.09L15.22,6.03L16.13,9.09L13.5,7.28L10.87,9.09L11.78,6.03L9.25,4.09L12.44,4L13.5,1L14.56,4L17.75,4.09M21.25,11L19.61,12.25L20.2,14.23L18.5,13.06L16.8,14.23L17.39,12.25L15.75,11L17.81,10.95L18.5,9L19.19,10.95L21.25,11M18.97,15.95C19.8,15.87 20.69,17.05 20.16,17.8C19.84,18.25 19.5,18.67 19.08,19.07C15.17,23 8.84,23 4.94,19.07C1.03,15.17 1.03,8.83 4.94,4.93C5.34,4.53 5.76,4.17 6.21,3.85C6.96,3.32 8.14,4.21 8.06,5.04C7.79,7.9 8.75,10.87 10.95,13.06C13.14,15.26 16.1,16.22 18.97,15.95M17.33,17.97C14.5,17.81 11.7,16.64 9.53,14.5C7.36,12.31 6.2,9.5 6.04,6.68C3.23,9.82 3.34,14.64 6.35,17.66C9.37,20.67 14.19,20.78 17.33,17.97Z"}]],
    "cloudy": [["path", {"fill": "#f9f9f9", "d": "M6,19A5,5 0 0,1 1,14A5,5 0 0,1 6,9C7,6.65 9.3,5 12,5C15.43,5 18.24,7.66 18.5,11.03L19,11A4,4 0 0,1 23,15A4,4 0 0,1 19,19H6M19,13H17V12A5,5 0 0,0 12,7C9.5,7 7.45,8.82 7.06,11.19C6.73,11.07 6.37,11 6,11A3,3 0 0,0 3,14A3,3 0 0,0 6,17H19A2,2 0 0,0 21,15A2,2 0 0,0 19,13Z"}]],
    "cool": [["path", {"d": "M444 150 394 137 351 161V223L394 247L444 234L455 275L417 285L427 323L385 334L372 284L330 260L277 291V339L314 375L284 405L256 378L228 405L198 375L235 339V291L181 260L139 284L126 334L85 323L95 285L58 275L69 234L118 247L161 223V161L118 137L69 150L58 109L95 99L85 61L127 50L140 100L182 124L235 93V45L198 9L228 -21L256 6L284 -21L314 9L277 45V93L331 124L373 100L387 51L427 61L417 99L454 109ZM203 223 256 254 309 223V161L256 130L203 161Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-256.5 -192)", "fill": "currentColor"}]],
    "delete-outline": [["path", {"fill": "currentColor", "d": "M6,19A2,2 0 0,0 8,21H16A2,2 0 0,0 18,19V7H6V19M8,9H16V19H8V9M15.5,4L14.5,3H9.5L8.5,4H5V6H19V4H15.5Z"}]],
    "desk": [["path", {"fill": "currentColor", "d": "M3 6H21C21.55 6 22 6.45 22 7C22 7.55 21.55 8 21 8V19H19V17H15V19H13V8H5V19H3V8C2.45 8 2 7.55 2 7C2 6.45 2.45 6 3 6M16 10.5V11H18V10.5C18 10.22 17.78 10 17.5 10H16.5C16.22 10 16 10.22 16 10.5M16 14.5V15H18V14.5C18 14.22 17.78 14 17.5 14H16.5C16.22 14 16 14.22 16 14.5Z"}]],
    "door": [["path", {"fill": "currentColor", "d": "M12,3C10.89,3 10,3.89 10,5H3V19H2V21H22V19H21V5C21,3.89 20.11,3 19,3H12M12,5H19V19H12V5M5,11H7V13H5V11Z"}]],
    "download": [["path", {"fill": "currentColor", "d": "M5,20H19V18H5M19,9H15V3H9V9H5L12,16L19,9Z"}]],
    "exceptional": [["path", {"fill": "#ff9815", "d": "M12,2L1,21H23M12,6L19.53,19H4.47M11,10V14H13V10M11,16V18H13V16"}]],
    "fast-forward-15": [["path", {"d": "M245 384Q287 384 324.5 369.5Q362 355 393 329L448 384V235H299L355 291Q307 331 245 331Q189 331 144.5 298.0Q100 265 83 213L33 230Q55 298 113.5 341.0Q172 384 245 384ZM213 192V-21H171V149H128V192ZM256 192H384V149H299V107H341Q359 107 371.5 94.5Q384 82 384 64V21Q384 4 371.5 -8.5Q359 -21 341 -21H256V21H341V64H256Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-240.5 -181.5)", "fill": "currentColor"}]],
    "fire": [["path", {"d": "M377 209Q373 214 363 224L360 227Q354 232 340 242Q324 255 316 262Q292 285 287.0 319.5Q282 354 298 384Q272 378 244 356Q203 322 188.5 269.0Q174 216 193 166Q195 162 195 159Q195 151 187.5 148.0Q180 145 174 151Q172 152 171 154Q153 177 150.0 207.0Q147 237 159 264Q133 242 119.0 208.0Q105 174 107 139Q109 118 113 107Q117 90 128 70Q145 43 173.5 24.5Q202 6 234 2Q270 -3 303 5Q338 13 363 36Q393 63 402.0 101.5Q411 140 396 177L393 182Q389 192 377 209ZM309 75Q298 65 286 62Q269 56 251 62Q236 67 224 79Q242 84 253.5 96.0Q265 108 269 123Q272 135 266 157L263 171Q259 195 267 215Q274 199 280.0 192.0Q286 185 299.0 173.5Q312 162 317 155Q325 145 328 132Q329 128 329 123Q330 110 324.5 96.5Q319 83 309 75Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-256.0625 -192.0385)", "fill": "currentColor"}]],
    "fireplace": [["path", {"fill": "currentColor", "d": "M22,22H2V20H22V22M22,6H2V3H22V6M20,7V19H17V11C17,11 14.5,10 12,10C9.5,10 7,11 7,11V19H4V7H20M14.5,14.67H14.47L14.81,15.22L14.87,15.34C15.29,16.35 15,17.5 14.21,18.24C13.5,18.9 12.5,19.07 11.58,18.95C10.71,18.84 9.9,18.29 9.45,17.53C9.3,17.3 9.19,17.03 9.13,16.77L9,16.11C8.96,15.15 9.34,14.14 10.06,13.54C9.73,14.26 9.81,15.16 10.3,15.79L10.36,15.87C10.44,15.94 10.55,15.97 10.64,15.92C10.73,15.89 10.8,15.8 10.8,15.7L10.76,15.56C10.23,14.17 10.68,12.55 11.79,11.63C12.1,11.38 12.5,11.15 12.87,11.05C12.46,11.87 12.61,12.93 13.25,13.57L14.14,14.3L14.5,14.67M13.11,17.44V17.44C13.37,17.2 13.53,16.8 13.5,16.44V16.25C13.38,15.65 12.85,15.46 12.5,15L12.26,14.55C12.13,14.85 12.12,15.13 12.17,15.46C12.23,15.8 12.37,16.09 12.29,16.44C12.2,16.83 11.9,17.22 11.37,17.35C11.67,17.64 12.15,17.87 12.64,17.71L13.11,17.44Z"}]],
    "fog": [["path", {"fill": "#d4d4d4", "d": "M3,15H13A1,1 0 0,1 14,16A1,1 0 0,1 13,17H3A1,1 0 0,1 2,16A1,1 0 0,1 3,15M16,15H21A1,1 0 0,1 22,16A1,1 0 0,1 21,17H16A1,1 0 0,1 15,16A1,1 0 0,1 16,15M3,19H5A1,1 0 0,1 6,20A1,1 0 0,1 5,21H3A1,1 0 0,1 2,20A1,1 0 0,1 3,19M8,19H21A1,1 0 0,1 22,20A1,1 0 0,1 21,21H8A1,1 0 0,1 7,20A1,1 0 0,1 8,19Z"}], ["path", {"fill": "#f9f9f9", "d": "M1,12A5,5 0 0,1 6,7C7,4.65 9.3,3 12,3C15.43,3 18.24,5.66 18.5,9.03L19,9C21.19,9 22.97,10.76 23,13H21A2,2 0 0,0 19,11H17V10A5,5 0 0,0 12,5C9.5,5 7.45,6.82 7.06,9.19C6.73,9.07 6.37,9 6,9A3,3 0 0,0 3,12C3,12.35 3.06,12.69 3.17,13H1.1L1,12"}]],
    "gate": [["path", {"d": "M171 384Q153 384 140.5 371.5Q128 359 128 341V0H384V341Q384 359 371.5 371.5Q359 384 341 384ZM171 341H341V43H171ZM277 213V171H320V213Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-256 -192)", "fill": "currentColor"}]],
    "gate-open": [["path", {"fill": "currentColor", "d": "M15 6V11H13V7H11V11H9V9H7V21H9V19H11V21H12.09C12.03 20.67 12 20.34 12 20C12 18.82 12.35 17.67 13 16.69V13H15V14.81C15.62 14.45 16.3 14.21 17 14.09V13H19V14.09C19.7 14.21 20.38 14.45 21 14.81V13H22V11H21V6H19V11H17V6H15M9 13H11V17H9V13M19 17V19H15V21H19V23L22 20L19 17Z"}]],
    "hail": [["path", {"fill": "#f9f9f9", "d": "M6,14A1,1 0 0,1 7,15A1,1 0 0,1 6,16A5,5 0 0,1 1,11A5,5 0 0,1 6,6C7,3.65 9.3,2 12,2C15.43,2 18.24,4.66 18.5,8.03L19,8A4,4 0 0,1 23,12A4,4 0 0,1 19,16H18A1,1 0 0,1 17,15A1,1 0 0,1 18,14H19A2,2 0 0,0 21,12A2,2 0 0,0 19,10H17V9A5,5 0 0,0 12,4C9.5,4 7.45,5.82 7.06,8.19C6.73,8.07 6.37,8 6,8A3,3 0 0,0 3,11A3,3 0 0,0 6,14"}], ["path", {"fill": "#30b3ff", "d": "M10,18A2,2 0 0,1 12,20A2,2 0 0,1 10,22A2,2 0 0,1 8,20A2,2 0 0,1 10,18M14.5,16A1.5,1.5 0 0,1 16,17.5A1.5,1.5 0 0,1 14.5,19A1.5,1.5 0 0,1 13,17.5A1.5,1.5 0 0,1 14.5,16M10.5,12A1.5,1.5 0 0,1 12,13.5A1.5,1.5 0 0,1 10.5,15A1.5,1.5 0 0,1 9,13.5A1.5,1.5 0 0,1 10.5,12Z"}]],
    "home": [["path", {"d": "M256 327 363 231V64H320V192H192V64H149V231ZM256 384 43 192H107V21H235V149H277V21H405V192H469Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-256 -202.5)", "fill": "currentColor"}]],
    "lightning": [["path", {"fill": "#f9f9f9", "d": "M6,16A5,5 0 0,1 1,11A5,5 0 0,1 6,6C7,3.65 9.3,2 12,2C15.43,2 18.24,4.66 18.5,8.03L19,8A4,4 0 0,1 23,12A4,4 0 0,1 19,16H18A1,1 0 0,1 17,15A1,1 0 0,1 18,14H19A2,2 0 0,0 21,12A2,2 0 0,0 19,10H17V9A5,5 0 0,0 12,4C9.5,4 7.45,5.82 7.06,8.19C6.73,8.07 6.37,8 6,8A3,3 0 0,0 3,11A3,3 0 0,0 6,14H7A1,1 0 0,1 8,15A1,1 0 0,1 7,16H6"}], ["path", {"fill": "#ff9815", "d": "M12,11H15L13,15H15L11.25,22L12,17H9.5L12,11Z"}]],
    "lightning-rainy": [["path", {"fill": "#f9f9f9", "d": "M4.5,13.59C5,13.87 5.14,14.5 4.87,14.96C4.59,15.44 4,15.6 3.5,15.33V15.33C2,14.47 1,12.85 1,11A5,5 0 0,1 6,6C7,3.65 9.3,2 12,2C15.43,2 18.24,4.66 18.5,8.03L19,8A4,4 0 0,1 23,12A4,4 0 0,1 19,16A1,1 0 0,1 18,15A1,1 0 0,1 19,14A2,2 0 0,0 21,12A2,2 0 0,0 19,10H17V9A5,5 0 0,0 12,4C9.5,4 7.45,5.82 7.06,8.19C6.73,8.07 6.37,8 6,8A3,3 0 0,0 3,11C3,12.11 3.6,13.08 4.5,13.6V13.59"}], ["path", {"fill": "#ff9815", "d": "M9.5,11H12.5L10.5,15H12.5L8.75,22L9.5,17H7L9.5,11"}], ["path", {"fill": "#30b3ff", "d": "M17.5,18.67C17.5,19.96 16.5,21 15.25,21C14,21 13,19.96 13,18.67C13,17.12 15.25,14.5 15.25,14.5C15.25,14.5 17.5,17.12 17.5,18.67Z"}]],
    "lights": [["path", {"d": "M256 405Q297 405 331.0 385.0Q365 365 385.0 331.0Q405 297 405 256Q405 219 388.0 186.5Q371 154 341 134V85Q341 76 335.0 70.0Q329 64 320 64H192Q183 64 177.0 70.0Q171 76 171 85V134Q141 154 124.0 186.5Q107 219 107 256Q107 297 127.0 331.0Q147 365 181.0 385.0Q215 405 256 405ZM192 0V21H320V0Q320 -9 314.0 -15.0Q308 -21 299 -21H213Q204 -21 198.0 -15.0Q192 -9 192 0ZM256 363Q227 363 202.5 348.5Q178 334 163.5 309.5Q149 285 149 256Q149 224 167.0 197.5Q185 171 213 158V107H299V158Q327 171 345.0 197.5Q363 224 363 256Q363 285 348.5 309.5Q334 334 309.5 348.5Q285 363 256 363Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-256 -192)", "fill": "currentColor"}]],
    "mac": [["path", {"d": "M85 320H427V107H85ZM427 64Q444 64 456.5 76.5Q469 89 469 107V320Q469 338 456.5 350.5Q444 363 427 363H85Q68 363 55.5 350.5Q43 338 43 320V107Q43 89 55.5 76.5Q68 64 85 64H0V21H512V64Z", "transform": "translate(12 12) scale(0.0390625 -0.0390625) translate(-256 -192)", "fill": "currentColor"}], ["path", {"d": "M171 338V40L405 189Z", "transform": "translate(12 11.2857) scale(0.01953125 -0.01953125) translate(-288 -189)", "fill": "currentColor"}]],
    "media": [["path", {"d": "M448 384V117Q448 86 426.0 64.5Q404 43 373.0 43.0Q342 43 320.5 64.5Q299 86 299.0 117.0Q299 148 320.5 170.0Q342 192 373 192Q390 192 405 185V310L192 265V75Q192 44 170.0 22.0Q148 0 117.0 0.0Q86 0 64.5 22.0Q43 44 43.0 75.0Q43 106 64.5 127.5Q86 149 117 149Q134 149 149 142V320Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-245.5 -192)", "fill": "currentColor"}]],
    "next": [["path", {"d": "M341 64H384V320H341ZM128 64 309 192 128 320Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-256 -192)", "fill": "currentColor"}]],
    "night": [["path", {"fill": "currentColor", "d": "M6 5C5.47 5 5 5.21 4.59 5.6S4 6.45 4 7V10C3.45 10 3 10.19 2.6 10.59S2 11.47 2 12V17H3.33L4 19H5L5.67 17H18.33L19 19H20L20.67 17H22V12C22 11.47 21.79 11 21.4 10.59C21 10.19 20.55 10 20 10V7C20 6.45 19.81 6 19.41 5.6S18.53 5 18 5M6 7H11V10H6M13 7H18V10H13Z"}]],
    "partlycloudy": [["path", {"fill": "#ff9815", "d": "M12.74,5.47C15.1,6.5 16.35,9.03 15.92,11.46L14,10.34C13.38,10.12 12.7,10 12,10C10.16,10 8.5,10.83 7.41,12.13L6.27,14C5,12.45 4.6,10.24 5.5,8.26C6.72,5.5 9.97,4.24 12.74,5.47ZM11.93,7.3C10.16,6.5 8.09,7.31 7.31,9.07C6.85,10.09 6.93,11.22 7.41,12.13C8.5,10.83 10.16,10 12,10C12.7,10 13.38,10.12 14,10.34C13.94,9.06 13.18,7.86 11.93,7.3M13.55,3.64C13,3.4 12.45,3.23 11.88,3.12L14.37,1.82L15.27,4.71C14.76,4.29 14.19,3.93 13.55,3.64M6.09,4.44C5.6,4.79 5.17,5.19 4.8,5.63L4.91,2.82L7.87,3.5C7.25,3.71 6.65,4.03 6.09,4.44M18,9.71C17.91,9.12 17.78,8.55 17.59,8L19.97,9.5L17.92,11.73C18.03,11.08 18.05,10.4 18,9.71M3.04,11.3C3.11,11.9 3.24,12.47 3.43,13L1.06,11.5L3.1,9.28C3,9.93 2.97,10.61 3.04,11.3"}], ["path", {"fill": "#f9f9f9", "d": "M6.27,14C7.10,11.56 9.31,10 12,10C13.50,10 14.87,10.55 15.92,11.46C17.19,12.56 18,14.19 18,16V16.17C18.31,16.06 18.65,16 19,16A3,3 0 0,1 22,19A3,3 0 0,1 19,22H6A4,4 0 0,1 2,18A4,4 0 0,1 6,14H6.27ZM19,18H16V16A4,4 0 0,0 12,12A4,4 0 0,0 8,16H6A2,2 0 0,0 4,18A2,2 0 0,0 6,20H19A1,1 0 0,0 20,19A1,1 0 0,0 19,18Z"}]],
    "pause": [["path", {"d": "M299 43H384V341H299ZM128 43H213V341H128Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-256 -192)", "fill": "currentColor"}]],
    "pendant": [["path", {"d": "M171 256H235V363H277V256H341L427 85H85ZM299 64Q299 46 286.5 33.5Q274 21 256.0 21.0Q238 21 225.5 33.5Q213 46 213 64Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-256 -192)", "fill": "currentColor"}]],
    "picture": [["path", {"d": "M405 43H107V341H405ZM405 384H107Q89 384 76.5 371.5Q64 359 64 341V43Q64 25 76.5 12.5Q89 0 107 0H405Q423 0 435.5 12.5Q448 25 448 43V341Q448 359 435.5 371.5Q423 384 405 384ZM298 186 239 110 197 161 139 85H373Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-256 -192)", "fill": "currentColor"}]],
    "play": [["path", {"d": "M171 338V40L405 189Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-288 -189)", "fill": "currentColor"}]],
    "playlist": [["path", {"fill": "currentColor", "d": "M2 4H14V6H2ZM2 9H14V11H2ZM2 14H10V16H2ZM16 4H22V8H18V17A3.5 3.5 0 1 1 16 13.84Z"}]],
    "plus": [["path", {"fill": "currentColor", "d": "M19,13H13V19H11V13H5V11H11V5H13V11H19V13Z"}]],
    "pouring": [["path", {"fill": "#30b3ff", "d": "M9,12C9.53,12.14 9.85,12.69 9.71,13.22L8.41,18.05C8.27,18.59 7.72,18.9 7.19,18.76C6.65,18.62 6.34,18.07 6.5,17.54L7.78,12.71C7.92,12.17 8.47,11.86 9,12M13,12C13.53,12.14 13.85,12.69 13.71,13.22L11.64,20.95C11.5,21.5 10.95,21.8 10.41,21.66C9.88,21.5 9.56,20.97 9.7,20.43L11.78,12.71C11.92,12.17 12.47,11.86 13,12M17,12C17.53,12.14 17.85,12.69 17.71,13.22L16.41,18.05C16.27,18.59 15.72,18.9 15.19,18.76C14.65,18.62 14.34,18.07 14.5,17.54L15.78,12.71C15.92,12.17 16.47,11.86 17,12"}], ["path", {"fill": "#f9f9f9", "d": "M17,10V9A5,5 0 0,0 12,4C9.5,4 7.45,5.82 7.06,8.19C6.73,8.07 6.37,8 6,8A3,3 0 0,0 3,11C3,12.11 3.6,13.08 4.5,13.6V13.59C5,13.87 5.14,14.5 4.87,14.96C4.59,15.43 4,15.6 3.5,15.32V15.33C2,14.47 1,12.85 1,11A5,5 0 0,1 6,6C7,3.65 9.3,2 12,2C15.43,2 18.24,4.66 18.5,8.03L19,8A4,4 0 0,1 23,12C23,13.5 22.2,14.77 21,15.46V15.46C20.5,15.73 19.91,15.57 19.63,15.09C19.36,14.61 19.5,14 20,13.72V13.73C20.6,13.39 21,12.74 21,12A2,2 0 0,0 19,10H17Z"}]],
    "power": [["path", {"d": "M353 332 322 301Q351 284 367.5 255.0Q384 226 384.0 191.5Q384 157 367.0 127.5Q350 98 320.5 81.0Q291 64 256.0 64.0Q221 64 191.5 81.0Q162 98 145.0 127.5Q128 157 128.0 191.5Q128 226 144.5 255.0Q161 284 189 301L159 332Q125 308 105.0 271.5Q85 235 85 192Q85 146 108.0 106.5Q131 67 170.5 44.0Q210 21 256.0 21.0Q302 21 341.5 44.0Q381 67 404.0 106.5Q427 146 427 192Q427 235 407.0 271.5Q387 308 353 332ZM277 384H235V171H277Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-256 -202.5)", "fill": "currentColor"}]],
    "previous": [["path", {"d": "M128 64V320H171V64ZM203 192 384 320V64Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-256 -192)", "fill": "currentColor"}]],
    "radiator": [["path", {"fill": "none", "stroke": "currentColor", "stroke-width": "2.3", "stroke-linecap": "round", "stroke-linejoin": "round", "d": "M1 17h2V7.25a2.25 2.25 0 0 1 4.5 0v9.5a2.25 2.25 0 0 0 4.5 0v-9.5a2.25 2.25 0 0 1 4.5 0v9.5a2.25 2.25 0 0 0 4.5 0V7h2", "transform": "translate(12 12) scale(0.82304527) translate(-12 -12)"}]],
    "rainy": [["path", {"fill": "#f9f9f9", "d": "M6,14.03A1,1 0 0,1 7,15.03C7,15.58 6.55,16.03 6,16.03C3.24,16.03 1,13.79 1,11.03C1,8.27 3.24,6.03 6,6.03C7,3.68 9.3,2.03 12,2.03C15.43,2.03 18.24,4.69 18.5,8.06L19,8.03A4,4 0 0,1 23,12.03C23,14.23 21.21,16.03 19,16.03H18C17.45,16.03 17,15.58 17,15.03C17,14.47 17.45,14.03 18,14.03H19A2,2 0 0,0 21,12.03A2,2 0 0,0 19,10.03H17V9.03C17,6.27 14.76,4.03 12,4.03C9.5,4.03 7.45,5.84 7.06,8.21C6.73,8.09 6.37,8.03 6,8.03A3,3 0 0,0 3,11.03A3,3 0 0,0 6,14.03"}], ["path", {"fill": "#30b3ff", "d": "M12,14.15C12.18,14.39 12.37,14.66 12.56,14.94C13,15.56 14,17.03 14,18C14,19.11 13.1,20 12,20A2,2 0 0,1 10,18C10,17.03 11,15.56 11.44,14.94C11.63,14.66 11.82,14.4 12,14.15M12,11.03L11.5,11.59C11.5,11.59 10.65,12.55 9.79,13.81C8.93,15.06 8,16.56 8,18A4,4 0 0,0 12,22A4,4 0 0,0 16,18C16,16.56 15.07,15.06 14.21,13.81C13.35,12.55 12.5,11.59 12.5,11.59"}]],
    "refresh": [["path", {"fill": "currentColor", "d": "M17.65,6.35C16.2,4.9 14.21,4 12,4A8,8 0 0,0 4,12A8,8 0 0,0 12,20C15.73,20 18.84,17.45 19.73,14H17.65C16.83,16.33 14.61,18 12,18A6,6 0 0,1 6,12A6,6 0 0,1 12,6C13.66,6 15.14,6.69 16.22,7.78L13,11H20V4L17.65,6.35Z"}]],
    "rewind-15": [["path", {"d": "M267 384Q340 384 398.5 341.0Q457 298 479 230L429 213Q412 265 367.5 298.0Q323 331 267 331Q205 331 157 291L213 235H64V384L119 329Q150 355 187.5 369.5Q225 384 267 384ZM213 192V-21H171V149H128V192ZM256 192H384V149H299V107H341Q359 107 371.5 94.5Q384 82 384 64V21Q384 4 371.5 -8.5Q359 -21 341 -21H256V21H341V64H256Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-271.5 -181.5)", "fill": "currentColor"}]],
    "scenes": [["path", {"d": "M373 192Q360 192 350.5 201.5Q341 211 341.0 224.0Q341 237 350.5 246.5Q360 256 373.5 256.0Q387 256 396.0 246.5Q405 237 405.0 224.0Q405 211 396.0 201.5Q387 192 373 192ZM309 277Q296 277 286.5 286.5Q277 296 277.0 309.5Q277 323 286.5 332.0Q296 341 309.5 341.0Q323 341 332.0 332.0Q341 323 341.0 309.5Q341 296 332.0 286.5Q323 277 309 277ZM203 277Q189 277 180.0 286.5Q171 296 171.0 309.5Q171 323 180.0 332.0Q189 341 202.5 341.0Q216 341 225.5 332.0Q235 323 235.0 309.5Q235 296 225.5 286.5Q216 277 203 277ZM139 192Q125 192 116.0 201.5Q107 211 107.0 224.0Q107 237 116.0 246.5Q125 256 138.5 256.0Q152 256 161.5 246.5Q171 237 171.0 224.0Q171 211 161.5 201.5Q152 192 139 192ZM256 384Q204 384 160.0 358.0Q116 332 90.0 288.0Q64 244 64.0 192.0Q64 140 90.0 96.0Q116 52 160.0 26.0Q204 0 256 0Q269 0 278.5 9.5Q288 19 288.0 31.5Q288 44 280.0 53.5Q272 63 272.0 75.5Q272 88 281.0 97.5Q290 107 304 107H341Q370 107 394.5 121.0Q419 135 433.5 159.5Q448 184 448 213Q448 260 422.0 299.0Q396 338 352.0 361.0Q308 384 256 384Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-256 -192)", "fill": "currentColor"}]],
    "scores": [["path", {"fill": "currentColor", "d": "M18 2C17.1 2 16 3 16 4H8C8 3 6.9 2 6 2H2V11C2 12 3 13 4 13H6.2C6.6 15 7.9 16.7 11 17V19.08C8 19.54 8 22 8 22H16C16 22 16 19.54 13 19.08V17C16.1 16.7 17.4 15 17.8 13H20C21 13 22 12 22 11V2H18M6 11H4V4H6V11M16 11.5C16 13.43 15.42 15 12 15C8.59 15 8 13.43 8 11.5V6H16V11.5M20 11H18V4H20V11Z"}]],
    "settings": [["path", {"d": "M256 117Q225 117 203.0 139.0Q181 161 181.0 192.0Q181 223 203.0 245.0Q225 267 256.0 267.0Q287 267 309.0 245.0Q331 223 331.0 192.0Q331 161 309.0 139.0Q287 117 256 117ZM415 171Q416 183 416.0 192.0Q416 201 415 213L460 248Q463 251 463.5 254.5Q464 258 462 262L419 336Q418 339 414.0 340.5Q410 342 406 340L353 319Q335 333 317 340L309 396Q309 400 306.0 402.5Q303 405 299 405H213Q209 405 206.0 402.5Q203 400 203 396L195 340Q177 333 159 319L106 340Q102 342 98.0 340.5Q94 339 93 336L50 262Q48 258 48.5 254.5Q49 251 52 248L97 213Q96 201 96.0 192.0Q96 183 97 171L52 136Q49 133 48.5 129.5Q48 126 50 122L93 48Q94 45 98.0 43.5Q102 42 106 44L159 65Q177 51 195 44L203 -12Q203 -16 206.0 -18.5Q209 -21 213 -21H299Q303 -21 306.0 -18.5Q309 -16 309 -12L317 44Q336 52 353 65L406 44Q410 42 414.0 43.5Q418 45 419 48L462 122Q464 126 463.5 129.5Q463 133 460 136Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-256 -192)", "fill": "currentColor"}]],
    "signal": [["path", {"fill": "currentColor", "d": "M3,21H6V18H3M8,21H11V14H8M13,21H16V9H13M18,21H21V3H18V21Z"}]],
    "snowy": [["path", {"fill": "#f9f9f9", "d": "M6,14A1,1 0 0,1 7,15A1,1 0 0,1 6,16A5,5 0 0,1 1,11A5,5 0 0,1 6,6C7,3.65 9.3,2 12,2C15.43,2 18.24,4.66 18.5,8.03L19,8A4,4 0 0,1 23,12A4,4 0 0,1 19,16H18A1,1 0 0,1 17,15A1,1 0 0,1 18,14H19A2,2 0 0,0 21,12A2,2 0 0,0 19,10H17V9A5,5 0 0,0 12,4C9.5,4 7.45,5.82 7.06,8.19C6.73,8.07 6.37,8 6,8A3,3 0 0,0 3,11A3,3 0 0,0 6,14"}], ["path", {"fill": "#d4d4d4", "d": "M7.88,18.07L10.07,17.5L8.46,15.88C8.07,15.5 8.07,14.86 8.46,14.46C8.85,14.07 9.5,14.07 9.88,14.46L11.5,16.07L12.07,13.88C12.21,13.34 12.76,13.03 13.29,13.17C13.83,13.31 14.14,13.86 14,14.4L13.41,16.59L15.6,16C16.14,15.86 16.69,16.17 16.83,16.71C16.97,17.24 16.66,17.79 16.12,17.93L13.93,18.5L15.54,20.12C15.93,20.5 15.93,21.15 15.54,21.54C15.15,21.93 14.5,21.93 14.12,21.54L12.5,19.93L11.93,22.12C11.79,22.66 11.24,22.97 10.71,22.83C10.17,22.69 9.86,22.14 10,21.6L10.59,19.41L8.4,20C7.86,20.14 7.31,19.83 7.17,19.29C7.03,18.76 7.34,18.21 7.88,18.07Z"}]],
    "snowy-rainy": [["path", {"fill": "#30b3ff", "d": "M18.5,18.67C18.5,19.96 17.5,21 16.25,21C15,21 14,19.96 14,18.67C14,17.12 16.25,14.5 16.25,14.5C16.25,14.5 18.5,17.12 18.5,18.67"}], ["path", {"fill": "#d4d4d4", "d": "M4,17.36C3.86,16.82 4.18,16.25 4.73,16.11L7,15.5L5.33,13.86C4.93,13.46 4.93,12.81 5.33,12.4C5.73,12 6.4,12 6.79,12.4L8.45,14.05L9.04,11.8C9.18,11.24 9.75,10.92 10.29,11.07C10.85,11.21 11.17,11.78 11,12.33L10.42,14.58L12.67,14C13.22,13.83 13.79,14.15 13.93,14.71C14.08,15.25 13.76,15.82 13.2,15.96L10.95,16.55L12.6,18.21C13,18.6 13,19.27 12.6,19.67C12.2,20.07 11.54,20.07 11.15,19.67L9.5,18L8.89,20.27C8.75,20.83 8.18,21.14 7.64,21C7.08,20.86 6.77,20.29 6.91,19.74L7.5,17.5L5.26,18.09C4.71,18.23 4.14,17.92 4,17.36"}], ["path", {"fill": "#f9f9f9", "d": "M1,11A5,5 0 0,1 6,6C7,3.65 9.3,2 12,2C15.43,2 18.24,4.66 18.5,8.03L19,8A4,4 0 0,1 23,12A4,4 0 0,1 19,16A1,1 0 0,1 18,15A1,1 0 0,1 19,14A2,2 0 0,0 21,12A2,2 0 0,0 19,10H17V9A5,5 0 0,0 12,4C9.5,4 7.45,5.82 7.06,8.19C6.73,8.07 6.37,8 6,8A3,3 0 0,0 3,11C3,11.85 3.35,12.61 3.91,13.16C4.27,13.55 4.26,14.16 3.88,14.54C3.5,14.93 2.85,14.93 2.47,14.54C1.56,13.63 1,12.38 1,11Z"}]],
    "star": [["path", {"fill": "currentColor", "d": "M12,17.27L18.18,21L16.54,13.97L22,9.24L14.81,8.62L12,2L9.19,8.62L2,9.24L7.45,13.97L5.82,21L12,17.27Z"}]],
    "star-outline": [["path", {"fill": "currentColor", "d": "M12,15.39L8.24,17.66L9.23,13.38L5.91,10.5L10.29,10.13L12,6.09L13.71,10.13L18.09,10.5L14.77,13.38L15.76,17.66M22,9.24L14.81,8.63L12,2L9.19,8.63L2,9.24L7.45,13.97L5.82,21L12,17.27L18.18,21L16.54,13.97L22,9.24Z"}]],
    "sunny": [["path", {"fill": "#ff9815", "d": "M12,7A5,5 0 0,1 17,12A5,5 0 0,1 12,17A5,5 0 0,1 7,12A5,5 0 0,1 12,7M12,9A3,3 0 0,0 9,12A3,3 0 0,0 12,15A3,3 0 0,0 15,12A3,3 0 0,0 12,9M12,2L14.39,5.42C13.65,5.15 12.84,5 12,5C11.16,5 10.35,5.15 9.61,5.42L12,2M3.34,7L7.5,6.65C6.9,7.16 6.36,7.78 5.94,8.5C5.5,9.24 5.25,10 5.11,10.79L3.34,7M3.36,17L5.12,13.23C5.26,14 5.53,14.78 5.95,15.5C6.37,16.24 6.91,16.86 7.5,17.37L3.36,17M20.65,7L18.88,10.79C18.74,10 18.47,9.23 18.05,8.5C17.63,7.78 17.1,7.15 16.5,6.64L20.65,7M20.64,17L16.5,17.36C17.09,16.85 17.62,16.22 18.04,15.5C18.46,14.77 18.73,14 18.87,13.21L20.64,17M12,22L9.59,18.56C10.33,18.83 11.14,19 12,19C12.82,19 13.63,18.83 14.37,18.56L12,22Z"}]],
    "swing-off": [["path", {"fill": "currentColor", "d": "M8 18H11V15H2V13H10L13 16V18H16L12 22Z M12 2L8 6H11V8L14 11H22V9H13V6H16Z M2 9H6L8 11H2Z M16 13H22V15H18Z M2 3.4L3.4 2L22 20.6L20.6 22Z"}]],
    "thermometer": [["path", {"d": "M320 171V341Q320 368 301.5 386.5Q283 405 256.0 405.0Q229 405 210.5 386.5Q192 368 192 341V171Q164 150 154.0 117.0Q144 84 155.0 51.5Q166 19 194.0 -1.0Q222 -21 256.0 -21.0Q290 -21 318.0 -1.0Q346 19 357.0 51.5Q368 84 358.0 117.0Q348 150 320 171ZM256 363Q265 363 271.0 356.5Q277 350 277 341V277H235V341Q235 350 241.0 356.5Q247 363 256 363Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-256 -192)", "fill": "currentColor"}]],
    "unknown": [["path", {"d": "M466 181Q442 209 405 213Q405 276 361.5 319.5Q318 363 256 363Q205 363 165.0 332.0Q125 301 112 253Q71 244 46.0 211.5Q21 179 21 137Q21 89 55.0 55.0Q89 21 139 21H395Q434 21 462.5 49.5Q491 78 491 117Q491 154 466 181ZM277 85H235V128H277ZM316 196Q307 184 292 176Q283 171 280.0 164.5Q277 158 277 149H235Q235 166 241.5 175.0Q248 184 264 194Q272 199 277.0 206.5Q282 214 282.0 224.0Q282 234 276.5 240.0Q271 246 260 246Q252 246 246.0 241.0Q240 236 240 226H198Q196 251 214.0 264.0Q232 277 261.0 277.0Q290 277 307.5 262.5Q325 248 325 224Q325 209 316 196Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-256 -192)", "fill": "currentColor"}]],
    "upload": [["path", {"fill": "currentColor", "d": "M9,16V10H5L12,3L19,10H15V16H9M5,20V18H19V20H5Z"}]],
    "water": [["path", {"d": "M256 21Q221 21 191.5 38.5Q162 56 145.0 85.5Q128 115 128 149Q128 179 148 221Q164 255 192 296Q212 325 236 355L256 379L276 355Q300 325 320 296Q348 255 364 221Q384 179 384 149Q384 115 367.0 85.5Q350 56 320.5 38.5Q291 21 256 21Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-256 -192)", "fill": "currentColor"}]],
    "weather-sunset-up": [["path", {"fill": "currentColor", "d": "M3,12H7A5,5 0 0,1 12,7A5,5 0 0,1 17,12H21A1,1 0 0,1 22,13A1,1 0 0,1 21,14H3A1,1 0 0,1 2,13A1,1 0 0,1 3,12M15,12A3,3 0 0,0 12,9A3,3 0 0,0 9,12H15M12,2L14.39,5.42C13.65,5.15 12.84,5 12,5C11.16,5 10.35,5.15 9.61,5.42L12,2M3.34,7L7.5,6.65C6.9,7.16 6.36,7.78 5.94,8.5C5.5,9.24 5.25,10 5.11,10.79L3.34,7M20.65,7L18.88,10.79C18.74,10 18.47,9.23 18.05,8.5C17.63,7.78 17.1,7.15 16.5,6.64L20.65,7M12.71,16.3L15.82,19.41C16.21,19.8 16.21,20.43 15.82,20.82C15.43,21.21 14.8,21.21 14.41,20.82L12,18.41L9.59,20.82C9.2,21.21 8.57,21.21 8.18,20.82C7.79,20.43 7.79,19.8 8.18,19.41L11.29,16.3C11.5,16.1 11.74,16 12,16C12.26,16 12.5,16.1 12.71,16.3Z"}]],
    "windy": [["path", {"fill": "#d4d4d4", "d": "M4,10A1,1 0 0,1 3,9A1,1 0 0,1 4,8H12A2,2 0 0,0 14,6A2,2 0 0,0 12,4C11.45,4 10.95,4.22 10.59,4.59C10.2,5 9.56,5 9.17,4.59C8.78,4.2 8.78,3.56 9.17,3.17C9.9,2.45 10.9,2 12,2A4,4 0 0,1 16,6A4,4 0 0,1 12,10H4M18,18H4A1,1 0 0,1 3,17A1,1 0 0,1 4,16H18A3,3 0 0,1 21,19A3,3 0 0,1 18,22C17.17,22 16.42,21.66 15.88,21.12C15.5,20.73 15.5,20.1 15.88,19.71C16.27,19.32 16.9,19.32 17.29,19.71C17.47,19.89 17.72,20 18,20A1,1 0 0,0 19,19A1,1 0 0,0 18,18Z"}], ["path", {"fill": "#f9f9f9", "d": "M19,12A1,1 0 0,0 20,11A1,1 0 0,0 19,10C18.72,10 18.47,10.11 18.29,10.29C17.9,10.68 17.27,10.68 16.88,10.29C16.5,9.9 16.5,9.27 16.88,8.88C17.42,8.34 18.17,8 19,8A3,3 0 0,1 22,11A3,3 0 0,1 19,14H5A1,1 0 0,1 4,13A1,1 0 0,1 5,12H19"}]],
    "windy-variant": [["path", {"fill": "#f9f9f9", "d": "M6,6L6.69,6.06C7.32,3.72 9.46,2 12,2A5.5,5.5 0 0,1 17.5,7.5L17.42,8.45C17.88,8.16 18.42,8 19,8A3,3 0 0,1 22,11A3,3 0 0,1 19,14H6A4,4 0 0,1 2,10A4,4 0 0,1 6,6M6,8A2,2 0 0,0 4,10A2,2 0 0,0 6,12H19A1,1 0 0,0 20,11A1,1 0 0,0 19,10H15.5V7.5A3.5,3.5 0 0,0 12,4A3.5,3.5 0 0,0 8.5,7.5V8H6"}], ["path", {"fill": "#d4d4d4", "d": "M18,18H4A1,1 0 0,1 3,17A1,1 0 0,1 4,16H18A3,3 0 0,1 21,19A3,3 0 0,1 18,22C17.17,22 16.42,21.66 15.88,21.12C15.5,20.73 15.5,20.1 15.88,19.71C16.27,19.32 16.9,19.32 17.29,19.71C17.47,19.89 17.72,20 18,20A1,1 0 0,0 19,19A1,1 0 0,0 18,18Z"}]],
    "yard": [["path", {"d": "M320 -21H277Q260 -21 247.5 -8.5Q235 4 235 21V128H363V21Q363 4 350.5 -8.5Q338 -21 320 -21ZM149 149H448L320 241V320Q320 339 312 357Q302 379 285 391Q264 405 234.5 405.0Q205 405 185 391Q167 379 158 357Q149 339 149 320Q149 311 144.5 305.0Q140 299 128 299H107V384H64V192H107V256H128Q160 256 178 278Q192 296 192 320Q192 333 198 344Q209 363 234.5 363.0Q260 363 271 345Q277 334 277 320V241Z", "transform": "translate(12 12) scale(0.046875 -0.046875) translate(-256 -192)", "fill": "currentColor"}]],
    "weather-cloud-fill": [["path", {"fill": "#f9f9f9", "d": "M6.27,14C7.10,11.56 9.31,10 12,10C13.50,10 14.87,10.55 15.92,11.46C17.19,12.56 18,14.19 18,16V16.17C18.31,16.06 18.65,16 19,16A3,3 0 0,1 22,19A3,3 0 0,1 19,22H6A4,4 0 0,1 2,18A4,4 0 0,1 6,14H6.27Z"}]],
    "up": [["path", {"fill": "currentColor", "d": "M7.41,15.41L12,10.83L16.59,15.41L18,14L12,8L6,14L7.41,15.41Z"}]],
    "down": [["path", {"fill": "currentColor", "d": "M7.41,8.58L12,13.17L16.59,8.58L18,10L12,16L6,10L7.41,8.58Z"}]],
    "remove": [["path", {"fill": "currentColor", "d": "M6,19A2,2 0 0,0 8,21H16A2,2 0 0,0 18,19V7H6V19M8,9H16V19H8V9M15.5,4L14.5,3H9.5L8.5,4H5V6H19V4H15.5Z"}]],
    "add": [["path", {"fill": "currentColor", "d": "M19,13H13V19H11V13H5V11H11V5H13V11H19V13Z"}]],
    "reload": [["path", {"fill": "currentColor", "d": "M17.65,6.35C16.2,4.9 14.21,4 12,4A8,8 0 0,0 4,12A8,8 0 0,0 12,20C15.73,20 18.84,17.45 19.73,14H17.65C16.83,16.33 14.61,18 12,18A6,6 0 0,1 6,12A6,6 0 0,1 12,6C13.66,6 15.14,6.69 16.22,7.78L13,11H20V4L17.65,6.35Z"}]],
    "export": [["path", {"fill": "currentColor", "d": "M5,20H19V18H5M19,9H15V3H9V9H5L12,16L19,9Z"}]],
    "import": [["path", {"fill": "currentColor", "d": "M9,16V10H5L12,3L19,10H15V16H9M5,20V18H19V20H5Z"}]]
  };
  const aliases = {"lamp": "lights", "music": "media", "scene": "scenes", "weather": "partlycloudy", "display": "settings", "morning": "weather-sunset-up", "snapshot": "cameras", "bell": "gate", "call_guard": "door"};
  const weatherInk = {"sunny": "weather", "clear-night": "#81d4fa", "partlycloudy": "weather", "cloudy": "#b9c7d6", "fog": "#9ca9b5", "rainy": "#49afff", "pouring": "#408cff", "lightning": "#df8cff", "lightning-rainy": "#df8cff", "hail": "#c5efff", "snowy": "#c5efff", "snowy-rainy": "#c5efff", "windy": "#58dec5", "windy-variant": "#58dec5", "exceptional": "weather", "unknown": "#808080"};
  const bytes = p => new TextEncoder().encode(JSON.stringify(p)).length;
  const validTint = value => typeof value === "string" && /^#[0-9a-f]{6}$/i.test(value) && value !== "#000000";
  // Match firmware RGB565 channel truncation before comparing contrast.
  const luminance = value => {
    const [r,g,b] = value.slice(1).match(/../g).map(v=>parseInt(v,16));
    const linear=x=>x<=.04045?x/12.92:((x+.055)/1.055)**2.4;
    return .2126*linear((r>>3)/31)+.7152*linear((g>>2)/63)+.0722*linear((b>>3)/31);
  };
  const contrast = value => luminance(value)<.179129?"#fff":"#000";
  const clone = p => JSON.parse(JSON.stringify(p));
  const equal = (a, b) => JSON.stringify(a, sorted) === JSON.stringify(b, sorted);
  function sorted(_, v) {
    if (!v || typeof v !== "object" || Array.isArray(v)) return v;
    return Object.fromEntries(Object.keys(v).sort().map(k => [k, v[k]]));
  }
  function fields(obj, keys) {
    const expected = keys.split(" ");
    return obj && typeof obj === "object" && !Array.isArray(obj)
      && Object.keys(obj).length === expected.length && expected.every(k => Object.hasOwn(obj, k));
  }
  function domainFor(type,icon){
    if(type==="gate")return {door:"button|script",gate:"button|script",bell:"binary_sensor",snapshot:"camera",call_guard:"script"}[icon];
    if(type==="climate" && icon==="fire")return "switch";
    if(type==="desk")return "local";
    return screens[type].domain;
  }
  function artworkFields(obj,allowed){
    if(!Object.hasOwn(obj,"mdi") && !Object.hasOwn(obj,"mask"))return "";
    if(!allowed || typeof obj.mdi!=="string" || !/^mdi:[a-z0-9-]{1,92}$/.test(obj.mdi) ||
       typeof obj.mask!=="string" || !/^[0-9a-f]{256}$/.test(obj.mask) || !/[1-9a-f]/.test(obj.mask))
      throw Error("Invalid MDI artwork.");
    return " mdi mask";
  }
  const homeIcons=[["home","House"],["star","Star"],["scenes","Scenes"]];
  const readingIcons=[["thermometer","Thermometer"],["water","Droplet"],["sunny","Sun"],["power","Power"],["home","House"],["star","Star"]];
  function automaticReading(state){
    const a=state?.attributes||{};
    if(a.device_class==="temperature" || ["°C","°F"].includes(a.unit_of_measurement))return "thermometer";
    if(a.device_class==="humidity")return "water";
    if(a.device_class==="illuminance")return "sunny";
    if(a.device_class==="energy" || a.device_class==="power")return "power";
    return "";
  }
  const settingsNames=["Brightness","Idle time","Color Theme","Animations","Idle brightness","Flip display","Haptics"];
  function check(p, maxButtons, requireGuard=true, macSupported=false, cameraSupported=true) {
    const keys = "brightness idle_seconds modules theme version"+(Object.hasOwn(p,"options")?" options":"");
    const opts=p.options??{};
    if(Object.hasOwn(p,"options") && (!p.options || typeof opts!=="object" || Array.isArray(opts)))throw Error("Invalid options.");
    for(const [k,v] of Object.entries(opts)){
      if(["homeColor","settingsColor"].includes(k) && validTint(v))continue;
      if(k==="homeIcon" && (homeIcons.some(([id])=>v===id) || fields(v,"mdi mask") && artworkFields(v,true)))continue;
      if(k==="readingIcon" && (readingIcons.some(([id])=>v===id) || fields(v,"mdi mask") && artworkFields(v,true)))continue;
      if(k==="readingDecimals" && Number.isInteger(v) && v>=-1 && v<=3)continue;
      if(k==="climateScale" && (v==="device" || Array.isArray(v) && v.length===2 &&
         v.every(Number.isInteger) && v[0]>=-50 && v[1]<=100 && v[0]<v[1]))continue;
      if(k==="settingsOrder" && Array.isArray(v) && v.length===settingsNames.length &&
         new Set(v).size===v.length && v.every(id=>Number.isInteger(id) && id>=0 && id<v.length))continue;
      if(["live","nightDim","flip","clockRoutines","routinesOnRing","hapticClicks","hapticLimits","clockComputerRange"].includes(k) && typeof v==="boolean")continue;
      if(k==="clockComputer" && ["off","playing","connected"].includes(v))continue;
      if(k==="clockShortcut" && typeof v==="string" && (v==="thermostat" || v==="local.desk" ||
        /^(light|media_player|camera|scene|sensor)\.[a-z0-9_]+$/.test(v) && v.length<=96))continue;
      if(k==="clockThermostat" && typeof v==="string" && (v==="auto" || v==="off" || /^(climate|switch)\.[a-z0-9_]+$/.test(v) && v.length<=96))continue;
      if(k==="roomSensor" && typeof v==="string" && (!v || v==="thermostat" || /^(sensor|climate)\.[a-z0-9_]+$/.test(v) && v.length<=96))continue;
      if(Number.isInteger(v)){
        if(k==="haptics" && v>=0 && v<=3)continue;
        if(k==="controlSeconds" && [20,40,60,120].includes(v))continue;
        if(k==="settingsSlot" && v>=0 && v<=32)continue;
        if(k==="settingsMask" && v>=0 && v<=127)continue;
        if(["idleBrightness","nightBrightness","greyLevel","fieldBlack","fieldGrey"].includes(k) && v>=0 && v<=100)continue;
        if(["nightStart","nightEnd","morningStart","morningEnd","eveningStart"].includes(k) && v>=0 && v<1440)continue;
        if(["sitMinutes","standMinutes","snoozeMinutes"].includes(k) && v>0 && v<=240)continue;
      }
      throw Error("Invalid setting "+k);
    }
    if((opts.morningStart??420)>=(opts.morningEnd??600) || (opts.morningEnd??600)>(opts.eveningStart??1260))throw Error("Morning must end after it starts and before night.");
    if (!fields(p, Object.hasOwn(p,"animations") ? keys+" animations" : keys) || p.version !== 1 ||
        (Object.hasOwn(p,"animations") && typeof p.animations !== "boolean"))
      throw Error("Open a version 1 dial profile with exactly the supported fields.");
    if (!["black", "grey", "color"].includes(p.theme)) throw Error("Choose a supported theme.");
    if (!Number.isInteger(p.brightness) || p.brightness < 10 || p.brightness > 100)
      throw Error("Brightness must be a whole percentage from 10 to 100.");
    if (!Number.isInteger(p.idle_seconds) || p.idle_seconds < 10 || p.idle_seconds > 300)
      throw Error("Choose a whole number of seconds from 10 to 300.");
    if (!Array.isArray(p.modules) || p.modules.length > 16) throw Error("Too many screens.");
    const seen = new Set(), ids = new Set();
    for (const m of p.modules) {
      if(Object.hasOwn(m,"color") && !validTint(m.color))throw Error("Invalid shortcut color.");
      if(Object.hasOwn(m,"address") && (m.type!=="gate" || typeof m.address!=="string" ||
         !m.address.trim() || !/^[ -~]{1,32}$/.test(m.address)))throw Error("Use a gate address of up to 32 ASCII characters.");
      if (!fields(m, "enabled items type"+(Object.hasOwn(m,"address")?" address":"")+(Object.hasOwn(m,"color")?" color":"")+(Object.hasOwn(m,"label")?" label":"")+(Object.hasOwn(m,"icon")?" icon":"")+(Object.hasOwn(m,"group")?" group":"")+artworkFields(m,m.type==="climate")) || typeof m.type !== "string" || !Object.hasOwn(screens, m.type)
          || typeof m.enabled !== "boolean" || !Array.isArray(m.items)) throw Error("Invalid screen definition.");
      const { title, limit, icons, domain, noun } = screens[m.type];
      if(Object.hasOwn(m,"group") && (m.type!=="climate" || !["AC","Heating"].includes(m.group)))throw Error("Invalid climate group.");
      if(Object.hasOwn(m,"icon") && (m.type!=="climate" || !["ac","radiator","fire"].includes(m.icon)))throw Error("Invalid climate shortcut icon.");
      if (Object.hasOwn(m,"label") && (typeof m.label!=="string" || !/^[ -~]{0,12}$/.test(m.label))) throw Error("Invalid shortcut label.");
      if (seen.has(m.type) && !["climate","lights","scenes"].includes(m.type)) throw Error("Remove the duplicate " + title + " screen.");
      seen.add(m.type);
      if (m.items.length > limit) throw Error(title + " supports up to " + limit + " assignments.");
      if(m.enabled && m.type==="cameras" && !cameraSupported)throw Error("Hide Cameras on this dial. Its assignments will be kept.");
      if(m.enabled && m.type==="mac" && !macSupported)throw Error("This dial has no computer connection.");
      if (m.enabled && !m.items.length) throw Error(title + " needs a " + noun + ". Add one or hide the screen.");
      if(m.enabled && m.type==="gate" && !["gate","door","bell","snapshot"].every(role=>m.items.some(i=>i.icon===role)))
        throw Error("Complete the four entrance assignments.");
      if(requireGuard && m.enabled && m.type==="gate" && !m.items.some(i=>i.icon==="call_guard"))
        throw Error("Choose a guarded call release script for Gate.");
      if (m.enabled && m.type==="routines" && m.items.length!==limit) throw Error("Complete all "+title+" assignments.");
      if (["gate","routines"].includes(m.type) && new Set(m.items.map(i=>i.icon)).size!==m.items.length) throw Error("Choose each role once.");
      for (const [i, item] of m.items.entries()) {
        const what = title + " " + (i + 1);
        if(Object.hasOwn(item,"color") && (!["lights","climate"].includes(m.type) || !validTint(item.color)))
          throw Error("Invalid device color.");
        const fire=m.type==="climate" && item.icon==="fire";
        const extra=fire?["thermostat","status"].filter(k=>Object.hasOwn(item,k)).map(k=>" "+k).join(""):"";
        if(fire && extra && ["thermostat","status"].some(k=>Object.hasOwn(item,k) &&
          (typeof item[k]!=="string" || item[k].length>96 || !(k==="status"?/^sensor\.[a-z0-9_]+$/:/^climate\.[a-z0-9_]+$/).test(item[k]))))
          throw Error("Check the fireplace thermostat and status sensor.");
        const room=Object.hasOwn(item,"room");
        if(room && (m.type!=="lights" || typeof item.room!=="string" || !item.room.trim() || !/^[ -~]{1,12}$/.test(item.room)))
          throw Error("Use a light group of up to 12 ASCII characters.");
        const short=Object.hasOwn(item,"shortName");
        if(short && (m.type!=="lights" || typeof item.shortName!=="string" ||
          !item.shortName.trim() || !/^[ -~]{1,12}$/.test(item.shortName)))
          throw Error(what+" needs a short label of 1–12 printable ASCII characters.");
        const summary=Object.hasOwn(item,"summarySensor");
        if(summary && (m.type!=="routines" || typeof item.summarySensor!=="string" ||
           item.summarySensor.length>96 || !/^sensor\.[a-z0-9_]+$/.test(item.summarySensor)))
          throw Error("Choose a sensor for the routine summary.");
        const initial=Object.hasOwn(item,"initialMode");
        if(initial && (m.type!=="climate" || item.icon!=="ac" ||
           !["heat","cool","auto","heat_cool","dry","fan_only"].includes(item.initialMode)))
          throw Error("Invalid startup mode.");
        if (!fields(item, (Object.hasOwn(item,"color")?"color ":"")+(summary?"summarySensor ":"")+(room?"room ":"")+(short?"shortName ":"")+(initial?"initialMode ":"")+(fire?"entity icon name mode flame ambient"+extra:"entity icon name")+artworkFields(item,m.type==="lights"||m.type==="climate")) || !icons.includes(item.icon)) throw Error(what + " needs a supported icon.");
        const expected=domainFor(m.type,item.icon);
        if(fire && !["mode","flame","ambient"].every((k,i)=>new RegExp("^"+["select","number","sensor"][i]+"\\.[a-z0-9_]+$").test(item[k]) && item[k].length<=96)) throw Error("Assign the fireplace mode, flame and room sensor.");
        if (typeof item.entity !== "string" || item.entity.length > 96 ||
            !new RegExp("^(?:" + expected + ")\\.[a-z0-9_]+$").test(item.entity))
          throw Error("Choose a " + expected.replace("|"," or ") + " entity for " + what + ".");
        if(m.type==="mac" && item.entity!=="local.mac")throw Error("Invalid computer.");
        if(m.type==="desk" && item.entity!=="local.desk")throw Error("Invalid desk timer.");
        if (ids.has(item.entity)) throw Error(item.entity + " appears twice. Choose it only once.");
        ids.add(item.entity);
        if (typeof item.name !== "string" || !item.name.trim() || !/^[ -~]{1,12}$/.test(item.name))
          throw Error(what + " needs a label of 1–12 printable ASCII characters.");
      }
    }
    if (p.modules.filter(m => m.enabled && (m.type!=="routines" || p.options?.routinesOnRing!==false)).length + 2 > maxButtons)
      throw Error("This ring fits " + maxButtons + " buttons including Home and Settings. Hide a screen to make room.");
    if (bytes(p) > 6000) throw Error("The profile exceeds 6000 bytes. Shorten labels or remove entries.");
  }

  // Dynamic content always enters as text. Entity labels and imported files are untrusted.
  function el(tag, cls, ...children) {
    const n = document.createElement(tag);
    if (cls) n.className = cls;
    n.append(...children);
    return n;
  }
  function icon(name, weatherColors = false) {
    if(name?.startsWith("mdi:")){
      const glyph=el("ha-icon");
      glyph.icon=name;
      glyph.style.setProperty("--mdc-icon-size","100%");
      return glyph;
    }
    const svg = tag => document.createElementNS("http://www.w3.org/2000/svg", tag);
    const s = svg("svg");
    s.setAttribute("viewBox", "0 0 24 24");
    s.setAttribute("aria-hidden", "true");
    const key = aliases[name] || name;
    if (Object.hasOwn(artwork,key)) {
      s.dataset.icon = key;
      for (const [tag, attrs] of artwork[key]) {
        const element = svg(tag);
        for (const [attr,value] of Object.entries(attrs)) {
          const tint = !weatherColors && attr === "fill" && value.startsWith("#") && Object.hasOwn(weatherInk,key);
          element.setAttribute(attr,tint ? "currentColor" : value);
        }
        s.append(element);
      }

    }
    return s;
  }
  function weatherIcon(raw) {
    const name = raw === "partly-cloudy" ? "partlycloudy" : raw;
    const key = Object.hasOwn(weatherInk,name) ? name : "unknown";
    const glyph = icon(key,true);
    glyph.style.color = weatherInk[key] === "weather" ? screens.weather.color : weatherInk[key];
    return glyph;
  }
  function button(label, action, symbol, cls = "", compact = false) {
    const b = el("button", cls);
    b.type = "button";
    b.onclick = action;
    if (symbol) b.append(icon(symbol));
    if (!compact) b.append(label);
    b.setAttribute("aria-label", label);
    b.title = label;
    return b;
  }
  function field(label, control) {
    const n = el("label", "field", el("span", "", label), control);
    control.setAttribute("aria-label", label);
    return n;
  }
  function select(options, current, onchange) {
    const control = el("select");
    for (const [value, caption] of options) control.append(new Option(caption, value));
    control.value = current;
    control.onchange = () => onchange(control.value);
    return control;
  }
  const css = `
    :host {display:block; container-type:inline-size; font:400 15px/1.45 var(--primary-font-family,system-ui,sans-serif);
      --bg:var(--ha-card-background,var(--card-background-color,#fff)); --ink:var(--primary-text-color,#172832);
      --sub:var(--secondary-text-color,#536570); --edge:var(--divider-color,#d8e0e4);
      --accent:var(--primary-color,#007869); --danger:var(--error-color,#b82a33);
      --soft:color-mix(in srgb,var(--accent) 9%,var(--bg)); color:var(--ink)}
    *{box-sizing:border-box; min-width:0}
    main{background:var(--bg);border:1px solid var(--edge);border-radius:var(--ha-card-border-radius,20px)}
    header,footer,.row,button,.actions,nav,.actions label{display:flex;align-items:center;gap:8px}
    header,footer,.row{justify-content:space-between;flex-wrap:wrap}
    header,footer,article,aside{padding:20px}
    header{border-bottom:1px solid var(--edge)}
    h1,h2,p{margin:0;overflow-wrap:anywhere}
    h1{font-size:20px;font-weight:650;letter-spacing:-.45px}h2{font-size:18px;font-weight:600}
    svg{display:block;width:19px;flex:none;stroke:currentColor;stroke-width:1.85;fill:none;stroke-linejoin:round;stroke-linecap:round}
    svg[data-icon]{stroke:none;fill:currentColor}
    .core .condition svg{width:14cqw;margin:0 auto 1cqw}
    button,select,input{border:1px solid var(--edge);color:inherit;background:var(--bg);border-radius:10px;
      font:inherit;font-size:14px;min-height:41px;padding:7px 11px}
    button{cursor:pointer;justify-content:center;font-weight:550}
    button:hover:not(:disabled),button[aria-pressed=true]{background:var(--soft);color:var(--accent)}
    button:disabled{opacity:.42;cursor:default}
    .actions{gap:8px;flex-wrap:wrap}
    .actions button{min-width:44px;min-height:44px;padding:7px;border-color:transparent}
    .actions button.remove{margin-inline-start:6px}
    button.remove:hover:not(:disabled){color:var(--danger);background:color-mix(in srgb,var(--danger) 8%,var(--bg))}
    .primary,.primary:hover:not(:disabled){background:var(--accent);color:var(--text-primary-color,white);border-color:transparent}
    .primary:hover:not(:disabled){filter:brightness(.91)}
    :focus-visible{outline:2px solid var(--accent);outline-offset:2px}
    .muted,.field span,footer p{font-size:13px;color:var(--sub)}
    .workspace{display:grid;grid-template-columns:minmax(215px,32%) minmax(0,1fr)}
    aside{border-right:1px solid var(--edge)}
    .face{position:relative;width:min(100%,340px);aspect-ratio:1;margin:0 auto 16px;border-radius:50%;
      overflow:hidden;container-type:inline-size}
    .face button.tile{border:0;padding:0;min-width:0;min-height:0;place-items:center}
    .face button.tile:is(:hover,:focus-visible){outline:2px solid var(--primary-color,#03a9f4)}
    .face .readout{position:absolute;left:50%;top:50%;transform:translate(-50%,-50%);width:72%;text-align:center;color:white;font-weight:500;font-size:6cqw;line-height:1.2;overflow-wrap:anywhere}
    .readout small{display:block;font-size:4.8cqw;color:#d4d4d4;margin-top:2cqw}
    .readout strong{display:block;font-size:12cqw;line-height:1.2}
    .face .caption{position:absolute;left:20%;width:60%;top:10%;text-align:center;color:white;font-size:5cqw;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
    .preview-label{margin:0 auto 14px;text-align:center;font-size:14px;overflow-wrap:anywhere;max-width:340px}
    .preview-label span{display:block;color:var(--sub);font-size:13px}
    :host(unified-dial-preview) .face{width:min(100%,340px)}
    :host(unified-dial-preview) .preview-label span{min-height:1.45em;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
    .core,.tile{position:absolute;transform:translate(-50%,-50%);border-radius:50%;background:black;display:grid;place-content:center}
    .core{left:50%;top:50%;color:white;text-align:center;font-size:7cqw;font-weight:600}
    .preview{margin:0 auto 14px;font-size:13px;min-height:34px}
    .tile{width:20%;height:20%}.tile svg,.tile ha-icon{width:11cqw;height:11cqw}
    nav button>ha-icon,.icon-picker ha-icon{width:19px;height:19px;flex:0 0 19px;max-width:19px;max-height:19px;overflow:hidden;--mdc-icon-size:19px!important}
    .mini ha-icon{width:7cqw;height:7cqw}
    .mdi-picker{display:grid;gap:6px;min-width:0}
    .mdi-picker ha-icon-picker{display:block;min-width:0;width:100%}
    .mini{justify-items:center}
    .mini svg,.mini ha-icon{width:7.08cqw;height:7.08cqw;position:absolute;left:50%;top:calc(50% - 2.08cqw);transform:translate(-50%,-50%)}
    .mini span{position:absolute;left:50%;top:calc(50% + 3.125cqw);transform:translate(-50%,-50%)}
    .mini span{font-size:3.3cqw;max-width:14cqw;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
    .core{overflow-wrap:anywhere;padding:3cqw}
    .core .choice-label{white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
    .face.separate{width:min(100%,240px)}
    .separate .tile svg{width:16.7cqw}
    .shortcut-name{position:absolute;left:50%;top:50%;transform:translate(-50%,-50%);width:40cqw;text-align:center;font-size:10cqw;color:white;font-weight:400;white-space:nowrap;overflow:hidden;text-overflow:ellipsis}
    .separate .core{font-size:14cqw;padding:0;line-height:1.2;white-space:nowrap}
    .separate .core small{position:absolute;left:0;width:100%;font-size:10cqw;top:23%}
    .separate .core small:last-child{top:66.5%;font-size:7.5cqw;color:#c5c5c5}
    .separate .dot{position:absolute;border-radius:50%;transform:translate(-50%,-50%);background:#808080}
    .paging{display:flex;justify-content:center;gap:6px;margin-bottom:12px}
    .paging button{padding:7px;font-size:13px}
    nav{flex-direction:column;align-items:stretch;gap:3px}
    nav button{justify-content:flex-start;border-color:transparent;gap:9px}
    .shortcut-row{display:flex;align-items:center;gap:4px}
    .shortcut-row button{flex:1}
    input[type=checkbox]:not(.switch input){appearance:none;-webkit-appearance:none;display:grid;place-items:center;
      flex:0 0 18px;width:18px;height:18px;min-width:18px;min-height:18px;max-width:18px;max-height:18px;
      padding:0;margin:0;border:2px solid var(--sub);border-radius:4px;background:transparent;cursor:pointer}
    input[type=checkbox]:not(.switch input):checked{border-color:var(--accent);background:var(--accent)}
    input[type=checkbox]:not(.switch input):checked:before{content:"";width:4px;height:9px;border:solid white;
      border-width:0 2px 2px 0;transform:translateY(-1px) rotate(45deg)}
    @media(forced-colors:active){input[type=checkbox]:not(.switch input){appearance:auto}}
    .shortcut-row input:disabled{opacity:.5}
    .clock-options{display:grid;gap:12px;padding:12px 0 18px;border-bottom:1px solid var(--edge);margin-bottom:16px}
    .clock-options h2{font-size:16px}
    .clock-options .note{padding-top:0}
    .sensor-sample{justify-content:center;gap:7px;margin-top:12px;font-size:20px;font-variant-numeric:tabular-nums}
    .sensor-sample svg,.sensor-sample ha-icon{flex:none;width:23px;height:23px;--mdc-icon-size:23px}
    .clock-options .grid{margin-top:0}
    @container(max-width:645px){nav .shortcut-row{width:100%}}
    nav button .muted{margin-left:auto;font-weight:400}
    .new{margin-top:12px;display:grid;grid-template-columns:1fr auto;gap:6px}
    .new .muted{grid-column:1/-1}
    .new button{padding:8px}
    .hint{padding:16px 0}
    .icon-picker{position:relative;min-width:0}
    .icon-picker summary{display:flex;align-items:center;gap:8px;cursor:pointer;border:1px solid var(--edge);border-radius:10px;padding:8px 11px;min-height:41px;font-size:14px;list-style:none}
    .icon-picker summary::-webkit-details-marker{display:none}
    .icon-picker summary span{overflow:hidden;text-overflow:ellipsis;white-space:nowrap}
    .icon-picker summary svg:last-child{margin-left:auto;width:16px}
    .icon-picker ha-icon{width:20px;height:20px;flex:none}
    .icon-menu{position:absolute;right:0;top:calc(100% + 4px);z-index:3;background:var(--bg);border:1px solid var(--edge);border-radius:12px;box-shadow:0 8px 24px #0002;padding:8px;width:min(250px,75cqw)}
    .icon-menu button{justify-content:flex-start;width:100%;border:0}
    .icon-menu .custom{margin-top:6px;border-top:1px solid var(--edge);border-radius:0}
    .icon-list{max-height:226px;overflow:auto;overscroll-behavior:contain}
    .icon-field{display:grid;gap:4px;align-content:start}
    .icon-field>span{font-size:13px;color:var(--sub)}
    .icon-field .mdi-picker{margin-top:4px}
    .icon-field .mdi-picker[hidden]{display:none}
    .inputs .icon-field:last-child{grid-column:1/-1}
    @container(min-width:760px){.inputs .icon-field:last-child{grid-column:auto}}
    .picker{margin:0 0 16px}
    .picker summary{cursor:pointer;font-weight:600;padding:10px 0}
    .group-list{display:grid;grid-template-columns:repeat(auto-fit,minmax(190px,1fr));gap:6px;max-height:250px;overflow:auto}
    .group-list label{display:flex;align-items:center;gap:8px;padding:7px;border:1px solid var(--edge);border-radius:8px;overflow-wrap:anywhere}
    .group-list label:has(:checked){background:var(--soft)}
    .assignment{border-top:1px solid var(--edge);padding:12px 0 18px}
    .assignment .actions{margin-left:auto}
    .theme-tune{grid-column:1/-1;padding:4px 0 10px;display:grid;gap:10px;min-width:0}
    .theme-tune label{display:grid;grid-template-columns:minmax(6rem,auto) minmax(56px,1fr) 68px 14px;gap:6px;align-items:center}
    .theme-tune input{width:100%;padding:0;min-width:0;accent-color:var(--primary-color,#03a9f4)}
    .theme-tune input[type=number]{text-align:right;padding:4px 6px;font-variant-numeric:tabular-nums}
    @container(max-width:390px){.theme-tune label{grid-template-columns:1fr 60px 14px}.theme-tune label span:first-child{grid-column:1/-1}}
    .theme-tune button{justify-self:start}
    .setting-list{display:grid;gap:4px}
    .setting-list .row{display:grid;grid-template-columns:minmax(142px,1fr) minmax(115px,1fr) 76px;
      padding:6px 0;border-bottom:1px solid var(--edge);column-gap:14px}
    .setting-list .show-control{display:flex;align-items:center;gap:10px;cursor:pointer;min-height:40px}
    .setting-list .actions{flex-wrap:nowrap;justify-content:end;grid-column:3;grid-row:1}
    .setting-list .field{display:flex;align-items:center;gap:6px}
    .setting-list .field span{display:none}
    .setting-list .field output{white-space:nowrap;text-align:right;font-variant-numeric:tabular-nums}
    @container(max-width:695px){
      .setting-list .row{grid-template-columns:minmax(0,1fr) 76px;gap:2px 6px}
      .setting-list .field{grid-column:1/-1;grid-row:2}
      .setting-list .actions{grid-column:2}
    }
    .setting-list button{min-width:36px;min-height:36px}
    .haptic-events{grid-column:1/-1;display:grid;gap:6px;padding:4px 0 8px}
    .haptic-events .field{display:grid;grid-template-columns:1fr 1fr;gap:14px}
    .haptic-events .field span{display:block}
    .haptic-events p{margin:0;font-size:13px}
    @container(max-width:695px){.haptic-events .field{grid-template-columns:1fr;gap:4px}}
    .assignment:last-of-type{border-bottom:1px solid var(--edge);margin-bottom:14px}
    label.field{display:grid;gap:4px}
    select,input{width:100%;text-overflow:ellipsis}
    .inputs,.grid{display:grid;gap:12px;grid-template-columns:1fr 1fr}
    .inputs .field:first-child{grid-column:1/-1}
    .grid{margin-top:18px}
    .switch{cursor:pointer;gap:8px;font-size:14px;display:flex;align-items:center}
    .switch input{appearance:none;border:0;min-height:0;background:var(--sub);width:39px;height:23px;padding:3px;border-radius:20px;margin:0}
    .switch input:checked{background:var(--accent)}
    .switch input:before{display:block;content:"";width:17px;height:17px;border-radius:50%;background:white}
    .switch input:checked:before{transform:translateX(16px)}
    footer{border-top:1px solid var(--edge);position:sticky;bottom:0;background:var(--bg);
      border-radius:0 0 19px 19px;box-shadow:0 -5px 12px #00000004}
    footer p{flex:1 1 155px}
    .error{color:var(--danger)}
    .note{font-size:13px;color:var(--sub);padding-top:6px;overflow-wrap:anywhere}
    @container(min-width:760px){
      .inputs{grid-template-columns:minmax(160px,2fr) minmax(115px,1fr) minmax(110px,1fr)}
      .inputs .field:first-child{grid-column:auto}
      .inputs .field:nth-child(2):last-child{grid-column:2/-1}
      .assignment{padding:8px 0 12px}
    }
    @container(max-width:645px){
      header,footer,article,aside{padding:14px}
      .workspace{display:block}aside{border:0;border-bottom:1px solid var(--edge)}
      nav{flex-direction:row;flex-wrap:wrap;gap:4px}nav button{font-size:13px;padding:7px 8px;border-color:var(--edge)}
      nav button .muted{display:none}
      .face{width:150px}
      footer p{flex-basis:100%}
    }
    @container(max-width:360px){.grid,.inputs{gap:8px}.actions button{padding:6px}}
  `;

  class UnifiedDial extends HTMLElement {
    constructor() {
      super();
      this.attachShadow({ mode: "open" });
      this.shadowRoot.addEventListener("pointerdown",event=>{
        for(const menu of this.shadowRoot.querySelectorAll(".icon-picker[open]"))
          if(!menu.contains(event.target))menu.open=false;
      });
      this.session = 0;
      this.busy = false;
      this.ready = false;
      this.page = "display";
    }
    static getStubConfig() {
      return {type:"custom:unified-dial",discover:true,visual:true};
    }
    findDials() {
      const services=this.h?.services?.esphome || {};
      const prefixes=Object.keys(services).filter(k=>k.endsWith("_read_settings"))
        .map(k=>k.slice(0,-"_read_settings".length))
        .filter(k=>/^[a-z0-9_]+$/.test(k) && services[k+"_read_profile_part"]).sort();
      if(!prefixes.length){
        if(!this.actionPrefix){
          const prompt=document.createElement("ha-card");
          prompt.style.padding="24px";
          prompt.textContent="No Universal Dial found yet. Add the dial in Settings → Devices & services → ESPHome, then return here as an administrator.";
          this.shadowRoot.replaceChildren(prompt);
        }
        return;
      }
      if(this.devices?.map(d=>d.prefix).join(",")===prefixes.join(","))return;
      if(this.busy || this.dirty)return;
      this.devices=prefixes.map(prefix=>({prefix,title:prefix.split("_").map(s=>s.charAt(0).toUpperCase()+s.slice(1)).join(" ")}));
      this.selectDial(this.devices.find(d=>d.prefix===this.actionPrefix)||this.devices[0]);
    }
    setConfig(config) {
      this.discover=config.discover===true && !config.prefix && !config.devices && !config.profile_store;
      if(this.discover){
        this.visual=true;
        this.store=null;
        this.findDials();
        return;
      }
      this.store=config.profile_store;
      this.visual=!!this.store || config.visual===true;
      if(this.store && (!/^[a-z0-9-]+$/.test(this.store.dashboard) || !/^[a-z0-9-]+$/.test(this.store.view)))
        throw Error("Choose a dashboard and view for this profile.");
      const devices=config.devices ?? [{prefix:config.prefix ?? "unified_dial",title:config.title}];
      if(!Array.isArray(devices) || !devices.length || devices.some(d=>typeof d?.prefix!=="string" ||
         !/^[a-z0-9_]+$/.test(d.prefix)) || new Set(devices.map(d=>d.prefix)).size!==devices.length)
        throw Error("Give each dial a unique ESPHome action prefix.");
      this.devices=devices;
      const current=devices.find(d=>d.prefix===this.actionPrefix) || devices[0];
      this.selectDial(current);
    }
    selectDial(device) {
      const prefix = device.prefix;
      this.titleText = String(device.title ?? "Universal Dial");
      if (this.actionPrefix === prefix) return this.render();
      this.actionPrefix = prefix;
      this.session++;
      this.permission=null;
      this.ready = this.busy = this.boardLoaded = this.showLights = false;
      this.draft = this.base = this.board = this.message = null;
      this.start();
    }
    connectedCallback(){
      this.orderTimer=setInterval(()=>this.refreshOrder(),10000);
    }
    disconnectedCallback(){
      clearInterval(this.orderTimer);
    }
    async refreshOrder(){
      if(!this.isConnected || !this.base || this.store || this.dirty || this.busy || this.checkingOrder ||
         this.shadowRoot.activeElement?.matches("input,select,textarea"))return;
      this.checkingOrder=true;
      const session=this.session,revision=this.revision;
      try{
        const snapshot=await this.read();
        if(session!==this.session || this.busy || this.dirty || revision!==this.revision)return;
        if(snapshot.revision===revision){
          // A motor can be unavailable after a restart without changing the profile.
          if(["haptics","haptic_events","haptic_alerts_only"].some(key=>this.hw[key]!==snapshot.hw[key])){
            this.hw=snapshot.hw;
            this.render();
            return;
          }
          // The most recently used thermostat can change without a profile edit.
          this.hw.clock_thermostat_entity=snapshot.hw.clock_thermostat_entity;
          this.refreshClockStatus();
          return;
        }
        this.accept(snapshot);
        this.setStatus("Updated from the dial.");
        this.render();
      }catch {
        // The editor remains usable during a temporary disconnect.
      }finally{this.checkingOrder=false;}
    }
    getCardSize() { return 11; }
    set hass(hass) {
      this.h = hass;
      if(this.discover){this.findDials();if(!this.actionPrefix)return;}
      if (!this.ready) this.start();
      else this.refreshStatuses();
    }
    start() {
      if (!this.h || !this.actionPrefix) return;
      this.ready = true;
      this.load();
    }
    get dirty() { return !!this.draft && !equal(this.draft, this.base); }
    get selected() { return this.draft.modules.find(m => this.key(m) === this.page); }
    key(m) {
      return this.draft.modules.find(x=>x.type===m.type)===m ? m.type : m.type+"-"+this.draft.modules.indexOf(m);
    }
    title(m) {
      if(m.label || m.group)return m.label || m.group;
      const list=this.draft.modules.filter(x=>x.type===m.type);
      return screens[m.type].title+(list.length>1?" "+(list.indexOf(m)+1):"");
    }
    setStatus(text, error = false) {
      this.message = text;
      this.failed = error;
      this.footer();
    }
    async action(name, data = {}) {
      if (!this.h.user?.is_admin) throw Error("An administrator account is required to edit the dial.");
      const service = this.actionPrefix + "_" + name;
      let timer;
      try {
        const result = await Promise.race([
          this.h.callWS({ type: "call_service", domain: "esphome", service, service_data: data, return_response: true }),
          new Promise((_, reject) => {
            timer = setTimeout(() => reject(Error("No response from esphome." + service + ".")), 10000);
          })
        ]);
        if (!result?.response) throw Error("Missing response from esphome." + service + ".");
        return result.response;
      } finally {
        clearTimeout(timer);
      }
    }
    // An unflashed dial can use a persistent HA layout. Only its own card
    // is edited, and a fresh read preserves all other dashboard views.
    async readLayout(){
      if(!this.h.user?.is_admin)throw Error("Administrator access required.");
      const {dashboard,view}=this.store;
      const config=await this.h.callWS({type:"lovelace/config",url_path:dashboard,force:true});
      const matches=config.views.filter(v=>v.path===view).flatMap(v=>v.cards||[])
        .filter(c=>c.type==="custom:unified-dial" && equal(c.profile_store,this.store));
      if(matches.length!==1)throw Error("Expected one layout card in this view.");
      const card=matches[0], p=card.profile, hw=card.hardware;
      if(!hw || !hw.side || !hw.max_buttons)throw Error("Missing board geometry.");
      check(p,hw.max_buttons,false,hw.mac_supported);
      return {p,hw,board:hw.board,revision:JSON.stringify(p),config,card};
    }
    async saveLayout(){
      const current=await this.readLayout();
      if(current.revision!==this.revision)throw Error("This layout changed elsewhere. Export your edits and reload.");
      current.card.profile=clone(this.draft);
      await this.h.callWS({type:"lovelace/config/save",url_path:this.store.dashboard,config:current.config});
      const saved=await this.readLayout();
      if(!equal(saved.p,this.draft))throw Error("Unable to verify the saved layout.");
      this.accept(saved);
      this.setStatus("Layout saved and verified in Home Assistant.");
    }
    async read() {
      if(this.store)return this.readLayout();
      const session=this.session;
      const hw = await this.action("read_settings");
      if(Object.hasOwn(hw,"profile_bytes")){
        // Large profiles are split by UTF-8 byte offset, never by JS string length.
        const length=hw.profile_bytes;
        if(!Number.isInteger(length) || length<1 || length>6000)throw Error("Invalid profile size.");
        let raw="",offset=0;
        const encoder=new TextEncoder();
        while(offset<length){
          if(this.session!==session)throw Error("Dial changed while reading settings.");
          const reply=await this.action("read_profile_part",{offset});
          if(reply.revision!==hw.revision)throw Error("Settings changed during loading. Reload to try again.");
          if(typeof reply.part!=="string" || !reply.part)throw Error("Incomplete settings response.");
          offset+=encoder.encode(reply.part).length;
          if(offset>length)throw Error("Unexpected settings response size.");
          raw+=reply.part;
        }
        hw.profile=raw;
      }
      const { profile, board, revision, side, press_button } = hw;
      if (typeof board !== "string" || !/^[a-z0-9_-]+$/.test(board) ||
          !Number.isInteger(side) || side < 240 || side > 800 || typeof press_button !== "boolean" || typeof revision !== "string" || !revision)
        throw Error("Unexpected response. Check your ESPHome device and version.");
      const p = typeof profile === "string" ? JSON.parse(profile) : profile;
      check(p, hw.max_buttons, false,hw.mac_supported);
      return { p, board, revision, hw };
    }
    accept(snapshot) {
      const { p, board, revision } = snapshot;
      this.base = clone(p);
      if(!p.modules.length){
        this.base.modules=["AC","Heating"].map(label=>({type:"climate",group:label,label,enabled:false,items:[]}));
      }
      this.draft = clone(this.base);
      this.board = board;
      this.hw = snapshot.hw;
      this.revision = revision;
      if (!this.boardLoaded || (!this.selected && this.page !== "display" && this.page !== "home")) this.page = p.modules[0]?.type || "display";
      this.boardLoaded = true;
      this.restoreWeather(snapshot).catch(()=>{ /* Recorder is optional. */ });
    }
    // Only the stored profile is eligible. An unsaved draft must never
    // seed a different weather source. A dial also validates the date.
    async restoreWeather({p,hw}){
      const day=hw.weather_day,unit=hw.weather_unit;
      const entity=p.modules.find(m=>m.enabled && m.type==="weather")?.items[0]?.entity;
      if(!day || !entity || !unit || !this.h.callApi || !this.h.user?.is_admin || this.store)return;
      const prefix=this.actionPrefix;
      const date=new Date(Date.UTC(Math.floor(day/1000),0,day%1000));
      const start=new Date(date.getTime()-86400000);
      const tz=this.h.config?.time_zone;
      if(!tz)return;
      const format=new Intl.DateTimeFormat("en-CA",{timeZone:tz,year:"numeric",month:"2-digit",day:"2-digit"});
      const local=stamp=>format.formatToParts(stamp).filter(part=>part.type!=="literal").map(part=>part.value).join("-");
      const expected=local(new Date(date.getTime()+43200000));
      if(local(new Date())!==expected)return;
      const rows=await this.h.callApi("GET","history/period/"+start.toISOString()+"?filter_entity_id="+encodeURIComponent(entity)+"&significant_changes_only=0");
      const values=(rows[0]||[]).filter(r=>r.entity_id===entity && r.attributes?.temperature_unit===unit &&
        local(new Date(r.last_updated||r.last_changed))===expected).map(r=>r.attributes.temperature).filter(Number.isFinite);
      if(!values.length || this.actionPrefix!==prefix || this.hw!==hw)return;
      const low=Math.min(...values),high=Math.max(...values);
      if(hw.weather_low<=low && hw.weather_high>=high)return;
      await this.action("seed_weather_history",{day,entity,unit,low,high});
    }
    // Only read the selected ESPHome entry's options. Opening the form is
    // read-only. A separate click is required to submit the permission.
    async checkPermission(grant=false){
      if(this.store || !this.h.callApi || !this.h.user?.is_admin)return;
      const session=this.session;
      const endpoint="config/config_entries/options/flow";
      const api=(method,path,body)=>this.h.callApi(method,path,body);
      const name=this.actionPrefix.toLowerCase();
      const normalize=t=>String(t||"").toLowerCase().replace(/[- ]/g,"_");
      let flow;
      try{
        const entries=await this.h.callWS({type:"config_entries/get",domain:"esphome"});
        const devices=await this.h.callWS({type:"config/device_registry/list"});
        const matches=entries.filter(e=>e.domain==="esphome" && devices.some(d=>
          d.config_entries.includes(e.entry_id) && normalize(d.name)===name));
        if(matches.length!==1)throw Error("Ambiguous ESPHome device");
        const entry=matches[0];
        if(this.session!==session || (grant && this.permission?.id!==entry.entry_id))return;
        flow=await api("POST",endpoint,{handler:entry.entry_id});
        if(flow.type!=="form" || flow.step_id!=="init")throw Error("Unexpected ESPHome options");
        const fields=flow.data_schema;
        const permission=fields.find(f=>f.name==="allow_service_calls");
        if(!permission || typeof permission.default!=="boolean")throw Error("Unknown permission");
        if(this.session!==session)return;
        if(grant && !permission.default){
          const values=Object.fromEntries(fields.map(f=>[f.name,f.default]));
          if(fields.some(f=>f.required && f.default===undefined && f!==permission))throw Error("Missing option");
          values.allow_service_calls=true;
          const result=await api("POST",endpoint+"/"+flow.flow_id,values);
          if(result.type!=="create_entry")throw Error("Permission not saved");
          flow=null;
          if(this.session===session)await this.checkPermission();
          return;
        }
        this.permission={id:entry.entry_id,enabled:permission.default,title:entry.title};
      }catch{
        if(this.session===session)this.permission={error:true};
      }finally{
        if(flow?.flow_id)await api("DELETE",endpoint+"/"+flow.flow_id).catch(()=>{});
        if(this.session===session)this.renderPermission();
      }
    }
    renderPermission(){
      const box=this.shadowRoot.querySelector(".dial-permission");
      if(!box)return;
      box.replaceChildren();
      const p=this.permission;
      box.hidden=!p || p.enabled;
      if(box.hidden)return;
      if(p.error){
        const link=el("a","","Open ESPHome");
        link.href="/config/integrations/integration/esphome";
        box.append(el("p","","Check this dial’s ESPHome options and enable permission to perform Home Assistant actions."),link);
      }else{
        box.append(el("p","",p.title+" needs permission to perform Home Assistant actions. Granting it lets this device call Home Assistant actions, including controlling lights and climate and running scripts."),
          button("Allow Home Assistant actions",async event=>{
            event.currentTarget.disabled=true;
            await this.checkPermission(true);
          }));
      }
    }
    async load() {
      if (this.busy) return;
      if (this.dirty && !confirm("Discard your unsaved edits and reload?")) return;
      const session = this.session;
      this.busy = true;
      this.setStatus("Reading settings…");
      this.render();
      try {
        const snapshot = await this.read();
        if (session !== this.session) return;
        this.accept(snapshot);
        this.checkPermission();
        this.setStatus(this.store?"Loaded from Home Assistant.":"Loaded from the dial.");
      } catch (e) {
        if (session === this.session)
          this.setStatus((e.message || "Cannot read settings.") + (this.store?" Check this dashboard and reload.":" Check the action prefix and dial connection, then reload."), true);
      } finally {
        if (session === this.session) {
          this.busy = false;
          this.render();
        }
      }
    }
    async save() {
      if (!this.dirty || this.busy) return;
      if(this.hw.profile_recovery && !confirm("Replace the unreadable saved profile with this draft?"))return;
      const session = this.session;
      this.busy = true;
      this.setStatus("Saving…");
      this.render();
      try {
        this.checkDraft();
        if(this.store)return await this.saveLayout();
        const response = await this.action("save_settings", {
          settings: JSON.stringify(this.draft), revision: this.revision
        });
        if (session !== this.session) return;
        const messages = {
          conflict: "Someone changed this dial. Export your edits, then reload before editing again.",
          busy: "The dial is restarting. Wait a moment, then reload to check its settings.",
          invalid: "The dial rejected this profile. Check the assignments and firmware version.",
          storage: "The dial could not store this profile. Your edits are still here."
        };
        if (!["saved", "unchanged"].includes(response.status)) {
          throw Error(messages[response.status] || "Unknown save result. Reload to check the dial.");
        }
        const reboot = response.status === "saved";
        this.setStatus(reboot ? "Saved. Waiting for the dial to restart…" : "Checking settings…");
        // Never repeat the write. A timeout may mean the response was lost during the reboot.
        const deadline = Date.now() + (reboot ? 65000 : 12000);
        do {
          if (reboot) await new Promise(resolve => setTimeout(resolve, 2000));
          if (session !== this.session) return;
          let snapshot;
          try {
            snapshot = await this.read();
          } catch (e) {
            if (reboot) continue;
            throw e;
          }
          if (session !== this.session) return;
          if (snapshot.board === this.board && equal(snapshot.p, this.draft)) {
            this.accept(snapshot);
            this.setStatus("Saved and verified.");
            return;
          }
          if (!reboot || snapshot.revision !== this.revision) break;
        } while (Date.now() < deadline);
        throw Error("Could not verify the update. Export your draft and reload after reconnection.");
      } catch (e) {
        if (session === this.session) this.setStatus(e.message || "Save failed. Reload to check the dial.", true);
      } finally {
        if (session === this.session) {
          this.busy = false;
          this.render();
        }
      }
    }
    download() {
      try {
        check(this.draft, undefined, false,this.hw.mac_supported);
        const link = el("a");
        link.href = URL.createObjectURL(new Blob([JSON.stringify(this.draft, null, 2)], { type: "application/json" }));
        link.download = this.actionPrefix + (this.dirty ? "-draft" : "-profile") + ".json";
        link.click();
        setTimeout(() => URL.revokeObjectURL(link.href), 3000);
      } catch (e) {
        this.setStatus(e.message, true);
      }
    }
    importFile() {
      const picker = el("input");
      picker.type = "file";
      picker.accept = ".json,application/json";
      const session = this.session;
      picker.onchange = async () => {
        const file = picker.files[0];
        if (!file) return;
        try {
          if (file.size > 65536) throw Error("Choose a JSON profile smaller than 64 KiB.");
          const p = JSON.parse(await file.text());
          // Validate structure independently. Never discard assignments to fit.
          check(p, undefined, false, true);
          if (session !== this.session || this.busy) return;
          if (this.dirty && !confirm("Replace your current draft with this file?")) return;
          const blocked=p.modules.filter(m=>m.enabled && this.unsupported(m));
          for(const m of blocked)m.enabled=false;
          this.draft = p;
          this.page = p.modules[0]?.type || "display";
          const hidden=blocked.map(m=>screens[m.type].title).join(", ");
          this.setStatus("Imported locally. "+(hidden?"Hidden on this dial with assignments kept — "+hidden+". ":"")+"Check the entities before saving.");
          this.render();
        } catch (e) {
          if (session === this.session) this.setStatus("Import failed. " + e.message, true);
        }
      };
      picker.click();
    }
    edit() {
      this.setStatus("");
      this.render();
    }
    // Home anchors the ring. A null row represents Settings, which has
    // a slot in the profile rather than a module with entity assignments.
    ringRows() {
      const {modules,options}=this.draft;
      const rows=modules.filter(m=>m.enabled && (m.type!=="routines" || options?.routinesOnRing!==false));
      const slot=options?.settingsSlot || rows.length+1;
      rows.splice(slot-1,0,null);
      return rows;
    }
    screenArrows(m,name,remove) {
      const modules=this.draft.modules;
      const rows=this.ringRows();
      const i=rows.indexOf(m);
      if(i<0)return this.arrows(modules,modules.indexOf(m),name,remove);
      return this.arrows(rows,i,name,remove,j=>{
        const a=modules.indexOf(m),b=modules.indexOf(rows[j]);
        if(a<0 || b<0){
          const pos=(a<0?j:i)+1;
          (this.draft.options??={}).settingsSlot=pos===rows.length?0:pos;
        }else{
          [modules[a],modules[b]]=[modules[b],modules[a]];
          this.page=this.key(m);
        }
        this.edit();
      });
    }
    arrows(list, i, name, remove, reorder) {
      const group = el("div", "actions");
      const move = j => {
        if(reorder)reorder(j);
        else {
          const selected=this.selected;
          [list[i], list[j]] = [list[j], list[i]];
          if(selected)this.page=this.key(selected);
          this.edit();
        }
        const direction=j<i?"up":"down";
        const actions=[...this.shadowRoot.querySelectorAll(".actions button:enabled")];
        for(const d of [direction,direction==="up"?"down":"up"]){
          const target=actions.find(b=>b.getAttribute("aria-label")==="Move "+name+" "+d);
          if(target){target.focus({preventScroll:true});break;}
        }
      };
      if (list.length > 1) {
        const up = button("Move " + name + " up", () => move(i - 1), "up", "", true);
        up.disabled = i === 0;
        const down = button("Move " + name + " down", () => move(i + 1), "down", "", true);
        down.disabled = i === list.length - 1;
        group.append(up, down);
      }
      if(remove)group.append(button("Remove " + name, remove, "remove", "remove", true));
      return group;
    }
    // Only use the domain supported by this module. A missing assignment survives a
    // temporary outage, so users can still review or repair the rest of the layout.
    choices(m, except) {
      const domains = domainFor(m.type,except?.icon || screens[m.type].icons[0]).split("|");
      const assigned = new Set(this.draft.modules.flatMap(x=>x.items).filter(x=>x!==except).map(x=>x.entity));
      return Object.keys(this.h.states).filter(k => domains.includes(k.split(".")[0]) && !assigned.has(k) && k.length <= 96)
        .map(k => [k, this.h.states[k].attributes?.friendly_name || k])
        .sort((a, b) => a[1].localeCompare(b[1]));
    }
    entitySelector(m, item, label="Entity") {
      const options = this.choices(m, item).map(([id, label]) => [id, label === id ? id : label + " · " + id]);
      if (item.entity && !options.some(([id]) => id === item.entity))
        options.unshift([item.entity, item.entity + " (missing)"]);
      if (!item.entity) options.unshift(["", "Choose an entity"]);
      const selector = select(options, item.entity, value => {
        if (!value) return;
        if (!item.entity && !item.name) {
          const label = this.h.states[value]?.attributes?.friendly_name || value.split(".")[1].replaceAll("_", " ");
          item.name = label.normalize("NFKD").replace(/[^ -~]/g, "").trim().slice(0, 12).trim();
        }
        if(item.entity!==value)delete item.initialMode;
        item.entity = value;
        if(item.icon==="fire")this.discoverFireplace(item);
        this.edit();
      });
      selector.title = item.entity;
      return field(label, selector);
    }
    // Capture only a small fixed-size coverage mask. The dial never parses
    // SVG, downloads artwork or needs the Home Assistant frontend to render.
    async mdiMask(name){
      const glyph=icon(name);
      glyph.style.cssText="position:absolute;visibility:hidden;pointer-events:none";
      this.shadowRoot.append(glyph);
      try{
        let path;
        for(let attempt=0;attempt<60 && !path;attempt++){
          await new Promise(resolve=>setTimeout(resolve,40));
          path=glyph.shadowRoot?.querySelector("ha-svg-icon")?.path;
        }
        if(!path)throw Error("Choose a valid Material Design icon.");
        const canvas=document.createElement("canvas");
        canvas.width=canvas.height=32;
        const ctx=canvas.getContext("2d");
        ctx.scale(32/24,32/24);
        ctx.fill(new Path2D(path));
        const pixels=ctx.getImageData(0,0,32,32).data;
        let result="";
        for(let i=0;i<1024;i+=4){
          let bits=0;
          for(let j=0;j<4;j++)bits=bits*2+Number(pixels[4*(i+j)+3]>=128);
          result+=bits.toString(16);
        }
        if(!/[1-9a-f]/.test(result))throw Error("Empty icon.");
        return result;
      }finally{glyph.remove();}
    }
    colorPicker(target, key, label, fallback){
      const input=el("input");
      input.type="color";
      input.title="Choose a visible color. Pure black is reserved for the background.";
      input.value=target?.[key]||fallback;
      input.onchange=()=>{
        // A profile may have no options yet. Opening Home or Settings must
        // leave that profile unchanged until the user edits a color.
        const values=target??(this.draft.options??={});
        values[key]=input.value;
        this.edit();
      };
      const reset=button("Reset "+label,()=>{
        delete target[key];
        if(target===this.draft.options && !this.base.options && !Object.keys(target).length)delete this.draft.options;
        this.edit();
      });
      reset.disabled=!target?.[key];
      const row=el("div","row",field(label,input),reset);
      if(target?.[key] && (luminance(input.value)+.05)/(luminance("#101010")+.05)<3)
        row.append(el("span","note","Low contrast on dark buttons. Try a lighter color."));
      return row;
    }
    defaultColor(m){
      if(m.type==="climate"){
        const symbol=this.screenIcon(this.key(m));
        if(symbol==="fire" || m.group==="Heating" && m.items.some(i=>i.icon==="fire"))return "#ff3838";
        if(symbol==="radiator" || m.group==="Heating")return "#ff6f22";
      }
      return screens[m.type].color;
    }
    iconPicker(target,label,choices,choose,changed=()=>this.edit()){
      const key=target.icon||"";
      const caption=target.mdi?"Custom":choices.find(([value])=>value===key)?.[1]||"Automatic";
      const summary=el("summary","",icon(target.mdi||key||target.automaticIcon||"auto"),el("span","",caption),icon("down"));
      summary.setAttribute("aria-label",label);
      const list=el("div","icon-list");
      const menu=el("div","icon-menu",list);
      const details=el("details","icon-picker",summary,menu);
      const group=el("div","icon-field",el("span","",label),details);
      const showCustom=()=>{
        if(group.querySelector(".mdi-picker"))return;
        const controls=this.mdiPicker(target,"MDI icon",changed);
        controls.append(button("Use built-in icon",()=>{
          delete target.mdi;
          delete target.mask;
          changed();
        },"back"));
        group.append(controls);
      };
      const custom=button("Custom",()=>{
        details.open=false;
        showCustom();
        group.querySelector(".mdi-picker").firstElementChild.focus();
      },"plus","custom");
      custom.setAttribute("aria-pressed",String(!!target.mdi));
      menu.append(custom);
      details.addEventListener("toggle",()=>{
        if(!details.open)return;
        for(const other of this.shadowRoot.querySelectorAll(".icon-picker[open]"))if(other!==details)other.open=false;
        if(!list.childElementCount)for(const [value,name] of choices){
          const tile=button(name,()=>{
            delete target.mdi;delete target.mask;
            choose(value);
          },value||"auto");
          tile.dataset.choice=value;
          tile.setAttribute("aria-pressed",String(!target.mdi && value===key));
          list.append(tile);
        }
        const selected=list.querySelector('[aria-pressed="true"]');
        if(selected)list.scrollTop=Math.max(0,selected.offsetTop-list.offsetTop-list.clientHeight/2);
      });
      details.onkeydown=e=>{if(e.key==="Escape"){details.open=false;summary.focus();}};
      details.onfocusout=e=>{if(e.relatedTarget && !details.contains(e.relatedTarget))details.open=false;};
      if(target.mdi)showCustom();
      return group;
    }
    mdiPicker(target,label,changed=()=>this.edit()){
      const native=customElements.get("ha-icon-picker");
      const picker=el(native?"ha-icon-picker":"input");
      picker.label=label;
      if(!native){
        picker.setAttribute("aria-label",label);
        picker.placeholder="mdi:lightbulb";
      }
      picker.value=target.mdi||"";
      picker.hass=this.h;
      picker.addEventListener(native?"value-changed":"change",async event=>{
        const name=native?event.detail.value:picker.value;
        if(name===(target.mdi||""))return;
        if(!name){delete target.mdi;delete target.mask;changed();return;}
        if(!/^mdi:[a-z0-9-]{1,92}$/.test(name)){this.setStatus("Choose an mdi: icon.",true);return;}
        const session=this.session;
        try{
          const mask=await this.mdiMask(name);
          if(session!==this.session || !picker.isConnected || picker.value!==name)return;
          target.mdi=name;
          target.mask=mask;
          changed();
        }catch(e){if(picker.isConnected)this.setStatus(e.message,true);}
      });
      return el("div","mdi-picker",...(native?[]:[el("span","muted",label)]),picker);
    }
    async discoverFireplace(item){
      const power=item.entity;
      if(!power || !this.h.user?.is_admin)return;
      try{
        const rows=await this.h.callWS({type:"config/entity_registry/list"});
        if(item.entity!==power || !this.selected?.items.includes(item))return;
        const device=rows.find(r=>r.entity_id===power)?.device_id;
        if(!device)return;
        const ids=rows.filter(r=>r.device_id===device && !r.disabled_by && this.h.states[r.entity_id]).map(r=>r.entity_id);
        const unique=(domain,match)=> {
          const found=ids.filter(id=>id.startsWith(domain+".") && match(this.h.states[id].attributes||{}));
          return found.length===1?found[0]:"";
        };
        const fields={
          mode:unique("select",a=>a.options?.includes("manual") && a.options?.includes("thermostat")),
          flame:unique("number",a=>Number.isFinite(a.max) && a.max>0),
          ambient:unique("sensor",a=>a.device_class==="temperature"),
          thermostat:unique("climate",a=>a.hvac_modes?.includes("heat")),
          status:unique("sensor",a=>a.options?.includes("igniting") && a.options?.includes("shutting_down"))
        };
        for(const [key,id] of Object.entries(fields))if(id && !item[key])item[key]=id;
        this.edit();
      }catch{this.setStatus("Choose the fireplace entities manually.");}
    }
    climateInfo(item){
      const state=this.h.states[item.entity];
      if(!state || state.state==="unavailable")return "Waiting for device capabilities";
      const a=state.attributes||{};
      const list=(name,values)=>Array.isArray(values) && values.length?name+" · "+values.map(x=>String(x).replaceAll("_"," ")).join(", "):"";
      const range=Number.isFinite(a.min_temp) && Number.isFinite(a.max_temp)?
        "Temperature · "+a.min_temp+"–"+a.max_temp+"°"+(a.target_temp_step?" in "+a.target_temp_step+"° steps":""):"";
      if(item.icon==="fire"){
        const modes=this.h.states[item.mode]?.attributes?.options;
        const flame=this.h.states[item.flame]?.attributes;
        const target=this.h.states[item.thermostat]?.attributes;
        return [list("Modes",modes),flame?.max?"Manual · flame 1–"+flame.max:"",
          target?"Thermostat · "+target.min_temp+"–"+target.max_temp+"°":"",
          item.status?"Status · "+this.h.states[item.status]?.state:""].filter(Boolean).join("   /   ");
      }
      return [list("Modes",a.hvac_modes),range,list("Fan",a.fan_modes),list("Presets",a.preset_modes),
        list("Swing",a.swing_modes)].filter(Boolean).join("   /   ")||"Waiting for device capabilities";
    }
    assignment(m, item, i) {
      const { icons, noun } = screens[m.type];
      const title = noun[0].toUpperCase() + noun.slice(1) + " " + (i + 1);
      const remove = () => {
        m.items.splice(i, 1);
        if (!m.items.length) m.enabled = false;
        this.edit();
      };
      const tools = this.arrows(m.items, i, item.name || title, remove);
      const inputs = el("div", "inputs", this.entitySelector(m, item));
      const name = el("input");
      name.value = item.name;
      name.maxLength = 12;
      name.required = true;
      name.oninput = () => {
        item.name = name.value;
        const label = item.name || title;
        for (const tool of tools.children) {
          tool.title = tool.classList.contains("remove") ? "Remove " + label :
            "Move " + label + (tool === tools.firstChild ? " up" : " down");
          tool.setAttribute("aria-label", tool.title);
        }
        this.setStatus("");
        if (this.showLights && m.type === "lights") this.shadowRoot.querySelector(".face").replaceWith(this.layoutPreview());
      };
      const labelNote=el("p","note");
      labelNote.setAttribute("role","status");
      const updateAlias=()=>{
        const value=item.name.trim().toLowerCase();
        const original=this.h.states[item.entity]?.attributes?.friendly_name;
        const repeated=m.items.some(other=>other!==item && (other.name||"").trim().toLowerCase()===value);
        labelNote.textContent=!item.entity?"":!value || !/^[ -~]{1,12}$/.test(item.name)?
          "Choose a dial label with 1–12 printable ASCII characters. The Home Assistant name stays unchanged.":
          repeated?"Another item here uses the same dial label. Choose a distinct name to tell them apart.":
          original && original!==item.name && (original.length>12 || /[^ -~]/.test(original))?
            "Short label for "+original+". Edit it here without changing the Home Assistant name.":"";
        labelNote.hidden=!labelNote.textContent;
      };
      name.addEventListener("input",()=>{
        for(const input of this.shadowRoot.querySelectorAll("input[data-alias]"))input.refreshAlias();
      });
      name.dataset.alias="";
      name.refreshAlias=updateAlias;
      updateAlias();
      inputs.append(field("Dial label", name));
      if(m.type==="lights"){
        const short=el("input");
        short.maxLength=12;
        short.placeholder=item.name || "Optional";
        short.value=item.shortName||"";
        short.oninput=()=>{
          if(short.value.trim())item.shortName=short.value;
          else delete item.shortName;
          this.setStatus("");
          if(this.showLights)this.shadowRoot.querySelector(".face")?.replaceWith(this.layoutPreview());
        };
        inputs.append(field("Short ring label",short));
        const room=el("input");
        room.maxLength=12;
        room.placeholder=m.label||"Lights";
        room.value=item.room||"";
        room.oninput=()=>{
          if(room.value.trim())item.room=room.value;
          else delete item.room;
          this.setStatus("");
        };
        inputs.append(field("Room or group",room));
        const a=this.h.states[item.entity]?.attributes;
        const modes=a?.supported_color_modes||[];
        const color=modes.some(k=>["hs","xy","rgb","rgbw","rgbww"].includes(k));
        const white=modes.includes("color_temp");
        const dim=color || white || modes.some(k=>["white","brightness"].includes(k));
        const info=dim?["Brightness",white?"White tone":"",color?"Color":""].filter(Boolean).join(" · "):modes.length?"On / Off":"Waiting for capabilities";
        inputs.append(el("span","muted",info));
      }
      if(m.type==="climate" && item.icon==="ac"){
        const modes=this.h.states[item.entity]?.attributes?.hvac_modes;
        const choices=[["","Automatic"],...["heat","cool","auto","heat_cool","dry","fan_only"]
          .filter(k=>!Array.isArray(modes) || modes.includes(k) || item.initialMode===k)
          .map(k=>[k,({heat:"Heat",cool:"Cool",auto:"Auto",heat_cool:"Heat / Cool",dry:"Dry",fan_only:"Fan"})[k]])];
        inputs.append(field("First power-on mode",select(choices,item.initialMode||"",v=>{
          if(v)item.initialMode=v;
          else delete item.initialMode;
          this.edit();
        })));
      }
      if (m.type==="climate" && item.icon==="fire"){
        inputs.firstChild.querySelector("select").setAttribute("aria-label","Fireplace power");
        inputs.firstChild.firstChild.textContent="Fireplace power";
        for(const [k,domain,label] of [["mode","select","Mode"],["flame","number","Flame"],["ambient","sensor","Room temperature"],["thermostat","climate","Thermostat target"],["status","sensor","Operating status"]]){
          const optional=k==="thermostat" || k==="status";
          const choices=Object.keys(this.h.states).filter(e=>e.startsWith(domain+".")).map(e=>[e,e]);
          if(optional || !item[k])choices.unshift(["",optional?"None":"Choose an entity"]);
          if(item[k] && !choices.some(([e])=>e===item[k]))choices.unshift([item[k],item[k]+" (missing)"]);
          inputs.append(field(label,select(choices,item[k]||"",v=>{if(v || !optional)item[k]=v;else delete item[k];this.edit();})));
        }
        inputs.append(button("Detect fireplace controls",()=>this.discoverFireplace(item)));
      }
      if (icons.length > 1 && m.type!=="gate" && m.type!=="routines") {
        const choices = icons.map(n => [n, n === "ac" ? "AC" : n[0].toUpperCase() + n.slice(1).replaceAll("-"," ")]);
        const choose=iconName=>{
          if(iconName!=="ac")delete item.initialMode;
          if(m.type==="climate" && item.icon!==iconName && (item.icon==="fire" || iconName==="fire")){
            item.entity="";
            if(iconName==="fire")Object.assign(item,{mode:"",flame:"",ambient:""});
            else for(const k of ["mode","flame","ambient","thermostat","status"])delete item[k];
          }
          item.icon = iconName;
          this.edit();
        };
        inputs.append(this.iconPicker(item,"Icon",choices,choose));
        if(this.hw.icon_colors && ["lights","climate"].includes(m.type))
          inputs.append(this.colorPicker(item,"color","Icon color",m.color||this.defaultColor(m)));
      }
      const row = el("section", "assignment", el("div", "row", el("strong", "muted", title), tools), inputs);
      if (item.entity) {
        const status = el("p", "note");
        status.dataset.entity = item.entity;
        row.append(status);
        if(m.type==="climate"){
          const capabilities=el("p","note",this.climateInfo(item));
          capabilities.dataset.climate=item.entity;
          row.append(capabilities);
        }
      }
      row.append(labelNote);
      return row;
    }
    refreshStatuses() {
      if (!this.draft) return;
      const reading=this.shadowRoot.querySelector(".sensor-sample");
      if(reading){
        const o=this.draft.options,state=this.h.states[o.clockShortcut],a=state?.attributes||{};
        const kind=automaticReading(state),symbol=o.readingIcon?.mdi||o.readingIcon||kind;
        const unit=a.unit_of_measurement||(kind==="thermometer"?"°":"");
        const places=o.readingDecimals??(kind==="thermometer"?0:-1);
        const numeric=state?.state!=null && state.state!=="" && Number.isFinite(Number(state.state));
        const multiplier=10**places,v=Number(state?.state);
        const rounded=Math.sign(v)*Math.round(Math.abs(v)*multiplier)/multiplier;
        const value=numeric?(places<0?state.state:rounded.toFixed(places))+(!unit || unit==="%" || unit.startsWith("°")?"":" ")+unit:
          !state || ["unknown","unavailable"].includes(state.state)?"Unavailable":state.state;
        if(reading.dataset.value!==value || reading.dataset.symbol!==symbol){
          reading.dataset.value=value;reading.dataset.symbol=symbol;
          reading.replaceChildren(...(symbol?[icon(symbol)]:[]),el("span","",value));
        }
      }
      for(const option of this.shadowRoot.querySelectorAll("option[data-room-name]")){
        const state=this.h.states[option.value], a=state?.attributes;
        const climate=option.value.startsWith("climate.");
        const value=climate?a?.current_temperature:state?.state;
        const unit=(climate?this.h.config?.unit_system?.temperature:a?.unit_of_measurement)||"°";
        const available=state?.state!=="unavailable" && value!=null && value!=="" && Number.isFinite(Number(value));
        const text=option.dataset.roomName+" · "+(available?value+unit:"Unavailable");
        if(option.textContent!==text)option.textContent=text;
      }
      for(const node of this.shadowRoot.querySelectorAll("[data-climate]")){
        const item=this.selected?.items.find(i=>i.entity===node.dataset.climate);
        if(item){
          const info=this.climateInfo(item);
          if(node.textContent!==info)node.textContent=info;
        }
      }
      const condition = this.shadowRoot.querySelector(".core .condition");
      if (condition) {
        const state = this.h.states[this.selected?.items[0]?.entity]?.state;
        if (!condition.childElementCount || condition.dataset.state !== String(state)) {
          condition.dataset.state = String(state);
          condition.replaceChildren(weatherIcon(state));
        }
      }
      for (const note of this.shadowRoot.querySelectorAll("[data-entity]")) {
        const id = note.dataset.entity, state = this.h.states[id];
        let text = "";
        if (!state) text = "Missing entity. Choose a replacement or check its ID.";
        else if (state.state==="unavailable" || (state.state==="unknown" && !id.startsWith("scene.") && !id.startsWith("button.")))
          text = "This entity currently reports " + state.state + ".";
        if (state && id.startsWith("light.")) {
          const members = state.attributes?.group_entities || state.attributes?.entity_id;
          if (Array.isArray(members) && members.length) {
            const overlap = this.selected?.items.filter(i => members.includes(i.entity)).map(i => i.entity);
            text += (text ? " " : "") + "Group of " + members.length + " lights.";
            if (overlap?.length) text += " Also assigned separately — " + overlap.join(", ") + ".";
          }
        }
        if (note.textContent !== text) note.textContent = text;
        note.hidden = !text;
      }
    }
    groupPicker(m){
      const used=new Set(m.items.map(i=>i.entity));
      const available=this.choices(m);
      const list=el("div","group-list");
      const title=m.type==="lights"?"Choose lights":"Choose units";
      const picker=el("details","picker",el("summary","",title),list);
      picker.open=!!this.visual;
      const options=[...m.items.filter(i=>i.icon!=="fire" && i.entity).map(i=>[i.entity,this.h.states[i.entity]?.attributes?.friendly_name||i.name]),...available]
        .sort((a,b)=>a[1].localeCompare(b[1]));
      const suggested=id=>{
        const modes=this.h.states[id]?.attributes?.hvac_modes;
        if(!m.group || !Array.isArray(modes) || !modes.length || used.has(id))return true;
        return m.group==="Heating"?modes.includes("heat") && !modes.includes("cool"):
          modes.some(mode=>["cool","heat_cool","auto","dry","fan_only"].includes(mode));
      };
      const all=el("input");
      all.type="checkbox";
      all.checked=!!this.showAllUnits;
      if(m.group){
        all.onchange=()=>{this.showAllUnits=all.checked;this.render();};
        picker.insertBefore(el("label","switch",all,"Show all climate devices"),list);
      }
      for(const [id,name] of options){
        if(!all.checked && !suggested(id))continue;
        const box=el("input");
        box.dataset.choice=id;
        box.type="checkbox";
        box.checked=used.has(id);
        box.disabled=!box.checked && m.items.length>=screens[m.type].limit;
        box.onchange=()=>{
          if(box.checked){
            const label=name.normalize("NFKD").replace(/[^ -~]/g,"").trim().slice(0,12).trim();
            m.items.push({entity:id,name:label||"Unit",icon:m.type==="lights"?"lamp":m.group==="Heating"?"radiator":"ac"});
            m.enabled=true;
          }else{
            m.items=m.items.filter(i=>i.entity!==id);
            if(!m.items.length)m.enabled=false;
          }
          this.unitIndex=Math.max(0,m.items.length-1);
          this.showLights=m.type==="lights";
          this.edit();
          const next=this.shadowRoot.querySelector(".picker");
          next.open=true;
          next.querySelector(".group-list").scrollTop=list.scrollTop;
          [...next.querySelectorAll(".group-list input")].find(input=>input.dataset.choice===id)?.focus({preventScroll:true});
        };
        list.append(el("label","",box,name));
      }
      return picker;
    }
    guardSetup(m) {
      const entity=(role,pattern,fallback)=>{
        const id=m.items.find(i=>i.icon===role)?.entity;
        return pattern.test(id)?id:fallback;
      };
      const bell=entity("bell",/^binary_sensor\.[a-z0-9_]+$/,"binary_sensor.doorbell");
      const door=entity("door",/^(button|script)\.[a-z0-9_]+$/,"button.unlock_door");
      const action=door.startsWith("button.")?"button.press":"script.turn_on";
      const helper="input_text.dial_last_released_call";
      const yaml=el("textarea");
      yaml.readOnly=true;
      yaml.rows=12;
      yaml.style.cssText="width:100%;font:13px/1.5 monospace;resize:vertical";
      yaml.setAttribute("aria-label","Guarded release YAML");
      yaml.value=[
        "alias: Dial guarded door release",
        "mode: queued",
        "sequence:",
        "  - variables:",
        '      call: "{{ call_epoch | default(0) | int(0) }}"',
        "  - condition: template",
        "    value_template: >-",
        "      {% set ring = state_attr('"+bell+"', 'emitted_ring_epoch') | int(-1) %}",
        "      {% set release = state_attr('"+bell+"', 'latest_door_release_epoch') | int(-1) %}",
        "      {% set last = states('"+helper+"') | int(-1) %}",
        "      {{ call > 0 and ring == call and 0 <= as_timestamp(now()) - call < 60",
        "         and release >= 0 and (release == 0 or release < call - 60)",
        "         and last >= 0 and last < call",
        "         and states('"+bell+"') in ['on', 'off']",
        "         and states('"+door+"') "+(action==="button.press"?"!= 'unavailable'":"in ['off', 'on']")+" }}",
        "  - action: input_text.set_value",
        "    target:",
        "      entity_id: "+helper,
        "    data:",
        '      value: "{{ call | string }}"',
        "  - condition: template",
        '    value_template: "{{ states(\''+helper+'\') | int(-1) == call }}"',
        "  - action: "+action,
        "    target:",
        "      entity_id: "+door
      ].join("\n");
      const steps=el("ol","",
        el("li","","Select Open door and Doorbell above. Check that the bell reports emitted_ring_epoch and latest_door_release_epoch in Unix seconds. Use 0 for no prior release."),
        el("li","","In Settings → Devices & services → Helpers, create a Text helper named Dial last released call. Verify its ID is "+helper+" and set its initial value to 0 once. Share one helper and script across dials for this door."),
        el("li","","In Settings → Automations & scenes → Scripts, create a script. Choose Edit in YAML, paste the example below, verify the IDs and save. Use a separate helper for each entrance."),
        el("li","","Return here, select the new script under Call release script and choose Save & restart. If you change the door or bell, update the script too."));
      const copy=button("Copy script",async()=>{
        try{await navigator.clipboard.writeText(yaml.value);copy.textContent="Copied";}
        catch{yaml.focus();yaml.select();copy.textContent="Copy the selected text";}
      });
      return el("details","",el("summary","","Set up guarded release"),steps,yaml,copy);
    }
    unsupported(m){
      return (m.type==="mac" && !this.hw.mac_supported) ||
             (m.type==="cameras" && this.hw.camera_supported===false);
    }
    itemLimit(m){
      const spec=screens[m.type];
      return m.type==="cameras" && Number.isInteger(this.hw.camera_limit)?
        Math.min(spec.limit,this.hw.camera_limit):spec.limit;
    }
    moduleEditor(m) {
      const { noun, domain, icons } = screens[m.type];
      const limit = this.itemLimit(m);
      const title=this.title(m);
      const remove = () => {
        if (m.items.length && !confirm("Remove " + title + " and its assignments from this draft? You can also hide it to keep them.")) return;
        this.draft.modules.splice(this.draft.modules.indexOf(m), 1);
        this.page = this.draft.modules[0]?.type || "display";
        this.edit();
      };
      const toggle = el("input");
      toggle.type = "checkbox";
      toggle.checked = m.enabled;
      toggle.disabled = !m.enabled && this.unsupported(m);
      toggle.onchange = () => { m.enabled = toggle.checked; this.edit(); };
      const tools = this.screenArrows(m,title + " screen",remove);
      const header = el("div", "row", el("h2", "", title), tools);
      const body = el("article", "", header, el("div", "row",
        this.visual?el("span","muted",m.enabled?"On dial":"Hidden"):el("label", "switch", toggle, "Show on dial"), el("span", "muted", m.items.length + " / " + limit + " assigned")));
      body.append(el("p", "muted hint", m.enabled ?
        "Choose entities in dial order. Labels fit up to 12 ASCII characters." :
        "This screen is hidden. Your assignments stay on the dial."));
      if(["climate","lights","scenes"].includes(m.type)){
        const label=el("input");label.maxLength=12;label.value=m.label||"";
        label.onchange=()=>{m.label=label.value;this.edit();};
        body.append(field("Shortcut name",label));
      }
      if(m.type==="climate"){
        body.append(this.iconPicker(m,"Shortcut icon",[["","Automatic"],["ac","Air conditioning"],["radiator","Radiator"],["fire","Heating"]],v=>{
          if(v)m.icon=v;else delete m.icon;
          this.edit();
        }));
        body.append(el("p","muted","AC uses the AC icon. Heating uses a flame with a fireplace and a radiator otherwise. Other groups follow the first unit unless they include a fireplace."));
      }
      if(this.hw.icon_colors)body.append(this.colorPicker(m,"color","Shortcut color",this.defaultColor(m)));
      if(m.type==="gate"){
        const address=el("input");
        address.value=m.address||"";
        address.maxLength=32;
        address.placeholder="Optional";
        address.onchange=()=>{
          if(address.value.trim())m.address=address.value.trim();
          else delete m.address;
          this.edit();
        };
        body.append(field("Address",address));
      }
      if(m.type==="gate" || m.type==="cameras"){
        if(this.hw.camera_supported===false)body.append(el("p","note","This board has no PSRAM for camera images."));
        else if(this.hw.camera_configured===false)body.append(el("p","note","Set camera_host in the board configuration to enable snapshots."));
      }
      if(m.type==="mac"){
        body.append(el("p","note",this.hw.mac_online?"Mac connected over USB":"Connect a Mac running the companion over USB."));
        if(this.hw.mac_clock_options)body.append(el("p","note","Choose when to show the top shortcut under Home → Clock."));
        return body;
      }
      if(m.type==="desk"){
        body.append(el("p","note","Local sit and stand timer. No entity required."),
          this.option("sitMinutes","Sit minutes",45),this.option("standMinutes","Stand minutes",45),
          this.option("snoozeMinutes","Snooze minutes",15));
        return body;
      }
      if(["gate","routines"].includes(m.type)){
        if(m.type==="routines")body.append(el("div","grid",
          this.option("clockRoutines","Show scheduled scenes on clock",true,"toggle"),
          this.option("routinesOnRing","Show Routines on main ring",true,"toggle"),
          this.option("morningStart","Morning from",420,"time"),this.option("morningEnd","Morning until",600,"time"),
          this.option("eveningStart","Night from",1260,"time")));
        if(m.type==="gate")body.append(el("p","muted","Choose a button or a no-argument script for each entrance. Saving never opens an entrance."));
        for(const item of m.items){
          if(item.icon==="call_guard")continue;
          const label=({gate:"Open gate",door:"Open door",bell:"Doorbell",snapshot:"Snapshot",morning:"Good Morning",night:"Good Night"})[item.icon];
          body.append(this.entitySelector(m,item,label));
          if(m.type==="routines"){
            const options=[["","Scene name only"],...Object.keys(this.h.states)
              .filter(id=>id.startsWith("sensor.") && id.length<=96)
              .map(id=>[id,this.h.states[id].attributes?.friendly_name||id])];
            if(item.summarySensor && !options.some(([id])=>id===item.summarySensor))
              options.push([item.summarySensor,item.summarySensor+" (missing)"]);
            body.append(field(label+" summary",select(options,item.summarySensor||"",id=>{
              if(id)item.summarySensor=id;
              else delete item.summarySensor;
              this.edit();
            })));
          }
        }
        if(m.type==="routines")body.append(el("p","muted","A summary sensor can describe the actions before you run a scene. Separate up to five short lines with |. The dial reads the text when confirmation opens."));
        if(m.type==="gate"){
          const guard=m.items.find(i=>i.icon==="call_guard") || {name:"Call guard",icon:"call_guard",entity:""};
          const choices=[["","Choose a guarded script"],...this.choices(m,guard).map(([id,label])=>[id,label+" · "+id])];
          if(guard.entity && !choices.some(([id])=>id===guard.entity))choices.push([guard.entity,guard.entity+" (missing)"]);
          body.append(field("Call release script",select(choices,guard.entity,value=>{
            m.items=m.items.filter(i=>i.icon!=="call_guard");
            if(value)m.items.push({...guard,entity:value});
            this.edit();
          })),el("p","muted","Required for doorbell calls. The dial sends call_epoch only to this separate script. Manual opening uses the assignments above."),this.guardSetup(m));
        }
        return body;
      }
      if(["lights","climate"].includes(m.type))body.append(this.groupPicker(m));
      const add = button("Add " + noun, () => {
        if (!m.items.length) m.enabled = true;
        m.items.push({ name: "", entity: "", icon: m.type==="climate" && m.group==="Heating"?"radiator":icons[0] });
        this.edit();
        const last = [...this.shadowRoot.querySelectorAll(".assignment")].at(-1).querySelector("select");
        last.focus({ preventScroll: true });
        last.scrollIntoView({ block: "center" });
      }, "add");
      const full = m.items.length >= limit, choices = this.choices(m);
      if(m.type==="climate" && m.group!=="AC" && !full && this.choices(m,{icon:"fire"}).length){
        body.append(button("Add fireplace",()=>{
          m.enabled=true;
          m.items.push({name:"Fireplace",icon:"fire",entity:"",mode:"",flame:"",ambient:""});
          this.edit();
        },"fireplace"),el("p","muted","Choose the fireplace power switch. The editor suggests related controls from the same Home Assistant device. Check each assignment before saving."));
      }
      add.disabled = full || !choices.length;
      if (limit > 1 || !full) {
        add.style.marginBottom = "12px";
        body.append(add);
        if(m.type==="cameras" && !full && choices.length){
          body.append(el("p","muted","Available to add · "+choices.map(([,name])=>name).join(", ")));
        }
      }
      m.items.forEach((item, i) => body.append(this.assignment(m, item, i)));
      if (!full && !choices.length) {
        body.append(el("p", "note", "No unassigned " + domain + " entities. Add one in Home Assistant, then reopen this tab."));
      }
      return body;
    }
    option(key,label,initial,kind="number"){
      const current=this.draft.options?.[key]??initial;
      const update=v=>{(this.draft.options??={})[key]=v;this.edit();};
      if(kind==="toggle")return field(label,select([["on","On"],["off","Off"]],current?"on":"off",v=>update(v==="on")));
      const input=el("input");input.type=kind;
      if(kind==="time"){
        input.value=[Math.floor(current/60),current%60].map(n=>String(n).padStart(2,"0")).join(":");
        input.onchange=()=>{if(input.value)update(input.valueAsNumber/60000);};
      }else{
        input.min=key.endsWith("Minutes")?1:0;input.max=key.endsWith("Minutes")?240:100;
        input.value=current;input.onchange=()=>update(input.valueAsNumber);
      }
      return field(label,input);
    }
    wifiEditor(){
      const panel=el("div","hint",el("h2","","Wi-Fi"));
      if(!this.hw.wifi || this.store)return el("span");
      if(this.hw.local_wifi_setup)panel.append(el("p","muted","If the dial goes offline, open Settings → Wi-Fi on the dial. Choose a network or enter its name, type the password and tap Join."));
      const status=el("p","muted","Scan for 2.4 GHz networks from the dial.");
      const name=el("input");
      name.setAttribute("aria-label","Network name");
      name.maxLength=32;
      const key=el("input");
      key.type="password";
      key.autocomplete="new-password";
      key.maxLength=63;
      key.setAttribute("aria-label","Wi-Fi password");
      const list=el("select");
      list.setAttribute("aria-label","Available Wi-Fi networks");
      list.onchange=()=>{name.value=list.value;key.value="";};
      const wait=ms=>new Promise(resolve=>setTimeout(resolve,ms));
      const session=this.session;
      const run=async joining=>{
        if(scan.disabled)return;
        const ssid=name.value;
        if(joining && (!ssid || key.value.length<8)){
          status.textContent="Choose a network and enter at least eight password characters.";
          return;
        }
        scan.disabled=join.disabled=true;
        try{
          const request_id=String(Date.now())+"-"+Math.random().toString(36).slice(2);
          const action=joining?this.action("wifi_join",{ssid,password:key.value,request_id}):this.action("wifi_scan");
          key.value="";
          let reply;
          try{reply=await action;}catch(e){if(!joining)throw e;}
          if(reply && !reply.accepted)throw Error("The dial is busy or the network details are invalid.");
          status.textContent=joining?"Checking the new connection…":"Scanning…";
          const end=Date.now()+(joining?100000:13000);
          while(Date.now()<end && session===this.session && panel.isConnected){
            await wait(joining?2500:800);
            let result;
            try{result=await this.action("wifi_status");}
            catch(e){if(joining)continue;throw e;}
            if(joining){
              if(result.request!==request_id)continue;
              if(result.status==="connected" && result.ssid===ssid){status.textContent="Connected to "+ssid;return;}
              if(result.status==="recovery_failed")throw Error("The previous connection could not be confirmed.");
              if(result.status==="restored"){status.textContent="Couldn’t reach Home Assistant. The dial restored its previous network.";return;}
            }else if(result.status!=="scanning"){
              if(result.status!=="ready")throw Error("Scan failed. Try again.");
              list.replaceChildren(new Option("Choose a network",""));
              for(const n of result.networks)list.add(new Option(n.name+" · "+n.signal+" dBm",n.name));
              status.textContent="Connected to "+result.ssid+". "+result.networks.length+" secured networks found.";
              return;
            }
          }
          status.textContent="Connection pending. Reload to check the dial.";
        }catch(e){status.textContent=e.message;}
        finally{scan.disabled=join.disabled=false;}
      };
      const scan=button("Scan networks",()=>run(false));
      const join=button("Connect",()=>run(true));
      panel.append(status,scan,field("Available networks",list),el("div","grid",field("Network name",name),field("Password",key)),join);
      return panel;
    }
    // One picker, including every individual thermostat, over the two
    // original profile fields. Older dial profiles need no migration.
    clockShortcut(){
      const p=this.draft;
      const key=p.options?.clockShortcut??"thermostat";
      const current=key==="thermostat"?p.options?.clockThermostat??"auto":key;
      const choices=[["off","Nothing"],["auto","Automatic thermostat"]];
      const units=new Set();
      for(const m of p.modules){
        if(m.type!=="climate" || !m.enabled)continue;
        for(const item of m.items){
          if(!item.entity || units.has(item.entity) || (item.icon==="fire" && !item.thermostat))continue;
          choices.push([item.entity,this.title(m)+" · "+item.name]);
          units.add(item.entity);
        }
      }
      for(const m of p.modules){
        if(!m.enabled || !["lights","cameras","scenes","desk","media"].includes(m.type))continue;
        for(const item of m.items)if(item.entity)choices.push([item.entity,this.title(m)+" · "+item.name]);
      }
      for(const id of Object.keys(this.h.states).sort()){
        if(id.startsWith("sensor.") && id.length<=96)
          choices.push([id,"Reading · "+(this.h.states[id].attributes?.friendly_name||id)]);
      }
      if(!choices.some(([id])=>id===current))choices.push([current,current+" (hidden or removed)"]);
      return field("Bottom clock shortcut",select(choices,current,v=>{
        const o=p.options??={};
        if(v==="off" || v==="auto" || units.has(v)){
          o.clockShortcut="thermostat";
          o.clockThermostat=v;
        }else if(!/^(climate|switch)\./.test(v))o.clockShortcut=v;
        if(key!==o.clockShortcut){
          delete o.readingIcon;
          delete o.readingDecimals;
        }
        this.edit();
      }));
    }
    refreshClockStatus(){
      const note=this.shadowRoot.querySelector(".clock-target");
      if(!note)return;
      const entity=this.hw.clock_thermostat_entity;
      const automatic=(this.draft.options?.clockThermostat??"auto")==="auto";
      const unit=this.draft.modules.filter(m=>m.type==="climate" && m.enabled)
        .flatMap(m=>m.items).find(i=>i.entity===entity);
      const status=this.dirty || entity===undefined?"":unit?"On the clock now · "+unit.name+". ":"No thermostat is on the clock right now. ";
      note.textContent=status+(automatic?"Picks the last thermostat you used that’s still on and available. Otherwise, picks the first one running.":"This thermostat appears while it’s on and available.");
    }
    roomSourcePicker(current,legacy){
      const rows=[["",legacy?"Automatic · clock thermostat":"Hidden"]];
      if(this.hw.room_sensor_modes && !this.hw.compact)rows.push(["thermostat","Follow clock thermostat"]);
      const control=select(rows,current,v=>{
        (this.draft.options??={}).roomSensor=v;
        this.edit();
      });
      const sensors=[],units=[];
      for(const [id,state] of Object.entries(this.h.states)){
        if(id.length>96)continue;
        const a=state.attributes||{}, name=a.friendly_name||id;
        if(id.startsWith("sensor.") && (a.device_class==="temperature" || ["°C","°F"].includes(a.unit_of_measurement)))
          sensors.push([id,name]);
        if(this.hw.room_sensor_modes && id.startsWith("climate.") && "current_temperature" in a)
          units.push([id,name]);
      }
      for(const [label,entries] of [["Temperature sensors",sensors],["Thermostats and ACs",units]]){
        if(!entries.length)continue;
        const group=el("optgroup");
        group.label=label;
        entries.sort((a,b)=>a[1].localeCompare(b[1]) || a[0].localeCompare(b[0]));
        entries.forEach(([id,name],i)=>{
          const duplicate=entries[i-1]?.[1]===name || entries[i+1]?.[1]===name;
          const option=new Option(name,id);
          option.dataset.roomName=duplicate?name+" ("+id+")":name;
          option.title=id;
          group.append(option);
        });
        control.append(group);
      }
      if(!Array.from(control.options).some(option=>option.value===current))
        control.append(new Option(current+" (unavailable)",current));
      control.value=current;
      return field("Room temperature",control);
    }
    optionIcon(key,label,choices,fallback,automaticIcon){
      const value=this.draft.options?.[key];
      const choice=value?.mdi?{...value,icon:fallback}:{icon:value||fallback};
      choice.automaticIcon=automaticIcon;
      const save=()=>{
        const opts=this.draft.options??={};
        if(choice.mdi)opts[key]={mdi:choice.mdi,mask:choice.mask};
        else if(choice.icon===fallback)delete opts[key];
        else opts[key]=choice.icon;
        if(!this.base.options && !Object.keys(opts).length)delete this.draft.options;
        this.edit();
      };
      return this.iconPicker(choice,label,choices,v=>{choice.icon=v;save();},save);
    }
    readingOptions(){
      const o=this.draft.options;
      const kind=automaticReading(this.h.states[o.clockShortcut]);
      const automatic=readingIcons.find(([id])=>id===kind)?.[1]||"No icon";
      const decimals=[["",kind==="thermometer"?"Automatic · 0":"Automatic · As reported"],
        ["-1","As reported"],["0","0"],["1","1"],["2","2"],["3","3"]];
      const inputs=el("div","grid",
        this.optionIcon("readingIcon","Reading icon",[["","Automatic · "+automatic],...readingIcons],"",kind),
        field("Decimal places",select(decimals,String(o.readingDecimals??""),v=>{
          if(v==="")delete o.readingDecimals;else o.readingDecimals=Number(v);
          this.edit();
        })));
      return el("section","",inputs,el("div","row sensor-sample"));
    }
    clockOptions(){
      const o=this.draft.options??{};
      const box=el("section","clock-options",el("h2","","Clock"));
      if(this.hw.mac_supported && this.draft.modules.some(m=>m.enabled && m.type==="mac")){
        if(this.hw.mac_clock_options){
          const mode=o.clockComputer??"playing";
          box.append(field("Computer on clock",select([
            ["off","Hidden"],["playing","During playback"],["connected","While connected"]
          ],mode,v=>{(this.draft.options??={}).clockComputer=v;this.edit();})));
          if(mode!=="off"){
            box.append(field("Weather with Computer",select([
              ["inline","Current + low/high"],["current","Current only"]
            ],o.clockComputerRange===false?"current":"inline",v=>{
              (this.draft.options??={}).clockComputerRange=v==="inline";this.edit();
            })));
            box.append(el("p","note","The top shortcut follows the active player. A room reading takes the place of the low and high."));
          }
        }else box.append(el("p","note","This dial shows the top shortcut automatically during playback. Update the firmware to choose when it appears."));
      }
      const climate=(o.clockShortcut??"thermostat")==="thermostat" && o.clockThermostat!=="off";
      if(!this.hw.compact){
        box.append(this.clockShortcut());
        if(o.clockShortcut?.startsWith("sensor.") && this.hw.clock_reading_style)box.append(this.readingOptions());
        if(climate)box.append(el("p","note clock-target"));
      }
      if(this.draft.modules.some(m=>m.enabled && m.type==="routines")){
        box.append(this.option("clockRoutines","Show scheduled scenes on clock",true,"toggle"));
        if(o.clockRoutines!==false)box.append(el("p","note","Scheduled scenes take priority, even when the shortcut is set to Nothing."));
      }
      const current=o.roomSensor||"";
      const legacy=climate && !this.hw.compact && !this.hw.room_sensor_modes;
      box.append(this.roomSourcePicker(current,legacy));
      if(legacy)box.append(el("p","note","This firmware uses the thermostat when no room sensor is available. Update the dial to hide the room reading independently."));
      else if(current==="thermostat" && !climate)box.append(el("p","note","Choose a thermostat as the bottom shortcut to show its room temperature."));
      return box;
    }
    climateScale(){
      const opts=this.draft.options;
      const value=opts?.climateScale;
      const range=Array.isArray(value)?value:[10,30];
      const mode=select([["shared","10–30 °C"],["device","Device limits"],["custom","Custom °C"]],
        value==="device"?"device":Array.isArray(value)?"custom":"shared",v=>{
          const config=this.draft.options??={};
          if(v==="shared")delete config.climateScale;
          else config.climateScale=v==="device"?"device":range;
          this.edit();
        });
      const rows=el("div","grid",field("Thermostat arc",mode));
      if(Array.isArray(value))for(const [i,label] of ["Arc minimum °C","Arc maximum °C"].entries()){
        const input=el("input");
        input.type="number";input.min=-50;input.max=100;input.step=1;input.value=value[i];
        input.onchange=()=>{value[i]=input.valueAsNumber;this.edit();};
        rows.append(field(label,input));
      }
      return rows;
    }
    homeEditor(){
      const home=el("article","");
      if(this.hw.home_icon_choice || this.hw.icon_colors)home.append(el("h2","","Main ring"));
      if(this.hw.home_icon_choice)home.append(this.optionIcon("homeIcon","Home icon",homeIcons,"home"));
      if(this.hw.icon_colors)
        home.append(this.colorPicker(this.draft.options,"homeColor","Home color","#e13e4c"));
      home.append(this.clockOptions());
      return home;
    }
    themeControls(){
      const p=this.draft,hw=this.hw;
      const box=el("div","theme-tune");
      const color=p.theme==="color";
      const knobs=color?[["fieldBlack","Mix with black",hw.darkness??50],
                         ["fieldGrey","Mix with grey",hw.grey_mix??50]]:
                        [["greyLevel","Grey level",Math.round(16/255*100)]];
      for(const [key,name,base] of knobs){
        const input=el("input"),number=el("input");
        for(const [control,type] of [[input,"range"],[number,"number"]]){
          Object.assign(control,{type,min:0,max:100,step:1,value:p.options?.[key]??base,required:true});
          control.setAttribute("aria-label",name+(type==="number"?" (%)":""));
          control.oninput=()=>{
            const value=control.valueAsNumber;
            (p.options??={})[key]=value;
            this.setStatus("");
            if(!control.checkValidity())return;
            (control===input?number:input).value=value;
            const face=this.shadowRoot.querySelector("aside .face");
            if(face)face.replaceWith(this.layoutPreview());
          };
        }
        box.append(el("label","",el("span","",name),input,number,el("span","","%")));
      }
      box.append(el("div","muted",color?
        "First darken the selected icon’s color, then blend in neutral grey. Only the background changes.":
        "0% is black. 100% is white. The buttons stay black."),
        button("Use display defaults",()=>{
          if(p.options)for(const [key] of knobs)delete p.options[key];
          this.edit();
        }));
      return box;
    }
    displayEditor() {
      const p = this.draft;
      const theme = select([["black", "Black"], ["grey", "Grey"], ["color", "Color"]], p.theme, v => {
        p.theme = v;
        this.edit();
      });
      const animation = select([["on","On"],["off","Off"]], p.animations === false ? "off" : "on", v => {
        p.animations = v === "on";
        this.edit();
      });
      const numberField=(label,value,min,max,unit,update)=>{
        const input=el("input");
        input.type="number";input.inputMode="numeric";input.step=1;
        input.min=min;input.max=max;input.required=true;input.value=value;
        input.oninput=()=>{update(input.valueAsNumber);this.setStatus("");};
        const control=field(label,input);
        control.append(el("output","",unit));
        return control;
      };
      const visibility=el("div","setting-list");
      const motor=this.hw.haptics===true;
      // Visibility only hides the dial control. Its value always stays editable here.
      const brightness=numberField("Brightness",p.brightness,10,100,"%",v=>p.brightness=v);
      const seconds=numberField("Idle time (seconds)",p.idle_seconds,10,300,"sec",v=>p.idle_seconds=v);
      const dim=numberField("Idle brightness (%)",p.options?.idleBrightness??10,0,100,"%",
        v=>(p.options??={}).idleBrightness=v);
      const values=[brightness,seconds,field("Theme",theme),field("Animations",animation),dim,
        this.option("flip","Flip display",false,"toggle"),
        motor?field("Haptics",select(["Off","Light","Medium","Strong"].map((label,i)=>[String(i),label]),String(p.options?.haptics??1),v=>{
          (p.options??={}).haptics=Number(v);this.edit();
        })):null];
      const order=(p.options?.settingsOrder??this.hw.settings_defaults??[0,4,1,2,3,6,5]).map(Number);
      const supported=order.filter(id=>id!==6 || motor);
      const canReorder=this.hw.settings_order!==false;
      supported.forEach((index,pos)=>{
        const name=settingsNames[index];
        const box=el("input");
        box.type="checkbox";
        const flag=1<<index;
        box.setAttribute("aria-label","Show "+name+" in Settings");
        box.checked=!!((p.options?.settingsMask??15)&flag);
        box.onchange=()=>{
          (p.options??={}).settingsMask=(p.options.settingsMask??15)^flag;
          this.edit();
        };
        const move=delta=>{
          const a=order.indexOf(index), b=order.indexOf(supported[pos+delta]);
          [order[a],order[b]]=[order[b],order[a]];
          (p.options??={}).settingsOrder=order;
          this.edit();
          this.shadowRoot.querySelector('.setting-list button[aria-label="Move '+name+' '+(delta<0?"up":"down")+'"]')?.focus();
        };
        const up=button("Move "+name+" up",()=>move(-1),"up","",true);
        const down=button("Move "+name+" down",()=>move(1),"down","",true);
        up.disabled=pos===0;
        down.disabled=pos===supported.length-1;
        const row=el("div","row",el("label","show-control",box,name),values[index],...(canReorder?[el("div","actions",up,down)]:[]));
        if(index===2 && this.hw.theme_tuning && p.theme!=="black")row.append(this.themeControls());
        if(index===6 && motor && this.hw.haptic_events===true){
          const choices=[["all","Every click"],["ends","Ends and alerts only"]];
          if(this.hw.haptic_alerts_only)choices.push(["alerts","Alerts only"]);
          const mode=p.options?.hapticClicks!==false?"all":
            this.hw.haptic_alerts_only && p.options?.hapticLimits===false?"alerts":"ends";
          const when=select(choices,mode,v=>{
            (p.options??={}).hapticClicks=v==="all";
            if(v==="alerts")p.options.hapticLimits=false;
            else delete p.options.hapticLimits;
            this.edit();
          });
          const help=mode==="alerts"?"Only desk reminders and incoming gate calls give a double pulse. Taps, turns and end stops stay silent.":
            "Each click past the end of a list or a value limit gives a double pulse. Desk reminders and gate calls also give a double pulse."+
            (mode==="ends"?" Reaching the limit, ordinary taps and turns on a continuous ring stay silent.":" Ordinary taps and dial clicks give one pulse.");
          row.append(el("div","haptic-events",field("When to vibrate",when),
            el("p","muted",p.options?.haptics===0?"Haptics are off. Choose a strength to enable vibration.":help)));
        }
        visibility.append(row);
      });
      return el("article", "", el("div","row",el("h2", "", "Settings"),
        this.screenArrows(null,"Settings screen")),
        el("p","muted hint","Check a setting to show it on the dial. You can edit every value here, even when hidden."+
          (canReorder?" Use the arrows to change the order.":"")),
        visibility,
        ...(this.hw.control_timeout || p.options?.controlSeconds!==undefined ? [
          field("Control timeout",select([20,40,60,120].map(n=>[String(n),n+" seconds"+(n===20?" (default)":"")]),
            String(p.options?.controlSeconds??20),v=>{
              if(v==="20"){
                if(p.options)delete p.options.controlSeconds;
              }else (p.options??={}).controlSeconds=Number(v);
              this.edit();
            })),
          el("p","muted","Return to the clock after inactivity. Wi-Fi gets two minutes and incoming calls get one minute.")
        ]:[]),
        ...(this.hw.icon_colors?[
          this.colorPicker(p.options,"settingsColor","Settings color","#a8a8a8")
        ]:[]),
        el("h2","hint","Display"),
        ...(this.hw.climate_scale!==false && p.modules.some(m=>m.type==="climate")?[this.climateScale()]:[]),
        el("div","grid",
          this.option("nightDim","Night dimming",false,"toggle"),
          this.option("nightStart","Dim from",1380,"time"),this.option("nightEnd","Dim until",420,"time"),
          this.option("nightBrightness","Night brightness (%)",0),
          field("Test mode",select([["off","Off"],["on","On"]],p.options?.live===false?"on":"off",v=>{
            (p.options??={}).live=v==="off";
            this.edit();
          }))),
        el("p","muted hint","With Test mode on, you can browse menus and see live readings. The dial won't send device, scene or computer commands. Local settings still work."),
        this.wifiEditor());
    }
    surface() { return this.draft.theme === "black" ? "#101010" : "#000"; }
    greyBackground(){
      const value=this.draft.options?.greyLevel;
      const tone=value==null?16:Math.round(value*255/100);
      return "rgb("+[tone,tone,tone].join(",")+")";
    }
    background(accent) {
      if (this.draft.theme === "black") return "#000";
      if (this.draft.theme === "grey") return this.greyBackground();
      const darkness = this.draft.options?.fieldBlack ?? this.hw.darkness ?? 50;
      const grey_mix = this.draft.options?.fieldGrey ?? this.hw.grey_mix ?? 50;
      const rgb = accent.slice(1).match(/../g).map(s => parseInt(s, 16));
      const low = Math.min(...rgb);
      const shade = Math.floor(Math.max(0, Math.min(low-64,48)) * Math.min(Math.max(...rgb)-low,96)/120);
      const channels = rgb.map(n => Math.round(((100-grey_mix)*Math.max(0,Math.round(n*(100-darkness)/100)-shade)+37*grey_mix)/100));
      return "rgb(" + channels.join(",") + ")";
    }
    lightsAvailable() {
      return this.selected?.type === "lights" && this.selected?.enabled && !!this.selected.items.length;
    }
    // The dashboard uses the browser's own font. Measure every choice in it
    // once per preview so cycling through names never changes the type size.
    lightLabel(core, name) {
      const {side, compact} = this.hw;
      const diameter = parseFloat(core.style.width)*side/100;
      const scale = compact ? side/480 : Math.min((side/480+diameter/264)/2, .30*diameter/72);
      const size = n => compact ? Math.round(n*scale) : 2*Math.round(n*scale/2);
      const width = Math.round(compact ? 388*side/480 : 214*diameter/264);
      const ctx = document.createElement("canvas").getContext("2d");
      ctx.font = "600 100px " + getComputedStyle(this).fontFamily;
      const preferred = size(compact ? 92 : 72);
      const fit = width*100/ctx.measureText("All Off").width;
      const px = fit >= preferred ? preferred : 2*Math.floor(fit/2);
      core.style.fontSize = 100*px/side + "cqw";
      const text = el("span", "choice-label", name);
      text.style.maxWidth = 100*width/side + "cqw";
      core.append(text);
      if(this.draft.animations!==false && !matchMedia("(prefers-reduced-motion: reduce)").matches){
        requestAnimationFrame(()=>{
          if(!text.isConnected || text.scrollWidth<=text.clientWidth)return;
          const travel=text.scrollWidth-text.clientWidth;
          const duration=travel*5000/(text.closest(".face").clientWidth||side);
          const span=el("span","",name);
          span.style.display="inline-block";
          text.replaceChildren(span);
          text.style.textOverflow="clip";
          span.animate([{transform:"translateX(0)"},{transform:"translateX(-"+travel+"px)"}],
            {delay:850,duration,fill:"forwards"}).finished.then(()=>{
              setTimeout(()=>{text.textContent=name;text.style.textOverflow="ellipsis";},850);
            });
        });
      }
    }
    // The dial supplies fixed main ring dimensions. Only Lights fits by item count.
    fitRing(core, count, lights = false) {
      const {side} = this.hw;
      // Keep older devices that only reported resolution editable.
      const mainRadius = this.hw.radius ?? Math.round(side*.19/2);
      const mainOrbit = this.hw.orbit ?? side/2-mainRadius-Math.round(side/60);
      const dense = lights && count > this.hw.max_buttons;
      const step = this.hw.minimum_button_mm ? .5 : 1;
      const preferred = dense ? step*Math.round(side/(12*step)) : mainRadius;
      const snap = n => Math.sign(n)*Math.round(Math.abs(n));
      for (let radius = preferred; radius >= (dense ? 1 : preferred); radius -= step) {
        const gap = Math.round(radius*2*.10);
        const start = dense ? side/2-radius-gap : mainOrbit;
        const end = dense ? Math.max(start,side/2-radius-Math.round(radius*2*.07)) : start;
        for (let orbit = start; orbit <= end; orbit++) {
          const points = Array.from({length:count}, (_,i) => {
            const a = 2*Math.PI*(lights ? i+1 : i)/count;
            const sign = lights ? -1 : 1;
            return [sign*snap(orbit*Math.sin(a)), -sign*snap(orbit*Math.cos(a))];
          });
          const edge = side/2-orbit-radius;
          const fits = points.every(([x,y],i) => {
            const [a,b] = points[(i+1)%count];
            return Math.hypot(x-a,y-b) >= 2*radius+edge;
          });
          if (fits || !dense) {
            if (!this.hw.compact) core.style.width = core.style.height = 200*(2*orbit-side/2)/side + "%";
            return {points, radius};
          }
        }
      }
      throw Error("The dial cannot fit this ring.");
    }
    lightsPreview() {
      const items = this.selected.items;
      const count = items.length + 2;
      const touchOnly = !this.hw.press_button;
      const face = el("div", "face");
      face.setAttribute("role", "img");
      face.setAttribute("aria-label", "Lights ring — " + items.map(item => item.name).concat("All Off", "Back").join(", "));
      const neutral = "#a8a8a8", yellow = this.selected.color||screens.lights.color;
      const isLit = item => this.h.states[item.entity]?.state === "on";
      const focus = count - 1;
      const color = i => (i === count - 1 ? false : i === count - 2 ? items.some(isLit) : isLit(items[i])) ? items[i]?.color||yellow : neutral;
      const core = el("div", "core");
      const ring = this.hw.compact ? null : this.fitRing(core, count, true);
      this.separateLights = !ring || 2*ring.radius*this.hw.display_inches*25.4+1e-9 < this.hw.minimum_button_mm*this.hw.side;
      if (this.separateLights) {
        const j = this.lightIndex = Math.min(this.lightIndex || 0, count - 1);
        const back = j === count - 1, all = j === count - 2;
        const name = back ? "Back" : all ? "All Off" : items[j].name || "Light";
        const on = items.filter(isLit).length;
        const hint = back ? "" : all ? on + (on === 1 ? " Light On" : " Lights On") :
          isLit(items[j]) ? "Tap to turn off" : "Tap to turn on";
        face.classList.add("separate");
        face.setAttribute("aria-label", "Light preview " + (j + 1) + " of " + count + " — " + name);
        face.style.background = color(j);
        const core = el("div", "core");
        core.style.background = this.surface();
        core.style.width = core.style.height = "97%";
        this.lightLabel(core, name);
        if (!back) {
          const title = el("small", "", "Lights");
          title.style.color = color(j);
          core.append(title, el("small", "", hint));
        }
        face.append(core);
        for (let i=0; i<count; ++i) {
          const a = (i-(count-1)/2) * Math.min(10,96/(count-1)) * Math.PI/180;
          const dot = el("span", "dot");
          const path = 100*(this.hw.disk - Math.round(this.hw.side*.05))/this.hw.side;
          dot.style.width = dot.style.height = i === j ? "3.33%" : "1.67%";
          dot.style.left = 50 + path*Math.sin(a) + "%";
          dot.style.top = 50 - path*Math.cos(a) + "%";
          if (i === j) dot.style.background = "white";
          face.append(dot);
        }
        return face;
      }
      core.style.background = this.surface();
      core.style.border = "1.2cqw solid " + color(focus);
      core.style.backgroundClip = "padding-box";
      face.style.background = this.draft.theme==="black"?"#000":this.draft.theme==="grey"?this.greyBackground():"#101010";
      face.append(core);
      const side = this.hw.side;
      const {points, radius} = ring;
      const iconPixels = ratio => this.hw.minimum_button_mm ? Math.round(2*radius*ratio) : 2*Math.round(radius*ratio);
      this.lightLabel(core, "Back");
      for (let i = 0; i < count; i++) {
        const item = items[i];
        const key = item?.mdi || (item?.icon === "lamp" ? "lights" : item?.icon) || (i === count - 2 ? "power" : "back");
        const tile = el("div", "tile", icon(key));
        if (item) {
          tile.classList.add("mini");
          const label=el("span","",item.shortName||item.name||"Light");
          const labelSize=this.hw.minimum_button_mm ? Math.round(2*radius*17/80) : Math.ceil(side/this.hw.display_inches*24/326);
          const offset=Math.round(2*radius*15/80);
          const bottom=offset+Math.ceil(labelSize*.5);
          const icon=tile.firstChild;
          const iconSize=iconPixels(34/80);
          icon.style.width=icon.style.height=100*iconSize/side+"cqw";
          icon.style.top="calc(50% - "+100*Math.round(2*radius*12/80)/side+"cqw)";
          label.style.top="calc(50% + "+100*offset/side+"cqw)";
          const inner=radius-Math.round(side*2/480);
          const chord=2*Math.floor(Math.sqrt(Math.max(0,inner*inner-bottom*bottom)));
          label.style.fontSize=100*labelSize/side+"cqw";
          label.style.maxWidth=100*chord/side+"cqw";
          tile.append(label);
          tile.title = item.name;
        }else{
          tile.firstChild.style.width=100*iconPixels(44/80)/side+"cqw";
        }
        tile.style.left = 50 + 100*points[i][0]/side + "%";
        tile.style.top = 50 + 100*points[i][1]/side + "%";
        tile.style.height = tile.style.width = 200*radius/side + "%";
        tile.style.background = i === focus ? color(i) : this.surface();
        tile.style.color = i === focus ? contrast(color(i)) : color(i);
        face.append(tile);
      }
      return face;
    }
    screenIcon(type) {
      if(type==="home"){
        const value=this.draft.options?.homeIcon;
        return value?.mdi||value||"home";
      }
      const m=this.draft.modules.find(m=>this.key(m)===type);
      if(m?.type==="routines")return "morning";
      if(m?.type!=="climate")return m?.type||type;
      if(m.mdi)return m.mdi;
      if(m.icon)return m.icon;

      const units = m.items;
      if(m.group==="AC")return "ac";
      if(units.some(it=>it.icon==="fire"))return "fire";
      if(m.group==="Heating")return "radiator";
      return units?.[0]?.mdi || units?.[0]?.icon || screens.climate.icons[0];
    }
    gatePreview(){
      const face=el("div","face");
      const {side,press_button}=this.hw;
      const radius=this.hw.radius??Math.round(side*.095),orbit=this.hw.orbit??Math.round(side*.38);
      const color=this.selected.color||screens.gate.color;
      const role=key=>this.selected.items.find(i=>i.icon===key);
      const name=key=>{
        const id=role(key)?.entity;
        return this.h.states[id]?.attributes?.friendly_name || id || "Unassigned";
      };
      face.style.background=this.background(color);
      face.setAttribute("role","img");
      face.setAttribute("aria-label","Gate preview — "+[name("door"),"Back",name("gate")].join(", "));
      face.append(el("div","caption",this.selected.address||name("snapshot")));
      const center=el("div","readout",icon("cameras"));
      center.firstChild.style.cssText="width:13cqw;margin:auto;color:"+color;
      center.append(el("small","","Snapshot"));
      face.append(center);
      const span=radius+side/2-orbit;
      const rise=Math.round(span*span/(2*orbit));
      const dx=Math.ceil(Math.sqrt(span*span-rise*rise));
      ["door","back","gate-open"].forEach((key,i)=>{
        const tile=el("div","tile",icon(key));
        const focused=i===1 && press_button;
        tile.style.width=tile.style.height=200*radius/side+"%";
        tile.style.left=50+100*(i-1)*dx/side+"%";
        tile.style.top=50+100*(orbit-(i===1?0:rise))/side+"%";
        tile.style.background=focused?color:this.surface();
        tile.style.color=focused?contrast(color):color;
        tile.firstChild.style.width=100*(this.hw.icon_px??radius*1.2)/side+"cqw";
        tile.title=i===1?"Back":name(i===0?"door":"gate");
        face.append(tile);
      });
      return face;
    }
    layoutPreview() {
      if(this.selected?.type==="gate" && this.selected.enabled)return this.gatePreview();
      if (this.showLights && this.lightsAvailable()) return this.lightsPreview();
      const p = this.draft;
      const list = ["home",...this.ringRows().map(m=>m?this.key(m):"display")];
      // Theme preview has its own local focus. Never change the edited
      // module or write the sample selection to a dial.
      const sampling=this.page==="display" && p.theme==="color" && this.hw.theme_tuning;
      const current = sampling ? (list.includes(this.sampleShortcut)?this.sampleShortcut:"home") :
                        list.includes(this.page) ? this.page : "home";
      const face = el("div", "face");
      face.setAttribute("role",sampling?"group":"img");
      const title = key => {
        if(key==="home")return "Home";
        if(key==="display")return "Settings";
        const m=p.modules.find(m=>this.key(m)===key);
        if(m.label || m.group)return m.label || m.group;
        if(m.type==="climate" && m.items.every(i=>i.icon==="radiator"))return "Heating";
        return this.title(m);
      };
      face.setAttribute("aria-label", "Ring order — " + list.map(title).join(", "));
      const color = id => {
        const m=p.modules.find(x=>this.key(x)===id);
        if(m)return m.color||(m.type==="lights" && m.items.length===1 && m.items[0].color)||this.defaultColor(m);
        if(id==="home")return p.options?.homeColor||"#e13e4c";
        if(id==="display")return p.options?.settingsColor||"#a8a8a8";
        return "#a8a8a8";
      };
      const label=title(current);
      face.style.background = this.background(color(current));
      const disk = el("div", this.hw.compact ? "shortcut-name" : "core", label);
      if(this.visual && this.selected?.type==="climate" && this.selected.enabled && !this.hw.compact){
        const units=this.selected.items;
        const active=units[Math.min(this.unitIndex||0,units.length-1)];
        if(active){
          const state=this.h.states[active.entity];
          const summary=units.length===1?state?.state||"Unavailable":label+" · "+units.length;
          disk.replaceChildren(el("div","readout",active.name||label,el("small","",summary)));
        }
      }
      if (current==="weather" && !this.hw.compact) disk.prepend(el("span","condition"));
      if (this.hw.compact) face.classList.add("separate");
      else disk.style.background = this.surface();
      face.append(disk);
      const {side} = this.hw;
      const {points, radius} = this.fitRing(disk, list.length);
      if (this.hw.compact) {
        const size = Math.round(side/10);
        disk.style.width = 100*Math.min(Math.round(side*.425),2*(-points[0][1]-radius-1))/side + "cqw";
        disk.style.fontSize = 100*size/side + "cqw";
      }
      list.forEach((key, i) => {
        const name=this.screenIcon(key);
        const weatherTile=key==="weather" && name==="weather" && color(key)===screens.weather.color;
        const symbol=icon(name,weatherTile && key!==current);
        if(weatherTile && key===current)symbol.prepend(icon("weather-cloud-fill").firstElementChild);
        const box = this.screenIcon(key)==="home" ? this.hw.home_icon_px : this.hw.icon_px;
        if (box) symbol.style.width = 100*box/side + "cqw";
        const tile = el(sampling?"button":"div", "tile", symbol);
        if(sampling){
          tile.type="button";
          tile.setAttribute("aria-pressed",String(current===key));
          tile.setAttribute("aria-label","Preview "+title(key)+" color");
          tile.title=title(key);
          tile.onclick=()=>{
            this.sampleShortcut=key;
            const next=this.layoutPreview();
            face.replaceWith(next);
            next.querySelector('[aria-pressed="true"]')?.focus({preventScroll:true});
          };
        }
        tile.style.width = tile.style.height = 200*radius/side + "%";
        tile.style.left = 50 + 100*points[i][0]/side + "%";
        tile.style.top = 50 + 100*points[i][1]/side + "%";
        tile.style.background = key === current ? color(key) : this.surface();
        tile.style.color = key === current ? contrast(color(key)) : color(key);
        face.append(tile);
      });
      return face;
    }
    side() {
      const nav = el("nav");
      nav.setAttribute("aria-label", "Edit screens");
      const tab = (type, name, status, module) => {
        const btn = button(name, () => { this.page = type; this.unitIndex=0;this.showLights = !!this.visual && this.lightsAvailable(); this.render(); }, this.screenIcon(type));
        btn.setAttribute("aria-pressed", String(this.page === type));
        if (status) btn.append(el("span", "muted", status));
        if(!this.visual){nav.append(btn);return;}
        const box=el("input");
        box.type="checkbox";
        box.checked=module?module.enabled:true;
        box.disabled=!module;
        box.setAttribute("aria-label","Show "+name+" on dial");
        box.onchange=()=>{
          module.enabled=box.checked;
          this.page=type;
          this.showLights=false;
          this.unitIndex=0;
          this.edit();
        };
        nav.append(el("div","shortcut-row",box,btn));
      };
      const aside = el("aside", "", this.layoutPreview());
      if(this.page==="display" && this.draft.theme==="color" && this.hw.theme_tuning)
        aside.append(el("div","preview-label","Tap a shortcut above to preview its background."));
      if(this.visual && this.selected?.type==="climate" && this.selected.items.length>1){
        const units=this.selected.items;
        this.unitIndex=Math.min(this.unitIndex||0,units.length-1);
        const move=dir=>{this.unitIndex=((this.unitIndex||0)+dir+units.length)%units.length;this.render();};
        aside.append(el("div","paging",button("Previous unit",()=>move(-1),"up","",true),
          el("span","muted",String((this.unitIndex||0)+1)+" / "+units.length),
          button("Next unit",()=>move(1),"down","",true)));
      }
      if(this.selected?.type==="gate" && this.selected.enabled){
        const details=el("div","preview-label");
        for(const role of ["door","gate"]){
          const id=this.selected.items.find(i=>i.icon===role)?.entity;
          details.append(el("span","",(role==="door"?"Door":"Gate")+" · "+(this.h.states[id]?.attributes?.friendly_name || id || "Unassigned")));
        }
        aside.append(details);
      }
      if (this.separateLights && this.showLights && this.lightsAvailable()) {
        const turn = delta => {
          const b = button(delta < 0 ? "Previous choice" : "Next choice", () => {
            this.lightIndex += delta;
            this.render();
          }, delta < 0 ? "up" : "down", "", true);
          b.disabled = delta < 0 ? !this.lightIndex : this.lightIndex === this.selected.items.length+1;
          return b;
        };
        aside.append(el("div", "paging", turn(-1),button("Press · Back", () => {
          this.showLights = false;
          this.render();
        }),turn(1)));
      } else if (this.lightsAvailable()) {
        aside.append(button(this.showLights ? "Preview home ring" : "Preview lights", () => {
          this.lightIndex = 0;
          this.showLights = !this.showLights;
          this.render();
        }, "", "preview"));
      }
      aside.append(nav);
      const modules = this.draft.modules;
      tab("home","Home","Clock");
      const rows=this.ringRows();
      const show=m=>tab(this.key(m),this.title(m),m.enabled?(m.type==="cameras"?m.items.length+" / "+this.itemLimit(m):String(m.items.length)):"Hidden",m);
      for(const m of rows){
        if(m)show(m);
        else tab("display",this.visual?"Settings":"Display",this.visual?"Always":"");
      }
      for(const m of modules)if(!rows.includes(m))show(m);
      const missing = Object.keys(screens).filter(k => k!=="mac" || this.hw.mac_supported===true).filter(k => k!=="cameras" || this.hw.camera_supported!==false).filter(k => ["climate","lights","scenes"].includes(k) || !modules.some(m => m.type === k));
      if (missing.length) {
        const entries=missing.flatMap(k=>k==="climate"?
          [["ac-group","AC"],["heat-group","Heating"],[k,screens[k].title]]:[[k,screens[k].title]]);
        const s = select(entries, missing[0], () => {});
        s.setAttribute("aria-label", "New screen");
        const add = button("Add screen", () => {
          const preset={"ac-group":"AC","heat-group":"Heating"}[s.value];
          const m={type:preset?"climate":s.value,enabled:!preset,items:[]};
          if(preset)m.group=m.label=preset;
          if(m.type==="mac")m.items.push({name:"Computer",entity:"local.mac",icon:"mac"});
          if(m.type==="desk")m.items.push({name:"Desk",entity:"local.desk",icon:"desk"});
          if(["gate","routines"].includes(m.type))m.items=screens[m.type].icons.filter(icon=>icon!=="call_guard").map(icon=>({name:icon,entity:"",icon}));
          modules.push(m);
          this.page=this.key(m);
          this.showLights = false;
          this.edit();
        }, "add");
        add.replaceChildren(icon("add"), "Add");
        aside.append(el("div", "new", el("span", "muted", "New screen"), s, add));
      }
      return aside;
    }
    checkDraft(){
      check(this.draft,this.hw.max_buttons,true,this.hw.mac_supported,this.hw.camera_supported);
      if(this.draft.options?.controlSeconds!==undefined && !this.hw.control_timeout)
        throw Error("Choose the default control timeout under Display to use this firmware.");
    }
    footer() {
      const footer = this.shadowRoot.querySelector("footer");
      if (!footer) return;
      const dirty = this.dirty;
      let problem = "";
      if (dirty) {
        try { this.checkDraft(); }
        catch (e) { problem = e.message; }
      }
      const text = problem && this.message?.startsWith("Imported locally") ? this.message+" "+problem : problem || this.message || (dirty ? (this.store?"Save this layout in Home Assistant.":"Saving restarts this dial.") : "No pending changes.");
      const status = el("p", this.failed || problem ? "error" : "", text);
      status.setAttribute("role", "status");
      const reload = button("Reload", () => this.load(), "reload");
      reload.disabled = this.busy;
      footer.replaceChildren(status, reload);
      if (this.draft) {
        const save = button(this.store?"Save layout":"Save & restart", () => this.save(), "", "primary");
        save.disabled = !dirty || this.busy || !!problem;
        footer.append(save);
      }
    }
    render() {
      const heading = el("div", "", el("h1", "", this.titleText));
      const board = this.hw?.title || this.board;
      heading.append(el("p", "muted", this.store?"Saved in Home Assistant · Current firmware uses the Live controls tab":(this.board ? board + " · " : "") + this.actionPrefix));
      if(this.devices.length>1){
        const picker=select(this.devices.map(d=>[d.prefix,d.title||d.prefix]),this.actionPrefix,value=>{
          if(this.dirty && !confirm("Discard unsaved edits and switch dials?")){
            picker.value=this.actionPrefix;
            return;
          }
          this.selectDial(this.devices.find(d=>d.prefix===value));
        });
        picker.disabled=this.busy;
        heading.append(field("Dial",picker));
      }
      const main = el("main", "", el("header", "", heading));
      if (this.draft) {
        const notice=el("div","dial-permission");
        notice.hidden=true;
        main.append(notice);
        const actions = el("div", "actions", button("Export", () => this.download(), "export"),
          button("Import", () => this.importFile(), "import"));
        actions.inert = this.busy;
        main.firstChild.append(actions);
        const editor=this.page==="home"?this.homeEditor():
          this.selected?this.moduleEditor(this.selected):this.displayEditor();
        if(this.hw.profile_recovery)
          main.append(el("p","note","Saved settings could not be loaded. Import a known good profile before saving. Saving replaces the stored profile."));
        const hidden=this.draft.modules.filter(m=>this.unsupported(m)).map(m=>this.title(m));
        const excess=this.ringRows().length+1-this.hw.max_buttons;
        if(hidden.length || excess>0){
          const review=el("aside","note");
          if(hidden.length)review.append(el("p","","Unavailable on this dial — "+hidden.join(", ")+". Assignments are kept."));
          if(excess>0)review.append(el("p","","Choose "+excess+" more "+(excess===1?"shortcut":"shortcuts")+" to hide before saving."));
          main.append(review);
        }
        const workspace = el("div", "workspace", this.side(), editor);
        workspace.inert = this.busy;
        main.append(workspace);
      }
      main.append(el("footer"));
      this.shadowRoot.replaceChildren(el("style", "", css), main);
      this.footer();
      this.renderPermission();
      this.refreshStatuses();
      this.refreshClockStatus();
    }
  }
  // A read-only projection for settings editors that use a different transport.
  // The preview receives draft data only. It never reads or saves a profile.
  class DialPreview extends UnifiedDial {
    set model({hw,modules,active,states,theme="color",title,subtitle,reading,clock=false}){
      this.hw=hw;
      this.h={states};
      this.draft={theme,modules};
      this.page=active;
      this.showLights=active==="lights";
      const face=this.layoutPreview();
      if(clock){
        face.replaceChildren(el("div","readout",el("strong","",reading),el("small","",title)));
        face.style.background="#000";
        face.setAttribute("aria-label","Clock preview");
      }
      const disk=face.querySelector(".core");
      if(disk && reading){
        disk.replaceChildren(el("div","readout",el("strong","",reading),el("small","",title)));
      }
      this.shadowRoot.replaceChildren(el("style","",css),face,el("div","preview-label",title,el("span","",subtitle||"")));
    }
    set hass(_) {}
    setConfig() {}
  }
  customElements.define("unified-dial-preview",DialPreview);
  customElements.define(TAG, UnifiedDial);
  window.customCards = window.customCards || [];
  window.customCards.push({ type: TAG, name: "Universal Dial", description: "Choose screens, entities and their order on a round ESPHome dial." });
})();

/* Universal Dial redistribution notices
Icon paths adapted and centered by Unified Dial contributors. Includes modified
Pictogrammers glyphs and Lucide air-vent. See the individual terms below.

MIT License

Copyright (c) 2026 Unified Dial contributors

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.

Pictogrammers Free License


This icon collection is released as free, open source, and GPL friendly by
the [Pictogrammers](http://pictogrammers.com/) icon group. You may use it
for commercial projects, open source projects, or anything really.

# Icons: Apache 2.0 (https://www.apache.org/licenses/LICENSE-2.0)
Some of the icons are redistributed under the Apache 2.0 license. All other
icons are either redistributed under their respective licenses or are
distributed under the Apache 2.0 license.

# Fonts: Apache 2.0 (https://www.apache.org/licenses/LICENSE-2.0)
All web and desktop fonts are distributed under the Apache 2.0 license. Web
and desktop fonts contain some icons that are redistributed under the Apache
2.0 license. All other icons are either redistributed under their respective
licenses or are distributed under the Apache 2.0 license.

# Code: MIT (https://opensource.org/licenses/MIT)
The MIT license applies to all non-font and non-icon files.

Apache License
                           Version 2.0, January 2004
                        http://www.apache.org/licenses/

   TERMS AND CONDITIONS FOR USE, REPRODUCTION, AND DISTRIBUTION

   1. Definitions.

      "License" shall mean the terms and conditions for use, reproduction,
      and distribution as defined by Sections 1 through 9 of this document.

      "Licensor" shall mean the copyright owner or entity authorized by
      the copyright owner that is granting the License.

      "Legal Entity" shall mean the union of the acting entity and all
      other entities that control, are controlled by, or are under common
      control with that entity. For the purposes of this definition,
      "control" means (i) the power, direct or indirect, to cause the
      direction or management of such entity, whether by contract or
      otherwise, or (ii) ownership of fifty percent (50%) or more of the
      outstanding shares, or (iii) beneficial ownership of such entity.

      "You" (or "Your") shall mean an individual or Legal Entity
      exercising permissions granted by this License.

      "Source" form shall mean the preferred form for making modifications,
      including but not limited to software source code, documentation
      source, and configuration files.

      "Object" form shall mean any form resulting from mechanical
      transformation or translation of a Source form, including but
      not limited to compiled object code, generated documentation,
      and conversions to other media types.

      "Work" shall mean the work of authorship, whether in Source or
      Object form, made available under the License, as indicated by a
      copyright notice that is included in or attached to the work
      (an example is provided in the Appendix below).

      "Derivative Works" shall mean any work, whether in Source or Object
      form, that is based on (or derived from) the Work and for which the
      editorial revisions, annotations, elaborations, or other modifications
      represent, as a whole, an original work of authorship. For the purposes
      of this License, Derivative Works shall not include works that remain
      separable from, or merely link (or bind by name) to the interfaces of,
      the Work and Derivative Works thereof.

      "Contribution" shall mean any work of authorship, including
      the original version of the Work and any modifications or additions
      to that Work or Derivative Works thereof, that is intentionally
      submitted to Licensor for inclusion in the Work by the copyright owner
      or by an individual or Legal Entity authorized to submit on behalf of
      the copyright owner. For the purposes of this definition, "submitted"
      means any form of electronic, verbal, or written communication sent
      to the Licensor or its representatives, including but not limited to
      communication on electronic mailing lists, source code control systems,
      and issue tracking systems that are managed by, or on behalf of, the
      Licensor for the purpose of discussing and improving the Work, but
      excluding communication that is conspicuously marked or otherwise
      designated in writing by the copyright owner as "Not a Contribution."

      "Contributor" shall mean Licensor and any individual or Legal Entity
      on behalf of whom a Contribution has been received by Licensor and
      subsequently incorporated within the Work.

   2. Grant of Copyright License. Subject to the terms and conditions of
      this License, each Contributor hereby grants to You a perpetual,
      worldwide, non-exclusive, no-charge, royalty-free, irrevocable
      copyright license to reproduce, prepare Derivative Works of,
      publicly display, publicly perform, sublicense, and distribute the
      Work and such Derivative Works in Source or Object form.

   3. Grant of Patent License. Subject to the terms and conditions of
      this License, each Contributor hereby grants to You a perpetual,
      worldwide, non-exclusive, no-charge, royalty-free, irrevocable
      (except as stated in this section) patent license to make, have made,
      use, offer to sell, sell, import, and otherwise transfer the Work,
      where such license applies only to those patent claims licensable
      by such Contributor that are necessarily infringed by their
      Contribution(s) alone or by combination of their Contribution(s)
      with the Work to which such Contribution(s) was submitted. If You
      institute patent litigation against any entity (including a
      cross-claim or counterclaim in a lawsuit) alleging that the Work
      or a Contribution incorporated within the Work constitutes direct
      or contributory patent infringement, then any patent licenses
      granted to You under this License for that Work shall terminate
      as of the date such litigation is filed.

   4. Redistribution. You may reproduce and distribute copies of the
      Work or Derivative Works thereof in any medium, with or without
      modifications, and in Source or Object form, provided that You
      meet the following conditions:

      (a) You must give any other recipients of the Work or
          Derivative Works a copy of this License; and

      (b) You must cause any modified files to carry prominent notices
          stating that You changed the files; and

      (c) You must retain, in the Source form of any Derivative Works
          that You distribute, all copyright, patent, trademark, and
          attribution notices from the Source form of the Work,
          excluding those notices that do not pertain to any part of
          the Derivative Works; and

      (d) If the Work includes a "NOTICE" text file as part of its
          distribution, then any Derivative Works that You distribute must
          include a readable copy of the attribution notices contained
          within such NOTICE file, excluding those notices that do not
          pertain to any part of the Derivative Works, in at least one
          of the following places: within a NOTICE text file distributed
          as part of the Derivative Works; within the Source form or
          documentation, if provided along with the Derivative Works; or,
          within a display generated by the Derivative Works, if and
          wherever such third-party notices normally appear. The contents
          of the NOTICE file are for informational purposes only and
          do not modify the License. You may add Your own attribution
          notices within Derivative Works that You distribute, alongside
          or as an addendum to the NOTICE text from the Work, provided
          that such additional attribution notices cannot be construed
          as modifying the License.

      You may add Your own copyright statement to Your modifications and
      may provide additional or different license terms and conditions
      for use, reproduction, or distribution of Your modifications, or
      for any such Derivative Works as a whole, provided Your use,
      reproduction, and distribution of the Work otherwise complies with
      the conditions stated in this License.

   5. Submission of Contributions. Unless You explicitly state otherwise,
      any Contribution intentionally submitted for inclusion in the Work
      by You to the Licensor shall be under the terms and conditions of
      this License, without any additional terms or conditions.
      Notwithstanding the above, nothing herein shall supersede or modify
      the terms of any separate license agreement you may have executed
      with Licensor regarding such Contributions.

   6. Trademarks. This License does not grant permission to use the trade
      names, trademarks, service marks, or product names of the Licensor,
      except as required for reasonable and customary use in describing the
      origin of the Work and reproducing the content of the NOTICE file.

   7. Disclaimer of Warranty. Unless required by applicable law or
      agreed to in writing, Licensor provides the Work (and each
      Contributor provides its Contributions) on an "AS IS" BASIS,
      WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or
      implied, including, without limitation, any warranties or conditions
      of TITLE, NON-INFRINGEMENT, MERCHANTABILITY, or FITNESS FOR A
      PARTICULAR PURPOSE. You are solely responsible for determining the
      appropriateness of using or redistributing the Work and assume any
      risks associated with Your exercise of permissions under this License.

   8. Limitation of Liability. In no event and under no legal theory,
      whether in tort (including negligence), contract, or otherwise,
      unless required by applicable law (such as deliberate and grossly
      negligent acts) or agreed to in writing, shall any Contributor be
      liable to You for damages, including any direct, indirect, special,
      incidental, or consequential damages of any character arising as a
      result of this License or out of the use or inability to use the
      Work (including but not limited to damages for loss of goodwill,
      work stoppage, computer failure or malfunction, or any and all
      other commercial damages or losses), even if such Contributor
      has been advised of the possibility of such damages.

   9. Accepting Warranty or Additional Liability. While redistributing
      the Work or Derivative Works thereof, You may choose to offer,
      and charge a fee for, acceptance of support, warranty, indemnity,
      or other liability obligations and/or rights consistent with this
      License. However, in accepting such obligations, You may act only
      on Your own behalf and on Your sole responsibility, not on behalf
      of any other Contributor, and only if You agree to indemnify,
      defend, and hold each Contributor harmless for any liability
      incurred by, or claims asserted against, such Contributor by reason
      of your accepting any such warranty or additional liability.

   END OF TERMS AND CONDITIONS

ISC License

Copyright (c) 2026 Lucide Icons and Contributors

Permission to use, copy, modify, and/or distribute this software for any
purpose with or without fee is hereby granted, provided that the above
copyright notice and this permission notice appear in all copies.

THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.

---

The following Lucide icons are derived from the Feather project:

airplay, alert-circle, alert-octagon, alert-triangle, aperture, arrow-down-circle, arrow-down-left, arrow-down-right, arrow-down, arrow-left-circle, arrow-left, arrow-right-circle, arrow-right, arrow-up-circle, arrow-up-left, arrow-up-right, arrow-up, at-sign, calendar, cast, check, chevron-down, chevron-left, chevron-right, chevron-up, chevrons-down, chevrons-left, chevrons-right, chevrons-up, circle, clipboard, clock, code, columns, command, compass, corner-down-left, corner-down-right, corner-left-down, corner-left-up, corner-right-down, corner-right-up, corner-up-left, corner-up-right, crosshair, database, divide-circle, divide-square, dollar-sign, download, external-link, feather, frown, hash, headphones, help-circle, info, italic, key, layout, life-buoy, link-2, link, loader, lock, log-in, log-out, maximize, meh, minimize, minimize-2, minus-circle, minus-square, minus, monitor, moon, more-horizontal, more-vertical, move, music, navigation-2, navigation, octagon, pause-circle, percent, plus-circle, plus-square, plus, power, radio, rss, search, server, share, shopping-bag, sidebar, smartphone, smile, square, table-2, tablet, target, terminal, trash-2, trash, triangle, tv, type, upload, x-circle, x-octagon, x-square, x, zoom-in, zoom-out

The MIT License (MIT) (for the icons listed above)

Copyright (c) 2013-present Cole Bemis

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/
