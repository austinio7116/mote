/* GENERATED from levels/levels.txt by design/check.c: every level solved with the game's rules. */
#ifndef LEVELS_H
#define LEVELS_H
typedef struct { const char *name, *text, *way, *pearlway; uint8_t skin, noflash; const char *map; } LevelDef;
static const LevelDef LEVELS[] = {
    { "FIRST COAT", "EELS WATCH IN A STRAIGHT LINE. PRESS A TO WEAR THE GROUND YOU ARE ON.", "rrArrrr", "ruurrllddrArrrr", 0, 1,
      "#########  #########"
      "###...###  ###--*###"
      "###.#.###  ###-#-###"
      "##..ww..D  ##@-----D"
      "#####w###  #####-###"
      "#####w###  #####^###"
      "#########  #########"
      "#########  #########" },
    { "CHANGING ROOM", "ONE COAT AT A TIME. LB TAKES A TURN BACK, AS OFTEN AS YOU LIKE.", "llAlluArurrru", "llAlluAruuluArldArdrrru", 1, 1,
      "#########  #########"
      "##..#####  ##-*#####"
      "##ww##D##  ##--##D##"
      "###wwww##  ###----##"
      "##ww#####  ##--#####"
      "##...ww##  ##----@##"
      "###..####  ###^-####"
      "#########  #########" },
    { "COAT FOR COAT", "CHANGE WHERE NOBODY IS LOOKING.", "urrdArrdAldldAddArrd", "urrdArrdAldldAddArrAuuAllAddArrd", 2, 1,
      "##ccc####  ##---####"
      "##c#www##  ##@#---##"
      "#####..##  #####--##"
      "####..###  ####--###"
      "###wwcc##  ###--*-##"
      "###ww..##  ###>---##"
      "####cc.##  ####---##"
      "#####cD##  #####^D##" },
    { "THE GALLERY", "", "ruuuruArrddrdrAuuAur", "ruulAuulAdurAddrAuruArrddrdrAuuAur", 0, 1,
      "#########  #########"
      "#########  #########"
      "cw#cccccD  --#--->-D"
      "cw..cccc#  *-----<-#"
      "#w.#cccw#  #--#>---#"
      "##.###cw#  ##-###--#"
      "#..######  #@-######"
      "#########  #########" },
    { "FOUR COATS", "", "rdAurrAuuAuuuAdlluu", "rAuulAudrAdddAurrAuuAuuuAdlluu", 1, 1,
      "####D####  ####D####"
      "####rrr##  ####-v-##"
      "####rrww#  ####----#"
      "###crrww#  ###*---<#"
      "###c.ww##  ###----##"
      "####..cc#  ####---<#"
      "#www.rcc#  #--@----#"
      "#ww#rr###  #--#--###" },
    { "GOOD TIMING", "BARRACUDA SWIM TO AND FRO. HOLD RB TO SEE WHERE THEY LOOK NEXT. PRESS A TO WAIT.", "uldAAruluull", "uldAddllururArAuluull", 0, 1,
      "#########  #########"
      "###Dww###  ###D-d###"
      "#####.###  #####-###"
      "#####..##  #####--##"
      "####ww.##  ####--@##"
      "##wwww###  ##----###"
      "##wwww###  ##-*--###"
      "#########  #########" },
    { "BE THE WALL", "A BARRACUDA THAT BUMPS INTO YOU, UNSEEING, TURNS BACK.", "AuAulAdrdddd", "AuAuudlAdArdAddd", 2, 1,
      "##cc#####  ##--#####"
      "##ccc#w##  ##---#*##"
      "####ccw##  ####---##"
      "#####ww##  #####--##"
      "######c##  ######@##"
      "######c##  ######u##"
      "######c##  ######-##"
      "######D##  ######D##" },
    { "BEHIND ITS BACK", "NOBODY SEES THROUGH A FISH.", "dddrAllAddrArddAuulldd", "dlAlrrddrAllddrArddAuulldd", 1, 1,
      "###ww####  ###-@####"
      "##www####  ##*--####"
      "###ww####  ###--####"
      "###cwcccc  ###u-----"
      "###c###cc  ###-###--"
      "ww#c..###  --#---###"
      "wwww..###  >-----###"
      "###D#ww##  ###D#--##" },
    { "TWO IN A LANE", "", "dAAAAdlululuuruul", "dAdllllrrrululuuruul", 1, 1,
      "##Dw#####  ##D-#####"
      "###w#####  ###-#####"
      "##ww#####  ##--#####"
      "##w###ww#  ##-###--#"
      "##wc#www#  ##--#@--#"
      "###ccc###  ###-l-###"
      "#ccccc###  #*-d--###"
      "#########  #########" },
    { "RUSH HOUR", "", "ruurArdAArAdAldAAAldAddldl", "ruurArdAArAAAArAudldAldAAlAdAddldl", 3, 1,
      "##rww.cc#  ##----*<#"
      "##r#r.cc#  ##-#----#"
      "#rr#rr###  #@-#--###"
      "###ww####  ###-u####"
      "###c#####  ###-#####"
      "###c#####  ###-#####"
      "##cc#####  ##-d#####"
      "#Dcc#####  #D--#####" },
    { "OVER HERE", "YOU HAVE LEARNT TO FLASH! PRESS B: WHOEVER IS IN LINE WITH YOU TURNS TO LOOK.", "luAulBrurrdrdd", "luAuuuAuldBrdrrdrdd", 0, 0,
      "#########  #########"
      "##..#####  ##*-#####"
      "##..#####  ##--#####"
      "##ww..###  ##>---###"
      "##ww#..##  ##--#--##"
      "###w##.##  ###-##-##"
      "###..#D##  ###-@#D##"
      "#########  #########" },
    { "BACK TO BACK", "BE DRESSED FOR IT BEFORE YOU FLASH.", "urArBldABurrrdrrru", "urArBldABurrrAdBulAuuudddBrdrrru", 2, 0,
      "#########  #########"
      "###.#####  ###*#####"
      "###.#####  ###-#####"
      "###w#####  ###-#####"
      "c..wc##D#  -----##D#"
      "cwwwcc..#  @-<^----#"
      "#########  #########"
      "#########  #########" },
    { "WHISTLE", "A BARRACUDA THAT TURNS TO LOOK KEEPS SWIMMING THAT WAY.", "BrArBdABrBdAuAlulldddd", "BrArBdABrrArudBdlBlululldddd", 2, 0,
      "#########  #########"
      "#cww##w##  #@--##*##"
      "#c#..ww##  #-#----##"
      "#c##www##  #-##---##"
      "#c####w##  #r####-##"
      "#D####ww#  #D####--#"
      "######ww#  ######--#"
      "#########  #########" },
    { "HAND OVER", "", "BurABulAuAluuuul", "BuBArABdABlllullrrdrruuuAluuuul", 2, 0,
      "###Dw####  ###D-####"
      "####w####  ####-####"
      "####.####  ####-####"
      "####.####  ####-####"
      "####..ww#  ####---<#"
      "#####cw##  #####--##"
      "#www#cw##  #*--#--##"
      "##wwccc##  ##--l@-##" },
    { "THE LONG WATCH", "AN EEL NEVER MOVES. WEAR THE GROUND IT WATCHES AND YOU CAN SWIM RIGHT PAST ITS NOSE.", "lBulAlBArrABuldAldlAlluluuruuluu", "lBulAlBArrABuAruBdldAlldllluluuruuluu", 3, 0,
      "#D#######  #D#######"
      "#r#######  #-#######"
      "#rr######  #--######"
      "##r######  ##-######"
      "#rr#####c  #--#####*"
      "#rr###ccc  #-^###---"
      "#rr##..rr  #--##----"
      "##rrr..rr  ##--l-<-@" },
    { "DINNER BELL", "PARROTFISH NEVER LOOK FOR YOU. THEY EAT CORAL, LEAVE SAND, AND COME TO A FLASH.", "BdAAAuArAluu", "BdAAuArrBruldlluu", 2, 0,
      "#########  #########"
      "#########  #########"
      "##D##..##  ##D##--##"
      "##c.....#  ##Ev----#"
      "##c.....#  ##@--*--#"
      "#ww######  #--######"
      "#########  #########"
      "#########  #########" },
    { "A SANDY TRAIL", "CORAL THAT IS EATEN IS GONE FOR GOOD.", "rBddrBrurBlArAurrur", "rBddrrBrddBlrAuAuuurrur", 1, 0,
      "##..#####  ##--#####"
      "##..#c#.D  ##S-#-#-D"
      "#ww#cc...  #@-#----<"
      "#ww#cc###  #--#--###"
      "##wwccc##  ##-----##"
      "#####cc##  #####--##"
      "####cc###  ####*-###"
      "#########  #########" },
    { "PLEASE TURN ROUND", "", "llddBAdrBdAurBAdrurrur", "llAdBAlrdAdrBdAurBAdrurrur", 0, 0,
      "#....####  #W--@####"
      "#..######  #*-######"
      "##w####.D  ##-####-D"
      "##wwcc...  ##------<"
      "##wwcc###  ##----###"
      "#####cc##  #####--##"
      "######cc#  ######--#"
      "######cc#  ######--#" },
    { "EATEN BARE", "", "drrBlAArAuBAArAluu", "drrBlAArAuBAArrAruABrBdAlllluu", 1, 0,
      "#########  #########"
      "##D######  ##D######"
      "##c.#cc##  ##-v#*-##"
      "w#c.ww.##  @#Wu---##"
      "wcc###..#  ---###--#"
      "######..#  ######--#"
      "######..#  ######--#"
      "#########  #########" },
    { "LAST OF THE CORAL", "", "lllluuBAdBAAuAurrur", "lllluuBAdBAAuAuArBAAluBldrrrur", 1, 0,
      "#########  #########"
      "##cc#.D##  ##--#-D##"
      "##cc...##  ##*---<##"
      "rr..#..w#  -N--#---#"
      "rr#w###w#  --#-###<#"
      "rr#wwwww#  --#----@#"
      "###ww####  ###--####"
      "#########  #########" },
    { "ROLLING STONE", "SWIM AT A BOULDER TO PUSH IT. NOBODY SEES THROUGH STONE.", "drdldlurulllAdlluu", "drdldddddluruuulurulllAdlluu", 3, 0,
      "#D####r##  #D####@##"
      "....rrrrr  >-----o--"
      "....#rrrr  ----#----"
      "#####rr##  #####--##"
      "######w##  ######-##"
      "######w##  ######-##"
      "#####ww##  #####--##"
      "#####ww##  #####*-##" },
    { "MIND THE GAP", "A BOULDER FILLS A TRENCH, AND BECOMES SLATE.", "rdddAruudlAuurrrrrr", "rrArddrddBlluuulurrrrrr", 3, 0,
      "#########  #########"
      "###..#ww#  ###--#--#"
      "rr...~wD#  @------D#"
      "#r....###  #---<-###"
      "#r....###  #-o---###"
      "#..#.####  #--#*####"
      "#....####  #----####"
      "#########  #########" },
    { "ROAD BLOCK", "", "ddllAdBuBrABurBldldlluuurr", "ddllAdBuBrABurBldldllldllurrruuurr", 1, 0,
      "#########  #########"
      "#########  #########"
      "###rrD#w#  ###--D#@#"
      "###r##ww#  ###-##--#"
      "###r#.ww#  ###-#---#"
      "rrrr..###  *--od-###"
      "rrr######  ---######"
      "#########  #########" },
    { "ONE STONE, TWO USES", "", "rAlluuABAAuururrrrddddrd", "rAlluuABAAuAurululrdrrrrrddddrd", 1, 0,
      "..##..###  *-##--###"
      "#......##  #------##"
      "#..###..#  #--###--#"
      "#.####..#  #l####--#"
      "#~####.##  #-####-##"
      "#....#..#  #o-<-#--#"
      "#ww..##D#  #-@--##D#"
      "#########  #########" },
    { "LANDSLIDE", "", "ddrrrrBuBlArAurrur", "ddrrrABruuudBldrAurrur", 1, 0,
      "#########  #########"
      "####c#.D#  ####*#-D#"
      "w##cc...#  @##----<#"
      "w#ccc####  -#---####"
      "rr~cccc##  -o---N-##"
      "rrr#ccc##  ---#---##"
      "rr##cc###  --##--###"
      "#########  #########" },
    { "THE LANTERN", "A LANTERNFISH TURNS A QUARTER EVERY TURN. HOLD RB TO SEE WHERE IT LOOKS NEXT.", "ulAldlBluuruAuuAuul", "uBrrArrBlllAllAldlBluuruAuuAuul", 0, 0,
      "Dw#######  D-#######"
      "#w#######  #-#######"
      "#w#######  #-#######"
      "#.#######  #-#######"
      "#.#######  #-#######"
      "cc#######  --#######"
      "cccc..www  -s------*"
      "ccc#.####  ---#@####" },
    { "CROSSED LIGHTS", "", "uBrrArrrAdrBrArBllAluurrur", "uBrrAuulrddrBrrAdrBrArBllAluurrur", 0, 0,
      "#########  #########"
      "#########  #########"
      "#ww####cD  #*-####-D"
      "##w##rrcc  ##-##---<"
      "..wwwrr#c  ------n#-"
      ".####rrcc  @####----"
      "#########  #########"
      "#########  #########" },
    { "SUPPER BY LAMPLIGHT", "", "urAruAuBdBdrAluAuluu", "urAruAuBddBrrBrrlAllluAuluu", 0, 0,
      "#########  #########"
      "##D######  ##D######"
      "##cc#####  ##Nw#####"
      "##cc#####  ##--#####"
      "###c#####  ###-#####"
      "#.wwwwww#  #------*#"
      "#.#wwww##  #@#----##"
      "#########  #########" },
    { "THE HEAVY WAY", "", "rdrdABuABlABulBrdrAdruurrdrddddl", "rdrdABuABlABulBrdrAdruurrdrAruuudddlddddl", 1, 0,
      "###rr##w#  ###--##*#"
      "###rr##w#  ###--##-#"
      "ww#rrr#w#  @-#---#-#"
      "wwrrrrww#  ---on---#"
      "##..##w##  ##-d##-##"
      "######w##  ######-##"
      "######w##  ######-##"
      "#####Dw##  #####D-##" },
    { "SEPIA", "", "AddBAuABurBdAurrArddldrrrr", "AddBAuABurBdAuBruuudddArArddldrrrr", 0, 0,
      "##r######  ##*######"
      "##r######  ##-######"
      "#~c######  #--######"
      "..cww..##  @-----<##"
      "..#ww#.##  --#s-#-##"
      "ww~ww#.##  ----o#-##"
      "##.www~D#  ##-----D#"
      "##.w#####  ##-N#####" },
    { "BLANK PAGE", "PALE SAND TAKES THE COLOUR OF THE FIRST COAT TO TOUCH IT, AND KEEPS IT.", "uAdllddddllAlBrrAluulllAlBruAuurru", "uAdlllAdurAddddllAlBrrAluulllAlBruAuurru", 0, 0,
      "##.D####w  ##vD####-"
      "#....###w  #----###-"
      "#..##c_..  #--##---@"
      "..w__c_#.  >----*-#-"
      "ccw__#.#_  -----#-#-"
      "###..#.#_  ###>-#-#-"
      "###..__##  ###----##"
      "#####__##  #####--##" },
    { "SECOND COAT", "", "ArBdABAAuAlBrrAllddAlldll", "ArBdABuABlBBrrAllddAlBluAlddl", 0, 0,
      "wwww._rrr  ----@--l-"
      "wwwwrcc#r  -*d---^#-"
      "#_ccc###r  #----###-"
      "D_cccc###  D--^--###"
      "####cc###  ####--###"
      "###cccccc  ###------"
      "####ccccc  ####^----"
      "######ccc  ######---" },
    { "PAINTED SUPPER", "", "uBlArAuulllllAllddlABruurrrAlllddrdddrrdd", "uBlArAuulllllAllddlABruurrrAlllddrdddrrdAurrdlld", 2, 0,
      "wwww_____  v--------"
      "ww###_##c  >-###-##E"
      "r__##_#_c  ---##-#--"
      "r#..#w##c  -#-<#-##@"
      "##.##ww##  ##-##--##"
      "##.__www#  ##----*-#"
      "##.#wwww#  ##-#----#"
      "####Dwwww  ####D^---" },
    { "ROOM TO PUSH", "", "ldldAurrdddldAdBuuuruulAlBruArdddddllllldlulurAuruulll", "ldldAurrddlBddAddluBuururuulAlBruArdddddllllldlulurAuruulll", 2, 0,
      "#.#..##cc  #-#v-##-@"
      "D....#rr_  D----#---"
      "###.#ww#_  ###-#--#-"
      "##..##._w  ##--##v--"
      "#_....._w  #---<----"
      "__cc.....  -----o---"
      "##cc##...  ##--##--^"
      "###c#rr.#  ###-#-*-#" },
    { "FRESH PAINT", "", "rdrABldddAuuuuruululABrAdrddlddABuAuruurrdrdrdddAdr", "rdrABldddAuuuuruululABrAdrddlddABuAuruurrdrdrdrArBluuuuddddlddAdr", 3, 0,
      "._#c###c#  --#-###*#"
      "._ccc##c#  >----##-#"
      "##_#__#c#  ##-#--#-#"
      "rr_##rrcw  @--##---<"
      "__.###rww  ---###---"
      "#w.###r#w  #-<###-#-"
      "ww#..#.##  --#--#-##"
      "#cc....D#  #--->--D#" },
    { "INK", "AN INK SAC BURSTS WHEN YOU TOUCH IT. NOBODY SEES INTO THE CLOUD, OR THROUGH IT. THE DOTS COUNT ITS TURNS.", "rAruAuulAullllAdBuruuABdABdldlluulu", "rAruAuulAuuuurddldllllAdBuruuABdABdldlluulu", 1, 0,
      "####.##ww  ####-##-*"
      "Dwww.##ww  Dv---##--"
      "..#wwwwww  --#>-----"
      "#c#cwwwww  #-#-----v"
      "cccc#www.  ----#----"
      "cc#c#w##.  --#-#-##-"
      "###c#ww#.  ###-#^-#i"
      "#####wwcc  #####-@--" },
    { "TWO BLOTS", "", "drrArBluAllAdrddrrrABlABldAlBruArrddrddl", "ddlAlulBrdrrAurrArBluAllAdrddrrrABlABldAlBruArrddrddl", 3, 0,
      "cc#rww###  --#@--###"
      "cc#rrcc##  --#i---##"
      "cccrr#w##  >*---#v##"
      "cc##wwwc#  --##i---#"
      "cc#ccc#c#  --#---#l#"
      "ccc#c##cc  ---#^##--"
      "ccc#####c  ---#####-"
      "cccccc#Dc  ------#D-" },
    { "WET INK", "", "dddBuuulldlArrdrdddldAdrBluuAuBruuullllAdllBdlulu", "dddBuuulldlArrdrdddldAdrBluuAuBruuullllAdlBlddduuulAlu", 1, 0,
      "##r###www  ##-###i-@"
      "D#rrr.www  D#-------"
      "wwrrr.#w_  d----^#i-"
      "#__#r##w_  #--#-##^-"
      "##c#rr...  ##-#^----"
      "##cc##...  ##*-##---"
      "cccc###ww  ----###-^"
      "cccc###ww  ----###--" },
    { "LIGHTS OUT", "", "dAlBAddAAuururrrrrdlAdlrdArBddABAAuluuurrrddAuullldllddddd", "dAlBAddAAuururrrrrdlAdlrdArBddABAuAuluurrrddddddllruruAuuuullldllddddd", 3, 0,
      "#rrrrcccc  #@----i--"
      "ww###rccc  --###----"
      "w##rrr##c  -##-i-##-"
      "c##r#cc#w  -##-#--#-"
      "c##r#cc#w  w##-#--#-"
      "##ww#..#w  ##>-#^-#-"
      "###cccccc  ###---w--"
      "###D##ccc  ###D##*--" },
    { "A STONE'S THROW", "A BOULDER BURSTS A SAC TOO.", "urrArBluABdArBllABllArdruruurulllAlluluur", "urrArBluABdArBllABllArdruruurulllAlluldddlddruuuuruluur", 3, 0,
      "##cD#####  ##-D#####"
      "##c###.##  ##-###v##"
      "#ccc##.#c  #---##-#-"
      "##cccc.cc  ##-------"
      "ccc#.##cc  ---#^##--"
      "ccc#.#ccc  ---#-#vo<"
      "ccc#.rrww  ---#-----"
      "ccc##rr#w  --*##@i#-" },
    { "DOWNSTREAM", "A CURRENT CARRIES YOU ONE SPACE EVERY TURN. THERE IS NOTHING TO WEAR IN IT.", "uuAurrrBllluABddABldAdBrrruuulul", "uuAururururrABlAdlBldlluABddABldAdBrrruuulul", 1, 0,
      "Dc####..w  D-####---"
      "ccww#..ww  v---#--*<"
      "cc<<...##  -^----<##"
      "cc<^...##  -------##"
      ".##^##.##  -##-##-##"
      ".......##  -------##"
      "###w#.###  ###-#-###"
      "###w#####  ###@#####" },
    { "RAPIDS", "", "uBulAulluuBddrrrddAdddllABuAdllABAlBAAruul", "uulAulluuBddrrrddAdddlAuurArBddlABuAdllABAlBAAruul", 0, 0,
      "####rrrrr  ####----v"
      "####rr##r  ####--##-"
      "###rrrrrr  ###------"
      "###r###rr  ###-###--"
      "#.#r###^.  #-#-###--"
      "D.#r.cc^.  Dl#v-----"
      "#ccr.cc..  #->---*-@"
      "wwcr<<<^<  --u------" },
    { "BLACK WATER", "", "rArdBrdABuAulBruArrrddrArBllAuBllArddddldllull", "rArdBrdABuAulBruArrrddrArBllAuBllArddddlABruuArldldllull", 1, 0,
      "w##wwwww#  -##-----#"
      "wccc.ww##  @---i--##"
      "#ccc.vw..  #--------"
      "##rrr<w#.  ##>---^#-"
      "####r>>v.  ####^---<"
      "#w###r.<.  #-###>--*"
      "Dww<#r.##  D---#--##"
      "###<rr###  ###---###" },
    { "SPECIAL DELIVERY", "A CURRENT CARRIES BOULDERS TOO.", "rrrBlldlulABuuluuuABdrdldrrAdAuuuBluABdrddddrrdrrrrrd", "rrrBlldlulABuuluuuABdrdldrrAdAuuuBluABdrddddrrdrrrrruAulllAuBdrddd", 2, 0,
      "..#######  -v#######"
      "rr###c###  --###-###"
      "rrw##cc##  ---##--##"
      "rrwvccc##  ----v*v##"
      "#r<<#cwww  #---#----"
      "wwc<^c>>w  --o--<---"
      "##cc^c..#  ##------#"
      "#ccc^##D#  #-@--##D#" },
    { "THE MILL", "", "lAdrAddAldrrrrABlAlluurruAuuuuBdddddllABdAdrrrAruurrrd", "lAdrAddAldrrrrABlAlluurruAuurrrrullulBdddddllABdAdrrrAruurrrd", 0, 0,
      "v.....###  -@---v###"
      "v#.....<<  -#-------"
      "v#.......  -#-----*-"
      "v##.#.###  -##-#-###"
      "vc#.#~#.#  --#-#-#-#"
      "ccwww~...  -o--<----"
      "www#...#D  --v#--^#D"
      "wwww.^^##  -------##" },
    { "IN AND OUT", "THE GARDEN CHANGES EVERY THIRD TURN. BUDS ARE WEED, OPEN FLOWERS ARE CORAL.", "ullAdlBluAlBruArBlddAuuuuurrrrrdrdr", "ullAdlBluAlBruArBlddAuuuuurArdurrrdrdr", 0, 0,
      "##.......  ##-------"
      "c#.......  -#-------"
      "cc.....##  -------##"
      "cc......#  ---*<---#"
      "#..#....D  #-<#----D"
      "#..#.####  #--#<####"
      "wwwb...##  --<----##"
      "wccb#....  >---#@---" },
    { "OPENING HOURS", "", "AAArArruAlBrBdAlllArrrrrBuuruAllllllluuuul", "AAArArruAlBrBdAlllArrrrrBuuruAllllllluAulruul", 1, 0,
      "Dbbb#####  D---#####"
      "wbbb###r#  d---###v#"
      "ww##rr#rr  *-##--#--"
      "#w#rrr#bb  #-#---#--"
      "BBrrrrccb  ---------"
      "#B##r##ww  #-##v##--"
      "#B##bc#w#  #-##--#-#"
      "#ww....w#  #^@-l---#" },
    { "NIGHT BLOOM", "", "ruAuluAAABBBdrrrrruArddrABlABulAlluBuluAurrru", "ruAuluAAABBBdrrrrruArddrABlABulAlluBuluAuurBdrduru", 0, 0,
      "##cccD###  ##--vD###"
      "#ccccccc#  #-------#"
      "##cc.##cc  ##-e*##--"
      "#..w.cc#r  #-----<#v"
      "b##w#cc#r  -##-#--#-"
      "bbwwwwcrr  -------<-"
      "#cc###crr  #--###---"
      "..#####r#  @-#####-#" },
    { "HOLD YOUR BREATH", "", "AulAdlllAllurBrdrrArBllAulullAluuAlurrrrdrruur", "AulAdlllAllurBrdrrArBllAulullAluuAlurrrrdrrrBluuBdlrur", 2, 0,
      "#bb##ccD#  #--##v-D#"
      "bbbrrrcc#  -----*-<#"
      "bb##rrccc  --##-----"
      "bb###r###  --###-###"
      "#^.w#rrrr  #--<#----"
      "^^.w<<rr#  -------<#"
      "##...w#BB  ##-o--#--"
      "##...wccc  ##------@" },
    { "PRESSED FLOWERS", "", "dAdrrrdBuuluABdrrArBlBlABluABdrlBrddddlABrurrdrrr", "dAdrrrdBuuluABdrrArBlBlABluABdrlBrddddlABrurrdrruuuuurdlddddr", 0, 0,
      "..Br###..  @--<###-*"
      "r#rr..#..  -#----#--"
      "r_rrr...#  -----<--#"
      "#_#rr##__  #-#-^##--"
      "##.brr#r#  ##>---#-#"
      "...b#rrrD  ----#---D"
      "#..##rrr#  #--##---#"
      "#..####r#  #--####-#" },
    { "ROUND THE CORNER", "A MIRROR SHELL BENDS A LOOK, AND A FLASH. PUSH IT LIKE A BOULDER.", "dddrrArBruArBldAlBruArrAuurr", "dddrrArBruArBldAlBruArrArdBullldAurrurru", 0, 0,
      "####...##  ####---##"
      "####..#.#  ####--#v#"
      "####.##.#  ####-##-#"
      "#....##.#  #----##-#"
      "...###..D  @--###--D"
      "...###.ww  ---###--*"
      ".##wcc..#  -##>----#"
      "..wwwc..#  -`----^-#" },
    { "SMOKE AND MIRRORS", "", "llAluBlABllBdlluuAddrrrurudABrAdrruuBluurr", "llAluBlABllBdlluuAddrrrurudABrAdrruuBluAulBrdBdrrlluurr", 1, 0,
      "#rr###cc#  #--###--#"
      "##cc##c##  ##--##-##"
      "#ccc##c##  #---##-##"
      "ccc#ccccD  --e#`---D"
      "c#.#crccc  -#-#---vv"
      "c#.#crrrc  -#-#/<--*"
      "w#...r#w#  -#----#-#"
      "w...#rrww  ---i#---@" },
    { "BOTH WAYS", "", "uAuuuruuAullBdldAurdldABrrddddAuuuuruuurrrrrAdBdd", "uAuuuruuAullBdldAurdldABrrddddAuuuuruuurrrrrAdBdABululdddddluruuurrdd", 1, 0,
      "ccccccwwr  v--------"
      "cc#c##..r  -`#-##-/-"
      "..#r#....  --#-#-->-"
      "rrrrr..#D  -----<-#D"
      "rrr##..##  ---##--##"
      "rrr#....#  ---#-*--#"
      "rrr##....  ---##----"
      "r#ww#...#  -#@-#-^-#" },
    { "SLEIGHT OF HAND", "", "dddrrrABlABlluABuuurrBuABurBdldllddddrrrAurBrurrur", "dddrrrABlABlluABuuurrBuABurBdldllddddrrrAurBruArrBlluururrdd", 2, 0,
      "wwwwww###  ------###"
      "wwwww#ww#  -----#--#"
      "##www#www  ##---#---"
      "ccc##wwww  ---##*-<-"
      "c####r#wD  @####-#-D"
      "c####rrr#  -####---#"
      "c##...###  -##l--###"
      "rrr...###  -`---^###" },
    { "LOOKING GLASS", "", "rddBuurrABlAdllllAllBddlABrAuurrurrArrrABlAdllllllddddrrddr", "rddBuurrABlAdllllAllBddlABrAuurrurrArrrABlABdlllllldAurrrrddrdrdllllddr", 2, 0,
      "..#rrc__.  --#--@---"
      "....rccc.  -/------<"
      "ww###ccc#  >-###--^#"
      "w_##__w##  --##--*##"
      "#_####ww#  #-####--#"
      "ccccwwww#  >-----/-#"
      "#ccc##www  #---##---"
      "##ccD####  ##--D####" },
    { "DO AS I DO", "THE MIMIC SWIMS WHICHEVER WAY YOU DO. NOBODY SEES THROUGH IT.", "uAuudlllAlBldddArdBruAllABuulluul", "uAuudlllAlBldddArdBruAllABuulAuddAuluul", 0, 0,
      "#ww######  #--######"
      "#w####c#c  #-####-#-"
      "Dw#..#ccc  D-#--#---"
      "wwc...ccc  >-*m-----"
      "#cc...#cc  #---<-#--"
      "##w..###.  ##--<###@"
      "##ww..##.  ##^---##-"
      "####ww###  ####--###" },
    { "KEEP BETWEEN US", "", "uABlBdAlAllrBrrArBlBuAdAluuluuurrdr", "uABlBdAlAllrBrrArBlBuAdAluuluuAurrddur", 3, 0,
      "####wwww#  ####----#"
      "#c##wwww#  #-##----#"
      "ccc#wwww#  ---#----#"
      "ccccwwwwD  ------v-D"
      "ccccrrww#  >------*#"
      "#ccc#..#w  #---#--#<"
      "#####..ww  #####^---"
      "###ww..rr  ###--m-r@" },
    { "A CROWD OF THREE", "", "dAurrlldBlAdlldurrBurAurrlldBlAdlldurrBurABlAdllddArrddd", "dAurrlldBlAdlldurrBurAurrlldBlAdlldurrBurABlAdllddArrArrudrddllld", 0, 0,
      "###...###  ###@--###"
      "##cw#####  ##--#####"
      "rccw#####  ---<#####"
      "rr#rr####  m-#--####"
      "..rrrrr#r  -----*<#-"
      "..rrrrrrr  -^-----^-"
      "##rrrrrrr  ##-------"
      "##D#rr#rr  ##D#--#-m" },
    { "DANCE LESSON", "", "AAAArrAAdABuAllAuuAAuurABlddBrdldABrdduuurrruurrrr", "AAAArrAAdABuAllAuuAAuurABlddBrdldABrdAduuurrrrrdruuur", 2, 0,
      "######ww#  ######--#"
      "bwwwwww##  ----v--##"
      "..##wwwwD  -v##----D"
      "..##w##r#  --##-##-#"
      "bbbbbbrrr  -------*<"
      "cbb###rrr  @--###---"
      "crr###rr#  ^--###--#"
      "rrrr###rr  m---###--" },
    { "MASTERPIECE", "", "drdArBluAluurBlddrdAuurruuluurrrddrdArddr", "drdArBluAluurBlddrdAuurruulAuurrrddrrrdBlddr", 3, 0,
      "#########  #########"
      "##___ww#r  ##-----#-"
      "r#r##_##r  `#-##-##-"
      "rrr_#__rr  m>--#---*"
      "__r_##.rr  -->-##---"
      "rr_ccc...  @i------<"
      "__c##c#.D  --<##-#-D"
      "#cccc####  #----####" },
};
#define NLEVEL 60
#endif
