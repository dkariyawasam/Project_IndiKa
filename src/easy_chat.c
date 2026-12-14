// Fixed-layout compatibility for existing mail and profile records.
// The editor, word dictionaries and graphics have been removed.
#include "global.h"
#include "gflib.h"
#include "easy_chat.h"
#include "event_data.h"

static const u8 sLegacyWord[] = _("LEGACY");
static const u8 sLegacyMessage[] = _("Legacy message.");

u8 *CopyEasyChatWord(u8 *dest, u16 word)
{
    if (word == EC_WORD_UNDEFINED)
    {
        *dest = EOS;
        return dest;
    }
    return StringCopy(dest, sLegacyWord);
}

u8 *ConvertEasyChatWordsToString(u8 *dest, const u16 *src, u16 columns, u16 rows)
{
    u32 i, count = (u32)columns * rows;
    for (i = 0; i < count; i++)
        if (src[i] != EC_WORD_UNDEFINED)
            return StringCopy(dest, sLegacyMessage);
    *dest = EOS;
    return dest;
}

bool8 EC_DoesEasyChatStringFitOnLine(const u16 *words, u8 columns, u8 rows, u16 maxLength)
{
    return FALSE;
}

void InitEasyChatPhrases(void)
{
    u16 i, j;
    for (i = 0; i < EASY_CHAT_BATTLE_WORDS_COUNT; i++)
    {
        gSaveBlock1Ptr->easyChatProfile[i] = EC_WORD_UNDEFINED;
        gSaveBlock1Ptr->easyChatBattleStart[i] = EC_WORD_UNDEFINED;
        gSaveBlock1Ptr->easyChatBattleWon[i] = EC_WORD_UNDEFINED;
        gSaveBlock1Ptr->easyChatBattleLost[i] = EC_WORD_UNDEFINED;
    }
    for (i = 0; i < MAIL_COUNT; i++)
        for (j = 0; j < MAIL_WORDS_COUNT; j++)
            gSaveBlock1Ptr->mail[i].words[j] = EC_WORD_UNDEFINED;
    for (i = 0; i < sizeof(gSaveBlock1Ptr->additionalPhrases); i++)
        gSaveBlock1Ptr->additionalPhrases[i] = 0;
}

// Preserve script-special numbering, including for scripts restored from saves.
void ShowEasyChatScreen(void)
{
    gSpecialVar_Result = FALSE;
    gSpecialVar_0x8004 = 1;
}

void ShowEasyChatMessage(void)
{
    gStringVar4[0] = EOS;
}

void BufferRandomHobbyOrLifestyleString(void)
{
    static const u8 text[] = _("ADVENTURE");
    StringCopy(gStringVar2, text);
}
