#include "audit.h"
#include "menu.h"
#include "settings.h"

const s32 backup_version = 0xA3100470;
const Settings settings_default = {
    4, { 1, 1 }, { 1, 1 }, 1, { 1, 1 }, 0, 0, JAPAN, 1, 0x100, 0, 5, 4, 0x80, 1, 3, 1,
};
const Audit audit_empty = { 0, { 0 }, 0, 0, 0, { 0, 0 }, { 0, 0 }, { 0, 0 }, 0, 0xFFFFFFFF };
const Histogram histogram_empty = { { 0 } };
const u16 country_page_code = 0x29A9;
const u8 countries_allowed = 1 << JAPAN | 1 << USA | 1 << EXPORT | 1 << AUSTRALIA;
const s32 test_menu_count = 11;
const char *const test_menu_items[] = {
    "MEMORY TEST\n\n", "INPUT TEST\n\n", "OUTPUT TEST\n\n", "SOUND TEST\n\n", "C.R.T. TEST\n\n",
    "GAME ASSIGNMENTS\n\n", "COIN ASSIGNMENTS\n\n", "AIM SET\n\n", "BOOKKEEPING\n\n",
    "BACKUP DATA CLEAR\n\n", "EXIT\n\n",
};
const Label menu_labels[] = {
    { 17, 40, 0, "PRESS TEST BUTTON TO CONTINUE" },
    { 17, 40, 0, "  PRESS TEST BUTTON TO EXIT  " },
    { 24, 5, 0, "C.R.T. TEST 1/2" },
    { 26, 18, 0, "COMPLETED" },
    { 26, 8, 0, "TEST MENU" },
    { 18, 40, 0, "SELECT WITH SERVICE BUTTON\n\n\n  AND PRESS TEST BUTTON" },
    { 18, 40, 0, " SELECT WITH SERVICE BUTTON\n\n\nAND PRESS TEST BUTTON TO EXIT" },
    { 24, 13, 0, "TESTING NOW" },
    { 24, 5, 0, "SOUND TEST" },
    { 22, 2, 0, "GAME ASSIGNMENTS" },
    { 22, 5, 0, "COIN ASSIGNMENTS" },
    { 23, 8, 0, "MANUAL SETTING" },
    { 24, 5, 0, "BOOKKEEPING 1/2" },
    { 24, 3, 0, "MEMORY TEST" },
    { 23, 5, 0, "BACKUP DATA CLEAR" },
    { 23, 15, 0, "EXIT TEST MODE" },
    { 17, 8, 1, "          CAUTION\n\n\n\n\nYOU HAVE EXCEEDED THE EEPROM'S\n\n\nWRITING FREQUENCY LIMIT OF    \n\n\n10,000 TIMES.                 \n\n" },
    { 22, 5, 0, "COUNTRY SELECT MODE" },
    { 12, 40, 0, "PRESS TEST AND SERVICE BUTTON TO EXIT" },
};
