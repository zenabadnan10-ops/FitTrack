// Ids3.h - control ids for Member 3 screens (kept apart from Member 1's Ids.h)
#pragma once

enum Member3Ids {
    ID_NAV_PLANNER = 611, ID_NAV_SCHEDULE, ID_NAV_HIER,

    // Weekly planner
    ID_PL_PREV = 701, ID_PL_NEXT, ID_PL_NEWWEEK, ID_PL_FROMREC, ID_PL_DELWEEK,
    ID_PL_DAY0 = 710,    // day chips 710..716
    ID_PL_CAT = 720, ID_PL_EX, ID_PL_SETS, ID_PL_REPS, ID_PL_DUR,   // drop-downs
    ID_PL_ADD = 725, ID_PL_UPDATE, ID_PL_REMOVE, ID_PL_TOGGLE, ID_PL_REST, ID_PL_UP, ID_PL_DOWN,
    ID_PL_ROW0 = 740,    // exercise rows 740..746

    // Workout schedule
    ID_SC_DAY0 = 760,    // day chips 760..766
    ID_SC_COMPLETENEXT = 770, ID_SC_EDITDAY, ID_SC_DAYDONE, ID_SC_RESET,

    // Hierarchy visualizer
    ID_HI_SEARCH_EDIT = 780, ID_HI_CHOICE, ID_HI_FIND, ID_HI_CLEAR, ID_HI_INSERT, ID_HI_UPDATE,
    ID_HI_DELETE, ID_HI_EXPALL, ID_HI_COLALL, ID_HI_UP, ID_HI_DOWN, ID_HI_PRE, ID_HI_POST, ID_HI_LEVEL,
    ID_HI_ROW0 = 800     // tree rows 800..814
};
