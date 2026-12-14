#ifndef GUARD_CONSTANTS_EASY_CHAT_H
#define GUARD_CONSTANTS_EASY_CHAT_H

// Reserved message values used by existing saves and built-in trade records.
#define EC_GROUP_VOICES         0x6
#define EC_GROUP_SPEECH         0x7
#define EC_GROUP_ENDINGS        0x8
#define EC_GROUP_CONDITIONS     0xa
#define EC_GROUP_POKEMON        0x15
#define EC_WORD_EXCL                        (EC_GROUP_VOICES << 9) | 0x0
#define EC_WORD_THAT_S      (EC_GROUP_SPEECH << 9) | 0x1d
#define EC_WORD_BE             (EC_GROUP_ENDINGS << 9) | 0x6
#define EC_WORD_A              (EC_GROUP_ENDINGS << 9) | 0x20
#define EC_WORD_IT             (EC_GROUP_ENDINGS << 9) | 0x29
#define EC_WORD_TO             (EC_GROUP_ENDINGS << 9) | 0x2f
#define EC_WORD_HEALTHY       (EC_GROUP_CONDITIONS << 9) | 0x1b
#define EC_WORD_KIND          (EC_GROUP_CONDITIONS << 9) | 0x3f
#define NUM_ADDITIONAL_PHRASES  33
#define EC_POKEMON(mon) ((EC_GROUP_POKEMON << 9) | SPECIES_##mon)
#define EC_WORD_UNDEFINED (0xFFFF)

#endif
