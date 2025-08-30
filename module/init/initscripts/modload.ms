=0  TYPE: !                                                 // Entry 0 (first),             Type: Script header.
    LONGNAME, 'Module Loader'                               //  Simple,                     Name of the script
        DESC, 'Loads modules for the operating system'      //  almost ASM-esque syntax.    Description of said script
        ATHR, 'lafisad'                                     //  The author of the script
        VERS, 0                                             //  The current version.
        CTGR, 'SYS', 'CORE'                                 //  Categories. This is a SYSTEM and a CORE script. 
    SHRTNAME, 'modload'
-0                                               

=1  TYPE: @                                                 // @ = LOADER, the fun of modScript is that there are sublanguages for every script type. | ! is only a header, there it is just a very specifying language.
        >[0]                                                // PUSHed into 'Module Loader' or 'modload', like the process of modload                 
            SETLOOP -> EOL                                  // Setting a loop until EOL.
            IN:[|datalists|]                                // This is going to be a process IN the given file.
                   >[modlist]                               // This should make sense. We are going to PUSH the following data into one of the lists in the upper .msl [modscriptlist] file.
                    FIND:[ 
                         LONGNAME
                         DESC
                         ATHR
                         VERS
                         CTGR
                         SHRTNAME
                    ]
                    FROM:[~module] +                          // From the folder "module", '~' specifies that a folder is meant.  
                    GET (*)                                   // Get all the data
                    PUSH -> |datalists|

            

        






