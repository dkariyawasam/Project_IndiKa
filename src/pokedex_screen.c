#include "global.h"
#include "gflib.h"
#include "util.h"
#include "graphics.h"
#include "m4a.h"
#include "scanline_effect.h"
#include "task.h"
#include "new_menu_helpers.h"
#include "event_data.h"
#include "list_menu.h"
#include "menu_indicators.h"
#include "overworld.h"
#include "strings.h"
#include "menu.h"
#include "pokedex_screen.h"
#include "data.h"
#include "pokedex.h"
#include "trainer_pokemon_sprites.h"
#include "decompress.h"
#include "constants/songs.h"
#include "constants/sound.h"
#include "pokedex_area_markers.h"
#include "wild_pokemon_area.h"
#include "ui_hint_header.h"
#include "field_specials.h"
#include "item.h"
#include "text_window.h"
#include "constants/items.h"

#define TAG_AREA_MARKERS 2001
#define TAG_APEX_MARKER 2003
// Category pages use fixed OBJ palettes 0-4 for their existing UI.
#define PAL_APEX_MARKER 5

enum TextMode {
    TEXT_LEFT,
    TEXT_CENTER,
    TEXT_RIGHT
};

struct PokedexScreenData
{
    u8 taskId;
    u8 state;
    u8 data[2];
    u8 areaMarkersTaskId;
    bool8 rewardPageDimmed;
    u8 rewardHeaderPulseTimer;
    u8 rewardFooterRevealWidth;
    u8 rewardFooterHold;
    bool8 rewardFooterRetracting;
    u8 completionBallSpriteId;
    u8 rewardReceipt;
    s32 selectedHabitat;
    u32 unlockedCategories;
    u32 modeSelectInput;
    u16 modeSelectItemsAbove;
    u16 modeSelectCursorPos;
    u8 modeSelectWindowId;
    u8 selectionIconWindowId;
    u8 dexCountsWindowId;
    u8 modeSelectListMenuId;
    u16 pageSpecies[4];
    u8 formArrowTaskId;
    u16 formArrowPosition;
    u16 formArrowSpecies;
    u8 categoryMonWindowIds[4];
    u8 categoryMonInfoWindowIds[4];
    u8 categoryFormDotWindowIds[4];
    u8 categoryApexMarkerSpriteIds[4];
    u8 category;
    u8 firstPageInCategory;
    u8 lastPageInCategory;
    u8 pageNum;
    u8 numMonsOnPage;
    u8 categoryCursorPosInPage;
    u8 categoryPageSelectionCursorTimer;
    u8 parentOfCategoryMenu;
    u32 characteristicMenuInput;
    u16 kantoOrderMenuItemsAbove;
    u16 kantoOrderMenuCursorPos;
    u16 characteristicOrderMenuItemsAbove;
    u16 characteristicOrderMenuCursorPos;
    u16 nationalOrderMenuItemsAbove;
    u16 nationalOrderMenuCursorPos;
    u8 numericalOrderWindowId;
    u8 orderedListMenuTaskId;
    u8 dexOrderId;
    struct ListMenuItem * listItems;
    u16 orderedDexCount;
    u8 windowIds[0x10];
    u16 dexSpecies;
    u16 * bgBufsMem;
    u8 scrollArrowsTaskId;
    u8 categoryPageCursorTaskId;
    u16 modeSelectCursorPosBak;
    u16 numSeenKanto;
    u16 numOwnedKanto;
    u16 numSeenNational;
    u16 numOwnedNational;
};

struct PokedexScreenWindowGfx
{
    const u32 * tiles;
    const u16 * pal;
};

struct PokedexCategoryPage
{
    const u16 * species;
    u8 count;
};

EWRAM_DATA static struct PokedexScreenData * sPokedexScreenData = NULL;

static const struct OamData sOamData_SizeComparisonTrainer =
{
    .shape = SPRITE_SHAPE(64x64),
    .size = SPRITE_SIZE(64x64)
};

static bool8 DexScreen_PageIsOwned(void);
static bool8 DexScreen_PageRewardClaimed(void);
static void DexScreen_DrawPageRewardFooter(void);
static void DexScreen_AnimateRewardFooter(void);
static bool8 DexScreen_HabitatReady(u8 category);
static void DexScreen_ClaimHabitatReward(void);
static void DexScreen_UpdateHabitatHeader(void);
static void DexScreen_ClaimPageReward(void);
static void Task_PokedexScreen(u8 taskId);
static void DexScreen_InitGfxForTopMenu(void);
static void Task_DexScreen_NumericalOrder(u8 taskId);
static void DexScreen_InitGfxForNumericalOrderList(void);
static void Task_DexScreen_CharacteristicOrder(u8 taskId);
static void DexScreen_CreateCharacteristicListMenu(void);
static u16 DexScreen_CountMonsInOrderedList(u8 orderIdx);
static void DexScreen_InitListMenuForOrderedList(const struct ListMenuTemplate * template, u8 order);
static u8 DexScreen_CreateDexOrderScrollArrows(void);
static void DexScreen_DestroyDexOrderListMenu(u8 order);
static void Task_DexScreen_CategorySubmenu(u8 taskId);
static int DexScreen_InputHandler_GetShoulderInput(void);
static void Task_DexScreen_ShowMonPage(u8 taskId);
static bool32 DexScreen_TryScrollMonsVertical(u8 direction);
static void DexScreen_RemoveWindow(u8 *windowId_p);
static void DexScreen_AddTextPrinterParameterized(u8 windowId, u8 fontId, const u8 *str, u8 x, u8 y, u8 colorIdx);
static void DexScreen_PrintNum3RightAlign(u8 windowId, u8 fontId, u16 num, u8 x, u8 y, u8 colorIdx);
static void DexScreen_PrintMonDexNo(u8 windowId, u8 fontId, u16 species, u8 x, u8 y);
static u16 DexScreen_GetDexCount(u8 caseId, bool8 whichDex);
static void DexScreen_PrintHeaderControlInfo(const u8 *src);
static s16 DexScreen_FindAdjacentPage(s8 direction);
static void DexScreen_UpdatePageHeader(void);
static void DexScreen_DestroyCategoryPageMonIconAndInfoWindows(void);
static bool8 DexScreen_CreateCategoryListGfx(bool8 justRegistered);
static void DexScreen_CreateCategoryPageSelectionCursor(u8 cursorPos);
static void DexScreen_UpdateCategoryPageCursorObject(u8 taskId, u8 cursorPos, u8 numMonsInPage);
static bool8 DexScreen_FlipCategoryPageInDirection(u8 direction);
static bool8 DexScreen_IsApexSpecies(u16 species);
static void DexScreen_CreateApexNameTagMarker(u8 slot, s16 x, s16 y);
static void DexScreen_SetApexMarkersVisible(bool8 visible);
static void DexScreen_DrawCategoryPageMonBackdrop(u16 species, u8 slot, u8 numSlots);
void DexScreen_DexPageZoomEffectFrame(u8 bg, u8 scale);
static u8 DexScreen_DrawMonDexPage(bool8 justRegistered);
static void DexScreen_DrawBaseStatsPage(void);
static void DexScreen_RemoveBaseStatsPage(void);
u8 RemoveDexPageWindows(void);
u8 DexScreen_DrawMonAreaPage(void);
static bool8 DexScreen_IsPageUnlocked(u8 category, u8 pageNum);
static bool8 DexScreen_IsCategoryUnlocked(u8 category);
static u8 DexScreen_GetPageLimitsForCategory(u8 category);
static bool8 DexScreen_LookUpCategoryBySpecies(u16 species);
u8 DexScreen_DestroyAreaScreenResources(void);
void DexScreen_CreateCategoryPageSpeciesList(u8 category, u8 pageNum);
static u8 DexScreen_PageNumberToRenderablePages(u16 page);
void DexScreen_InputHandler_StartToCry(void);
void DexScreen_PrintStringWithAlignment(const u8 *str, s32 mode);
static u16 DexScreen_CreateSizeComparisonTrainerPicSprite(s16 x, s16 y);
static void DexScreen_DestroySizeComparisonTrainerPicSprite(u16 spriteId);
static void MoveCursorFunc_DexModeSelect(s32 itemIndex, bool8 onInit, struct ListMenu *list);
static void DexScreen_DrawHabitatGrid(void);
static s32 DexScreen_ProcessHabitatGridInput(void);
static void DexScreen_DrawHabitatBall(u8 windowId, u8 left, u8 y);
static void ItemPrintFunc_OrderedListMenu(u8 windowId, u32 itemId, u8 y);
static void Task_DexScreen_RegisterNonKantoMonBeforeNationalDex(u8 taskId);
static void Task_DexScreen_RegisterMonToPokedex(u8 taskId);

bool8 DexScreen_DrawMonPicInCategoryPage(u16 species, u8 slot, u8 numSlots);
static const u16 *DexScreen_FormGroup(u16 species);
static u16 DexScreen_AdjacentForm(u16 species, s8 direction);
static bool8 DexScreen_FormFamilyOwned(u16 species);
static void DexScreen_RemoveFormArrows(void);
static void DexScreen_UpdateFormArrows(bool8 hidden);
static bool8 DexScreen_ChangeForm(s8 direction);
static void DexScreen_DrawFormDots(u8 slot, u16 species);

#include "data/pokemon_graphics/footprint_table.h"

const u32 sCategoryMonInfoBgTiles[] = INCBIN_U32("graphics/pokedex/mini_page.4bpp.lz");
const u32 sKantoDexTiles[] = INCBIN_U32("graphics/pokedex/kanto_dex_bgtiles.4bpp.lz");
const u32 sNatDexTiles[] = INCBIN_U32("graphics/pokedex/national_dex_bgtiles.4bpp.lz");
const u16 sKantoDexPalette[0x100] = INCBIN_U16("graphics/pokedex/kanto_dex_bgpals.gbapal");

const u16 sDexScreen_CategoryCursorPals[] = {
    RGB(24, 22, 17), RGB(26, 24, 20),
    RGB(26, 20, 15), RGB(27, 23, 19),
    RGB(28, 18, 15), RGB(28, 22, 19),
    RGB(30, 16, 13), RGB(29, 21, 18),
    RGB(28, 18, 15), RGB(28, 22, 19),
    RGB(26, 20, 15), RGB(27, 23, 19)
};

static const u16 sDexScreen_AlphaCategoryCursorPals[] = {
    RGB(24, 24, 13), RGB(27, 27, 17),
    RGB(25, 24, 11), RGB(28, 27, 15),
    RGB(26, 24, 10), RGB(29, 27, 14),
    RGB(27, 24, 9),  RGB(30, 27, 13),
    RGB(26, 24, 10), RGB(29, 27, 14),
    RGB(25, 24, 11), RGB(28, 27, 15)
};

const u16 sNationalDexPalette[0x100] = INCBIN_U16("graphics/pokedex/national_dex_bgpals.gbapal");
const u32 sTopMenuIconTiles_Cave[] = INCBIN_U32("graphics/pokedex/cat_icon_cave.4bpp.lz");
const u32 sTopMenuIconTiles_Urban[] = INCBIN_U32("graphics/pokedex/cat_icon_urban.4bpp.lz");
const u32 sTopMenuSelectionIconTiles_Cancel[] = INCBIN_U32("graphics/pokedex/cat_icon_cancel.4bpp.lz");
const u32 sTopMenuIconTiles_Forest[] = INCBIN_U32("graphics/pokedex/cat_icon_forest.4bpp.lz");
const u32 sTopMenuIconTiles_Grassland[] = INCBIN_U32("graphics/pokedex/cat_icon_grassland.4bpp.lz");
const u32 sTopMenuIconTiles_QuestionMark[] = INCBIN_U32("graphics/pokedex/cat_icon_qmark.4bpp.lz");
const u32 sTopMenuIconTiles_Mountain[] = INCBIN_U32("graphics/pokedex/cat_icon_mountain.4bpp.lz");
const u32 sTopMenuIconTiles_Rare[] = INCBIN_U32("graphics/pokedex/cat_icon_rare.4bpp.lz");
const u32 sTopMenuIconTiles_Sea[] = INCBIN_U32("graphics/pokedex/cat_icon_sea.4bpp.lz");
const u32 sTopMenuIconTiles_Numerical[] = INCBIN_U32("graphics/pokedex/cat_icon_numerical.4bpp.lz");
const u32 sTopMenuIconTiles_RoughTerrain[] = INCBIN_U32("graphics/pokedex/cat_icon_rough_terrain.4bpp.lz");
const u32 sTopMenuIconTiles_WatersEdge[] = INCBIN_U32("graphics/pokedex/cat_icon_waters_edge.4bpp.lz");
const u32 sTopMenuIconTiles_Type[] = INCBIN_U32("graphics/pokedex/cat_icon_type.4bpp.lz");
const u32 sTopMenuIconTiles_Lightest[] = INCBIN_U32("graphics/pokedex/cat_icon_lightest.4bpp.lz");
const u32 sTopMenuIconTiles_Smallest[] = INCBIN_U32("graphics/pokedex/cat_icon_smallest.4bpp.lz");
const u16 sTopMenuIconPals_Cave[] = INCBIN_U16("graphics/pokedex/cat_icon_cave.gbapal");
const u16 sTopMenuIconPals_Urban[] = INCBIN_U16("graphics/pokedex/cat_icon_urban.gbapal");
const u16 sTopMenuSelectionIconPals_Cancel[] = INCBIN_U16("graphics/pokedex/cat_icon_cancel.gbapal");
const u16 sTopMenuIconPals_Forest[] = INCBIN_U16("graphics/pokedex/cat_icon_forest.gbapal");
const u16 sTopMenuIconPals_Grassland[] = INCBIN_U16("graphics/pokedex/cat_icon_grassland.gbapal");
const u16 sTopMenuIconPals_QuestionMark[] = INCBIN_U16("graphics/pokedex/cat_icon_qmark.gbapal");
const u16 sTopMenuIconPals_Mountain[] = INCBIN_U16("graphics/pokedex/cat_icon_mountain.gbapal");
const u16 sTopMenuIconPals_Rare[] = INCBIN_U16("graphics/pokedex/cat_icon_rare.gbapal");
const u16 sTopMenuIconPals_Sea[] = INCBIN_U16("graphics/pokedex/cat_icon_sea.gbapal");
const u16 sTopMenuIconPals_Numerical[] = INCBIN_U16("graphics/pokedex/cat_icon_numerical.gbapal");
const u16 sTopMenuIconPals_RoughTerrain[] = INCBIN_U16("graphics/pokedex/cat_icon_rough_terrain.gbapal");
const u16 sTopMenuIconPals_WatersEdge[] = INCBIN_U16("graphics/pokedex/cat_icon_waters_edge.gbapal");
const u16 sTopMenuIconPals_Type[] = INCBIN_U16("graphics/pokedex/cat_icon_type.gbapal");
const u16 sTopMenuIconPals_Lightest[] = INCBIN_U16("graphics/pokedex/cat_icon_lightest.gbapal");
const u16 sTopMenuIconPals_Smallest[] = INCBIN_U16("graphics/pokedex/cat_icon_smallest.gbapal");
const u8 sDexScreen_CaughtIcon[] = INCBIN_U8("graphics/pokedex/caught_marker.4bpp");
const u32 sTilemap_AreaMap_Kanto[] = INCBIN_U32("graphics/pokedex/map_kanto.4bpp.lz");
const u16 sBlitTiles_WideEllipse[] = INCBIN_U16("graphics/pokedex/blit_wide_ellipse.4bpp");

#include "data/pokemon/pokedex_orders.h"

static const u8 gExpandedPlaceholder_PokedexDescription[] = _("");

#include "data/pokemon/pokedex_text.h"
#include "data/pokemon/pokedex_entries.h"

static const struct BgTemplate sBgTemplates[] = {
    {
        .bg = 0,
        .charBaseIndex = 0,
        .mapBaseIndex = 5,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 0,
        .baseTile = 0x0000
    },
    {
        .bg = 1,
        .charBaseIndex = 2,
        .mapBaseIndex = 4,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 1,
        .baseTile = 0x0000
    },
    {
        .bg = 2,
        .charBaseIndex = 2,
        .mapBaseIndex = 6,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 2,
        .baseTile = 0x0000
    },
    {
        .bg = 3,
        .charBaseIndex = 0,
        .mapBaseIndex = 7,
        .screenSize = 0,
        .paletteMode = 0,
        .priority = 3,
        .baseTile = 0x0000
    },
};

static const u8 sText_DexOKBack[] = _("{A_BUTTON}OK {B_BUTTON}BACK");
static const u8 sText_DexOK[] = _("{A_BUTTON}OK");

static const struct WindowTemplate sWindowTemplates[] = {
    {
        .bg = 0,
        .tilemapLeft = 0,
        .tilemapTop = 0,
        .width = 30,
        .height = 2,
        .paletteNum = 15,
        .baseBlock = 0x03c4
    },
    {
        .bg = 0,
        .tilemapLeft = 0,
        .tilemapTop = 18,
        .width = 30,
        .height = 2,
        .paletteNum = 15,
        .baseBlock = 0x0388
    },
    {
        .bg = 255,
        .tilemapLeft = 0,
        .tilemapTop = 0,
        .width = 0,
        .height = 0,
        .paletteNum = 0,
        .baseBlock = 0x0000
    },
};

static const struct PokedexScreenData sDexScreenDataInitialState = {
    .modeSelectItemsAbove = 1,
    .completionBallSpriteId = MAX_SPRITES,
    .modeSelectWindowId = -1,
    .selectionIconWindowId = -1,
    .dexCountsWindowId = -1,
    .pageSpecies = {-1, -1, -1, -1},
    .formArrowTaskId = TASK_NONE,
    .formArrowSpecies = SPECIES_NONE,
    .categoryMonWindowIds = {-1, -1, -1, -1},
    .categoryMonInfoWindowIds = {-1, -1, -1, -1},
    .categoryFormDotWindowIds = {-1, -1, -1, -1},
    .categoryApexMarkerSpriteIds = {MAX_SPRITES, MAX_SPRITES, MAX_SPRITES, MAX_SPRITES},
    .numericalOrderWindowId = -1,
    .windowIds = {-1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1},
    .scrollArrowsTaskId = -1,
    .categoryPageCursorTaskId = -1,
};


static const struct WindowTemplate sWindowTemplate_ModeSelect = {
    .bg = 1, .tilemapLeft = 1, .tilemapTop = 2, .width = 28, .height = 18,
    .paletteNum = 0, .baseBlock = 8
};
static const struct WindowTemplate sWindowTemplate_SelectionIcon = {
    .bg = 1, .tilemapLeft = 21, .tilemapTop = 13, .width = 8, .height = 6,
    .paletteNum = 1, .baseBlock = 512
};
static const struct WindowTemplate sWindowTemplate_DexCounts = {
    .bg = 1, .tilemapLeft = 13, .tilemapTop = 2, .width = 16, .height = 2,
    .paletteNum = 0, .baseBlock = 560
};

// Row-major grid: the original habitat order runs down each column.
static const struct ListMenuItem sHabitatGridItems[] = {
    {gText_DexCategory_GrasslandPkmn, DEX_CATEGORY_GRASSLAND},
    {gText_DexCategory_CavePkmn, DEX_CATEGORY_CAVE},
    {gText_DexCategory_ForestPkmn, DEX_CATEGORY_FOREST},
    {gText_DexCategory_MountainPkmn, DEX_CATEGORY_MOUNTAIN},
    {gText_DexCategory_WatersEdgePkmn, DEX_CATEGORY_WATERS_EDGE},
    {gText_DexCategory_RoughTerrainPkmn, DEX_CATEGORY_ROUGH_TERRAIN},
    {gText_DexCategory_SeaPkmn, DEX_CATEGORY_SEA},
    {gText_DexCategory_UrbanPkmn, DEX_CATEGORY_URBAN},
    {gText_DexCategory_RarePkmn, DEX_CATEGORY_RARE},
    {gText_DexCategory_NonNativePkmn, DEX_CATEGORY_NON_NATIVE},
    {gText_NumericalModeNational, DEX_MODE(NUMERICAL_NATIONAL)},
    {gText_AToZMode, DEX_MODE(ATOZ)},
    {gText_TypeMode, DEX_MODE(TYPE)},
    {gText_LightestMode, DEX_MODE(LIGHTEST)},
    {gText_SmallestMode, DEX_MODE(SMALLEST)},
};



static const struct PokedexScreenWindowGfx sTopMenuSelectionIconGfxPtrs[] = {
    [DEX_CATEGORY_GRASSLAND] = {
        .tiles = sTopMenuIconTiles_Grassland,
        .pal   = sTopMenuIconPals_Grassland
    },
    [DEX_CATEGORY_FOREST] = {
        .tiles = sTopMenuIconTiles_Forest,
        .pal   = sTopMenuIconPals_Forest
    },
    [DEX_CATEGORY_WATERS_EDGE] = {
        .tiles = sTopMenuIconTiles_WatersEdge,
        .pal   = sTopMenuIconPals_WatersEdge
    },
    [DEX_CATEGORY_SEA] = {
        .tiles = sTopMenuIconTiles_Sea,
        .pal   = sTopMenuIconPals_Sea
    },
    [DEX_CATEGORY_CAVE] = {
        .tiles = sTopMenuIconTiles_Cave,
        .pal   = sTopMenuIconPals_Cave
    },
    [DEX_CATEGORY_MOUNTAIN] = {
        .tiles = sTopMenuIconTiles_Mountain,
        .pal   = sTopMenuIconPals_Mountain
    },
    [DEX_CATEGORY_ROUGH_TERRAIN] = {
        .tiles = sTopMenuIconTiles_RoughTerrain,
        .pal   = sTopMenuIconPals_RoughTerrain
    },
    [DEX_CATEGORY_URBAN] = {
        .tiles = sTopMenuIconTiles_Urban,
        .pal   = sTopMenuIconPals_Urban
    },
    [DEX_CATEGORY_RARE] = {
        .tiles = sTopMenuIconTiles_Rare,
        .pal   = sTopMenuIconPals_Rare
    },
    [DEX_CATEGORY_NON_NATIVE] = {
        .tiles = sTopMenuIconTiles_Rare,
        .pal   = sTopMenuIconPals_Rare
    },
    [DEX_MODE(NUMERICAL_KANTO)] = {
        .tiles = sTopMenuIconTiles_Numerical,
        .pal   = sTopMenuIconPals_Numerical
    },
    [DEX_MODE(ATOZ)] = {
        .tiles = gDexScreen_TopMenuIconTiles_AtoZ,
        .pal   = gDexScreen_TopMenuIconPals_AtoZ
    },
    [DEX_MODE(TYPE)] = {
        .tiles = sTopMenuIconTiles_Type,
        .pal   = sTopMenuIconPals_Type
    },
    [DEX_MODE(LIGHTEST)] = {
        .tiles = sTopMenuIconTiles_Lightest,
        .pal   = sTopMenuIconPals_Lightest
    },
    [DEX_MODE(SMALLEST)] = {
        .tiles = sTopMenuIconTiles_Smallest,
        .pal   = sTopMenuIconPals_Smallest
    },
    [DEX_MODE(NUMERICAL_NATIONAL)] = {
        .tiles = sTopMenuIconTiles_Numerical,
        .pal   = sTopMenuIconPals_Numerical
    },
};

static const struct WindowTemplate sWindowTemplate_OrderedListMenu = {
    .bg = 1,
    .tilemapLeft = 2,
    .tilemapTop = 2,
    .width = 23,
    .height = 16,
    .paletteNum = 0,
    .baseBlock = 0x0008
};

static const struct ListMenuTemplate sListMenuTemplate_OrderedListMenu = {
    .items = sHabitatGridItems,
    .moveCursorFunc = ListMenuDefaultCursorMoveFunc,
    .itemPrintFunc = ItemPrintFunc_OrderedListMenu,
    .totalItems = 0,
    .maxShowed = 9,
    .windowId = 0,
    .header_X = 0,
    .item_X = 56,
    .cursor_X = 4,
    .upText_Y = 2,
    .cursorPal = 1,
    .fillValue = 0,
    .cursorShadowPal = 3,
    .lettersSpacing = 1,
    .itemVerticalPadding = 0,
    .scrollMultiple = 1,
    .fontId = FONT_NORMAL,
    .cursorKind = 0,
};

static const struct ListMenuWindowRect sListMenuRects_OrderedList[] = {
    {
        .x = 0,
        .y = 0,
        .width = 5,
        .height = 16,
        .palNum = 0
    }, {
        .x = 5,
        .y = 0,
        .width = 2,
        .height = 16,
        .palNum = 1
    }, {
        .x = 7,
        .y = 0,
        .width = 8,
        .height = 16,
        .palNum = 0
    }, {
        .x = 15,
        .y = 0,
        .width = 8,
        .height = 16,
        .palNum = 2,
    }, {
        .x = 0xFF,
        .y = 0xFF,
        .width = 0xFF,
        .height = 0xFF,
        .palNum = 0xFF
    }
};

static const struct ScrollArrowsTemplate sDexOrderScrollArrowsTemplate = {
    .firstArrowType = 2,
    .firstX = 200,
    .firstY = 19,
    .secondArrowType = 3,
    .secondX = 200,
    .secondY = 141,
    .fullyUpThreshold = 0,
    .fullyDownThreshold = 0,
    .tileTag = 2000,
    .palTag = 0xFFFF,
    .palNum = 1,
};

static const struct WindowTemplate sWindowTemplate_CategoryMonIcon = {
    .bg = 2,
    .tilemapLeft = 0,
    .tilemapTop = 0,
    .width = 8,
    .height = 8,
    .paletteNum = 0,
    .baseBlock = 0x0000
};

static const struct WindowTemplate sWindowTemplate_CategoryMonInfo = {
    .bg = 1,
    .tilemapLeft = 0,
    .tilemapTop = 0,
    .width = 8,
    .height = 5,
    .paletteNum = 0,
    .baseBlock = 0x0000
};

const struct WindowTemplate sWindowTemplate_DexEntry_MonPic = {
    .bg = 1,
    .tilemapLeft = 16,
    .tilemapTop = 3,
    .width = 8,
    .height = 8,
    .paletteNum = 9,
    .baseBlock = 0x01a8
};

const struct WindowTemplate sWindowTemplate_DexEntry_SpeciesStats = {
    .bg = 1,
    .tilemapLeft = 2,
    .tilemapTop = 3,
    .width = 13,
    .height = 8,
    .paletteNum = 0,
    .baseBlock = 0x01e8
};

const struct WindowTemplate sWindowTemplate_DexEntry_FlavorText = {
    .bg = 1,
    .tilemapLeft = 0,
    .tilemapTop = 11,
    .width = 30,
    .height = 8,
    .paletteNum = 0,
    .baseBlock = 0x0250
};

static const struct WindowTemplate sWindowTemplate_DexEntry_Types = {
    .bg = 1, .tilemapLeft = 25, .tilemapTop = 4,
    .width = 4, .height = 4, .paletteNum = 11, .baseBlock = 0x0340
};

const struct WindowTemplate sWindowTemplate_AreaMap_MonIcon = {
    .bg = 2,
    .tilemapLeft = 1,
    .tilemapTop = 2,
    .width = 4,
    .height = 4,
    .paletteNum = 10,
    .baseBlock = 0x01a8
};

const struct WindowTemplate sWindowTemplate_AreaMap_SpeciesName = {
    .bg = 2,
    .tilemapLeft = 5,
    .tilemapTop = 2,
    .width = 8,
    .height = 3,
    .paletteNum = 0,
    .baseBlock = 0x01b8
};

const struct WindowTemplate sWindowTemplate_AreaMap_Size = {
    .bg = 2,
    .tilemapLeft = 1,
    .tilemapTop = 3,
    .width = 15,
    .height = 2,
    .paletteNum = 0,
    .baseBlock = 0x01a8
};

const struct WindowTemplate sWindowTemplate_AreaMap_Area = {
    .bg = 2,
    .tilemapLeft = 18,
    .tilemapTop = 2,
    .width = 10,
    .height = 2,
    .paletteNum = 0,
    .baseBlock = 0x01e4
};

const struct WindowTemplate sWindowTemplate_AreaMap_MonTypes = {
    .bg = 2,
    .tilemapLeft = 5,
    .tilemapTop = 5,
    .width = 8,
    .height = 2,
    .paletteNum = 11,
    .baseBlock = 0x01f8
};

const struct WindowTemplate sWindowTemplate_AreaMap_Kanto = {
    .bg = 2,
    .tilemapLeft = 17,
    .tilemapTop = 4,
    .width = 12,
    .height = 9,
    .paletteNum = 0,
    .baseBlock = 0x0208
};

static const u16 sCategoryPageIconWindowBg[] = INCBIN_U16("graphics/pokedex/page_icon_tilemap.bin");

// Circular window x/y; Rectangular window x/y
static const u8 sPageIconCoords_1Mon[1][4] = {
    {11,  3, 11, 11},
};

static const u8 sPageIconCoords_2Mons[2][4] = {
    { 3,  3, 11,  3},
    {18,  9, 10, 11},
};

static const u8 sPageIconCoords_3Mons[3][4] = {
    { 1,  2,  9,  2},
    {11,  9,  3, 11},
    {21,  3, 21, 11}
};

static const u8 sPageIconCoords_4Mons[4][4] = {
    { 0,  2,  6,  3},
    { 7, 10,  0, 12},
    {15, 10, 22, 11},
    {22,  2, 15,  4}
};

const u8 (*const sCategoryPageIconCoords[])[4] = {
    sPageIconCoords_1Mon,
    sPageIconCoords_2Mons,
    sPageIconCoords_3Mons,
    sPageIconCoords_4Mons,
};

static const u8 *const sDexCategoryNamePtrs[] = {
    gText_DexCategory_GrasslandPkmn,
    gText_DexCategory_ForestPkmn,
    gText_DexCategory_WatersEdgePkmn,
    gText_DexCategory_SeaPkmn,
    gText_DexCategory_CavePkmn,
    gText_DexCategory_MountainPkmn,
    gText_DexCategory_RoughTerrainPkmn,
    gText_DexCategory_UrbanPkmn,
    gText_DexCategory_RarePkmn,
    gText_DexCategory_NonNativePkmn,
};

const u16 sPalette_Silhouette[] = INCBIN_U16("graphics/pokedex/silhouette_sprite_pal.gbapal");

static const u8 sDexScreenPageTurnColumns[][30] = {
    {30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30},
    { 5, 11, 17, 23, 29, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30},
    { 2,  5,  8, 11, 14, 17, 20, 23, 26, 29, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30},
    { 2,  3,  5,  7,  9, 11, 13, 15, 17, 19, 21, 23, 25, 27, 29, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30},
    { 2,  4,  5,  7,  8, 10, 11, 13, 14, 16, 17, 19, 20, 22, 23, 25, 26, 28, 29, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30, 30},
    { 1,  2,  3,  4,  7,  8,  9, 10, 11, 12, 13, 15, 16, 17, 19, 20, 21, 23, 24, 25, 27, 28, 29, 30, 30, 30, 30, 30, 30, 30},
    { 1,  2,  3,  4,  5,  7,  8,  9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 20, 21, 22, 23, 25, 26, 27, 28, 29, 30, 30, 30, 30},
    { 1,  2,  3,  4,  5,  6,  7,  8,  9, 11, 12, 13, 14, 15, 16, 17, 18, 19, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 30, 30},
    { 1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30},
    { 0,  1,  2,  3,  4,  5,  6,  7,  8,  9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29},
};


const struct CursorStruct sCursorStruct_CategoryPage = {
    .left = 0,
    .top = 160,
    .rowWidth = 64,
    .rowHeight = 40,
    .tileTag = 2002,
    .palTag = 0xFFFF,
    .palNum = 4,
};

#include "data/pokemon/pokedex_categories.h"

void VBlankCB(void)
{
    LoadOam();
    ProcessSpriteCopyRequests();
    TransferPlttBuffer();
}

// Separate footer/header palettes keep their colours independent of page dimming.
#define DEX_REWARD_DIM_PALETTES 0xFFFF3FFF

void CB2_PokedexScreen(void)
{
    // Restore from the unmodified palette before tasks update highlights or fades.
    if (sPokedexScreenData != NULL && sPokedexScreenData->rewardPageDimmed)
    {
        BlendPalettes(DEX_REWARD_DIM_PALETTES, 0, RGB_BLACK);
        BlendPalette(BG_PLTT_ID(15), 16, 0, RGB_BLACK);
        sPokedexScreenData->rewardPageDimmed = FALSE;
    }
    if (!gPaletteFade.active || IsDma3ManagerBusyWithBgCopy())
    {
        RunTasks();
        RunTextPrinters();
        AnimateSprites();
        BuildOamBuffer();
        if (sPokedexScreenData != NULL && !gPaletteFade.active
            && gTasks[sPokedexScreenData->taskId].func == Task_DexScreen_CategorySubmenu
            && sPokedexScreenData->state == 5
            && !DexScreen_PageRewardClaimed() && DexScreen_PageIsOwned())
        {
            static const u8 pulse[] = {0, 2, 4, 2};
            BlendPalettes(DEX_REWARD_DIM_PALETTES, 6, RGB_BLACK);
            BlendPalette(BG_PLTT_ID(15) + 11, 1,
                         pulse[(sPokedexScreenData->rewardHeaderPulseTimer++ & 15) >> 2], RGB_WHITE);
            sPokedexScreenData->rewardPageDimmed = TRUE;
        }
    }
    else
    {
        UpdatePaletteFade();
    }
}

void DexScreen_LoadResources(void)
{
    bool8 natDex;
    u8 taskId;

    natDex = IsNationalPokedexEnabled();
    m4aSoundVSyncOff();
    SetVBlankCallback(NULL);
    ResetPaletteFade();
    ResetSpriteData();
    ResetTasks();
    ScanlineEffect_Stop();
    ResetBgsAndClearDma3BusyFlags(TRUE);
    InitBgsFromTemplates(0, sBgTemplates, NELEMS(sBgTemplates));
    SetBgTilemapBuffer(3, (u16 *)Alloc(BG_SCREEN_SIZE));
    SetBgTilemapBuffer(2, (u16 *)Alloc(BG_SCREEN_SIZE));
    SetBgTilemapBuffer(1, (u16 *)Alloc(BG_SCREEN_SIZE));
    SetBgTilemapBuffer(0, (u16 *)Alloc(BG_SCREEN_SIZE));
    if (natDex)
        DecompressAndLoadBgGfxUsingHeap(3, (void *)sNatDexTiles, BG_SCREEN_SIZE, 0, 0);
    else
        DecompressAndLoadBgGfxUsingHeap(3, (void *)sKantoDexTiles, BG_SCREEN_SIZE, 0, 0);
    InitWindows(sWindowTemplates);
    DeactivateAllTextPrinters();
    m4aSoundVSyncOn();
    SetVBlankCallback(VBlankCB);
    EnableInterrupts(INTR_FLAG_VBLANK);
    taskId = CreateTask(Task_PokedexScreen, 0);
    sPokedexScreenData = Alloc(sizeof(struct PokedexScreenData));
    *sPokedexScreenData = sDexScreenDataInitialState;
    sPokedexScreenData->taskId = taskId;
    sPokedexScreenData->listItems = Alloc(NATIONAL_DEX_COUNT * sizeof(struct ListMenuItem));
    sPokedexScreenData->numSeenNational = DexScreen_GetDexCount(FLAG_GET_SEEN, 1);
    sPokedexScreenData->numOwnedNational = DexScreen_GetDexCount(FLAG_GET_CAUGHT, 1);
    sPokedexScreenData->numSeenKanto = DexScreen_GetDexCount(FLAG_GET_SEEN, 0);
    sPokedexScreenData->numOwnedKanto = DexScreen_GetDexCount(FLAG_GET_CAUGHT, 0);
    SetBGMVolume_SuppressHelpSystemReduction(0x80);
    ChangeBgX(0, 0, 0);
    ChangeBgY(0, 0, 0);
    ChangeBgX(1, 0, 0);
    ChangeBgY(1, 0, 0);
    ChangeBgX(2, 0, 0);
    ChangeBgY(2, 0, 0);
    ChangeBgX(3, 0, 0);
    ChangeBgY(3, 0, 0);
    gPaletteFade.bufferTransferDisabled = TRUE;
    if (natDex)
        LoadPalette(sNationalDexPalette, BG_PLTT_ID(0), sizeof(sNationalDexPalette));
    else
        LoadPalette(sKantoDexPalette, BG_PLTT_ID(0), sizeof(sKantoDexPalette));
    FillBgTilemapBufferRect(3, 0x001, 0,  0, 32, 32, 0);
    FillBgTilemapBufferRect(2, 0x000, 0,  0, 32, 32, 17);
    FillBgTilemapBufferRect(1, 0x000, 0,  0, 32, 32, 17);
    FillBgTilemapBufferRect(0, 0x003, 0,  0, 32,  2, 15);
    FillBgTilemapBufferRect(0, 0x000, 0,  2, 32, 16, 17);
    FillBgTilemapBufferRect(0, 0x000, 0, 18, 32,  2, 17);
}

void CB2_OpenPokedexFromStartMenu(void)
{
    DexScreen_LoadResources();
    ClearGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_WIN0_ON | DISPCNT_WIN1_ON);
    SetGpuReg(REG_OFFSET_BLDCNT, 0);
    SetGpuReg(REG_OFFSET_BLDALPHA, 0);
    SetGpuReg(REG_OFFSET_BLDY, 0);
    SetMainCallback2(CB2_PokedexScreen);
}

#define FREE_IF_NOT_NULL(ptr0) ({ void *ptr = (ptr0); if (ptr) Free(ptr); })

bool8 DoClosePokedex(void)
{
    switch (gMain.state)
    {
    case 0:
        BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 16, RGB_BLACK);
        gMain.state++;
        return FALSE;
    case 1:
        if (!gPaletteFade.active)
            gMain.state = 2;
        else
            UpdatePaletteFade();
        return FALSE;
    case 2:
        FREE_IF_NOT_NULL(sPokedexScreenData->listItems);
        FREE_IF_NOT_NULL(sPokedexScreenData);
        FreeAllWindowBuffers();
        FREE_IF_NOT_NULL(GetBgTilemapBuffer(0));
        FREE_IF_NOT_NULL(GetBgTilemapBuffer(1));
        FREE_IF_NOT_NULL(GetBgTilemapBuffer(2));
        FREE_IF_NOT_NULL(GetBgTilemapBuffer(3));
        BGMVolumeMax_EnableHelpSystemReduction();
        break;
    }
    return TRUE;
}

void CB2_ClosePokedex(void)
{
    if (DoClosePokedex())
    {
        SetGpuRegBits(REG_OFFSET_DISPCNT, DISPCNT_WIN0_ON | DISPCNT_WIN1_ON);
        SetMainCallback2(CB2_ReturnToFieldWithOpenMenu);
    }
}

static void Task_PokedexScreen(u8 taskId)
{
    int i;
    switch (sPokedexScreenData->state)
    {
    case 0:
        sPokedexScreenData->unlockedCategories = 0;
        for (i = 0; i < DEX_CATEGORY_COUNT; i++)
            sPokedexScreenData->unlockedCategories |= (DexScreen_IsCategoryUnlocked(i) << i);
        sPokedexScreenData->state = 2;
        break;
    case 1:
        DexScreen_RemoveWindow(&sPokedexScreenData->modeSelectWindowId);
        DexScreen_RemoveWindow(&sPokedexScreenData->selectionIconWindowId);
        DexScreen_RemoveWindow(&sPokedexScreenData->dexCountsWindowId);
        SetMainCallback2(CB2_ClosePokedex);
        DestroyTask(taskId);
        break;
    case 2:
        DexScreen_InitGfxForTopMenu();
        sPokedexScreenData->state = 3;
        break;
    case 3:
        CopyBgTilemapBufferToVram(3);
        CopyBgTilemapBufferToVram(2);
        CopyBgTilemapBufferToVram(1);
        CopyBgTilemapBufferToVram(0);
        sPokedexScreenData->state = 4;
        break;
    case 4:
        ShowBg(3);
        ShowBg(2);
        ShowBg(1);
        ShowBg(0);
        if (gPaletteFade.bufferTransferDisabled)
        {
            gPaletteFade.bufferTransferDisabled = FALSE;
            BeginNormalPaletteFade(PALETTES_ALL, 0, 0, 0, RGB_WHITEALPHA);
        }
        else
            BeginNormalPaletteFade(~0x8000, 0, 16, 0, RGB_WHITEALPHA);
        sPokedexScreenData->state = 5;
        break;
    case 5:
        sPokedexScreenData->state = 6;
        break;
    case 6:
        if (sPokedexScreenData->rewardFooterRevealWidth != 0)
        {
            DexScreen_RemoveFormArrows();
            DexScreen_AnimateRewardFooter();
            break;
        }
        sPokedexScreenData->modeSelectInput = DexScreen_ProcessHabitatGridInput();
        if (JOY_NEW(START_BUTTON))
        {
            DexScreen_ClaimHabitatReward();
            break;
        }
        if (JOY_NEW(A_BUTTON))
        {
            switch (sPokedexScreenData->modeSelectInput)
            {
            case LIST_CANCEL:
                sPokedexScreenData->state = 1;
                break;
            case DEX_CATEGORY_GRASSLAND:
            case DEX_CATEGORY_FOREST:
            case DEX_CATEGORY_WATERS_EDGE:
            case DEX_CATEGORY_SEA:
            case DEX_CATEGORY_CAVE:
            case DEX_CATEGORY_MOUNTAIN:
            case DEX_CATEGORY_ROUGH_TERRAIN:
            case DEX_CATEGORY_URBAN:
            case DEX_CATEGORY_RARE:
            case DEX_CATEGORY_NON_NATIVE:
                if (DexScreen_IsCategoryUnlocked(sPokedexScreenData->modeSelectInput))
                {
                    sPokedexScreenData->category = sPokedexScreenData->modeSelectInput;
                    BeginNormalPaletteFade(~0x8000, 0, 0, 16, RGB_WHITEALPHA);
                    sPokedexScreenData->state = 7;
                }
                break;
            case DEX_MODE(NUMERICAL_KANTO):
            case DEX_MODE(NUMERICAL_NATIONAL):
                sPokedexScreenData->dexOrderId = sPokedexScreenData->modeSelectInput - DEX_CATEGORY_COUNT;
                BeginNormalPaletteFade(~0x8000, 0, 0, 16, RGB_WHITEALPHA);
                sPokedexScreenData->state = 9;
                break;
            case DEX_MODE(ATOZ):
            case DEX_MODE(TYPE):
            case DEX_MODE(LIGHTEST):
            case DEX_MODE(SMALLEST):
                sPokedexScreenData->dexOrderId = sPokedexScreenData->modeSelectInput - DEX_CATEGORY_COUNT;
                sPokedexScreenData->characteristicOrderMenuItemsAbove = sPokedexScreenData->characteristicOrderMenuCursorPos = 0;
                BeginNormalPaletteFade(~0x8000, 0, 0, 16, RGB_WHITEALPHA);
                sPokedexScreenData->state = 8;
                break;
            }
            break;
        }
        if (JOY_NEW(B_BUTTON))
        {
            sPokedexScreenData->state = 1;
        }
        break;
    case 7:
        FillBgTilemapBufferRect_Palette0(1, 0, 0, 0, 32, 20);
        CopyBgTilemapBufferToVram(1);
        DexScreen_RemoveWindow(&sPokedexScreenData->modeSelectWindowId);
        DexScreen_RemoveWindow(&sPokedexScreenData->selectionIconWindowId);
        DexScreen_RemoveWindow(&sPokedexScreenData->dexCountsWindowId);
        sPokedexScreenData->pageNum = 0;
        sPokedexScreenData->categoryCursorPosInPage = 0;
        sPokedexScreenData->parentOfCategoryMenu = 0;
        gTasks[taskId].func = Task_DexScreen_CategorySubmenu;
        sPokedexScreenData->state = 0;
        break;
    case 8:
        HideBg(1);
        DexScreen_RemoveWindow(&sPokedexScreenData->modeSelectWindowId);
        DexScreen_RemoveWindow(&sPokedexScreenData->selectionIconWindowId);
        DexScreen_RemoveWindow(&sPokedexScreenData->dexCountsWindowId);
        gTasks[taskId].func = Task_DexScreen_CharacteristicOrder;
        sPokedexScreenData->state = 0;
        break;
    case 9:
        HideBg(1);
        DexScreen_RemoveWindow(&sPokedexScreenData->modeSelectWindowId);
        DexScreen_RemoveWindow(&sPokedexScreenData->selectionIconWindowId);
        DexScreen_RemoveWindow(&sPokedexScreenData->dexCountsWindowId);
        gTasks[taskId].func = Task_DexScreen_NumericalOrder;
        sPokedexScreenData->state = 0;
        break;
    }
}

static void DexScreen_InitGfxForTopMenu(void)
{
    u8 windowId;
    u8 text[32];
    u8 *end;
    static const u8 colors[] = {0, 1, 3};
    FillBgTilemapBufferRect(3, 0x00E, 0, 0, 30, 20, 0);
    FillBgTilemapBufferRect(0, 0x003, 0, 0, 32, 2, 15);
    FillBgTilemapBufferRect(2, 0, 0, 0, 30, 20, 17);
    FillBgTilemapBufferRect(1, 0, 0, 0, 30, 20, 17);
    sPokedexScreenData->modeSelectWindowId = AddWindow(&sWindowTemplate_ModeSelect);
    sPokedexScreenData->selectionIconWindowId = AddWindow(&sWindowTemplate_SelectionIcon);
    windowId = sPokedexScreenData->dexCountsWindowId = AddWindow(&sWindowTemplate_DexCounts);
    FillWindowPixelBuffer(windowId, PIXEL_FILL(0));
    end = StringCopy(text, gText_Seen);
    ConvertIntToDecimalStringN(end, IsNationalPokedexEnabled() ? sPokedexScreenData->numSeenNational : sPokedexScreenData->numSeenKanto, STR_CONV_MODE_LEFT_ALIGN, 3);
    AddTextPrinterParameterized3(windowId, FONT_SMALL, 0, 0, colors, TEXT_SKIP_DRAW, text);
    end = StringCopy(text, gText_Owned);
    ConvertIntToDecimalStringN(end, IsNationalPokedexEnabled() ? sPokedexScreenData->numOwnedNational : sPokedexScreenData->numOwnedKanto, STR_CONV_MODE_LEFT_ALIGN, 3);
    AddTextPrinterParameterized3(windowId, FONT_SMALL, 64, 0, colors, TEXT_SKIP_DRAW, text);
    DexScreen_DrawHabitatGrid();
}

static void DexScreen_DrawHabitatGrid(void)
{
    u8 i, x, y;
    u8 windowId = sPokedexScreenData->modeSelectWindowId;
    u8 count = IsNationalPokedexEnabled() ? 13 : NELEMS(sHabitatGridItems);
    static const u8 normal[] = {0, 1, 3};
    static const u8 locked[] = {0, TEXT_DYNAMIC_COLOR_1, TEXT_DYNAMIC_COLOR_2};
    static const u8 heading[] = {0, 6, 7};
    static const u8 cursor[] = _("▶");
    if (sPokedexScreenData->modeSelectCursorPos >= count)
        sPokedexScreenData->modeSelectCursorPos = 0;
    FillWindowPixelBuffer(windowId, PIXEL_FILL(0));
    AddTextPrinterParameterized3(windowId, FONT_SMALL, 0, 0, heading, TEXT_SKIP_DRAW, gText_PokemonHabitats);
    AddTextPrinterParameterized3(windowId, FONT_SMALL, 0, 86, heading, TEXT_SKIP_DRAW, gText_Search);
    for (i = 0; i < count; i++)
    {
        u32 id = sHabitatGridItems[i].index;
        bool8 unlocked = id >= DEX_CATEGORY_COUNT || (sPokedexScreenData->unlockedCategories & (1 << id));
        x = i < 10 ? (i % 2) * 112 : (i >= 13 ? 80 : 0);
        y = i < 10 ? 16 + (i / 2) * 14 : 100 + (i >= 13 ? i - 13 : i - 10) * 12;
        AddTextPrinterParameterized3(windowId, FONT_SMALL, x + 8, y, unlocked ? normal : locked, TEXT_SKIP_DRAW, sHabitatGridItems[i].label);
        if (i == sPokedexScreenData->modeSelectCursorPos)
            AddTextPrinterParameterized3(windowId, FONT_SMALL, x, y, normal, TEXT_SKIP_DRAW, cursor);
        if (id < DEX_CATEGORY_NON_NATIVE && (DexScreen_HabitatReady(id) || (gSaveBlock1Ptr->dexHabitatRewards & (1 << id))))
            DexScreen_DrawHabitatBall(windowId, x + 96, y - 1);
    }
    PutWindowTilemap(windowId);
    CopyWindowToVram(windowId, COPYWIN_FULL);
    MoveCursorFunc_DexModeSelect(sHabitatGridItems[sPokedexScreenData->modeSelectCursorPos].index, TRUE, NULL);
    PutWindowTilemap(sPokedexScreenData->dexCountsWindowId);
    CopyWindowToVram(sPokedexScreenData->dexCountsWindowId, COPYWIN_FULL);
    DexScreen_UpdateHabitatHeader();
}

static s32 DexScreen_ProcessHabitatGridInput(void)
{
    u8 old = sPokedexScreenData->modeSelectCursorPos;
    u8 next = old;
    u8 last = IsNationalPokedexEnabled() ? 12 : 14;
    if (JOY_REPT(DPAD_UP))
        next = old < 2 ? last : old < 10 ? old - 2 : old == 10 ? 8 : old - 1;
    else if (JOY_REPT(DPAD_DOWN))
        next = old == last ? 0 : old < 8 ? old + 2 : old < 10 ? 10 : old + 1;
    else if (old < 10 && JOY_REPT(DPAD_LEFT) && (old & 1))
        next = old - 1;
    else if (old < 10 && JOY_REPT(DPAD_RIGHT) && !(old & 1))
        next = old + 1;
    if (next != old)
    {
        sPokedexScreenData->modeSelectCursorPos = next;
        PlaySE(SE_SELECT);
        DexScreen_DrawHabitatGrid();
    }
    return sHabitatGridItems[next].index;
}

static void MoveCursorFunc_DexModeSelect(s32 itemIndex, bool8 onInit, struct ListMenu *list)
{
    sPokedexScreenData->selectedHabitat = itemIndex;
    if (!onInit)
        PlaySE(SE_SELECT);
    if (itemIndex == LIST_CANCEL)
    {
        CopyToWindowPixelBuffer(sPokedexScreenData->selectionIconWindowId, sTopMenuSelectionIconTiles_Cancel, 0x000, 0x000);
        LoadPalette(sTopMenuSelectionIconPals_Cancel, BG_PLTT_ID(1), PLTT_SIZE_4BPP);
    }
    else
    {
        CopyToWindowPixelBuffer(sPokedexScreenData->selectionIconWindowId, sTopMenuSelectionIconGfxPtrs[itemIndex].tiles, 0x000, 0x000);
        LoadPalette(sTopMenuSelectionIconGfxPtrs[itemIndex].pal, BG_PLTT_ID(1), PLTT_SIZE_4BPP);
    }
    PutWindowTilemap(sPokedexScreenData->selectionIconWindowId);
    CopyWindowToVram(sPokedexScreenData->selectionIconWindowId, COPYWIN_GFX);
}

static void Task_DexScreen_NumericalOrder(u8 taskId)
{
    switch (sPokedexScreenData->state)
    {
    case 0:
        ListMenuLoadStdPalAt(BG_PLTT_ID(1), 0);
        ListMenuLoadStdPalAt(BG_PLTT_ID(2), 1);
        sPokedexScreenData->orderedDexCount = DexScreen_CountMonsInOrderedList(sPokedexScreenData->dexOrderId);
        sPokedexScreenData->state = 2;
        break;
    case 1:
        DexScreen_DestroyDexOrderListMenu(sPokedexScreenData->dexOrderId);
        HideBg(1);
        DexScreen_RemoveWindow(&sPokedexScreenData->numericalOrderWindowId);
        gTasks[taskId].func = Task_PokedexScreen;
        sPokedexScreenData->state = 0;
        break;
    case 2:
        DexScreen_InitGfxForNumericalOrderList();
        sPokedexScreenData->state = 3;
        break;
    case 3:
        CopyBgTilemapBufferToVram(3);
        CopyBgTilemapBufferToVram(1);
        sPokedexScreenData->state = 4;
        break;
    case 4:
        ShowBg(1);
        BeginNormalPaletteFade(~0x8000, 0, 16, 0, RGB_WHITEALPHA);
        sPokedexScreenData->state = 5;
        break;
    case 5:
        ListMenuGetScrollAndRow(sPokedexScreenData->orderedListMenuTaskId, &sPokedexScreenData->modeSelectCursorPosBak, NULL);
        sPokedexScreenData->scrollArrowsTaskId = DexScreen_CreateDexOrderScrollArrows();
        sPokedexScreenData->state = 6;
        break;
    case 6:
        sPokedexScreenData->characteristicMenuInput = ListMenu_ProcessInput(sPokedexScreenData->orderedListMenuTaskId);
        ListMenuGetScrollAndRow(sPokedexScreenData->orderedListMenuTaskId, &sPokedexScreenData->modeSelectCursorPosBak, NULL);
        if (JOY_NEW(A_BUTTON))
        {
            if ((sPokedexScreenData->characteristicMenuInput >> 16) & 1)
            {
                sPokedexScreenData->dexSpecies = sPokedexScreenData->characteristicMenuInput;
                RemoveScrollIndicatorArrowPair(sPokedexScreenData->scrollArrowsTaskId);
                BeginNormalPaletteFade(~0x8000, 0, 0, 16, RGB_WHITEALPHA);
                sPokedexScreenData->state = 7;
            }
        }
        else if (JOY_NEW(B_BUTTON))
        {
            RemoveScrollIndicatorArrowPair(sPokedexScreenData->scrollArrowsTaskId);
            BeginNormalPaletteFade(~0x8000, 0, 0, 16, RGB_WHITEALPHA);
            sPokedexScreenData->state = 1;
        }
        break;
    case 7:
        DexScreen_DestroyDexOrderListMenu(sPokedexScreenData->dexOrderId);
        FillBgTilemapBufferRect_Palette0(1, 0x000, 0, 0, 32, 20);
        CopyBgTilemapBufferToVram(1);
        DexScreen_RemoveWindow(&sPokedexScreenData->numericalOrderWindowId);
        gTasks[taskId].func = Task_DexScreen_ShowMonPage;
        sPokedexScreenData->state = 0;
        break;
    }
}

static void DexScreen_InitGfxForNumericalOrderList(void)
{
    struct ListMenuTemplate template;
    FillBgTilemapBufferRect(3, 0x00E, 0, 0, 30, 20, 0);
    FillBgTilemapBufferRect(1, 0x000, 0, 0, 32, 32, 17);
    sPokedexScreenData->numericalOrderWindowId = AddWindow(&sWindowTemplate_OrderedListMenu);
    template = sListMenuTemplate_OrderedListMenu;
    template.items = sPokedexScreenData->listItems;
    template.windowId = sPokedexScreenData->numericalOrderWindowId;
    template.totalItems = sPokedexScreenData->orderedDexCount;
    DexScreen_InitListMenuForOrderedList(&template, sPokedexScreenData->dexOrderId);
    FillWindowPixelBuffer(0, PIXEL_FILL(15));
    DexScreen_PrintStringWithAlignment(gText_PokemonListNoColor, TEXT_CENTER);
    DexScreen_PrintHeaderControlInfo(gText_PickOKExit);
    CopyWindowToVram(0, COPYWIN_GFX);
    CopyWindowToVram(1, COPYWIN_GFX);
}

static void Task_DexScreen_CharacteristicOrder(u8 taskId)
{
    switch (sPokedexScreenData->state)
    {
    case 0:
        ListMenuLoadStdPalAt(BG_PLTT_ID(1), 0);
        ListMenuLoadStdPalAt(BG_PLTT_ID(2), 1);
        sPokedexScreenData->orderedDexCount = DexScreen_CountMonsInOrderedList(sPokedexScreenData->dexOrderId);
        sPokedexScreenData->state = 2;
        break;
    case 1:
        DexScreen_DestroyDexOrderListMenu(sPokedexScreenData->dexOrderId);
        HideBg(1);
        DexScreen_RemoveWindow(&sPokedexScreenData->numericalOrderWindowId);
        gTasks[taskId].func = Task_PokedexScreen;
        sPokedexScreenData->state = 0;
        break;
    case 2:
        DexScreen_CreateCharacteristicListMenu();
        sPokedexScreenData->state = 3;
        break;
    case 3:
        CopyBgTilemapBufferToVram(3);
        CopyBgTilemapBufferToVram(1);
        sPokedexScreenData->state = 4;
        break;
    case 4:
        ShowBg(1);
        BeginNormalPaletteFade(~0x8000, 0, 16, 0, RGB_WHITEALPHA);
        sPokedexScreenData->state = 5;
        break;
    case 5:
        ListMenuGetScrollAndRow(sPokedexScreenData->orderedListMenuTaskId, &sPokedexScreenData->modeSelectCursorPosBak, NULL);
        sPokedexScreenData->scrollArrowsTaskId = DexScreen_CreateDexOrderScrollArrows();
        sPokedexScreenData->state = 6;
        break;
    case 6:
        sPokedexScreenData->characteristicMenuInput = ListMenu_ProcessInput(sPokedexScreenData->orderedListMenuTaskId);
        ListMenuGetScrollAndRow(sPokedexScreenData->orderedListMenuTaskId, &sPokedexScreenData->modeSelectCursorPosBak, NULL);
        if (JOY_NEW(A_BUTTON))
        {
            if (((sPokedexScreenData->characteristicMenuInput >> 16) & 1) && !DexScreen_LookUpCategoryBySpecies(sPokedexScreenData->characteristicMenuInput))
            {
                RemoveScrollIndicatorArrowPair(sPokedexScreenData->scrollArrowsTaskId);
                BeginNormalPaletteFade(~0x8000, 0, 0, 16, RGB_WHITEALPHA);
                sPokedexScreenData->state = 7;
            }
        }
        else if (JOY_NEW(B_BUTTON))
        {
            RemoveScrollIndicatorArrowPair(sPokedexScreenData->scrollArrowsTaskId);
            BeginNormalPaletteFade(~0x8000, 0, 0, 16, RGB_WHITEALPHA);
            sPokedexScreenData->state = 1;
        }
        break;
    case 7:
        DexScreen_DestroyDexOrderListMenu(sPokedexScreenData->dexOrderId);
        FillBgTilemapBufferRect_Palette0(1, 0x000, 0, 0, 32, 20);
        CopyBgTilemapBufferToVram(1);
        DexScreen_RemoveWindow(&sPokedexScreenData->numericalOrderWindowId);
        sPokedexScreenData->parentOfCategoryMenu = 1;
        gTasks[taskId].func = Task_DexScreen_CategorySubmenu;
        sPokedexScreenData->state = 0;
        break;
    }
}

static void DexScreen_CreateCharacteristicListMenu(void)
{
    struct ListMenuTemplate template;
    FillBgTilemapBufferRect(3, 0x00E, 0, 0, 30, 20, 0);
    FillBgTilemapBufferRect(1, 0x000, 0, 0, 32, 32, 17);
    sPokedexScreenData->numericalOrderWindowId = AddWindow(&sWindowTemplate_OrderedListMenu);
    template = sListMenuTemplate_OrderedListMenu;
    template.items = sPokedexScreenData->listItems;
    template.windowId = sPokedexScreenData->numericalOrderWindowId;
    template.totalItems = sPokedexScreenData->orderedDexCount;
    DexScreen_InitListMenuForOrderedList(&template, sPokedexScreenData->dexOrderId);
    FillWindowPixelBuffer(0, PIXEL_FILL(15));
    DexScreen_PrintStringWithAlignment(gText_SearchNoColor, TEXT_CENTER);
    DexScreen_PrintHeaderControlInfo(gText_PickOKExit);
    CopyWindowToVram(0, COPYWIN_GFX);
    CopyWindowToVram(1, COPYWIN_GFX);
}

static u16 DexScreen_CountMonsInOrderedList(u8 orderIdx)
{
    s32 max_n = IsNationalPokedexEnabled() ? NATIONAL_DEX_COUNT : KANTO_DEX_COUNT;
    u16 ndex_num;
    u16 ret = NATIONAL_DEX_NONE;
    s32 i;
    bool8 caught;
    bool8 seen;

    switch (orderIdx)
    {
    default:
    case DEX_ORDER_NUMERICAL_KANTO:
        for (i = 0; i < KANTO_DEX_COUNT; i++)
        {
            ndex_num = i + 1;
            if (!IsActivePokedexSpecies(ndex_num))
                continue;
            seen = DexScreen_GetSetPokedexFlag(ndex_num, FLAG_GET_SEEN, FALSE);
            caught = DexScreen_GetSetPokedexFlag(ndex_num, FLAG_GET_CAUGHT, FALSE);
            if (seen)
            {
                sPokedexScreenData->listItems[ret].label = gSpeciesNames[NationalPokedexNumToSpecies(ndex_num)];
            }
            else
            {
                sPokedexScreenData->listItems[ret].label = gText_5Dashes;
            }
            sPokedexScreenData->listItems[ret].index = (caught << 17) + (seen << 16) + NationalPokedexNumToSpecies(ndex_num);
            ret++;
        }
        break;
    case DEX_ORDER_ATOZ:
        for (i = 0; i < NELEMS(gPokedexOrder_Alphabetical); i++)
        {
            ndex_num = gPokedexOrder_Alphabetical[i];
            if (ndex_num <= max_n && IsActivePokedexSpecies(ndex_num))
            {
                seen = DexScreen_GetSetPokedexFlag(ndex_num, FLAG_GET_SEEN, FALSE);
                caught = DexScreen_GetSetPokedexFlag(ndex_num, FLAG_GET_CAUGHT, FALSE);
                if (seen)
                {
                    sPokedexScreenData->listItems[ret].label = gSpeciesNames[NationalPokedexNumToSpecies(ndex_num)];
                    sPokedexScreenData->listItems[ret].index = (caught << 17) + (seen << 16) + NationalPokedexNumToSpecies(ndex_num);
                    ret++;
                }
            }
        }
        break;
    case DEX_ORDER_TYPE:
        for (i = 0; i < NELEMS(gPokedexOrder_Type); i++)
        {
            ndex_num = SpeciesToNationalPokedexNum(gPokedexOrder_Type[i]);
            if (ndex_num <= max_n && IsActivePokedexSpecies(ndex_num))
            {
                seen = DexScreen_GetSetPokedexFlag(ndex_num, FLAG_GET_SEEN, FALSE);
                caught = DexScreen_GetSetPokedexFlag(ndex_num, FLAG_GET_CAUGHT, FALSE);
                if (caught)
                {
                    sPokedexScreenData->listItems[ret].label = gSpeciesNames[NationalPokedexNumToSpecies(ndex_num)];
                    sPokedexScreenData->listItems[ret].index = (caught << 17) + (seen << 16) + NationalPokedexNumToSpecies(ndex_num);
                    ret++;
                }
            }
        }
        break;
    case DEX_ORDER_LIGHTEST:
        for (i = 0; i < NELEMS(gPokedexOrder_Weight); i++)
        {
            ndex_num = gPokedexOrder_Weight[i];
            if (ndex_num <= max_n && IsActivePokedexSpecies(ndex_num))
            {
                seen = DexScreen_GetSetPokedexFlag(ndex_num, FLAG_GET_SEEN, FALSE);
                caught = DexScreen_GetSetPokedexFlag(ndex_num, FLAG_GET_CAUGHT, FALSE);
                if (caught)
                {
                    sPokedexScreenData->listItems[ret].label = gSpeciesNames[NationalPokedexNumToSpecies(ndex_num)];
                    sPokedexScreenData->listItems[ret].index = (caught << 17) + (seen << 16) + NationalPokedexNumToSpecies(ndex_num);
                    ret++;
                }
            }
        }
        break;
    case DEX_ORDER_SMALLEST:
        for (i = 0; i < NELEMS(gPokedexOrder_Height); i++)
        {
            ndex_num = gPokedexOrder_Height[i];
            if (ndex_num <= max_n && IsActivePokedexSpecies(ndex_num))
            {
                seen = DexScreen_GetSetPokedexFlag(ndex_num, FLAG_GET_SEEN, FALSE);
                caught = DexScreen_GetSetPokedexFlag(ndex_num, FLAG_GET_CAUGHT, FALSE);
                if (caught)
                {
                    sPokedexScreenData->listItems[ret].label = gSpeciesNames[NationalPokedexNumToSpecies(ndex_num)];
                    sPokedexScreenData->listItems[ret].index = (caught << 17) + (seen << 16) + NationalPokedexNumToSpecies(ndex_num);
                    ret++;
                }
            }
        }
        break;
    case DEX_ORDER_NUMERICAL_NATIONAL:
        for (i = 0; i < NATIONAL_DEX_COUNT; i++)
        {
            ndex_num = i + 1;
            if (!IsActivePokedexSpecies(ndex_num))
                continue;
            seen = DexScreen_GetSetPokedexFlag(ndex_num, FLAG_GET_SEEN, FALSE);
            caught = DexScreen_GetSetPokedexFlag(ndex_num, FLAG_GET_CAUGHT, FALSE);
            if (seen)
            {
                sPokedexScreenData->listItems[ret].label = gSpeciesNames[NationalPokedexNumToSpecies(ndex_num)];
            }
            else
            {
                sPokedexScreenData->listItems[ret].label = gText_5Dashes;
            }
            sPokedexScreenData->listItems[ret].index = (caught << 17) + (seen << 16) + NationalPokedexNumToSpecies(ndex_num);
            ret++;
        }
        break;
    }
    return ret;
}

static void DexScreen_InitListMenuForOrderedList(const struct ListMenuTemplate * template, u8 order)
{
    switch (order)
    {
    default:
    case DEX_ORDER_NUMERICAL_KANTO:
        sPokedexScreenData->orderedListMenuTaskId = ListMenuInitInRect(template, sListMenuRects_OrderedList, sPokedexScreenData->kantoOrderMenuCursorPos, sPokedexScreenData->kantoOrderMenuItemsAbove);
        break;
    case DEX_ORDER_ATOZ:
    case DEX_ORDER_TYPE:
    case DEX_ORDER_LIGHTEST:
    case DEX_ORDER_SMALLEST:
        sPokedexScreenData->orderedListMenuTaskId = ListMenuInitInRect(template, sListMenuRects_OrderedList, sPokedexScreenData->characteristicOrderMenuCursorPos, sPokedexScreenData->characteristicOrderMenuItemsAbove);
        break;
    case DEX_ORDER_NUMERICAL_NATIONAL:
        sPokedexScreenData->orderedListMenuTaskId = ListMenuInitInRect(template, sListMenuRects_OrderedList, sPokedexScreenData->nationalOrderMenuCursorPos, sPokedexScreenData->nationalOrderMenuItemsAbove);
        break;
    }
}

static void DexScreen_DestroyDexOrderListMenu(u8 order)
{
    switch (order)
    {
    default:
    case DEX_ORDER_NUMERICAL_KANTO:
        DestroyListMenuTask(sPokedexScreenData->orderedListMenuTaskId, &sPokedexScreenData->kantoOrderMenuCursorPos, &sPokedexScreenData->kantoOrderMenuItemsAbove);
        break;
    case DEX_ORDER_ATOZ:
    case DEX_ORDER_TYPE:
    case DEX_ORDER_LIGHTEST:
    case DEX_ORDER_SMALLEST:
        DestroyListMenuTask(sPokedexScreenData->orderedListMenuTaskId, &sPokedexScreenData->characteristicOrderMenuCursorPos, &sPokedexScreenData->characteristicOrderMenuItemsAbove);
        break;
    case DEX_ORDER_NUMERICAL_NATIONAL:
        DestroyListMenuTask(sPokedexScreenData->orderedListMenuTaskId, &sPokedexScreenData->nationalOrderMenuCursorPos, &sPokedexScreenData->nationalOrderMenuItemsAbove);
        break;
    }
}

static u8 DexScreen_CreateDexOrderScrollArrows(void)
{
    struct ScrollArrowsTemplate template = sDexOrderScrollArrowsTemplate;
    if (sPokedexScreenData->orderedDexCount > sListMenuTemplate_OrderedListMenu.maxShowed)
        template.fullyDownThreshold = sPokedexScreenData->orderedDexCount - sListMenuTemplate_OrderedListMenu.maxShowed;
    else
        template.fullyDownThreshold = 0;
    return AddScrollIndicatorArrowPair(&template, &sPokedexScreenData->modeSelectCursorPosBak);
}

struct PokedexListItem
{
    u16 species;
    bool8 seen:1;
    bool8 caught:1;
};

static void ItemPrintFunc_OrderedListMenu(u8 windowId, u32 itemId, u8 y)
{
    u16 species = itemId;
    bool8 seen = (itemId >> 16) & 1;  // not used but required to match
    bool8 caught = (itemId >> 17) & 1;
    u8 type1;
    DexScreen_PrintMonDexNo(sPokedexScreenData->numericalOrderWindowId, FONT_SMALL, species, 12, y);
    if (caught)
    {
        BlitMenuInfoIcon(sPokedexScreenData->numericalOrderWindowId, MENU_INFO_ICON_CAUGHT, 0x28, y);
        type1 = gSpeciesInfo[species].types[0];
        BlitMenuInfoIcon(sPokedexScreenData->numericalOrderWindowId, type1 + 1, 0x78, y);
        if (type1 != gSpeciesInfo[species].types[1])
            BlitMenuInfoIcon(sPokedexScreenData->numericalOrderWindowId, gSpeciesInfo[species].types[1] + 1, 0x98, y);
    }
}

#include "data/pokemon/pokedex_forms.h"

static const u16 *DexScreen_FormGroup(u16 species)
{
    u16 i, j;
    for (i = 0; i < ARRAY_COUNT(sDexFormGroups); i++)
        for (j = 0; j < 3; j++)
            if (species != SPECIES_NONE && sDexFormGroups[i][j] == species)
                return sDexFormGroups[i];
    return NULL;
}

static u16 DexScreen_AdjacentForm(u16 species, s8 direction)
{
    const u16 *group = DexScreen_FormGroup(species);
    s16 i;
    if (group == NULL)
        return SPECIES_NONE;
    for (i = 0; i < 3 && group[i] != species; i++);
    for (i += direction; i >= 0 && i < 3; i += direction)
        if (group[i] != SPECIES_NONE && DexScreen_GetSetPokedexFlag(group[i], FLAG_GET_SEEN, TRUE))
            return group[i];
    return SPECIES_NONE;
}

static bool8 DexScreen_FormFamilyOwned(u16 species)
{
    const u16 *group = DexScreen_FormGroup(species);
    u8 i;
    if (group == NULL)
        return DexScreen_GetSetPokedexFlag(species, FLAG_GET_CAUGHT, TRUE);
    for (i = 0; i < 3 && group[i] != SPECIES_NONE; i++)
        // This imported form has no acquisition source in the Kanto release.
        if (group[i] != SPECIES_FARFETCHD_GALARIAN
         && !DexScreen_GetSetPokedexFlag(group[i], FLAG_GET_CAUGHT, TRUE))
            return FALSE;
    return TRUE;
}

static void DexScreen_RemoveFormDots(u8 slot)
{
    u8 *windowId = &sPokedexScreenData->categoryFormDotWindowIds[slot];
    if (*windowId != 0xFF)
    {
        ClearWindowTilemap(*windowId);
        CopyWindowToVram(*windowId, COPYWIN_MAP);
        DexScreen_RemoveWindow(windowId);
    }
}

static void DexScreen_DrawFormDots(u8 slot, u16 species)
{
    const u16 *group = DexScreen_FormGroup(species);
    struct WindowTemplate template = {1, 0, 0, 1, 3, 13, 0};
    const u8 *coords = sCategoryPageIconCoords[sPokedexScreenData->numMonsOnPage - 1][slot];
    u16 colors[2];
    u16 knownForms[3];
    u8 i, count, color, windowId;
    if (group == NULL)
        return;
    for (i = 0, count = 0; i < 3 && group[i] != SPECIES_NONE; i++)
        if (DexScreen_GetSetPokedexFlag(group[i], FLAG_GET_SEEN, TRUE)
         || DexScreen_GetSetPokedexFlag(group[i], FLAG_GET_CAUGHT, TRUE))
            knownForms[count++] = group[i];
    // A single known appearance should not reveal that other forms exist.
    if (count < 2)
        return;
    template.tilemapLeft = coords[0] < coords[2] ? coords[2] + 8 : coords[2] - 1;
    if (coords[0] == coords[2])
        template.tilemapLeft = coords[2] + 8;
    if (template.tilemapLeft >= 30)
        template.tilemapLeft = coords[2] == 0 ? 8 : coords[2] - 1;
    template.tilemapTop = coords[3];
    template.baseBlock = 0x1A8 + slot * 3;
    windowId = AddWindow(&template);
    sPokedexScreenData->categoryFormDotWindowIds[slot] = windowId;
    LoadPalette(&gPlttBufferUnfaded[0], BG_PLTT_ID(13), PLTT_SIZE_4BPP);
    colors[0] = GetUiHintHeaderColor();
    colors[1] = RGB(10, 7, 3);
    LoadPalette(colors, BG_PLTT_ID(13) + 12, sizeof(colors));
    FillWindowPixelBuffer(windowId, PIXEL_FILL(0));
    for (i = 0; i < count; i++)
    {
        color = knownForms[i] == species ? 12 : 13;
        FillWindowPixelRect(windowId, PIXEL_FILL(color), 2, 2 + i * 8, 3, 5);
        FillWindowPixelRect(windowId, PIXEL_FILL(color), 1, 3 + i * 8, 5, 3);
    }
    PutWindowTilemap(windowId);
    CopyWindowToVram(windowId, COPYWIN_FULL);
}

static void DexScreen_RemoveFormArrows(void)
{
    if (sPokedexScreenData->formArrowTaskId != TASK_NONE)
        RemoveScrollIndicatorArrowPair(sPokedexScreenData->formArrowTaskId);
    sPokedexScreenData->formArrowTaskId = TASK_NONE;
    sPokedexScreenData->formArrowSpecies = SPECIES_NONE;
}

static void DexScreen_UpdateFormArrows(bool8 hidden)
{
    u8 slot = sPokedexScreenData->categoryCursorPosInPage;
    u16 species = sPokedexScreenData->pageSpecies[slot];
    bool8 up = DexScreen_AdjacentForm(species, -1) != SPECIES_NONE;
    bool8 down = DexScreen_AdjacentForm(species, 1) != SPECIES_NONE;
    struct ScrollArrowsTemplate arrows;
    const u8 *coords;
    if (hidden || (!up && !down))
    {
        DexScreen_RemoveFormArrows();
        return;
    }
    if (sPokedexScreenData->formArrowSpecies == species)
        return;
    DexScreen_RemoveFormArrows();
    coords = sCategoryPageIconCoords[sPokedexScreenData->numMonsOnPage - 1][slot];
    arrows = sDexOrderScrollArrowsTemplate;
    arrows.tileTag = 2006;
    arrows.palTag = TAG_NONE;
    arrows.palNum = 7;
    arrows.firstX = arrows.secondX = coords[2] * 8 + 58;
    // Keep the arrows inside the card's top/bottom margins, clear of the header.
    arrows.firstY = coords[3] * 8 + 4;
    arrows.secondY = coords[3] * 8 + 34;
    arrows.fullyUpThreshold = up ? 0xFFFF : 1;
    arrows.fullyDownThreshold = down ? 0xFFFF : 1;
    sPokedexScreenData->formArrowPosition = 1;
    sPokedexScreenData->formArrowTaskId = AddScrollIndicatorArrowPair(&arrows, &sPokedexScreenData->formArrowPosition);
    sPokedexScreenData->formArrowSpecies = species;
}

static bool8 DexScreen_ChangeForm(s8 direction)
{
    u8 slot = sPokedexScreenData->categoryCursorPosInPage;
    u16 next = DexScreen_AdjacentForm(sPokedexScreenData->pageSpecies[slot], direction);
    if (next == SPECIES_NONE)
        return FALSE;
    DexScreen_RemoveFormArrows();
    DexScreen_RemoveWindow(&sPokedexScreenData->categoryMonWindowIds[slot]);
    DexScreen_RemoveWindow(&sPokedexScreenData->categoryMonInfoWindowIds[slot]);
    DexScreen_RemoveFormDots(slot);
    sPokedexScreenData->pageSpecies[slot] = next;
    DexScreen_DrawMonPicInCategoryPage(next, slot, sPokedexScreenData->numMonsOnPage);
    DexScreen_UpdatePageHeader();
    CopyBgTilemapBufferToVram(1);
    CopyBgTilemapBufferToVram(2);
    DexScreen_UpdateFormArrows(FALSE);
    PlaySE(SE_SELECT);
    return TRUE;
}

static void Task_DexScreen_CategorySubmenu(u8 taskId)
{
    bool8 rewardPending;
    int pageFlipCmd;
    s16 nextPage;
    u8 *ptr;
    switch (sPokedexScreenData->state)
    {
    case 0:
        HideBg(3);
        HideBg(2);
        HideBg(1);
        DexScreen_GetPageLimitsForCategory(sPokedexScreenData->category);
        if (sPokedexScreenData->pageNum < sPokedexScreenData->firstPageInCategory)
            sPokedexScreenData->pageNum = sPokedexScreenData->firstPageInCategory;
        sPokedexScreenData->state = 2;
        break;
    case 1:
        DexScreen_DestroyCategoryPageMonIconAndInfoWindows();
        HideBg(2);
        HideBg(1);
        switch (sPokedexScreenData->parentOfCategoryMenu)
        {
        case 0:
        default:
            gTasks[taskId].func = Task_PokedexScreen;
            break;
        case 1:
            gTasks[taskId].func = Task_DexScreen_CharacteristicOrder;
            break;
        }
        sPokedexScreenData->state = 0;
        break;
    case 2:
        DexScreen_CreateCategoryListGfx(FALSE);
        CopyBgTilemapBufferToVram(3);
        CopyBgTilemapBufferToVram(2);
        CopyBgTilemapBufferToVram(1);
        DexScreen_CreateCategoryPageSelectionCursor(0xFF);
        sPokedexScreenData->state = 3;
        break;
    case 3:
        BeginNormalPaletteFade(~0x8000, 0, 16, 0, RGB_WHITEALPHA);
        ShowBg(3);
        ShowBg(2);
        ShowBg(1);
        sPokedexScreenData->state = 4;
        break;
    case 4:
        sPokedexScreenData->categoryPageCursorTaskId = ListMenuAddCursorObjectInternal(&sCursorStruct_CategoryPage, 0);
        sPokedexScreenData->state = 5;
        break;
    case 5:
        if (sPokedexScreenData->rewardFooterRevealWidth != 0)
        {
            DexScreen_RemoveFormArrows();
            DexScreen_AnimateRewardFooter();
            break;
        }
        rewardPending = !DexScreen_PageRewardClaimed() && DexScreen_PageIsOwned();
        DexScreen_UpdateFormArrows(rewardPending);
        if (!rewardPending && ((JOY_REPT(DPAD_UP) && DexScreen_ChangeForm(-1))
         || (JOY_REPT(DPAD_DOWN) && DexScreen_ChangeForm(1))))
            break;
        if (rewardPending)
        {
            DexScreen_CreateCategoryPageSelectionCursor(0xFF);
            ListMenuUpdateCursorObject(sPokedexScreenData->categoryPageCursorTaskId, 0, 0xA0, 0);
        }
        else
        {
            DexScreen_CreateCategoryPageSelectionCursor(sPokedexScreenData->categoryCursorPosInPage);
            DexScreen_UpdateCategoryPageCursorObject(sPokedexScreenData->categoryPageCursorTaskId, sPokedexScreenData->categoryCursorPosInPage, sPokedexScreenData->numMonsOnPage);
        }
        sPokedexScreenData->modeSelectCursorPosBak = sPokedexScreenData->pageNum;
        pageFlipCmd = 0;
        if (JOY_NEW(START_BUTTON))
        {
            DexScreen_ClaimPageReward();
            break;
        }
        if (!rewardPending && JOY_NEW(A_BUTTON) && DexScreen_GetSetPokedexFlag(sPokedexScreenData->pageSpecies[sPokedexScreenData->categoryCursorPosInPage], FLAG_GET_SEEN, TRUE))
        {
            ListMenuRemoveCursorObject(sPokedexScreenData->categoryPageCursorTaskId, 0);
            DexScreen_RemoveFormArrows();
            sPokedexScreenData->data[0] = 0;
            sPokedexScreenData->state = 12;
            break;
        }
        if (!JOY_HELD(R_BUTTON) && JOY_REPT(DPAD_LEFT))
        {
            if (!rewardPending && sPokedexScreenData->categoryCursorPosInPage != 0)
            {
                sPokedexScreenData->categoryCursorPosInPage--;
                DexScreen_UpdatePageHeader();
                PlaySE(SE_SELECT);
                break;
            }
            else
                pageFlipCmd = 1;
        }
        if (!JOY_HELD(R_BUTTON) && JOY_REPT(DPAD_RIGHT))
        {
            if (!rewardPending && sPokedexScreenData->categoryCursorPosInPage < sPokedexScreenData->numMonsOnPage - 1)
            {
                sPokedexScreenData->categoryCursorPosInPage++;
                DexScreen_UpdatePageHeader();
                PlaySE(SE_SELECT);
                break;
            }
            else
                pageFlipCmd = 2;
        }
        if (pageFlipCmd == 0)
            pageFlipCmd = DexScreen_InputHandler_GetShoulderInput();
        switch (pageFlipCmd)
        {
        case 0: // No action
            break;
        case 1: // Left
        case 2: // Right
            nextPage = DexScreen_FindAdjacentPage(pageFlipCmd == 1 ? -1 : 1);
            if (nextPage >= 0)
            {
                sPokedexScreenData->pageNum = nextPage;
                sPokedexScreenData->state = pageFlipCmd == 1 ? 8 : 10;
            }
            break;
        }
        if (JOY_NEW(B_BUTTON))
        {
            sPokedexScreenData->state = 6;
        }
        break;
    case 6:
    case 7:
        DexScreen_RemoveFormArrows();
        ListMenuRemoveCursorObject(sPokedexScreenData->categoryPageCursorTaskId, 0);
        BeginNormalPaletteFade(~0x8000, 0, 0, 16, RGB_WHITEALPHA);
        sPokedexScreenData->state = 1;
        break;
    case 8:
    case 10:
        DexScreen_DestroyCategoryPageMonIconAndInfoWindows();
        DexScreen_CreateCategoryPageSelectionCursor(0xFF);
        ListMenuUpdateCursorObject(sPokedexScreenData->categoryPageCursorTaskId, 0, 0xA0, 0);
        sPokedexScreenData->categoryPageSelectionCursorTimer = 0;
        sPokedexScreenData->data[0] = 0;
        sPokedexScreenData->state++;
        break;
    case 9:
        if (DexScreen_FlipCategoryPageInDirection(0))
        {
            sPokedexScreenData->categoryCursorPosInPage = sPokedexScreenData->numMonsOnPage - 1;
            DexScreen_UpdatePageHeader();
            sPokedexScreenData->state = 5;
        }
        break;
    case 11:
        if (DexScreen_FlipCategoryPageInDirection(1))
        {
            sPokedexScreenData->categoryCursorPosInPage = 0;
            DexScreen_UpdatePageHeader();
            sPokedexScreenData->state = 5;
        }
        break;
    case 12:
        // Fade the independent marker palette before opening the entry.
        BlendPalette(OBJ_PLTT_ID(PAL_APEX_MARKER), 16,
                     sPokedexScreenData->data[0] * 2, RGB_WHITE);
        if (sPokedexScreenData->data[0]++ < 8)
            break;
        DexScreen_SetApexMarkersVisible(FALSE);
        sPokedexScreenData->dexSpecies = sPokedexScreenData->pageSpecies[sPokedexScreenData->categoryCursorPosInPage];
        PlaySE(SE_SELECT);
        sPokedexScreenData->state = 14;
        break;
    case 13:
        RemoveDexPageWindows();
        BlendPalette(OBJ_PLTT_ID(PAL_APEX_MARKER), 16, 0, RGB_WHITE);
        DexScreen_SetApexMarkersVisible(TRUE);
        DexScreen_DrawPageRewardFooter();
        sPokedexScreenData->state = 4;
        break;
    case 14:
        ClearWindowTilemap(0);
        CopyWindowToVram(0, COPYWIN_MAP);
        DexScreen_DrawMonDexPage(FALSE);
        sPokedexScreenData->state = 15;
        break;
    case 15:
        sPokedexScreenData->data[0] = 0;
        sPokedexScreenData->data[1] = 0;
        sPokedexScreenData->state++;
        // fallthrough
    case 16:
        if (sPokedexScreenData->data[1] < 6)
        {
            if (sPokedexScreenData->data[0])
            {
                DexScreen_DexPageZoomEffectFrame(0, sPokedexScreenData->data[1]);
                CopyBgTilemapBufferToVram(0);
                sPokedexScreenData->data[0] = 4;
                sPokedexScreenData->data[1]++;
            }
            else
            {
                sPokedexScreenData->data[0]--;
            }
        }
        else
        {
            FillBgTilemapBufferRect_Palette0(0, 0x000, 0, 2, 30, 18);
            CopyBgTilemapBufferToVram(3);
            CopyBgTilemapBufferToVram(2);
            CopyBgTilemapBufferToVram(1);
            CopyBgTilemapBufferToVram(0);
            PlayCry_NormalNoDucking(sPokedexScreenData->dexSpecies, 0, CRY_VOLUME_RS, CRY_PRIORITY_NORMAL);
            sPokedexScreenData->data[0] = 0;
            sPokedexScreenData->state = 17;
        }
        break;
    case 17:
        if (JOY_NEW(A_BUTTON))
        {
            RemoveDexPageWindows();
            FillBgTilemapBufferRect_Palette0(1, 0x000, 0, 2, 30, 18);
            CopyBgTilemapBufferToVram(1);
            sPokedexScreenData->state = 21;
        }
        else if (JOY_NEW(B_BUTTON))
        {
            sPokedexScreenData->state = 18;
        }
        else
        {
            DexScreen_InputHandler_StartToCry();
        }
        break;
    case 18:
        DexScreen_CreateCategoryListGfx(FALSE);
        DexScreen_DexPageZoomEffectFrame(0, 6);
        CopyBgTilemapBufferToVram(3);
        CopyBgTilemapBufferToVram(2);
        CopyBgTilemapBufferToVram(1);
        CopyBgTilemapBufferToVram(0);
        sPokedexScreenData->state = 19;
        break;
    case 19:
        sPokedexScreenData->data[0] = 0;
        sPokedexScreenData->data[1] = 6;
        sPokedexScreenData->state++;
        // fallthrough
    case 20:
        if (sPokedexScreenData->data[1])
        {
            if (sPokedexScreenData->data[0])
            {
                sPokedexScreenData->data[1]--;
                FillBgTilemapBufferRect_Palette0(0, 0x000, 0, 2, 30, 18);
                DexScreen_DexPageZoomEffectFrame(0, sPokedexScreenData->data[1]);
                CopyBgTilemapBufferToVram(0);
                sPokedexScreenData->data[0] = 1;
            }
            else
                sPokedexScreenData->data[0]--;
        }
        else
        {
            FillBgTilemapBufferRect_Palette0(0, 0x000, 0, 2, 30, 18);
            CopyBgTilemapBufferToVram(0);
            sPokedexScreenData->state = 13;
        }
        break;
    case 21:
        DexScreen_DrawMonAreaPage();
        sPokedexScreenData->state = 22;
        break;
    case 22:
        CopyBgTilemapBufferToVram(3);
        CopyBgTilemapBufferToVram(2);
        CopyBgTilemapBufferToVram(1);
        CopyBgTilemapBufferToVram(0);
        sPokedexScreenData->state = 23;
        break;
    case 23:
        if (JOY_NEW(B_BUTTON))
        {
            FillBgTilemapBufferRect_Palette0(2, 0x000, 0, 2, 30, 18);
            FillBgTilemapBufferRect_Palette0(1, 0x000, 0, 2, 30, 18);
            FillBgTilemapBufferRect_Palette0(0, 0x000, 0, 2, 30, 18);
            CopyBgTilemapBufferToVram(2);
            CopyBgTilemapBufferToVram(1);
            CopyBgTilemapBufferToVram(0);
            sPokedexScreenData->state = 26;
        }
        else if (JOY_NEW(A_BUTTON))
        {
            FillBgTilemapBufferRect_Palette0(2, 0x000, 0, 2, 30, 18);
            FillBgTilemapBufferRect_Palette0(1, 0x000, 0, 2, 30, 18);
            FillBgTilemapBufferRect_Palette0(0, 0x000, 0, 2, 30, 18);
            CopyBgTilemapBufferToVram(2);
            CopyBgTilemapBufferToVram(1);
            CopyBgTilemapBufferToVram(0);
            sPokedexScreenData->state = 24;
        }
        else
        {
            DexScreen_InputHandler_StartToCry();
        }
        break;
    case 24:
        DexScreen_DestroyAreaScreenResources();
        DexScreen_DrawBaseStatsPage();
        sPokedexScreenData->state = 27;
        break;
    case 25:
        DexScreen_DrawMonDexPage(FALSE);
        CopyBgTilemapBufferToVram(3);
        CopyBgTilemapBufferToVram(2);
        CopyBgTilemapBufferToVram(1);
        CopyBgTilemapBufferToVram(0);
        sPokedexScreenData->state = 17;
        break;
    case 26:
        DexScreen_DestroyAreaScreenResources();
        sPokedexScreenData->state = 18;
        break;
    case 27:
        if (JOY_NEW(A_BUTTON | B_BUTTON))
        {
            DexScreen_RemoveBaseStatsPage();
            sPokedexScreenData->state = JOY_NEW(B_BUTTON) ? 18 : 25;
        }
        else
            DexScreen_InputHandler_StartToCry();
        break;

    }
}


/*
 * Returns 1 to flip pages left, 2 to flip pages right, 0 for no action
 */
static int DexScreen_InputHandler_GetShoulderInput(void)
{
    if (!OPTIONS_BUTTON_MODE_USES_LR(gSaveBlock2Ptr->optionsButtonMode))
        return 0;
    if (gMain.newKeys & L_BUTTON)
        return 1;
    else if (gMain.newKeys & R_BUTTON)
        return 2;
    else
        return 0;
}

static void Task_DexScreen_ShowMonPage(u8 taskId)
{
    switch (sPokedexScreenData->state)
    {
    case 0:
        HideBg(3);
        HideBg(2);
        HideBg(1);
        sPokedexScreenData->state = 2;
        break;
    case 1:
        HideBg(2);
        HideBg(1);
        gTasks[taskId].func = Task_DexScreen_NumericalOrder;
        sPokedexScreenData->state = 0;
        break;
    case 2:
        sPokedexScreenData->numMonsOnPage = 1;
        DexScreen_DrawMonDexPage(FALSE);
        sPokedexScreenData->state = 3;
        break;
    case 3:
        CopyBgTilemapBufferToVram(3);
        CopyBgTilemapBufferToVram(2);
        CopyBgTilemapBufferToVram(1);
        CopyBgTilemapBufferToVram(0);
        PlayCry_NormalNoDucking(sPokedexScreenData->dexSpecies, 0, CRY_VOLUME_RS, CRY_PRIORITY_NORMAL);
        sPokedexScreenData->state = 4;
        break;
    case 4:
        BeginNormalPaletteFade(~0x8000, 0, 16, 0, RGB_WHITEALPHA);
        ShowBg(3);
        ShowBg(2);
        ShowBg(1);
        sPokedexScreenData->state = 5;
        break;
    case 5:
        if (JOY_NEW(A_BUTTON))
        {
            RemoveDexPageWindows();
            FillBgTilemapBufferRect_Palette0(1, 0x000, 0, 2, 30, 18);
            CopyBgTilemapBufferToVram(1);
            sPokedexScreenData->state = 7;
        }
        else if (JOY_NEW(B_BUTTON))
        {
            RemoveDexPageWindows();
            BeginNormalPaletteFade(~0x8000, 0, 0, 16, RGB_WHITEALPHA);
            sPokedexScreenData->state = 1;
        }
        else if (JOY_NEW(DPAD_UP) && DexScreen_TryScrollMonsVertical(1))
        {
            RemoveDexPageWindows();
            BeginNormalPaletteFade(~0x8000, 0, 0, 16, RGB_WHITEALPHA);
            sPokedexScreenData->state = 6;
        }
        else if (JOY_NEW(DPAD_DOWN) && DexScreen_TryScrollMonsVertical(0))
        {
            RemoveDexPageWindows();
            BeginNormalPaletteFade(~0x8000, 0, 0, 16, RGB_WHITEALPHA);
            sPokedexScreenData->state = 6;
        }
        else
        {
            DexScreen_InputHandler_StartToCry();
        }
        break;
    case 6:
        HideBg(2);
        HideBg(1);
        sPokedexScreenData->dexSpecies = sPokedexScreenData->characteristicMenuInput;
        sPokedexScreenData->state = 2;
        break;
    case 7:
        DexScreen_DrawMonAreaPage();
        sPokedexScreenData->state = 8;
        break;
    case 8:
        CopyBgTilemapBufferToVram(3);
        CopyBgTilemapBufferToVram(2);
        CopyBgTilemapBufferToVram(1);
        CopyBgTilemapBufferToVram(0);
        sPokedexScreenData->state = 9;
        break;
    case 9:
        if (JOY_NEW(B_BUTTON))
        {
            BeginNormalPaletteFade(~0x8000, 0, 0, 16, RGB_WHITEALPHA);
            sPokedexScreenData->state = 12;
        }
        else if (JOY_NEW(A_BUTTON))
        {
            FillBgTilemapBufferRect_Palette0(2, 0x000, 0, 2, 30, 18);
            FillBgTilemapBufferRect_Palette0(1, 0x000, 0, 2, 30, 18);
            FillBgTilemapBufferRect_Palette0(0, 0x000, 0, 2, 30, 18);
            CopyBgTilemapBufferToVram(2);
            CopyBgTilemapBufferToVram(1);
            CopyBgTilemapBufferToVram(0);
            sPokedexScreenData->state = 10;
        }
        else
        {
            DexScreen_InputHandler_StartToCry();
        }
        break;
    case 10:
        DexScreen_DestroyAreaScreenResources();
        DexScreen_DrawBaseStatsPage();
        sPokedexScreenData->state = 13;
        break;
    case 11:
        DexScreen_DrawMonDexPage(FALSE);
        CopyBgTilemapBufferToVram(3);
        CopyBgTilemapBufferToVram(2);
        CopyBgTilemapBufferToVram(1);
        CopyBgTilemapBufferToVram(0);
        sPokedexScreenData->state = 5;
        break;
    case 12:
        DexScreen_DestroyAreaScreenResources();
        FillBgTilemapBufferRect_Palette0(0, 0x000, 0, 2, 30, 18);
        CopyBgTilemapBufferToVram(0);
        sPokedexScreenData->state = 1;
        break;
    case 13:
        if (JOY_NEW(A_BUTTON | B_BUTTON))
        {
            DexScreen_RemoveBaseStatsPage();
            if (JOY_NEW(B_BUTTON))
            {
                BeginNormalPaletteFade(~0x8000, 0, 0, 16, RGB_WHITEALPHA);
                sPokedexScreenData->state = 1;
            }
            else
                sPokedexScreenData->state = 11;
        }
        else
            DexScreen_InputHandler_StartToCry();
        break;

    }
}

static bool32 DexScreen_TryScrollMonsVertical(u8 direction)
{
    int selectedIndex;
    u16 *itemsAbove_p, *cursorPos_p;

    switch (sPokedexScreenData->dexOrderId)
    {
    default:
    case DEX_ORDER_NUMERICAL_KANTO:
        cursorPos_p = &sPokedexScreenData->kantoOrderMenuCursorPos;
        itemsAbove_p = &sPokedexScreenData->kantoOrderMenuItemsAbove;
        break;
    case DEX_ORDER_ATOZ:
    case DEX_ORDER_TYPE:
    case DEX_ORDER_LIGHTEST:
    case DEX_ORDER_SMALLEST:
        cursorPos_p = &sPokedexScreenData->characteristicOrderMenuCursorPos;
        itemsAbove_p = &sPokedexScreenData->characteristicOrderMenuItemsAbove;
        break;
    case DEX_ORDER_NUMERICAL_NATIONAL:
        cursorPos_p = &sPokedexScreenData->nationalOrderMenuCursorPos;
        itemsAbove_p = &sPokedexScreenData->nationalOrderMenuItemsAbove;
        break;
    }

    selectedIndex = *cursorPos_p + *itemsAbove_p;
    if (direction) // Seek up
    {
        if (selectedIndex == 0)
            return FALSE;

        selectedIndex--;
        while (selectedIndex >= 0) //Should be while (--selectedIndex >= 0) without the selectedIndex-- in the body or before the while at all, but this is needed to match.
        {
            if ((sPokedexScreenData->listItems[selectedIndex].index >> 16) & 1)
            {
                break;
            }
            selectedIndex--;
        }

        if (selectedIndex < 0)
        {
            return FALSE;
        }
    }
    else // Seek down
    {
        if (selectedIndex == sPokedexScreenData->orderedDexCount - 1)
        {
            return FALSE;
        }

        selectedIndex++;
        while (selectedIndex < sPokedexScreenData->orderedDexCount) //Should be while (++selectedIndex < sPokedexScreenData->orderedDexCount) without the selectedIndex++ in the body or before the while at all, but this is needed to match.
        {
            if ((sPokedexScreenData->listItems[selectedIndex].index >> 16) & 1)
                break;
            selectedIndex++;
        }
        if (selectedIndex >= sPokedexScreenData->orderedDexCount)
        {
            return FALSE;
        }
    }
    sPokedexScreenData->characteristicMenuInput = sPokedexScreenData->listItems[selectedIndex].index;

    if (sPokedexScreenData->orderedDexCount > 9)
    {
        if (selectedIndex < 4)
        {
            *cursorPos_p = 0;
            *itemsAbove_p = selectedIndex;
        }
        else if (selectedIndex >= (sPokedexScreenData->orderedDexCount - 4))
        {
            *cursorPos_p = (sPokedexScreenData->orderedDexCount - 9);
            *itemsAbove_p = selectedIndex + 9 - (sPokedexScreenData->orderedDexCount);
        }
        else
        {
            *cursorPos_p = selectedIndex - 4;
            *itemsAbove_p = 4;
        }
    }
    else
    {
        *cursorPos_p = 0;
        *itemsAbove_p = selectedIndex;
    }
    return TRUE;
}

static void DexScreen_RemoveWindow(u8 *windowId_p)
{
    if (*windowId_p != 0xFF)
    {
        RemoveWindow(*windowId_p);
        *windowId_p = 0xFF;
    }
}

static void DexScreen_AddTextPrinterParameterized(u8 windowId, u8 fontId, const u8 *str, u8 x, u8 y, u8 colorIdx)
{
    u8 textColor[3];
    switch (colorIdx)
    {
    case 0:
        textColor[0] = 0;
        textColor[1] = 1;
        textColor[2] = 3;
        break;
    case 1:
        textColor[0] = 0;
        textColor[1] = 5;
        textColor[2] = 1;
        break;
    case 2:
        textColor[0] = 0;
        textColor[1] = 15;
        textColor[2] = 14;
        break;
    case 3:
        textColor[0] = 0;
        textColor[1] = 11;
        textColor[2] = 1;
        break;
    case 4:
        textColor[0] = 0;
        textColor[1] = 1;
        textColor[2] = 2;
        break;
    }
    AddTextPrinterParameterized4(windowId, fontId, x, y, fontId == FONT_SMALL ? 0 : 1, 0, textColor, -1, str);
}

static void DexScreen_PrintNum3LeadingZeroes(u8 windowId, u8 fontId, u16 num, u8 x, u8 y, u8 colorIdx)
{
    u8 buff[4];
    buff[0] = (num / 100) + CHAR_0;
    buff[1] = ((num %= 100) / 10) + CHAR_0;
    buff[2] = (num % 10) + CHAR_0;
    buff[3] = EOS;
    DexScreen_AddTextPrinterParameterized(windowId, fontId, buff, x, y, colorIdx);
}

static void DexScreen_PrintNum3RightAlign(u8 windowId, u8 fontId, u16 num, u8 x, u8 y, u8 colorIdx)
{
    u8 buff[4];
    int i;
    buff[0] = (num / 100) + CHAR_0;
    buff[1] = ((num %= 100) / 10) + CHAR_0;
    buff[2] = (num % 10) + CHAR_0;
    buff[3] = EOS;
    for (i = 0; i < 3; i++)
    {
        if (buff[i] != CHAR_0)
            break;
        buff[i] = CHAR_SPACE;
    }
    DexScreen_AddTextPrinterParameterized(windowId, fontId, buff, x, y, colorIdx);
}

static u32 DexScreen_GetDefaultPersonality(int species)
{
    switch (species)
    {
    case SPECIES_SPINDA:
        return gSaveBlock2Ptr->pokedex.spindaPersonality;
    case SPECIES_UNOWN:
        return gSaveBlock2Ptr->pokedex.unownPersonality;
    default:
        return 0;
    }
}

static void DexScreen_LoadMonPicInWindow(u8 windowId, u16 species, u16 paletteOffset)
{
    LoadMonPicInWindow(species, SHINY_ODDS, DexScreen_GetDefaultPersonality(species), TRUE, paletteOffset >> 4, windowId);
}

static void DexScreen_PrintMonDexNo(u8 windowId, u8 fontId, u16 species, u8 x, u8 y)
{
    const u16 *group = DexScreen_FormGroup(species);
    u16 dexNum = SpeciesToNationalPokedexNum(group == NULL ? species : group[0]);
    DexScreen_AddTextPrinterParameterized(windowId, fontId, gText_PokedexNo, x, y, 0);
    DexScreen_PrintNum3LeadingZeroes(windowId, fontId, dexNum, x + 9, y, 0);
}

s8 DexScreen_GetSetPokedexFlag(u16 nationalDexNo, u8 caseId, bool8 indexIsSpecies)
{
    u8 index;
    u8 bit;
    u8 mask;
    s8 retVal;

    if (indexIsSpecies)
        nationalDexNo = SpeciesToNationalPokedexNum(nationalDexNo);

    nationalDexNo--;
    index = nationalDexNo / 8;
    bit = nationalDexNo % 8;
    mask = 1 << bit;
    retVal = 0;
    switch (caseId)
    {
    case FLAG_GET_SEEN:
        if (gSaveBlock2Ptr->pokedex.seen[index] & mask)
        {
            // Anticheat
            if ((gSaveBlock2Ptr->pokedex.seen[index] & mask) == (gSaveBlock1Ptr->seen1[index] & mask)
                && (gSaveBlock2Ptr->pokedex.seen[index] & mask) == (gSaveBlock1Ptr->seen2[index] & mask))
                retVal = 1;
        }
        break;
    case FLAG_GET_CAUGHT:
        if (gSaveBlock2Ptr->pokedex.owned[index] & mask)
        {
            // Anticheat
            if ((gSaveBlock2Ptr->pokedex.owned[index] & mask) == (gSaveBlock2Ptr->pokedex.seen[index] & mask)
                && (gSaveBlock2Ptr->pokedex.owned[index] & mask) == (gSaveBlock1Ptr->seen1[index] & mask)
                && (gSaveBlock2Ptr->pokedex.owned[index] & mask) == (gSaveBlock1Ptr->seen2[index] & mask))
                retVal = 1;
        }
        break;
    case FLAG_SET_SEEN:
        gSaveBlock2Ptr->pokedex.seen[index] |= mask;
        // Anticheat
        gSaveBlock1Ptr->seen1[index] |= mask;
        gSaveBlock1Ptr->seen2[index] |= mask;
        break;
    case FLAG_SET_CAUGHT:
        gSaveBlock2Ptr->pokedex.owned[index] |= mask;
        break;
    }
    return retVal;
}

static u16 DexScreen_GetDexCount(u8 caseId, bool8 whichDex)
{
    u16 count = 0;
    u16 i;

    switch (whichDex)
    {
    case 0: // Kanto
        for (i = 0; i < KANTO_DEX_COUNT; i++)
        {
            if (IsActivePokedexSpecies(i + 1) && DexScreen_GetSetPokedexFlag(i + 1, caseId, FALSE))
                count++;
        }
        break;
    case 1: // National
        for (i = 0; i < NATIONAL_DEX_COUNT; i++)
        {
            if (IsActivePokedexSpecies(i + 1) && DexScreen_GetSetPokedexFlag(i + 1, caseId, FALSE))
                count++;

        }
        break;
    }
    return count;
}

static void DexScreen_PrintHeaderControlInfo(const u8 *src)
{
    static const u8 colors[] = {11, 1, 2};
    u16 edgeColor = gPlttBufferUnfaded[
        (((u16 *)GetBgTilemapBuffer(3))[0] & 0x3FF) == 14 ? 4 : 3];
    u8 x = 236 - GetStringWidth(FONT_SMALL, src, 0);

    // Remove the old footer mapping before relocating this window. Otherwise
    // first-catch registration displays the same control tiles at both edges.
    if (GetWindowAttribute(1, WINDOW_TILEMAP_TOP) != 0)
        ClearWindowTilemap(1);
    SetWindowAttribute(1, WINDOW_TILEMAP_LEFT, 0);
    SetWindowAttribute(1, WINDOW_TILEMAP_TOP, 0);
    SetWindowAttribute(1, WINDOW_WIDTH, 30);
    ApplyUiHintHeaderTheme(BG_PLTT_ID(15) + 11);
    LoadPalette(&edgeColor, BG_PLTT_ID(15) + 10, sizeof(edgeColor));
    // Do not queue a DMA transfer until the entire header is ready. The generic
    // helper uploads text before scrolling it, allowing VBlank to copy a partial
    // redraw when the habitat menu updates during a visible frame.
    FillWindowPixelBuffer(1, PIXEL_FILL(11));
    AddTextPrinterParameterized4(1, FONT_SMALL, x, 0, 0, 0, colors, TEXT_SKIP_DRAW, src);
    ScrollWindow(1, 0, 1, PIXEL_FILL(11));
    FillWindowPixelRect(1, PIXEL_FILL(10), 0, UI_HINT_HEADER_BACKGROUND_ROW, 240, 1);
    CopyWindowToVram(1, COPYWIN_GFX);
}

bool8 DexScreen_DrawMonPicInCategoryPage(u16 species, u8 slot, u8 numSlots)
{
    struct WindowTemplate template;
    numSlots--;
    DexScreen_DrawCategoryPageMonBackdrop(species, slot, numSlots);
    if (sPokedexScreenData->categoryMonWindowIds[slot] == 0xFF)
    {
        template = sWindowTemplate_CategoryMonIcon;
        template.tilemapLeft = sCategoryPageIconCoords[numSlots][slot][0];
        template.tilemapTop = sCategoryPageIconCoords[numSlots][slot][1];
        template.paletteNum = slot + 1;
        template.baseBlock = slot * 64 + 8;
        sPokedexScreenData->categoryMonWindowIds[slot] = AddWindow(&template);
        FillWindowPixelBuffer(sPokedexScreenData->categoryMonWindowIds[slot], PIXEL_FILL(0));
        DexScreen_LoadMonPicInWindow(sPokedexScreenData->categoryMonWindowIds[slot], species, slot * 16 + 16);
        PutWindowTilemap(sPokedexScreenData->categoryMonWindowIds[slot]);
        CopyWindowToVram(sPokedexScreenData->categoryMonWindowIds[slot], COPYWIN_GFX);
    }
    else
        PutWindowTilemap(sPokedexScreenData->categoryMonWindowIds[slot]);

    if (sPokedexScreenData->categoryMonInfoWindowIds[slot] == 0xFF)
    {
        if (species != SPECIES_NONE)
        {
            template = sWindowTemplate_CategoryMonInfo;
            template.tilemapLeft = sCategoryPageIconCoords[numSlots][slot][2];
            template.tilemapTop = sCategoryPageIconCoords[numSlots][slot][3];
            template.baseBlock = slot * 40 + 0x108;
            sPokedexScreenData->categoryMonInfoWindowIds[slot] = AddWindow(&template);
            CopyToWindowPixelBuffer(sPokedexScreenData->categoryMonInfoWindowIds[slot], sCategoryMonInfoBgTiles, 0, 0);
            DexScreen_PrintMonDexNo(sPokedexScreenData->categoryMonInfoWindowIds[slot], FONT_SMALL, DexScreen_FormGroup(species) ? DexScreen_FormGroup(species)[0] : species, 12, 0);
            DexScreen_AddTextPrinterParameterized(sPokedexScreenData->categoryMonInfoWindowIds[slot], FONT_NORMAL, gSpeciesNames[species], 2, 13, 0);
            DexScreen_DrawFormDots(slot, species);
            if (DexScreen_GetSetPokedexFlag(species, FLAG_GET_CAUGHT, TRUE))
                BlitBitmapRectToWindow(sPokedexScreenData->categoryMonInfoWindowIds[slot], sDexScreen_CaughtIcon, 0, 0, 8, 8, 2, 3, 8, 8);
            if (DexScreen_IsApexSpecies(species))
                DexScreen_CreateApexNameTagMarker(slot, template.tilemapLeft * 8 + 6, template.tilemapTop * 8 + 6);
            PutWindowTilemap(sPokedexScreenData->categoryMonInfoWindowIds[slot]);
            CopyWindowToVram(sPokedexScreenData->categoryMonInfoWindowIds[slot], COPYWIN_GFX);
        }
    }
    else
        PutWindowTilemap(sPokedexScreenData->categoryMonInfoWindowIds[slot]);

    return TRUE;
}

// Reuse the contest judge's 16x16 exclamation bubble (second sheet frame).
static const u32 sApexMarkerTiles[] = INCBIN_U32("graphics/contest/judge_symbols.4bpp.lz");
static const u32 sApexMarkerPalette[] = INCBIN_U32("graphics/contest/judge_symbols.gbapal.lz");
static const struct CompressedSpriteSheet sApexMarkerSheet = {sApexMarkerTiles, 0x380, TAG_APEX_MARKER};
static const union AnimCmd sApexMarkerAnim[] = {
    ANIMCMD_FRAME(4, 1),
    ANIMCMD_END
};
static const union AnimCmd *const sApexMarkerAnims[] = {sApexMarkerAnim};
static const struct OamData sApexMarkerOam = {
    .shape = SPRITE_SHAPE(16x16),
    .size = SPRITE_SIZE(16x16),
    .priority = 0
};

static void DexScreen_CreateApexNameTagMarker(u8 slot, s16 x, s16 y)
{
    struct SpriteTemplate template = gDummySpriteTemplate;

    if (GetSpriteTileStartByTag(TAG_APEX_MARKER) == 0xFFFF)
        LoadCompressedSpriteSheet(&sApexMarkerSheet);
    if (GetSpriteTileStartByTag(TAG_APEX_MARKER) == 0xFFFF)
        return;
    LoadCompressedPalette(sApexMarkerPalette, OBJ_PLTT_ID(PAL_APEX_MARKER), PLTT_SIZE_4BPP);

    template.tileTag = TAG_APEX_MARKER;
    template.paletteTag = TAG_NONE;
    template.oam = &sApexMarkerOam;
    template.anims = sApexMarkerAnims;
    template.callback = SpriteCallbackDummy;
    sPokedexScreenData->categoryApexMarkerSpriteIds[slot] = CreateSprite(&template, x, y, 0);
    if (sPokedexScreenData->categoryApexMarkerSpriteIds[slot] != MAX_SPRITES)
        gSprites[sPokedexScreenData->categoryApexMarkerSpriteIds[slot]].oam.paletteNum = PAL_APEX_MARKER;
}

static void DexScreen_SetApexMarkersVisible(bool8 visible)
{
    u8 i;
    if (sPokedexScreenData->completionBallSpriteId != MAX_SPRITES)
        gSprites[sPokedexScreenData->completionBallSpriteId].invisible = !visible;
    for (i = 0; i < 4; i++)
    {
        u8 spriteId = sPokedexScreenData->categoryApexMarkerSpriteIds[i];
        if (spriteId != MAX_SPRITES)
            gSprites[spriteId].invisible = !visible;
    }
}

static bool8 DexScreen_IsApexSpecies(u16 species)
{
    switch (species)
    {
    case SPECIES_ARTICUNO:
    case SPECIES_ZAPDOS:
    case SPECIES_MOLTRES:
    case SPECIES_MEWTWO:
    case SPECIES_TANGROWTH:
    case SPECIES_ANNIHILAPE:
    case SPECIES_MIME_SR:
    case SPECIES_OSSCYTHE:
    case SPECIES_AMBIPOM:
    case SPECIES_LICKILICKY:
    case SPECIES_MAMOSWINE:
        return TRUE;
    default:
        return FALSE;
    }
}

static void DexScreen_DrawCategoryPageMonBackdrop(u16 species, u8 slot, u8 numSlots)
{
    u8 left = sCategoryPageIconCoords[numSlots][slot][0];
    u8 top = sCategoryPageIconCoords[numSlots][slot][1];

    CopyToBgTilemapBufferRect_ChangePalette(3, sCategoryPageIconWindowBg, left, top, 8, 8, slot + 5);
}

static void DexScreen_DestroyCategoryPageMonIconAndInfoWindows(void)
{
    int i;
    DexScreen_RemoveFormArrows();
    ClearWindowTilemap(0);
    SetWindowAttribute(0, WINDOW_PALETTE_NUM, 15);
    SetWindowAttribute(0, WINDOW_TILEMAP_TOP, 0);
    CopyWindowToVram(0, COPYWIN_MAP);
    for (i = 0; i < 4; i++)
    {
        DexScreen_RemoveWindow(&sPokedexScreenData->categoryMonWindowIds[i]);
        DexScreen_RemoveWindow(&sPokedexScreenData->categoryMonInfoWindowIds[i]);
        DexScreen_RemoveFormDots(i);
        if (sPokedexScreenData->categoryApexMarkerSpriteIds[i] != MAX_SPRITES)
        {
            DestroySprite(&gSprites[sPokedexScreenData->categoryApexMarkerSpriteIds[i]]);
            sPokedexScreenData->categoryApexMarkerSpriteIds[i] = MAX_SPRITES;
        }
    }
    FreeSpriteTilesByTag(TAG_APEX_MARKER);
    if (sPokedexScreenData->completionBallSpriteId != MAX_SPRITES)
    {
        DestroySprite(&gSprites[sPokedexScreenData->completionBallSpriteId]);
        sPokedexScreenData->completionBallSpriteId = MAX_SPRITES;
    }
    FreeSpriteTilesByTag(2004);
}

static void DexScreen_PrintCategoryPageNumbers(u8 windowId, u16 currentPage, u16 totalPages, u16 x, u16 y)
{
    u8 buffer[30];
    u8 *ptr = StringCopy(buffer, gText_Page);
    ptr = ConvertIntToDecimalStringN(ptr, currentPage, STR_CONV_MODE_RIGHT_ALIGN, 2);
    *ptr++ = CHAR_SLASH;
    ptr = ConvertIntToDecimalStringN(ptr, totalPages, STR_CONV_MODE_RIGHT_ALIGN, 2);
    DexScreen_PrintStringWithAlignment(buffer, TEXT_RIGHT);
}

// Independent OBJ graphics keep the completion stamp above the footer, even hidden.
static const u32 sCompletionBallTiles[] = INCBIN_U32("graphics/interface/ball/poke.4bpp");
static const u16 sCompletionBallPalette[] = INCBIN_U16("graphics/interface/ball/poke.gbapal");
// The habitat list uses BG palette 0, not the menu-info icon palette.
// Use its existing colour roles without allocating or changing a palette.
static void DexScreen_DrawHabitatBall(u8 windowId, u8 left, u8 y)
{
    // Palette 0 already provides red, white, grey and black. Preserve the
    // ball's colour roles: nearest-RGB matching merged its red shadow and
    // outline into the same brown, leaving a solid block on the right.
    static const u8 remap[16] = {0, 14, 14, 14, 15, 5, 12, 1, 1, 5, 5, 5, 5, 5, 5, 5};
    u8 x, row;
    const u8 *tiles = (const u8 *)sCompletionBallTiles;
    for (row = 0; row < 16; row++)
        for (x = 0; x < 16; x++)
        {
            u16 offset = ((row / 8) * 2 + x / 8) * 32 + (row % 8) * 4 + (x % 8) / 2;
            u8 pixel = (tiles[offset] >> ((x & 1) * 4)) & 15;
            if (pixel != 0)
                FillWindowPixelRect(windowId, PIXEL_FILL(remap[pixel]), left + x, y + row, 1, 1);
        }
}

static const struct SpriteSheet sCompletionBallSheet = {sCompletionBallTiles, 128, 2004};
static const struct OamData sCompletionBallOam = {
    .shape = SPRITE_SHAPE(16x16), .size = SPRITE_SIZE(16x16), .priority = 0
};
static void DexScreen_UpdateCompletionBall(void)
{
    struct SpriteTemplate template = gDummySpriteTemplate;
    u8 id;
    if (!DexScreen_PageRewardClaimed() && !DexScreen_PageIsOwned())
        return;
    if (sPokedexScreenData->completionBallSpriteId != MAX_SPRITES)
        return;
    LoadSpriteSheet(&sCompletionBallSheet);
    LoadPalette(sCompletionBallPalette, OBJ_PLTT_ID(6), PLTT_SIZE_4BPP);
    template.tileTag = 2004;
    template.oam = &sCompletionBallOam;
    template.callback = SpriteCallbackDummy;
    id = CreateSprite(&template, 230, 152, 0);
    if (id != MAX_SPRITES)
        gSprites[id].oam.paletteNum = 6;
    sPokedexScreenData->completionBallSpriteId = id;
}

// Claims live in previously unused save bytes; existing saves initialize lazily.
#define DEX_PAGE_REWARDS_VERSION 0x44585031
static const u8 sText_PagePickControls[] = _("{DPAD_LEFTRIGHT}PICK {A_BUTTON}OK {B_BUTTON}BACK");
static const u8 sText_PageClaimControls[] = _("{DPAD_LEFTRIGHT}PICK {START_BUTTON}CLAIM {B_BUTTON}BACK");
#include "data/pokemon/pokedex_page_rewards.h"
static const u8 sText_RewardS[] = _("1 EXP. CANDY S + 1 RARE CANDY        ");
static const u8 sText_RewardM[] = _("1 EXP. CANDY M + 1 RARE CANDY        ");
static const u8 sText_RewardL[] = _("1 EXP. CANDY L + 1 RARE CANDY        ");
static const u8 sText_RewardApex[] = _("2 EXP. CANDY L + 1 RARE CANDY        ");
static const u8 sText_RewardHabitat[] = _("HABITAT COMPLETE! 1 EXP. CANDY XL");
static const u8 *const sRewardReceipts[] = {sText_RewardS, sText_RewardM, sText_RewardL, sText_RewardApex, sText_RewardHabitat};
static const u8 sText_PageComplete[] = _(" ");

static const struct PokedexCategoryPage *DexScreen_RewardPage(void)
{
    return &gDexCategories[sPokedexScreenData->category].page[sPokedexScreenData->pageNum];
}

static void DexScreen_InitPageRewards(void)
{
    if (gSaveBlock1Ptr->dexPageRewardsVersion != DEX_PAGE_REWARDS_VERSION)
    {
        memset(gSaveBlock1Ptr->dexPageRewards, 0, sizeof(gSaveBlock1Ptr->dexPageRewards));
        gSaveBlock1Ptr->dexPageRewardsVersion = DEX_PAGE_REWARDS_VERSION;
    }
}

static bool8 DexScreen_PageIsOwned(void)
{
    const struct PokedexCategoryPage *page = DexScreen_RewardPage();
    u8 i;
    // Check the source page, including species not yet visible in the menu.
    if (!page->count)
        return FALSE;
    for (i = 0; i < page->count; i++)
        if (!DexScreen_FormFamilyOwned(page->species[i]))
            return FALSE;
    return TRUE;
}

static bool8 DexScreen_PageRewardClaimed(void)
{
    u16 key = DexScreen_RewardPage()->species[0];
    DexScreen_InitPageRewards();
    return (gSaveBlock1Ptr->dexPageRewards[key / 8] & (1 << (key % 8))) != 0;
}

// Search without changing the displayed page when the habitat boundary is reached.
static s16 DexScreen_FindAdjacentPage(s8 direction)
{
    s16 page;
    for (page = sPokedexScreenData->pageNum + direction;
         page >= sPokedexScreenData->firstPageInCategory
         && page < sPokedexScreenData->lastPageInCategory; page += direction)
        if (DexScreen_IsPageUnlocked(sPokedexScreenData->category, page))
            return page;
    return -1;
}

static void DexScreen_UpdatePageHeader(void)
{
    static const u8 leftPick[] = _("{DPAD_LEFT}PICK {A_BUTTON}OK {B_BUTTON}BACK");
    static const u8 rightPick[] = _("{DPAD_RIGHT}PICK {A_BUTTON}OK {B_BUTTON}BACK");
    static const u8 noPick[] = _("{A_BUTTON}OK {B_BUTTON}BACK");
    static const u8 leftClaim[] = _("{DPAD_LEFT}PICK {START_BUTTON}CLAIM {B_BUTTON}BACK");
    static const u8 rightClaim[] = _("{DPAD_RIGHT}PICK {START_BUTTON}CLAIM {B_BUTTON}BACK");
    static const u8 noClaim[] = _("{START_BUTTON}CLAIM {B_BUTTON}BACK");
    bool8 pending = !DexScreen_PageRewardClaimed() && DexScreen_PageIsOwned();
    bool8 left = (!pending && sPokedexScreenData->categoryCursorPosInPage > 0)
                 || DexScreen_FindAdjacentPage(-1) >= 0;
    bool8 right = (!pending && sPokedexScreenData->categoryCursorPosInPage + 1 < sPokedexScreenData->numMonsOnPage)
                  || DexScreen_FindAdjacentPage(1) >= 0;
    const u8 *text;

    if (left && right)
        text = pending ? sText_PageClaimControls : sText_PagePickControls;
    else if (left)
        text = pending ? leftClaim : leftPick;
    else if (right)
        text = pending ? rightClaim : rightPick;
    else
        text = pending ? noClaim : noPick;
    if (!pending)
    {
        static const u8 formControls[][50] = {
            _("{A_BUTTON}OK {B_BUTTON}BACK"),
            _("{DPAD_LEFT}PICK {A_BUTTON}OK {B_BUTTON}BACK"),
            _("{DPAD_RIGHT}PICK {A_BUTTON}OK {B_BUTTON}BACK"),
            _("{DPAD_LEFTRIGHT}PICK {A_BUTTON}OK {B_BUTTON}BACK"),
            _("{DPAD_UP}PICK {A_BUTTON}OK {B_BUTTON}BACK"),
            _("{DPAD_LEFTUP}PICK {A_BUTTON}OK {B_BUTTON}BACK"),
            _("{DPAD_RIGHTUP}PICK {A_BUTTON}OK {B_BUTTON}BACK"),
            _("{DPAD_LEFTRIGHTUP}PICK {A_BUTTON}OK {B_BUTTON}BACK"),
            _("{DPAD_DOWN}PICK {A_BUTTON}OK {B_BUTTON}BACK"),
            _("{DPAD_LEFTDOWN}PICK {A_BUTTON}OK {B_BUTTON}BACK"),
            _("{DPAD_RIGHTDOWN}PICK {A_BUTTON}OK {B_BUTTON}BACK"),
            _("{DPAD_LEFTRIGHTDOWN}PICK {A_BUTTON}OK {B_BUTTON}BACK"),
            _("{DPAD_UPDOWN}PICK {A_BUTTON}OK {B_BUTTON}BACK"),
            _("{DPAD_LEFTUPDOWN}PICK {A_BUTTON}OK {B_BUTTON}BACK"),
            _("{DPAD_RIGHTUPDOWN}PICK {A_BUTTON}OK {B_BUTTON}BACK"),
            _("{DPAD_ANY}PICK {A_BUTTON}OK {B_BUTTON}BACK")
        };
        u16 species = sPokedexScreenData->pageSpecies[sPokedexScreenData->categoryCursorPosInPage];
        u8 mask = (left ? 1 : 0) | (right ? 2 : 0);
        if (DexScreen_AdjacentForm(species, -1) != SPECIES_NONE)
            mask |= 4;
        if (DexScreen_AdjacentForm(species, 1) != SPECIES_NONE)
            mask |= 8;
        text = formControls[mask];
    }
    DexScreen_PrintHeaderControlInfo(text);
    PutWindowTilemap(1);
    CopyWindowToVram(1, COPYWIN_MAP);
}

static void DexScreen_DrawPageRewardFooter(void)
{
    // Keep the footer separate from the pulsing claim header.
    LoadPalette(&gPlttBufferUnfaded[BG_PLTT_ID(15)], BG_PLTT_ID(14), PLTT_SIZE_4BPP);
    SetWindowAttribute(0, WINDOW_PALETTE_NUM, 14);
    sPokedexScreenData->rewardHeaderPulseTimer = 0;
    SetWindowAttribute(0, WINDOW_TILEMAP_TOP, 18);
    // Prepare the footer graphics, but keep its tiles hidden until a claim.
    DrawUiHintHeader(0, sText_PageComplete, 11, 12, 0, FALSE);
    ClearWindowTilemap(0);
    CopyWindowToVram(0, COPYWIN_MAP);
    DexScreen_UpdatePageHeader();
    PutWindowTilemap(1);
    CopyWindowToVram(1, COPYWIN_MAP);
    DexScreen_UpdateCompletionBall();
}

static void DexScreen_AnimateRewardFooter(void)
{
    u8 width = sPokedexScreenData->rewardFooterRevealWidth;
    if (sPokedexScreenData->rewardFooterHold != 0)
    {
        if (--sPokedexScreenData->rewardFooterHold == 0)
            sPokedexScreenData->rewardFooterRetracting = TRUE;
        return;
    }
    if (sPokedexScreenData->rewardFooterRetracting)
    {
        width = width > 2 ? width - 2 : 0;
        sPokedexScreenData->rewardFooterRevealWidth = width;
        PutWindowTilemap(0);
        FillBgTilemapBufferRect_Palette0(0, 0, 0, 18, 30 - width, 2);
        CopyWindowToVram(0, COPYWIN_MAP);
        return;
    }
    if (width >= 30)
    {
        DrawUiHintHeader(0, sRewardReceipts[sPokedexScreenData->rewardReceipt], 11, 12, 0, TRUE);
        sPokedexScreenData->rewardFooterHold = 120;
        return;
    }
    PutWindowTilemap(0);
    FillBgTilemapBufferRect_Palette0(0, 0, 0, 18, 30 - width, 2);
    CopyWindowToVram(0, COPYWIN_MAP);
    sPokedexScreenData->rewardFooterRevealWidth = width + 2;
}

static void DexScreen_ClaimPageReward(void)
{
    u16 key;
    u8 tier = sDexPageRewardTiers[DexScreen_RewardPage()->species[0]];
    u16 candy = tier == 0 ? ITEM_EXP_CANDY_S : tier == 1 ? ITEM_EXP_CANDY_M : ITEM_EXP_CANDY_L;
    u8 count = tier == 3 ? 2 : 1;
    if (DexScreen_PageRewardClaimed() || !DexScreen_PageIsOwned())
        return;
    // Both candies share a pocket; roll back the first if the second cannot fit.
    if (!CheckBagHasSpace(candy, count) || !CheckBagHasSpace(ITEM_RARE_CANDY, 1))
    {
        PlaySE(SE_HELP_ERROR);
        return;
    }
    if (!AddBagItem(candy, count))
        return;
    if (!AddBagItem(ITEM_RARE_CANDY, 1))
    {
        RemoveBagItem(candy, count);
        return;
    }
    sPokedexScreenData->rewardReceipt = tier;
    key = DexScreen_RewardPage()->species[0];
    gSaveBlock1Ptr->dexPageRewards[key / 8] |= 1 << (key % 8);
    PlaySE(SE_SELECT);
    DexScreen_DrawPageRewardFooter();
    DrawUiHintHeader(0, sText_PageComplete, 11, 12, 0, FALSE);
    ClearWindowTilemap(0);
    CopyWindowToVram(0, COPYWIN_MAP);
    sPokedexScreenData->rewardFooterHold = 0;
    sPokedexScreenData->rewardFooterRetracting = FALSE;
    sPokedexScreenData->rewardFooterRevealWidth = 2;
}

static void DexScreen_InitHabitatRewards(void)
{
    if (gSaveBlock1Ptr->dexHabitatRewardsVersion != 0x44584831)
    {
        gSaveBlock1Ptr->dexHabitatRewardsVersion = 0x44584831;
        gSaveBlock1Ptr->dexHabitatRewards = 0;
    }
}

static bool8 DexScreen_HabitatReady(u8 category)
{
    u8 page, mon;
    DexScreen_InitHabitatRewards();
    // Non-native is a browsing category, not a completable habitat.
    if (category >= DEX_CATEGORY_NON_NATIVE || (gSaveBlock1Ptr->dexHabitatRewards & (1 << category)))
        return FALSE;
    for (page = 0; page < gDexCategories[category].count; page++)
        for (mon = 0; mon < gDexCategories[category].page[page].count; mon++)
            if (!DexScreen_FormFamilyOwned(gDexCategories[category].page[page].species[mon]))
                return FALSE;
    return TRUE;
}

static void DexScreen_UpdateHabitatHeader(void)
{
    s32 category = sPokedexScreenData->selectedHabitat;
    static const u8 left[] = _("{DPAD_LEFTUPDOWN}PICK {A_BUTTON}OK {B_BUTTON}BACK");
    static const u8 right[] = _("{DPAD_RIGHTUPDOWN}PICK {A_BUTTON}OK {B_BUTTON}BACK");
    static const u8 leftClaim[] = _("{DPAD_LEFTUPDOWN}PICK {START_BUTTON}CLAIM {B_BUTTON}BACK");
    static const u8 rightClaim[] = _("{DPAD_RIGHTUPDOWN}PICK {START_BUTTON}CLAIM {B_BUTTON}BACK");
    u8 cursor = sPokedexScreenData->modeSelectCursorPos;
    const u8 *text = cursor >= 10 ? gText_PickOKExit : (cursor & 1) ? left : right;
    DexScreen_InitHabitatRewards();
    if (category >= 0 && category < DEX_CATEGORY_COUNT)
    {
        if (DexScreen_HabitatReady(category))
            text = (cursor & 1) ? leftClaim : rightClaim;

    }
    DexScreen_PrintHeaderControlInfo(text);
    PutWindowTilemap(1);
    CopyWindowToVram(1, COPYWIN_MAP);
}

static void DexScreen_ClaimHabitatReward(void)
{
    s32 category = sPokedexScreenData->selectedHabitat;
    if (category < 0 || category >= DEX_CATEGORY_COUNT || !DexScreen_HabitatReady(category))
        return;
    if (!AddBagItem(ITEM_EXP_CANDY_XL, 1))
    {
        PlaySE(SE_HELP_ERROR);
        return;
    }
    gSaveBlock1Ptr->dexHabitatRewards |= 1 << category;
    sPokedexScreenData->rewardReceipt = 4;
    ClearWindowTilemap(0);
    LoadPalette(&gPlttBufferUnfaded[BG_PLTT_ID(15)], BG_PLTT_ID(14), PLTT_SIZE_4BPP);
    SetWindowAttribute(0, WINDOW_PALETTE_NUM, 14);
    SetWindowAttribute(0, WINDOW_TILEMAP_TOP, 18);
    DrawUiHintHeader(0, sText_PageComplete, 11, 12, 0, FALSE);
    ClearWindowTilemap(0);
    CopyWindowToVram(0, COPYWIN_MAP);
    DexScreen_DrawHabitatGrid();
    sPokedexScreenData->rewardFooterHold = 0;
    sPokedexScreenData->rewardFooterRetracting = FALSE;
    sPokedexScreenData->rewardFooterRevealWidth = 2;
    PlaySE(SE_SELECT);
}

static bool8 DexScreen_CreateCategoryListGfx(bool8 justRegistered)
{
    FillBgTilemapBufferRect_Palette0(3, 2, 0, 0, 30, 20);
    FillBgTilemapBufferRect_Palette0(2, 0, 0, 0, 32, 20);
    FillBgTilemapBufferRect_Palette0(1, 0, 0, 0, 32, 20);
    // Returning from an entry keeps the selected forms and their existing windows.
    if (justRegistered || sPokedexScreenData->state != 18
     || gTasks[sPokedexScreenData->taskId].func != Task_DexScreen_CategorySubmenu)
        DexScreen_CreateCategoryPageSpeciesList(sPokedexScreenData->category, sPokedexScreenData->pageNum);
    // Window 0 is the reward footer during browsing. Do not temporarily move
    // it onto the controls: clearing that legacy title erased the live header.
    if (justRegistered)
    {
        ClearWindowTilemap(0);
        SetWindowAttribute(0, WINDOW_PALETTE_NUM, 15);
        SetWindowAttribute(0, WINDOW_TILEMAP_TOP, 0);
        FillWindowPixelBuffer(0, PIXEL_FILL(11));
        FillWindowPixelRect(0, PIXEL_FILL(12), 0, 15, 240, 1);
        DexScreen_PrintStringWithAlignment(sDexCategoryNamePtrs[sPokedexScreenData->category], TEXT_CENTER);
        CopyWindowToVram(0, COPYWIN_GFX);
        FillWindowPixelBuffer(1, PIXEL_FILL(15));
        CopyWindowToVram(1, COPYWIN_GFX);
    }
    if (sPokedexScreenData->pageSpecies[0] != 0xFFFF)
        DexScreen_DrawMonPicInCategoryPage(sPokedexScreenData->pageSpecies[0], 0, sPokedexScreenData->numMonsOnPage);
    if (sPokedexScreenData->pageSpecies[1] != 0xFFFF)
        DexScreen_DrawMonPicInCategoryPage(sPokedexScreenData->pageSpecies[1], 1, sPokedexScreenData->numMonsOnPage);
    if (sPokedexScreenData->pageSpecies[2] != 0xFFFF)
        DexScreen_DrawMonPicInCategoryPage(sPokedexScreenData->pageSpecies[2], 2, sPokedexScreenData->numMonsOnPage);
    if (sPokedexScreenData->pageSpecies[3] != 0xFFFF)
        DexScreen_DrawMonPicInCategoryPage(sPokedexScreenData->pageSpecies[3], 3, sPokedexScreenData->numMonsOnPage);
    if (!justRegistered)
        DexScreen_DrawPageRewardFooter();
    return FALSE;
}

static void DexScreen_CreateCategoryPageSelectionCursor(u8 cursorPos)
{
    int i;
    u32 palIdx;

    if (cursorPos == 0xFF)
    {
        for (i = 0; i < 4; i++)
        {
            LoadPalette(&sDexScreen_CategoryCursorPals[0], PLTT_ID(i) + PLTT_ID(5) + 2 + BG_PLTT_OFFSET, PLTT_SIZEOF(1));
            LoadPalette(&sDexScreen_CategoryCursorPals[1], PLTT_ID(i) + PLTT_ID(5) + 8 + BG_PLTT_OFFSET, PLTT_SIZEOF(1));
        }
        LoadPalette(&sDexScreen_CategoryCursorPals[0], 0x141, PLTT_SIZEOF(1));
        sPokedexScreenData->categoryPageSelectionCursorTimer = 0;
    }
    else
    {
        sPokedexScreenData->categoryPageSelectionCursorTimer++;
        if (sPokedexScreenData->categoryPageSelectionCursorTimer == 16)
            sPokedexScreenData->categoryPageSelectionCursorTimer = 0;
        palIdx = sPokedexScreenData->categoryPageSelectionCursorTimer >> 2;
        for (i = 0; i < 4; i++)
        {
            if (i == cursorPos)
            {
                if (DexScreen_IsApexSpecies(sPokedexScreenData->pageSpecies[i]))
                {
                    LoadPalette(&sDexScreen_AlphaCategoryCursorPals[2 * palIdx + 0], PLTT_ID(i) + PLTT_ID(5) + 2 + BG_PLTT_OFFSET, PLTT_SIZEOF(1));
                    LoadPalette(&sDexScreen_AlphaCategoryCursorPals[2 * palIdx + 1], PLTT_ID(i) + PLTT_ID(5) + 8 + BG_PLTT_OFFSET, PLTT_SIZEOF(1));
                }
                else
                {
                    LoadPalette(&sDexScreen_CategoryCursorPals[2 * palIdx + 2], PLTT_ID(i) + PLTT_ID(5) + 2 + BG_PLTT_OFFSET, PLTT_SIZEOF(1));
                    LoadPalette(&sDexScreen_CategoryCursorPals[2 * palIdx + 3], PLTT_ID(i) + PLTT_ID(5) + 8 + BG_PLTT_OFFSET, PLTT_SIZEOF(1));
                }
            }
            else
            {
                LoadPalette(&sDexScreen_CategoryCursorPals[0], PLTT_ID(i) + PLTT_ID(5) + 2 + BG_PLTT_OFFSET, PLTT_SIZEOF(1));
                LoadPalette(&sDexScreen_CategoryCursorPals[1], PLTT_ID(i) + PLTT_ID(5) + 8 + BG_PLTT_OFFSET, PLTT_SIZEOF(1));
            }
        }
        if (DexScreen_IsApexSpecies(sPokedexScreenData->pageSpecies[cursorPos]))
            LoadPalette(&sDexScreen_AlphaCategoryCursorPals[2 * palIdx], OBJ_PLTT_ID(4) + 1, PLTT_SIZEOF(1));
        else
            LoadPalette(&sDexScreen_CategoryCursorPals[2 * palIdx + 2], OBJ_PLTT_ID(4) + 1, PLTT_SIZEOF(1));
    }
}

static void DexScreen_UpdateCategoryPageCursorObject(u8 taskId, u8 cursorPos, u8 numMonsInPage)
{
    numMonsInPage--;
    ListMenuUpdateCursorObject(taskId, sCategoryPageIconCoords[numMonsInPage][cursorPos][2] * 8, sCategoryPageIconCoords[numMonsInPage][cursorPos][3] * 8, 0);
}

bool8 DexPage_TileBuffer_CopyCol(const u16 *srcBuf, u8 srcCol, u16 *dstBuf, u8 dstCol)
{
    int i;
    const u16 *src = &srcBuf[srcCol];
    u16 *dst = &dstBuf[dstCol];
    for (i = 0; i < 20; i++)
    {
        *dst = *src;
        dst += 32;
        src += 32;
    }
    return FALSE;
}

bool8 DexPage_TileBuffer_FillCol(u16 tileNo, u16 *tileBuf, u8 x)
{
    int i;
    u16 *dst = &tileBuf[x];
    for (i = 0; i < 20; i++)
    {
        *dst = tileNo;
        dst += 32;
    }
    return FALSE;
}

bool8 DexScreen_TurnCategoryPage_BgEffect(u8 page)
{
    int dstCol;
    int srcCol;
    u16 *bg1buff = GetBgTilemapBuffer(1);
    u16 *bg2buff = GetBgTilemapBuffer(2);
    u16 *bg3buff = GetBgTilemapBuffer(3);
    u16 *bg1mem = sPokedexScreenData->bgBufsMem + 0x800;
    u16 *bg2mem = sPokedexScreenData->bgBufsMem + 0x400;
    u16 *bg3mem = sPokedexScreenData->bgBufsMem + 0x000;
    for (dstCol = 0; dstCol < 30; dstCol++)
    {
        srcCol = sDexScreenPageTurnColumns[page][dstCol];
        if (srcCol == 30)
        {
            DexPage_TileBuffer_FillCol(0x000, bg1buff, dstCol);
            DexPage_TileBuffer_FillCol(0x000, bg2buff, dstCol);
            DexPage_TileBuffer_FillCol(0x00C, bg3buff, dstCol);
        }
        else
        {
            DexPage_TileBuffer_CopyCol(bg1mem, srcCol, bg1buff, dstCol);
            DexPage_TileBuffer_CopyCol(bg2mem, srcCol, bg2buff, dstCol);
            DexPage_TileBuffer_CopyCol(bg3mem, srcCol, bg3buff, dstCol);
        }
    }
    CopyBgTilemapBufferToVram(1);
    CopyBgTilemapBufferToVram(2);
    CopyBgTilemapBufferToVram(3);
    return FALSE;
}

/*
 * Direction = 0: Left; 1: Right
 */
static bool8 DexScreen_FlipCategoryPageInDirection(u8 direction)
{
    u16 color;
    if (IsNationalPokedexEnabled())
        color = sNationalDexPalette[7];
    else
        color = sKantoDexPalette[7];
    switch (sPokedexScreenData->data[0])
    {
    case 0:
        sPokedexScreenData->bgBufsMem = Alloc(3 * BG_SCREEN_SIZE);
        if (direction)
            sPokedexScreenData->data[0] = 6;
        else
            sPokedexScreenData->data[0] = 2;
        break;
    case 1:
        Free(sPokedexScreenData->bgBufsMem);
        return TRUE;
        // Go left
    case 2:
        BeginNormalPaletteFade(0x00007FFF, 0, 0, 16, color);
        sPokedexScreenData->data[0]++;
        break;
    case 3:
        FillBgTilemapBufferRect_Palette0(3, 0x00C, 0, 0, 30, 20);
        FillBgTilemapBufferRect_Palette0(2, 0x000, 0, 0, 32, 20);
        FillBgTilemapBufferRect_Palette0(1, 0x000, 0, 0, 32, 20);
        CopyBgTilemapBufferToVram(1);
        CopyBgTilemapBufferToVram(2);
        CopyBgTilemapBufferToVram(3);
        sPokedexScreenData->data[0]++;
        break;
    case 4:
        BeginNormalPaletteFade(0x00007FFF, 0, 0, 0, color);
        DexScreen_CreateCategoryListGfx(FALSE);
        CpuFastCopy(GetBgTilemapBuffer(3), &sPokedexScreenData->bgBufsMem[0 * BG_SCREEN_SIZE / 2], BG_SCREEN_SIZE);
        CpuFastCopy(GetBgTilemapBuffer(2), &sPokedexScreenData->bgBufsMem[1 * BG_SCREEN_SIZE / 2], BG_SCREEN_SIZE);
        CpuFastCopy(GetBgTilemapBuffer(1), &sPokedexScreenData->bgBufsMem[2 * BG_SCREEN_SIZE / 2], BG_SCREEN_SIZE);
        FillBgTilemapBufferRect_Palette0(3, 0x00C, 0, 0, 30, 20);
        FillBgTilemapBufferRect_Palette0(2, 0x000, 0, 0, 32, 20);
        FillBgTilemapBufferRect_Palette0(1, 0x000, 0, 0, 32, 20);

        sPokedexScreenData->data[1] = 0;
        sPokedexScreenData->data[0]++;
        PlaySE(SE_BALL_TRAY_ENTER);
        break;
    case 5:
        if (sPokedexScreenData->data[1] < 10)
        {
            DexScreen_TurnCategoryPage_BgEffect(sPokedexScreenData->data[1]);
            sPokedexScreenData->data[1]++;
        }
        else
        {
            sPokedexScreenData->data[0] = 1;
        }
        break;
        // Go right
    case 6:
        CpuFastCopy(GetBgTilemapBuffer(3), &sPokedexScreenData->bgBufsMem[0 * BG_SCREEN_SIZE / 2], BG_SCREEN_SIZE);
        CpuFastCopy(GetBgTilemapBuffer(2), &sPokedexScreenData->bgBufsMem[1 * BG_SCREEN_SIZE / 2], BG_SCREEN_SIZE);
        CpuFastCopy(GetBgTilemapBuffer(1), &sPokedexScreenData->bgBufsMem[2 * BG_SCREEN_SIZE / 2], BG_SCREEN_SIZE);

        sPokedexScreenData->data[1] = 9;
        sPokedexScreenData->data[0]++;
        PlaySE(SE_BALL_TRAY_ENTER);
        break;
    case 7:
        if (sPokedexScreenData->data[1] != 0)
        {
            DexScreen_TurnCategoryPage_BgEffect(sPokedexScreenData->data[1]);
            sPokedexScreenData->data[1]--;
        }
        else
        {
#ifdef BUGFIX
            DexScreen_TurnCategoryPage_BgEffect(0);
#else
            DexScreen_TurnCategoryPage_BgEffect(sPokedexScreenData->data[0]);
#endif
            BeginNormalPaletteFade(0x00007FFF, 0, 16, 16, color);
            sPokedexScreenData->data[0]++;
        }
        break;
    case 8:
        gPaletteFade.bufferTransferDisabled = TRUE;
        DexScreen_CreateCategoryListGfx(FALSE);
        CopyBgTilemapBufferToVram(1);
        CopyBgTilemapBufferToVram(2);
        CopyBgTilemapBufferToVram(3);
        sPokedexScreenData->data[0]++;
        break;
    case 9:
        gPaletteFade.bufferTransferDisabled = FALSE;
        BeginNormalPaletteFade(0x00007FFF, 0, 16, 0, color);
        sPokedexScreenData->data[0] = 1;
        break;
    }
    return FALSE;
}

// Scale from 0 to 6
void DexScreen_DexPageZoomEffectFrame(u8 bg, u8 scale)
{
    u8 tileLeft, tileTop, width, height;
    s16 left, top, divY;

    if (!sPokedexScreenData->numMonsOnPage)
    {
        tileLeft = sCategoryPageIconCoords[0][0][2];
        tileTop = sCategoryPageIconCoords[0][0][3];
    }
    else
    {
        tileLeft = sCategoryPageIconCoords[sPokedexScreenData->numMonsOnPage - 1][sPokedexScreenData->categoryCursorPosInPage][2];
        tileTop = sCategoryPageIconCoords[sPokedexScreenData->numMonsOnPage - 1][sPokedexScreenData->categoryCursorPosInPage][3];
    }

    width = 6 + (scale * 4);
    height = 3 + (scale * 2);
    if (width >= 28) // Make sure it's not wider than the screen
        width = 28;
    if (scale == 6)
        height = 16;

    left = tileLeft - ((scale * 4) / 2);
    top = tileTop - ((scale * 2) / 2);
    if ((left + width + 2) >= 30) // Don't wrap right...
        left -= ((left + width + 2) - 30);
    else if (left < 0) // ... left ...
        left = 0;
    if ((top + height + 2) >= 20) // ... down ...
        top -= ((top + height + 2) - 20);
    else if (top < 2) // or up.
        top = 2;

    divY = scale == 6 ? 11 : (top + 1) + ((height / 2) + 1); // The horizontal divider

    // Top edge
    FillBgTilemapBufferRect_Palette0(bg, 4, left, top, 1, 1);
    FillBgTilemapBufferRect_Palette0(bg, 5, left + 1, top, width, 1);
    FillBgTilemapBufferRect_Palette0(bg, BG_TILE_H_FLIP(4), left + 1 + width, top, 1, 1);

    // Bottom edge
    FillBgTilemapBufferRect_Palette0(bg, 10, left, top + 1 + height, 1, 1);
    FillBgTilemapBufferRect_Palette0(bg, 11, left + 1, top + 1 + height, width, 1);
    FillBgTilemapBufferRect_Palette0(bg, BG_TILE_H_FLIP(10), left + 1 + width, top + 1 + height, 1, 1);

    // Left edge
    FillBgTilemapBufferRect_Palette0(bg, 6, left, top + 1, 1, divY - top - 1);
    FillBgTilemapBufferRect_Palette0(bg, 7, left, divY, 1, 1);
    FillBgTilemapBufferRect_Palette0(bg, 9, left, divY + 1, 1, top + height - divY);

    // Right edge
    FillBgTilemapBufferRect_Palette0(bg, BG_TILE_H_FLIP(6), left + 1 + width, top + 1, 1, divY - top - 1);
    FillBgTilemapBufferRect_Palette0(bg, BG_TILE_H_FLIP(7), left + 1 + width, divY, 1, 1);
    FillBgTilemapBufferRect_Palette0(bg, BG_TILE_H_FLIP(9), left + 1 + width, divY + 1, 1, top + height - divY);

    // Interior
    FillBgTilemapBufferRect_Palette0(bg, 1, left + 1, top + 1, width, divY - top - 1);
    FillBgTilemapBufferRect_Palette0(bg, 8, left + 1, divY, width, 1);
    FillBgTilemapBufferRect_Palette0(bg, 2, left + 1, divY + 1, width, top + height - divY);
}

void DexScreen_PrintMonCategory(u8 windowId, u16 species, u8 x, u8 y)
{
    u8 * categoryName;
    u8 index, categoryStr[12];

    species = SpeciesToNationalPokedexNum(species);

    categoryName = (u8 *)gPokedexEntries[species].categoryName;
    index = 0;
    if (DexScreen_GetSetPokedexFlag(species, FLAG_GET_CAUGHT, FALSE))
    {
#if REVISION == 0
        while ((categoryName[index] != CHAR_SPACE) && (index < 11))
#else
        while ((categoryName[index] != EOS) && (index < 11))
#endif
        {
            categoryStr[index] = categoryName[index];
            index++;
        }
    }
    else
    {
        while (index < 11)
        {
            categoryStr[index] = CHAR_QUESTION_MARK;
            index++;
        }
    }

    categoryStr[index] = EOS;

    DexScreen_AddTextPrinterParameterized(windowId, FONT_SMALL, categoryStr, x, y, 0);
    x += GetStringWidth(FONT_SMALL, categoryStr, 0);
    DexScreen_AddTextPrinterParameterized(windowId, FONT_SMALL, gText_PokedexPokemon, x, y, 0);
}

void DexScreen_PrintMonHeight(u8 windowId, u16 species, u8 x, u8 y)
{
    u16 height;
    u32 inches, feet;
    const u8 *labelText;
    u8 buffer[32];
    u8 i;

    species = SpeciesToNationalPokedexNum(species);
    height = gPokedexEntries[species].height;
    labelText = gText_HT;

    i = 0;
    buffer[i++] = EXT_CTRL_CODE_BEGIN;
    buffer[i++] = EXT_CTRL_CODE_MIN_LETTER_SPACING;
    buffer[i++] = 5;
    buffer[i++] = CHAR_SPACE;

    if (DexScreen_GetSetPokedexFlag(species, FLAG_GET_CAUGHT, FALSE))
    {
        inches = 10000 * height / 254; // actually tenths of inches here
        if (inches % 10 >= 5)
            inches += 10;
        feet = inches / 120;
        inches = (inches - (feet * 120)) / 10;
        if (feet / 10 == 0)
        {
            buffer[i++] = 0;
            buffer[i++] = feet + CHAR_0;
        }
        else
        {
            buffer[i++] = feet / 10 + CHAR_0;
            buffer[i++] = feet % 10 + CHAR_0;
        }
        buffer[i++] = CHAR_SGL_QUOTE_RIGHT;
        buffer[i++] = inches / 10 + CHAR_0;
        buffer[i++] = inches % 10 + CHAR_0;
        buffer[i++] = CHAR_DBL_QUOTE_RIGHT;
        buffer[i++] = EOS;
    }
    else
    {
        buffer[i++] = CHAR_QUESTION_MARK;
        buffer[i++] = CHAR_QUESTION_MARK;
        buffer[i++] = CHAR_SGL_QUOTE_RIGHT;
        buffer[i++] = CHAR_QUESTION_MARK;
        buffer[i++] = CHAR_QUESTION_MARK;
        buffer[i++] = CHAR_DBL_QUOTE_RIGHT;
    }

    buffer[i++] = EOS;
    DexScreen_AddTextPrinterParameterized(windowId, FONT_SMALL, labelText, x, y, 0);
    x += 30;
    DexScreen_AddTextPrinterParameterized(windowId, FONT_SMALL, buffer, x, y, 0);
}

void DexScreen_PrintMonWeight(u8 windowId, u16 species, u8 x, u8 y)
{
    u16 weight;
    u32 lbs;
    bool8 output;
    const u8 * labelText;
    const u8 * lbsText;
    u8 buffer[32];
    u8 i;
    u32 j;

    species = SpeciesToNationalPokedexNum(species);
    weight = gPokedexEntries[species].weight;
    labelText = gText_WT;
    lbsText = gText_Lbs;

    i = 0;
    buffer[i++] = EXT_CTRL_CODE_BEGIN;
    buffer[i++] = EXT_CTRL_CODE_MIN_LETTER_SPACING;
    buffer[i++] = 5;

    if (DexScreen_GetSetPokedexFlag(species, FLAG_GET_CAUGHT, FALSE))
    {
        lbs = (weight * 100000) / 4536; // Convert to hundredths of lb

        // Round up to the nearest 0.1 lb
        if (lbs % 10 >= 5)
            lbs += 10;

        output = FALSE;

        if ((buffer[i] = (lbs / 100000) + CHAR_0) == CHAR_0 && !output)
        {
            buffer[i++] = CHAR_SPACE;
        }
        else
        {
            output = TRUE;
            i++;
        }

        lbs %= 100000;
        if ((buffer[i] = (lbs / 10000) + CHAR_0) == CHAR_0 && !output)
        {
            buffer[i++] = CHAR_SPACE;
        }
        else
        {
            output = TRUE;
            i++;
        }

        lbs %= 10000;
        if ((buffer[i] = (lbs / 1000) + CHAR_0) == CHAR_0 && !output)
        {
            buffer[i++] = CHAR_SPACE;
        }
        else
        {
            output = TRUE;
            i++;
        }

        lbs %= 1000;
        buffer[i++] = (lbs / 100) + CHAR_0;
        lbs %= 100;
        buffer[i++] = CHAR_PERIOD;
        buffer[i++] = (lbs / 10) + CHAR_0;
    }
    else
    {
        buffer[i++] = CHAR_QUESTION_MARK;
        buffer[i++] = CHAR_QUESTION_MARK;
        buffer[i++] = CHAR_QUESTION_MARK;
        buffer[i++] = CHAR_QUESTION_MARK;
        buffer[i++] = CHAR_PERIOD;
        buffer[i++] = CHAR_QUESTION_MARK;
    }
    buffer[i++] = CHAR_SPACE;
    buffer[i++] = EXT_CTRL_CODE_BEGIN;
    buffer[i++] = EXT_CTRL_CODE_MIN_LETTER_SPACING;
    buffer[i++] = 0;

    for (j = 0; j < 33 - i && lbsText[j] != EOS; j++)
        buffer[i + j] = lbsText[j];

    buffer[i + j] = EOS;
    DexScreen_AddTextPrinterParameterized(windowId, FONT_SMALL, labelText, x, y, 0);
    x += 30;
    DexScreen_AddTextPrinterParameterized(windowId, FONT_SMALL, buffer, x, y, 0);
}

void DexScreen_PrintMonFlavorText(u8 windowId, u16 species, u8 x, u8 y)
{
    struct TextPrinterTemplate printerTemplate;
    u16 length;
    s32 xCenter;

    species = SpeciesToNationalPokedexNum(species);

    if (DexScreen_GetSetPokedexFlag(species, FLAG_GET_CAUGHT, FALSE))
    {
        printerTemplate.currentChar = gPokedexEntries[species].description;
        printerTemplate.windowId = windowId;
        printerTemplate.fontId = FONT_NORMAL;
        printerTemplate.letterSpacing = 1;
        printerTemplate.lineSpacing = 0;
        printerTemplate.unk = 0;
        printerTemplate.fgColor = 1;
        printerTemplate.bgColor = 0;
        printerTemplate.shadowColor = 2;

        length = GetStringWidth(FONT_NORMAL, gPokedexEntries[species].description, 1);
        xCenter = x + (240 - length) / 2;

        if (xCenter > 0)
            x = xCenter;
        else
            x = 0;

        printerTemplate.x = x;
        printerTemplate.y = y;
        printerTemplate.currentX = x;
        printerTemplate.currentY = y;

        AddTextPrinter(&printerTemplate, TEXT_SKIP_DRAW, NULL);
    }
}

void DexScreen_DrawMonFootprint(u8 windowId, u16 species, u8 x, u8 y)
{
    u16 i, j, unused, tileIdx;
    u8 footprintPixel, footprintTile;
    u8 * buffer;
    u8 * footprint;

    if (!(DexScreen_GetSetPokedexFlag(species, FLAG_GET_CAUGHT, TRUE)))
        return;
    footprint = (u8 *)(gMonFootprintTable[species]);
    buffer = gDecompressionBuffer;
    unused = 0;
    tileIdx = 0;

    // Expand 1bpp to 4bpp
    for (i = 0; i < 32; i++)
    {
        footprintPixel = footprint[i];
        for (j = 0; j < 8 / 2; j++)
        {
            footprintTile = 0;
            if (footprintPixel & (1 << (j * 2)))
                footprintTile |= 0x01;
            if (footprintPixel & (2 << (j * 2)))
                footprintTile |= 0x10;
            buffer[tileIdx] = footprintTile;
            tileIdx++;
        }
    }
    BlitBitmapRectToWindow(windowId, buffer, 0, 0, 16, 16, x, y, 16, 16);
}

static u8 DexScreen_DrawMonDexPage(bool8 justRegistered)
{
    DexScreen_DexPageZoomEffectFrame(3, 6);
    FillBgTilemapBufferRect_Palette0(2, 0, 0, 0, 30, 20);
    FillBgTilemapBufferRect_Palette0(1, 0, 0, 0, 30, 20);
    FillBgTilemapBufferRect_Palette0(0, 0, 0, 2, 30, 18);

    sPokedexScreenData->windowIds[0] = AddWindow(&sWindowTemplate_DexEntry_MonPic);
    sPokedexScreenData->windowIds[1] = AddWindow(&sWindowTemplate_DexEntry_SpeciesStats);
    sPokedexScreenData->windowIds[2] = AddWindow(&sWindowTemplate_DexEntry_FlavorText);

    // Mon pic
    FillWindowPixelBuffer(sPokedexScreenData->windowIds[0], PIXEL_FILL(0));
    DexScreen_LoadMonPicInWindow(sPokedexScreenData->windowIds[0], sPokedexScreenData->dexSpecies, 144);
    PutWindowTilemap(sPokedexScreenData->windowIds[0]);
    CopyWindowToVram(sPokedexScreenData->windowIds[0], COPYWIN_GFX);

    // Species stats
    FillWindowPixelBuffer(sPokedexScreenData->windowIds[1], PIXEL_FILL(0));
    DexScreen_PrintMonDexNo(sPokedexScreenData->windowIds[1], FONT_SMALL, sPokedexScreenData->dexSpecies, 0, 8);
    DexScreen_AddTextPrinterParameterized(sPokedexScreenData->windowIds[1], FONT_NORMAL, gSpeciesNames[sPokedexScreenData->dexSpecies], 28, 8, 0);
    DexScreen_PrintMonCategory(sPokedexScreenData->windowIds[1], sPokedexScreenData->dexSpecies, 0, 24);
    DexScreen_PrintMonHeight(sPokedexScreenData->windowIds[1], sPokedexScreenData->dexSpecies, 0, 36);
    DexScreen_PrintMonWeight(sPokedexScreenData->windowIds[1], sPokedexScreenData->dexSpecies, 0, 48);
    DexScreen_DrawMonFootprint(sPokedexScreenData->windowIds[1], sPokedexScreenData->dexSpecies, 88, 40);
    PutWindowTilemap(sPokedexScreenData->windowIds[1]);
    CopyWindowToVram(sPokedexScreenData->windowIds[1], COPYWIN_GFX);

    // Dex entry
    FillWindowPixelBuffer(sPokedexScreenData->windowIds[2], PIXEL_FILL(0));
    DexScreen_PrintMonFlavorText(sPokedexScreenData->windowIds[2], sPokedexScreenData->dexSpecies, 0, 8);
    PutWindowTilemap(sPokedexScreenData->windowIds[2]);
    CopyWindowToVram(sPokedexScreenData->windowIds[2], COPYWIN_GFX);

    sPokedexScreenData->windowIds[3] = AddWindow(&sWindowTemplate_DexEntry_Types);
    FillWindowPixelBuffer(sPokedexScreenData->windowIds[3], PIXEL_FILL(0));
    ListMenuLoadStdPalAt(BG_PLTT_ID(11), 1);
    if (DexScreen_GetSetPokedexFlag(sPokedexScreenData->dexSpecies, FLAG_GET_CAUGHT, TRUE))
    {
        u16 species = sPokedexScreenData->dexSpecies;
        bool8 dualType = gSpeciesInfo[species].types[0] != gSpeciesInfo[species].types[1];
        BlitMenuInfoIcon(sPokedexScreenData->windowIds[3], 1 + gSpeciesInfo[species].types[0], 0, 0);
        if (dualType)
            BlitMenuInfoIcon(sPokedexScreenData->windowIds[3], 1 + gSpeciesInfo[species].types[1], 0, 14);
    }
    PutWindowTilemap(sPokedexScreenData->windowIds[3]);
    CopyWindowToVram(sPokedexScreenData->windowIds[3], COPYWIN_GFX);

    // Control info
    FillWindowPixelBuffer(1, PIXEL_FILL(15));
    if (justRegistered == FALSE)
    {
        DexScreen_PrintHeaderControlInfo(sText_DexOKBack);
    }
    else
        // Just registered
        DexScreen_PrintHeaderControlInfo(sText_DexOK);
    PutWindowTilemap(1);
    CopyWindowToVram(1, COPYWIN_GFX);

    return 1;
}

u8 RemoveDexPageWindows(void)
{
    ClearWindowTilemap(sPokedexScreenData->windowIds[3]);
    CopyWindowToVram(sPokedexScreenData->windowIds[3], COPYWIN_MAP);
    DexScreen_RemoveWindow(&sPokedexScreenData->windowIds[3]);
    DexScreen_RemoveWindow(&sPokedexScreenData->windowIds[0]);
    DexScreen_RemoveWindow(&sPokedexScreenData->windowIds[1]);
    DexScreen_RemoveWindow(&sPokedexScreenData->windowIds[2]);

    return 0;
}

// Pixel masks keep the availability symbols crisp at native GBA resolution.
static const u16 sDexSunSymbol[16] = {
    0x0180, 0x0180, 0x2004, 0x1008, 0x03C0, 0x07E0, 0x0FF0, 0xCFF3,
    0xCFF3, 0x0FF0, 0x07E0, 0x03C0, 0x1008, 0x2004, 0x0180, 0x0180
};
static const u16 sDexMoonSymbol[16] = {
    0x03C0, 0x0F80, 0x1F00, 0x3E00, 0x3C00, 0x7800, 0x7800, 0x7800,
    0x7800, 0x7C00, 0x3E00, 0x3F08, 0x1FF8, 0x0FF0, 0x07E0, 0x0180
};
static const struct WindowTemplate sWindowTemplate_DexEncounterTimes = {
    .bg = 2, .tilemapLeft = 17, .tilemapTop = 3,
    .width = 12, .height = 5, .paletteNum = 12, .baseBlock = 0x0280
};
static const u8 sText_DexAvailability[] = _("AVAILABILITY");
static void DexScreen_DrawEncounterTimes(u16 species)
{
    static const u16 palette[] = {RGB_WHITE, RGB(28, 19, 3), RGB(10, 14, 25)};
    const u8 textColors[] = {0, 3, 4};
    u8 times = GetSpeciesPokedexEncounterTimes(species);
    u8 windowId = AddWindow(&sWindowTemplate_DexEncounterTimes);
    u8 icon, row, col, x;
    sPokedexScreenData->windowIds[11] = windowId;
    LoadPalette(palette, BG_PLTT_ID(12), sizeof(palette));
    LoadPalette(&gPlttBufferUnfaded[1], BG_PLTT_ID(12) + 3, sizeof(u16));
    LoadPalette(&gPlttBufferUnfaded[3], BG_PLTT_ID(12) + 4, sizeof(u16));
    FillWindowPixelBuffer(windowId, PIXEL_FILL(0));
    AddTextPrinterParameterized3(windowId, FONT_SMALL,
        (96 - GetStringWidth(FONT_SMALL, sText_DexAvailability, 0)) / 2,
        0, textColors, TEXT_SKIP_DRAW, sText_DexAvailability);
    for (icon = 0; icon < 2; icon++)
    {
        const u16 *mask = icon == 0 ? sDexSunSymbol : sDexMoonSymbol;
        if (!(times & (1 << icon)))
            continue;
        x = times == (DEX_ENCOUNTER_DAY | DEX_ENCOUNTER_NIGHT) ? 18 + 36 * icon : 36;
        for (row = 0; row < 16; row++)
            for (col = 0; col < 16; col++)
                if (mask[row] & (1 << (15 - col)))
                    FillWindowPixelRect(windowId, PIXEL_FILL(icon + 1), x + col * 3 / 2, 16 + row * 3 / 2,
                        (col + 1) * 3 / 2 - col * 3 / 2, (row + 1) * 3 / 2 - row * 3 / 2);
    }
    PutWindowTilemap(windowId);
    CopyWindowToVram(windowId, COPYWIN_FULL);
}

u8 DexScreen_DrawMonAreaPage(void)
{
    int i;
    u8 width, height;
    bool8 monIsCaught;
    s16 left, top;
    u16 speciesId, species;
    u16 kantoMapVoff;

    species = sPokedexScreenData->dexSpecies;
    speciesId = SpeciesToNationalPokedexNum(species);
    monIsCaught = DexScreen_GetSetPokedexFlag(species, FLAG_GET_CAUGHT, TRUE);
    width = 28;
    height = 16;
    left = 0;
    top = 2;

    FillBgTilemapBufferRect_Palette0(3, 4, left, top, 1, 1);
    FillBgTilemapBufferRect_Palette0(3, BG_TILE_H_FLIP(4), left + 1 + width, top, 1, 1);
    FillBgTilemapBufferRect_Palette0(3, BG_TILE_V_FLIP(4), left, top + 1 + height, 1, 1);
    FillBgTilemapBufferRect_Palette0(3, BG_TILE_H_V_FLIP(4), left + 1 + width, top + 1 + height, 1, 1);
    FillBgTilemapBufferRect_Palette0(3, 5, left + 1, top, width, 1);
    FillBgTilemapBufferRect_Palette0(3, BG_TILE_V_FLIP(5), left + 1, top + 1 + height, width, 1);
    FillBgTilemapBufferRect_Palette0(3, 6, left, top + 1, 1, height);
    FillBgTilemapBufferRect_Palette0(3, BG_TILE_H_FLIP(6), left + 1 + width, top + 1, 1, height);
    FillBgTilemapBufferRect_Palette0(3, 1, left + 1, top + 1, width, height);
    FillBgTilemapBufferRect_Palette0(0, 0, 0, 2, 30, 18);

    FillBgTilemapBufferRect_Palette0(2, 0, 0, 0, 30, 20);
    FillBgTilemapBufferRect_Palette0(1, 0, 0, 0, 30, 20);

    width = 13;
    height = 12;
    left = 1;
    top = 5;
    FillBgTilemapBufferRect_Palette0(0, 29, left, top, 1, 1);
    FillBgTilemapBufferRect_Palette0(0, BG_TILE_H_FLIP(29), left + 1 + width, top, 1, 1);
    FillBgTilemapBufferRect_Palette0(0, BG_TILE_V_FLIP(29), left, top + 1 + height, 1, 1);
    FillBgTilemapBufferRect_Palette0(0, BG_TILE_H_V_FLIP(29), left + 1 + width, top + 1 + height, 1, 1);
    FillBgTilemapBufferRect_Palette0(0, 30, left + 1, top, width, 1);
    FillBgTilemapBufferRect_Palette0(0, BG_TILE_V_FLIP(30), left + 1, top + 1 + height, width, 1);
    FillBgTilemapBufferRect_Palette0(0, 31, left, top + 1, 1, height);
    FillBgTilemapBufferRect_Palette0(0, BG_TILE_H_FLIP(31), left + 1 + width, top + 1, 1, height);

    // Nine map rows end at row 19, aligned with the size panel bottom.
    kantoMapVoff = 6;

    sPokedexScreenData->windowIds[0] = AddWindow(&sWindowTemplate_AreaMap_Kanto);
    CopyToWindowPixelBuffer(sPokedexScreenData->windowIds[0], (void *)sTilemap_AreaMap_Kanto, 0, 0);
    SetWindowAttribute(sPokedexScreenData->windowIds[0], WINDOW_TILEMAP_TOP,
                       GetWindowAttribute(sPokedexScreenData->windowIds[0], WINDOW_TILEMAP_TOP) + kantoMapVoff);
    PutWindowTilemap(sPokedexScreenData->windowIds[0]);
    sPokedexScreenData->windowIds[9] = AddWindow(&sWindowTemplate_AreaMap_Size);
    sPokedexScreenData->windowIds[10] = AddWindow(&sWindowTemplate_AreaMap_Area);
    // Print "Size"
    FillWindowPixelBuffer(sPokedexScreenData->windowIds[9], PIXEL_FILL(0));
    {
        s32 strWidth = GetStringWidth(FONT_SMALL, gText_Size, 0);
        DexScreen_AddTextPrinterParameterized(sPokedexScreenData->windowIds[9], FONT_SMALL, gText_Size, (sWindowTemplate_AreaMap_Size.width * 8 - strWidth) / 2, 0, 0);
    }
    PutWindowTilemap(sPokedexScreenData->windowIds[9]);
    CopyWindowToVram(sPokedexScreenData->windowIds[9], COPYWIN_GFX);

    // Print "Area"
    FillWindowPixelBuffer(sPokedexScreenData->windowIds[10], PIXEL_FILL(0));
    {
        s32 strWidth = GetStringWidth(FONT_SMALL, gText_Area, 0);
        DexScreen_AddTextPrinterParameterized(sPokedexScreenData->windowIds[10], FONT_SMALL, gText_Area, (sWindowTemplate_AreaMap_Area.width * 8 - strWidth) / 2, 4, 0);
    }
    SetWindowAttribute(sPokedexScreenData->windowIds[10], WINDOW_TILEMAP_TOP, GetWindowAttribute(sPokedexScreenData->windowIds[10], WINDOW_TILEMAP_TOP) + kantoMapVoff);
    PutWindowTilemap(sPokedexScreenData->windowIds[10]);
    CopyWindowToVram(sPokedexScreenData->windowIds[10], COPYWIN_GFX);

    // Show live size comparison.
    ResetAllPicSprites();
    LoadPalette(sPalette_Silhouette, OBJ_PLTT_ID(2), PLTT_SIZE_4BPP);

    if (monIsCaught)
    {
        u16 spriteId;
        u16 pokemonScale = gPokedexEntries[speciesId].pokemonScale;
        s16 pokemonOffset = gPokedexEntries[speciesId].pokemonOffset;
        u16 trainerScale = gPokedexEntries[speciesId].trainerScale;
        s16 trainerOffset = gPokedexEntries[speciesId].trainerOffset;

        if (pokemonScale == 0)
            pokemonScale = 256;
        if (trainerScale == 0)
            trainerScale = 256;

        spriteId = CreateMonPicSprite_HandleDeoxys(species, SHINY_ODDS, DexScreen_GetDefaultPersonality(species), TRUE, gPokedexEntries[speciesId].pokemonX, 112, 2, TAG_NONE);
        if (spriteId != 0xFFFF)
        {
            sPokedexScreenData->windowIds[14] = spriteId;
            gSprites[spriteId].oam.paletteNum = 2;
            gSprites[spriteId].oam.affineMode = ST_OAM_AFFINE_DOUBLE;
            CalcCenterToCornerVec(&gSprites[spriteId], gSprites[spriteId].oam.shape, gSprites[spriteId].oam.size, gSprites[spriteId].oam.affineMode);
            gSprites[spriteId].oam.matrixNum = 2;
            gSprites[spriteId].oam.priority = 1;
            gSprites[spriteId].y2 = pokemonOffset;
            SetOamMatrix(2, pokemonScale, 0, 0, pokemonScale);
        }
        else
        {
            sPokedexScreenData->windowIds[14] = 0xff;
        }

        spriteId = DexScreen_CreateSizeComparisonTrainerPicSprite(gPokedexEntries[speciesId].trainerX, 112);
        if (spriteId != 0xFFFF)
        {
            sPokedexScreenData->windowIds[15] = spriteId;
            gSprites[spriteId].oam.affineMode = ST_OAM_AFFINE_DOUBLE;
            CalcCenterToCornerVec(&gSprites[spriteId], gSprites[spriteId].oam.shape, gSprites[spriteId].oam.size, gSprites[spriteId].oam.affineMode);
            gSprites[spriteId].oam.matrixNum = 1;
            gSprites[spriteId].oam.priority = 1;
            gSprites[spriteId].y2 = trainerOffset;
            SetOamMatrix(1, trainerScale, 0, 0, trainerScale);
        }
        else
        {
            sPokedexScreenData->windowIds[15] = 0xff;
        }

        LoadPalette(sPalette_Silhouette, OBJ_PLTT_ID(2), PLTT_SIZE_4BPP);
    }
    else
    {
        sPokedexScreenData->windowIds[14] = 0xff;
        sPokedexScreenData->windowIds[15] = 0xff;
    }

    // Create the area markers
    sPokedexScreenData->areaMarkersTaskId = CreatePokedexAreaMarkers(species, TAG_AREA_MARKERS, 3, kantoMapVoff * 8);
    if (GetNumPokedexAreaMarkers(sPokedexScreenData->areaMarkersTaskId) == 0)
    {
        // No markers, display "Area Unknown"
        BlitBitmapRectToWindow(sPokedexScreenData->windowIds[0], (void *)sBlitTiles_WideEllipse, 0, 0, 88, 16, 4, 28, 88, 16);
        {
            s32 strWidth = GetStringWidth(FONT_SMALL, gText_AreaUnknown, 0);
            DexScreen_AddTextPrinterParameterized(sPokedexScreenData->windowIds[0], FONT_SMALL, gText_AreaUnknown, (96 - strWidth) / 2, 29, 0);
        }
    }
    CopyWindowToVram(sPokedexScreenData->windowIds[0], COPYWIN_GFX);

    // Availability is meaningful only when this page has a catchable area.
    if (GetNumPokedexAreaMarkers(sPokedexScreenData->areaMarkersTaskId) != 0)
        DexScreen_DrawEncounterTimes(species);

    // Draw the control info
    DexScreen_PrintHeaderControlInfo(sText_DexOKBack);
    PutWindowTilemap(1);
    CopyWindowToVram(1, COPYWIN_GFX);

    return 1;
}


u8 DexScreen_DestroyAreaScreenResources(void)
{
    int i;

    DestroyPokedexAreaMarkers(sPokedexScreenData->areaMarkersTaskId);

    for (i = 0; i < 13; i++)
        DexScreen_RemoveWindow(&sPokedexScreenData->windowIds[i]);
    if (sPokedexScreenData->windowIds[15] != 0xff)
        DexScreen_DestroySizeComparisonTrainerPicSprite(sPokedexScreenData->windowIds[15]);
    if (sPokedexScreenData->windowIds[14] != 0xff)
        FreeAndDestroyMonPicSprite(sPokedexScreenData->windowIds[14]);
    return 0;
}

static u16 DexScreen_CreateSizeComparisonTrainerPicSprite(s16 x, s16 y)
{
    u16 trainerPicId = PlayerGenderToFrontTrainerPicId(gSaveBlock2Ptr->playerGender, TRUE);
    struct SpriteTemplate spriteTemplate;
    u8 spriteId;
    u8 paletteNum;

    LoadCompressedSpriteSheet(&gTrainerFrontPicTable[trainerPicId]);
    LoadCompressedSpritePalette(&gTrainerFrontPicPaletteTable[trainerPicId]);

    spriteTemplate = gDummySpriteTemplate;
    spriteTemplate.tileTag = gTrainerFrontPicTable[trainerPicId].tag;
    spriteTemplate.paletteTag = gTrainerFrontPicPaletteTable[trainerPicId].tag;
    spriteTemplate.oam = &sOamData_SizeComparisonTrainer;
    spriteTemplate.anims = gTrainerFrontAnimsPtrTable[trainerPicId];
    spriteTemplate.affineAnims = gDummySpriteAffineAnimTable;
    spriteTemplate.callback = SpriteCallbackDummy;

    spriteId = CreateSprite(&spriteTemplate, x, y, 0);
    if (spriteId == MAX_SPRITES)
    {
        FreeSpriteTilesByTag(gTrainerFrontPicTable[trainerPicId].tag);
        FreeSpritePaletteByTag(gTrainerFrontPicPaletteTable[trainerPicId].tag);
        return 0xFFFF;
    }

    paletteNum = IndexOfSpritePaletteTag(gTrainerFrontPicPaletteTable[trainerPicId].tag);
    if (paletteNum >= 16)
    {
        DestroySprite(&gSprites[spriteId]);
        FreeSpriteTilesByTag(gTrainerFrontPicTable[trainerPicId].tag);
        FreeSpritePaletteByTag(gTrainerFrontPicPaletteTable[trainerPicId].tag);
        return 0xFFFF;
    }

    gSprites[spriteId].oam.paletteNum = paletteNum;
    LoadPalette(sPalette_Silhouette, OBJ_PLTT_ID(paletteNum), PLTT_SIZE_4BPP);
    return spriteId;
}

static void DexScreen_DestroySizeComparisonTrainerPicSprite(u16 spriteId)
{
    u16 trainerPicId = PlayerGenderToFrontTrainerPicId(gSaveBlock2Ptr->playerGender, TRUE);

    DestroySprite(&gSprites[spriteId]);
    FreeSpriteTilesByTag(gTrainerFrontPicTable[trainerPicId].tag);
    FreeSpritePaletteByTag(gTrainerFrontPicPaletteTable[trainerPicId].tag);
}

static int DexScreen_CanShowMonInDex(u16 species)
{
    return IsActivePokedexSpecies(SpeciesToNationalPokedexNum(species));
}

static int DexScreen_CanShowMonInCategory(u8 categoryNum, u16 species)
{
    return DexScreen_CanShowMonInDex(species);
}

static u16 DexScreen_SeenForm(u16 species)
{
    const u16 *group;
    u8 i;
    if (DexScreen_GetSetPokedexFlag(species, FLAG_GET_SEEN, TRUE))
        return species;
    group = DexScreen_FormGroup(species);
    if (group != NULL)
        for (i = 0; i < 3 && group[i] != SPECIES_NONE; i++)
            if (DexScreen_GetSetPokedexFlag(group[i], FLAG_GET_SEEN, TRUE))
                return group[i];
    return SPECIES_NONE;
}

static u8 DexScreen_IsPageUnlocked(u8 categoryNum, u8 pageNum)
{
    int i, count;
    u16 species;

    count = gDexCategories[categoryNum].page[pageNum].count;

    for (i = 0; i < 4; i++)
    {
        if (i < count)
        {
            species = gDexCategories[categoryNum].page[pageNum].species[i];
            if (DexScreen_CanShowMonInCategory(categoryNum, species) == TRUE && DexScreen_SeenForm(species) != SPECIES_NONE)
                return TRUE;
        }
    }
    return FALSE;
}

static bool8 DexScreen_IsCategoryUnlocked(u8 categoryNum)
{
    int i;
    u8 count;

    count = gDexCategories[categoryNum].count;

    for (i = 0; i < count; i++)
        if (DexScreen_IsPageUnlocked(categoryNum, i))
            return 1;

    return 0;
}

void DexScreen_CreateCategoryPageSpeciesList(u8 categoryNum, u8 pageNum)
{
    int i, count;
    u16 species;

    count = gDexCategories[categoryNum].page[pageNum].count;
    sPokedexScreenData->numMonsOnPage = 0;

    for (i = 0; i < 4; i++)
        sPokedexScreenData->pageSpecies[i] = 0xffff;
    for (i = 0; i < count; i++)
    {
        species = gDexCategories[categoryNum].page[pageNum].species[i];
        if (DexScreen_CanShowMonInCategory(categoryNum, species) == TRUE && DexScreen_SeenForm(species) != SPECIES_NONE)
        {
            sPokedexScreenData->pageSpecies[sPokedexScreenData->numMonsOnPage] = DexScreen_SeenForm(species);
            sPokedexScreenData->numMonsOnPage++;
        }
    }
}

static u8 DexScreen_GetPageLimitsForCategory(u8 category)
{
    int i;
    u8 count, firstPage, lastPage;

    count = gDexCategories[category].count;
    firstPage = 0xff;
    lastPage = 0xff;

    for (i = 0; i < count; i++)
        if (DexScreen_IsPageUnlocked(category, i))
        {
            if (firstPage == 0xff)
                firstPage = i;
            lastPage = i;
        }
    if (lastPage != 0xff)
    {
        sPokedexScreenData->firstPageInCategory = firstPage;
        sPokedexScreenData->lastPageInCategory = lastPage + 1;
        return FALSE;
    }
    else
    {
        sPokedexScreenData->firstPageInCategory = 0;
        sPokedexScreenData->lastPageInCategory = 0;
        return TRUE;
    }
}

static u8 DexScreen_LookUpCategoryBySpecies(u16 species)
{
    int i, j, k, categoryCount, categoryPageCount, posInPage;
    u16 dexSpecies;

    for (i = 0; i < NELEMS(gDexCategories); i++)
    {
        categoryCount = gDexCategories[i].count;
        for (j = 0; j < categoryCount; j++)
        {
            categoryPageCount = gDexCategories[i].page[j].count;
            for (k = 0, posInPage = 0; k < categoryPageCount; k++)
            {
                dexSpecies = gDexCategories[i].page[j].species[k];
                if (species == dexSpecies)
                {
                    sPokedexScreenData->category = i;
                    sPokedexScreenData->pageNum = j;
                    sPokedexScreenData->categoryCursorPosInPage = posInPage;
                    return FALSE;
                }
                if (DexScreen_CanShowMonInCategory(i, dexSpecies) == TRUE && DexScreen_GetSetPokedexFlag(dexSpecies, FLAG_GET_SEEN, TRUE))
                    posInPage++;
            }
        }
    }
    return TRUE;
}

static u8 DexScreen_PageNumberToRenderablePages(u16 page)
{
    int i, count;

    for (i = 0, count = 0; i < page; i++)
        if (DexScreen_IsPageUnlocked(sPokedexScreenData->category, i))
            count++;

    return count + 1;
}

void DexScreen_InputHandler_StartToCry(void)
{
    if (JOY_NEW(START_BUTTON))
        PlayCry_NormalNoDucking(sPokedexScreenData->dexSpecies, 0, CRY_VOLUME_RS, CRY_PRIORITY_NORMAL);
}

u8 DexScreen_RegisterMonToPokedex(u16 species)
{
    DexScreen_GetSetPokedexFlag(species, FLAG_SET_SEEN, TRUE);
    DexScreen_GetSetPokedexFlag(species, FLAG_SET_CAUGHT, TRUE);

    if (!DexScreen_CanShowMonInDex(species))
        return CreateTask(Task_DexScreen_RegisterNonKantoMonBeforeNationalDex, 0);

    DexScreen_LoadResources();
    gTasks[sPokedexScreenData->taskId].func = Task_DexScreen_RegisterMonToPokedex;
    DexScreen_LookUpCategoryBySpecies(species);

    return sPokedexScreenData->taskId;
}

static void Task_DexScreen_RegisterNonKantoMonBeforeNationalDex(u8 taskId)
{
    DestroyTask(taskId);
}

static void Task_DexScreen_RegisterMonToPokedex(u8 taskId)
{
    switch (sPokedexScreenData->state)
    {
    case 0:
        DexScreen_GetPageLimitsForCategory(sPokedexScreenData->category);
        if (sPokedexScreenData->pageNum < sPokedexScreenData->firstPageInCategory)
            sPokedexScreenData->pageNum = sPokedexScreenData->firstPageInCategory;
        sPokedexScreenData->state = 3;
        break;
    case 1:
        RemoveDexPageWindows();
        DexScreen_DestroyCategoryPageMonIconAndInfoWindows();

        gMain.state = 0;
        sPokedexScreenData->state = 2;
        break;
    case 2:
        if (DoClosePokedex())
            DestroyTask(taskId);
        break;
    case 3:
        DexScreen_CreateCategoryListGfx(TRUE);
        PutWindowTilemap(0);
        PutWindowTilemap(1);

        CopyBgTilemapBufferToVram(3);
        CopyBgTilemapBufferToVram(2);
        CopyBgTilemapBufferToVram(1);
        CopyBgTilemapBufferToVram(0);

        DexScreen_CreateCategoryPageSelectionCursor(0xff);

        sPokedexScreenData->state = 4;
        break;
    case 4:
        gPaletteFade.bufferTransferDisabled = 0;
        BeginNormalPaletteFade(PALETTES_ALL, 0, 16, 0, 0xffff);
        ShowBg(3);
        ShowBg(2);
        ShowBg(1);
        ShowBg(0);

        sPokedexScreenData->state = 5;
        break;
    case 5:
        gTasks[taskId].data[0] = 30;
        sPokedexScreenData->categoryPageCursorTaskId = ListMenuAddCursorObjectInternal(&sCursorStruct_CategoryPage, 0);
        sPokedexScreenData->state = 6;
        break;
    case 6:
        DexScreen_CreateCategoryPageSelectionCursor(sPokedexScreenData->categoryCursorPosInPage);
        DexScreen_UpdateCategoryPageCursorObject(sPokedexScreenData->categoryPageCursorTaskId, sPokedexScreenData->categoryCursorPosInPage, sPokedexScreenData->numMonsOnPage);

        if (gTasks[taskId].data[0])
            gTasks[taskId].data[0]--;
        else
        {
            ListMenuRemoveCursorObject(sPokedexScreenData->categoryPageCursorTaskId, 0);
            sPokedexScreenData->state = 7;
        }
        break;
    case 7:
        sPokedexScreenData->dexSpecies = sPokedexScreenData->pageSpecies[sPokedexScreenData->categoryCursorPosInPage];
        sPokedexScreenData->state = 8;
        break;
    case 8:
        DexScreen_DrawMonDexPage(TRUE);
        sPokedexScreenData->state = 9;
        break;
    case 9:
        sPokedexScreenData->data[0] = 0;
        sPokedexScreenData->data[1] = 0;
        sPokedexScreenData->state++;
    case 10:
        if (sPokedexScreenData->data[1] < 6)
        {
            if (sPokedexScreenData->data[0])
            {
                DexScreen_DexPageZoomEffectFrame(0, sPokedexScreenData->data[1]);
                CopyBgTilemapBufferToVram(0);
                sPokedexScreenData->data[0] = 4;
                sPokedexScreenData->data[1]++;
            }
            else
                sPokedexScreenData->data[0]--;
        }
        else
        {
            FillBgTilemapBufferRect_Palette0(0, 0, 0, 2, 30, 18);
            CopyBgTilemapBufferToVram(3);
            CopyBgTilemapBufferToVram(2);
            CopyBgTilemapBufferToVram(1);
            CopyBgTilemapBufferToVram(0);

            PlayCry_NormalNoDucking(sPokedexScreenData->dexSpecies, 0, CRY_VOLUME_RS, CRY_PRIORITY_NORMAL);
            sPokedexScreenData->data[0] = 0;
            sPokedexScreenData->state = 11;
        }
        break;
    case 11:
        if (JOY_NEW(A_BUTTON | B_BUTTON))
            sPokedexScreenData->state = 2;
        break;
    }
}

void DexScreen_PrintStringWithAlignment(const u8 * str, s32 mode)
{
    u32 x;

    switch (mode)
    {
    case TEXT_LEFT:
        x = 8;
        break;
    case TEXT_CENTER:
        x = (u32)(240 - GetStringWidth(FONT_NORMAL, str, 0)) / 2;
        break;
    case TEXT_RIGHT:
    default:
        x = 232 - GetStringWidth(FONT_NORMAL, str, 0);
        break;
    }

    DexScreen_AddTextPrinterParameterized(0, FONT_NORMAL, str, x, 2, 4);
}

static const struct WindowTemplate sWindowTemplate_DexBaseStats = {
    .bg = 1, .tilemapLeft = 1, .tilemapTop = 3,
    .width = 28, .height = 16, .paletteNum = 12, .baseBlock = 0x01a8
};
static const u16 sDexBaseStatsPalette[16] = {
    RGB_WHITE, RGB_BLACK, RGB(22,22,22), RGB_WHITE,
    RGB(26,9,9), RGB(27,16,5), RGB(25,22,5),
    RGB(10,16,25), RGB(9,21,13), RGB(23,11,20), RGB(27,28,26)
};
static const u8 sText_DexBaseStats[] = _("BASE STATS");
static const u8 sText_DexTotal[] = _("TOTAL");
static const u8 sDexStatLabels[][9] = {
    _("HP"), _("ATTACK"), _("DEFENSE"), _("SP. ATK"), _("SP. DEF"), _("SPEED")
};
static const u8 sText_DexUnknownStat[] = _("???");

static void DexScreen_DrawBaseStatsPage(void)
{
    u16 species = sPokedexScreenData->dexSpecies;
    const struct SpeciesInfo *info = &gSpeciesInfo[species];
    u16 stats[6];
    u16 total = 0;
    u8 i, windowId, y;
    u8 buffer[8];
    const u8 colors[] = {3, 1, 2};
    bool8 caught = DexScreen_GetSetPokedexFlag(species, FLAG_GET_CAUGHT, TRUE);

    stats[0] = info->baseHP;
    stats[1] = info->baseAttack;
    stats[2] = info->baseDefense;
    stats[3] = info->baseSpAttack;
    stats[4] = info->baseSpDefense;
    stats[5] = info->baseSpeed;
    windowId = AddWindow(&sWindowTemplate_DexBaseStats);
    sPokedexScreenData->windowIds[0] = windowId;
    LoadPalette(sDexBaseStatsPalette, BG_PLTT_ID(12), sizeof(sDexBaseStatsPalette));
    // Match the entry page's ink and warm text shadow, retaining coloured bars.
    LoadPalette(&gPlttBufferUnfaded[1], BG_PLTT_ID(12) + 1, sizeof(u16));
    LoadPalette(&gPlttBufferUnfaded[3], BG_PLTT_ID(12) + 2, sizeof(u16));
    LoadPalette(&gPlttBufferUnfaded[5], BG_PLTT_ID(12) + 3, sizeof(u16));
    FillWindowPixelBuffer(windowId, PIXEL_FILL(3));
    AddTextPrinterParameterized3(windowId, FONT_NORMAL,
        (sWindowTemplate_DexBaseStats.width * 8 - GetStringWidth(FONT_NORMAL, sText_DexBaseStats, 0)) / 2,
        0, colors, TEXT_SKIP_DRAW, sText_DexBaseStats);
    for (i = 0; i < 6; i++)
    {
        total += stats[i];
        y = 30 + i * 14;
        AddTextPrinterParameterized3(windowId, FONT_NORMAL, 4, y, colors, TEXT_SKIP_DRAW, sDexStatLabels[i]);
        if (caught)
            ConvertIntToDecimalStringN(buffer, stats[i], STR_CONV_MODE_RIGHT_ALIGN, 3);
        else
            StringCopy(buffer, sText_DexUnknownStat);
        AddTextPrinterParameterized3(windowId, FONT_NORMAL, 65, y, colors, TEXT_SKIP_DRAW, buffer);
        FillWindowPixelRect(windowId, PIXEL_FILL(2), 91, y + 3, 128, 9);
        FillWindowPixelRect(windowId, PIXEL_FILL(10), 92, y + 4, 126, 7);
        if (caught)
            FillWindowPixelRect(windowId, PIXEL_FILL(4 + i), 92, y + 4, (stats[i] * 126 + 254) / 255, 7);
    }
    AddTextPrinterParameterized3(windowId, FONT_NORMAL, 4, 14, colors, TEXT_SKIP_DRAW, sText_DexTotal);
    if (caught)
        ConvertIntToDecimalStringN(buffer, total, STR_CONV_MODE_RIGHT_ALIGN, 4);
    else
        StringCopy(buffer, sText_DexUnknownStat);
    AddTextPrinterParameterized3(windowId, FONT_NORMAL, 43, 14, colors, TEXT_SKIP_DRAW, buffer);
    PutWindowTilemap(windowId);
    CopyWindowToVram(windowId, COPYWIN_FULL);
    DexScreen_PrintHeaderControlInfo(sText_DexOKBack);
}

static void DexScreen_RemoveBaseStatsPage(void)
{
    ClearWindowTilemap(sPokedexScreenData->windowIds[0]);
    CopyWindowToVram(sPokedexScreenData->windowIds[0], COPYWIN_MAP);
    DexScreen_RemoveWindow(&sPokedexScreenData->windowIds[0]);
}
