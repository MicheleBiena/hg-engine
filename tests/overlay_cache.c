#include <assert.h>

#include "types.h"
#include "overlay.h"
#include "constants/file.h"

// Host-side model of the overlay table: overlay 6 conflicts with damage code.
static PMiLoadedOverlay sTable[MAX_ACTIVE_OVERLAYS];
static int sLoads[256];
static int sFrees[256];

u32 GetOverlayLoadDestination(u32 id)
{
    (void)id;
    return 0;
}

PMiLoadedOverlay *GetLoadedOverlaysInRegion(u32 region)
{
    (void)region;
    return sTable;
}

void FreeOverlayAllocation(PMiLoadedOverlay *entry)
{
    sFrees[entry->id]++;
    entry->active = FALSE;
}

u32 CanOverlayBeLoaded(u32 id)
{
    for (int i = 0; i < MAX_ACTIVE_OVERLAYS; i++) {
        if (sTable[i].active && (sTable[i].id == id || (sTable[i].id == OVERLAY_CALCBASEDAMAGE && id == 6))) {
            return FALSE;
        }
    }
    return TRUE;
}

u32 FS_SetDefaultDMA(u32 mode)
{
    return mode;
}

u32 LoadOverlayNormal(u32 mode, u32 id)
{
    (void)mode;
    sLoads[id]++;
    return TRUE;
}

u32 LoadOverlayNoInit(u32 mode, u32 id)
{
    return LoadOverlayNormal(mode, id);
}

u32 LoadOverlayNoInitAsync(u32 mode, u32 id)
{
    return LoadOverlayNormal(mode, id);
}

void GF_AssertFail(void)
{
    assert(0);
}

int main(void)
{
    assert(LoadDamageCalculationOverlay(OVERLAY_CALCBASEDAMAGE, 2));
    assert(sLoads[OVERLAY_CALCBASEDAMAGE] == 1);
    ReleaseDamageCalculationOverlay(OVERLAY_CALCBASEDAMAGE);

    // Repeated calculations reuse the same resident overlay.
    assert(LoadDamageCalculationOverlay(OVERLAY_CALCBASEDAMAGE, 2));
    assert(sLoads[OVERLAY_CALCBASEDAMAGE] == 1);
    ReleaseDamageCalculationOverlay(OVERLAY_CALCBASEDAMAGE);

    assert(HandleLoadOverlay(6, 2));
    assert(sFrees[OVERLAY_CALCBASEDAMAGE] == 1);
    UnloadOverlayByID(6);

    // A conflict cannot evict a nested or active calculation.
    assert(LoadDamageCalculationOverlay(OVERLAY_CALCBASEDAMAGE, 2));
    assert(LoadDamageCalculationOverlay(OVERLAY_CALCBASEDAMAGE, 2));
    assert(sLoads[OVERLAY_CALCBASEDAMAGE] == 2);
    assert(!HandleLoadOverlay(6, 2));
    ReleaseDamageCalculationOverlay(OVERLAY_CALCBASEDAMAGE);
    assert(!HandleLoadOverlay(6, 2));
    ReleaseDamageCalculationOverlay(OVERLAY_CALCBASEDAMAGE);
    assert(HandleLoadOverlay(6, 2));
    assert(sFrees[OVERLAY_CALCBASEDAMAGE] == 2);
    UnloadOverlayByID(6);

    assert(LoadDamageCalculationOverlay(OVERLAY_CALCBASEDAMAGE, 2));
    ReleaseDamageCalculationOverlay(OVERLAY_CALCBASEDAMAGE);
    UnloadOverlayByID(OVERLAY_BATTLE_EXTENSION);
    assert(sFrees[OVERLAY_CALCBASEDAMAGE] == 3);
    assert(!IsOverlayLoaded(OVERLAY_CALCBASEDAMAGE));
    return 0;
}
