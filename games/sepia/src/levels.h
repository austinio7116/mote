/* GENERATED from levels/levels.txt by design/check.c: every level solved with the game's rules. */
#ifndef LEVELS_H
#define LEVELS_H
typedef struct { const char *name, *text, *way, *pearlway; uint8_t skin, noflash; const char *map; } LevelDef;
static const LevelDef LEVELS[] = {
    { "FIRST COAT", "EELS SEE IN A STRAIGHT LINE. PRESS A TO CHANGE COLOUR AND MATCH THE GROUND YOU ARE ON.", "rrArrrr", "ruurrllddrArrrr", 0, 1,
      "#########  #########"
      "###...###  ###--*###"
      "###.#.###  ###-#-###"
      "##..ww..D  ##@-----D"
      "#####w###  #####-###"
      "#####w###  #####^###"
      "#########  #########"
      "#########  #########" },
    { "CHANGING ROOM", "YOU CAN ONLY MATCH ONE KIND OF GROUND AT A TIME. PRESS LB TO UNDO A TURN, AS OFTEN AS YOU LIKE.", "llAlluArurrru", "llAlluAruuluArldArdrrru", 1, 1,
      "#########  #########"
      "##..#####  ##-*#####"
      "##ww##D##  ##--##D##"
      "###wwww##  ###----##"
      "##ww#####  ##--#####"
      "##...ww##  ##----@##"
      "###..####  ###^-####"
      "#########  #########" },
    { "CHANGE OF COLOUR", "CHANGE COLOUR WHERE NOTHING CAN SEE YOU.", "urrdArrdAldldAddArrd", "urrdArrdAldldAddArrAuuAllAddArrd", 2, 1,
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
    { "GOOD TIMING", "BARRACUDA SWIM BACK AND FORTH. HOLD RB TO SEE WHERE THEY WILL LOOK NEXT. PRESS A TO WAIT A TURN.", "uldAAruluull", "uldAddllururArAuluull", 0, 1,
      "#########  #########"
      "###Dww###  ###D-d###"
      "#####.###  #####-###"
      "#####..##  #####--##"
      "####ww.##  ####--@##"
      "##wwww###  ##----###"
      "##wwww###  ##-*--###"
      "#########  #########" },
    { "BE THE WALL", "IF YOU ARE HIDDEN, A BARRACUDA THAT BUMPS INTO YOU WILL TURN ROUND.", "AuAulAdrdddd", "AuAuudlAdArdAddd", 2, 1,
      "##cc#####  ##--#####"
      "##ccc#w##  ##---#*##"
      "####ccw##  ####---##"
      "#####ww##  #####--##"
      "######c##  ######@##"
      "######c##  ######u##"
      "######c##  ######-##"
      "######D##  ######D##" },
    { "BEHIND ITS BACK", "FISH BLOCK THE VIEW OF ANYTHING BEHIND THEM.", "dddrAllAddrArddAuulldd", "dlAlrrddrAllddrArddAuulldd", 1, 1,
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
    { "OVER HERE", "YOU CAN NOW FLASH! PRESS B AND ANY CREATURE IN LINE WITH YOU WILL TURN TO LOOK.", "luAulBrurrdrdd", "luAuuuAuldBrdrrdrdd", 0, 0,
      "#########  #########"
      "##..#####  ##*-#####"
      "##..#####  ##--#####"
      "##ww..###  ##>---###"
      "##ww#..##  ##--#--##"
      "###w##.##  ###-##-##"
      "###..#D##  ###-@#D##"
      "#########  #########" },
    { "BACK TO BACK", "MATCH THE GROUND BEFORE YOU FLASH, BECAUSE THEY WILL LOOK STRAIGHT AT YOU.", "urArBldABurrrdrrru", "urArBldABurrrAdBulAuuudddBrdrrru", 2, 0,
      "#########  #########"
      "###.#####  ###*#####"
      "###.#####  ###-#####"
      "###w#####  ###-#####"
      "c..wc##D#  -----##D#"
      "cwwwcc..#  @-<^----#"
      "#########  #########"
      "#########  #########" },
    { "WHISTLE", "A FLASH MAKES A BARRACUDA TURN TOWARDS YOU AND KEEP SWIMMING THAT WAY.", "BrArBdABrBdAuAlulldddd", "BrArBdABrrArudBdlBlululldddd", 2, 0,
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
    { "THE LONG WATCH", "EELS NEVER MOVE. MATCH THE GROUND IN FRONT OF ONE AND YOU CAN SWIM RIGHT PAST IT.", "lBulAlBArrABuldAldlAlluluuruuluu", "lBulAlBArrABuAruBdldAlldllluluuruuluu", 3, 0,
      "#D#######  #D#######"
      "#r#######  #-#######"
      "#rr######  #--######"
      "##r######  ##-######"
      "#rr#####c  #--#####*"
      "#rr###ccc  #-^###---"
      "#rr##..rr  #--##----"
      "##rrr..rr  ##--l-<-@" },
    { "DINNER BELL", "PARROTFISH ARE HARMLESS. THEY EAT CORAL, LEAVE SAND BEHIND, AND SWIM TOWARDS A FLASH.", "BdAAAuArAluu", "BdAAuArrBruldlluu", 2, 0,
      "#########  #########"
      "#########  #########"
      "##D##..##  ##D##--##"
      "##c.....#  ##Ev----#"
      "##c.....#  ##@--*--#"
      "#ww######  #--######"
      "#########  #########"
      "#########  #########" },
    { "A SANDY TRAIL", "EATEN CORAL NEVER GROWS BACK.", "rBddrBrurBlArAurrur", "rBddrrBrddBlrAuAuuurrur", 1, 0,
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
    { "ROLLING STONE", "SWIM INTO A BOULDER TO PUSH IT. BOULDERS BLOCK THE VIEW.", "drdldlurulllAdlluu", "drdldddddluruuulurulllAdlluu", 3, 0,
      "#D####r##  #D####@##"
      "....rrrrr  >-----o--"
      "....#rrrr  ----#----"
      "#####rr##  #####--##"
      "######w##  ######-##"
      "######w##  ######-##"
      "#####ww##  #####--##"
      "#####ww##  #####*-##" },
    { "MIND THE GAP", "PUSH A BOULDER INTO A TRENCH TO FILL IT. IT TURNS INTO SLATE YOU CAN SWIM OVER.", "rdddAruudlAuurrrrrr", "rrArddrddBlluuulurrrrrr", 3, 0,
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
    { "THE LANTERN", "A LANTERNFISH MAKES A QUARTER TURN EVERY TURN. HOLD RB TO SEE WHERE IT WILL LOOK NEXT.", "ulAldlBluuruAuuAuul", "uBrrArrBlllAllAldlBluuruAuuAuul", 0, 0,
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
    { "BLANK PAGE", "PALE SAND TAKES ON YOUR COLOUR THE FIRST TIME YOU TOUCH IT, AND KEEPS IT FOR GOOD.", "uAdllddddllAlBrrAluulllAlBruAuurru", "uAdlllAdurAddddllAlBrrAluulllAlBruAuurru", 0, 0,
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
    { "INK", "TOUCH AN INK SAC TO BURST IT. NOTHING CAN SEE INTO OR THROUGH THE INK. THE DOTS SHOW HOW MANY TURNS IT LASTS.", "rAruAuulAullllAdBuruuABdABdldlluulu", "rAruAuulAuuuurddldllllAdBuruuABdABdldlluulu", 1, 0,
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
    { "A STONE'S THROW", "BOULDERS CAN BURST INK SACS TOO.", "urrArBluABdArBllABllArdruruurulllAlluluur", "urrArBluABdArBllABllArdruruurulllAlluldddlddruuuuruluur", 3, 0,
      "##cD#####  ##-D#####"
      "##c###.##  ##-###v##"
      "#ccc##.#c  #---##-#-"
      "##cccc.cc  ##-------"
      "ccc#.##cc  ---#^##--"
      "ccc#.#ccc  ---#-#vo<"
      "ccc#.rrww  ---#-----"
      "ccc##rr#w  --*##@i#-" },
    { "DOWNSTREAM", "A CURRENT MOVES YOU ONE SPACE EVERY TURN. YOU CANNOT HIDE IN IT.", "uuAurrrBllluABddABldAdBrrruuulul", "uuAururururrABlAdlBldlluABddABldAdBrrruuulul", 1, 0,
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
    { "SPECIAL DELIVERY", "CURRENTS MOVE BOULDERS TOO.", "rrrBlldlulABuuluuuABdrdldrrAdAuuuBluABdrddddrrdrrrrrd", "rrrBlldlulABuuluuuABdrdldrrAdAuuuBluABdrddddrrdrrrrruAulllAuBdrddd", 2, 0,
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
    { "IN AND OUT", "THE GARDEN CHANGES EVERY THREE TURNS. BUDS COUNT AS WEED. OPEN FLOWERS COUNT AS CORAL.", "ullAdlBluAlBruArBlddAuuuuurrrrrdrdr", "ullAdlBluAlBruArBlddAuuuuurArdurrrdrdr", 0, 0,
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
    { "ROUND THE CORNER", "MIRROR SHELLS TURN A CREATURE'S VIEW ROUND A CORNER, AND YOUR FLASH TOO. YOU CAN PUSH THEM.", "dddrrArBruArBldAlBruArrAuurr", "dddrrArBruArBldAlBruArrArdBullldAurrurru", 0, 0,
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
    { "DO AS I DO", "THE MIMIC COPIES EVERY MOVE YOU MAKE. IT BLOCKS THE VIEW, SO USE IT AS A SHIELD.", "uAuudlllAlBldddArdBruAllABuulluul", "uAuudlllAlBldddArdBruAllABuulAuddAuluul", 0, 0,
      "#ww######  #--######"
      "#w####c#c  #-####-#-"
      "Dw#..#ccc  D-#--#---"
      "wwc...ccc  >-*m-----"
      "#cc...#cc  #---<-#--"
      "##w..###.  ##--<###@"
      "##ww..##.  ##^---##-"
      "####ww###  ####--###" },
    { "STAY BEHIND IT", "", "uABlBdAlAllrBrrArBlBuAdAluuluuurrdr", "uABlBdAlAllrBrrArBlBuAdAluuluuAurrddur", 3, 0,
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
