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
    { "WARM WATER", "THESE SIXTY LEVELS START EASY AND END VERY HARD. ANYTHING FROM CHAPTER TWO IS EXPLAINED AGAIN.", "llAuurABlAdllllllu", "llAuurABlddllABdAlddluruBruullllu", 2, 0,
      "#########  #########"
      "#cc######  #--######"
      "Dccc#..ww  Dv--#----"
      "..ccc..w#  -------<#"
      "##ccc..cc  ##-v----@"
      "###..####  ###--####"
      "##ww#####  ##--#####"
      "##www####  ##*--####" },
    { "LUNCH BREAK", "", "dldldABlAdlAAArAdArAdll", "dldldABlAdlAAArAdrrBAArlldll", 1, 0,
      "####wwww#  ####@---#"
      "##wwwwwww  ##-------"
      "##ww#wwww  ##--#----"
      "#.c##wwww  #N-##----"
      "w.c###www  --v###---"
      "wcwww#www  v---*#---"
      "Dc.###ww#  Du-###--#"
      "##.###ww#  ##-###--#" },
    { "STEPPING STONE", "", "rAuBuAuruBrAddrdrruuuur", "rAuBulAuuuururdllddddrAuruBrAddrdrruuuur", 0, 0,
      "##wwwww##  ##-*---##"
      "wwww#####  ----#####"
      "ww###rrrD  --###---D"
      "ww#.rr#r#  --#-o-#-#"
      "ww..rr#r#  -----<#-#"
      "#w...r#r#  #-->--#-#"
      "##r...rr#  ##-->---#"
      "..r###rr#  -@-###--#" },
    { "LOOK AWAY NOW", "", "llddrAdddABuAuulAdBldld", "llddrAdddABuAuulAdBldAllulullBrrdrrdd", 3, 0,
      "#########  #########"
      "###..####  ###--####"
      "##..##rrr  ##--##--@"
      "##.###r##  ##-###-##"
      "...#w#r.#  ---#-#--#"
      "....wrr.#  >---*---#"
      "#.......#  #-----<-#"
      "####D..cc  ####D^---" },
    { "RIGHT OF WAY", "", "BAAlABluABlBdBAAuulllll", "BAAlABluABlBdBAAuuuurArBuAlldBddlllll", 2, 0,
      "cc###w###  --###v###"
      "#c###w#..  #-###-#--"
      "#c###....  #-###--*-"
      "#cc##.ww#  #--##---#"
      "#c###.###  #-###-###"
      "Dccccc###  D-----###"
      "###c#wwcc  ###-#--<-"
      "#####w..c  #####--d@" },
    { "GO WITH THE FLOW", "A CURRENT MOVES YOU ONE SPACE EVERY TURN. YOU CANNOT HIDE IN IT.", "ruABuABruuulluuArBdlul", "ruABuABruAuuBlluuArBddddBllldddrrrruuluul", 0, 0,
      "#Dwwwwww#  #D-v----#"
      "##<<<<##.  ##----##-"
      "###ww<<..  ###------"
      "##www^^#.  ##-----#-"
      "wwwww^^#.  -------#-"
      "#w##w^^cc  #-##^----"
      "#w##^^^ww  #-##----^"
      "#www^#..#  #--*-#@-#" },
    { "BUSY RIVER", "", "rAruuurrrAudBlAAABAdrddlll", "AArruuuuArurAAlddBAAAdAABdrddlll", 1, 0,
      "###..cc##  ###v---##"
      "###.>^###  ###---###"
      "##..#cc##  ##-*#-l##"
      "rrrr>vc##  -------##"
      "rrrr#>..#  ----#-lv#"
      "##rr#<>ww  ##--#----"
      "wrrr####w  @---####-"
      "w####Dwww  -####D---" },
    { "LIGHTHOUSE", "", "dlAlllABArArrBurrArddlddrAllll", "dlAlllABArArrBurrArBdBdlddrAlllAuullluullBrurdddrrrddl", 2, 0,
      "##.wwwcrr  ##>---@--"
      "##.wwwcrr  ##-----n-"
      "ccc##w#rr  >-*##-#--"
      "...##w#v#  ---##-#-#"
      "##.#..#v#  ##-#-v#-#"
      "#.....#v#  #-----#-#"
      "##.##.#vw  ##-##-#--"
      "#..#D.www  #--#D----" },
    { "PARCEL POST", "CURRENTS MOVE BOULDERS TOO.", "rrddldAdBuuABuulurrArrddrddll", "rrddldAdBuuABuulurrArrddrdrrruAuBluuulddlAddll", 2, 0,
      "###^^^###  ###---###"
      "..##^#..#  --##-#*-#"
      "..ww^#...  -----#---"
      "ccc#wv...  @--#----<"
      "vcc#wv#..  -o-#--#--"
      "vcccww##.  ----^-##-"
      "..###wwww  --###----"
      "..#Dwwwww  ^-#D-----" },
    { "FAST FOOD", "", "dllAlBrBrArAlluAdBAdABdrBdBddd", "dllAlBrBrArAlluAdBAdABdrBdBddrrAldl", 0, 0,
      "c<<<#<#..  W---#-#@-"
      "cccww<...  v--------"
      "ccc###...  --^###---"
      "#cc###...  #--###---"
      "##cc#####  ##--#####"
      "##c######  ##-######"
      "##^^ww###  ##----###"
      "##Dwww###  ##D*<-###" },
    { "PICK A COLOUR", "PALE SAND TAKES ON YOUR COLOUR THE FIRST TIME YOU TOUCH IT, AND KEEPS IT FOR GOOD.", "ruAuuBdrddrrurAuBurrrd", "ruAuuBdddddrrrllluurrrurAuBurrrd", 1, 0,
      "#_######_  #-######-"
      "__######_  --######-"
      "#_.##wcc_  #-v##----"
      "cc.#www#D  ---#v-^#D"
      "#..#.ww##  #--#---##"
      "wwww.#w##  @----#-##"
      "#_####w##  #-####-##"
      "#__ww#www  #---*#---" },
    { "WHITEWASH", "", "BAAuuurrArBrddlAruuuuulll", "BAAuuurrArBrurrrAuulAdllulll", 2, 0,
      "#D___#.__  #D---#---"
      "c###...cc  ^###---*<"
      "c##wwwwc#  -##>----#"
      "__wwww###  ------###"
      "_###www##  -###---##"
      "c##.www##  l##----##"
      "c##.#www#  @##-#---#"
      "#####www#  #####---#" },
    { "PAVING STONES", "", "lddrdddlAdluuAuuurBullulllddddll", "lddrdddlAdluuAuuurBullulllddddldAdBrdrlBuluul", 2, 0,
      ".#..__#ww  -#----#--"
      ".#.#~~ccc  -#-#----@"
      "...##ccc#  ---##^--#"
      "##.###ccc  ##-###---"
      "D..##cccc  D--##----"
      "#w###cccc  #-###----"
      "www.##_.c  >---##-o-"
      "#ww.ww_.#  #>-*----#" },
    { "COLOURS RUN", "", "rddrABlllldddABuuurArBdrdrdrddr", "rddrABlllldddABuuurArBdrdrdrAdBululuruuuldddrddr", 3, 0,
      "__rr#ww##  --@-#*-##"
      "#ww_cvw##  #---<--##"
      "_^v_cv_##  -------##"
      "_^>>>v___  ---------"
      "_###cw###  -###--###"
      "....cwcc#  --->----#"
      "...##cc##  ---##^-##"
      "...#cccD#  ---#---D#" },
    { "NIGHT PAINTING", "", "drdrrruAdllluluururrurBrdArrrBlddrd", "drdrrruAdllluluururrurBrdAdBuuAlludBrrdArrrBlddrd", 0, 0,
      "##ww#_###  ##-*#-###"
      "##w_r_###  ##s---###"
      "#__rr....  #--->----"
      "..#rr..cc  --#^----<"
      ".###r##cc  @###-##--"
      "__##r###D  --##-###D"
      "#cccc####  #----####"
      "#c##c####  #-##-####" },
    { "SMOKE SCREEN", "TOUCH AN INK SAC TO BURST IT. NOTHING CAN SEE INTO OR THROUGH THE INK. THE DOTS SHOW HOW MANY TURNS IT LASTS.", "ddlAddrBlddAuuuururrABdlAddrddd", "BllllldddrArrrdrBlddAuuuururrABdlAddrddd", 2, 0,
      "#ccccccw#  #*----@-#"
      "#c####cw.  #-####---"
      "cc##..cc.  --##----i"
      "cc.......  ------<-v"
      "c#.....c.  -#-------"
      "#####.#cc  #####-#^-"
      "#####w##c  #####-##-"
      "#####w##D  #####-##D" },
    { "DROP IT IN", "BOULDERS CAN BURST INK SACS TOO.", "rBrrrrArdBdldddAdBuulllddlld", "rrrrrArdBdldddAdBuuAllluldBrddlld", 1, 0,
      "wwwww~..#  -@o-----#"
      "wwww#~..#  ----#-v-#"
      "wwww##..#  ----##--#"
      "#www#ww##  #-*-#--##"
      "##wwwww##  ##----i##"
      "c#c.##r##  -#v-##-##"
      "ccc..rr##  -----<-##"
      "#D#######  #D#######" },
    { "MESSY EATER", "", "rrdrdAddBdldABlAruruulldlldBAAlddlll", "rrdrdAddBdldABlAruruulldlldBAAlddlluuuludrdddl", 1, 0,
      "#####www#  #####@--#"
      "######www  ######---"
      "########c  ########-"
      "w##cc#ccc  *##--#---"
      "ww##c.ccc  --##---v-"
      "#ccc..#cc  #----<#--"
      "#c#c...w#  #-#-^-i-#"
      "Dccc###w#  D--N###-#" },
    { "INKY STREAM", "", "ddddABulAlBrBrAddlddllllAllBruruuuullu", "ddddABulAlBrBrAddlddllllAllBruruAdrrddllABlAuuuullu", 1, 0,
      "##D#####w  ##D#####@"
      "##ccc###w  ##---###-"
      "#cccc###w  #----###-"
      "#cccc#ccw  #----#---"
      "####c#ww.  ####-#-^-"
      "#..>>wcc.  #>---*--i"
      "#...^wrr#  #----vv-#"
      "##.#^wrr#  ##-#----#" },
    { "DOUBLE BLOT", "", "BrlBlruBdrArArrAruABrAuuuuuAulldllul", "BrlBlruBdrArArrAruABrAuuuuuAulldlBlAlAlur", 1, 0,
      "#rrD.....  #--D-<---"
      "#rrr...#.  #-*u---#-"
      "####...#r  ####---#-"
      "#####..#r  #####--#-"
      "#####..wr  #####->--"
      "##c####ww  ##v####--"
      "##c####cw  ##-####--"
      "#www..ww#  #i@-u-i-#" },
    { "SPRING", "THE GARDEN CHANGES EVERY THREE TURNS. BUDS COUNT AS WEED. OPEN FLOWERS COUNT AS CORAL.", "rAurrdArrBlABullluurArruuulu", "rAurrdArrBlABullluurArruuulBrdAdlruulu", 1, 0,
      "######D##  ######D##"
      "#####BBB#  #####---#"
      "######.B#  ######v-#"
      "bb#c##.B#  --#-##*-#"
      "#b#ccwww#  #-#-----#"
      "bb#cc##.#  --#--##^#"
      "bb##ccb.w  --##----<"
      "bbwwc#b.w  ---@-#---" },
    { "WATER GARDEN", "", "ddAlBulAuBddrrddABuAllllullA", "ddAlBuuAuBdrdllABddrrddABuAlllluuullullrrdrddlA", 2, 0,
      "www##cc##  *--##--##"
      "##wccccc#  ##---<--#"
      "###cc##cc  ###--##--"
      "D<<ccwB^v  D----<---"
      "###ccww^c  ###-----@"
      "####c#w^c  ####-#---"
      "####c#...  ####^#^--"
      "#####....  #####----" },
    { "SALAD DAYS", "", "AdAlllAuABdAdBrrdrABddABullddBlld", "AdAlllAuABdAdBrrdrABddABullddBllAlAluldBdrurrd", 0, 0,
      "#......#.  #-----v#@"
      "##..#bbbc  ##--#----"
      "###.#bbb#  ###-#---#"
      "###.##wbw  ###-##v--"
      "#c#.#wwww  #-#-#----"
      "ccc###ww.  ---###-^-"
      "ccccBB.#.  >------#-"
      "ccc#D#.##  -*S#D#-##" },
    { "GARDEN PATH", "", "AuuAuBdddlldABuAlllAdlluuuuABddAddrdddrrr", "AuuAuBdddlldABuAlllAdlluuuuABddddrrArllAdddrrr", 3, 0,
      "bbc##ww..  --v##v---"
      "bbc##w#..  ---##-#--"
      "#rc#cw##r  #--#v-##-"
      "rr~~c.brr  -------o@"
      "#rr...b##  #---*<-##"
      "#rr#.###r  #--#-###-"
      "##B#rrrrr  ##-#-----"
      "##BBrD#rr  ##---D#--" },
    { "EVENING SCENT", "", "lAullAllluurAluluABdArdrBluBluABdrdddrrurruurrd", "lAullAllluurAluluABdArdrBluBluABdrdddrrurruuAulllrrrdrrd", 2, 0,
      "#rrrrr.##  #-v*---##"
      "ccc###...  ---###---"
      "w#BB##r#D  -#--##i#D"
      "w#wwwwr##  -#->---##"
      "wwwwww..#  v-------#"
      "####w#..c  ####-#--@"
      "###ww#.#c  ###--#^#-"
      "###w#####  ###-#####" },
    { "SIDEWAYS GLANCE", "MIRROR SHELLS TURN A CREATURE'S VIEW ROUND A CORNER, AND YOUR FLASH TOO. YOU CAN PUSH THEM.", "lldAlBlldABuArBrruArrdddrr", "lldAlBlldABuArBrruArrddBdrdduur", 2, 0,
      "www#ccc##  ---#--@##"
      "#ww..#cc#  #----#--#"
      "ccww##cc#  --`<##-v#"
      "##wwwwwcD  ##>-----D"
      "###wwwww#  ###-----#"
      "######www  ######-*-"
      "######www  ######---"
      "######ww#  ######--#" },
    { "WINDOW SEAT", "", "rArrAuuuAuBlAluBdldAdldlluABuAuulul", "rArrAuuuAuBlAluBdldAdldlluABuAAuurllul", 3, 0,
      "#########  #########"
      "Dww###..#  D--###--#"
      "#www#...r  #--*#v-v-"
      "##w##...r  ##E##----"
      "##w##c#rr  ##-##-#--"
      "rrrcccrrc  --->-----"
      "##ccc##cc  ##---##-`"
      "#####r..c  #####@---" },
    { "MOVING MIRRORS", "CURRENTS MOVE MIRROR SHELLS TOO.", "rBlldrAdrrABlAlllulurrArrrrrdddlddr", "rBlldrAdrrABlAllldllddAdBuuuuuulurrArrrrrdddlddr", 2, 0,
      "wwwcccvvv  --/-@----"
      "#wwv#w##.  #---#v##-"
      "#wwv.wc#.  #------#-"
      "vww#..^^r  ---#-----"
      "v#r##rrrr  -#*##^/--"
      ">>rr##rrD  ----##--D"
      "#rrr#rrr#  #---#---#"
      "#rrr#r###  #-^-#-###" },
    { "SHELL BRIDGE", "A MIRROR SHELL FILLS A TRENCH AS WELL AS A BOULDER DOES.", "llllABlllABrABrrrrrrdddldldAlulBlullAlBrddl", "llllABlllABrABrrArrrrddddddAdlluululBlullAlBrddl", 2, 0,
      "#w..~cccc  #------/@"
      "ww~#~###c  ---#-###-"
      "#w~#~##..  #v-#-##--"
      "r~wwww#..  --`-<-#--"
      "rcwwww..r  >--------"
      "Dc##www#r  D-##---#*"
      "######w#w  ######-#-"
      "######www  ######---" },
    { "HALL OF FLOWERS", "", "AAAluuAurBldrrABrAdrrrrrABuluuuur", "AAAluuAurBldrrABrdrrArduuAdrrABuluuuur", 2, 0,
      "##w####w#  ##-####-#"
      "##w#c#wwD  ##-#-#--D"
      "#ww#ccww#  #--#----#"
      "#w###c#.#  #-###-#-#"
      "rr#####..  --#####/<"
      "rr.cccBBr  -`---v---"
      "b#.ccrrcr  -#>------"
      "bc.ccrrc#  -@----*<#" },
    { "FOLLOW THE LEADER", "THE MIMIC COPIES EVERY MOVE YOU MAKE. IT BLOCKS THE VIEW, SO USE IT AS A SHIELD.", "dArdBuluArrArrdlddBuuullABrrddAddddd", "dArdBuluArrArrdlddBuuullABrrddAdddrdrABlulllldurrrdd", 3, 0,
      "#rrccc#c#  #@----#-#"
      "#ww#cccc#  #--#----#"
      "##www####  ##->-####"
      "##wcccc##  ##^---<##"
      "w###c####  -###-####"
      "wwccwww##  ------<##"
      "ww#wwwccc  -*#------"
      "w##wD####  -##mD####" },
    { "DRIFTING APART", "", "dArrdAurulAlluuArdlduurdlddArrdldABuuAlrrBurAddrrA", "dArrdAurulAlluuArdlduurdlddArrdldABuuAlrrBurAddrrdAdlllldABluurrrA", 3, 0,
      "..#######  --#######"
      "r.#######  --#######"
      "rccw#####  @---#####"
      "cccw^ww##  -----v-##"
      "#ww>^^>>D  #-------D"
      "#.^.^<...  #--^--m--"
      "#.......#  #-------#"
      "#rrr.....  #^*-^----" },
    { "PLUS ONE", "", "urArrlllAuuddBrArrArrAuBlulAlBudBulAruuur", "urArrlllAuuddBrArrArrAuBlulAlBudBulAAruulurr", 2, 0,
      "wwwDr####  ---Dv####"
      "www#rr###  -*-#--###"
      "##w#rrrrr  ##W#---m-"
      "cc.#rr###  >--#--###"
      "c#..rrr##  -#---<-##"
      "c#r#crr##  -#v#---##"
      "crrccrr##  -------##"
      "c##c#rr##  @##-#--##" },
    { "MATCHING OUTFITS", "", "rurdlldddrdddrArBlluuAdrBdrruruABdldlArurrrd", "rurdlldddrdddrArBlluuAdrBdrruruABdldlArurruBdldurrArlurdld", 2, 0,
      "#__###rr#  #--###v-#"
      "c__###rrr  @--###---"
      "c#####rr#  -#####--#"
      "_#####r##  -#####-##"
      "_r####rr#  --####-m#"
      "#r##cc.rr  #-##v---*"
      "cc_.__.rr  ---<-----"
      "cc..rrrD#  ------<D#" },
    { "HEAVY LIFTING", "", "drrArBlllArdddddABuAruuldrBlddAdrrBrururrrddll", "drrArBlllArdddddABuAruuldrBlduuAlduuuArdddddAdrrBrururrrddll", 0, 0,
      ".########  @########"
      ".wrrw####  m----####"
      "wwwwwwww#  ---<----#"
      "www####w#  ---####-#"
      "w......##  *---<--##"
      "#..##...w  #--##----"
      "#cccc.##w  #-^>--##-"
      "#cccc.Dww  #-o---D--" },
    { "FUSSY EATER", "", "rrrdArdBulBrBAAABdrBrABrdAuulllddddllld", "rrrdArdBulBrBAAABdrBrABrdAuulllddddrArrBlullulldld", 3, 0,
      "#r___####  #@---####"
      "#r##ww###  #-##--###"
      "#r##wwvvr  #-##<----"
      "#rcccc#rr  #-^->-#-N"
      "###cv_##.  ###---##-"
      "c##cv_w_.  -##*----<"
      "c<<<vvw_w  ---------"
      "D#######w  D#######-" },
    { "INK SOUP", "", "rddlAurBAAllAlAdBAAAulrrrAddlllddrdd", "rddlAurBAAllAlAdBAAAulrrrAddAAAAAABlAdullddrdd", 0, 0,
      "##....#..  ##----#@-"
      "##...rrww  ##->i--Ni"
      "#..##r#ww  #--##-#--"
      ".##wwww.#  -##>----#"
      "...#ww..#  ---#-^*<#"
      "...#ww###  ---#--###"
      "....wwwww  ---------"
      "#.###D###  #-###D###" },
    { "ALL YOU CAN EAT", "", "dArddluurAluuuurrdABdlddABuABurAurrddBldddr", "dArddluurAluuuurrdABdlddABuABurAurrddBldAdBuBAAdrrdrll", 0, 0,
      "~#www####  -#---####"
      "~ww##..##  ---##--##"
      ".#cc..##c  -#----##-"
      ".wccc##cc  -o-^-##--"
      ".wcccccc#  @-<-----#"
      "r.~ww##c#  o---^##-#"
      "r.#www#cc  --#-S-#--"
      "rrrrDww##  --<-D-*##" },
    { "DINNER THEATRE", "", "drArrAdBdrArlBluuuAdddlluABdArrrrrrllArurur", "drArrAdBdrArlBAluuuAdddlluABdArrrrruuulBuAuABdrddArr", 2, 0,
      "#####wwww  #####----"
      "#####www#  #####---#"
      "#####www#  #####-vv#"
      "##r#..ww#  ##v#E-*-#"
      "c#rr#.cc#  @#--#---#"
      "c..ww#ccD  ----/#--D"
      "#..ww#cc#  #---v#--#"
      "rrrwccrrr  ----/----" },
    { "COPY THE MENU", "", "AAAAudAAAuAdAAABuAAAAAAuBAdAAuAdlllddd", "AAAAudAAAuAdAAABuAAAAAAuBAdAAuAAdlluldddd", 1, 0,
      "###rrrr##  ###----##"
      "##rrrrr##  ##----N##"
      "##rrrrrr#  ##----mv#"
      "##rrrrrrc  ##>--*---"
      "##rrrrr.B  ##>------"
      "#rrrrrr.w  #-----^-@"
      "###rrrr##  ###----##"
      "#####D###  #####D###" },
    { "PAINTED LANTERN", "", "ulldlluAdrruruuuuuBuArrdArrABAlAdlllllAllu", "ulldlluAdrruruuuuuBuArrdArrABAlddArlBulllllAllu", 3, 0,
      "#wrrrrr##  #------##"
      "Dw##_ccc.  Dv##-s---"
      "_ww__cc..  --------<"
      "_###.#rrr  -###-#s-*"
      "###..###.  ###--###-"
      "#.##.....  #-##--<--"
      "#.#___##.  #-#---##-"
      "__ww#rrr.  ----#@-<-" },
    { "SHADOW PUPPET", "", "rABlAuluuAlddrdAuuuAlddrArlBdrrABlAluuuAldrrruuuuur", "rABlAuluuAlddrdAuuuAlddrArlBdrrABlAluuuAldrrruuuulrddddrruArrBuuuAulll", 3, 0,
      "###.D...#  ###-D---#"
      "##..###.#  ##--###*#"
      "###.##ww#  ###-##--#"
      ".##.###cc  v##-###--"
      "..#.#cccc  --#-#----"
      ".rw...ccc  ------<e-"
      ".wwc##ccc  ---<##>--"
      "#rrc##ccc  #-@-##--m" },
    { "ROADWORKS", "", "ddrddAuruurBlddAlBullluldddddABuABuAuurrrrddBrrruru", "ddrddAuruurBlddAlBullluldddddABuABuAuurrrrddBrrrAurdddlruuuu", 0, 0,
      "###.#####  ###@#####"
      "rr#.#cc##  --#-#--##"
      "rrr..cc#D  o-----<#D"
      "c###..#rr  -###--#--"
      "c##ccc.rr  -##s-o---"
      "~~cccc.#r  ----<^-#-"
      "wwccccccr  ------^*-"
      "##cc####r  ##--####-" },
    { "POWER CUT", "", "luuuABuruABlldddrABurArABAAruAdrdddddAurruru", "luuuABuruABlldddrABurArABArArrudllBuAddrddddAurruru", 3, 0,
      "wwwrr#w##  ---v-#*##"
      "w#^.wwww#  -#-----s#"
      "w#^.wwww#  -#->----#"
      "v^^#ww##D  ---#--##D"
      "vcc##w#ww  --^##-#--"
      "..cccrrww  --------<"
      "..###ww##  -i###i-##"
      "..rr##ww#  --@-##--#" },
    { "SPOTLIGHTS", "", "ArrAruArBruuAuuulullBrddABurrddddAdBlldAlluulluuurulu", "ArrAruArBruuAuuulullBrddABurrddddAdBlldlluulluAulBrurulu", 1, 0,
      "##D##rrr#  ##D##---#"
      "ccc.#rrrr  ----#>---"
      "#ww.www#r  #s/--<-#-"
      "#..##ww#r  #*-##--#-"
      "##.##w##r  ##-##-##-"
      "##www#.#c  ##---#s#-"
      "####w#..c  ####-#---"
      "###wwrr..  ###@`---^" },
    { "SINK OR SWIM", "", "lAldlddlBrddlAlBrrAuuuurrrrArdBdllddldrrdrur", "lAldlddddlluAdrruuludABrddlAlBrrAuuuurrrrArdBdllddldrrdrur", 1, 0,
      "#cccrw##.  #-i-o@##-"
      "#cccrw...  #>-------"
      "ccr###..#  >*-###v-#"
      "crr~~rrr#  ^-------#"
      "c#r##rr##  -#-##o-##"
      "..r#ww~~#  ---#----#"
      "###www..D  ###-----D"
      "###w##..#  ###-##--#" },
    { "GARDEN WALL", "", "lAullldABurrrdrAlullllullldABurrABlABlddArdrdrrrddd", "lAullldABurrrdrAlullllullldABurrABlABlddArdrdrrrrrdddll", 3, 0,
      "rr..##cc#  ----##--#"
      "ww..bbcc#  -^v-----#"
      "cc~~..#cr  -o---^#-@"
      "#ccr####r  #---####>"
      "##rrwwwww  ##-o-----"
      "##r#wwwww  ##-#-----"
      "#####wwww  #####----"
      "#####Dww#  #####D-*#" },
    { "BRIDGE BUILDERS", "", "rABuuruAuluurulllddddBlABldldABurrAllluulABrddrrrullluluu", "rABuuruAuluurulllddddBlABldldABurrAllluulABrdrdABurrrAuuulrdddllllBuluu", 1, 0,
      "####cc~rr  ####-----"
      "D###cc#rr  D###*-#--"
      "w~~#~c#rr  ---#--#o-"
      "wr##~c#rr  --##--#--"
      "wr...r##r  >-----##-"
      "#cccrr#..  #---m<#--"
      "##www##..  ##--<##--"
      "###wwww.#  ###^--@-#" },
    { "CROOKED BRIDGE", "", "lllAullulBdrBldllABrABrABurrrdrrrAllluulluuuuru", "lllAullulBdrBldllABrABrABurrrdrrrAllluulluuuurrrurrdlllllllrrru", 2, 0,
      "##~#D#rrr  ##-#D#---"
      "..~cccrrr  -*--o----"
      "#.#ccc#rr  #-#--<#--"
      "###~~####  ###--####"
      "##r....#c  ##v----#-"
      "#cr....#c  #v-`---#-"
      ".crrrr##c  >-----##-"
      ".cr##rwwc  ---##---@" },
    { "CANAL WORKS", "", "rBuAulurdBruAuulrrdldrrArdrdddAluuuuuruull", "rBuAulurdBruAuulrrdldrrArdrArBddAuBllddAluuuuuruull", 0, 0,
      "###^^#Drr  ###--#D--"
      "#^^^^###_  #----###-"
      "#^cc##~r_  #--o##---"
      "wwccww~rr  -^------<"
      "wwc##wcc.  ---##---v"
      "www###__.  -o-###---"
      "#w####>>.  #-####--*"
      ".___rrrr#  @--->---#" },
    { "STORM DRAIN", "", "ldArdrrrdrrBllllddABuABuABluuuuAddrrrdrrrur", "ldArdrrrdrrBllllddABuABuABluuuuAddrrrdrrruAAuABulrrAdd", 2, 0,
      "cc#__#.r.  -@#--#*--"
      "rr#__..r.  --#---^--"
      "#__^v##.D  #----##iD"
      "ww#^vrrc#  --#-----#"
      "#__v>wcc#  #-----<-#"
      "#..##w#c#  #^-##-#^#"
      "##wwww###  ##---^###"
      "##wwww###  ##----###" },
    { "THREE OF A KIND", "", "ldABuArrrAdrrArdduBulllllldlABuArrrrAdrrArdBullAlllddrddBullll", "ldABuArrrAdrrArdduBulllllldlABuArrrrAdrrArdBullAlllddrddBuluurddllllu", 3, 0,
      "#rrrv..rr  #--@---mm"
      "ccwww^rrr  ----^----"
      "###v##r#r  ###-##^#-"
      "###vv###r  ###--###-"
      "Dvvv.####  D----####"
      "v##..####  -##^-####"
      "^^^....##  ----*--##"
      "##^#....#  ##-#^---#" },
    { "FLOOD PLAIN", "", "dddArrdBuluBuluArrAruuullAlBrdArABllAlulBuuurAdrArrrrdrd", "dddArrdBuluBuluArrAruuullAlBrdArABllAddlAuuAulBuuurAdrArrrrdrd", 0, 0,
      "#rcc..###  #v----###"
      ".r#v#BB##  @-#-#--##"
      "..>v>BB##  -------##"
      "Bwvv.r^^#  ----o---#"
      "Bwvv.r#cc  ----^^#--"
      "#www####D  #---####D"
      "ccww#####  ---^#####"
      "#cwww####  #*---####" },
    { "WASHED COLOURS", "", "drdBurABurArrddABuABuAllldlAdBururABrrdABullldlllddddlA", "drdBurABurArrddABuABuAllldlAdBururABrrdABullldlllddddrrrAlddBuAdAllll", 2, 0,
      "##c#.rr..  ##@#-----"
      "#cc_...B^  #----^---"
      "#c#_...B^  #-#-^-^--"
      "#ww....##  #---<--##"
      "__###.##.  --###-##-"
      "vvv>b....  -----*---"
      "v###b####  -###-####"
      "D__....##  D--d---##" },
    { "TURNING TIDE", "", "uuAuBddlAldllluuullrdddAlruAluuulddrulBrrdddrdAuuuurrdddAdBdd", "uuAuBddlAldllluuullrdddAlruAluuulddrulBrrdddrdAuuuurrdddldBdrrrBuullAdBdd", 3, 0,
      "cc######c  --######-"
      "cccc###cc  --/i###v-"
      ">c>ww##cc  ----<##--"
      "<<<c##wwr  ----##---"
      "cvrr<ww#r  >----/-#@"
      "#wwr##w##  #---##-##"
      "..<>ccwww  ->---*---"
      "###D###ww  ###D###--" },
    { "DARK REFLECTION", "", "AAAllAuluAdlldAlluuBruAurrBlBlddAlddrBruABdlluuruuururu", "AAAllAuluAdlldAlluuBruAurrBlBlddAlddrBruABdlluuruuururrrrrrddduuulllllu", 3, 0,
      "#wwD#..##  #-vD#--##"
      "##b......  ##-------"
      "#rbr#....  #--^#----"
      "#rrr##...  #---##---"
      "#rrr####.  #-<-####*"
      "..r#b###.  --/#-###-"
      "..ccbrr##  ->-----##"
      "...##wrr#  ---##-i@#" },
    { "LAST SUPPER", "", "ldllArrurrrddrddrABlAdddAuullllBAlBAArrrAdlldl", "ldllArrurrrddrddrABlAdddAuullllBAlBAAArrrrAdBlAdulldl", 1, 0,
      ".#_wwww##  -#-@---##"
      ".__##_###  ---##-###"
      "#__#__c##  #--#---##"
      "####_#c##  ####-#-##"
      "######_c#  ######--#"
      "c_rrcc_c#  -------<#"
      "ccc....c#  -------<#"
      "cDrrrrrr#  ^DE^*-i<#" },
    { "MASTER BUILDER", "", "ddAllulArrlAlrdrruAllAdrruuddlldABuurrudlllulllBldldABuuruul", "ddAllulArrlAlrdrruAllAdrruuddlldABuurrudlllulllBldldABuuruuurrrudllldl", 2, 0,
      "#_##c####  #-##*####"
      "#_cccccc#  #-------#"
      "Dcc#####~  D-<#####-"
      "#..#c###~  #--#-###-"
      "ww__cc##c  ----m-##@"
      "__###c_cc  --###--o-"
      "rr###~_rr  -^###----"
      "###rr~ww#  ###->--^#" },
    { "TRICK MIRRORS", "", "BullAuurrdAdllAuuuAuuurAdduulAddddddrABrArrrrdrrABluur", "BullAuurrdAdllAuuuAuuurAdduulAddddddrABrArrrrdrrABluuuuruulddddr", 2, 0,
      ".ww#####r  ---#####-"
      ".www###rr  ---<###*-"
      "..####rrr  --####---"
      ".#####rrr  -#####---"
      "rrrr##rr#  ---<##--#"
      "r#c####rD  -#-####-D"
      "rwcccccr.  --/m/---<"
      "#wc###cc.  #^@###---" },
    { "THE GREAT DISGUISE", "", "AurdddBBBuuuAAArlludrdlurdAurddurAAABldAlluurrddAAlrlrBuruuAururABrddlddr", "AurdddBBBuuuAAArlludrdlurdAurddurAAABldAlluurrddAAlrlrBuruuAururABrddlddlluuddrrr", 2, 0,
      "####>>>rr  ####-----"
      "###._wwww  ###---<>-"
      "__#.#w#ww  --#-#*#--"
      "cc_www#w#  ----<-#-#"
      "cbbwwww_D  @---<m--D"
      ".bbw###_#  ---<###-#"
      ".b#####__  --#####--"
      "#######_#  #######-#" },
};
#define NLEVEL 120
#endif
