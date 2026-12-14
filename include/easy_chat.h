#ifndef GUARD_EASY_CHAT_H
#define GUARD_EASY_CHAT_H
#include "global.h"
#include "constants/easy_chat.h"
// Compatibility only: old records display a generic legacy message.
u8 *CopyEasyChatWord(u8 *dest, u16 word);
u8 *ConvertEasyChatWordsToString(u8 *dest, const u16 *src, u16 columns, u16 rows);
bool8 EC_DoesEasyChatStringFitOnLine(const u16 *words, u8 columns, u8 rows, u16 maxLength);
void InitEasyChatPhrases(void);
#endif
