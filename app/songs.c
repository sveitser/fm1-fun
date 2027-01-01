/* Songs, written as (MIDI note, length in sixteenths) pairs: Chinese, then Basel, Swiss and German, then the birthday song.
   All are traditional or by composers dead for more than 70 years (THIRD_PARTY_NOTICES.md). Every note sits on the
   panel's 27 keys, F3 (53) to G5 (79), and on a white key, so the key lights can teach it. A rest is part of the note
   before it, and the last one leaves room for the upbeat, so that a song goes round in time. The order is SONG_* in sound.h. */

#define G3 55
#define A3 57
#define B3 59
#define C4 60
#define D4 62
#define E4 64
#define F4 65
#define G4 67
#define A4 69
#define B4 71
#define C5 72
#define D5 74
#define E5 76
#define F5 77
#define G5 79

/* Chinese children's songs. Two tigers: the tune of Frère Jacques */
static const uint8_t tigers_notes[] = {
    C4,4, D4,4, E4,4, C4,4,  C4,4, D4,4, E4,4, C4,4,  E4,4, F4,4, G4,8,  E4,4, F4,4, G4,8,
    G4,2, A4,2, G4,2, F4,2, E4,4, C4,4,  G4,2, A4,2, G4,2, F4,2, E4,4, C4,4,  C4,4, G3,4, C4,8,
    C4,4, G3,4, C4,8,
};
/* the little donkey */
static const uint8_t donkey_notes[] = {
    C4,2, C4,2, C4,2, E4,2,  G4,2, G4,2, G4,2, G4,2,  A4,2, A4,2, A4,2, C5,2,  G4,8,  F4,2, F4,2, F4,2, A4,2,
    E4,2, E4,2, E4,2, G4,2,  D4,2, D4,2, D4,2, D4,2,  G4,8,  C4,2, C4,2, C4,2, E4,2,  G4,2, G4,2, G4,2, G4,2,
    A4,2, A4,2, A4,2, C5,2,  G4,8,  F4,2, F4,2, F4,2, A4,2,  E4,2, E4,2, E4,2, G4,2,  D4,2, D4,2, D4,2, E4,2,
    C4,8,
};
/* looking for a friend */
static const uint8_t friend_notes[] = {
    G4,2, A4,2, G4,2, A4,2,  G4,2, A4,2, G4,4,  G4,2, C5,2, B4,2, A4,2,  G4,2, G4,2, E4,4,
    G4,2, G4,2, E4,2, E4,2,  G4,2, G4,2, E4,2, E4,2,  D4,2, F4,2, E4,2, D4,2,  C4,2, D4,2, C4,4,
    G4,2, A4,2, G4,2, A4,2,  G4,2, A4,2, G4,4,  G4,2, C5,2, B4,2, A4,2,  G4,2, G4,2, E4,4,
    G4,2, G4,2, E4,2, E4,2,  G4,2, G4,2, E4,2, E4,2,  D4,2, F4,2, E4,2, D4,2,  C4,2, D4,2, C4,4,
};
/* happy new year */
static const uint8_t newyear_notes[] = {
    C4,2, C4,2, C4,4, G3,4,  E4,2, E4,2, E4,4, C4,4,  C4,2, E4,2, G4,4, G4,4,  F4,2, E4,2, D4,8,
    D4,2, E4,2, F4,4, F4,4,  E4,2, D4,2, E4,4, C4,4,  C4,2, E4,2, D4,4, G3,4,  B3,2, D4,2, C4,8,
    C4,2, C4,2, C4,4, G3,4,  E4,2, E4,2, E4,4, C4,4,  C4,2, E4,2, G4,4, G4,4,  F4,2, E4,2, D4,8,
    D4,2, E4,2, F4,4, F4,4,  E4,2, D4,2, E4,4, C4,4,  C4,2, E4,2, D4,4, G3,4,  B3,2, D4,2, C4,8,
};
/* jasmine flower */
static const uint8_t jasmine_notes[] = {
    E4,4, E4,2, G4,2, A4,2, C5,2, C5,2, A4,2,  G4,4, G4,2, A4,2, G4,8,
    E4,4, E4,2, G4,2, A4,2, C5,2, C5,2, A4,2,  G4,4, G4,2, A4,2, G4,8,  G4,4, G4,4, G4,4, E4,2, G4,2,
    A4,4, A4,4, G4,8,  E4,4, D4,2, E4,2, G4,4, E4,2, D4,2,  C4,4, C4,2, D4,2, C4,8,
    E4,2, D4,2, C4,2, E4,2, D4,6, E4,2,  G4,4, A4,2, C5,2, G4,8,  D4,4, E4,2, G4,2, D4,2, E4,2, C4,2, A3,2,
    G3,8, A3,4, C4,4,  D4,6, E4,2, C4,2, D4,2, C4,2, A3,2,  G3,16,
};
/* the newspaper seller, Nie Er (1912-1935) */
static const uint8_t news_notes[] = {
    C5,2, C5,2, C5,4,  C5,2, C5,2, C5,4,  A4,2, C5,2, D5,2, C5,1, A4,1,  G4,2, A4,2, C5,4,
    C5,2, A4,2, C5,2, A4,1, G4,1,  F4,2, A4,2, G4,4,  A4,2, A4,2, G4,4,  D4,2, F4,2, G4,4,  D5,4, D5,2, C5,2,
    A4,2, D5,2, C5,4,  C5,2, A4,2, G4,2, A4,2,  C5,8,  C5,2, A4,2, G4,2, A4,2,  C5,2, A4,2, G4,2, A4,2,
    D4,2, F4,2, G4,2, A4,2,  F4,8,
};
/* Basel. The song of the city: Franz Abt (1819-1885), words by Johann Peter Hebel */
static const uint8_t basel_notes[] = {
    C4,6, E4,2, D4,4, B3,4,  C4,16,  E4,6, G4,2, F4,4, D4,4,  E4,16,  A4,6, C5,2, B4,4, A4,4,
    A4,4, G4,4, G4,8,  F4,6, A4,2, G4,4, F4,4,  F4,4, E4,4, E4,8,  C5,8, A4,8,  A4,8, G4,8,
    G4,6, B4,2, D5,4, B4,4,  C5,16,  C5,8, A4,8,  A4,8, G4,8,  G4,6, B4,2, D5,4, B4,4,  C5,16,
};
/* the little shaggy bear, to the traditional tune of "Ich bin ein dicker Tanzbär" */
static const uint8_t bear_notes[] = {
    G4,4,  C5,6, G4,2, C5,2, C5,2,  B4,4, A4,4, C5,4,  B4,6, G4,2, A4,2, B4,2,  C5,8, G4,4,
    C5,6, G4,2, C5,2, C5,2,  B4,4, A4,4, C5,4,  B4,6, G4,2, A4,2, B4,2,  C5,12,  G4,2, E5,2, E5,2, E5,2,
    E5,2, D5,2, D5,3, C5,1,  B4,2, B4,2, A4,2, B4,2,  D5,2, C5,2, C5,4,  G4,2, E5,2, E5,2, E5,2,
    E5,2, D5,2, D5,3, C5,1,  B4,2, B4,2, A4,2, B4,2,  D5,2, C5,2, C5,4,  G4,2, E5,2, E5,2, E5,2,
    E5,2, D5,2, D5,3, C5,1,  B4,2, B4,2, A4,2, B4,2,  D5,2, C5,2, C5,4,  G4,2, E5,2, E5,2, E5,2,
    E5,2, D5,2, D5,3, C5,1,  B4,2, B4,2, A4,2, B4,2,  D5,2, C5,2, C5,8,
};
/* ride, little horse: in Basel stands a golden house */
static const uint8_t ride_notes[] = {
    G4,2, A4,2, G4,2, A4,2,  G4,4, E4,4,  G4,2, A4,2, G4,2, A4,2,  G4,4, E4,4,  G4,2, A4,2, G4,2, A4,2,
    G4,2, G4,2, E4,4,  G4,2, G4,2, G4,2, A4,2,  G4,2, G4,2, E4,2, E4,2,  C4,2, C4,2, G3,2, G3,2,
    C4,4, C4,2, E4,2,  C4,2, C4,2, G3,2, G3,2,  C4,4, C4,2, E4,2,  C4,2, C4,2, G3,2, G3,2,  C4,2, C4,2, C4,4,
    G4,2, F4,2, E4,2, D4,2,  C4,2, C4,1, C4,1, C4,4,
};
/* Hans in the snails' hole has all he wants, and what he has he does not want: traditional, Basel and Alsace */
static const uint8_t hans_notes[] = {
    G4,2,  C5,4, G5,4,  E5,2, E5,2, C5,2, C5,2,  D5,2, D5,2, G4,2, G4,2,  C5,6, G4,2,
    C5,4, G5,4,  E5,2, E5,2, C5,2, C5,2,  D5,2, D5,2, G4,2, G4,2,  C5,6, E5,2,
    D5,2, E5,2, F5,2, D5,2,  E5,2, F5,2, G5,2, E5,2,  D5,2, E5,2, F5,2, D5,2,  E5,2, F5,2, G5,2, G4,2,
    C5,4, G5,4,  E5,2, E5,2, C5,2, C5,2,  D5,2, D5,2, G4,2, G4,2,  C5,6,
};
/* Swiss. The white goat over on the hill */
static const uint8_t goat_notes[] = {
    G4,4,  E5,4, C5,4, C5,4,  D5,4, B4,4, G4,4,  F5,4, E5,4, D5,2, D5,2,  C5,8, G4,4,  E5,4, C5,4, C5,2, C5,2,
    D5,4, B4,4, G4,4,  F5,4, E5,4, D5,4,  C5,8, G4,2, G4,2,  E5,4, C5,4, C5,2, C5,2,  D5,4, B4,4, G4,2, G4,2,
    F5,2, F5,2, E5,2, E5,2, D5,2, D5,2,  E5,4, C5,4, G4,2, G4,2,  E5,4, C5,4, C5,2, C5,2,
    D5,4, B4,4, G4,2, G4,2,  F5,2, F5,2, E5,2, E5,2, D5,2, D5,2,  C5,8,
};
/* the farmer's boy */
static const uint8_t farmer_notes[] = {
    E4,4,  G4,8, E4,4,  F4,8, D4,4,  C4,8, E4,4,  E4,4, D4,4, C4,4,  D4,8, F4,4,  F4,4, E4,4, D4,4,
    E4,8, G4,4,  G4,8, C5,4,  A4,8, A4,4,  A4,4, B4,4, C5,4,  G4,8, G4,4,  G4,8, C5,4,  B4,8, G4,4,
    G4,4, A4,4, B4,4,  C5,8, C5,4,  C5,8, E4,2, E4,2,  G4,8, E4,2, E4,2,  F4,8, D4,2, D4,2,  C4,8, E4,4,
    E4,4, D4,4, C4,2, C4,2,  D4,8, F4,4,  F4,4, E4,4, D4,2, D4,2,  E4,8, G4,4,  G4,8, C5,4,  A4,8, A4,4,
    A4,4, B4,4, C5,4,  G4,8, G4,4,  G4,8, C5,4,  B4,8, G4,4,  G4,4, A4,4, B4,4,  C5,8, C5,4,  C5,8,
};
/* from Lucerne to Weggis, by boat: Johann Lüthi, 1832 */
static const uint8_t boat_notes[] = {
    G3,2, C4,2, C4,2, B3,1, C4,1,  D4,2, A3,2, D4,4,  B3,2, B3,1, A4,1, G4,3, B3,1,  C4,2, C4,1, A4,1, G4,4,
    G3,2, C4,2, C4,2, B3,1, C4,1,  D4,2, A3,2, D4,4,  B3,2, B3,1, A4,1, G4,3, B3,1,  C4,8,  C5,4, A4,4,
    G4,2, G4,1, C5,1, E4,3, C4,1,  B3,2, B3,1, A4,1, G4,3, B3,1,  C4,2, E4,1, A4,1, G4,4,  C5,4, A4,4,
    G4,2, G4,1, C5,1, E4,3, C4,1,  B3,2, D4,1, A4,1, G4,3, B3,1,  C4,8,
};
/* the Ramseiers go to cut the grass */
static const uint8_t grass_notes[] = {
    G4,4,  E4,4, G4,4, E4,4, G4,4,  F4,2, G4,2, A4,2, G4,2, F4,4, F4,4,  D4,4, F4,4, D4,4, F4,4,
    E4,2, F4,2, G4,2, F4,2, E4,4, C4,4,  C4,4, C4,4, C4,4, C4,4,  F4,4, A4,4, C5,4, A4,2, A4,2,
    G4,4, G4,2, G4,2, B4,2, B4,2, A4,2, B4,2,  C5,12, G4,2, G4,2,  E4,4, G4,2, G4,2, E4,4, G4,2, G4,2,
    F4,2, G4,2, A4,2, G4,2, F4,4, F4,2, F4,2,  D4,4, F4,2, F4,2, D4,4, F4,2, F4,2,
    E4,2, F4,2, G4,2, F4,2, E4,4, C4,4,  C4,4, C4,4, C4,4, C4,4,  F4,4, A4,4, C5,4, A4,2, A4,2,
    G4,4, G4,2, G4,2, B4,2, B4,2, A4,2, B4,2,  C5,12,
};
/* German. I walk with my lantern */
static const uint8_t lantern_notes[] = {
    G4,2,  C5,4, C5,2, E5,2, C5,2, E5,2,  G5,6, E5,4, C5,2,  D5,2, D5,2, D5,2, D5,2, E5,2, D5,2,  C5,10, G4,2,
    C5,4, C5,2, E5,2, C5,2, E5,2,  G5,6, E5,4, C5,2,  D5,4, D5,2, D5,2, E5,2, D5,2,  C5,10, E5,2,
    G5,4, E5,2, C5,4, E5,2,  G5,4, E5,2, C5,4, C5,2,  D5,2, D5,2, D5,2, D5,2, E5,2, D5,2,  C5,10, E5,2,
    G5,4, E5,2, C5,4, E5,2,  G5,4, E5,2, C5,4, C5,2,  D5,2, D5,2, D5,2, D5,2, E5,2, D5,2,  C5,10,
};
/* lantern, lantern, sun, moon and stars */
static const uint8_t stars_notes[] = {
    A4,4,  G4,8, E4,4, A4,4,  G4,8, E4,8,  G4,4, G4,4, A4,4, A4,4,  G4,8, E4,4, C4,2, E4,2,
    G4,4, G4,4, E4,4, C4,2, E4,2,  G4,4, G4,4, E4,4, C4,2, E4,2,  G4,4, G4,2, G4,2, A4,2, A4,2, A4,4,  G4,4, G4,4, E4,4,
};
/* what is coming there? a crocodile from Africa */
static const uint8_t crocodile_notes[] = {
    G3,2, G3,2,  C4,4, E4,2, D4,2, C4,4, G3,2, G3,2,  C4,4, E4,2, D4,2, C4,6, C4,2,  B3,6, C4,2, D4,4, G3,4,
    C4,4, C4,4, C4,4, G3,2, G3,2,  C4,4, E4,2, D4,2, C4,4, G3,2, G3,2,  C4,4, E4,2, D4,2, C4,6, C4,2,  B3,6, C4,2, D4,4, G3,4,
    C4,4, C4,4, C4,4, C4,2, C4,2,  F4,2, F4,2, F4,2, F4,2, A4,4, F4,2, F4,2,  E4,4, C4,2, E4,2, G4,4, E4,2, C4,2,
    G3,4, B3,2, D4,2, F4,4, D4,2, B3,2,
    C4,4, C4,4, C4,4, C4,2, C4,2,  F4,2, F4,2, F4,2, F4,2, A4,4, F4,2, F4,2,  E4,4, C4,2, E4,2, G4,4, E4,2, C4,2,
    G3,4, B3,2, D4,2, F4,4, D4,2, B3,2,  C4,4, C4,4, C4,4,
};
/* gallop, little horse: Carl Gottlieb Hering (1766-1853) */
static const uint8_t pony_notes[] = {
    C5,4, E5,4,  G5,8,  G5,2, F5,2, E5,2, D5,2,  C5,8,  D5,2, D5,2, B4,2, G4,2,  G5,2, G5,2, E5,2, C5,2,
    D5,2, D5,2, B4,2, G4,2,  G5,2, G5,2, E5,2, C5,2,  C5,2, D5,2, E5,2, F5,2,  G5,8,  G5,2, F5,2, E5,2, D5,2,
    C5,8,
};
/* the Swabian railway */
static const uint8_t train_notes[] = {
    G4,3, G4,1, G4,2, G4,2,  G4,2, G4,2, C5,2, C5,2,  A4,3, A4,1, A4,2, A4,2,  A4,2, A4,2, D5,2, D5,2,
    E5,3, D5,1, E5,2, D5,2,  D5,2, C5,2, G4,4,  G4,2, G4,2, A4,2, B4,2,  C5,2, C5,2, C5,4,
    G4,2, G4,2, G4,2, G4,2,  G4,2, G4,2, C5,4,  A4,2, A4,2, A4,2, A4,2,  A4,2, A4,2, D5,4,
    E5,3, D5,1, E5,2, D5,2,  D5,2, C5,2, G4,4,  G4,2, G4,2, A4,2, B4,2,  C5,2, C5,2, C5,4,
};
/* all my ducklings */
static const uint8_t ducklings_notes[] = {
    C4,2, D4,2, E4,2, F4,2,  G4,4, G4,4,  A4,2, A4,2, A4,2, A4,2,  G4,8,  A4,2, A4,2, A4,2, A4,2,  G4,8,
    F4,2, F4,2, F4,2, F4,2,  E4,4, E4,4,  D4,2, D4,2, D4,2, D4,2,  C4,8,
};
/* happy birthday */
static const uint8_t birthday_notes[] = {
    G3,3, G3,1, A3,4, G3,4, C4,4, B3,8,  G3,3, G3,1, A3,4, G3,4, D4,4, C4,8,
    G3,3, G3,1, G4,4, E4,4, C4,4, B3,4, A3,8,  F4,3, F4,1, E4,4, C4,4, D4,4, C4,8,
};

#define SONG(name, ms, notes) {name, ms, sizeof notes / 2u, notes}
const Song songs[SONG_COUNT] = {
    SONG("两只老虎", 125, tigers_notes),
    SONG("小毛驴", 125, donkey_notes),
    SONG("找朋友", 130, friend_notes),
    SONG("新年好", 115, newyear_notes),
    SONG("茉莉花", 150, jasmine_notes),
    SONG("卖报歌", 150, news_notes),
    SONG("Z'Basel an mym Rhy", 125, basel_notes),
    SONG("Glaine Zottelbär", 125, bear_notes),
    SONG("Rite, rite, Rössli", 150, ride_notes),
    SONG("Hans im Schnäggeloch", 125, hans_notes),
    SONG("Det äne am Bergli", 125, goat_notes),
    SONG("Es Buurebüebli", 95, farmer_notes),
    SONG("Vo Luzern gäge Wäggis", 150, boat_notes),
    SONG("Ramseiers wei go grase", 105, grass_notes),
    SONG("Ich geh mit meiner Laterne", 115, lantern_notes),
    SONG("Laterne, Laterne", 125, stars_notes),
    SONG("Das Krokodil-Lied", 125, crocodile_notes),
    SONG("Hopp, hopp, hopp", 125, pony_notes),
    SONG("Schwäbsche Eisebahne", 125, train_notes),
    SONG("Alle meine Entchen", 125, ducklings_notes),
    SONG("生日快乐", 135, birthday_notes),
};
#undef SONG
