#include "prop.h"
#include "translate.h"

#define DEGREES(angle) ((s32)((angle) * 65535.0 / 360.0))

void la_props_create(void)
{
    prop_create_id(200.0f, 7.0f, -970.0f, 0, 0, 0, 0, PROP_ROBOT);
    prop_create_id(1030.0f, 7.0f, -1916.0f, 0, 0, 0, 0, PROP_ROBOT);
    prop_create_id(-285.0f, 9.5f, 770.0f, 0, DEGREES(270), 0, 0, PROP_NEWSPAPER_BOX_1);
    prop_create_id(1030.0f, 10.5f, -1872.0f, 0, 0, 0, 0, PROP_NEWSPAPER_BOX_2);
    prop_create_id(-298.0f, 10.5f, 770.0f, 0, DEGREES(270), 0, 0, PROP_NEWSPAPER_BOX_2);
    prop_create_id(1030.0f, 10.0f, -1884.0f, 0, 0, 0, 0, PROP_NEWSPAPER_BOX_3);
    prop_create_id(-310.0f, 10.0f, 770.0f, 0, DEGREES(270), 0, 0, PROP_NEWSPAPER_BOX_3);
    prop_create_id(1030.0f, 7.0f, -1895.0f, DEGREES(90), 0, 0, 0, PROP_BASKET_1);
    prop_create_id(-1114.0f, 2.5f, 450.0f, 0, DEGREES(352), 0, 0, PROP_BASKET_2);
    prop_create_id(-1167.82f, 2.5f, 112.156f, 0, DEGREES(45), 0, 0, PROP_BASKET_2);
    prop_create_id(-1120.15f, 2.5f, -286.091f, 0, DEGREES(140), 0, 0, PROP_BASKET_2);
    prop_create_id(-1022.59f, 5.5f, -349.166f, 0, DEGREES(160), 0, 0, PROP_BASKET_2);
    prop_create_id(215.0f, 7.0f, 970.0f, DEGREES(90), 0, 0, 0, PROP_BASKET_1);
    prop_create_id(1030.0f, 9.5f, -1860.0f, 0, 0, 0, 0, PROP_NEWSPAPER_BOX_1);
    prop_create_id(-1030.0f, 10.5f, -749.58f, 0, 0, 0, 0, PROP_NEWSPAPER_BOX_2);
    prop_create_id(-1030.0f, 9.5f, -737.58f, 0, 0, 0, 0, PROP_NEWSPAPER_BOX_1);
}

void alcatraz_props_create(void)
{
    prop_create_id(-995.0f, 105.0f, -975.0f, 0, 0, 0, 0, PROP_BARREL_1);
    prop_create_id(-906.5f, 105.0f, -861.5f, 0, 0, 0, 0, PROP_BARREL_1);
    prop_create_id(-1120.0f, 105.0f, -625.0f, 0, 0, 0, 0, PROP_BARREL_1);
    prop_create_id(-1290.0f, 105.0f, -625.0f, 0, 0, 0, 0, PROP_BARREL_1);
    prop_create_id(-1275.0f, 105.0f, -625.0f, 0, 0, 0, 0, PROP_BARREL_1);
    prop_create_id(-1215.0f, 105.0f, -975.0f, 0, 0, 0, 0, PROP_BARREL_1);
    prop_create_id(-909.0f, 104.0f, -848.0f, 0, DEGREES(37.5), 0, 0, PROP_BARREL_2);
    prop_create_id(-1066.0f, 104.0f, -852.0f, 0, DEGREES(302), 0, 0, PROP_BARREL_2);
    prop_create_id(-981.0f, 104.0f, -611.0f, 0, DEGREES(37.5), 0, 0, PROP_BARREL_2);
}

void vegas_props_create(void)
{
    prop_create_id(-226.226f, 3.0f, 703.269f, 0, 0, 0, 0, PROP_BIN);
    prop_create_id(-271.573f, 3.0f, 1111.52f, 0, 0, 0, 0, PROP_BIN);
    prop_create_id(-229.913f, 3.0f, 1704.41f, 0, 0, 0, 0, PROP_BIN);
    prop_create_id(-230.652f, 3.0f, 2793.04f, 0, 0, 0, 0, PROP_BIN);
    prop_create_id(229.844f, 3.0f, 994.832f, 0, 0, 0, 0, PROP_BIN);
    prop_create_id(228.929f, 3.0f, 1606.72f, 0, 0, 0, 0, PROP_BIN);
    prop_create_id(232.806f, 3.0f, 2488.34f, 0, 0, 0, 0, PROP_BIN);
    prop_create_id(519.974f, 1.60408f, 2432.52f, 0, 0, 0, 0, PROP_BIN);
    prop_create_id(226.419f, 3.0f, 360.306f, 0, 0, 0, 0, PROP_BIN);
    prop_create_id(-292.586f, 3.0f, 3186.74f, 0, 0, 0, 0, PROP_BIN);
    prop_create_id(294.834f, 3.0f, 2884.53f, 0, 0, 0, 0, PROP_BIN);
    prop_create_id(289.368f, 3.0f, 3372.59f, 0, 0, 0, 0, PROP_BIN);
    prop_create_id(234.66f, 3.0f, 3563.33f, 0, 0, 0, 0, PROP_BIN);
    prop_create_id(247.632f, 3.0f, 2754.91f, 0, 0, 0, 0, PROP_BIN);
    prop_create_id(-292.478f, 3.0f, 4302.68f, 0, 0, 0, 0, PROP_BIN);
    prop_create_id(-226.774f, 3.0f, 4813.85f, 0, 0, 0, 0, PROP_BIN);
    prop_create_id(-291.876f, 3.0f, 5601.11f, 0, 0, 0, 0, PROP_BIN);
    prop_create_id(387.125f, 3.0f, 4020.81f, 0, DEGREES(315), 0, 0, PROP_BIN);
    prop_create_id(224.976f, 3.0f, 5341.57f, 0, 0, 0, 0, PROP_BIN);
    prop_create_id(227.004f, 3.0f, 3949.33f, 0, 0, 0, 0, PROP_BIN);
    prop_create_id(-270.435f, 3.0f, 1684.85f, 0, DEGREES(90), 0, 0, PROP_BENCH);
    prop_create_id(362.594f, 3.0f, 1636.2f, 0, DEGREES(270), 0, 0, PROP_BENCH);
    prop_create_id(362.594f, 3.0f, 1604.87f, 0, DEGREES(270), 0, 0, PROP_BENCH);
    prop_create_id(-264.312f, 3.0f, 384.599f, 0, DEGREES(90), 0, 0, PROP_BENCH);
    prop_create_id(-292.43f, 3.0f, 3167.75f, 0, DEGREES(90), 0, 0, PROP_BENCH);
    prop_create_id(-292.43f, 3.0f, 3333.55f, 0, DEGREES(90), 0, 0, PROP_BENCH);
    prop_create_id(289.581f, 3.0f, 3341.49f, 0, DEGREES(90), 0, 0, PROP_BENCH);
    prop_create_id(289.581f, 3.0f, 3075.61f, 0, DEGREES(90), 0, 0, PROP_BENCH);
    prop_create_id(382.846f, 3.0f, 3990.18f, 0, DEGREES(270), 0, 0, PROP_BENCH);
    prop_create_id(382.846f, 3.0f, 3964.03f, 0, DEGREES(270), 0, 0, PROP_BENCH);
    prop_create_id(226.54f, 3.0f, 351.342f, 0, 0, 0, 0, PROP_PLANTER);
    prop_create_id(-225.958f, 3.0f, 692.837f, 0, 0, 0, 0, PROP_PLANTER);
    prop_create_id(-229.466f, 3.0f, 1110.25f, 0, 0, 0, 0, PROP_PLANTER);
    prop_create_id(-230.568f, 3.0f, 2783.37f, 0, 0, 0, 0, PROP_PLANTER);
    prop_create_id(233.219f, 3.0f, 2477.18f, 0, 0, 0, 0, PROP_PLANTER);
    prop_create_id(228.941f, 3.0f, 1618.27f, 0, 0, 0, 0, PROP_PLANTER);
    prop_create_id(519.952f, 1.49138f, 2230.82f, 0, 0, 0, 0, PROP_PLANTER);
    prop_create_id(-292.779f, 3.0f, 3313.02f, 0, 0, 0, 0, PROP_PLANTER);
    prop_create_id(289.346f, 3.0f, 3362.69f, 0, 0, 0, 0, PROP_PLANTER);
    prop_create_id(247.946f, 3.0f, 2765.82f, 0, 0, 0, 0, PROP_PLANTER);
    prop_create_id(234.799f, 3.0f, 3573.24f, 0, 0, 0, 0, PROP_PLANTER);
    prop_create_id(-292.605f, 3.0f, 4311.79f, 0, 0, 0, 0, PROP_PLANTER);
    prop_create_id(-226.818f, 3.0f, 4824.02f, 0, 0, 0, 0, PROP_PLANTER);
    prop_create_id(-291.83f, 3.0f, 5590.75f, 0, 0, 0, 0, PROP_PLANTER);
    prop_create_id(227.116f, 3.0f, 3959.45f, 0, 0, 0, 0, PROP_PLANTER);
    prop_create_id(224.98f, 3.0f, 5331.23f, 0, 0, 0, 0, PROP_PLANTER);
    prop_create_id(-58.0f, 3.0f, 2720.0f, 0, 0x26EC, 0, 0, PROP_CASE);
    prop_create_id(-72.0f, 3.0f, 2700.0f, 0, 0xB130, 0, 0, PROP_CASE);
    prop_create_id(-23.0f, 3.0f, 2680.0f, 0, 0x9200, 0, 0, PROP_CASE);
    prop_create_id(-43.0f, 3.0f, 2660.0f, 0, 0x1010, 0, 0, PROP_CASE);
    prop_create_id(-35.0f, 3.0f, 2640.0f, 0, 0xD3C3, 0, 0, PROP_CASE);
    prop_create_id(70.0f, 4.0f, 2610.0f, 0x4000, 0x2000, 0, 0, PROP_CASE);
    prop_create_id(80.0f, 4.0f, 2600.0f, 0x4000, 0x2000, 0, 0, PROP_CASE);
    prop_create_id(90.0f, 4.0f, 2590.0f, 0x4000, 0x2000, 0, 0, PROP_CASE);
    prop_create_id(100.0f, 4.0f, 2580.0f, 0x4000, 0x2000, 0, 0, PROP_CASE);
    prop_create_id(110.0f, 4.0f, 2570.0f, 0x4000, 0x2000, 0, 0, PROP_CASE);
}
