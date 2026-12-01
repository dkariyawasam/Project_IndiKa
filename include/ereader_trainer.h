#ifndef GUARD_EREADER_TRAINER_H
#define GUARD_EREADER_TRAINER_H

#include "global.h"

void ClearEReaderTrainer(struct BattleTowerEReaderTrainer *trainer);
void ValidateEReaderTrainer(void);
u8 GetEreaderTrainerFrontSpriteId(void);
void CopyEReaderTrainerName5(u8 *dest);
u8 GetEreaderTrainerClassId(void);

#endif // GUARD_EREADER_TRAINER_H
