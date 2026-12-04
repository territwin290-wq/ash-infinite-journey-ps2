#include <debug.h>
#include <kernel.h>
#include <delaythread.h>
#include <libpad.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <tamtypes.h>
#include <gs_psm.h>
#include <dma.h>
#include <graph.h>
#include <draw.h>
#include <draw2d.h>
#include <packet.h>

#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>

void play_opening_video(void);

#define MAP_WIDTH  31
#define MAP_HEIGHT 17
#define PLAYER_START_X 10
#define PLAYER_START_Z 8
#define PARTY_CAPACITY 6

static char padBuf[256] __attribute__((aligned(64)));
static int pokemon_quick_pp[PARTY_CAPACITY];
static int pokemon_power_pp[PARTY_CAPACITY];
static int pokemon_hp[PARTY_CAPACITY];
static unsigned int pokemon_level[PARTY_CAPACITY];
static unsigned int pokemon_exp[PARTY_CAPACITY];
static int battle_level_up_notice = 0;
#define SAVE_FILE "mc0:/AIJ_SAVE.DAT"
#define SAVE_MAGIC 0x41494A31
#define SAVE_VERSION 2
#define ACHIEVEMENT_FILE "mc0:/AIJ_ACH.DAT"
#define ACHIEVEMENT_MAGIC 0x41494131
#define ACHIEVEMENT_VERSION 1
#define PARTY_FILE "mc0:/AIJ_PARTY.DAT"
#define PARTY_MAGIC 0x41495031
#define PARTY_VERSION 2
#define MOVE_FILE "mc0:/AIJ_MOVES.DAT"
#define MOVE_MAGIC 0x41494D31
#define MOVE_VERSION 1
#define HP_FILE "mc0:/AIJ_HP.DAT"
#define HP_MAGIC 0x41494831
#define HP_VERSION 1
#define LEVEL_FILE "mc0:/AIJ_LEVEL.DAT"
#define LEVEL_MAGIC 0x41494C31
#define LEVEL_VERSION 1
#define WORLD_FILE "mc0:/AIJ_WORLD.DAT"
#define BATTLE_STYLE_FILE "mc0:/AIJ_BATTLE.DAT"
#define BATTLE_STYLE_MAGIC 0x41494253
#define WORLD_MAGIC 0x41495731
#define WORLD_VERSION 1
#define DEX_FILE "mc0:/AIJ_DEX.DAT"
#define DEX_MAGIC 0x41494431
#define DEX_SAVE_VERSION 1
#define DEX_MODEL_KANTO 1
#define DEX_KANTO_MASK 0x7F
#define SHOP_FILE "mc0:/AIJ_SHOP.DAT"
#define SHOP_MAGIC 0x41495331
#define SHOP_VERSION 2
#define BOND_FILE "mc0:/AIJ_BOND.DAT"
#define BOND_MAGIC 0x41494231
#define BOND_VERSION 2
#define TRAINER_FILE "mc0:/AIJ_TRAINERS.DAT"
#define TRAINER_MAGIC 0x41495431
#define TRAINER_VERSION 1
#define REGION_PALLET 0
#define REGION_ROUTE1 1
#define REGION_VIRIDIAN 2
#define REGION_ROUTE2 3
#define REGION_FOREST 4
#define ACH_FRIENDSHIP 0x01
#define ACH_BROCK_COMEDY 0x02
#define ACH_LUCY_HEART 0x04
#define ACH_BROCK_NOT_AGAIN 0x08
#define ACH_BROCK_TWENTY 0x10
#define ACH_ROUTE_TRAINER 0x20
#define ACH_ALL (ACH_FRIENDSHIP | ACH_BROCK_COMEDY | ACH_LUCY_HEART | ACH_BROCK_NOT_AGAIN | ACH_BROCK_TWENTY | ACH_ROUTE_TRAINER)

typedef struct {
    unsigned int magic;
    unsigned int version;
    unsigned int helped_villager;
    unsigned int declined_villager;
    unsigned int village_trust;
    unsigned int lucy_relationship;
    unsigned int brock_comedy_count;
    unsigned int friendship_memory;
    unsigned int battle_victories;
    unsigned int battle_escapes;
} GameSave;

typedef struct {
    unsigned int magic;
    unsigned int version;
    unsigned int unlocked_mask;
} AchievementSave;

typedef struct {
    unsigned int magic;
    unsigned int version;
    unsigned int count;
    unsigned int capture_balls;
    unsigned int species[PARTY_CAPACITY];
    unsigned int individual_id[PARTY_CAPACITY];
    unsigned int next_individual_id;
} PartySave;
typedef struct { unsigned int magic, version, count, capture_balls, species[PARTY_CAPACITY]; } PartySaveV1;

typedef struct {
    unsigned int magic, version;
    unsigned int individual_id[PARTY_CAPACITY];
    unsigned int quick_pp[PARTY_CAPACITY];
    unsigned int power_pp[PARTY_CAPACITY];
} MoveSave;

typedef struct {
    unsigned int magic, version;
    unsigned int individual_id[PARTY_CAPACITY];
    unsigned int hp[PARTY_CAPACITY];
} HPSave;

typedef struct {
    unsigned int magic, version;
    unsigned int individual_id[PARTY_CAPACITY];
    unsigned int level[PARTY_CAPACITY];
    unsigned int experience[PARTY_CAPACITY];
} LevelSave;

typedef struct {
    unsigned int magic;
    unsigned int version;
    unsigned int region;
    unsigned int player_x;
    unsigned int player_z;
} WorldSave;

typedef struct {
    unsigned int magic;
    unsigned int version;
    unsigned int money;
    unsigned int potions;
    unsigned int antidotes;
    unsigned int food_packs;
    unsigned int hygiene_kits;
    unsigned int home_crates;
    unsigned int berries, herbs, fiber, wood, mushrooms, ore;
} ShopSave;
typedef struct { unsigned int magic, version, money, potions, antidotes, food_packs, hygiene_kits, home_crates; } ShopSaveV1;

typedef struct {
    unsigned int magic;
    unsigned int version;
    unsigned int individual_id[PARTY_CAPACITY];
    unsigned int bond[PARTY_CAPACITY];
    unsigned int conversation_flags[PARTY_CAPACITY];
    unsigned int wild_trust[8];
} BondSave;
typedef struct {
    unsigned int magic, version;
    unsigned int party_species[PARTY_CAPACITY];
    unsigned int bond[PARTY_CAPACITY];
    unsigned int conversation_flags[PARTY_CAPACITY];
    unsigned int wild_trust[8];
} BondSaveV1;


typedef struct {
    unsigned int magic;
    unsigned int version;
    unsigned int model;
    unsigned int seen_mask;
    unsigned int caught_mask;
} DexSave;

typedef struct {
    unsigned int magic;
    unsigned int version;
    unsigned int route1_wins;
    unsigned int route2_wins;
} TrainerSave;

static int save_bonds(const unsigned int individual_id[PARTY_CAPACITY], const unsigned int bond[PARTY_CAPACITY], const unsigned int flags[PARTY_CAPACITY], const unsigned int wild_trust[8])
{
    BondSave data;
    int fd, written, i;
    data.magic = BOND_MAGIC;
    data.version = BOND_VERSION;
    for (i = 0; i < PARTY_CAPACITY; ++i) {
        data.individual_id[i] = individual_id[i];
        data.bond[i] = bond[i] > 100 ? 100 : bond[i];
        data.conversation_flags[i] = flags[i] & 255u;
    }
    for (i = 0; i < 8; ++i)
        data.wild_trust[i] = wild_trust[i] > 100 ? 100 : wild_trust[i];
    fd = open(BOND_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0) return 0;
    written = write(fd, &data, sizeof(data));
    close(fd);
    return written == (int)sizeof(data);
}

static int load_bonds(const unsigned int individual_id[PARTY_CAPACITY], const unsigned int species[PARTY_CAPACITY], unsigned int bond[PARTY_CAPACITY], unsigned int flags[PARTY_CAPACITY], unsigned int wild_trust[8])
{
    BondSave data;
    BondSaveV1 old;
    int fd = open(BOND_FILE, O_RDONLY), received, i;
    if (fd < 0) return 0;
    received = read(fd, &data, sizeof(data));
    close(fd);

    if (received == (int)sizeof(old)) {
        /* Migrate slot-based memories onto the stable IDs in the saved party. */
        fd = open(BOND_FILE, O_RDONLY);
        if (fd < 0) return 0;
        received = read(fd, &old, sizeof(old));
        close(fd);
        if (received != (int)sizeof(old) || old.magic != BOND_MAGIC ||
            old.version != 1) return 0;
        for (i = 0; i < PARTY_CAPACITY; ++i) {
            if (old.party_species[i] != species[i] || old.bond[i] > 100 ||
                old.conversation_flags[i] > 255) return 0;
            bond[i] = old.bond[i];
            flags[i] = old.conversation_flags[i];
        }
        for (i = 0; i < 8; ++i) {
            if (old.wild_trust[i] > 100) return 0;
            wild_trust[i] = old.wild_trust[i];
        }
        return save_bonds(individual_id, bond, flags, wild_trust);
    }

    if (received != (int)sizeof(data) || data.magic != BOND_MAGIC ||
        data.version != BOND_VERSION) return 0;
    for (i = 0; i < PARTY_CAPACITY; ++i) {
        if (data.individual_id[i] != individual_id[i] || data.bond[i] > 100 ||
            data.conversation_flags[i] > 255) return 0;
        bond[i] = data.bond[i];
        flags[i] = data.conversation_flags[i];
    }
    for (i = 0; i < 8; ++i) {
        if (data.wild_trust[i] > 100) return 0;
        wild_trust[i] = data.wild_trust[i];
    }
    return 1;
}

static const char *pokemon_temperament(int species, unsigned int individual_id)
{
    /* Stable individual IDs give members of the same species distinct traits. */
    static const char *styles[4] = {"Playful", "Shy", "Bold", "Stubborn"};
    static const char *traits[8] = {"curious", "gentle", "energetic", "cautious",
        "cheerful", "independent", "affectionate", "determined"};
    static char description[40];
    const char *style = styles[(individual_id + (unsigned int)(species * 3)) % 4];
    const char *trait = traits[(individual_id * 3u + (unsigned int)species) % 8];
    int i = 0;
    while (*style && i < 18) description[i++] = *style++;
    description[i++] = ' ';
    while (*trait && i < 39) description[i++] = *trait++;
    description[i] = '\0';
    return description;
}

static int pokemon_personality_style(int species, unsigned int individual_id)
{
    return (int)((individual_id + (unsigned int)(species * 3)) % 4);
}

static int save_achievements(unsigned int unlocked_mask)
{
    AchievementSave data;
    int fd;
    int written;

    data.magic = ACHIEVEMENT_MAGIC;
    data.version = ACHIEVEMENT_VERSION;
    data.unlocked_mask = unlocked_mask & ACH_ALL;
    fd = open(ACHIEVEMENT_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0)
        return 0;
    written = write(fd, &data, sizeof(data));
    close(fd);
    return written == (int)sizeof(data);
}

static int load_achievements(unsigned int *unlocked_mask)
{
    AchievementSave data;
    int fd;
    int received;

    fd = open(ACHIEVEMENT_FILE, O_RDONLY);
    if (fd < 0)
        return 0;
    received = read(fd, &data, sizeof(data));
    close(fd);
    if (received != (int)sizeof(data) || data.magic != ACHIEVEMENT_MAGIC ||
        data.version != ACHIEVEMENT_VERSION ||
        (data.unlocked_mask & ~ACH_ALL))
        return 0;
    *unlocked_mask = data.unlocked_mask;
    return 1;
}

static const char *pokemon_name(int species)
{
    switch (species) {
    case 1: return "Pikachu";
    case 2: return "Pidgey";
    case 3: return "Rattata";
    case 4: return "Caterpie";
    case 5: return "Weedle";
    case 6: return "Metapod";
    case 7: return "Kakuna";
    default: return "Unknown Pokemon";
    }
}

static int save_shop(int money, int potions, int antidotes, int food, int hygiene, int home_crates, int berries, int herbs, int fiber, int wood, int mushrooms, int ore)
{
    ShopSave data;
    int fd, written;
    data.magic = SHOP_MAGIC;
    data.version = SHOP_VERSION;
    data.money = (unsigned int)money;
    data.potions = (unsigned int)potions;
    data.antidotes = (unsigned int)antidotes;
    data.food_packs = (unsigned int)food;
    data.hygiene_kits = (unsigned int)hygiene;
    data.home_crates = (unsigned int)home_crates;
    data.berries=berries; data.herbs=herbs; data.fiber=fiber; data.wood=wood; data.mushrooms=mushrooms; data.ore=ore;
    fd = open(SHOP_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0) return 0;
    written = write(fd, &data, sizeof(data));
    close(fd);
    return written == (int)sizeof(data);
}

static int load_shop(int *money,int *potions,int *antidotes,int *food,int *hygiene,int *home_crates,
 int *berries,int *herbs,int *fiber,int *wood,int *mushrooms,int *ore)
{
 ShopSave d; ShopSaveV1 old; int fd=open(SHOP_FILE,O_RDONLY),n;
 if(fd<0)return 0; n=read(fd,&d,sizeof(d)); close(fd);
 if(n==(int)sizeof(old)){fd=open(SHOP_FILE,O_RDONLY);if(fd<0)return 0;n=read(fd,&old,sizeof(old));close(fd);
  if(n!=(int)sizeof(old)||old.magic!=SHOP_MAGIC||old.version!=1)return 0;
  *money=old.money;*potions=old.potions;*antidotes=old.antidotes;*food=old.food_packs;*hygiene=old.hygiene_kits;*home_crates=old.home_crates;
  *berries=*herbs=*fiber=*wood=*mushrooms=*ore=0;return 1;}
 if(n!=(int)sizeof(d)||d.magic!=SHOP_MAGIC||d.version!=SHOP_VERSION||d.money>999999||d.berries>999||d.herbs>999||d.fiber>999||d.wood>999||d.mushrooms>999||d.ore>999)return 0;
 *money=d.money;*potions=d.potions;*antidotes=d.antidotes;*food=d.food_packs;*hygiene=d.hygiene_kits;*home_crates=d.home_crates;
 *berries=d.berries;*herbs=d.herbs;*fiber=d.fiber;*wood=d.wood;*mushrooms=d.mushrooms;*ore=d.ore;return 1;
}

static const char *shop_item_name(int item)
{
    switch (item) {
    case 0: return "Poke Ball";
    case 1: return "Potion";
    case 2: return "Antidote";
    case 3: return "Travel food pack";
    case 4: return "Hygiene essentials";
    case 5: return "Home supply crate";
    case 6: return "Crafting & cooking";
    default: return "Unknown item";
    }
}

static int shop_item_price(int item)
{
    static const int prices[6] = {200, 300, 100, 150, 250, 500};
    return item >= 0 && item < 6 ? prices[item] : 0;
}

static void draw_shop(int selection, int money, int balls, int potions, int antidotes,
                      int food, int hygiene, int home_crates)
{
    int i;
    scr_clear();
    scr_printf("VIRIDIAN CITY - POKE MART\n");
    scr_printf("==========================\n\n");
    scr_printf("Wallet: P %d\n", money);
    scr_printf("Choose supplies for your journey and home:\n\n");
    for (i = 0; i < 7; ++i)
        if (i == 6) scr_printf("%s %-21s OPEN\n", selection==i?">":" ",shop_item_name(i));
        else scr_printf("%s %-21s P %d\n",selection==i?">":" ",shop_item_name(i),shop_item_price(i));
    scr_printf("\nYOUR BAG / SUPPLIES\n");
    scr_printf("Poke Balls: %d | Potions: %d | Antidotes: %d\n", balls, potions, antidotes);
    scr_printf("Food packs: %d | Hygiene kits: %d | Home crates: %d\n", food, hygiene, home_crates);
    scr_printf("\nSQUARE: Browse | CROSS: Buy / craft | TRIANGLE: Leave shop\n");
    scr_printf("Everyday supplies are stored separately from your Pokemon party.\n");
}

static int save_party(int count, const unsigned int species[PARTY_CAPACITY], const unsigned int individual_id[PARTY_CAPACITY], unsigned int next_individual_id, int balls)
{
    PartySave data;
    int fd, written, i;
    data.magic = PARTY_MAGIC;
    data.version = PARTY_VERSION;
    data.count = (unsigned int)count;
    data.capture_balls = (unsigned int)balls;
    data.next_individual_id = next_individual_id ? next_individual_id : 1;
    for (i = 0; i < PARTY_CAPACITY; ++i) {
        data.species[i] = species[i];
        data.individual_id[i] = individual_id[i];
    }
    fd = open(PARTY_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0) return 0;
    written = write(fd, &data, sizeof(data));
    close(fd);
    return written == (int)sizeof(data);
}

static int load_party(int *count, unsigned int species[PARTY_CAPACITY], unsigned int individual_id[PARTY_CAPACITY], unsigned int *next_individual_id, int *balls)
{
    PartySave data;
    PartySaveV1 old_data;
    int fd, received, i;
    fd = open(PARTY_FILE, O_RDONLY);
    if (fd < 0) return 0;
    received = read(fd, &data, sizeof(data));
    close(fd);
    if (received == (int)sizeof(PartySaveV1)) {
        /* Migrate the original party save without losing the team. */
        for (i = 0; i < PARTY_CAPACITY; ++i) {
            old_data.species[i] = data.species[i];
        }
        old_data.magic = data.magic;
        old_data.version = data.version;
        old_data.count = data.count;
        old_data.capture_balls = data.capture_balls;
        if (old_data.magic != PARTY_MAGIC || old_data.version != 1 ||
            old_data.count == 0 || old_data.count > PARTY_CAPACITY || old_data.capture_balls > 99)
            return 0;
        *count = (int)old_data.count;
        *balls = (int)old_data.capture_balls;
        for (i = 0; i < PARTY_CAPACITY; ++i) {
            if (old_data.species[i] > 7) return 0;
            species[i] = old_data.species[i];
            individual_id[i] = i < *count ? (unsigned int)(i + 1) : 0;
        }
        *next_individual_id = (unsigned int)(*count + 1);
        return save_party(*count, species, individual_id, *next_individual_id, *balls);
    }
    if (received != (int)sizeof(data) || data.magic != PARTY_MAGIC ||
        data.version != PARTY_VERSION || data.count == 0 ||
        data.count > PARTY_CAPACITY || data.capture_balls > 99 ||
        data.next_individual_id == 0)
        return 0;
    for (i = 0; i < PARTY_CAPACITY; ++i) {
        if (data.species[i] > 7 || (i < (int)data.count && data.individual_id[i] == 0))
            return 0;
        species[i] = data.species[i];
        individual_id[i] = data.individual_id[i];
    }
    *count = (int)data.count;
    *balls = (int)data.capture_balls;
    *next_individual_id = data.next_individual_id;
    return 1;
}

static int save_move_pp(const unsigned int individual_id[PARTY_CAPACITY])
{
    MoveSave data;
    int fd, written, i;
    data.magic = MOVE_MAGIC;
    data.version = MOVE_VERSION;
    for (i = 0; i < PARTY_CAPACITY; ++i) {
        data.individual_id[i] = individual_id[i];
        data.quick_pp[i] = (unsigned int)(pokemon_quick_pp[i] < 0 ? 0 : (pokemon_quick_pp[i] > 35 ? 35 : pokemon_quick_pp[i]));
        data.power_pp[i] = (unsigned int)(pokemon_power_pp[i] < 0 ? 0 : (pokemon_power_pp[i] > 25 ? 25 : pokemon_power_pp[i]));
    }
    fd = open(MOVE_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0) return 0;
    written = write(fd, &data, sizeof(data));
    close(fd);
    return written == (int)sizeof(data);
}

static int load_move_pp(const unsigned int individual_id[PARTY_CAPACITY])
{
    MoveSave data;
    int fd = open(MOVE_FILE, O_RDONLY), received, i, j;
    if (fd < 0) return 0;
    received = read(fd, &data, sizeof(data));
    close(fd);
    if (received != (int)sizeof(data) || data.magic != MOVE_MAGIC ||
        data.version != MOVE_VERSION) return 0;

    /* Match by stable Pokemon identity, never by species or party position. */
    for (i = 0; i < PARTY_CAPACITY; ++i) {
        if (individual_id[i] == 0) continue;
        for (j = 0; j < PARTY_CAPACITY; ++j) {
            if (data.individual_id[j] != individual_id[i]) continue;
            if (data.quick_pp[j] > 35 || data.power_pp[j] > 25) return 0;
            pokemon_quick_pp[i] = (int)data.quick_pp[j];
            pokemon_power_pp[i] = (int)data.power_pp[j];
            break;
        }
    }
    return 1;
}

static int pokemon_max_hp(int species);
static int pokemon_max_hp_for_level(int species, unsigned int level);

static int save_pokemon_levels(const unsigned int individual_id[PARTY_CAPACITY])
{
    LevelSave data;
    int fd, written, i;
    data.magic = LEVEL_MAGIC; data.version = LEVEL_VERSION;
    for (i = 0; i < PARTY_CAPACITY; ++i) {
        data.individual_id[i] = individual_id[i];
        data.level[i] = individual_id[i] == 0 ? 0 : (pokemon_level[i] < 1 ? 1 : (pokemon_level[i] > 100 ? 100 : pokemon_level[i]));
        data.experience[i] = individual_id[i] == 0 ? 0 : pokemon_exp[i];
    }
    fd = open(LEVEL_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0) return 0;
    written = write(fd, &data, sizeof(data)); close(fd);
    return written == (int)sizeof(data);
}

static int load_pokemon_levels(const unsigned int individual_id[PARTY_CAPACITY])
{
    LevelSave data;
    int fd = open(LEVEL_FILE, O_RDONLY), received, i, j;
    if (fd < 0) return 0;
    received = read(fd, &data, sizeof(data)); close(fd);
    if (received != (int)sizeof(data) || data.magic != LEVEL_MAGIC || data.version != LEVEL_VERSION) return 0;
    for (i = 0; i < PARTY_CAPACITY; ++i) {
        if (individual_id[i] == 0) continue;
        for (j = 0; j < PARTY_CAPACITY; ++j) if (data.individual_id[j] == individual_id[i]) {
            if (data.level[j] < 1 || data.level[j] > 100 || data.experience[j] >= data.level[j] * 100u) return 0;
            pokemon_level[i] = data.level[j]; pokemon_exp[i] = data.experience[j]; break;
        }
    }
    return 1;
}

static int save_pokemon_hp(const unsigned int individual_id[PARTY_CAPACITY],
                           const unsigned int species[PARTY_CAPACITY])
{
    HPSave data;
    int fd, written, i, maximum;
    data.magic = HP_MAGIC;
    data.version = HP_VERSION;
    for (i = 0; i < PARTY_CAPACITY; ++i) {
        data.individual_id[i] = individual_id[i];
        maximum = pokemon_max_hp_for_level((int)species[i], pokemon_level[i]);
        if (individual_id[i] == 0 || maximum <= 0) data.hp[i] = 0;
        else data.hp[i] = (unsigned int)(pokemon_hp[i] < 0 ? 0 :
            (pokemon_hp[i] > maximum ? maximum : pokemon_hp[i]));
    }
    fd = open(HP_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0) return 0;
    written = write(fd, &data, sizeof(data));
    close(fd);
    return written == (int)sizeof(data);
}

static int load_pokemon_hp(const unsigned int individual_id[PARTY_CAPACITY],
                           const unsigned int species[PARTY_CAPACITY])
{
    HPSave data;
    int fd = open(HP_FILE, O_RDONLY), received, i, j, maximum;
    if (fd < 0) return 0;
    received = read(fd, &data, sizeof(data));
    close(fd);
    if (received != (int)sizeof(data) || data.magic != HP_MAGIC ||
        data.version != HP_VERSION) return 0;

    for (i = 0; i < PARTY_CAPACITY; ++i) {
        if (individual_id[i] == 0) continue;
        maximum = pokemon_max_hp_for_level((int)species[i], pokemon_level[i]);
        for (j = 0; j < PARTY_CAPACITY; ++j) {
            if (data.individual_id[j] != individual_id[i]) continue;
            if (data.hp[j] > (unsigned int)maximum) return 0;
            pokemon_hp[i] = (int)data.hp[j];
            break;
        }
    }
    return 1;
}

static int pokemon_max_hp(int species)
{
    switch (species) {
    case 1: return 12; case 2: return 10; case 3: return 11;
    case 4: return 12; case 5: return 12; case 6: return 15;
    case 7: return 15; default: return 10;
    }
}
static int pokemon_max_hp_for_level(int species, unsigned int level)
{
    return pokemon_max_hp(species) + (level > 5 ? (int)(level - 5) * 2 : 0);
}
static int award_pokemon_experience(int slot, unsigned int amount,
 const unsigned int individual_id[PARTY_CAPACITY], const unsigned int species[PARTY_CAPACITY])
{
    int gained = 0;
    unsigned int old_max, new_max;
    if (slot < 0 || slot >= PARTY_CAPACITY || individual_id[slot] == 0) return 0;
    if (pokemon_level[slot] < 1) pokemon_level[slot] = 5;
    if (pokemon_level[slot] < 100) pokemon_exp[slot] += amount;
    while (pokemon_level[slot] < 100 && pokemon_exp[slot] >= pokemon_level[slot] * 100u) {
        pokemon_exp[slot] -= pokemon_level[slot] * 100u;
        old_max = (unsigned int)pokemon_max_hp_for_level((int)species[slot], pokemon_level[slot]);
        pokemon_level[slot]++;
        new_max = (unsigned int)pokemon_max_hp_for_level((int)species[slot], pokemon_level[slot]);
        pokemon_hp[slot] += (int)(new_max - old_max);
        gained++;
    }
    if (pokemon_level[slot] >= 100) pokemon_exp[slot] = 0;
    save_pokemon_levels(individual_id);
    save_pokemon_hp(individual_id, species);
    if (gained > 0) battle_level_up_notice = gained;
    return gained;
}

static int pokemon_attack_power(int species, int special_move)
{
    if (species == 1 && special_move) return 5; /* Thunder Shock */
    if (species == 1) return 3; /* Quick Attack */
    if (species == 6 || species == 7) return 2;
    return special_move ? 3 : 3;
}

static int pokemon_enemy_power(int species)
{
    if (species == 6 || species == 7) return 1;
    if (species == 3 || species == 5) return 3;
    return 2;
}

/* Compact type interactions for the current Kanto sample roster. */
static int pokemon_type_effectiveness(int attacker, int defender)
{
    if (attacker == 1 && defender == 2) return 2;
    if (attacker == 2 && (defender == 4 || defender == 5 || defender == 6 || defender == 7)) return 2;
    if ((attacker == 4 || attacker == 6) && defender == 2) return 0;
    return 1;
}
static int pokemon_move_damage(int attacker, int defender, int special_move)
{
    int damage = pokemon_attack_power(attacker, special_move);
    int effectiveness = pokemon_type_effectiveness(attacker, defender);
    if (effectiveness == 2) return damage * 2;
    if (effectiveness == 0) return (damage + 1) / 2;
    return damage;
}
static const char *pokemon_move_name(int species, int special_move)
{
    if (species == 1) return special_move ? "Thunder Shock" : "Quick Attack";
    if (species == 2) return special_move ? "Wing Attack" : "Gust";
    if (species == 3) return special_move ? "Hyper Fang" : "Quick Attack";
    if (species == 4) return special_move ? "Bug Bite" : "Tackle";
    if (species == 5 || species == 7) return "Poison Sting";
    if (species == 6) return special_move ? "Tackle" : "Harden";
    return special_move ? "Special Move" : "Tackle";
}

static const char *dex_name(int species)
{
    switch (species) {
    case 1: return "Pikachu";
    case 2: return "Pidgey";
    case 3: return "Rattata";
    case 4: return "Caterpie";
    case 5: return "Weedle";
    case 6: return "Metapod";
    case 7: return "Kakuna";
    default: return "Unknown";
    }
}

static const char *dex_type(int species)
{
    switch (species) {
    case 1: return "Electric";
    case 2: return "Normal / Flying";
    case 3: return "Normal";
    case 4: return "Bug";
    case 5: return "Bug / Poison";
    case 6: return "Bug";
    case 7: return "Bug / Poison";
    default: return "Unknown";
    }
}

static const char *dex_note(int species)
{
    switch (species) {
    case 1: return "Stores electricity in its cheek pouches.";
    case 2: return "A small bird Pokemon often seen on grassy routes.";
    case 3: return "A quick, adaptable Pokemon found near paths and fields.";
    case 4: return "A forest-dwelling Pokemon that feeds on leaves.";
    case 5: return "A small insect Pokemon with a sharp stinger.";
    case 6: return "A hardened cocoon Pokemon that prepares to evolve.";
    case 7: return "A cocoon Pokemon protected by a tough shell.";
    default: return "No entry data available.";
    }
}

static int save_dex(int model, unsigned int seen, unsigned int caught)
{
    DexSave data;
    int fd, written;
    data.magic = DEX_MAGIC;
    data.version = DEX_SAVE_VERSION;
    data.model = (unsigned int)model;
    data.seen_mask = seen & DEX_KANTO_MASK;
    data.caught_mask = caught & DEX_KANTO_MASK;
    fd = open(DEX_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0) return 0;
    written = write(fd, &data, sizeof(data));
    close(fd);
    return written == (int)sizeof(data);
}

static int load_dex(int *model, unsigned int *seen, unsigned int *caught)
{
    DexSave data;
    int fd = open(DEX_FILE, O_RDONLY);
    int received;
    if (fd < 0) return 0;
    received = read(fd, &data, sizeof(data));
    close(fd);
    if (received != (int)sizeof(data) || data.magic != DEX_MAGIC ||
        data.version != DEX_SAVE_VERSION || data.model != DEX_MODEL_KANTO ||
        (data.seen_mask & ~DEX_KANTO_MASK) ||
        (data.caught_mask & ~DEX_KANTO_MASK) ||
        (data.caught_mask & ~data.seen_mask)) return 0;
    *model = (int)data.model;
    *seen = data.seen_mask;
    *caught = data.caught_mask;
    return 1;
}

static int dex_number(int species)
{
    switch (species) {
    case 1: return 25;
    case 2: return 16;
    case 3: return 19;
    case 4: return 10;
    case 5: return 13;
    case 6: return 11;
    case 7: return 14;
    default: return 0;
    }
}

static void draw_pokedex(int model, unsigned int seen, unsigned int caught, int selected)
{
    static const int dex_order[7] = {4, 6, 5, 7, 2, 3, 1};
    int i;
    int registered = 0;
    int caught_count = 0;
    int selected_species = dex_order[selected];
    scr_clear();
    scr_printf("ASH INFINITE JOURNEY - POKEDEX\n");
    scr_printf("===============================\n\n");
    scr_printf("DEVICE: KANTO REGIONAL POKEDEX / MODEL 01\n");
    scr_printf("REGIONAL DATASET: KANTO (FIRST JOURNEY)\n");
    scr_printf("Later-region entries are not installed yet.\n\n");
    for (i = 0; i < 7; ++i) {
        int species = dex_order[i];
        unsigned int bit = 1u << (species - 1);
        const char *status = (caught & bit) ? "CAUGHT" : ((seen & bit) ? "SEEN" : "UNKNOWN");
        if (seen & bit) registered++;
        if (caught & bit) caught_count++;
        scr_printf("%s #%03d %-10s  %s\n", selected == i ? ">" : " ",
                   dex_number(species), (seen & bit) ? dex_name(species) : "----------", status);
    }
    scr_printf("\nKanto entries recorded: %d / 7\n", registered);
    scr_printf("Caught: %d / 7\n", caught_count);
    if (seen & (1u << (selected_species - 1))) {
        scr_printf("\nENTRY #%03d: %s\n", dex_number(selected_species), dex_name(selected_species));
        scr_printf("TYPE: %s\n", dex_type(selected_species));
        scr_printf("%s\n", dex_note(selected_species));
    } else {
        scr_printf("\nENTRY #%03d: DATA NOT YET RECORDED\n", dex_number(selected_species));
        scr_printf("Encounter this Pokemon to reveal its Kanto entry.\n");
    }
    scr_printf("\nSQUARE: Next entry | TRIANGLE or L3: Close\n");
    scr_printf("Future regional upgrades add data without erasing old records.\n");
    (void)model;
}

static const char *region_name(int region)
{
    switch (region) {
    case REGION_PALLET: return "PALLET TOWN";
    case REGION_ROUTE1: return "ROUTE 1";
    case REGION_VIRIDIAN: return "VIRIDIAN CITY";
    case REGION_ROUTE2: return "ROUTE 2";
    case REGION_FOREST: return "VIRIDIAN FOREST";
    default: return "UNKNOWN KANTO AREA";
    }
}

static int save_world(int region, int x, int z)
{
    WorldSave data;
    int fd, written;
    data.magic = WORLD_MAGIC;
    data.version = WORLD_VERSION;
    data.region = (unsigned int)region;
    data.player_x = (unsigned int)x;
    data.player_z = (unsigned int)z;
    fd = open(WORLD_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0) return 0;
    written = write(fd, &data, sizeof(data));
    close(fd);
    return written == (int)sizeof(data);
}

static int load_world(int *region, int *x, int *z)
{
    WorldSave data;
    int fd = open(WORLD_FILE, O_RDONLY);
    int received;
    if (fd < 0) return 0;
    received = read(fd, &data, sizeof(data));
    close(fd);
    if (received != (int)sizeof(data) || data.magic != WORLD_MAGIC ||
        data.version != WORLD_VERSION || data.region > REGION_FOREST ||
        data.player_x >= MAP_WIDTH || data.player_z >= MAP_HEIGHT) return 0;
    *region = (int)data.region;
    *x = (int)data.player_x;
    *z = (int)data.player_z;
    return 1;
}
static int save_battle_style(int style)
{
    unsigned int data[3];
    int fd, written;
    data[0] = BATTLE_STYLE_MAGIC;
    data[1] = 1;
    data[2] = (unsigned int)(style ? 1 : 0);
    fd = open(BATTLE_STYLE_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0) return 0;
    written = write(fd, data, sizeof(data));
    close(fd);
    return written == (int)sizeof(data);
}

static int load_battle_style(void)
{
    unsigned int data[3];
    int fd = open(BATTLE_STYLE_FILE, O_RDONLY);
    int received;
    if (fd < 0) return 0;
    received = read(fd, data, sizeof(data));
    close(fd);
    if (received != (int)sizeof(data) || data[0] != BATTLE_STYLE_MAGIC ||
        data[1] != 1 || data[2] > 1) return 0;
    return (int)data[2];
}


static int save_game(int helped, int declined, int trust,
                     int lucy_bond, int brock_gags, int friendship_seen,
                     int victories, int escapes)
{
    GameSave data;
    int fd;
    int written;

    data.magic = SAVE_MAGIC;
    data.version = SAVE_VERSION;
    data.helped_villager = (unsigned int)helped;
    data.declined_villager = (unsigned int)declined;
    data.village_trust = (unsigned int)trust;
    data.lucy_relationship = (unsigned int)lucy_bond;
    data.brock_comedy_count = (unsigned int)brock_gags;
    data.friendship_memory = (unsigned int)friendship_seen;
    data.battle_victories = (unsigned int)victories;
    data.battle_escapes = (unsigned int)escapes;

    fd = open(SAVE_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0)
        return 0;

    written = write(fd, &data, sizeof(data));
    close(fd);
    return written == (int)sizeof(data);
}

static int load_game(int *helped, int *declined, int *trust,
                     int *lucy_bond, int *brock_gags, int *friendship_seen,
                     int *victories, int *escapes)
{
    GameSave data;
    int fd;
    int received;

    fd = open(SAVE_FILE, O_RDONLY);
    if (fd < 0)
        return 0;

    received = read(fd, &data, sizeof(data));
    close(fd);
    if (received != (int)sizeof(data) ||
        data.magic != SAVE_MAGIC || data.version != SAVE_VERSION)
        return 0;

    if (data.helped_villager > 1 || data.declined_villager > 1 ||
        data.village_trust > 9 || data.lucy_relationship > 3 || data.brock_comedy_count > 99 ||
        data.friendship_memory > 1 || data.battle_victories > 9999 ||
        data.battle_escapes > 9999)
        return 0;

    *helped = (int)data.helped_villager;
    *declined = (int)data.declined_villager;
    *trust = (int)data.village_trust;
    *lucy_bond = (int)data.lucy_relationship;
    *brock_gags = (int)data.brock_comedy_count;
    *friendship_seen = (int)data.friendship_memory;
    *victories = (int)data.battle_victories;
    *escapes = (int)data.battle_escapes;
    return 1;
}


static int save_trainer_progress(unsigned int route1_wins, unsigned int route2_wins)
{
    TrainerSave data;
    int fd, written;
    data.magic = TRAINER_MAGIC;
    data.version = TRAINER_VERSION;
    data.route1_wins = route1_wins > 999 ? 999 : route1_wins;
    data.route2_wins = route2_wins > 999 ? 999 : route2_wins;
    fd = open(TRAINER_FILE, O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (fd < 0) return 0;
    written = write(fd, &data, sizeof(data));
    close(fd);
    return written == (int)sizeof(data);
}

static int load_trainer_progress(unsigned int *route1_wins, unsigned int *route2_wins)
{
    TrainerSave data;
    int fd = open(TRAINER_FILE, O_RDONLY), received;
    if (fd < 0) return 0;
    received = read(fd, &data, sizeof(data));
    close(fd);
    if (received != (int)sizeof(data) || data.magic != TRAINER_MAGIC ||
        data.version != TRAINER_VERSION || data.route1_wins > 999 ||
        data.route2_wins > 999) return 0;
    *route1_wins = data.route1_wins;
    *route2_wins = data.route2_wins;
    return 1;
}

static void draw_achievement_archive(unsigned int mask, int save_ok, int comedy_count)
{
    int unlocked = 0;
    scr_clear();
    scr_printf("ASH INFINITE JOURNEY - ACHIEVEMENT ARCHIVE\n");
    scr_printf("------------------------------------------\n\n");
    scr_printf("PROFILE COLLECTION - SEPARATE FROM ADVENTURE SAVES\n");
    scr_printf("STORY & FRIENDSHIP\n");
    scr_printf("[ %s ] A BOND BEGINS - Ash and Pikachu\n", (mask & ACH_FRIENDSHIP) ? "UNLOCKED" : "LOCKED");
    scr_printf("[ %s ] THE HEART BEHIND THE SMILE - Brock and Lucy\n", (mask & ACH_LUCY_HEART) ? "UNLOCKED" : "LOCKED");
    scr_printf("\nCOMEDY COLLECTION\n");
    scr_printf("[ %s ] LOVE IS COMPLICATED - First Brock disaster\n", (mask & ACH_BROCK_COMEDY) ? "UNLOCKED" : "LOCKED");
    scr_printf("[ %s ] BROCK, NOT AGAIN! - Witness 5 romantic disasters\n", (mask & ACH_BROCK_NOT_AGAIN) ? "UNLOCKED" : "LOCKED");
    scr_printf("[ %s ] TWENTY TIMES?! - Witness 20 romantic disasters (hidden)\n", (mask & ACH_BROCK_TWENTY) ? "UNLOCKED" : "HIDDEN");
    scr_printf("\nBrock incidents in this adventure: %d / 20\n", comedy_count);
    unlocked += !!(mask & ACH_ROUTE_TRAINER);
    unlocked += !!(mask & ACH_FRIENDSHIP);
    unlocked += !!(mask & ACH_LUCY_HEART);
    unlocked += !!(mask & ACH_BROCK_COMEDY);
    unlocked += !!(mask & ACH_BROCK_NOT_AGAIN);
    unlocked += !!(mask & ACH_BROCK_TWENTY);
    scr_printf("Overall completion: %d / 5 (%d%%)\n", unlocked, unlocked * 20);
    scr_printf("Archive file: %s\n", save_ok ? "Available" : "Missing or write failed");
    scr_printf("\nL2 or TRIANGLE: Return to adventure\n");
}

static void draw_party_screen(int count, const unsigned int species[PARTY_CAPACITY],
                              const unsigned int individual_id[PARTY_CAPACITY],
                              int selected, int balls)
{
    int i;
    scr_clear();
    scr_printf("ASH INFINITE JOURNEY - PARTY MANAGEMENT\n");
    scr_printf("========================================\n\n");
    scr_printf("Choose a Pokemon to place in the lead slot.\n");
    for (i = 0; i < count; ++i) {
        scr_printf("%s %d. %-10s %s\n", i == selected ? ">" : " ", i + 1,
                   pokemon_name((int)species[i]), i == 0 ? "[LEAD]" : "");
        scr_printf("    Personality: %s\n",
                   pokemon_temperament((int)species[i], individual_id[i]));
    }
    scr_printf("\nCapture capsules: %d\n", balls);
    scr_printf("\nSQUARE: Select next | CIRCLE: Make lead | TRIANGLE: Close\n");
    scr_printf("Party capacity: %d / %d\n", count, PARTY_CAPACITY);
}

static void draw_achievement_room(unsigned int mask, int selection, int comedy_count)
{
    scr_clear();
    scr_printf("ASH INFINITE JOURNEY - YOUR ACHIEVEMENT ROOM\n");
    scr_printf("=============================================\n\n");
    scr_printf("        [ TROPHY SHELF ]       [ PHOTO WALL ]\n");
    scr_printf("          _________              | | | |\n");
    scr_printf("         |  %s  |             | A B |\n", (mask & ACH_FRIENDSHIP) ? "BOND" : "....");
    scr_printf("         |_________|             |___|\n\n");
    scr_printf("DISPLAY CASES\n");
    scr_printf("%s Story & Friendship: %s\n", selection == 0 ? ">" : " ", (mask & ACH_FRIENDSHIP) ? "A Bond Begins" : "Awaiting first milestone");
    scr_printf("%s Brock's Comedy Shelf: %s\n", selection == 1 ? ">" : " ", (mask & ACH_BROCK_COMEDY) ? "Love Is Complicated" : "Empty for now");
    scr_printf("%s Lucy's Keepsake: %s\n", selection == 2 ? ">" : " ", (mask & ACH_LUCY_HEART) ? "The Heart Behind the Smile" : "A space reserved");
    scr_printf("%s Hidden Discoveries: %s\n", selection == 3 ? ">" : " ", (mask & ACH_BROCK_NOT_AGAIN) ? "Brock, Not Again!" : "Mystery display");
    scr_printf("\nBrock incidents remembered: %d\n", comedy_count);
    if (selection == 0) scr_printf("A framed memory of a friendship's beginning.\n");
    else if (selection == 1) scr_printf("A little plaque reads: 'Here we go again...'\n");
    else if (selection == 2) scr_printf("A quiet keepsake from the Battle Pike.\n");
    else scr_printf("Something is hidden behind the velvet curtain.\n");
    scr_printf("\nSQUARE: Inspect next display | TRIANGLE: Leave room\n");
    scr_printf("Prototype room layout. Furnishing and visitor AI are future work.\n");
}

static int clamp(int value, int minimum, int maximum)
{
    if (value < minimum)
        return minimum;
    if (value > maximum)
        return maximum;
    return value;
}

/* Fixed landmarks and scenery for the first village blockout. */
static char world_tile(int region, int x, int z)
{
    /* Larger Kanto field maps with clear north/south road gates. */
    if (x < 0 || x >= MAP_WIDTH || z < 0 || z >= MAP_HEIGHT) return 'T';
    if (x == 0 || x == MAP_WIDTH - 1) return 'T';
    if ((z == 0 || z == MAP_HEIGHT - 1) && (x < 8 || x > 12)) return 'T';

    /* Trail information boards are fixed landmarks, not random scenery. */
    if ((region == REGION_PALLET && x == 22 && z == 5) ||
        (region == REGION_ROUTE1 && x == 6 && z == 10) ||
        (region == REGION_VIRIDIAN && x == 22 && z == 7) ||
        (region == REGION_ROUTE2 && x == 22 && z == 9) ||
        (region == REGION_FOREST && x == 10 && z == 11)) return 'I';
    if (region == REGION_FOREST && x == 22 && z == 6) return 'u';
    if (region == REGION_FOREST && x == 20 && z == 9) return 'b';
    /* Five new fruit trees add harvest stops throughout the forest. */
    if (region == REGION_FOREST &&
        ((x == 3 && z == 2) || (x == 5 && z == 9) ||
         (x == 15 && z == 1) || (x == 17 && z == 10) ||
         (x == 24 && z == 5))) return 'Y';

    /* Deterministic outer-area scenery keeps the expanded maps from feeling empty. */
    if ((x >= 21 || z >= 11) && ((x * 13 + z * 7 + region * 5) % 19 == 0))
        return 'T';
    if ((x >= 21 || z >= 11) && ((x * 5 + z * 11 + region * 3) % 13 == 0))
        return 'g';

    if (region == REGION_PALLET) {
        if (x == 10 && z == 2) return 'C';
        if (x == 10 && z == 5) return 'P';
        if (x == 16 && z == 2) return 'N';
        if (x == 4 && z == 4) return 'H';
        if ((x == 3 && z == 2) || (x == 4 && z == 2) ||
            (x == 16 && z == 3) || (x == 17 && z == 3) ||
            (x == 6 && z == 8) || (x == 17 && z == 8)) return 'T';
        if (x >= 14 && x <= 16 && z >= 5 && z <= 6) return '~';
        if (x >= 2 && x <= 5 && z >= 7 && z <= 9) return 'g';
        return '.';
    }
    if (region == REGION_ROUTE1) {
        if (x == 10 && z == 5) return 'B';
        if (x == 0 || x == MAP_WIDTH - 1) return 'T';
        if ((x >= 3 && x <= 6 && z >= 3 && z <= 8) ||
            (x >= 14 && x <= 17 && z >= 2 && z <= 7)) return 'g';
        if ((x == 8 || x == 12) && z >= 1 && z <= 9) return 'T';
        return '.';
    }
    if (region == REGION_VIRIDIAN) {
        if (x == 5 && z == 3) return 'N';
        if (x == 15 && z == 3) return 'M';
        if (x == 15 && z == 8) return 'G';
        if (x == 10 && z == 5) return 'P';
        if ((x == 3 && z == 3) || (x == 4 && z == 3) ||
            (x == 17 && z == 5) || (x == 18 && z == 5) ||
            (x == 4 && z == 8) || (x == 5 && z == 8)) return 'H';
        if (x == 0 || x == 20) return 'T';
        return '.';
    }
    if (region == REGION_ROUTE2) {
        if (x == 10 && z == 5) return 'B';
        if (x == 0 || x == MAP_WIDTH - 1 || ((x == 7 || x == 13) && z >= 1 && z <= 9)) return 'T';
        if ((x >= 2 && x <= 5 && z >= 2 && z <= 7) ||
            (x >= 15 && x <= 18 && z >= 3 && z <= 8)) return 'g';
        return '.';
    }
    if (region == REGION_FOREST) {
        if (x == 0 || x == MAP_WIDTH - 1 || (z == 0 && (x < 8 || x > 12))) return 'T';
        /* Flower beds brighten the quieter clearings without blocking travel. */
        if ((x == 7 && z == 3) || (x == 10 && z == 4) ||
            (x == 19 && z == 4) || (x == 20 && z == 3) ||
            (x == 12 && z == 10) || (x == 9 && z == 10)) return 'f';
        if ((x >= 2 && x <= 6 && z >= 1 && z <= 8) ||
            (x >= 14 && x <= 18 && z >= 2 && z <= 9)) return 'g';
        if ((x == 8 || x == 12) && z >= 2 && z <= 8) return 'T';
        if (x == 4 && z == 5) return 'T';
        return '.';
    }
    return '.';
}

static unsigned int npc_clock = 0;

/* A full in-game day lasts ten minutes at the normal 60 Hz game loop. */
static int world_time_phase(void)
{
    return (int)((npc_clock / 9000u) % 4u); /* dawn, day, dusk, night */
}

/* Four seasons rotate independently of the daily clock. Each lasts ten minutes. */
static int world_season(void)
{
    return (int)((npc_clock / 36000u) % 4u); /* spring, summer, autumn, winter */
}

/* Weather shifts gradually and is offset between Kanto areas. */
static int world_weather(int region)
{
    unsigned int cycle = (npc_clock / 5400u + (unsigned int)(region * 2)) % 8u;
    int season = world_season();
    if (season == 3 && (cycle == 0u || cycle == 1u || cycle == 7u))
        return 4; /* winter snow */
    if (cycle == 3u || cycle == 6u) return 1; /* cloudy */
    if (cycle == 4u || cycle == 5u) return season == 3 ? 4 : 2; /* rain or snow */
    if (cycle == 7u) return 3;                /* breezy */
    return 0;                                 /* clear */
}
static int npc_player_x = -1;
static int npc_player_z = -1;
static int npc_player_region = -1;
static float lead_partner_world_x = 0.0f;
static float lead_partner_world_z = 0.0f;
static int lead_partner_world_valid = 0;
static int lead_partner_world_region = -1;

/* Two living overworld wild Pokemon per Kanto area. Positions are world tiles.
   Each actor has an independent identity, habitat species and temperament. */
#define WILD_ACTORS_PER_REGION 2
static int wild_actor_x[5][WILD_ACTORS_PER_REGION] = {
    {3, 25}, {4, 25}, {18, 25}, {3, 26}, {4, 22}
};
static int wild_actor_z[5][WILD_ACTORS_PER_REGION] = {
    {8, 8}, {5, 5}, {11, 11}, {4, 4}, {4, 12}
};
static unsigned int wild_actor_pause_until[5][WILD_ACTORS_PER_REGION] = {{0u,0u},{0u,0u},{0u,0u},{0u,0u},{0u,0u}};
static unsigned int wild_actor_activity_until[5][WILD_ACTORS_PER_REGION] = {{0u,0u},{0u,0u},{0u,0u},{0u,0u},{0u,0u}};
/* 0 wandering, 1 social greeting, 2 resting, 3 investigating, 4 playful. */
static int wild_actor_activity[5][WILD_ACTORS_PER_REGION] = {{0,0},{0,0},{0,0},{0,0},{0,0}};

static int wild_actor_species_for_region(int region, int actor)
{
    static const int pallet_species[2] = {2, 3};
    static const int route1_species[2] = {2, 3};
    static const int viridian_species[2] = {2, 3};
    static const int route2_species[2] = {5, 4};
    static const int forest_species[4] = {4, 5, 6, 7};
    unsigned int cycle = npc_clock / 10800u;
    switch (region) {
    case REGION_PALLET: return (actor == 0 ? pallet_species[cycle % 2u] : pallet_species[(cycle + 1u) % 2u]);
    case REGION_ROUTE1: return (actor == 0 ? route1_species[cycle % 2u] : route1_species[(cycle + 1u) % 2u]);
    case REGION_VIRIDIAN: return (actor == 0 ? viridian_species[(cycle + 1u) % 2u] : viridian_species[cycle % 2u]);
    case REGION_ROUTE2: return (actor == 0 ? route2_species[cycle % 2u] : route2_species[(cycle + 1u) % 2u]);
    case REGION_FOREST:
        /* The second forest resident has a rare Pikachu visitor cycle. */
        if (actor == 1 && cycle % 12u == 11u) return 1;
        return forest_species[(cycle + (unsigned int)actor) % 4u];
    default: return 2;
    }
}

static int wild_actor_position_at(int region, int actor, int *x, int *z, int *species)
{
    if (region < REGION_PALLET || region > REGION_FOREST ||
        actor < 0 || actor >= WILD_ACTORS_PER_REGION) return 0;
    *x = wild_actor_x[region][actor];
    *z = wild_actor_z[region][actor];
    *species = wild_actor_species_for_region(region, actor);
    return 1;
}

/* Compatibility helper for systems that refer to the first resident. */
static int wild_actor_position(int region, int *x, int *z, int *species)
{
    return wild_actor_position_at(region, 0, x, z, species);
}

static int wild_actor_at(int region, int x, int z)
{
    int actor, ax, az, species;
    for (actor = 0; actor < WILD_ACTORS_PER_REGION; ++actor)
        if (wild_actor_position_at(region, actor, &ax, &az, &species) && ax == x && az == z) return 1;
    return 0;
}

/* Returns the index of the adjacent wild resident, or -1 if none is close. */
static int wild_actor_adjacent(int region, int x, int z)
{
    int actor, ax, az, species;
    for (actor = 0; actor < WILD_ACTORS_PER_REGION; ++actor)
        if (wild_actor_position_at(region, actor, &ax, &az, &species) &&
            abs(x - ax) + abs(z - az) == 1) return actor;
    return -1;
}

/* Shared patrol positions: drawing, collision and interaction all use these. */
static int town_npc_position(int region, int index, int *x, int *z)
{
    static const int pallet[2][4][2] = {
        {{7,5},{8,5},{8,6},{7,6}},
        {{13,7},{14,7},{14,8},{13,8}}
    };
    static const int viridian[3][4][2] = {
        {{8,5},{8,6},{9,6},{9,5}},
        {{12,7},{13,7},{13,8},{12,8}},
        {{19,5},{19,6},{18,6},{18,5}}
    };
    unsigned int phase = (npc_clock / 90u + (unsigned int)index) % 4u;
    unsigned int prior_phase = (phase + 3u) % 4u;
    if (region == REGION_PALLET && index >= 0 && index < 2) {
        if (region == npc_player_region &&
            pallet[index][phase][0] == npc_player_x &&
            pallet[index][phase][1] == npc_player_z)
            phase = prior_phase;
        *x = pallet[index][phase][0]; *z = pallet[index][phase][1]; return 1;
    }
    if (region == REGION_VIRIDIAN && index >= 0 && index < 3) {
        if (region == npc_player_region &&
            viridian[index][phase][0] == npc_player_x &&
            viridian[index][phase][1] == npc_player_z)
            phase = prior_phase;
        *x = viridian[index][phase][0]; *z = viridian[index][phase][1]; return 1;
    }
    return 0;
}

static int town_npc_at(int region, int x, int z)
{
    int i, nx, nz, count = region == REGION_PALLET ? 2 : (region == REGION_VIRIDIAN ? 3 : 0);
    for (i = 0; i < count; ++i)
        if (town_npc_position(region, i, &nx, &nz) && nx == x && nz == z) return i;
    return -1;
}

static int town_npc_adjacent(int region, int x, int z)
{
    int i, nx, nz, count = region == REGION_PALLET ? 2 : (region == REGION_VIRIDIAN ? 3 : 0);
    for (i = 0; i < count; ++i)
        if (town_npc_position(region, i, &nx, &nz) && abs(x - nx) + abs(z - nz) == 1) return i;
    return -1;
}

static const char *town_npc_dialogue(int region, int index)
{
    int time = world_time_phase();
    int weather = world_weather(region);
    int season = world_season();

    /* Residents remember the living world around them. These short greetings
       change with the clock, weather and season without altering save data. */
    if (weather == 4) {
        if (region == REGION_PALLET && index == 1)
            return "The gardener laughs: Snow is resting on my berry patch. Spring will bring it back!";
        if (index == 1)
            return "The shopper hugs their coat: A cold day is perfect for checking your supplies.";
        if (index == 2)
            return "The traveller brushes off their jacket: The forest is beautiful under fresh snow.";
        return "The resident points ahead: Take care on the snowy path. The forest can look different today.";
    }
    if (weather == 2) {
        if (index == 1)
            return "The shopper says: Rainy weather is a good reminder to pack extra supplies.";
        if (index == 2)
            return "The traveller grins: A little rain makes every road feel like an adventure.";
        return "The resident says: The forest smells fresh after rain. Watch your footing!";
    }
    if (time == 3) {
        if (index == 0)
            return "The resident speaks softly: The town is quiet tonight. Your Pokemon must be tired.";
        if (index == 1)
            return "The shopper yawns: I always check my bag before turning in for the night.";
        if (index == 2)
            return "The traveller says: I should find an inn soon. Tomorrow brings another road.";
    }
    if (region == REGION_PALLET) {
        if (index == 0)
            return time == 0 ?
                "A Pallet neighbour waves: A new morning means new discoveries. Keep your partner close!" :
                "A Pallet neighbour smiles: Professor Oak says the world is full of wonders. Keep your partner close!";
        if (season == 2)
            return "The gardener offers berries: Autumn has been kind to the garden this year!";
        return "The gardener offers fresh berries. Pokemon love a thoughtful trainer!";
    }
    if (index == 0)
        return time == 0 ?
            "A Viridian resident says: The forest is waking up. Take your time and enjoy the path." :
            "A Viridian resident says: The forest path can be confusing. Watch for the signs and take your time.";
    if (index == 1)
        return "A shopper checks their bag: I never travel without potions and a few extra Poke Balls.";
    return time == 2 ?
        "A traveller waves: The sunset makes the road home look golden. Every route has a story." :
        "A traveller waves: I came from the next town. Every route has a story waiting on it.";
}

static int is_blocked(int region, int x, int z)
{
    char tile = world_tile(region, x, z);
    return tile == 'C' || tile == 'P' || tile == 'H' || tile == 'N' ||
           tile == 'M' || tile == 'G' || tile == 'B' || tile == 'I' ||
           tile == 'T' || tile == '~' || tile == 'b' || tile == 'Y' || town_npc_at(region, x, z) >= 0;
}

static void update_wild_actor(int region, int player_x, int player_z, int partner_style)
{
    static const int dx[4] = {1, 0, -1, 0};
    static const int dz[4] = {0, 1, 0, -1};
    static const unsigned int actor_ids[5][WILD_ACTORS_PER_REGION] = {
        {6u, 9u}, {0u, 5u}, {0u, 7u}, {0u, 2u}, {3u, 8u}
    };
    int actor;
    if (region < REGION_PALLET || region > REGION_FOREST) return;

    for (actor = 0; actor < WILD_ACTORS_PER_REGION; ++actor) {
        int x, z, species, choice, tries, style, distance, move_interval;
        int time_phase = world_time_phase();
        int season = world_season();
        int weather = world_weather(region);
        int shelter_found = 0, shelter_x = 0, shelter_z = 0, shelter_distance = 999;
        float partner_dx, partner_dz;
        int partner_close;
        int away_x = 0, away_z = 0;
        if (!wild_actor_position_at(region, actor, &x, &z, &species)) continue;
        /* Each species has its own natural pace: Rattata darts, bugs crawl,
           birds pause between hops, and cocoon Pokemon rarely relocate. */
        move_interval = species == 3 ? 45 :
            (species == 1 ? 90 :
            (species == 2 ? 180 :
            ((species == 4 || species == 5) ? 135 : 360)));
        /* Daily rhythms: Rattata roam at night, birds settle, and bugs stir later. */
        if (species == 3 && time_phase == 3) move_interval = 30;
        if ((species == 4 || species == 5) && (time_phase == 2 || time_phase == 3))
            move_interval = 105;
        /* Rain encourages Pidgey to stay put and slows exposed roaming. */
        if ((weather == 2 || weather == 4) && species == 2) move_interval *= 3;
        else if ((weather == 2 || weather == 4) && species != 3) move_interval += 45;
        /* Seasonal habitat rhythms: insects thrive in warm months and conserve
           energy in winter; birds move more cautiously through snow. */
        if (species == 4 || species == 5) {
            if (season == 0 || season == 1) move_interval = (move_interval * 3) / 4;
            else if (season == 2) move_interval = (move_interval * 5) / 4;
            else move_interval = move_interval * 2;
        } else if (species == 2 && season == 3) {
            move_interval += 90;
        } else if (species == 3 && season == 2) {
            move_interval = (move_interval * 4) / 5;
        }
        if (species == 2 && time_phase == 3) {
            if (wild_actor_pause_until[region][actor] <= npc_clock) {
                wild_actor_activity[region][actor] = 2;
                wild_actor_activity_until[region][actor] = npc_clock + 900u;
                wild_actor_pause_until[region][actor] = npc_clock + 900u;
            }
            continue;
        }
        if (npc_clock % (unsigned int)move_interval != 0u) continue;
        style = pokemon_personality_style(species, actor_ids[region][actor]);
        distance = abs(player_x - x) + abs(player_z - z);
        partner_dx = lead_partner_world_x - (float)x;
        partner_dz = lead_partner_world_z - (float)z;
        partner_close = lead_partner_world_valid &&
            lead_partner_world_region == region &&
            partner_dx * partner_dx + partner_dz * partner_dz <= 1.35f;

        /* During rain or snow, birds and small insects look for shelter beside trees. */
        if ((weather == 2 || weather == 4) && (species == 2 || species == 4 || species == 5)) {
            int tx, tz, d;
            for (tx = 1; tx < MAP_WIDTH - 1; ++tx) {
                for (tz = 1; tz < MAP_HEIGHT - 1; ++tz) {
                    if (world_tile(region, tx, tz) != 'T') continue;
                    for (d = 0; d < 4; ++d) {
                        int sx = tx + dx[d], sz = tz + dz[d];
                        char shelter_tile = world_tile(region, sx, sz);
                        int shelter_d = abs(sx - x) + abs(sz - z);
                        if ((shelter_tile != '.' && shelter_tile != 'g') ||
                            is_blocked(region, sx, sz) ||
                            (sx == player_x && sz == player_z) ||
                            ((sx != x || sz != z) && wild_actor_at(region, sx, sz))) continue;
                        if (shelter_d < shelter_distance) {
                            shelter_distance = shelter_d;
                            shelter_x = sx;
                            shelter_z = sz;
                            shelter_found = 1;
                        }
                    }
                }
            }
            if (shelter_distance > 7) shelter_found = 0;
            if (shelter_found && shelter_distance == 0) {
                wild_actor_activity[region][actor] = 11;
                wild_actor_activity_until[region][actor] = npc_clock + 300u;
                wild_actor_pause_until[region][actor] = npc_clock + 300u;
                continue;
            }
        }

        /* Friendly wild residents greet the actual follower position, not Ash's tile.
           This is a brief social moment, not a battle or capture trigger. */
        if (wild_actor_pause_until[region][actor] <= npc_clock &&
            partner_style >= 0 && partner_close &&
            (style == 0 || style == 2 || partner_style == 0 || partner_style == 2)) {
            wild_actor_activity[region][actor] = 8;
            wild_actor_activity_until[region][actor] = npc_clock + 180u;
            wild_actor_pause_until[region][actor] = npc_clock + 180u;
            continue;
        }

        /* A wild Pokemon may pause to watch the world or acknowledge its neighbour. */
        if (wild_actor_pause_until[region][actor] > npc_clock) continue;
        {
            int other = 1 - actor;
            int ox, oz, other_species;
            if (wild_actor_position_at(region, other, &ox, &oz, &other_species)) {
                int neighbour_distance = abs(x - ox) + abs(z - oz);
                int other_style = pokemon_personality_style(other_species,
                    actor_ids[region][other]);
                int friendly_greeting = neighbour_distance == 1 &&
                    style != 1 && other_style != 1;
                int shy_greeting = neighbour_distance == 2 &&
                    style == 1 && other_style == 1;
                int playful_invitation = neighbour_distance == 1 &&
                    (style == 0 || other_style == 0);
                if ((friendly_greeting || shy_greeting || playful_invitation) &&
                    ((npc_clock / 90u + (unsigned int)actor +
                      (unsigned int)region) % 3u == 0u)) {
                    /* Confident residents greet nearby; shy residents keep space;
                       playful residents occasionally invite a neighbour to play. */
                    wild_actor_pause_until[region][actor] = npc_clock + 180u;
                    wild_actor_pause_until[region][other] = npc_clock + 180u;
                    wild_actor_activity[region][actor] =
                        playful_invitation ? 4 : 1;
                    wild_actor_activity[region][other] =
                        playful_invitation ? 4 : 1;
                    wild_actor_activity_until[region][actor] = npc_clock + 180u;
                    wild_actor_activity_until[region][other] = npc_clock + 180u;
                    continue;
                }
            }
        }
        if (((npc_clock / 90u) + (unsigned int)(actor * 3 + region * 5)) % 13u == 0u) {
            unsigned int activity_roll = (npc_clock / 90u + (unsigned int)(actor * 7 + region * 3)) % 4u;
            int activity = (style == 0 && activity_roll == 0u) ? 4 : 2;
            unsigned int activity_duration = 90u;
            /* Species-specific idle moments give each Pokemon a tiny daily-life routine. */
            if (species == 1 && activity_roll == 1u) {
                activity = 9;             /* Pikachu hears something and investigates. */
                activity_duration = 135u;
            } else if ((species == 4 || species == 5) &&
                       (time_phase == 2 || time_phase == 3) && activity_roll >= 1u) {
                activity = 3;             /* Forest insects explore more actively after dusk. */
                activity_duration = 180u;
            } else if (species == 3 && time_phase == 3 && activity_roll == 0u) {
                activity = 10;            /* Rattata becomes a little more curious at night. */
                activity_duration = 180u;
            } else if (species == 2 && activity_roll == 0u) {
                activity = 2;             /* Pidgey settles and watches from its spot. */
                activity_duration = 180u;
            } else if (species == 3 && activity_roll == 2u) {
                activity = 10;            /* Rattata sniffs around for a snack. */
                activity_duration = 120u;
            } else if (species == 4 && world_tile(region, x, z) == 'g') {
                activity = 5;             /* Caterpie pauses to nibble a leaf. */
                activity_duration = 180u;
            } else if (species == 5 && activity_roll == 3u) {
                activity = 3;             /* Weedle investigates nearby vegetation. */
                activity_duration = 180u;
            }
            /* Seasonal routines add small, species-appropriate moments. */
            if ((species == 4 || species == 5) &&
                (season == 0 || season == 1) && activity_roll == 0u) {
                activity = 3;             /* Bugs explore more during warm growing seasons. */
                activity_duration = 210u;
            } else if ((species == 4 || species == 5) && season == 3 &&
                       activity_roll >= 1u) {
                activity = 2;             /* Insects conserve energy in winter. */
                activity_duration = 240u;
            } else if (species == 3 && season == 2 && activity_roll == 1u) {
                activity = 10;            /* Rattata sniffs out fallen autumn food. */
                activity_duration = 210u;
            } else if (species == 1 && season == 3 && activity_roll == 2u) {
                activity = 4;             /* Pikachu plays briefly in fresh snow. */
                activity_duration = 180u;
            } else if (species == 2 && season == 3 && activity_roll == 0u) {
                activity = 2;             /* Pidgey rests longer in the cold. */
                activity_duration = 240u;
            }
            /* Forest residents investigate real flower clearings as well as food patches. */
            if (region == REGION_FOREST && activity_roll >= 2u) {
                int fx, fz, flower_nearby = 0;
                for (fx = 1; fx < MAP_WIDTH - 1 && !flower_nearby; ++fx)
                    for (fz = 1; fz < MAP_HEIGHT - 1; ++fz)
                        if (world_tile(region, fx, fz) == 'f' &&
                            abs(x - fx) + abs(z - fz) <= 6) {
                            flower_nearby = 1;
                            break;
                        }
                if (flower_nearby ||
                    abs(x - 20) + abs(z - 9) <= 8 ||
                    abs(x - 22) + abs(z - 6) <= 8) {
                    activity = 3;
                    activity_duration = 360u;
                }
            }
            wild_actor_activity[region][actor] = activity;
            wild_actor_activity_until[region][actor] = npc_clock + activity_duration;
            if (activity != 3) {
                wild_actor_pause_until[region][actor] = wild_actor_activity_until[region][actor];
                continue;
            }
            /* Investigators keep moving toward a gathering spot instead of freezing in place. */
        }

        /* Bold Pokemon approach, shy Pokemon make room, playful ones sometimes
           approach, and stubborn ones keep their own wandering pace. */
        /* Wild residents also read the temperament of Ash's lead partner.
           A shy partner makes cautious residents give the pair extra room;
           playful or bold partners invite curious residents to approach. */
        if (shelter_found) {
            /* Shelter takes priority over social wandering during harsh weather. */
            wild_actor_activity[region][actor] = 11;
            wild_actor_activity_until[region][actor] = npc_clock + 180u;
            choice = abs(shelter_x - x) >= abs(shelter_z - z) ?
                (shelter_x > x ? 0 : (shelter_x < x ? 2 :
                 (shelter_z > z ? 1 : 3))) :
                (shelter_z > z ? 1 : (shelter_z < z ? 3 :
                 (shelter_x > x ? 0 : 2)));
        } else if (distance <= (partner_style >= 0 ? 5 : 4) && distance > 1 &&
            (style == 1 || partner_style == 1 || style == 2 ||
             partner_style == 0 || partner_style == 2 ||
             (style == 0 && ((npc_clock / 90u + (unsigned int)actor) % 2u == 0u)))) {
            if (style == 1 || partner_style == 1) {
                wild_actor_activity[region][actor] = 7;
                wild_actor_activity_until[region][actor] = npc_clock + 90u;
                away_x = (x > player_x) ? 1 : ((x < player_x) ? -1 : 0);
                away_z = (z > player_z) ? 1 : ((z < player_z) ? -1 : 0);
            } else {
                wild_actor_activity[region][actor] = 6;
                wild_actor_activity_until[region][actor] = npc_clock + 90u;
                away_x = (x > player_x) ? -1 : ((x < player_x) ? 1 : 0);
                away_z = (z > player_z) ? -1 : ((z < player_z) ? 1 : 0);
            }
            choice = abs(player_x - x) >= abs(player_z - z) ?
                (away_x > 0 ? 0 : (away_x < 0 ? 2 : (away_z > 0 ? 1 : 3))) :
                (away_z > 0 ? 1 : (away_z < 0 ? 3 : (away_x > 0 ? 0 : 2)));
        } else {
            choice = (int)((npc_clock / 90u + (unsigned int)region * 3u +
                            (unsigned int)actor * 2u) % 4u);
        }

        if (region == REGION_FOREST && wild_actor_activity[region][actor] == 3 &&
            wild_actor_activity_until[region][actor] > npc_clock) {
            int berry_distance = abs(x - 20) + abs(z - 9);
            int mushroom_distance = abs(x - 22) + abs(z - 6);
            int target_x = berry_distance <= mushroom_distance ? 20 : 22;
            int target_z = berry_distance <= mushroom_distance ? 9 : 6;
            int target_distance = berry_distance <= mushroom_distance ? berry_distance : mushroom_distance;
            int nearest_flower_distance = 999;
            int fx, fz;
            /* Caterpie and Weedle favour the nearest flower clearing; other residents
               choose a flower only when it is closer than the food patches. */
            for (fx = 1; fx < MAP_WIDTH - 1; ++fx) {
                for (fz = 1; fz < MAP_HEIGHT - 1; ++fz) {
                    int flower_distance = abs(x - fx) + abs(z - fz);
                    if (world_tile(region, fx, fz) == 'f' && flower_distance <= 6 &&
                        flower_distance < nearest_flower_distance) {
                        nearest_flower_distance = flower_distance;
                        if ((species == 4 || species == 5) ||
                            flower_distance < target_distance) {
                            target_x = fx;
                            target_z = fz;
                            target_distance = flower_distance;
                        }
                    }
                }
            }
            if (target_distance <= 1) {
                /* The resident reaches the patch and settles into a short feeding/grazing pause. */
                wild_actor_activity[region][actor] = 5;
                wild_actor_activity_until[region][actor] = npc_clock + 180u;
                wild_actor_pause_until[region][actor] = npc_clock + 180u;
                continue;
            }
            if (abs(target_x - x) >= abs(target_z - z))
                choice = target_x > x ? 0 : 2;
            else
                choice = target_z > z ? 1 : 3;
        }

        for (tries = 0; tries < 4; ++tries) {
            int dir = (choice + tries) % 4;
            int nx = x + dx[dir], nz = z + dz[dir];
            char tile = world_tile(region, nx, nz);
            if ((tile == '.' || tile == 'g' || tile == 'f') &&
                !((species == 4 || species == 5) && tile != 'g' && tile != 'f' && tries < 3) &&
                !(species == 3 && tile != '.' && tries < 2) &&
                !is_blocked(region, nx, nz) &&
                !(nx == player_x && nz == player_z) &&
                !wild_actor_at(region, nx, nz)) {
                wild_actor_x[region][actor] = nx;
                wild_actor_z[region][actor] = nz;
                break;
            }
        }
    }
}
static const char *nearby_landmark(int region, int player_x, int player_z)
{
    if (region == REGION_PALLET) {
        if (abs(player_x - 22) + abs(player_z - 5) == 1) return "Pallet sign";
        if ((player_x == 10 && (player_z == 1 || player_z == 3)) ||
            (player_z == 2 && (player_x == 9 || player_x == 11))) return "Church";
        if ((player_x == 10 && (player_z == 4 || player_z == 6)) ||
            (player_z == 5 && (player_x == 9 || player_x == 11))) return "Plaza";
        if ((player_x == 16 && (player_z == 1 || player_z == 3)) ||
            (player_z == 2 && (player_x == 15 || player_x == 17))) return "Nurse Center";
        if ((player_x == 4 && (player_z == 3 || player_z == 5)) ||
            (player_z == 4 && (player_x == 3 || player_x == 5))) return "House";
        { int i, nx, nz; for (i = 0; i < 2; ++i)
            if (town_npc_position(region, i, &nx, &nz) &&
                (player_x > nx ? player_x - nx : nx - player_x) + (player_z > nz ? player_z - nz : nz - player_z) == 1)
                return i == 0 ? "A local friend" : "D gardener"; }
    } else if (region == REGION_ROUTE1) {
        if (abs(player_x - 6) + abs(player_z - 10) == 1) return "Route 1 sign";
        if ((player_x == 10 && (player_z == 4 || player_z == 6)) ||
            (player_z == 5 && (player_x == 9 || player_x == 11))) return "Route Trainer";
    } else if (region == REGION_ROUTE2) {
        if (abs(player_x - 22) + abs(player_z - 9) == 1) return "Route 2 sign";
        if ((player_x == 10 && (player_z == 4 || player_z == 6)) ||
            (player_z == 5 && (player_x == 9 || player_x == 11))) return "Route 2 Trainer";
    } else if (region == REGION_VIRIDIAN) {
        if (abs(player_x - 22) + abs(player_z - 7) == 1) return "City sign";
        if ((player_x == 5 && (player_z == 2 || player_z == 4)) ||
            (player_z == 3 && (player_x == 4 || player_x == 6))) return "Nurse Center";
        if ((player_x == 15 && (player_z == 2 || player_z == 4)) ||
            (player_z == 3 && (player_x == 14 || player_x == 16))) return "Mart";
        if ((player_x == 15 && (player_z == 7 || player_z == 9)) ||
            (player_z == 8 && (player_x == 14 || player_x == 16))) return "Gym";
        if ((player_x == 10 && (player_z == 4 || player_z == 6)) ||
            (player_z == 5 && (player_x == 9 || player_x == 11))) return "City Plaza";
        { int i, nx, nz; for (i = 0; i < 3; ++i)
            if (town_npc_position(region, i, &nx, &nz) &&
                abs(player_x - nx) + abs(player_z - nz) == 1)
                return i == 0 ? "V city resident" : (i == 1 ? "S shopper" : "W traveller"); }
    } else if (region == REGION_FOREST) {
        if (abs(player_x - 20) + abs(player_z - 9) == 1) return "Berry bush";
        if (abs(player_x - 22) + abs(player_z - 6) == 1) return "Understory patch";
        if ((abs(player_x - 3) + abs(player_z - 2) == 1) ||
            (abs(player_x - 5) + abs(player_z - 9) == 1) ||
            (abs(player_x - 15) + abs(player_z - 1) == 1) ||
            (abs(player_x - 17) + abs(player_z - 10) == 1) ||
            (abs(player_x - 24) + abs(player_z - 5) == 1))
            return "Berry tree";
        if ((abs(player_x - 7) + abs(player_z - 3) == 1) ||
            (abs(player_x - 10) + abs(player_z - 4) == 1) ||
            (abs(player_x - 19) + abs(player_z - 4) == 1) ||
            (abs(player_x - 20) + abs(player_z - 3) == 1) ||
            (abs(player_x - 12) + abs(player_z - 10) == 1) ||
            (abs(player_x - 9) + abs(player_z - 10) == 1))
            return "Wildflowers";
        if (abs(player_x - 10) + abs(player_z - 11) == 1) return "Forest sign";
    }
    return 0;
}

static const char *interact_with_landmark(int region, int player_x, int player_z)
{
    const char *landmark = nearby_landmark(region, player_x, player_z);

    if (world_tile(region, player_x, player_z) == 'g')
        return "The tall grass rustles! A wild Pokemon may be nearby.";

    if (!landmark)
        return "There is nothing nearby to interact with.";

    if (landmark[0] == 'C')
        return "A quiet chapel. The village feels peaceful here.";
    if (landmark[0] == 'P')
        return "The village plaza. A good place to meet neighbours.";
    if (landmark[0] == 'N')
        return "The Pokemon Center. Your team can rest and recover here.";
    if (landmark[0] == 'M')
        return "Viridian Poke Mart. Supplies and capture capsules are sold here.";
    if (landmark[0] == 'G')
        return "Viridian Gym. Its doors are not yet open in this story chapter.";
    if (landmark[0] == 'P' && landmark[1] == 'a')
        return "Pallet Town: home of Ash and the start of the Kanto journey. Follow the north road to Route 1.";
    if (landmark[0] == 'R' && landmark[6] == '1')
        return "Route 1: explore the tall grass, meet local trainers, and follow the north road toward Viridian City.";
    if (landmark[0] == 'C' && landmark[1] == 'i')
        return "Viridian City: rest at the Pokemon Center, shop for supplies, and take the north road toward Route 2 and the forest.";
    if (landmark[0] == 'R' && landmark[6] == '2')
        return "Route 2: train your team and follow the northern trail toward Viridian Forest.";
    if (landmark[0] == 'W')
        return "A patch of wildflowers sways in the forest breeze. Small Pokemon enjoy resting among the blooms.";
    if (landmark[0] == 'B')
        return "A wild berry bush grows beside the trail. Press CIRCLE to pick two fresh berries.";
    if (landmark[0] == 'U')
        return "A damp patch of forest floor is dotted with edible mushrooms. Press CIRCLE to gather some.";
    if (landmark[0] == 'F')
        return "Viridian Forest: a shaded maze of tall grass. Watch for bug Pokemon and keep an eye out for rare encounters.";
    if (landmark[0] == 'A')
        return "A Pallet neighbour smiles: \"Professor Oak says the world is full of wonders. Keep your partner close!\"";
    if (landmark[0] == 'D')
        return "The gardener offers a handful of fresh berries. \"Pokemon love a thoughtful trainer.\"";
    if (landmark[0] == 'V')
        return "A Viridian resident says: \"The forest path can be confusing. Watch for the signs and take your time.\"";
    if (landmark[0] == 'S')
        return "A shopper checks their bag: \"I never travel without potions and a few extra Poke Balls.\"";
    if (landmark[0] == 'W')
        return "A traveller waves: \"I came from the next town. Every route has a story waiting on it.\"";
    if (landmark[0] == 'R')
        return "A young trainer is practising with a Pidgey beside Route 1. Press CIRCLE to challenge them.";
    return "A little village home. Someone may be inside.";
}

static const char *pokemon_favourite_food(int species)
{
    switch (species) {
    case 1: return "berries";
    case 2: return "small seeds";
    case 3: return "crunchy berries";
    case 4: return "sweet fruit";
    case 5: return "soft mushrooms";
    case 6: return "quiet, sheltered places";
    case 7: return "mineral-rich soil";
    default: return "a little variety";
    }
}

static const char *pokemon_preferred_activity(int species)
{
    switch (species) {
    case 1: return "playful training and exploring";
    case 2: return "flying practice and open skies";
    case 3: return "quick games and scavenging";
    case 4: return "gentle exploring and leaf-watching";
    case 5: return "careful exploring close to cover";
    case 6: return "quiet rest and patient practice";
    case 7: return "steady routines and sheltered rest";
    default: return "getting to know the world";
    }
}

static const char *pokemon_individual_trait(unsigned int individual_id, int species)
{
    static const char *traits[4] = {
        "brave and outgoing", "gentle and observant",
        "playful and impulsive", "thoughtful and cautious"
    };
    unsigned int seed = individual_id * 17u + (unsigned int)species * 7u;
    return traits[seed % 4u];
}

static const char *pokemon_mood(unsigned int bond, unsigned int trust)
{
    if (bond >= 70 || trust >= 70) return "Very comfortable";
    if (bond >= 35 || trust >= 35) return "Growing comfortable";
    if (bond >= 10 || trust >= 10) return "Curious but cautious";
    return "Still getting to know you";
}

static void draw_conversation(int target, int selection, int memories, int trust, int snacks, unsigned int lead, unsigned int individual_id, unsigned int bond, unsigned int wild_trust, const char *temperament, const char *response)
{
    int meter;
    scr_clear();
    if (target == 2) {
        scr_printf("A WILD %s IS WATCHING YOU\n==============================\n", pokemon_name((int)lead));
        scr_printf("%s Stay calm and speak gently\n", selection==0?">":" ");
        scr_printf("%s Offer a berry (%d)\n", selection==1?">":" ",snacks);
        scr_printf("%s Observe its behaviour\n", selection==2?">":" ");
        if (wild_trust >= 60)
            scr_printf("%s Invite it to join your team\n", selection==3?">":" ");
        else
            scr_printf("%s Give it space and leave\n", selection==3?">":" ");
        scr_printf("\nTemperament: %s\nMood: %s\n", temperament, pokemon_mood(0,wild_trust));
        scr_printf("Trust: [");
        for (meter = 0; meter < 10; ++meter)
            scr_printf("%s", wild_trust >= (unsigned int)((meter + 1) * 10) ? "##" : "..");
        scr_printf("] %u / 100\n", wild_trust);
    } else if (target == 1) {
        scr_printf("TALK WITH %s\n==============================\n", pokemon_name((int)lead));
        scr_printf("%s Say something kind\n", selection==0?">":" ");
        scr_printf("%s Ask how they feel\n", selection==1?">":" ");
        scr_printf("%s Offer a travel snack (%d)\n", selection==2?">":" ",snacks);
        scr_printf("%s Talk about training\n", selection==3?">":" ");
        scr_printf("\nTemperament: %s\nMood: %s\n", temperament, pokemon_mood(bond,0));
        scr_printf("Bond: %u / 100\nLikes: %s\nEnjoys: %s\n", bond, pokemon_favourite_food((int)lead), pokemon_preferred_activity((int)lead));
        scr_printf("Individual #%u: %s\n", individual_id, pokemon_individual_trait(individual_id,(int)lead));
        if (memories & 16) scr_printf("Memory: We celebrated a battle victory together.\n");
        if (memories & 32) scr_printf("Memory: You chose this partner to lead the party.\n");
        if (memories & 64) scr_printf("Memory: You shared a travel snack.\n");
        if (memories & 128) scr_printf("Memory: You stayed together through a tough moment.\n");
    } else {
        scr_printf("TALK WITH A LOCAL RESIDENT\n==============================\n");
        scr_printf("%s Say hello\n", selection==0?">":" ");
        scr_printf("%s Ask about this town\n", selection==1?">":" ");
        scr_printf("%s Ask about the journey\n", selection==2?">":" ");
        scr_printf("%s Ask what needs doing\n", selection==3?">":" ");
        scr_printf("\nConversation memories: %d | Town trust: %d\n",memories,trust);
    }
    scr_printf("\n%s\n", response);
    scr_printf("SQUARE: choose | CROSS: speak | TRIANGLE: finish\n");
}

static qword_t *scene_rect(qword_t *q, float x, float y, float w, float h,
                             int r, int g, int b);
static qword_t *scene_text(qword_t *q, int x, int y, const char *text,
                            int scale, int r, int g, int b);

static void draw_story_scene(int scene_type, int scene_step,
                              int friendship_achievement,
                              int brock_achievement,
                              int lucy_achievement,
                              int lucy_relationship,
                              int brock_comedy_count,
                              int battle_victories)
{
    static framebuffer_t frame;
    static zbuffer_t z;
    static packet_t *packet = NULL;
    static int initialized = 0;
    static const char *opening_title[5] = {
        "A LATE START IN PALLET TOWN", "PROFESSOR OAK'S LAB",
        "A SHOCKING FIRST MEETING", "A DIFFERENT KIND OF PARTNERSHIP",
        "KANTO CHAPTER 1: THE JOURNEY BEGINS"
    };
    static const char *opening_a[5] = {
        "Ash wakes late and races toward Oak's lab.",
        "The other starter Pokemon are already chosen.",
        "Pikachu is lively and refuses the usual routine.",
        "Ash chooses patience instead of forcing a bond.",
        "The road out of Pallet Town is waiting."
    };
    static const char *opening_b[5] = {
        "Today is the day he has dreamed about.",
        "One partner is still waiting: Pikachu.",
        "Their first meeting is a shocking surprise.",
        "Trust will grow through shared adventures.",
        "Your Kanto journey is ready to begin."
    };
    static const char *friend_title[5] = {
        "ASH AND PIKACHU: A BOND BEGINS", "GIVE PIKACHU SOME SPACE",
        "A QUIET MOMENT", "THE FIRST STEP OF TRUST",
        "A BOND BEGINS"
    };
    static const char *friend_a[5] = {
        "A first meeting is not yet a friendship.",
        "Ash lets Pikachu choose whether to approach.",
        "Pikachu watches quietly from nearby.",
        "Ash offers a hand, then waits patiently.",
        "A shared look becomes the start of trust."
    };
    static const char *other_title[5] = {
        "A STORY WITH FRIENDS", "A SURPRISING MOMENT",
        "FRIENDS ON THE ROAD", "A MEMORY TO KEEP",
        "STORY COMPLETE"
    };
    static const char *other_a[5] = {
        "The journey brings unexpected meetings.",
        "A new moment becomes part of the adventure.",
        "Friends learn to understand one another.",
        "Every journey leaves memories behind.",
        "This moment is now part of your story."
    };
    static const char *spearow_title[5] = {
        "THE ROAD TO VIRIDIAN", "A SHARP CRY FROM THE SKY",
        "PIKACHU IS IN DANGER", "ASH WILL NOT LEAVE A FRIEND",
        "THE FIRST TEST OF THEIR BOND"
    };
    static const char *spearow_a[5] = {
        "Ash and Pikachu reach Route 1 together.",
        "A wild Spearow dives toward the pair.",
        "Pikachu is hurt and the flock closes in.",
        "Ash stands between Pikachu and danger.",
        "A powerful spark answers Ash's courage."
    };
    static const char *spearow_b[5] = {
        "The path ahead leads toward Viridian City.",
        "The angry bird will not back away.",
        "Ash calls for Pikachu to keep going.",
        "Their journey matters more than fear.",
        "A friendship begins under a storm of wings."
    };
    const char *title;
    const char *line1;
    const char *line2;
    qword_t *q;

    if (scene_type == 3) {
        title = opening_title[clamp(scene_step, 0, 4)];
        line1 = opening_a[clamp(scene_step, 0, 4)];
        line2 = opening_b[clamp(scene_step, 0, 4)];
    } else if (scene_type == 4) {
        title = spearow_title[clamp(scene_step, 0, 4)];
        line1 = spearow_a[clamp(scene_step, 0, 4)];
        line2 = spearow_b[clamp(scene_step, 0, 4)];
    } else if (scene_type == 0) {
        title = friend_title[clamp(scene_step, 0, 4)];
        line1 = friend_a[clamp(scene_step, 0, 4)];
        line2 = "Ash and Pikachu are learning to understand each other.";
    } else {
        title = other_title[clamp(scene_step, 0, 4)];
        line1 = other_a[clamp(scene_step, 0, 4)];
        line2 = scene_type == 1 ?
            "Ash and Misty share another unforgettable moment." :
            "A caring promise becomes part of their shared history.";
    }

    if (!initialized) {
        frame.width = 512;
        frame.height = 448;
        frame.mask = 0;
        frame.psm = GS_PSM_32;
        frame.address = graph_vram_allocate(frame.width, frame.height,
                                            frame.psm, GRAPH_ALIGN_PAGE);
        if (frame.address < 0) return;
        z.enable = 0;
        z.address = 0;
        z.mask = 0;
        z.zsm = 0;
        packet = packet_init(16384, PACKET_NORMAL);
        if (!packet) return;
        dma_channel_initialize(DMA_CHANNEL_GIF, NULL, 0);
        dma_channel_fast_waits(DMA_CHANNEL_GIF);
        graph_initialize(frame.address, frame.width, frame.height,
                         frame.psm, 0, 0);
        initialized = 1;
    }

    q = packet->data;
    q = draw_setup_environment(q, 0, &frame, &z);
    q = scene_rect(q, 0, 0, 512, 448, 5, 12, 29);
    q = scene_rect(q, 14, 14, 484, 420, 15, 36, 61);
    q = scene_rect(q, 22, 22, 468, 70, 28, 69, 94);
    q = scene_rect(q, 22, 22, 468, 3, 76, 210, 218);
    q = scene_text(q, 38, 39, "ASH: INFINITE JOURNEY", 2, 240, 247, 255);
    q = scene_text(q, 38, 112, title, 2, 255, 221, 139);
    q = scene_rect(q, 30, 164, 452, 154, 8, 24, 45);
    q = scene_rect(q, 30, 164, 5, 154, 76, 210, 218);
    q = scene_text(q, 48, 190, line1, 2, 250, 250, 244);
    q = scene_text(q, 48, 244, line2, 2, 190, 222, 232);
    if (scene_type == 2) {
        char relationship_text[40];
        snprintf(relationship_text, sizeof(relationship_text),
                 "LUCY STORY CHAPTER %d OF 4", clamp(lucy_relationship + 1, 1, 4));
        q = scene_text(q, 38, 326, relationship_text, 1, 170, 224, 220);
    } else if (scene_type == 1 && battle_victories > 0) {
        q = scene_text(q, 38, 326, "BATTLE MEMORIES MAKE EVERY MEETING UNIQUE", 1, 170, 224, 220);
    } else if (scene_type == 0 && friendship_achievement) {
        q = scene_text(q, 38, 326, "FRIENDSHIP MEMORY RECORDED", 1, 170, 224, 220);
    } else if (scene_type == 1 && brock_achievement) {
        q = scene_text(q, 38, 326, "STORY MEMORY RECORDED", 1, 170, 224, 220);
    } else if (scene_type == 2 && lucy_achievement) {
        q = scene_text(q, 38, 326, "STORY MEMORY RECORDED", 1, 170, 224, 220);
    }
    q = scene_rect(q, 30, 366, 452, 48, 25, 61, 82);
    q = scene_text(q, 48, 382, "SQUARE: CONTINUE", 1, 255, 255, 245);
    q = scene_text(q, 260, 382, "TRIANGLE: EXIT", 1, 195, 222, 235);
    q = draw_finish(q);
    dma_channel_send_normal(DMA_CHANNEL_GIF, packet->data,
                            q - packet->data, 0, 0);
    draw_wait_finish();
    graph_wait_vsync();
}

static void draw_world(int region, int player_x, int player_z, int connected,
                       int sprinting, int in_battle, int trainer_battle, int player_hp,
                       int wild_hp, int wild_species_id, int party_count, const unsigned int party_species[PARTY_CAPACITY], int capture_balls, int pending_choice, int helped_villager, int declined_villager, int village_trust, int friendship_achievement, int brock_achievement, int lucy_achievement, int lucy_relationship, int brock_comedy_count, int friendship_memory, int save_available, int battle_victories, int battle_escapes, const char *message)
{
    int x, z;
    const char *nearby = nearby_landmark(region, player_x, player_z);

    scr_clear();
    scr_printf("ASH INFINITE JOURNEY\n");
    scr_printf("PS2 EDITION - VILLAGE GAMEPLAY PROTOTYPE\n");
    scr_printf("------------------------------------------\n");
    scr_printf("Created by TJ Northeast\n\n");

    scr_printf("%s\n", region_name(region));
    if (region == REGION_PALLET)
        scr_printf("FIELD OBJECTIVE: %s\n", helped_villager ?
            "Continue north toward Viridian City." :
            "Visit the plaza and help your neighbour.");
    else if (region == REGION_ROUTE1)
        scr_printf("FIELD OBJECTIVE: Meet the Route 1 trainer and explore safely.\n");
    else if (region == REGION_VIRIDIAN)
        scr_printf("FIELD OBJECTIVE: Visit the Pokemon Center and Poke Mart.\n");
    else if (region == REGION_ROUTE2)
        scr_printf("FIELD OBJECTIVE: Meet the Route 2 trainer and gather supplies.\n");
    else
        scr_printf("FIELD OBJECTIVE: Explore Viridian Forest and discover its Pokemon.\n");
    scr_printf("+---------------------+\n");

    for (z = 0; z < MAP_HEIGHT; ++z) {
        scr_printf("|");
        for (x = 0; x < MAP_WIDTH; ++x) {
            char tile = world_tile(region, x, z);
            if (region == REGION_PALLET && x == 10 && z == 5 && helped_villager)
                tile = 'S'; /* Neighbour's new supply stand */
            if (x == player_x && z == player_z)
                tile = '@';
            scr_printf("%c", tile);
        }
        scr_printf("|\n");
    }

    scr_printf("+---------------------+\n\n");
    scr_printf("Trainer position: X=%d Z=%d\n", player_x, player_z);
    scr_printf("Controller: %s\n", connected ? "DualShock 2 detected" : "Waiting for controller");
    scr_printf("D-pad: move | R2: toggle walk/run | CIRCLE: interact / capture\n");
    scr_printf("L1: Party | L2: Ash/Pikachu bond | L3: Kanto Pokedex\n");
    scr_printf("SELECT: Later story (locked) | START: Pause | R1: Battle strategy\n");
    scr_printf("Achievements: Bond %s | Brock %s | Lucy %s\n",
               friendship_achievement ? "earned" : "locked",
               brock_achievement ? "earned" : "locked",
               lucy_achievement ? "earned" : "locked");
    scr_printf("Brock comedy memories: %d | Lucy bond chapter: %d/4\n", brock_comedy_count, lucy_relationship + 1);
    scr_printf("Friendship memory recorded: %s\n", friendship_memory ? "Yes" : "Not yet");
    scr_printf("Party (%d/6): ", party_count);
    for (x = 0; x < party_count; ++x)
        scr_printf("%s%s", x ? ", " : "", pokemon_name((int)party_species[x]));
    scr_printf("\nCapture capsules: %d\n", capture_balls);
    if (in_battle) {
        int active_species = (int)party_species[0];
        scr_printf("%s: %s (%d/%d HP)\n", trainer_battle ? "Trainer challenge" : "Wild encounter", pokemon_name(wild_species_id), wild_hp, pokemon_max_hp(wild_species_id));
        scr_printf("Active: %s (%d/%d HP)\n", pokemon_name(active_species), player_hp, pokemon_max_hp(active_species));
        scr_printf("SQUARE: %s | CROSS: %s | CIRCLE: capsule | L1: Potion/switch | TRIANGLE: flee\n",
                   pokemon_move_name(active_species, 0), pokemon_move_name(active_species, 1));
        scr_printf("D-pad: dodge | SELECT: choose strategy | R1: issue strategy command\\n");
    }
    scr_printf("Battle victories: %d | Safe retreats: %d\n", battle_victories, battle_escapes);
    scr_printf("Memory card: %s\n", save_available ? "Save loaded/written" : "No valid save yet");
    scr_printf("Follow the central path north and south to travel between areas.\n");
    scr_printf("Symbols: N Center, M Mart, G Gym, P plaza, H home, B trainer, b berries, T trees, g grass.\n");
    scr_printf("Movement: %s\n", sprinting ? "Fast" : "Walking");
    scr_printf("Village trust: %d | Neighbour helped: %s\n",
               village_trust, helped_villager ? "Yes" : "No");
    if (pending_choice)
        scr_printf("SQUARE: Help | TRIANGLE: Decline\n");
    if (nearby)
        scr_printf("Nearby: %s - press CIRCLE\n", nearby);
    else
        scr_printf("Nearby: village paths and scenery\n");
    scr_printf("\n%s\n", message);
    scr_printf("\nPrototype blockout, not final 3D graphics.\n");
}


static color_t logo_color(int r, int g, int b)
{
    color_t c;
    c.r = (u8)r; c.g = (u8)g; c.b = (u8)b; c.a = 0x80; c.q = 1.0f;
    return c;
}


static qword_t *scene_rect(qword_t *q, float x, float y, float w, float h,
                           int r, int g, int b)
{
    rect_t rect;
    rect.v0.x = x; rect.v0.y = y; rect.v0.z = 0;
    rect.v1.x = x + w; rect.v1.y = y + h; rect.v1.z = 0;
    rect.color = logo_color(r, g, b);
    return draw_rect_filled(q, 0, &rect);
}

/* Compact species portraits built from native GS rectangles. */
static qword_t *draw_species_portrait(qword_t *q, int x, int y, int species)
{
    int r = 110, g = 130, b = 150;
    q = scene_rect(q, x, y, 27, 27, 22, 34, 49);
    q = scene_rect(q, x + 1, y + 1, 25, 25, 48, 66, 82);

    switch (species) {
    case 1: /* Pikachu */
        q = scene_rect(q, x + 5, y + 2, 5, 10, 235, 196, 48);
        q = scene_rect(q, x + 17, y + 2, 5, 10, 235, 196, 48);
        q = scene_rect(q, x + 8, y + 8, 12, 13, 245, 205, 55);
        q = scene_rect(q, x + 4, y + 15, 4, 4, 225, 75, 70);
        q = scene_rect(q, x + 20, y + 15, 4, 4, 225, 75, 70);
        q = scene_rect(q, x + 10, y + 12, 2, 2, 35, 35, 42);
        q = scene_rect(q, x + 17, y + 12, 2, 2, 35, 35, 42);
        q = scene_rect(q, x + 13, y + 17, 3, 2, 95, 55, 45);
        q = scene_rect(q, x + 20, y + 20, 5, 3, 235, 196, 48);
        q = scene_rect(q, x + 23, y + 17, 3, 3, 55, 45, 40);
        break;
    case 2: /* Pidgey */
        q = scene_rect(q, x + 5, y + 7, 16, 15, 150, 128, 72);
        q = scene_rect(q, x + 8, y + 3, 10, 9, 178, 151, 88);
        q = scene_rect(q, x + 2, y + 12, 9, 7, 116, 93, 58);
        q = scene_rect(q, x + 18, y + 12, 6, 5, 190, 165, 105);
        q = scene_rect(q, x + 17, y + 7, 2, 2, 25, 30, 35);
        q = scene_rect(q, x + 20, y + 11, 5, 3, 225, 174, 55);
        q = scene_rect(q, x + 10, y + 22, 3, 3, 225, 174, 55);
        break;
    case 3: /* Rattata */
        q = scene_rect(q, x + 6, y + 9, 16, 13, 156, 94, 112);
        q = scene_rect(q, x + 6, y + 3, 6, 8, 175, 118, 132);
        q = scene_rect(q, x + 17, y + 3, 6, 8, 175, 118, 132);
        q = scene_rect(q, x + 9, y + 13, 2, 2, 25, 25, 32);
        q = scene_rect(q, x + 18, y + 13, 2, 2, 25, 25, 32);
        q = scene_rect(q, x + 13, y + 17, 4, 2, 238, 230, 210);
        q = scene_rect(q, x + 2, y + 21, 7, 2, 156, 94, 112);
        q = scene_rect(q, x + 1, y + 18, 3, 3, 205, 150, 165);
        break;
    case 4: /* Caterpie */
        q = scene_rect(q, x + 7, y + 11, 14, 12, 118, 184, 76);
        q = scene_rect(q, x + 9, y + 5, 10, 10, 145, 205, 90);
        q = scene_rect(q, x + 12, y + 1, 3, 6, 220, 75, 65);
        q = scene_rect(q, x + 8, y + 11, 3, 3, 235, 70, 65);
        q = scene_rect(q, x + 17, y + 11, 3, 3, 235, 70, 65);
        q = scene_rect(q, x + 11, y + 8, 2, 2, 25, 35, 30);
        q = scene_rect(q, x + 17, y + 8, 2, 2, 25, 35, 30);
        break;
    case 5: /* Weedle */
        q = scene_rect(q, x + 6, y + 12, 16, 10, 206, 170, 112);
        q = scene_rect(q, x + 9, y + 7, 10, 9, 222, 188, 130);
        q = scene_rect(q, x + 12, y + 1, 4, 8, 238, 226, 190);
        q = scene_rect(q, x + 10, y + 11, 2, 2, 35, 30, 28);
        q = scene_rect(q, x + 17, y + 11, 2, 2, 35, 30, 28);
        q = scene_rect(q, x + 3, y + 18, 5, 4, 190, 150, 100);
        break;
    case 6: /* Metapod */
        q = scene_rect(q, x + 8, y + 3, 12, 21, 74, 153, 81);
        q = scene_rect(q, x + 10, y + 6, 8, 15, 105, 181, 95);
        q = scene_rect(q, x + 11, y + 11, 2, 2, 25, 35, 25);
        q = scene_rect(q, x + 15, y + 11, 2, 2, 25, 35, 25);
        q = scene_rect(q, x + 8, y + 3, 12, 2, 140, 196, 112);
        break;
    case 7: /* Kakuna */
        q = scene_rect(q, x + 8, y + 3, 12, 21, 222, 177, 75);
        q = scene_rect(q, x + 10, y + 6, 8, 15, 241, 198, 91);
        q = scene_rect(q, x + 10, y + 11, 3, 2, 35, 35, 30);
        q = scene_rect(q, x + 15, y + 11, 3, 2, 35, 35, 30);
        q = scene_rect(q, x + 11, y + 18, 6, 2, 180, 130, 55);
        break;
    default:
        r = 120; g = 145; b = 165;
        q = scene_rect(q, x + 6, y + 6, 15, 15, r, g, b);
        q = scene_rect(q, x + 10, y + 11, 2, 2, 25, 35, 45);
        q = scene_rect(q, x + 16, y + 11, 2, 2, 25, 35, 45);
        break;
    }
    return q;
}

/* Aurora Classic battle presentation: a calm, readable 2D battle stage. */
/* Diagnostic-safe battle renderer: use the PS2 debug text console only.
   This deliberately avoids allocating a second framebuffer or submitting GIF DMA
   while we isolate the battle transition on real hardware/emulators. */
static void draw_classic_battle(int player_species, int player_hp,
                                int wild_species, int wild_hp,
                                int menu_selection)
{
    int player_max = pokemon_max_hp(player_species);
    int wild_max = pokemon_max_hp(wild_species);
    scr_clear();
    scr_printf("ASH: INFINITE JOURNEY - BATTLE TEST\n");
    scr_printf("====================================\n\n");
    scr_printf("A wild %s appeared!\n", pokemon_name(wild_species));
    scr_printf("Opponent HP: %d / %d\n\n", wild_hp, wild_max);
    scr_printf("Your %s\n", pokemon_name(player_species));
    scr_printf("Partner HP: %d / %d\n\n", player_hp, player_max);
    scr_printf("%s FIGHT\n", menu_selection == 0 ? ">" : " ");
    scr_printf("%s POKEMON\n", menu_selection == 1 ? ">" : " ");
    scr_printf("%s BAG\n", menu_selection == 2 ? ">" : " ");
    scr_printf("%s RUN\n\n", menu_selection == 3 ? ">" : " ");
    scr_printf("D-PAD UP/DOWN: choose\n");
    scr_printf("SQUARE or CROSS: attack\n");
    scr_printf("L1: switch Pokemon / use potion\n");
    scr_printf("CIRCLE: capture capsule\n");
    scr_printf("TRIANGLE: flee when RUN is selected\n");
    scr_printf("\nDIAGNOSTIC MODE: graphics DMA bypassed.\n");
}

static unsigned int scene_glyph(char c)
{
    switch (c) {
    case 'A': return (2<<12)|(5<<9)|(7<<6)|(5<<3)|5;
    case 'B': return (6<<12)|(5<<9)|(6<<6)|(5<<3)|6;
    case 'C': return (3<<12)|(4<<9)|(4<<6)|(4<<3)|3;
    case 'D': return (6<<12)|(5<<9)|(5<<6)|(5<<3)|6;
    case 'E': return (7<<12)|(4<<9)|(6<<6)|(4<<3)|7;
    case 'F': return (7<<12)|(4<<9)|(6<<6)|(4<<3)|4;
    case 'G': return (3<<12)|(4<<9)|(5<<6)|(5<<3)|3;
    case 'H': return (5<<12)|(5<<9)|(7<<6)|(5<<3)|5;
    case 'I': return (7<<12)|(2<<9)|(2<<6)|(2<<3)|7;
    case 'J': return (1<<12)|(1<<9)|(1<<6)|(5<<3)|2;
    case 'K': return (5<<12)|(5<<9)|(6<<6)|(5<<3)|5;
    case 'L': return (4<<12)|(4<<9)|(4<<6)|(4<<3)|7;
    case 'M': return (5<<12)|(7<<9)|(7<<6)|(5<<3)|5;
    case 'N': return (5<<12)|(7<<9)|(7<<6)|(7<<3)|5;
    case 'O': return (2<<12)|(5<<9)|(5<<6)|(5<<3)|2;
    case 'P': return (6<<12)|(5<<9)|(6<<6)|(4<<3)|4;
    case 'Q': return (2<<12)|(5<<9)|(5<<6)|(7<<3)|3;
    case 'R': return (6<<12)|(5<<9)|(6<<6)|(5<<3)|5;
    case 'S': return (3<<12)|(4<<9)|(2<<6)|(1<<3)|6;
    case 'T': return (7<<12)|(2<<9)|(2<<6)|(2<<3)|2;
    case 'U': return (5<<12)|(5<<9)|(5<<6)|(5<<3)|7;
    case 'V': return (5<<12)|(5<<9)|(5<<6)|(5<<3)|2;
    case 'W': return (5<<12)|(5<<9)|(7<<6)|(7<<3)|5;
    case 'X': return (5<<12)|(5<<9)|(2<<6)|(5<<3)|5;
    case 'Y': return (5<<12)|(5<<9)|(2<<6)|(2<<3)|2;
    case 'Z': return (7<<12)|(1<<9)|(2<<6)|(4<<3)|7;
    case '0': return (7<<12)|(5<<9)|(5<<6)|(5<<3)|7;
    case '1': return (2<<12)|(6<<9)|(2<<6)|(2<<3)|7;
    case '2': return (6<<12)|(1<<9)|(2<<6)|(4<<3)|7;
    case '3': return (6<<12)|(1<<9)|(3<<6)|(1<<3)|6;
    case '4': return (5<<12)|(5<<9)|(7<<6)|(1<<3)|1;
    case '5': return (7<<12)|(4<<9)|(6<<6)|(1<<3)|6;
    case '6': return (3<<12)|(4<<9)|(7<<6)|(5<<3)|7;
    case '7': return (7<<12)|(1<<9)|(2<<6)|(2<<3)|2;
    case '8': return (7<<12)|(5<<9)|(7<<6)|(5<<3)|7;
    case '9': return (7<<12)|(5<<9)|(7<<6)|(1<<3)|6;
    case ':': return (0<<12)|(2<<9)|(0<<6)|(2<<3)|0;
    case '/': return (1<<12)|(1<<9)|(2<<6)|(4<<3)|4;
    case '?': return (6<<12)|(1<<9)|(2<<6)|(0<<3)|2;
    case '!': return (2<<12)|(2<<9)|(2<<6)|(0<<3)|2;
    case '-': return (0<<12)|(0<<9)|(7<<6)|(0<<3)|0;
    case '.': return (0<<12)|(0<<9)|(0<<6)|(0<<3)|2;
    case ',': return (0<<12)|(0<<9)|(0<<6)|(2<<3)|4;
    case '\'': return (2<<12)|(2<<9)|(0<<6)|(0<<3)|0;
    default: return 0;
    }
}

static qword_t *scene_text(qword_t *q, int x, int y, const char *text,
                           int scale, int r, int g, int b)
{
    int n;
    for (n = 0; text[n] && n < 58; ++n) {
        char ch = text[n];
        unsigned int glyph;
        int row, col;
        if (ch >= 'a' && ch <= 'z') ch = (char)(ch - 'a' + 'A');
        glyph = scene_glyph(ch);
        for (row = 0; row < 5; ++row) {
            int run = -1;
            unsigned int bits = (glyph >> ((4 - row) * 3)) & 7u;
            for (col = 0; col <= 3; ++col) {
                int on = col < 3 && (bits & (4u >> col));
                if (on && run < 0) run = col;
                if ((!on || col == 3) && run >= 0) {
                    q = scene_rect(q, x + n * 8 + run * scale,
                                   y + row * scale, (col - run) * scale,
                                   scale, r, g, b);
                    run = -1;
                }
            }
        }
    }
    return q;
}

static qword_t *scene_wrapped_text(qword_t *q, int x, int y, const char *text,
                                   int scale, int r, int g, int b, int reveal_chars)
{
    char line[59];
    int pos = 0;
    int row;
    if (!text) return q;
    for (row = 0; row < 2 && text[pos] && reveal_chars > 0; ++row) {
        int count = 0;
        int last_space = -1;
        while (text[pos + count] && count < 54 && count < reveal_chars) {
            line[count] = text[pos + count];
            if (line[count] == ' ') last_space = count;
            ++count;
        }
        if (text[pos + count] && last_space > 0) count = last_space;
        line[count] = '\0';
        q = scene_text(q, x, y + row * 14, line, scale, r, g, b);
        pos += count;
        reveal_chars -= count;
        while (text[pos] == ' ') { ++pos; --reveal_chars; }
    }
    return q;
}

/* Battle presentation state: visual-only effects, independent of battle rules. */
static int battle_anim_kind = 0; /* 1 = electric attack, 2 = physical lunge */
static int battle_anim_tick = 0;
static float battle_display_wild_hp = -1.0f;
static float battle_display_player_hp = -1.0f;
static int building_interior = 0; /* 0 outside, 1 home, 2 Pokemon Center, 3 Mart */
static int interior_x = 8, interior_z = 7;
/* PP belongs to each party member and follows it when the party is reordered. */

static void draw_world_graphics(int region, int player_x, int player_z,
                                int connected, int sprinting, int in_battle,
                                int player_hp, int wild_hp, int wild_species_id,
                                int party_count, int conversation_open, int conversation_selection, int conversation_target,
                                const char *conversation_message,
                                const unsigned int party_species[PARTY_CAPACITY],
                                const unsigned int party_individual_id[PARTY_CAPACITY],
                                const unsigned int pokemon_bond[PARTY_CAPACITY],
                                const unsigned int pokemon_memory[PARTY_CAPACITY],
                                int pause_open, int dex_open, int dex_selection,
                                unsigned int dex_seen, unsigned int dex_caught,
                                int party_open, int party_selection, int capture_balls)
{
    static framebuffer_t frame;
    static zbuffer_t z;
    static packet_t *packet = NULL;
    static int initialized = 0;
    static int animation_tick = 0;
    static int follow_initialized = 0;
    static int follow_region = -1;
    static int previous_player_x = -1, previous_player_z = -1;
    static int follow_dir_x = -1, follow_dir_z = 0;
    static float follower_world_x = 0.0f, follower_world_z = 0.0f;
    qword_t *q;
    int cam_x, cam_z, tx, tz, sx, sy, bob;
    int partner_species, partner_style, partner_gap, partner_x, partner_y, partner_bob;
    int move_dx, move_dz;
    float follow_distance, target_follow_x, target_follow_z;
    int partner_r = 244, partner_g = 207, partner_b = 54;
    int partner_nearby = 0;
    int player_lunge = 0, wild_recoil = 0, player_recoil = 0;
    if (battle_display_wild_hp < 0.0f) battle_display_wild_hp = (float)wild_hp;
    if (battle_display_player_hp < 0.0f) battle_display_player_hp = (float)player_hp;
    if (battle_display_wild_hp < (float)wild_hp) battle_display_wild_hp += 0.65f;
    if (battle_display_wild_hp > (float)wild_hp) battle_display_wild_hp -= 0.65f;
    if (battle_display_player_hp < (float)player_hp) battle_display_player_hp += 0.65f;
    if (battle_display_player_hp > (float)player_hp) battle_display_player_hp -= 0.65f;
    if (battle_anim_tick > 0) {
        int phase = battle_anim_tick;
        if (battle_anim_kind == 2 && phase > 12) player_lunge = (30 - phase) * 3;
        if (battle_anim_kind == 2 && phase <= 12) wild_recoil = (13 - phase) * 3;
        if (battle_anim_kind == 3 && phase > 10) player_recoil = (phase - 10) * 2;
        battle_anim_tick--;
        if (battle_anim_tick == 0) battle_anim_kind = 0;
    }
    int season = world_season();
    /* GBA-style map grid: 16x16 logical tiles rendered at 2x for the PS2. */
    const int gba_logical_tile = 16;
    const int gba_scale = 2;
    const int tile = gba_logical_tile * gba_scale;
    const int view_cols = 16;
    const int view_rows = 11;
    const int water_phase = (animation_tick / 8) & 7;

    if (!initialized) {
        frame.width = 512;
        frame.height = 448;
        frame.mask = 0;
        frame.psm = GS_PSM_32;
        frame.address = graph_vram_allocate(frame.width, frame.height,
                                            frame.psm, GRAPH_ALIGN_PAGE);
        if (frame.address < 0) {
            scr_clear();
            scr_printf("GRAPHICS INITIALIZATION FAILED\n");
            scr_printf("Returning to the safe text display.\n");
            return;
        }
        z.enable = 0;
        z.address = 0;
        z.mask = 0;
        z.zsm = 0;
        /* Larger frame packet: world plus dialogue/menu overlays must fit in one frame. */
        packet = packet_init(8192, PACKET_NORMAL);
        if (!packet) {
            scr_clear();
            scr_printf("GRAPHICS PACKET ALLOCATION FAILED\n");
            return;
        }
        dma_channel_initialize(DMA_CHANNEL_GIF, NULL, 0);
        dma_channel_fast_waits(DMA_CHANNEL_GIF);
        graph_initialize(frame.address, frame.width, frame.height,
                         frame.psm, 0, 0);
        initialized = 1;
    }

    animation_tick++;
    bob = (animation_tick / 18) % 2;
    cam_x = clamp(player_x - view_cols / 2, 0, MAP_WIDTH - view_cols);
    cam_z = clamp(player_z - view_rows / 2, 0, MAP_HEIGHT - view_rows);

    q = packet->data;
    q = draw_setup_environment(q, 0, &frame, &z);
    q = draw_clear(q, 0, 0, 0, 512, 448, 77, 151, 76);

    /* Full-screen scrolling Kanto blockout: each map tile is now 32 pixels. */
    for (tz = 0; tz < view_rows; ++tz) {
        for (tx = 0; tx < view_cols; ++tx) {
            char t = world_tile(region, cam_x + tx, cam_z + tz);
            sx = tx * tile;
            sy = tz * tile;
            if (t == 'g') {
                if (season == 0)
                    q = scene_rect(q, sx, sy, tile, tile, 61, 151, 66);
                else if (season == 1)
                    q = scene_rect(q, sx, sy, tile, tile, 43, 143, 54);
                else if (season == 2)
                    q = scene_rect(q, sx, sy, tile, tile, 126, 139, 57);
                else
                    q = scene_rect(q, sx, sy, tile, tile, 133, 157, 151);
                /* Sparse seasonal ground details stay inside grass tiles. */
                if (((cam_x + tx * 3 + cam_z + tz * 5) % 7) == 0) {
                    if (season == 0) {
                        q = scene_rect(q, sx + 7, sy + 9, 3, 3, 238, 166, 194);
                        q = scene_rect(q, sx + 22, sy + 22, 3, 3, 246, 205, 219);
                    } else if (season == 2) {
                        q = scene_rect(q, sx + 8, sy + 23, 6, 3, 176, 111, 42);
                        q = scene_rect(q, sx + 21, sy + 8, 4, 3, 205, 151, 55);
                    } else if (season == 3) {
                        q = scene_rect(q, sx + 5, sy + 6, 8, 3, 218, 230, 232);
                        q = scene_rect(q, sx + 20, sy + 22, 7, 3, 226, 235, 236);
                    } else {
                        q = scene_rect(q, sx + 6, sy + 20, 3, 2, 102, 177, 77);
                    }
                }
            } else if (t == '~')
                q = scene_rect(q, sx, sy, tile, tile, 48, 137, 194);
            else if (t == 'T')
                q = scene_rect(q, sx, sy, tile, tile, 35, 112, 49);
            else
                q = scene_rect(q, sx, sy, tile, tile, 93, 166, 83);

            /*
             * GBA-style tile pass. The world is authored on a 16x16 logical
             * grid and enlarged 2x with crisp edges. Small palette-limited
             * pixel clusters provide texture without blurring the art.
             */
            {
                int wx = cam_x + tx;
                int wz = cam_z + tz;
                if (t == '~') {
                    int ripple_x = 3 + ((wx * 5 + water_phase * 3) % 20);
                    int ripple_y = 8 + ((wz + water_phase) % 3) * 5;
                    q = scene_rect(q, sx + ripple_x, sy + ripple_y, 8, 2, 105, 190, 220);
                    q = scene_rect(q, sx + ((ripple_x + 13) % 25), sy + ((ripple_y + 9) % 22), 5, 2, 77, 166, 211);
                    q = scene_rect(q, sx + 4, sy + 27, 5, 2, 39, 118, 174);
                } else if (t == 'g' || t == 'f' || t == 'b') {
                    int sway = ((animation_tick / 8) + wx + wz) & 1;
                    q = scene_rect(q, sx + 5 + sway, sy + 6, 2, 4, 70, 139, 62);
                    q = scene_rect(q, sx + 23 - sway, sy + 23, 2, 4, 70, 139, 62);
                    if (((wx * 7 + wz * 3) & 3) == 0)
                        q = scene_rect(q, sx + 14, sy + 27, 3, 2, 171, 198, 106);
                } else if (t != 'T' && t != 'Y' && t != 'C' && t != 'P' &&
                           t != 'N' && t != 'M' && t != 'G' && t != 'H' &&
                           t != 'B' && t != 'I') {
                    q = scene_rect(q, sx + 4, sy + 5, 2, 2, 111, 178, 91);
                    q = scene_rect(q, sx + 25, sy + 20, 2, 2, 111, 178, 91);
                }
            }

            /* The central Kanto road and village paths. */
            if ((cam_x + tx >= 8 && cam_x + tx <= 12) ||
                (region == REGION_PALLET && cam_z + tz == 5) ||
                (region == REGION_VIRIDIAN && cam_z + tz == 5))
                q = scene_rect(q, sx + 5, sy + 5, tile - 10, tile - 10,
                               190, 174, 126);

            if (t == 'T') {
                /* Layered tree canopy, trunk and a small sunlit highlight. */
                q = scene_rect(q, sx + 10, sy + 19, 12, 13, 105, 70, 42);
                if (season == 0) {
                    q = scene_rect(q, sx + 3, sy + 8, 26, 19, 24, 91, 43);
                    q = scene_rect(q, sx + 1, sy + 4, 30, 18, 36, 119, 52);
                    q = scene_rect(q, sx + 7, sy + 1, 18, 8, 53, 145, 66);
                    q = scene_rect(q, sx + 22, sy + 7, 4, 4, 239, 166, 194);
                } else if (season == 1) {
                    q = scene_rect(q, sx + 3, sy + 8, 26, 19, 18, 78, 37);
                    q = scene_rect(q, sx + 1, sy + 4, 30, 18, 25, 103, 46);
                    q = scene_rect(q, sx + 7, sy + 1, 18, 8, 42, 132, 57);
                } else if (season == 2) {
                    q = scene_rect(q, sx + 3, sy + 8, 26, 19, 111, 65, 30);
                    q = scene_rect(q, sx + 1, sy + 4, 30, 18, 157, 91, 35);
                    q = scene_rect(q, sx + 7, sy + 1, 18, 8, 188, 119, 48);
                    q = scene_rect(q, sx + 5, sy + 7, 5, 4, 218, 165, 63);
                } else {
                    q = scene_rect(q, sx + 3, sy + 8, 26, 19, 65, 91, 92);
                    q = scene_rect(q, sx + 1, sy + 4, 30, 18, 91, 119, 119);
                    q = scene_rect(q, sx + 7, sy + 1, 18, 8, 125, 151, 151);
                    q = scene_rect(q, sx + 3, sy + 3, 26, 4, 218, 231, 234);
                }
                q = scene_rect(q, sx + 8, sy + 6, 5, 4,
                               season == 2 ? 214 : (season == 3 ? 185 : 74),
                               season == 2 ? 151 : (season == 3 ? 204 : 158),
                               season == 2 ? 55 : (season == 3 ? 207 : 73));
                /* A tiny alternating canopy glint gives the treetops a wind-swept feel. */
                if (((animation_tick / 14) + cam_x + tx + cam_z + tz) % 2 == 0)
                    q = scene_rect(q, sx + 19, sy + 5, 5, 3, 87, 174, 84);
                else
                    q = scene_rect(q, sx + 5, sy + 10, 4, 3, 65, 148, 72);
            } else if (t == 'Y') {
                /* Fruit tree: layered canopy, sturdy trunk and visible berry clusters. */
                q = scene_rect(q, sx + 13, sy + 18, 7, 14, 105, 67, 39);
                q = scene_rect(q, sx + 5, sy + 8, 22, 17, 24, 91, 43);
                q = scene_rect(q, sx + 2, sy + 5, 28, 17, 36, 119, 52);
                q = scene_rect(q, sx + 8, sy + 1, 16, 9, 53, 145, 66);
                q = scene_rect(q, sx + 8, sy + 8, 5, 4, 83, 166, 82);
                q = scene_rect(q, sx + 19, sy + 5, 5, 4, 87, 174, 84);
                /* Fruit colour varies by tree, hinting at several berry varieties. */
                q = scene_rect(q, sx + 7, sy + 14, 4, 4,
                    ((cam_x + tx * 3 + cam_z + tz) % 3 == 0) ? 205 :
                    (((cam_x + tx * 3 + cam_z + tz) % 3 == 1) ? 238 : 82),
                    ((cam_x + tx * 3 + cam_z + tz) % 3 == 0) ? 45 :
                    (((cam_x + tx * 3 + cam_z + tz) % 3 == 1) ? 178 : 112),
                    ((cam_x + tx * 3 + cam_z + tz) % 3 == 0) ? 61 :
                    (((cam_x + tx * 3 + cam_z + tz) % 3 == 1) ? 65 : 190));
                q = scene_rect(q, sx + 21, sy + 13, 4, 4,
                    ((cam_x + tx * 3 + cam_z + tz) % 3 == 0) ? 205 :
                    (((cam_x + tx * 3 + cam_z + tz) % 3 == 1) ? 238 : 82),
                    ((cam_x + tx * 3 + cam_z + tz) % 3 == 0) ? 45 :
                    (((cam_x + tx * 3 + cam_z + tz) % 3 == 1) ? 178 : 112),
                    ((cam_x + tx * 3 + cam_z + tz) % 3 == 0) ? 61 :
                    (((cam_x + tx * 3 + cam_z + tz) % 3 == 1) ? 65 : 190));
                q = scene_rect(q, sx + 15, sy + 19, 4, 4,
                    ((cam_x + tx * 3 + cam_z + tz) % 3 == 0) ? 225 :
                    (((cam_x + tx * 3 + cam_z + tz) % 3 == 1) ? 250 : 104),
                    ((cam_x + tx * 3 + cam_z + tz) % 3 == 0) ? 58 :
                    (((cam_x + tx * 3 + cam_z + tz) % 3 == 1) ? 192 : 132),
                    ((cam_x + tx * 3 + cam_z + tz) % 3 == 0) ? 70 :
                    (((cam_x + tx * 3 + cam_z + tz) % 3 == 1) ? 78 : 210));
                q = scene_rect(q, sx + 8, sy + 18, 3, 3, 244, 105, 115);
                q = scene_rect(q, sx + 22, sy + 17, 3, 3, 244, 105, 115);
            } else if (t == 'f') {
                /* A compact four-colour flower patch with stems and leafy bases. */
                q = scene_rect(q, sx + 7, sy + 20, 3, 8, 48, 111, 48);
                q = scene_rect(q, sx + 21, sy + 18, 3, 10, 48, 111, 48);
                q = scene_rect(q, sx + 4, sy + 26, 9, 3, 56, 133, 58);
                q = scene_rect(q, sx + 18, sy + 25, 10, 3, 56, 133, 58);
                q = scene_rect(q, sx + 5, sy + 14, 7, 5,
                    season == 3 ? 232 : 238, season == 3 ? 238 : 154, 190);
                q = scene_rect(q, sx + 19, sy + 12, 7, 5,
                    season == 3 ? 220 : 246, season == 3 ? 232 : 208, 95);
                q = scene_rect(q, sx + 12, sy + 22, 5, 4, 115, 174, 220);
                q = scene_rect(q, sx + 7, sy + 15, 3, 3, 248, 225, 150);
                q = scene_rect(q, sx + 21, sy + 13, 3, 3, 255, 242, 170);
            } else if (t == 'I') {
                /* Wooden trail sign with a bright direction board. */
                q = scene_rect(q, sx + 14, sy + 16, 4, 15, 105, 70, 42);
                q = scene_rect(q, sx + 4, sy + 6, 24, 13, 121, 78, 39);
                q = scene_rect(q, sx + 6, sy + 8, 20, 9, 218, 190, 132);
                q = scene_rect(q, sx + 9, sy + 10, 14, 2, 83, 104, 64);
            } else if (t == 'C' || t == 'P' || t == 'N' ||
                       t == 'M' || t == 'G' || t == 'H' || t == 'B') {
                int rr = (t == 'N') ? 205 : ((t == 'C') ? 150 : 175);
                int gg = (t == 'N') ? 75 : ((t == 'C') ? 65 : 92);
                int bb = (t == 'N') ? 85 : ((t == 'C') ? 68 : 73);
                /* Foundation, walls, roof fascia and a brighter roof ridge. */
                q = scene_rect(q, sx + 2, sy + 27, 28, 5, 94, 82, 61);
                q = scene_rect(q, sx + 3, sy + 10, 26, 20, 222, 202, 163);
                q = scene_rect(q, sx + 1, sy + 5, 30, 10, rr, gg, bb);
                q = scene_rect(q, sx + 5, sy + 3, 22, 3,
                               rr > 180 ? 232 : rr + 35,
                               gg > 180 ? 150 : gg + 35,
                               bb > 180 ? 150 : bb + 35);
                /* Front windows and a visible entrance. */
                q = scene_rect(q, sx + 5, sy + 15, 6, 6, 100, 190, 211);
                q = scene_rect(q, sx + 21, sy + 15, 6, 6, 100, 190, 211);
                q = scene_rect(q, sx + 13, sy + 21, 7, 9, 92, 62, 43);
                q = scene_rect(q, sx + 14, sy + 24, 2, 2, 231, 194, 93);
                /* Eaves, roof tiles, timber trim and flower boxes add depth. */
                q = scene_rect(q, sx + 2, sy + 14, 28, 2, 115, 55, 45);
                q = scene_rect(q, sx + 4, sy + 7, 5, 2, rr > 180 ? 248 : rr + 48, gg + 22, bb + 18);
                q = scene_rect(q, sx + 13, sy + 7, 5, 2, rr > 180 ? 248 : rr + 48, gg + 22, bb + 18);
                q = scene_rect(q, sx + 22, sy + 7, 5, 2, rr > 180 ? 248 : rr + 48, gg + 22, bb + 18);
                q = scene_rect(q, sx + 4, sy + 22, 8, 2, 90, 65, 45);
                q = scene_rect(q, sx + 20, sy + 22, 8, 2, 90, 65, 45);
                q = scene_rect(q, sx + 6, sy + 21, 4, 2, 230, 100, 120);
                q = scene_rect(q, sx + 22, sy + 21, 4, 2, 230, 100, 120);

                /* Sharper handheld-era pixel-art treatment for town buildings:
                 * dark one-pixel-style silhouette, stepped roof highlights,
                 * chunky brick courses and high-contrast window panes. */
                q = scene_rect(q, sx + 1, sy + 4, 30, 2, 65, 43, 43);
                q = scene_rect(q, sx + 1, sy + 4, 2, 12, 65, 43, 43);
                q = scene_rect(q, sx + 29, sy + 4, 2, 12, 65, 43, 43);
                q = scene_rect(q, sx + 4, sy + 9, 24, 2,
                               rr > 180 ? 196 : rr - 18,
                               gg > 180 ? 112 : gg - 18,
                               bb > 180 ? 112 : bb - 18);
                q = scene_rect(q, sx + 7, sy + 11, 3, 2,
                               rr > 180 ? 245 : rr + 22,
                               gg > 180 ? 160 : gg + 22,
                               bb > 180 ? 150 : bb + 22);
                q = scene_rect(q, sx + 16, sy + 11, 3, 2,
                               rr > 180 ? 245 : rr + 22,
                               gg > 180 ? 160 : gg + 22,
                               bb > 180 ? 150 : bb + 22);
                /* Wall shadow and stepped brick pixels. */
                q = scene_rect(q, sx + 3, sy + 28, 26, 2, 169, 145, 116);
                q = scene_rect(q, sx + 4, sy + 18, 2, 2, 185, 164, 133);
                q = scene_rect(q, sx + 25, sy + 25, 2, 2, 185, 164, 133);
                /* Window crossbars give the glass a crisp 4-colour sprite look. */
                q = scene_rect(q, sx + 7, sy + 15, 2, 6, 57, 112, 144);
                q = scene_rect(q, sx + 5, sy + 17, 6, 2, 57, 112, 144);
                q = scene_rect(q, sx + 23, sy + 15, 2, 6, 57, 112, 144);
                q = scene_rect(q, sx + 21, sy + 17, 6, 2, 57, 112, 144);
            } else if (t == 'g') {
                int wx = cam_x + tx;
                int wz = cam_z + tz;
                /* Grass tufts and occasional tiny wild-Pokemon silhouettes. */
                if ((wx * 7 + wz * 11) % 9 == 0) {
                    int sway = ((animation_tick / 9) + wx + wz) % 2;
                    q = scene_rect(q, sx + 7 + sway, sy + 9, 2, 5, 91, 173, 82);
                    q = scene_rect(q, sx + 12 - sway, sy + 13, 2, 4, 91, 173, 82);
                }
                /* Occasional moving pollen glints make forest clearings feel less static. */
                if (region == REGION_FOREST &&
                    ((wx * 13 + wz * 7 + animation_tick / 5) % 41 == 0))
                    q = scene_rect(q, sx + 22, sy + 7, 2, 2, 245, 226, 139);
            }
            if (t == 'b') {
                /* Berry bush: dark leaves with bright fruit clusters. */
                q = scene_rect(q, sx + 5, sy + 16, 22, 12, 34, 91, 45);
                q = scene_rect(q, sx + 8, sy + 8, 17, 13, 48, 119, 55);
                q = scene_rect(q, sx + 11, sy + 4, 5, 8, 66, 145, 69);
                q = scene_rect(q, sx + 9, sy + 13, 4, 4, 194, 49, 57);
                q = scene_rect(q, sx + 20, sy + 10, 4, 4, 194, 49, 57);
                q = scene_rect(q, sx + 17, sy + 20, 4, 4, 194, 49, 57);
            }
            if (t == 'B') {
                /* Route trainer standing beside the path, visibly separate from buildings. */
                q = scene_rect(q, sx + 10, sy + 26, 13, 3, 48, 85, 48);
                q = scene_rect(q, sx + 12, sy + 4, 10, 4, 65, 48, 35);
                q = scene_rect(q, sx + 11, sy + 8, 12, 8, 224, 174, 128);
                q = scene_rect(q, sx + 8, sy + 16, 18, 9, 73, 126, 176);
                q = scene_rect(q, sx + 7, sy + 17, 4, 8, 224, 174, 128);
                q = scene_rect(q, sx + 23, sy + 17, 4, 8, 224, 174, 128);
                q = scene_rect(q, sx + 10, sy + 24, 6, 6, 48, 49, 58);
                q = scene_rect(q, sx + 19, sy + 24, 6, 6, 48, 49, 58);
            }
        }
    }

    /* Draw every roaming wild Pokemon at the same world tile used by collision. */
    if (!in_battle) {
        int actor;
        for (actor = 0; actor < WILD_ACTORS_PER_REGION; ++actor) {
            int wx, wz, species;
            if (wild_actor_position_at(region, actor, &wx, &wz, &species)) {
                int rx = wx - cam_x, rz = wz - cam_z;
                int gaze_x = 0, gaze_z = 0;
                if (lead_partner_world_valid && lead_partner_world_region == region &&
                    (lead_partner_world_x - (float)wx) * (lead_partner_world_x - (float)wx) +
                    (lead_partner_world_z - (float)wz) * (lead_partner_world_z - (float)wz) <= 16.0f) {
                    if (lead_partner_world_x > (float)wx + 0.2f) gaze_x = 2;
                    else if (lead_partner_world_x < (float)wx - 0.2f) gaze_x = -2;
                    if (lead_partner_world_z > (float)wz + 0.2f) gaze_z = 1;
                    else if (lead_partner_world_z < (float)wz - 0.2f) gaze_z = -1;
                }
                if (rx >= 0 && rx < view_cols && rz >= 0 && rz < view_rows) {
                    int px = rx * tile, py = rz * tile;
                    int bob = (int)((npc_clock / 18u + (unsigned int)(actor * 2)) % 3u);
                    int body_r = 172, body_g = 154, body_b = 88;
                    if (species == 1) { body_r = 235; body_g = 196; body_b = 48; }
                    else if (species == 2) { body_r = 150; body_g = 128; body_b = 72; }
                    else if (species == 3) { body_r = 156; body_g = 94; body_b = 112; }
                    else if (species == 4) { body_r = 118; body_g = 184; body_b = 76; }
                    else if (species == 5) { body_r = 206; body_g = 170; body_b = 112; }
                    else if (species == 6) { body_r = 74; body_g = 153; body_b = 81; }
                    else if (species == 7) { body_r = 222; body_g = 177; body_b = 75; }
                    q = scene_rect(q, px + 7, py + 28, 19, 3, 48, 85, 48);
                    q = scene_rect(q, px + 9, py + 15 - bob, 16, 13, body_r, body_g, body_b);
                    q = scene_rect(q, px + 11, py + 8 - bob, 12, 10, body_r, body_g, body_b);
                    q = scene_rect(q, px + 8, py + 4 - bob, 5, 9, body_r, body_g, body_b);
                    q = scene_rect(q, px + 21, py + 4 - bob, 5, 9, body_r, body_g, body_b);
                    /* Nearby wild residents visibly look toward Ash's follower. */
                    q = scene_rect(q, px + 13 + gaze_x, py + 11 - bob + gaze_z, 2, 2, 30, 35, 40);
                    q = scene_rect(q, px + 20 + gaze_x, py + 11 - bob + gaze_z, 2, 2, 30, 35, 40);
                    /* Small species cues make idle poses feel less uniform. */
                    if (species == 2) {
                        int wing = (npc_clock / 12u + (unsigned int)actor) % 2u ? 2 : 0;
                        q = scene_rect(q, px + 3, py + 16 - bob, 8, 4 + wing, 190, 158, 91);
                        q = scene_rect(q, px + 23, py + 16 - bob, 8, 4 + wing, 190, 158, 91);
                    } else if (species == 3) {
                        int tail_twitch = (npc_clock / 9u + (unsigned int)actor) % 2u;
                        q = scene_rect(q, px + 24, py + 22 - bob, 6, 2, 112, 72, 94);
                        q = scene_rect(q, px + 28, py + 19 - bob - tail_twitch, 3, 3, 112, 72, 94);
                    } else if (species == 4) {
                        int antenna_sway = (npc_clock / 15u + (unsigned int)actor) % 2u;
                        q = scene_rect(q, px + 12 - antenna_sway, py + 1 - bob, 2, 5, 220, 190, 120);
                        q = scene_rect(q, px + 20 + antenna_sway, py + 1 - bob, 2, 5, 220, 190, 120);
                    } else if (species == 5) {
                        int horn_glint = (npc_clock / 20u + (unsigned int)actor) % 2u;
                        q = scene_rect(q, px + 15, py + 1 - bob, 4, 6, 210, 72, 66);
                        if (horn_glint)
                            q = scene_rect(q, px + 16, py + 1 - bob, 2, 2, 245, 170, 145);
                    } else if (species == 6 || species == 7) {
                        int shell_pulse = (npc_clock / 30u + (unsigned int)actor) % 2u;
                        q = scene_rect(q, px + 13, py + 18 - bob, 8, 2, 235, 220, 155);
                        if (shell_pulse)
                            q = scene_rect(q, px + 14, py + 12 - bob, 6, 2,
                                           species == 6 ? 104 : 246,
                                           species == 6 ? 180 : 204,
                                           species == 6 ? 119 : 112);
                    }
                    if (species == 4)
                        q = scene_rect(q, px + 14, py + 25, 7, 3, 214, 201, 131);
                    else if (species == 5)
                        q = scene_rect(q, px + 15, py + 22, 5, 8, 205, 70, 69);
                    else if (species == 6)
                        q = scene_rect(q, px + 10, py + 16, 14, 3, 130, 194, 111);
                    else if (species == 7)
                        q = scene_rect(q, px + 10, py + 16, 14, 3, 245, 213, 126);
                    if (species == 1) {
                        int tail_flick = (npc_clock / 10u + (unsigned int)actor) % 2u;
                        q = scene_rect(q, px + 5, py + 15, 5, 4, 244, 207, 54);
                        q = scene_rect(q, px + 25, py + 15, 5, 4, 244, 207, 54);
                        /* Pikachu's zig-zag tail flickers with its curious idle rhythm. */
                        q = scene_rect(q, px + 25, py + 20 - bob, 5, 3, 190, 153, 42);
                        q = scene_rect(q, px + 28, py + 16 - bob - tail_flick, 3, 5, 235, 196, 48);
                        if ((npc_clock / 45u + (unsigned int)actor) % 7u == 0u)
                            q = scene_rect(q, px + 4, py + 7 - bob, 3, 3, 250, 226, 120);
                    }
                    /* Extra highlights, outlines and markings give each species a
                       more sculpted silhouette without expensive 3D meshes. */
                    q = scene_rect(q, px + 10, py + 9 - bob, 3, 2, 255, 235, 185);
                    q = scene_rect(q, px + 14 + gaze_x, py + 12 - bob + gaze_z, 1, 1, 245, 245, 235);
                    q = scene_rect(q, px + 21 + gaze_x, py + 12 - bob + gaze_z, 1, 1, 245, 245, 235);
                    if (species == 1) {
                        q = scene_rect(q, px + 13, py + 19 - bob, 7, 2, 255, 226, 145);
                        q = scene_rect(q, px + 7, py + 5 - bob, 3, 5, 190, 153, 42);
                        q = scene_rect(q, px + 23, py + 5 - bob, 3, 5, 190, 153, 42);
                    } else if (species == 2) {
                        q = scene_rect(q, px + 9, py + 19 - bob, 5, 2, 110, 83, 55);
                        q = scene_rect(q, px + 16, py + 19 - bob, 5, 2, 110, 83, 55);
                        q = scene_rect(q, px + 23, py + 13 - bob, 4, 2, 225, 174, 55);
                    } else if (species == 3) {
                        q = scene_rect(q, px + 5, py + 15 - bob, 4, 2, 235, 190, 195);
                        q = scene_rect(q, px + 23, py + 15 - bob, 4, 2, 235, 190, 195);
                        q = scene_rect(q, px + 12, py + 21 - bob, 7, 2, 245, 220, 210);
                    } else if (species == 4) {
                        q = scene_rect(q, px + 9, py + 20 - bob, 4, 2, 235, 205, 120);
                        q = scene_rect(q, px + 15, py + 21 - bob, 4, 2, 235, 205, 120);
                        q = scene_rect(q, px + 21, py + 20 - bob, 4, 2, 235, 205, 120);
                    } else if (species == 5) {
                        q = scene_rect(q, px + 9, py + 20 - bob, 4, 2, 245, 225, 190);
                        q = scene_rect(q, px + 16, py + 20 - bob, 4, 2, 245, 225, 190);
                        q = scene_rect(q, px + 22, py + 20 - bob, 3, 2, 245, 225, 190);
                    } else if (species == 6 || species == 7) {
                        q = scene_rect(q, px + 11, py + 7 - bob, 2, 12, 255, 229, 160);
                        q = scene_rect(q, px + 19, py + 7 - bob, 2, 12, 255, 229, 160);
                    }
                    /* Tiny overhead cues communicate what the wild resident is doing. */
                    if (wild_actor_activity_until[region][actor] > npc_clock) {
                        int activity = wild_actor_activity[region][actor];
                        if (activity == 1) {
                            q = scene_rect(q, px + 8, py - 2, 3, 3, 120, 210, 255);
                            q = scene_rect(q, px + 23, py - 4, 3, 3, 120, 210, 255);
                        } else if (activity == 2) {
                            q = scene_rect(q, px + 23, py - 5, 3, 3, 160, 190, 235);
                            q = scene_rect(q, px + 27, py - 9, 3, 3, 160, 190, 235);
                        } else if (activity == 3) {
                            q = scene_rect(q, px + 15, py - 5, 4, 5, 245, 220, 105);
                            q = scene_rect(q, px + 16, py + 1, 2, 2, 245, 220, 105);
                        } else if (activity == 4) {
                            q = scene_rect(q, px + 6, py - 4, 3, 3, 255, 220, 100);
                            q = scene_rect(q, px + 25, py - 2, 3, 3, 255, 220, 100);
                        } else if (activity == 5) {
                            int nibble = (npc_clock / 18u + (unsigned int)actor) % 2u;
                            q = scene_rect(q, px + 13, py - 4, 3, 3, 245, 205, 95);
                            q = scene_rect(q, px + 19 + nibble, py - 3, 3, 2, 245, 205, 95);
                        } else if (activity == 6) {
                            /* Pink paired pixels: curious greeting toward a friendly partner. */
                            q = scene_rect(q, px + 13, py - 5, 3, 3, 255, 135, 170);
                            q = scene_rect(q, px + 17, py - 7, 3, 3, 255, 135, 170);
                        } else if (activity == 7) {
                            /* Cool blue cue: this resident is cautiously keeping its distance. */
                            q = scene_rect(q, px + 15, py - 5, 3, 3, 135, 190, 245);
                            q = scene_rect(q, px + 19, py - 8, 2, 2, 135, 190, 245);
                        } else if (activity == 8) {
                            /* A warm heart-like greeting when a wild resident meets the partner. */
                            q = scene_rect(q, px + 13, py - 5, 4, 4, 255, 120, 155);
                            q = scene_rect(q, px + 18, py - 5, 4, 4, 255, 120, 155);
                            q = scene_rect(q, px + 15, py - 2, 5, 4, 255, 120, 155);
                        } else if (activity == 9) {
                            /* Pikachu's curious ear-like signal and tiny electric spark. */
                            int spark = (npc_clock / 12u + (unsigned int)actor) % 2u;
                            q = scene_rect(q, px + 12, py - 5, 3, 4, 245, 220, 105);
                            q = scene_rect(q, px + 19, py - 5, 3, 4, 245, 220, 105);
                            if (spark)
                                q = scene_rect(q, px + 25, py + 2, 3, 3, 255, 235, 125);
                        } else if (activity == 10) {
                            /* Rattata's little nose-trail while sniffing for food. */
                            q = scene_rect(q, px + 24, py + 17, 4, 2, 224, 175, 185);
                            q = scene_rect(q, px + 29, py + 15, 2, 2, 224, 175, 185);
                        } else if (activity == 11) {
                            /* A tiny blue canopy cue marks a resident sheltering from rain. */
                            q = scene_rect(q, px + 8, py - 5, 16, 3, 115, 175, 220);
                            q = scene_rect(q, px + 12, py - 8, 8, 3, 155, 205, 240);
                            q = scene_rect(q, px + 15, py - 2, 2, 3, 115, 175, 220);
                        }
                    }
                }
            }
        }
    }

    /* Town residents patrol short safe routes; interaction uses the same positions. */
    if (!in_battle) {
        int ni, npc_count = region == REGION_PALLET ? 2 : (region == REGION_VIRIDIAN ? 3 : 0);
        for (ni = 0; ni < npc_count; ++ni) {
            int world_npc_x, world_npc_z;
            int nx, nz;
            if (!town_npc_position(region, ni, &world_npc_x, &world_npc_z)) continue;
            nx = world_npc_x - cam_x;
            nz = world_npc_z - cam_z;
            if (nx >= 0 && nx < view_cols && nz >= 0 && nz < view_rows) {
                int px = nx * tile;
                int py = nz * tile;
                int coat = ni == 0 ? 174 : (ni == 1 ? 126 : 156);
                q = scene_rect(q, px + 10, py + 27, 13, 3, 48, 85, 48);
                q = scene_rect(q, px + 12, py + 5, 10, 5, 83, 61, 43);
                q = scene_rect(q, px + 11, py + 10, 12, 9, 231, 185, 143);
                q = scene_rect(q, px + 8, py + 19, 18, 9, 55, coat, 116);
                q = scene_rect(q, px + 10, py + 27, 6, 4, 48, 49, 58);
                q = scene_rect(q, px + 19, py + 27, 6, 4, 48, 49, 58);
                /* Give each resident a distinct silhouette and a few readable details. */
                if (ni == 0) {
                    q = scene_rect(q, px + 9, py + 4, 16, 3, 105, 67, 42);
                    q = scene_rect(q, px + 7, py + 7, 4, 5, 105, 67, 42);
                    q = scene_rect(q, px + 24, py + 7, 3, 5, 105, 67, 42);
                    q = scene_rect(q, px + 13, py + 13, 2, 2, 40, 45, 50);
                    q = scene_rect(q, px + 20, py + 13, 2, 2, 40, 45, 50);
                    q = scene_rect(q, px + 9, py + 19, 16, 3, 245, 220, 160);
                } else if (ni == 1) {
                    q = scene_rect(q, px + 10, py + 4, 14, 4, 65, 48, 35);
                    q = scene_rect(q, px + 8, py + 8, 3, 4, 65, 48, 35);
                    q = scene_rect(q, px + 23, py + 8, 3, 4, 65, 48, 35);
                    q = scene_rect(q, px + 13, py + 13, 2, 2, 40, 45, 50);
                    q = scene_rect(q, px + 20, py + 13, 2, 2, 40, 45, 50);
                    q = scene_rect(q, px + 12, py + 19, 10, 3, 235, 205, 110);
                    q = scene_rect(q, px + 23, py + 20, 4, 6, 135, 85, 55);
                } else {
                    q = scene_rect(q, px + 10, py + 3, 14, 3, 220, 190, 145);
                    q = scene_rect(q, px + 8, py + 7, 4, 4, 220, 190, 145);
                    q = scene_rect(q, px + 23, py + 7, 4, 4, 220, 190, 145);
                    q = scene_rect(q, px + 13, py + 13, 2, 2, 40, 45, 50);
                    q = scene_rect(q, px + 20, py + 13, 2, 2, 40, 45, 50);
                    q = scene_rect(q, px + 13, py + 19, 8, 3, 225, 225, 218);
                    q = scene_rect(q, px + 5, py + 20, 4, 5, 65, 100, 145);
                }
            }
        }
    }

    /* Camera keeps the trainer near the centre while the map scrolls. */
    sx = (player_x - cam_x) * tile;
    sy = (player_z - cam_z) * tile;
    if (!in_battle) {
        /* Ash-inspired pixel sprite: shadow, cap, face, jacket, backpack and shoes. */
        q = scene_rect(q, sx + 5, sy + 29, 23, 3, 48, 85, 48);
        q = scene_rect(q, sx + 8, sy + 2, 17, 5, 190, 42, 42);
        q = scene_rect(q, sx + 5, sy + 6, 23, 3, 225, 225, 218);
        q = scene_rect(q, sx + 10, sy + 9, 13, 9, 238, 184, 139);
        q = scene_rect(q, sx + 9, sy + 11, 3, 3, 35, 42, 54);
        q = scene_rect(q, sx + 20, sy + 11, 3, 3, 35, 42, 54);
        q = scene_rect(q, sx + 12, sy + 15, 9, 2, 150, 70, 65);
        q = scene_rect(q, sx + 5, sy + 18, 5, 9, 40, 74, 148);
        q = scene_rect(q, sx + 10, sy + 18, 14, 9, 42, 91, 174);
        q = scene_rect(q, sx + 22, sy + 18, 5, 9, 40, 74, 148);
        q = scene_rect(q, sx + 3, sy + 19, 3, 7, 238, 184, 139);
        q = scene_rect(q, sx + 26, sy + 19, 3, 7, 238, 184, 139);
        q = scene_rect(q, sx + 7, sy + 26, 8, 5, 42, 48, 62);
        q = scene_rect(q, sx + 18, sy + 26, 8, 5, 42, 48, 62);
        q = scene_rect(q, sx + 12, sy + 20, 3, 5, 205, 54, 48);
        /* Two-frame handheld-style footstep accents keep Ash from looking frozen. */
        if (((animation_tick / 8) & 1) == 0) {
            q = scene_rect(q, sx + 7, sy + 30, 8, 2, 235, 235, 224);
            q = scene_rect(q, sx + 19, sy + 28, 8, 2, 235, 235, 224);
        } else {
            q = scene_rect(q, sx + 7, sy + 28, 8, 2, 235, 235, 224);
            q = scene_rect(q, sx + 19, sy + 30, 8, 2, 235, 235, 224);
        }
        /* The lead partner follows at a personality- and bond-shaped distance. */
        partner_species = party_count > 0 ? (int)party_species[0] : 1;
        partner_style = party_count > 0 ?
            pokemon_personality_style(partner_species, party_individual_id[0]) : 0;
        partner_nearby = nearby_landmark(region, player_x, player_z) != 0;
        partner_gap = party_count > 0 && pokemon_bond[0] >= 60 ? 8 :
                      (party_count > 0 && pokemon_bond[0] < 20 ? 20 : 13);
        if (partner_style == 1) partner_gap -= 3; /* Shy partners stay close. */
        if (partner_style == 2) partner_gap += 5;  /* Bold partners range ahead. */
        if (partner_style == 3) partner_gap += 2;  /* Stubborn partners lag a step. */
        /* Track Ash's last step, then ease the partner toward a trailing world-space
           position. World coordinates keep the follower stable as the camera scrolls. */
        move_dx = previous_player_x >= 0 ? player_x - previous_player_x : 0;
        move_dz = previous_player_z >= 0 ? player_z - previous_player_z : 0;
        if (move_dx != 0 || move_dz != 0) {
            follow_dir_x = move_dx;
            follow_dir_z = move_dz;
        }
        if (!follow_initialized || follow_region != region ||
            previous_player_x < 0 || previous_player_z < 0) {
            follower_world_x = (float)player_x - (float)follow_dir_x * 0.45f;
            follower_world_z = (float)player_z - (float)follow_dir_z * 0.45f;
            follow_initialized = 1;
            follow_region = region;
        }
        target_follow_x = (float)player_x -
            (float)follow_dir_x * ((float)partner_gap / (float)tile);
        target_follow_z = (float)player_z -
            (float)follow_dir_z * ((float)partner_gap / (float)tile);
        follow_distance = (target_follow_x - follower_world_x) *
                         (target_follow_x - follower_world_x) +
                         (target_follow_z - follower_world_z) *
                         (target_follow_z - follower_world_z);
        if (follow_distance > 9.0f) {
            follower_world_x = target_follow_x;
            follower_world_z = target_follow_z;
        } else {
            follower_world_x += (target_follow_x - follower_world_x) * 0.18f;
            follower_world_z += (target_follow_z - follower_world_z) * 0.18f;
        }
        previous_player_x = player_x;
        previous_player_z = player_z;
        lead_partner_world_x = follower_world_x;
        lead_partner_world_z = follower_world_z;
        lead_partner_world_valid = party_count > 0;
        lead_partner_world_region = region;
        partner_x = (int)((follower_world_x - (float)cam_x) * (float)tile);
        partner_y = (int)((follower_world_z - (float)cam_z) * (float)tile);
        partner_bob = (animation_tick / (partner_style == 0 ? 8 : 14)) % 3;
        if (partner_style == 1) partner_bob = 0;
        if (partner_species == 2 || partner_species == 3) {
            partner_r = 150; partner_g = 116; partner_b = 78;
        } else if (partner_species == 4 || partner_species == 5 ||
                   partner_species == 6 || partner_species == 7) {
            partner_r = 190; partner_g = 133; partner_b = 83;
        } else if (partner_species == 25) {
            partner_r = 244; partner_g = 207; partner_b = 54;
        }
        q = scene_rect(q, partner_x + 1, partner_y + 28, 15, 3, 48, 85, 48);
        q = scene_rect(q, partner_x, partner_y + 17 - partner_bob, 14, 11,
                       partner_r, partner_g, partner_b);
        q = scene_rect(q, partner_x + 1, partner_y + 9 - partner_bob, 4, 9,
                       partner_r, partner_g, partner_b);
        q = scene_rect(q, partner_x + 8, partner_y + 8 - partner_bob, 4, 10,
                       partner_r, partner_g, partner_b);
        q = scene_rect(q, partner_x + 1, partner_y + 8 - partner_bob, 4, 2, 45, 42, 39);
        q = scene_rect(q, partner_x + 8, partner_y + 7 - partner_bob, 4, 2, 45, 42, 39);
        q = scene_rect(q, partner_x + 2, partner_y + 20 - partner_bob, 3, 3, 210, 63, 53);
        q = scene_rect(q, partner_x + 9, partner_y + 20 - partner_bob, 3, 3, 210, 63, 53);
        q = scene_rect(q, partner_x + 3, partner_y + 10 - partner_bob, 2, 2, 255, 239, 200);
        q = scene_rect(q, partner_x + 10, partner_y + 9 - partner_bob, 2, 2, 255, 239, 200);
        q = scene_rect(q, partner_x + 2, partner_y + 26, 4, 2, 35, 45, 48);
        q = scene_rect(q, partner_x + 10, partner_y + 26, 4, 2, 35, 45, 48);
        if (partner_species == 1 || partner_species == 25) {
            q = scene_rect(q, partner_x + 12, partner_y + 18 - partner_bob, 4, 2, 45, 42, 39);
            q = scene_rect(q, partner_x + 14, partner_y + 19 - partner_bob, 4, 3,
                           partner_r, partner_g, partner_b);
        } else {
            q = scene_rect(q, partner_x + 12, partner_y + 20 - partner_bob, 4, 3,
                           partner_r, partner_g, partner_b);
        }
        if (partner_species == 1 || partner_species == 25) {
            q = scene_rect(q, partner_x + 13, partner_y + 15 - partner_bob, 5, 3, 190, 153, 42);
            q = scene_rect(q, partner_x + 16, partner_y + 12 - partner_bob, 4, 5, 235, 196, 48);
        } else if (partner_species == 2) {
            q = scene_rect(q, partner_x - 3, partner_y + 17 - partner_bob, 5, 5, 190, 158, 91);
            q = scene_rect(q, partner_x + 12, partner_y + 17 - partner_bob, 5, 5, 190, 158, 91);
        } else if (partner_species == 3) {
            q = scene_rect(q, partner_x + 13, partner_y + 23 - partner_bob, 5, 2, 112, 72, 94);
            q = scene_rect(q, partner_x + 16, partner_y + 21 - partner_bob, 3, 3, 205, 150, 165);
        } else if (partner_species == 4 || partner_species == 5) {
            q = scene_rect(q, partner_x + 5, partner_y + 4 - partner_bob, 2, 5, 220, 190, 120);
            q = scene_rect(q, partner_x + 10, partner_y + 4 - partner_bob, 2, 5, 220, 190, 120);
        }
        /* High-bond partners occasionally show a tiny heart while exploring. */
        if (party_count > 0 && pokemon_bond[0] >= 75 &&
            (animation_tick % 90) < 18) {
            q = scene_rect(q, partner_x + 5, partner_y + 2 - partner_bob, 3, 3, 225, 65, 88);
            q = scene_rect(q, partner_x + 9, partner_y + 2 - partner_bob, 3, 3, 225, 65, 88);
            q = scene_rect(q, partner_x + 6, partner_y + 5 - partner_bob, 5, 3, 225, 65, 88);
        }
        /* A nearby landmark prompts a tiny personality-specific reaction cue. */
        if (partner_nearby && (animation_tick % 36) < 24) {
            int cue_x = partner_x + 5;
            int cue_y = partner_y - 3 - partner_bob;
            if (partner_style == 0) {
                q = scene_rect(q, cue_x + 2, cue_y, 3, 3, 255, 235, 120);
                q = scene_rect(q, cue_x, cue_y + 2, 3, 3, 255, 235, 120);
                q = scene_rect(q, cue_x + 4, cue_y + 3, 3, 3, 255, 235, 120);
            } else if (partner_style == 1) {
                q = scene_rect(q, cue_x + 3, cue_y + 3, 3, 3, 210, 225, 245);
            } else if (partner_style == 2) {
                q = scene_rect(q, cue_x + 3, cue_y, 3, 7, 255, 230, 105);
                q = scene_rect(q, cue_x + 3, cue_y + 9, 3, 3, 255, 230, 105);
            } else {
                q = scene_rect(q, cue_x, cue_y + 4, 2, 2, 230, 210, 170);
                q = scene_rect(q, cue_x + 4, cue_y + 4, 2, 2, 230, 210, 170);
                q = scene_rect(q, cue_x + 8, cue_y + 4, 2, 2, 230, 210, 170);
            }
        }
    } else {
        /* Battle arena: layered sky, distant ridge and two raised creature platforms. */
        q = scene_rect(q, 0, 0, 512, 352, 104, 157, 181);
        q = scene_rect(q, 0, 190, 512, 162, 91, 143, 116);
        q = scene_rect(q, 0, 214, 512, 138, 75, 126, 96);
        q = scene_rect(q, 0, 326, 512, 26, 55, 93, 75);
        q = scene_rect(q, 44, 300, 176, 18, 61, 105, 79);
        q = scene_rect(q, 54, 294, 156, 8, 107, 151, 104);
        q = scene_rect(q, 300, 182, 172, 16, 61, 105, 79);
        q = scene_rect(q, 310, 176, 152, 8, 107, 151, 104);

        /* Trainer status panels, with clearer nameplate and segmented health tracks. */
        q = scene_rect(q, 18, 18, 190, 66, 26, 39, 55);
        q = scene_rect(q, 22, 22, 182, 58, 226, 224, 196);
        q = scene_rect(q, 26, 26, 174, 50, 34, 51, 65);
        q = scene_text(q, 34, 32, "YOUR PARTNER", 1, 255, 239, 196);
        q = scene_rect(q, 34, 51, 146, 10, 62, 69, 78);
        q = scene_rect(q, 34, 51, (float)(146 * clamp((int)(battle_display_player_hp + 0.5f),0,15) / 15), 10,
                       82, 218, 119);
        q = scene_rect(q, 314, 102, 180, 66, 26, 39, 55);
        q = scene_rect(q, 318, 106, 172, 58, 226, 224, 196);
        q = scene_rect(q, 322, 110, 164, 50, 34, 51, 65);
        q = scene_text(q, 330, 116, "WILD POKEMON", 1, 255, 239, 196);
        q = scene_rect(q, 330, 135, 138, 10, 62, 69, 78);
        q = scene_rect(q, 330, 135, (float)(138 * clamp((int)(battle_display_wild_hp + 0.5f),0,15) / 15), 10,
                       235, 105, 83);

        /* Larger pixel-art battle creatures. Pikachu gets its own unmistakable ears,
           red cheeks and lightning tail; other species retain distinct type palettes. */
        {
            int p = party_count > 0 ? (int)party_species[0] : 1;
            int pr = 242, pg = 202, pb = 48;
            int wr = 181, wg = 143, wb = 99;
            int player_y = 0, wild_y = 0;
            if (p == 1) { pr = 244; pg = 207; pb = 54; }
            else if (p == 2 || p == 3) { pr = 150; pg = 184; pb = 104; }
            else if (p >= 4 && p <= 6) { pr = 231; pg = 105; pb = 54; }
            else if (p >= 7 && p <= 9) { pr = 75; pg = 151; pb = 211; }
            if (wild_species_id == 1 || wild_species_id == 25) { wr = 244; wg = 207; wb = 54; }
            else if (wild_species_id == 2 || wild_species_id == 3) { wr = 157; wg = 133; wb = 96; }
            else if (wild_species_id >= 4 && wild_species_id <= 6) { wr = 231; wg = 105; wb = 54; }
            else if (wild_species_id >= 7 && wild_species_id <= 9) { wr = 75; wg = 151; wb = 211; }

            /* Back-facing player-side creature, planted on the near platform. */
            q = scene_rect(q, 91 + player_lunge - player_recoil, 283 - bob, 82, 7, 49, 83, 66);
            q = scene_rect(q, 100 + player_lunge - player_recoil, 252 - bob, 62, 42, pr, pg, pb);
            q = scene_rect(q, 111 + player_lunge - player_recoil, 229 - bob, 42, 39, pr, pg, pb);
            q = scene_rect(q, 106 + player_lunge - player_recoil, 238 - bob, 12, 17, pr, pg, pb);
            q = scene_rect(q, 147 + player_lunge - player_recoil, 238 - bob, 12, 17, pr, pg, pb);
            q = scene_rect(q, 104 + player_lunge - player_recoil, 285 - bob, 18, 17, pr, pg, pb);
            q = scene_rect(q, 143 + player_lunge - player_recoil, 285 - bob, 18, 17, pr, pg, pb);
            q = scene_rect(q, 107 + player_lunge - player_recoil, 299 - bob, 19, 5, 45, 42, 39);
            q = scene_rect(q, 142 + player_lunge - player_recoil, 299 - bob, 19, 5, 45, 42, 39);
            q = scene_rect(q, 119 + player_lunge - player_recoil, 248 - bob, 5, 5, 35, 40, 45);
            q = scene_rect(q, 143 + player_lunge - player_recoil, 248 - bob, 5, 5, 35, 40, 45);
            if (p == 1) {
                q = scene_rect(q, 110 + player_lunge - player_recoil, 211 - bob, 10, 28, 244, 207, 54);
                q = scene_rect(q, 151 + player_lunge - player_recoil, 211 - bob, 10, 28, 244, 207, 54);
                q = scene_rect(q, 113 + player_lunge - player_recoil, 210 - bob, 5, 12, 42, 43, 47);
                q = scene_rect(q, 154 + player_lunge - player_recoil, 210 - bob, 5, 12, 42, 43, 47);
                q = scene_rect(q, 103 + player_lunge - player_recoil, 255 - bob, 10, 9, 211, 66, 65);
                q = scene_rect(q, 151 + player_lunge - player_recoil, 255 - bob, 10, 9, 211, 66, 65);
                q = scene_rect(q, 161 + player_lunge - player_recoil, 267 - bob, 15, 6, 244, 207, 54);
                q = scene_rect(q, 173 + player_lunge - player_recoil, 257 - bob, 7, 15, 244, 207, 54);
                q = scene_rect(q, 177 + player_lunge - player_recoil, 252 - bob, 9, 7, 45, 42, 39);
            } else {
                q = scene_rect(q, 98 + player_lunge - player_recoil, 264 - bob, 12, 14, pr, pg, pb);
                q = scene_rect(q, 153 + player_lunge - player_recoil, 264 - bob, 12, 14, pr, pg, pb);
            }

            /* Wild creature faces the player, with a matching shadow and grounded feet. */
            q = scene_rect(q, 339 + wild_recoil, 184 - bob, 100, 7, 49, 83, 66);
            q = scene_rect(q, 354 + wild_recoil, 147 - bob, 74, 38, wr, wg, wb);
            q = scene_rect(q, 370 + wild_recoil, 117 - bob, 48, 42, wr, wg, wb);
            q = scene_rect(q, 366 + wild_recoil, 105 - bob, 15, 23, wr, wg, wb);
            q = scene_rect(q, 407 + wild_recoil, 105 - bob, 15, 23, wr, wg, wb);
            q = scene_rect(q, 350 + wild_recoil, 173 - bob, 20, 16, wr, wg, wb);
            q = scene_rect(q, 414 + wild_recoil, 173 - bob, 20, 16, wr, wg, wb);
            q = scene_rect(q, 355 + wild_recoil, 185 - bob, 22, 5, 45, 42, 39);
            q = scene_rect(q, 412 + wild_recoil, 185 - bob, 22, 5, 45, 42, 39);
            q = scene_rect(q, 379 + wild_recoil, 135 - bob, 5, 5, 35, 40, 45);
            q = scene_rect(q, 407 + wild_recoil, 135 - bob, 5, 5, 35, 40, 45);
            if (wild_species_id == 1 || wild_species_id == 25) {
                q = scene_rect(q, 366 + wild_recoil, 101 - bob, 10, 27, 244, 207, 54);
                q = scene_rect(q, 411 + wild_recoil, 101 - bob, 10, 27, 244, 207, 54);
                q = scene_rect(q, 369 + wild_recoil, 100 - bob, 5, 12, 42, 43, 47);
                q = scene_rect(q, 414 + wild_recoil, 100 - bob, 5, 12, 42, 43, 47);
                q = scene_rect(q, 352 + wild_recoil, 145 - bob, 10, 9, 211, 66, 65);
                q = scene_rect(q, 420 + wild_recoil, 145 - bob, 10, 9, 211, 66, 65);
                q = scene_rect(q, 428 + wild_recoil, 158 - bob, 15, 6, 244, 207, 54);
                q = scene_rect(q, 440 + wild_recoil, 148 - bob, 7, 15, 244, 207, 54);
                q = scene_rect(q, 444 + wild_recoil, 143 - bob, 9, 7, 45, 42, 39);
            }
            /* Bright, short-lived move effects layered over the arena. */
            if (battle_anim_kind == 1 && battle_anim_tick > 0) {
                int flash = (battle_anim_tick / 2) & 1;
                int ex = 230 + (battle_anim_tick % 4) * 5;
                q = scene_rect(q, 213, 155, 92, 5, 255, 244, 133);
                q = scene_rect(q, 226, 143, 5, 24, 255, 229, 65);
                q = scene_rect(q, 241, 160, 5, 24, 255, 229, 65);
                q = scene_rect(q, 256, 145, 5, 26, 255, 245, 145);
                q = scene_rect(q, ex, 175, 5, 5, 255, 255, 220);
                if (flash) q = scene_rect(q, 205, 128, 112, 62, 255, 255, 235);
            } else if (battle_anim_kind == 2 && battle_anim_tick > 0) {
                /* Speed streaks travel with Pikachu, staying just behind the lunge. */
                if (battle_anim_tick > 12) {
                    int streak_x = 70 + player_lunge;
                    q = scene_rect(q, streak_x, 260, 35, 4, 255, 248, 204);
                    q = scene_rect(q, streak_x - 10, 274, 48, 4, 255, 248, 204);
                    q = scene_rect(q, streak_x + 4, 288, 27, 4, 255, 248, 204);
                }
                /* A compact starburst marks the moment the attack connects. */
                if (battle_anim_tick <= 14) {
                    int impact_x = 365 + wild_recoil;
                    int impact_y = 151;
                    q = scene_rect(q, impact_x - 34, impact_y - 3, 68, 6, 255, 244, 164);
                    q = scene_rect(q, impact_x - 3, impact_y - 30, 6, 60, 255, 244, 164);
                    q = scene_rect(q, impact_x - 22, impact_y - 22, 44, 5, 255, 255, 235);
                    q = scene_rect(q, impact_x - 22, impact_y + 17, 44, 5, 255, 255, 235);
                    q = scene_rect(q, impact_x - 12, impact_y - 12, 24, 24, 255, 250, 205);
                }
            } else if (battle_anim_kind == 3 && battle_anim_tick > 0) {
                q = scene_rect(q, 86 - player_recoil, 235, 96, 64, 255, 210, 150);
                q = scene_rect(q, 70 - player_recoil, 250, 5, 30, 255, 244, 220);
                q = scene_rect(q, 178 - player_recoil, 250, 5, 30, 255, 244, 220);
            }
        }
    }

    /* Compact visual HUD, leaving the exploration viewport unobstructed. */
    q = scene_rect(q, 0, 352, 512, 96, 20, 35, 57);
    q = scene_rect(q, 12, 364, 488, 2, 99, 176, 201);
    q = scene_rect(q, 14, 378, 44, 44, 48, 65, 91);
    q = scene_rect(q, 68, 378, 44, 44, 48, 65, 91);
    q = scene_rect(q, 122, 378, 44, 44, 48, 65, 91);
    q = scene_rect(q, 176, 378, 44, 44, 48, 65, 91);
    q = scene_rect(q, 230, 378, 44, 44, 48, 65, 91);
    q = scene_rect(q, 284, 378, 44, 44, 48, 65, 91);
    if (party_count > 0)
        q = scene_rect(q, 25, 389, 22, 22, 242, 202, 48);
    if (party_count > 1)
        q = scene_rect(q, 79, 389, 22, 22, 190, 190, 190);
    if (party_count > 2)
        q = scene_rect(q, 133, 389, 22, 22, 174, 112, 72);
    if (party_count > 3)
        q = scene_rect(q, 187, 389, 22, 22, 75, 160, 83);
    if (party_count > 4)
        q = scene_rect(q, 241, 389, 22, 22, 220, 120, 58);
    if (party_count > 5)
        q = scene_rect(q, 295, 389, 22, 22, 95, 142, 208);
    q = scene_rect(q, 356, 379, 136, 8, 62, 69, 78);
    q = scene_rect(q, 356, 379,
                   (float)(136 * clamp(player_hp,0,15) / 15), 8,
                   75, 205, 105);
    q = scene_rect(q, 356, 397, sprinting ? 62 : 30, 6,
                   sprinting ? 239 : 150, sprinting ? 190 : 175, 73);
    q = scene_rect(q, 356, 413, connected ? 42 : 12, 5,
                   connected ? 86 : 180, connected ? 202 : 90, connected ? 124 : 90);

    /* Aurora Classic battle HUD: both HP displays and clear controller guidance. */
    if (in_battle) {
        int enemy_max_hp = pokemon_max_hp(wild_species_id);
        int partner_species = party_count > 0 ? (int)party_species[0] : 1;
        int partner_max_hp = pokemon_max_hp_for_level(partner_species, pokemon_level[0]);
        char quick_pp_text[16];
        char power_pp_text[16];
        char level_text[16];
        snprintf(quick_pp_text, sizeof(quick_pp_text), "%d/35 PP", pokemon_quick_pp[0]);
        snprintf(power_pp_text, sizeof(power_pp_text), "%d/25 PP", pokemon_power_pp[0]);
        snprintf(level_text, sizeof(level_text), "LV %02u", pokemon_level[0]);
        int enemy_bar = enemy_max_hp > 0 ? 142 * clamp(wild_hp, 0, enemy_max_hp) / enemy_max_hp : 0;
        int partner_bar = partner_max_hp > 0 ? 142 * clamp(player_hp, 0, partner_max_hp) / partner_max_hp : 0;

        /* Opponent status, upper left. */
        q = scene_rect(q, 12, 12, 214, 48, 12, 23, 40);
        q = scene_rect(q, 12, 12, 214, 2, 238, 197, 105);
        q = scene_text(q, 20, 19, pokemon_name(wild_species_id), 2, 255, 238, 211);
        q = scene_rect(q, 20, 42, 150, 7, 62, 70, 82);
        q = scene_rect(q, 20, 42, enemy_bar, 7, 103, 220, 119);
        q = scene_text(q, 178, 40, "HP", 1, 220, 230, 238);

        /* Active partner status, upper right. */
        q = scene_rect(q, 286, 12, 214, 48, 12, 23, 40);
        q = scene_rect(q, 286, 12, 214, 2, 238, 197, 105);
        q = scene_text(q, 294, 19, pokemon_name(partner_species), 2, 255, 238, 211);
        q = scene_text(q, 450, 19, level_text, 1, 255, 226, 166);
        q = scene_rect(q, 294, 42, 150, 7, 62, 70, 82);
        q = scene_rect(q, 294, 42, partner_bar, 7, 103, 220, 119);
        q = scene_text(q, 452, 40, "HP", 1, 220, 230, 238);

        /* Bottom command panel remains visible during the whole 2D battle. */
        q = scene_rect(q, 0, 352, 512, 96, 17, 29, 49);
        q = scene_rect(q, 12, 361, 488, 2, 238, 197, 105);
        q = scene_text(q, 20, 369, "AURORA CLASSIC BATTLE", 2, 255, 226, 166);
        q = scene_text(q, 20, 391, "SQUARE:", 1, 255, 226, 166);
        q = scene_text(q, 76, 391, pokemon_move_name(partner_species, 0), 1, 230, 240, 250);
        q = scene_text(q, 190, 391, quick_pp_text, 1, 177, 211, 224);
        q = scene_text(q, 258, 391, "CROSS:", 1, 255, 226, 166);
        q = scene_text(q, 310, 391, pokemon_move_name(partner_species, 1), 1, 230, 240, 250);
        q = scene_text(q, 444, 391, power_pp_text, 1, 177, 211, 224);
        q = scene_text(q, 20, 405, "UP / DOWN: CHOOSE  L1: SWITCH / POTION", 1, 230, 240, 250);
        q = scene_text(q, 20, 419, "CIRCLE: CAPSULE  TRIANGLE: RUN", 1, 230, 240, 250);
        q = scene_text(q, 20, 433, "SELECT: STRATEGY  R1: ISSUE STRATEGY", 1, 177, 211, 224);
    }

    /* Compact field clock and weather indicator, kept clear of dialogue panels. */
    if (!conversation_open && !in_battle) {
        int phase = world_time_phase();
        int season = world_season();
        int weather = world_weather(region);
        const char *time_label = phase == 0 ? "DAWN" :
            (phase == 1 ? "DAY" : (phase == 2 ? "DUSK" : "NIGHT"));
        const char *weather_label = weather == 0 ? "CLEAR" :
            (weather == 1 ? "CLOUDY" : (weather == 2 ? "RAIN" :
            (weather == 3 ? "BREEZE" : "SNOW")));
        const char *season_label = season == 0 ? "SPRING" :
            (season == 1 ? "SUMMER" : (season == 2 ? "AUTUMN" : "WINTER"));
        q = scene_rect(q, 8, 8, 150, 30, 12, 22, 38);
        q = scene_rect(q, 8, 8, 150, 2, 195, 169, 100);
        q = scene_text(q, 14, 12, time_label, 1, 255, 238, 190);
        q = scene_text(q, 65, 12, weather_label, 1,
                       (weather == 2 || weather == 4) ? 145 : 205,
                       (weather == 2 || weather == 4) ? 205 : 220,
                       (weather == 2 || weather == 4) ? 255 : 225);
        q = scene_text(q, 14, 22, season_label, 1,
                       season == 2 ? 235 : (season == 3 ? 190 : 220),
                       season == 3 ? 215 : (season == 0 ? 235 : 220),
                       season == 1 ? 150 : (season == 3 ? 245 : 190));
        if (weather == 2) {
            int drop;
            for (drop = 0; drop < 18; ++drop) {
                int rx = (drop * 71 + (int)(npc_clock / 3u)) % 512;
                int ry = (drop * 43 + (int)(npc_clock / 2u)) % 448;
                if (ry > 34 && ry < 220)
                    q = scene_rect(q, rx, ry, 1, 5, 125, 175, 225);
            }
        } else if (weather == 4) {
            int flake;
            for (flake = 0; flake < 24; ++flake) {
                int fx = (flake * 59 + (int)(npc_clock / 5u)) % 512;
                int fy = (flake * 37 + (int)(npc_clock / 4u)) % 448;
                if (fy > 34 && fy < 230) {
                    q = scene_rect(q, fx, fy, 2, 2, 225, 238, 250);
                    if ((flake % 3) == 0)
                        q = scene_rect(q, fx - 1, fy + 2, 4, 1, 195, 220, 245);
                }
            }
        } else if (weather == 3) {
            int gust = (int)((npc_clock / 8u) % 24u);
            q = scene_rect(q, 410 - gust, 54, 18, 1, 205, 220, 190);
            q = scene_rect(q, 438 - gust, 60, 12, 1, 205, 220, 190);
        }
        /* Seasonal motes add a subtle signature even when the sky is clear. */
        if (season == 0 || season == 2) {
            int leaf;
            for (leaf = 0; leaf < 7; ++leaf) {
                int lx = (leaf * 83 + (int)(npc_clock / 7u)) % 512;
                int ly = (leaf * 47 + (int)(npc_clock / 9u)) % 260;
                if (ly > 34) {
                    if (season == 0)
                        q = scene_rect(q, lx, ly, 2, 2, 245, 190, 205);
                    else
                        q = scene_rect(q, lx, ly, 3, 2,
                                       226, (leaf % 2) ? 112 : 155, 55);
                }
            }
        } else if (season == 1 && weather != 2 && weather != 4) {
            int shimmer = (int)((npc_clock / 6u) % 18u);
            q = scene_rect(q, 365 + shimmer, 82, 2, 2, 255, 225, 150);
            q = scene_rect(q, 420 - shimmer, 132, 2, 2, 255, 225, 150);
        }
    }

    /* Walkable GBA-style building interior overlay. D-pad moves the trainer;
       Triangle, Circle or Start returns to the doorway. */
    if (building_interior) {
        int ix = 64 + interior_x * 25;
        int iy = 78 + interior_z * 25;
        const char *room_title = building_interior == 2 ? "POKEMON CENTER" :
                                 (building_interior == 3 ? "POKE MART" : "KANTO HOME");
        q = scene_rect(q, 0, 0, 512, 448, 32, 42, 55);
        q = scene_rect(q, 24, 24, 464, 400, 70, 48, 42);
        q = scene_rect(q, 32, 32, 448, 384, 196, 157, 112);
        q = scene_rect(q, 32, 32, 448, 22, 117, 67, 54);
        q = scene_text(q, 48, 39, room_title, 1, 255, 242, 210);
        /* Floorboards and rug create a readable, warm pixel-art room. */
        {
            int row;
            for (row = 0; row < 11; ++row)
                q = scene_rect(q, 34, 65 + row * 31, 444, 2, 174, 132, 94);
        }
        q = scene_rect(q, 142, 145, 220, 132, 145, 71, 69);
        q = scene_rect(q, 150, 153, 204, 116, 183, 105, 88);
        /* Counter / table and wall decorations vary by building type. */
        if (building_interior == 2) {
            q = scene_rect(q, 325, 94, 118, 50, 225, 226, 216);
            q = scene_rect(q, 335, 103, 98, 29, 92, 180, 198);
            q = scene_text(q, 343, 112, "HEALING", 1, 255, 255, 255);
        } else if (building_interior == 3) {
            q = scene_rect(q, 310, 94, 132, 42, 126, 87, 54);
            q = scene_rect(q, 320, 101, 112, 8, 220, 188, 125);
            q = scene_rect(q, 320, 116, 112, 8, 220, 188, 125);
        } else {
            q = scene_rect(q, 88, 95, 76, 42, 118, 75, 50);
            q = scene_rect(q, 96, 102, 60, 27, 105, 166, 197);
            q = scene_rect(q, 360, 94, 78, 54, 145, 103, 68);
            q = scene_rect(q, 367, 101, 64, 40, 80, 133, 86);
        }
        /* Trainer sprite, positioned by the interior D-pad coordinates. */
        q = scene_rect(q, ix - 7, iy + 25, 22, 4, 75, 65, 52);
        q = scene_rect(q, ix - 4, iy - 4, 16, 7, 190, 42, 42);
        q = scene_rect(q, ix - 7, iy + 2, 22, 4, 225, 225, 218);
        q = scene_rect(q, ix - 3, iy + 6, 14, 12, 238, 184, 139);
        q = scene_rect(q, ix - 7, iy + 18, 22, 10, 42, 91, 174);
        q = scene_rect(q, ix - 5, iy + 27, 7, 6, 42, 48, 62);
        q = scene_rect(q, ix + 5, iy + 27, 7, 6, 42, 48, 62);
        q = scene_rect(q, 32, 390, 448, 26, 74, 52, 45);
        q = scene_text(q, 45, 399, "D-PAD: WALK   TRIANGLE / CIRCLE: EXIT", 1, 255, 242, 210);
    }

    /* Keep the 3D world visible during conversations; draw a clear dialogue panel. */
    if (conversation_open) {
        int row;
        const char *heading;
        const char *choices[4];
        if (conversation_target == 1) {
            heading = "PARTNER CHAT";
            choices[0] = "PRAISE YOUR PARTNER";
            choices[1] = "CHECK ITS MOOD";
            choices[2] = "PLAN TRAINING";
            choices[3] = "SAY THANKS";
        } else if (conversation_target == 2) {
            heading = "WILD POKEMON";
            choices[0] = "SPEAK GENTLY";
            choices[1] = "OFFER A BERRY";
            choices[2] = "GIVE IT SPACE";
            choices[3] = "INVITE / BACK AWAY";
        } else {
            heading = "TALK TO RESIDENT";
            choices[0] = "ASK ABOUT TOWN";
            choices[1] = "SHARE A STORY";
            choices[2] = "OFFER HELP";
            choices[3] = "SAY GOODBYE";
        }
        {
            const char *speaker = conversation_target == 1 ?
                ((party_species[0] == 1) ? "PIKACHU" : "YOUR PARTNER") :
                (conversation_target == 2 ? "WILD POKEMON" : "KANTO RESIDENT");
            int message_length = 0;
            int visible_chars;
            while (conversation_message && conversation_message[message_length] &&
                   message_length < 108) message_length++;
            visible_chars = (animation_tick / 2);
            if (visible_chars > message_length) visible_chars = message_length;

            /* Ocarina-era inspired dialogue window: deep blue face, gold frame,
               inset highlight and a small speaker nameplate. */
            q = scene_rect(q, 10, 230, 492, 164, 8, 12, 24);
            q = scene_rect(q, 14, 234, 484, 156, 190, 145, 65);
            q = scene_rect(q, 18, 238, 476, 148, 238, 207, 126);
            q = scene_rect(q, 22, 242, 468, 140, 22, 34, 62);
            q = scene_rect(q, 26, 246, 460, 2, 255, 232, 177);
            q = scene_rect(q, 26, 376, 460, 2, 115, 83, 40);
            /* Gold corner accents. */
            q = scene_rect(q, 22, 242, 10, 4, 255, 231, 169);
            q = scene_rect(q, 480, 242, 10, 4, 255, 231, 169);
            q = scene_rect(q, 22, 378, 10, 4, 255, 231, 169);
            q = scene_rect(q, 480, 378, 10, 4, 255, 231, 169);

            q = scene_rect(q, 30, 247, 154, 15, 75, 59, 42);
            q = scene_text(q, 36, 250, speaker, 2, 255, 230, 166);
            q = scene_wrapped_text(q, 34, 268,
                                   conversation_message ? conversation_message : "",
                                   2, 255, 250, 225, visible_chars);

            for (row = 0; row < 4; ++row) {
                int yy = 309 + row * 14;
                if (row == conversation_selection) {
                    q = scene_rect(q, 30, yy - 2, 452, 13, 82, 67, 49);
                    q = scene_rect(q, 32, yy - 1, 2, 11, 255, 220, 135);
                }
                q = scene_text(q, 40, yy, choices[row], 2,
                               row == conversation_selection ? 255 : 224,
                               row == conversation_selection ? 246 : 229,
                               row == conversation_selection ? 205 : 190);
            }
            if (visible_chars >= message_length && (animation_tick / 18) % 2 == 0) {
                q = scene_text(q, 464, 367, "v", 2, 255, 225, 145);
            }
            q = scene_text(q, 32, 367, "SQUARE: NEXT  CROSS: CHOOSE", 1,
                           226, 222, 205);
        }
    }

    /* Menu overlays stay inside the live world renderer. */
    if (pause_open || dex_open || party_open) {
        int panel_y = (dex_open || party_open) ? 38 : 72;
        int panel_h = (dex_open || party_open) ? 372 : 292;
        q = scene_rect(q, 26, panel_y, 460, panel_h, 3, 7, 18);
        q = scene_rect(q, 32, panel_y + 6, 448, panel_h - 12, 18, 42, 67);
        q = scene_rect(q, 38, panel_y + 12, 436, panel_h - 24, 7, 18, 38);
        q = scene_rect(q, 38, panel_y + 12, 436, 5, 72, 218, 224);
        q = scene_rect(q, 38, panel_y + panel_h - 17, 436, 5, 232, 183, 96);
    }
    if (pause_open) {
        q = scene_text(q, 82, 112, "ASH INFINITE JOURNEY", 2, 235, 246, 255);
        q = scene_text(q, 166, 158, "PAUSED", 4, 255, 221, 135);
        q = scene_text(q, 92, 222, "CROSS OR START  RESUME", 2, 255, 255, 255);
        q = scene_text(q, 112, 266, "TRIANGLE  RESUME", 2, 180, 226, 238);
        q = scene_text(q, 106, 310, "L3 POKEDEX   L1 PARTY", 2, 117, 222, 216);
    } else if (dex_open) {
        static const int order[7] = {4, 6, 5, 7, 2, 3, 1};
        int registered = 0, caught_count = 0, i;
        char line[59];
        int selected_species = order[dex_selection % 7];
        q = scene_text(q, 72, 66, "KANTO REGIONAL POKEDEX", 2, 235, 246, 255);
        q = scene_text(q, 72, 92, "FIRST JOURNEY DATA", 1, 117, 222, 216);
        for (i = 0; i < 7; ++i) {
            int species = order[i];
            unsigned int bit = 1u << (species - 1);
            const char *status = (dex_caught & bit) ? "CAUGHT" : ((dex_seen & bit) ? "SEEN" : "UNKNOWN");
            if (dex_seen & bit) registered++;
            if (dex_caught & bit) caught_count++;
            if (i == dex_selection) {
                q = scene_rect(q, 58, 116 + i * 27, 398, 23, 42, 68, 91);
                q = scene_rect(q, 58, 116 + i * 27, 3, 23, 255, 220, 135);
            }
            snprintf(line, sizeof(line), "#%03d  %-10s  %s", dex_number(species),
                     (dex_seen & bit) ? dex_name(species) : "----------", status);
            q = scene_text(q, 72, 123 + i * 27, line, 1,
                           i == dex_selection ? 255 : 205,
                           i == dex_selection ? 242 : 224,
                           i == dex_selection ? 190 : 216);
        }
        q = scene_text(q, 72, 321, "ENTRY DETAILS", 1, 255, 221, 135);
        if (dex_seen & (1u << (selected_species - 1))) {
            snprintf(line, sizeof(line), "#%03d  %s", dex_number(selected_species), dex_name(selected_species));
            q = scene_text(q, 72, 341, line, 1, 235, 246, 255);
            snprintf(line, sizeof(line), "TYPE: %s", dex_type(selected_species));
            q = scene_text(q, 72, 357, line, 1, 180, 226, 238);
        } else {
            q = scene_text(q, 72, 341, "DATA NOT YET RECORDED", 1, 205, 224, 216);
        }
        snprintf(line, sizeof(line), "RECORDED %d/7   CAUGHT %d/7", registered, caught_count);
        q = scene_text(q, 280, 92, line, 1, 255, 221, 135);
        q = scene_text(q, 72, 384, "SQUARE NEXT ENTRY   TRIANGLE OR L3 CLOSE", 1, 220, 232, 238);
    } else if (party_open) {
        int i;
        char line[59];
        q = scene_text(q, 72, 66, "POKEMON PARTY", 2, 235, 246, 255);
        q = scene_text(q, 72, 92, "CHOOSE A PARTNER TO LEAD THE JOURNEY", 1, 117, 222, 216);
        if (party_count <= 0) {
            q = scene_text(q, 92, 174, "YOUR PARTY IS EMPTY", 2, 255, 221, 135);
            q = scene_text(q, 92, 208, "MEET AND BEFRIEND WILD POKEMON", 1, 220, 232, 238);
        }
        for (i = 0; i < party_count && i < PARTY_CAPACITY; ++i) {
            if (i == party_selection) {
                q = scene_rect(q, 58, 122 + i * 34, 398, 29, 42, 68, 91);
                q = scene_rect(q, 58, 122 + i * 34, 3, 29, 255, 220, 135);
            }
            q = draw_species_portrait(q, 70, 123 + i * 34, (int)party_species[i]);
            snprintf(line, sizeof(line), "%d. %-10s %s", i + 1,
                     pokemon_name((int)party_species[i]), i == 0 ? "LEAD" : "");
            q = scene_text(q, 108, 127 + i * 34, line, 1,
                           i == party_selection ? 255 : 205,
                           i == party_selection ? 242 : 224,
                           i == party_selection ? 190 : 216);
            unsigned int memory_bits = pokemon_memory[i];
            int memory_count = 0;
            int bit;
            for (bit = 0; bit < 8; ++bit) {
                if (memory_bits & (1u << bit)) memory_count++;
            }
            snprintf(line, sizeof(line), "PERSONALITY: %s", pokemon_temperament((int)party_species[i], party_individual_id[i]));
            q = scene_text(q, 108, 141 + i * 34, line, 1, 180, 226, 238);
            snprintf(line, sizeof(line), "BOND %3u", pokemon_bond[i] > 100u ? 100u : pokemon_bond[i]);
            q = scene_text(q, 286, 141 + i * 34, line, 1, 255, 221, 135);
            q = scene_rect(q, 286, 152 + i * 34, 88, 4, 48, 66, 82);
            q = scene_rect(q, 286, 152 + i * 34,
                           (int)((pokemon_bond[i] > 100u ? 100u : pokemon_bond[i]) * 88u / 100u),
                           4, 75, 207, 190);
            if (i == party_selection) {
                snprintf(line, sizeof(line), "SHARED MEMORIES: %d", memory_count);
                q = scene_text(q, 72, 365, line, 1, 180, 226, 238);
            }
        }
        snprintf(line, sizeof(line), "CAPSULES: %d   TEAM: %d/%d", capture_balls, party_count, PARTY_CAPACITY);
        q = scene_text(q, 72, 342, line, 1, 255, 221, 135);
        q = scene_text(q, 72, 384, "SQUARE NEXT   CIRCLE MAKE LEAD   TRIANGLE CLOSE", 1, 220, 232, 238);
    }

    q = draw_finish(q);
    dma_channel_send_normal(DMA_CHANNEL_GIF, packet->data,
                            q - packet->data, 0, 0);
    draw_wait_finish();
    graph_wait_vsync();
}

static qword_t *logo_line(qword_t *q, float x0, float y0, float x1, float y1,
                          int r, int g, int b)
{
    line_t line;
    line.v0.x = x0; line.v0.y = y0; line.v0.z = 0;
    line.v1.x = x1; line.v1.y = y1; line.v1.z = 0;
    line.color = logo_color(r,g,b);
    return draw_line(q,0,&line);
}

static qword_t *logo_point(qword_t *q, float x, float y, int r, int g, int b)
{
    point_t point;
    point.v0.x = x; point.v0.y = y; point.v0.z = 0;
    point.color = logo_color(r,g,b);
    return draw_point(q,0,&point);
}

static void draw_quantum_graphics_show(void)
{
    framebuffer_t frame;
    zbuffer_t z;
    packet_t *packet;
    qword_t *q;

    /* Reproduce the minimal PS2SDK graph sample with a single solid-color clear. */
    frame.width = 512;
    frame.height = 512;
    frame.mask = 0;
    frame.psm = GS_PSM_32;
    frame.address = graph_vram_allocate(frame.width, frame.height, frame.psm, GRAPH_ALIGN_PAGE);
    if (frame.address < 0)
        SleepThread();

    z.enable = 0;
    z.address = 0;
    z.mask = 0;
    z.zsm = 0;

    packet = packet_init(50, PACKET_NORMAL);
    if (!packet)
        SleepThread();

    dma_channel_initialize(DMA_CHANNEL_GIF, NULL, 0);
    dma_channel_fast_waits(DMA_CHANNEL_GIF);

    graph_initialize(frame.address, frame.width, frame.height, frame.psm, 0, 0);

    q = packet->data;
    q = draw_setup_environment(q, 0, &frame, &z);
    q = draw_finish(q);
    dma_channel_send_normal(DMA_CHANNEL_GIF, packet->data, q - packet->data, 0, 0);
    draw_wait_finish();

    /* Hold the confirmed diagnostic color briefly, then hand control back to the game UI. */
    {
        int frame_count;
        for (frame_count = 0; frame_count < 120; ++frame_count) {
            dma_wait_fast();
            q = packet->data;
            q = draw_clear(q, 0, 0, 0, frame.width, frame.height, 20, 55, 155);
            q = draw_finish(q);
            dma_channel_send_normal(DMA_CHANNEL_GIF, packet->data, q - packet->data, 0, 0);
            draw_wait_finish();
            graph_wait_vsync();
        }
    }
}

static void draw_quantum_boot_animation(void)
{
    static framebuffer_t frame;
    static zbuffer_t z;
    static packet_t *packet = NULL;
    static int initialized = 0;
    int tick;
    int anim_tick;

    if (!initialized) {
        frame.width = 512;
        frame.height = 448;
        frame.mask = 0;
        frame.psm = GS_PSM_32;
        frame.address = graph_vram_allocate(frame.width, frame.height,
                                            frame.psm, GRAPH_ALIGN_PAGE);
        if (frame.address < 0) {
            scr_clear();
            scr_printf("QUANTUM ANGEL STARTUP DISPLAY UNAVAILABLE\n");
            DelayThread(1000000);
            return;
        }
        z.enable = 0;
        z.address = 0;
        z.mask = 0;
        z.zsm = 0;
        packet = packet_init(16384, PACKET_NORMAL);
        if (!packet) {
            scr_clear();
            scr_printf("QUANTUM ANGEL STARTUP MEMORY UNAVAILABLE\n");
            DelayThread(1000000);
            return;
        }
        dma_channel_initialize(DMA_CHANNEL_GIF, NULL, 0);
        dma_channel_fast_waits(DMA_CHANNEL_GIF);
        graph_initialize(frame.address, frame.width, frame.height,
                         frame.psm, 0, 0);
        initialized = 1;
    }

    /* Cinematic identity sequence: Big Bang, branching multiverse, winged infinity, logo. */
    for (tick = 0; tick < 600; ++tick) {
        anim_tick = tick / 2;
        qword_t *q = packet->data;
        int i;
        int phase = tick < 120 ? 0 : (tick < 300 ? 1 : (tick < 420 ? 2 : 3));
        int pulse = (anim_tick % 24 < 12) ? anim_tick % 12 : 23 - (anim_tick % 24);
        int glow = 65 + pulse * 6;

        q = draw_setup_environment(q, 0, &frame, &z);
        q = scene_rect(q, 0, 0, 512, 448, 3, 7, 20);

        /* Distant stars drift gently across the deep-space field. */
        for (i = 0; i < 30; ++i) {
            int x = (i * 73 + anim_tick * (1 + (i % 3))) % 500 + 6;
            int y = (i * 47 + (i % 5) * 19) % 420 + 8;
            int brightness = 90 + ((i * 17 + anim_tick * 2) % 150);
            q = scene_rect(q, x, y, 2, 2,
                           brightness / 2, brightness, brightness);
        }

        if (phase == 0) {
            int radius = 3 + anim_tick;
            q = scene_rect(q, 256 - radius, 210 - radius, radius * 2, radius * 2,
                           100, 210, 255);
            q = scene_rect(q, 251, 205, 10, 10, 235, 250, 255);
            q = scene_text(q, 174, 310, "A NEW WORLD IS FORMING", 1,
                           170, 220, 245);
        } else {
            /* Branching multiverse: each orb represents a different outcome. */
            {
                static const short ux[10] = {
                    256, 174, 338, 256, 130, 218, 294, 382, 210, 302
                };
                static const short uy[10] = {
                    208, 132, 132, 300, 218, 218, 218, 218, 350, 350
                };
                static const short ur[10] = { 19, 25, 25, 25, 15, 15, 15, 15, 13, 13 };
                static const unsigned char cr[10] = {
                    170, 70, 110, 130, 70, 120, 155, 95, 120, 80
                };
                static const unsigned char cg[10] = {
                    220, 155, 105, 185, 185, 115, 175, 155, 125, 190
                };
                static const unsigned char cb[10] = {
                    255, 245, 235, 255, 255, 245, 255, 245, 255, 255
                };
                int node, row, branch;
                int visible = phase == 1 ? 4 + (tick - 120) / 30 :
                              (phase == 2 ? 10 : 10);
                if (visible > 10) visible = 10;

                /* Branching light paths show choices splitting into outcomes. */
                for (branch = 1; branch < visible; ++branch) {
                    int parent = branch < 4 ? 0 : 1 + ((branch - 4) / 2);
                    int x0 = ux[parent], y0 = uy[parent];
                    int x1 = ux[branch], y1 = uy[branch];
                    int step;
                    for (step = 0; step <= 12; ++step) {
                        int px = x0 + (x1 - x0) * step / 12;
                        int py = y0 + (y1 - y0) * step / 12;
                        q = scene_rect(q, px-1, py-1, 3, 3,
                                       65, 145 + pulse * 3, 210);
                    }
                }

                /* Draw each universe as a tiny world inside a glowing sphere. */
                for (node = 0; node < visible; ++node) {
                    int radius = ur[node];
                    int reveal = phase == 1 && node > 3 ?
                                 (tick - 120 - (node - 3) * 30) / 2 : radius;
                    if (reveal < 3) continue;
                    if (reveal > radius) reveal = radius;
                    for (row = -reveal; row <= reveal; ++row) {
                        int half = reveal - (row < 0 ? -row : row);
                        int yy = uy[node] + row;
                        q = scene_rect(q, ux[node]-half, yy, half*2+1, 2,
                                       cr[node]/3, cg[node]/3, cb[node]/3);
                    }
                    /* Bright planetary core and tiny star systems inside each orb. */
                    q = scene_rect(q, ux[node]-2, uy[node]-2, 5, 5,
                                   225, 240, 255);
                    q = scene_rect(q, ux[node]-reveal/2, uy[node]-reveal/3,
                                   3, 3, cr[node], cg[node], cb[node]);
                    q = scene_rect(q, ux[node]+reveal/3, uy[node]+reveal/3,
                                   2, 2, 245, 235, 190);
                    q = scene_rect(q, ux[node]-reveal-2, uy[node]-reveal-2,
                                   4, 4, cr[node], cg[node], cb[node]);
                }
                if (phase == 1)
                    q = scene_text(q, 155, 390, "ONE CHOICE. MANY POSSIBLE WORLDS.", 1,
                                   165, 220, 245);
                else
                    q = scene_text(q, 183, 390, "THE MULTIVERSE", 1,
                                   185, 225, 255);
            }
        }

        if (phase >= 3) {
            int wing_inset = tick < 300 ? (300 - tick) / 5 : 0;
            int wing_y = 175 + ((anim_tick % 20 < 10) ? 0 : 1);
            /* Left and right wings unfold from the centre. */
            for (i = 0; i < 6; ++i) {
                int span = 18 + i * 12 - wing_inset;
                if (span > 0) {
                    q = scene_rect(q, 256 - span, wing_y - i * 8,
                                   span, 3, 90, 190, 220);
                    q = scene_rect(q, 256, wing_y - i * 8,
                                   span, 3, 90, 190, 220);
                }
            }
            /* Bright golden infinity: two unmistakable connected loops. */
            {
                static const short ix[32] = {
                    0,8,18,30,42,50,54,50,42,30,18,8,0,-8,-18,-30,
                    -42,-50,-54,-50,-42,-30,-18,-8,0,8,18,30,42,50,54,50
                };
                static const short iy[32] = {
                    0,-9,-16,-18,-12,0,13,25,32,34,28,16,0,16,28,34,
                    32,25,13,0,-12,-18,-16,-9,0,-9,-16,-18,-12,0,13,25
                };
                int p;
                for (p = 0; p < 32; ++p) {
                    int x = 256 + ix[p];
                    int y = 211 + iy[p];
                    q = scene_rect(q, x-5, y-5, 10, 10, 255, 205, 35);
                    q = scene_rect(q, x-2, y-2, 4, 4, 255, 245, 150);
                }
                /* A warm solar corona makes the gold mark visible against space. */
                q = scene_rect(q, 198, 205, 116, 2, 115, 80, 18);
                q = scene_rect(q, 201, 246, 110, 2, 115, 80, 18);
            }

            /* Halo above the emblem. */
            q = scene_rect(q, 232, 151, 48, 3, 210, 190, 125);
            q = scene_rect(q, 224, 155, 7, 3, 210, 190, 125);
            q = scene_rect(q, 281, 155, 7, 3, 210, 190, 125);

            /* Small, restrained maple-leaf mark beneath the infinity. */
            q = scene_rect(q, 254, 246, 5, 5, 210, 175, 112);
            q = scene_rect(q, 248, 251, 17, 4, 210, 175, 112);
            q = scene_rect(q, 255, 255, 4, 8, 210, 175, 112);
        }

        if (phase == 3) {
            q = scene_text(q, 151, 292, "Q U A N T U M   A N G E L", 2,
                           235, 246, 255);
            q = scene_text(q, 176, 333, "INFINITE WORLDS. ONE SYSTEM.", 1,
                           150, 220, 235);
            q = scene_text(q, 194, 382, "PS2 TEST EDITION", 1,
                           210, 185, 125);
        }

        q = draw_finish(q);
        dma_channel_send_normal(DMA_CHANNEL_GIF, packet->data,
                                q - packet->data, 0, 0);
        draw_wait_finish();
        graph_wait_vsync();
    }
}

static void draw_opening_cinematic(int step)
{
    scr_clear();
    scr_printf("ASH INFINITE JOURNEY\n");
    scr_printf("====================\n\n");
    if (step == 0) {
        scr_printf("A WORLD OF WONDERS\n\n");
        scr_printf("Across a world filled with Pokemon,\n");
        scr_printf("every path holds a story waiting to begin.\n\n");
        scr_printf("Distant towns glow beneath the morning sun.\n");
        scr_printf("Somewhere, a new Trainer is about to wake...\n");
    } else if (step == 1) {
        scr_printf("A FIRST FRIEND\n\n");
        scr_printf("In a little town called Pallet,\n");
        scr_printf("a young Trainer prepares for a great journey.\n\n");
        scr_printf("A loyal partner will stand beside them,\n");
        scr_printf("through victories, surprises and hard days.\n");
    } else if (step == 2) {
        scr_printf("THE WORLD IS ALIVE\n\n");
        scr_printf("Beyond the town are winding roads,\n");
        scr_printf("deep forests and people with stories of their own.\n\n");
        scr_printf("Every choice can leave a mark.\n");
        scr_printf("Every friendship can become a memory.\n");
    } else {
        scr_printf("YOUR JOURNEY STARTS HERE\n\n");
        scr_printf("Meet new friends. Discover Pokemon.\n");
        scr_printf("Explore, learn, laugh and grow together.\n\n");
        scr_printf("The next chapter belongs to you.\n");
    }
    scr_printf("\n\nCROSS / START: Continue    TRIANGLE: Skip");
}

static void draw_live_title(int frame, int selection, int has_save, int options, int battle_style)
{
    int i;
    (void)frame;
    scr_clear();
    scr_printf("\n");
    scr_printf("             P O K E M O N\n");
    scr_printf("       =================================\n");
    scr_printf("             ASH: INFINITE JOURNEY\n");
    scr_printf("             A WORLD OF FRIENDS\n\n");
    scr_printf("                  .-=====-.\n");
    scr_printf("                .'  _____  '.\n");
    scr_printf("               /   /     \\   \\\n");
    scr_printf("              |   |       |   |\n");
    scr_printf("              |---|-------|---|\n");
    scr_printf("              |   |       |   |\n");
    scr_printf("               \\   \\_____/   /\n");
    scr_printf("                '.         .'\n");
    scr_printf("                  '-=====-'\n\n");
    scr_printf("          Pikachu and friends await...\n\n");
    for (i = 0; i < 3; ++i)
        scr_printf("%s %s\n", selection == i ? ">" : " ",
                   i == 0 ? "NEW JOURNEY" : (i == 1 ? "CONTINUE JOURNEY" : "OPTIONS"));
    if (!has_save)
        scr_printf("  Continue is unavailable until a journey is saved.\n");
    if (options) {
        scr_printf("\nOPTIONS PREVIEW\n");
        scr_printf("Sound: planned | Display: PS2 text prototype\n");
        scr_printf("BATTLE STYLE: %s\n", battle_style == 0 ? "AURORA CLASSIC 2D" : "3D BATTLES");
        scr_printf("LEFT / RIGHT: Change battle style\n");
        scr_printf("Controls: D-pad move, R2 walk/run, L3 Pokedex, Cross confirm, Circle interact\n");
    }
    scr_printf("\nCreated by TJ Northeast\n");
    scr_printf("PS2 FAN TEST EDITION\n");
    scr_printf("\nD-PAD: Select   CROSS: Confirm   START: Confirm");
}
static void draw_pause_menu(void)
{
    static framebuffer_t frame;
    static zbuffer_t z;
    static packet_t *packet = NULL;
    static int initialized = 0;
    qword_t *q;

    if (!initialized) {
        frame.width = 512;
        frame.height = 448;
        frame.mask = 0;
        frame.psm = GS_PSM_32;
        frame.address = graph_vram_allocate(frame.width, frame.height,
                                            frame.psm, GRAPH_ALIGN_PAGE);
        if (frame.address < 0) {
            scr_clear();
            scr_printf("PAUSE DISPLAY INITIALIZATION FAILED\n");
            return;
        }
        z.enable = 0;
        z.address = 0;
        z.mask = 0;
        z.zsm = 0;
        packet = packet_init(512, PACKET_NORMAL);
        if (!packet) {
            scr_clear();
            scr_printf("PAUSE DISPLAY PACKET ALLOCATION FAILED\n");
            return;
        }
        dma_channel_initialize(DMA_CHANNEL_GIF, NULL, 0);
        dma_channel_fast_waits(DMA_CHANNEL_GIF);
        graph_initialize(frame.address, frame.width, frame.height,
                         frame.psm, 0, 0);
        initialized = 1;
    }

    q = packet->data;
    q = draw_setup_environment(q, 0, &frame, &z);
    /* QUANTUM ANGEL pause interface: midnight-blue glass, cyan edges and gold accents. */
    q = scene_rect(q, 0, 0, 512, 448, 5, 10, 25);
    q = scene_rect(q, 12, 12, 488, 424, 18, 34, 62);
    q = scene_rect(q, 16, 16, 480, 416, 7, 17, 36);
    q = scene_rect(q, 24, 24, 464, 58, 22, 55, 83);
    q = scene_rect(q, 24, 24, 464, 3, 76, 210, 218);
    q = scene_rect(q, 24, 79, 464, 3, 224, 180, 91);
    q = scene_text(q, 42, 42, "ASH INFINITE JOURNEY", 2, 235, 245, 255);
    q = scene_text(q, 42, 105, "PAUSED", 3, 255, 221, 139);
    q = scene_text(q, 42, 150, "YOUR ADVENTURE IS SAFE", 1, 164, 207, 222);

    /* Stylized infinity mark. */
    q = scene_rect(q, 382, 118, 18, 4, 70, 210, 218);
    q = scene_rect(q, 374, 122, 4, 10, 70, 210, 218);
    q = scene_rect(q, 378, 132, 8, 4, 70, 210, 218);
    q = scene_rect(q, 386, 128, 8, 4, 70, 210, 218);
    q = scene_rect(q, 394, 122, 4, 10, 70, 210, 218);
    q = scene_rect(q, 398, 118, 18, 4, 70, 210, 218);

    q = scene_rect(q, 34, 190, 444, 54, 32, 75, 100);
    q = scene_rect(q, 34, 190, 4, 54, 255, 211, 119);
    q = scene_text(q, 54, 210, "CROSS OR START  RESUME JOURNEY", 1, 255, 255, 255);
    q = scene_rect(q, 34, 256, 444, 42, 17, 39, 65);
    q = scene_text(q, 54, 272, "TRIANGLE  RESUME JOURNEY", 1, 194, 220, 235);
    q = scene_rect(q, 34, 310, 444, 2, 57, 111, 139);
    q = scene_text(q, 42, 332, "L3  POKEDEX", 1, 131, 222, 220);
    q = scene_text(q, 250, 332, "L1  PARTY", 1, 131, 222, 220);
    q = scene_text(q, 42, 374, "ASH AND PIKACHU ARE WAITING", 1, 224, 232, 240);
    q = scene_text(q, 42, 402, "QUANTUM ANGEL  INFINITE WORLDS", 1, 255, 211, 119);
    q = draw_finish(q);
    dma_channel_send_normal(DMA_CHANNEL_GIF, packet->data,
                            q - packet->data, 0, 0);
    draw_wait_finish();
    graph_wait_vsync();
}


/* Temporary 32-bit-inspired Pokémon adventure intro.
 * This is an original in-engine pixel-art sequence, not ripped anime footage. */
static qword_t *draw_intro_ash(qword_t *q, int x, int y, int pose)
{
    /* Chunky handheld-era silhouette, with cap, hair, jacket and shoes. */
    q = scene_rect(q, x + 8, y, 18, 5, 205, 54, 42);
    q = scene_rect(q, x + 3, y + 4, 29, 5, 188, 42, 35);
    q = scene_rect(q, x + 12, y + 2, 10, 3, 245, 245, 235);
    q = scene_rect(q, x + 7, y + 9, 5, 5, 35, 42, 55);
    q = scene_rect(q, x + 11, y + 9, 16, 15, 236, 183, 139);
    q = scene_rect(q, x + 25, y + 13, 5, 8, 236, 183, 139);
    q = scene_rect(q, x + 9, y + 10, 5, 4, 25, 35, 45);
    q = scene_rect(q, x + 21, y + 10, 4, 4, 25, 35, 45);
    q = scene_rect(q, x + 14, y + 18, 8, 2, 165, 75, 65);
    q = scene_rect(q, x + 7, y + 24, 24, 19, 45, 105, 190);
    q = scene_rect(q, x + 10, y + 25, 6, 12, 238, 238, 226);
    q = scene_rect(q, x + 17, y + 25, 4, 12, 238, 238, 226);
    q = scene_rect(q, x + 5, y + 29, 5, 13, 236, 183, 139);
    q = scene_rect(q, x + 29, y + 29, 5, 13, 236, 183, 139);
    q = scene_rect(q, x + 8, y + 43, 10, 12, 48, 55, 72);
    q = scene_rect(q, x + 20, y + 43, 10, 12, 48, 55, 72);
    q = scene_rect(q, x + 5, y + 54, 14, 5, 235, 235, 226);
    q = scene_rect(q, x + 19, y + 54, 14, 5, 235, 235, 226);
    q = scene_rect(q, x + 7, y + 57, 12, 2, 45, 48, 55);
    q = scene_rect(q, x + 21, y + 57, 12, 2, 45, 48, 55);
    if (pose) q = scene_rect(q, x + 31, y + 28, 8, 5, 236, 183, 139);
    return q;
}

static qword_t *draw_intro_pikachu(qword_t *q, int x, int y, int frame)
{
    /* Ears, dark tips, cheeks and a stepped lightning-bolt tail. */
    q = scene_rect(q, x + 5, y + 1, 7, 19, 238, 190, 42);
    q = scene_rect(q, x + 25, y + 2, 7, 18, 238, 190, 42);
    q = scene_rect(q, x + 5, y, 7, 5, 35, 35, 38);
    q = scene_rect(q, x + 25, y + 1, 7, 5, 35, 35, 38);
    q = scene_rect(q, x + 8, y + 8, 23, 25, 246, 207, 65);
    q = scene_rect(q, x + 4, y + 17, 6, 8, 226, 65, 58);
    q = scene_rect(q, x + 30, y + 17, 6, 8, 226, 65, 58);
    q = scene_rect(q, x + 12, y + 15, 3, 4, 28, 30, 34);
    q = scene_rect(q, x + 24, y + 15, 3, 4, 28, 30, 34);
    q = scene_rect(q, x + 18, y + 23, 4, 3, 75, 45, 38);
    q = scene_rect(q, x + 12, y + 29, 5, 3, 235, 178, 55);
    q = scene_rect(q, x + 23, y + 29, 5, 3, 235, 178, 55);
    q = scene_rect(q, x + 28, y + 29, 8, 5, 246, 207, 65);
    q = scene_rect(q, x + 35, y + 25, 7, 5, 190, 49, 42);
    q = scene_rect(q, x + 41, y + 19, 7, 7, 190, 49, 42);
    q = scene_rect(q, x + 45, y + 14, 8, 7, 190, 49, 42);
    if ((frame % 24) < 4) {
        q = scene_rect(q, x + 1, y + 12, 4, 4, 255, 235, 120);
        q = scene_rect(q, x + 36, y + 9, 4, 4, 255, 235, 120);
    }
    return q;
}

static qword_t *draw_intro_pokeball(qword_t *q, int x, int y, int radius)
{
    q = scene_rect(q, x, y, radius * 2, radius, 218, 55, 50);
    q = scene_rect(q, x, y + radius, radius * 2, radius, 232, 235, 226);
    q = scene_rect(q, x, y + radius - 2, radius * 2, 4, 35, 43, 55);
    q = scene_rect(q, x + radius - 4, y + radius - 4, 8, 8, 35, 43, 55);
    q = scene_rect(q, x + radius - 2, y + radius - 2, 4, 4, 245, 245, 235);
    return q;
}

static void draw_retro_new_game_intro_8bit(void)
{
    static framebuffer_t frame;
    static zbuffer_t z;
    packet_t *packet;
    int tick;
    int initialized = 0;
    unsigned short previous = 0xFFFF;

    frame.width = 512;
    frame.height = 448;
    frame.mask = 0;
    frame.psm = GS_PSM_32;
    frame.address = graph_vram_allocate(frame.width, frame.height,
                                        frame.psm, GRAPH_ALIGN_PAGE);
    if (frame.address < 0) return;
    z.enable = 0;
    z.address = 0;
    z.mask = 0;
    z.zsm = 0;
    packet = packet_init(512, PACKET_NORMAL);
    if (!packet) return;
    dma_channel_initialize(DMA_CHANNEL_GIF, NULL, 0);
    dma_channel_fast_waits(DMA_CHANNEL_GIF);
    graph_initialize(frame.address, frame.width, frame.height,
                     frame.psm, 0, 0);
    initialized = 1;

    for (tick = 0; initialized && tick < 600; ++tick) {
        qword_t *q = packet->data;
        int scene = tick / 100;
        int local = tick % 100;
        int drift = (local < 50) ? local / 5 : (100 - local) / 5;
        int i;
        int state = padGetState(0, 0);
        if (state == PAD_STATE_STABLE) {
            struct padButtonStatus buttons;
            if (padRead(0, 0, &buttons) > 0) {
                int skip = (!(buttons.btns & PAD_TRIANGLE) && (previous & PAD_TRIANGLE)) ||
                           (!(buttons.btns & PAD_START) && (previous & PAD_START));
                previous = buttons.btns;
                if (skip) break;
            }
        }

        q = draw_setup_environment(q, 0, &frame, &z);
        if (scene == 0) {
            q = scene_rect(q, 0, 0, 512, 448, 5, 10, 35);
            for (i = 0; i < 42; ++i) {
                int sx = (i * 83 + tick * (i % 3 + 1)) % 512;
                int sy = (i * 47 + 19) % 420;
                q = scene_rect(q, sx, sy, 2, 2, 180 + (i % 3) * 20,
                               190 + (i % 2) * 25, 230);
            }
            q = draw_intro_pokeball(q, 230 - drift, 170 - drift, 24 + drift);
            q = scene_text(q, 105, 365, "A WORLD OF POKEMON", 2, 205, 235, 170);
        } else if (scene == 1) {
            int cloud = (tick * 2) % 620 - 90;
            int leaf = (tick * 3) % 512;
            int sway = (tick / 8) % 2;
            int critter = (tick * 2) % 570 - 35;
            /* Bright morning sky, distant hills and layered grass. */
            q = scene_rect(q, 0, 0, 512, 285, 96, 177, 225);
            q = scene_rect(q, 0, 230, 512, 85, 111, 174, 135);
            q = scene_rect(q, 0, 285, 512, 163, 76, 157, 83);
            q = scene_rect(q, 0, 310, 512, 138, 55, 132, 73);
            /* Slow drifting clouds and a warm sun. */
            q = scene_rect(q, 420, 48, 35, 35, 255, 220, 115);
            q = scene_rect(q, cloud, 88, 55, 14, 235, 245, 245);
            q = scene_rect(q, cloud + 16, 76, 65, 13, 245, 250, 250);
            q = scene_rect(q, (cloud + 260) % 600 - 60, 125, 70, 12, 235, 245, 245);
            /* Town path leading toward the player's first adventure. */
            q = scene_rect(q, 200, 285, 120, 163, 190, 166, 116);
            q = scene_rect(q, 220, 285, 80, 163, 207, 184, 133);
            /* Left cottage: roof, timber trim, door and lit windows. */
            q = scene_rect(q, 58, 190, 120, 105, 230, 211, 160);
            q = scene_rect(q, 45, 175, 145, 25, 173, 70, 58);
            q = scene_rect(q, 54, 183, 128, 7, 205, 92, 68);
            q = scene_rect(q, 72, 215, 27, 27, 112, 177, 205);
            q = scene_rect(q, 75, 218, 21, 21, 255, 232, 155);
            q = scene_rect(q, 135, 228, 28, 67, 135, 79, 53);
            q = scene_rect(q, 140, 235, 18, 4, 220, 180, 100);
            /* Right home with porch and roof shadow. */
            q = scene_rect(q, 260, 215, 105, 80, 235, 226, 190);
            q = scene_rect(q, 248, 198, 130, 20, 172, 73, 57);
            q = scene_rect(q, 268, 225, 28, 26, 255, 232, 155);
            q = scene_rect(q, 272, 229, 20, 18, 112, 177, 205);
            q = scene_rect(q, 322, 245, 24, 50, 135, 79, 53);
            /* Pixel trees, trunks and layered leafy crowns. */
            q = scene_rect(q, 20, 250, 12, 65, 104, 69, 43);
            q = scene_rect(q, 0, 205, 55, 52, 45, 125, 67);
            q = scene_rect(q, 8, 188, 39, 35, 62, 151, 77);
            q = scene_rect(q, 405, 252, 14, 68, 104, 69, 43);
            q = scene_rect(q, 380, 198, 65, 65, 45, 125, 67);
            q = scene_rect(q, 390, 180, 45, 42, 62, 151, 77);
            q = scene_rect(q, 455, 280, 10, 42, 104, 69, 43);
            q = scene_rect(q, 438, 245, 48, 42, 45, 125, 67);
            /* A small pond glimmers at the edge of town. */
            q = scene_rect(q, 432, 337, 70, 35, 45, 112, 166);
            q = scene_rect(q, 439, 342, 56, 23, 65, 157, 197);
            q = scene_rect(q, 445 + (tick % 24), 347 + ((tick / 4) % 8), 9, 2, 180, 225, 235);
            q = scene_rect(q, 452 + ((tick * 3) % 31), 359, 5, 2, 205, 235, 240);
            q = scene_rect(q, 430, 374, 74, 4, 42, 120, 67);
            /* Breezy canopy pixels make the trees gently sway. */
            q = scene_rect(q, 2 - sway, 198, 12, 7, 74, 164, 82);
            q = scene_rect(q, 42 + sway, 210, 10, 8, 74, 164, 82);
            q = scene_rect(q, 386 + sway, 190, 12, 7, 74, 164, 82);
            q = scene_rect(q, 432 - sway, 208, 12, 8, 74, 164, 82);
            q = scene_rect(q, 442 + sway, 250, 8, 6, 74, 164, 82);
            /* Original tiny sky critters flutter across the distant town. */
            q = scene_rect(q, critter, 157 + (tick % 5), 8, 4, 48, 85, 125);
            q = scene_rect(q, critter + 3, 153 + (tick % 5), 3, 3, 48, 85, 125);
            q = scene_rect(q, critter + 8, 158 + (tick % 5), 5, 2, 235, 190, 85);
            q = scene_rect(q, critter + 18, 175 - (tick % 7), 6, 4, 210, 115, 155);
            q = scene_rect(q, critter + 22, 172 - (tick % 7), 3, 3, 245, 205, 225);
            q = scene_rect(q, critter + 26, 175 - (tick % 7), 6, 4, 210, 115, 155);
            /* Tiny flowers and drifting leaf pixels add gentle movement. */
            for (i = 0; i < 12; ++i) {
                int fx = (i * 43 + 18) % 500;
                int fy = 320 + (i * 17) % 95;
                q = scene_rect(q, fx, fy, 4, 4, (i % 2) ? 255 : 245,
                               (i % 2) ? 225 : 130, 170);
            }
            q = scene_rect(q, leaf, 302 + (leaf % 31), 4, 4, 205, 225, 115);
            q = scene_text(q, 165, 55, "A QUIET TOWN...", 3, 255, 255, 245);
            q = scene_text(q, 125, 390, "THE JOURNEY STARTS HERE", 2, 255, 245, 190);
        } else if (scene == 2) {
            q = scene_rect(q, 0, 0, 512, 448, 101, 177, 225);
            q = scene_rect(q, 0, 330, 512, 118, 73, 151, 82);
            q = scene_rect(q, 0, 350, 512, 98, 53, 126, 68);
            q = draw_intro_ash(q, 155 + drift, 245, local / 8);
            q = draw_intro_pikachu(q, 245 - drift, 267, tick);
            q = scene_text(q, 120, 70, "A FIRST PARTNER", 2, 255, 255, 245);
            q = scene_text(q, 145, 395, "A BOND BEGINS", 2, 255, 240, 170);
        } else if (scene == 3) {
            q = scene_rect(q, 0, 0, 512, 448, 37, 52, 92);
            q = scene_rect(q, 0, 310, 512, 138, 55, 103, 88);
            q = draw_intro_ash(q, 90 + drift, 250, 1);
            q = draw_intro_pikachu(q, 160 + drift, 280, tick);
            q = scene_rect(q, 345, 245, 22, 70, 30, 32, 43);
            q = scene_rect(q, 335, 230, 42, 25, 30, 32, 43);
            q = scene_rect(q, 385, 252, 22, 65, 30, 32, 43);
            q = scene_rect(q, 378, 235, 38, 24, 30, 32, 43);
            q = scene_text(q, 85, 65, "THE WORLD AWAITS", 2, 255, 230, 175);
            q = scene_text(q, 125, 395, "EVERY DAY IS AN ADVENTURE", 1, 245, 245, 245);
        } else if (scene == 4) {
            q = scene_rect(q, 0, 0, 512, 448, 23, 42, 78);
            q = scene_rect(q, 0, 330, 512, 118, 47, 111, 82);
            q = draw_intro_ash(q, 70, 245, 1);
            q = draw_intro_pikachu(q, 145, 270, tick);
            q = draw_intro_pokeball(q, 250 + drift, 265 - drift, 22);
            q = scene_rect(q, 355, 285, 30, 30, 92, 172, 80);
            q = scene_rect(q, 362, 265, 16, 20, 92, 172, 80);
            q = scene_text(q, 115, 65, "FRIENDS TO MEET", 2, 255, 255, 245);
            q = scene_text(q, 110, 395, "A WHOLE WORLD TO EXPLORE", 1, 245, 240, 190);
        } else {
            q = scene_rect(q, 0, 0, 512, 448, 7, 17, 48);
            for (i = 0; i < 32; ++i) {
                int sx = (i * 71 + tick) % 512;
                int sy = (i * 53 + 17) % 420;
                q = scene_rect(q, sx, sy, 2, 2, 140, 175, 220);
            }
            q = draw_intro_ash(q, 95, 255, 1);
            q = draw_intro_pikachu(q, 170, 280, tick);
            q = scene_text(q, 245, 155, "ASH: INFINITE", 3, 255, 220, 65);
            q = scene_text(q, 245, 215, "JOURNEY", 3, 245, 245, 245);
            q = scene_text(q, 245, 280, "A WORLD OF FRIENDS", 1, 255, 220, 65);
            q = scene_text(q, 100, 395, "PRESS START TO SKIP", 1, 185, 205, 230);
        }
        q = draw_finish(q);
        dma_channel_send_normal(DMA_CHANNEL_GIF, packet->data,
                                q - packet->data, 0, 0);
        draw_wait_finish();
        graph_wait_vsync();
    }
}

/* New Game now uses the in-engine animated pixel-art sequence above.
 * It is an original 8-bit-era tribute, not a copy of Nintendo's opening
 * footage or music. Restore the text console before returning to the game. */
static void play_retro_new_game_intro(void)
{
    draw_retro_new_game_intro_8bit();
    init_scr();
    scr_clear();
}

int main(void)
{
    int region = REGION_PALLET;
    int player_x = PLAYER_START_X;
    int player_z = PLAYER_START_Z;
    int connected = 0;
    int in_battle = 0;
    int trainer_battle = 0;
    int trainer_id = 0;
    unsigned int route1_trainer_wins = 0, route2_trainer_wins = 0;
    int battle_clock = 0, enemy_clock = 0, dodge_ticks = 0;
    int wild_poisoned = 0;
    int strategy_mode = 0, strategy_bonus = 0, shield_ready = 0, scare_ready = 0;
    int scene_active = 0;
    int scene_step = 0;
    int scene_type = 0;
    int spearow_story_seen = 0;
    int title_frame = 0;
    int title_selection = 0;
    int title_options = 0;
    int battle_style = 0; /* 0 = Aurora Classic 2D, 1 = 3D battle prototype */
    int classic_menu_selection = 0;
    int classic_enemy_pending = 0;
    int friendship_achievement = 0;
    int brock_achievement = 0;
    int lucy_achievement = 0;
    int lucy_relationship = 0;
    int brock_comedy_count = 0;
    int friendship_memory = 0;
    int save_available = 0;
    int achievement_save_available = 0;
    int achievement_screen = 0;
    int pause_screen = 0;
    int achievement_room = 0;
    int room_selection = 0;
    int party_screen = 0;
    int shop_screen = 0;
    int shop_selection = 0;
    int conversation_screen = 0, conversation_target = 0, conversation_selection = 0;
    unsigned int pokemon_bond[PARTY_CAPACITY] = {0,0,0,0,0,0};
    unsigned int pokemon_memory[PARTY_CAPACITY] = {0,0,0,0,0,0};
    unsigned int wild_trust[8] = {0,0,0,0,0,0,0,0};
    int craft_screen=0, craft_selection=0;
    int money = 3000;
    int potions = 0;
    int antidotes = 0;
    int food_packs = 0;
    int hygiene_kits = 0;
    int home_crates = 0;
    int berries=0,herbs=0,fiber=0,wood=0,mushrooms=0,ore=0;
    int party_selection = 0;
    int dex_screen = 0;
    int dex_selection = 0;
    int dex_model = DEX_MODEL_KANTO;
    unsigned int dex_seen = 0;
    unsigned int dex_caught = 0;
    unsigned int achievement_mask = 0;
    int battle_victories = 0;
    int battle_escapes = 0;
    int pending_choice = 0;
    int helped_villager = 0;
    int declined_villager = 0;
    int village_trust = 0;
    int player_hp = pokemon_max_hp_for_level(1, pokemon_level[0]);
    int wild_hp = 10;
    int wild_species_id = 2;
    int party_count = 0;
    int capture_balls = 5;
    unsigned int party_species[PARTY_CAPACITY] = {0, 0, 0, 0, 0, 0};
    unsigned int party_individual_id[PARTY_CAPACITY] = {0,0,0,0,0,0};
    unsigned int next_individual_id = 1;
    unsigned short previous_buttons = 0xFFFF;
    int sprint_toggle = 0;
    int movement_clock = 0;
    const char *message = "Welcome to the village. Explore and meet its landmarks.";

    /* Initialize the proven text display before loading game data. */
    init_scr();
    scr_clear();
    scr_printf("ASH: INFINITE JOURNEY\\nBOOT CHECK 1: DISPLAY READY\\n");
    DelayThread(500000);

    scr_printf("BOOT CHECK 2: LOADING SAVE DATA\\n");
    battle_style = load_battle_style();
    save_available = load_game(&helped_villager, &declined_villager,
                                &village_trust, &lucy_relationship, &brock_comedy_count,
                                &friendship_memory, &battle_victories,
                                &battle_escapes);
    scr_printf("BOOT CHECK 3: GAME SAVE READ\\n");
    achievement_save_available = load_achievements(&achievement_mask);
    scr_printf("BOOT CHECK 4: ACHIEVEMENTS READ\\n");
    if (!load_trainer_progress(&route1_trainer_wins, &route2_trainer_wins))
        save_trainer_progress(0, 0);
    scr_printf("BOOT CHECK 5: TRAINER DATA READ\\n");
    if (!load_dex(&dex_model, &dex_seen, &dex_caught)) {
        dex_model = DEX_MODEL_KANTO;
        dex_seen = 1u;
        dex_caught = 1u; /* Ash's starter Pikachu is already registered. */
        save_dex(dex_model, dex_seen, dex_caught);
    }
    scr_printf("BOOT CHECK 6: POKEDEX READ\\n");
    if (!load_world(&region, &player_x, &player_z))
        save_world(region, player_x, player_z);
    /* A saved position beyond Pallet Town means this first-entry story has
       already been reached in an earlier session. */
    spearow_story_seen = region >= REGION_ROUTE1;
    scr_printf("BOOT CHECK 7: WORLD DATA READ\\n");
    if (!load_shop(&money, &potions, &antidotes, &food_packs, &hygiene_kits, &home_crates, &berries, &herbs, &fiber, &wood, &mushrooms, &ore)) {
        money = 3000;
        potions = antidotes = food_packs = hygiene_kits = home_crates = 0;
        save_shop(money, potions, antidotes, food_packs, hygiene_kits, home_crates, berries, herbs, fiber, wood, mushrooms, ore);
    }
    scr_printf("BOOT CHECK 8: SHOP DATA READ\\n");
    if (!load_party(&party_count, party_species, party_individual_id, &next_individual_id, &capture_balls)) {
        party_count = 1;
        party_species[0] = 1; /* Pikachu joins the first journey. */
        party_individual_id[0] = next_individual_id++;
        capture_balls = 5;
        save_party(party_count, party_species, party_individual_id, next_individual_id, capture_balls);
    }
    for (int i = 0; i < PARTY_CAPACITY; ++i) {
        pokemon_quick_pp[i] = 35;
        pokemon_power_pp[i] = 25;
    }
    load_move_pp(party_individual_id);
    save_move_pp(party_individual_id);
    for (int i = 0; i < PARTY_CAPACITY; ++i) {
        pokemon_level[i] = i < party_count ? 5u : 0u;
        pokemon_exp[i] = 0;
        pokemon_hp[i] = i < party_count ? pokemon_max_hp_for_level((int)party_species[i], pokemon_level[i]) : 0;
    }
    load_pokemon_levels(party_individual_id);
    save_pokemon_levels(party_individual_id);
    for (int i = 0; i < PARTY_CAPACITY; ++i) if (party_individual_id[i] == 0) { pokemon_level[i] = 0; pokemon_exp[i] = 0; }
    load_pokemon_hp(party_individual_id, party_species);
    player_hp = pokemon_hp[0];
    save_pokemon_hp(party_individual_id, party_species);
    scr_printf("BOOT CHECK 9: PARTY DATA READ\\n");
    if (!load_bonds(party_individual_id, party_species, pokemon_bond, pokemon_memory, wild_trust))
        save_bonds(party_individual_id, pokemon_bond, pokemon_memory, wild_trust);
    friendship_achievement = (achievement_mask & ACH_FRIENDSHIP) ? 1 : 0;
    brock_achievement = (achievement_mask & ACH_BROCK_COMEDY) ? 1 : 0;
    lucy_achievement = (achievement_mask & ACH_LUCY_HEART) ? 1 : 0;
    message = save_available ?
        "Adventure save loaded. Achievement archive is separate." :
        "New journey or no valid adventure save found.";

    scr_printf("BOOT CHECK 10: BOND DATA READ\nBOOT CHECK 11: LOADING CONTROLLER DRIVERS\n");
    DelayThread(500000);
    SifInitRpc(0);
    SifLoadFileInit();
    int sio2_result = SifLoadModule("rom0:SIO2MAN", 0, NULL);
    scr_printf("BOOT CHECK 11A: SIO2MAN %d\n", sio2_result);
    int padman_result = SifLoadModule("rom0:PADMAN", 0, NULL);
    scr_printf("BOOT CHECK 11B: PADMAN %d\n", padman_result);
    padInit(0);
    scr_printf("BOOT CHECK 11C: PAD INIT RETURNED\n");
    DelayThread(500000);
    scr_printf("BOOT CHECK 11D: BEFORE PORT OPEN\n");
    DelayThread(500000);
    int pad_open_result = padPortOpen(0, 0, padBuf);
    scr_printf("BOOT CHECK 12: PORT OPEN RETURNED %d\n", pad_open_result);
    DelayThread(1000000);

    /* Play the identity sequence, then explicitly restore the PS2 text console.
     * The GS intro leaves its own framebuffer active, so merely clearing the
     * text buffer can leave the final "JOURNEY CONTINUES" frame on screen. */
    /* QUANTUM ANGEL boot animation temporarily disabled for stability testing.
     * Keep the implementation intact so it can be restored with one switch. */
#define AIJ_ENABLE_QUANTUM_BOOT_ANIMATION 0
#if AIJ_ENABLE_QUANTUM_BOOT_ANIMATION
    draw_quantum_boot_animation();
#endif
    play_opening_video();
    init_scr();
    scr_clear();

    /* Go directly to the title menu after the intro. This avoids a second,
     * controller-gated story page that can look like a frozen startup screen. */

    /* Standalone title prompt, before New Journey / Continue / Options. */
    {
        int prompt_drawn = 0;
        int prompt_armed = 0;
        unsigned short prompt_previous = 0xFFFF;
        for (;;) {
            int state = padGetState(0, 0);
            if (!prompt_drawn) {
                scr_clear();
                scr_printf("\n\n");
                scr_printf("          P O K E M O N\n");
                scr_printf("     ============================\n");
                scr_printf("          ASH: INFINITE JOURNEY\n\n");
                scr_printf("             .-=====-.\n");
                scr_printf("           .'  _____  '.\n");
                scr_printf("          /   /     \\   \\\n");
                scr_printf("         |   |       |   |\n");
                scr_printf("         |---|-------|---|\n");
                scr_printf("         |   |       |   |\n");
                scr_printf("          \\   \\_____/   /\n");
                scr_printf("           '.         .'\n");
                scr_printf("             '-=====-'\n\n");
                scr_printf("       Pikachu and friends await...\n\n");
                scr_printf("\n\n");
                scr_printf("          PRESS START\n");
                scr_printf("       CROSS: Continue\n");
                scr_printf("\n\n");
                scr_printf("       Created by TJ Northeast\n");
                scr_printf("          PS2 FAN TEST EDITION\n");
                prompt_drawn = 1;
            }
            if (state == PAD_STATE_FINDCTP1) {
                padSetMainMode(0, 0, PAD_MMODE_DUALSHOCK, PAD_MMODE_LOCK);
            } else if (state == PAD_STATE_STABLE) {
                struct padButtonStatus buttons;
                if (padRead(0, 0, &buttons) > 0) {
                    const unsigned short prompt_buttons = PAD_START | PAD_CROSS;
                    if (!prompt_armed) {
                        if ((buttons.btns & prompt_buttons) == prompt_buttons) {
                            prompt_armed = 1;
                            prompt_previous = buttons.btns;
                        }
                    } else {
                        int confirm =
                            (!(buttons.btns & PAD_START) && (prompt_previous & PAD_START)) ||
                            (!(buttons.btns & PAD_CROSS) && (prompt_previous & PAD_CROSS));
                        prompt_previous = buttons.btns;
                        if (confirm) break;
                    }
                }
            }
            DelayThread(16000);
        }
    }

    /* Title input is armed only after the intro's skip/confirm buttons
       have been released. This prevents the intro skip press from choosing
       the first title option automatically. */
    {
    unsigned short title_previous = 0xFFFF;
    int title_dirty = 1;
    int title_input_armed = 0;
    for (;;) {
        int state = padGetState(0, 0);
        int confirm = 0;
        if (state == PAD_STATE_FINDCTP1) {
            padSetMainMode(0, 0, PAD_MMODE_DUALSHOCK, PAD_MMODE_LOCK);
        } else if (state == PAD_STATE_STABLE) {
            struct padButtonStatus buttons;
            if (padRead(0, 0, &buttons) > 0) {
                if (!title_input_armed) {
                    const unsigned short intro_buttons = PAD_START | PAD_CROSS | PAD_TRIANGLE;
                    if ((buttons.btns & intro_buttons) == intro_buttons) {
                        title_input_armed = 1;
                        title_previous = buttons.btns;
                    }
                } else {
                    if (!(buttons.btns & PAD_UP) && (title_previous & PAD_UP)) {
                        title_selection = (title_selection + 2) % 3;
                        title_dirty = 1;
                    }
                    if (!(buttons.btns & PAD_DOWN) && (title_previous & PAD_DOWN)) {
                        title_selection = (title_selection + 1) % 3;
                        title_dirty = 1;
                    }
                    if (title_options && !(buttons.btns & PAD_LEFT) && (title_previous & PAD_LEFT)) {
                        battle_style = (battle_style + 1) % 2;
                        save_battle_style(battle_style);
                        title_dirty = 1;
                    }
                    if (title_options && !(buttons.btns & PAD_RIGHT) && (title_previous & PAD_RIGHT)) {
                        battle_style = (battle_style + 1) % 2;
                        title_dirty = 1;
                    }
                    if ((!(buttons.btns & PAD_CROSS) && (title_previous & PAD_CROSS)) ||
                        (!(buttons.btns & PAD_START) && (title_previous & PAD_START)))
                        confirm = 1;
                    title_previous = buttons.btns;
                }
            }
        }
        if (title_dirty) {
            draw_live_title(title_frame, title_selection, save_available, title_options, battle_style);
            title_dirty = 0;
        }
        if (confirm) {
            if (title_selection == 2) {
                title_options = !title_options;
                title_dirty = 1;
            } else if (title_selection == 1 && save_available) {
                message = "Welcome back! Your saved journey continues.";
                break;
            } else if (title_selection == 0) {
                /* Play the retro tribute after New Game is chosen, before
                   initializing the fresh Pallet Town adventure. */
                play_retro_new_game_intro();
                region = REGION_PALLET;
                player_x = PLAYER_START_X;
                player_z = PLAYER_START_Z;
                helped_villager = declined_villager = village_trust = 0;
                lucy_relationship = brock_comedy_count = friendship_memory = 0;
                battle_victories = battle_escapes = 0;
                party_count = 1;
                party_species[0] = 1;
                party_individual_id[0] = 1;
                for (int i = 1; i < PARTY_CAPACITY; ++i) {
                    party_species[i] = 0;
                    party_individual_id[i] = 0;
                }
                for (int i = 0; i < PARTY_CAPACITY; ++i) {
                    pokemon_bond[i] = 0;
                    pokemon_memory[i] = 0;
                    pokemon_quick_pp[i] = 35;
                    pokemon_power_pp[i] = 25;
                    pokemon_level[i] = i == 0 ? 5u : 0u;
                    pokemon_exp[i] = 0;
                    pokemon_hp[i] = i == 0 ? pokemon_max_hp_for_level(1, 5) : 0;
                }
                save_move_pp(party_individual_id);
                save_pokemon_levels(party_individual_id);
                save_pokemon_hp(party_individual_id, party_species);
                for (int i = 0; i < 8; ++i) wild_trust[i] = 0;
                next_individual_id = 2;
                capture_balls = 5;
                player_hp = pokemon_max_hp_for_level(1, pokemon_level[0]);
                money = 3000;
                potions = antidotes = food_packs = hygiene_kits = home_crates = 0;
                berries = herbs = fiber = wood = mushrooms = ore = 0;
                dex_model = DEX_MODEL_KANTO;
                dex_seen = dex_caught = 1u;
                /* A fresh save opens with Ash's first Pallet Town chapter. */
                scene_active = 1;
                scene_step = 0;
                scene_type = 3;
                save_available = save_game(helped_villager,declined_villager,village_trust,
                    lucy_relationship,brock_comedy_count,friendship_memory,battle_victories,battle_escapes);
                save_world(region,player_x,player_z);
                save_party(party_count,party_species,party_individual_id,next_individual_id,capture_balls);
                save_shop(money,potions,antidotes,food_packs,hygiene_kits,home_crates,
                    berries,herbs,fiber,wood,mushrooms,ore);
                save_bonds(party_individual_id,pokemon_bond,pokemon_memory,wild_trust);
                save_dex(dex_model,dex_seen,dex_caught);
                message = "A new journey begins in Pallet Town. Your first friend is waiting.";
                break;
            } else if (title_selection == 1 && !save_available) {
                message = "There is no saved journey yet. Choose New Journey to begin.";
                title_dirty = 1;
            }
        }
        DelayThread(16000);
    }
    }

    /* The title screen consumes the confirm press. Seed the gameplay edge
       detector with the last title-screen pad state so START/CROSS cannot
       be interpreted a second time as Pause or an overworld action. */
    {
        struct padButtonStatus handoff_buttons;
        if (padGetState(0, 0) == PAD_STATE_STABLE &&
            padRead(0, 0, &handoff_buttons) > 0)
            previous_buttons = handoff_buttons.btns;
        else
            previous_buttons = 0xFFFF;
    }

    for (;;) {
        int state = padGetState(0, 0);
        int sprinting = sprint_toggle;

        if (state == PAD_STATE_FINDCTP1) {
            padSetMainMode(0, 0, PAD_MMODE_DUALSHOCK, PAD_MMODE_LOCK);
        } else if (state == PAD_STATE_STABLE) {
            struct padButtonStatus buttons;

            connected = 1;
            /* Residents stop before stepping onto Ash's tile. Keep the
               same player coordinates for rendering, collision and dialogue. */
            npc_player_x = player_x;
            npc_player_z = player_z;
            npc_player_region = region;
            /* Freeze resident patrol phases while a conversation is open. */
            if (!conversation_screen && !pause_screen) {
                npc_clock++;
                update_wild_actor(region, player_x, player_z, party_count > 0 ? pokemon_personality_style((int)party_species[0], party_individual_id[0]) : -1);
            }
            if (padRead(0, 0, &buttons) > 0) {
                unsigned short pressed = buttons.btns;
                int step = 1;
                int move_ready = 0;
                int resumed_from_pause = 0;
                int next_x = player_x;
                int next_z = player_z;
                int next_region = region;
                int changed_region = 0;
                int circle_pressed = !(pressed & PAD_CIRCLE) && (previous_buttons & PAD_CIRCLE);
                int square_pressed = !(pressed & PAD_SQUARE) && (previous_buttons & PAD_SQUARE);
                int triangle_pressed = !(pressed & PAD_TRIANGLE) && (previous_buttons & PAD_TRIANGLE);
                int select_pressed = !(pressed & PAD_SELECT) && (previous_buttons & PAD_SELECT);
                int start_pressed = !(pressed & PAD_START) && (previous_buttons & PAD_START);
                int r1_pressed = !(pressed & PAD_R1) && (previous_buttons & PAD_R1);
                int l2_pressed = !(pressed & PAD_L2) && (previous_buttons & PAD_L2);
                int l1_pressed = !(pressed & PAD_L1) && (previous_buttons & PAD_L1);
                int r2_pressed = !(pressed & PAD_R2) && (previous_buttons & PAD_R2);
                int l3_pressed = !(pressed & PAD_L3) && (previous_buttons & PAD_L3);
                int cross_pressed = !(pressed & PAD_CROSS) && (previous_buttons & PAD_CROSS);
                /* Do not let a menu's closing button trigger an overworld action
                   later in this same controller frame. */
                int screen_was_open = pause_screen || dex_screen || party_screen || shop_screen || craft_screen || conversation_screen || achievement_room || achievement_screen || scene_active;

                if (r2_pressed) {
                    sprint_toggle = !sprint_toggle;
                    message = sprint_toggle ? "Run mode enabled. Press R2 again to return to walking." : "Walk mode enabled. Your pace is now relaxed.";
                }
                sprinting = sprint_toggle;
                movement_clock++;
                if (movement_clock >= (sprint_toggle ? 6 : 12)) {
                    movement_clock = 0;
                    move_ready = 1;
                }

                if (building_interior) {
                    if (triangle_pressed || circle_pressed || start_pressed) {
                        building_interior = 0;
                        message = "You step back outside into the town.";
                    } else if (move_ready) {
                        if (!(pressed & PAD_LEFT)) interior_x = clamp(interior_x - 1, 2, 13);
                        else if (!(pressed & PAD_RIGHT)) interior_x = clamp(interior_x + 1, 2, 13);
                        else if (!(pressed & PAD_UP)) interior_z = clamp(interior_z - 1, 3, 10);
                        else if (!(pressed & PAD_DOWN)) interior_z = clamp(interior_z + 1, 3, 10);
                    }
                } else if (pause_screen) {
                    if (start_pressed || triangle_pressed || cross_pressed) {
                        pause_screen = 0;
                        resumed_from_pause = 1;
                        message = "Welcome back! Your journey continues.";
                    }
                } else if (dex_screen) {
                    if (triangle_pressed || l3_pressed) {
                        dex_screen = 0;
                        message = "Kanto Pokedex closed. Regional records remain saved.";
                    } else if (square_pressed) {
                        dex_selection = (dex_selection + 1) % 7;
                    }
                } else if (conversation_screen) {
                    /* Triangle, Circle or Start always provides a reliable way out. */
                    if (triangle_pressed || circle_pressed || start_pressed) {
                        conversation_screen = 0;
                        message = "You finish the conversation. They may remember your words.";
                    } else if (square_pressed) {
                        conversation_selection = (conversation_selection + 1) % 4;
                    } else if (cross_pressed && conversation_target == 0 && conversation_selection == 3) {
                        /* Make the resident's visible SAY GOODBYE choice an unconditional exit. */
                        conversation_screen = 0;
                        conversation_selection = 0;
                        conversation_target = 0;
                        message = "You say goodbye. The resident waves as you head back onto the road.";
                    } else if (cross_pressed) {
                        if (conversation_target == 2) {
                            if (conversation_selection == 0) {
                                if (wild_trust[wild_species_id] < 100) wild_trust[wild_species_id] += 2;
                                save_bonds(party_individual_id,pokemon_bond,pokemon_memory,wild_trust);
                                if (wild_trust[wild_species_id] >= 20) {
                                    switch (wild_species_id) {
                                    case 1: message = "Pikachu's cheeks spark softly. It gives a curious little cry."; break;
                                    case 2: message = "Pidgey chirps back and lowers its wings. It is getting used to you."; break;
                                    case 3: message = "Rattata twitches its whiskers, then takes one cautious step closer."; break;
                                    case 4: message = "Caterpie sways its feelers and inches forward."; break;
                                    case 5: message = "Weedle relaxes its stance, though its sharp horn stays raised."; break;
                                    case 6: message = "Metapod remains still, but its shell no longer trembles."; break;
                                    default: message = "Kakuna stays guarded, yet seems less frightened."; break;
                                    }
                                } else {
                                    switch (wild_species_id) {
                                    case 1: message = "Pikachu watches your hands, its cheeks giving a tiny spark."; break;
                                    case 2: message = "Pidgey flutters back, studying you from a safe distance."; break;
                                    case 3: message = "Rattata freezes, whiskers twitching as it judges your intentions."; break;
                                    case 4: message = "Caterpie curls slightly and watches you with its big eyes."; break;
                                    case 5: message = "Weedle keeps its horn pointed toward you. Give it room."; break;
                                    case 6: message = "Metapod stays motionless, waiting to see what you do."; break;
                                    default: message = "Kakuna remains still and guarded."; break;
                                    }
                                }
                            } else if (conversation_selection == 1 && berries > 0) {
                                berries--;
                                if (wild_trust[wild_species_id] < 100) wild_trust[wild_species_id] += 10;
                                if (wild_trust[wild_species_id] > 100) wild_trust[wild_species_id] = 100;
                                save_bonds(party_individual_id,pokemon_bond,pokemon_memory,wild_trust);
                                save_shop(money,potions,antidotes,food_packs,hygiene_kits,home_crates,berries,herbs,fiber,wood,mushrooms,ore);
                                switch (wild_species_id) {
                                case 1: message = "Pikachu sniffs the berry, then nibbles it. Its cheeks glow warmly."; break;
                                case 2: message = "Pidgey pecks at the berry and gives a pleased chirp."; break;
                                case 3: message = "Rattata darts forward, grabs the berry and scampers back."; break;
                                case 4: message = "Caterpie slowly approaches and happily munches the berry."; break;
                                case 5: message = "Weedle carefully noses the berry before taking a bite."; break;
                                case 6: message = "Metapod barely moves, but accepts the berry beside its shell."; break;
                                default: message = "Kakuna remains still. The berry rests safely beside it."; break;
                                }
                                /* Trust changes the wild Pokemon's response to a gift. */
                                if (wild_trust[wild_species_id] >= 60)
                                    message = "The wild Pokemon accepts the berry without fear. It seems willing to consider travelling with you.";
                                else if (wild_trust[wild_species_id] >= 40)
                                    message = "The wild Pokemon takes the berry more comfortably. It is beginning to recognize your kindness.";
                                else if (wild_trust[wild_species_id] >= 20)
                                    message = "The wild Pokemon cautiously accepts your gift. Its guard is beginning to lower.";
                            } else if (conversation_selection == 1) {
                                message = "You have no berries to offer. It is best not to crowd the wild Pokemon.";
                            } else if (conversation_selection == 2) {
                                switch (wild_species_id) {
                                case 1: message = "Its ears are upright and its cheeks flicker. It is curious, but cautious."; break;
                                case 2: message = "Its wings are half-open. It looks ready to flutter away."; break;
                                case 3: message = "Its whiskers twitch rapidly. It is alert and ready to dart."; break;
                                case 4: message = "Its feelers sway gently. It seems curious about the leaves nearby."; break;
                                case 5: message = "Its horn points forward. Keep a respectful distance."; break;
                                case 6: message = "Its shell is firm and still. It is difficult to read its mood."; break;
                                default: message = "Its shell is steady. It seems patient, but very reserved."; break;
                                }
                            } else if (conversation_selection == 3 && wild_trust[wild_species_id] >= 60) {
                                if (party_count >= PARTY_CAPACITY) {
                                    message = "The Pokemon seems ready to travel with you, but your party is full. Make room and return.";
                                } else {
                                    unsigned int joining_species = (unsigned int)wild_species_id;
                                    party_species[party_count] = joining_species;
                                    party_individual_id[party_count] = next_individual_id++;
                                    pokemon_bond[party_count] = wild_trust[wild_species_id] / 2;
                                    pokemon_memory[party_count] = 1u;
                                    pokemon_quick_pp[party_count] = 35;
                                    pokemon_power_pp[party_count] = 25;
                                    pokemon_level[party_count] = 1; pokemon_exp[party_count] = 0;
                                    pokemon_hp[party_count] = pokemon_max_hp_for_level((int)joining_species, 1);
                                    party_count++;
                                    save_move_pp(party_individual_id);
                                    save_pokemon_levels(party_individual_id);
                                    save_pokemon_hp(party_individual_id, party_species);
                                    wild_trust[wild_species_id] = 0;
                                    dex_seen |= 1u << (joining_species - 1);
                                    dex_caught |= 1u << (joining_species - 1);
                                    save_bonds(party_individual_id,pokemon_bond,pokemon_memory,wild_trust);
                                    save_dex(dex_model,dex_seen,dex_caught);
                                    save_party(party_count,party_species,party_individual_id,next_individual_id,capture_balls);
                                    conversation_screen = 0;
                                    conversation_selection = 0;
                                    conversation_target = 0;
                                    message = "The wild Pokemon steps forward and chooses to travel with you. A new bond begins!";
                                    save_available = save_game(helped_villager,declined_villager,
                                        village_trust,lucy_relationship,brock_comedy_count,
                                        friendship_memory,battle_victories,battle_escapes);
                                }
                            } else {
                                conversation_screen = 0;
                                message = "You quietly leave the wild Pokemon in peace. It watches you disappear into the grass.";
                            }
                        } else if (conversation_target == 1) {
                            if (conversation_selection == 0) {
                                switch (pokemon_personality_style((int)party_species[0], party_individual_id[0])) {
                                case 0: message = "Your playful partner bounces happily, eager for another adventure together."; break;
                                case 1: message = "Your shy partner gives a tiny reply, then edges closer to your side."; break;
                                case 2: message = "Your bold partner stands tall and answers with a confident cry."; break;
                                default: message = "Your stubborn partner folds its arms, then gives you an affectionate little nod."; break;
                                }
                                if ((int)party_species[0] == 1 && friendship_memory)
                                    message = "Pikachu gives a bright, confident cry and rubs against your leg.";
                                if (pokemon_memory[0] & 16u)
                                    message = "Your partner remembers the victories you have shared. It gives you a proud, trusting look.";
                            } else if (conversation_selection == 1) {
                                if (player_hp < pokemon_max_hp_for_level((int)party_species[0], pokemon_level[0]))
                                    message = "Your partner looks worn out. A rest at the Pokemon Center may help.";
                                else {
                                    switch (pokemon_personality_style((int)party_species[0], party_individual_id[0])) {
                                    case 0: message = "Your partner is full of energy and wants to keep exploring."; break;
                                    case 1: message = "Your partner feels safe nearby, but prefers a quiet moment."; break;
                                    case 2: message = "Your partner is confident and ready to face a challenge."; break;
                                    default: message = "Your partner is determined, though it may need convincing to change plans."; break;
                                    }
                                    if (pokemon_memory[0] & 128u)
                                        message = "Your partner remembers standing beside you through a tough battle. It is still determined.";
                                    else if (pokemon_memory[0] & 16u)
                                        message = "Your partner remembers a victory you shared and is eager for the next adventure.";
                                }
                            }
                            else if (conversation_selection == 2 && food_packs > 0) {
                                food_packs--;
                                pokemon_memory[0] |= 64u;
                                save_bonds(party_individual_id,pokemon_bond,pokemon_memory,wild_trust);
                                save_shop(money,potions,antidotes,food_packs,hygiene_kits,home_crates,berries,herbs,fiber,wood,mushrooms,ore);
                                message = ((int)party_species[0] == 1) ? "Pikachu happily nibbles the berry-flavoured snack and gives a pleased cry." : "Your partner accepts the snack and enjoys sharing a quiet moment with you.";
                            } else if (conversation_selection == 2) message = "You have no travel snacks. Visit a shop or craft a meal.";
                            else {
                                switch (pokemon_personality_style((int)party_species[0], party_individual_id[0])) {
                                case 0: message = "Your playful partner eagerly practises, then spins around as if asking for another turn."; break;
                                case 1: message = "Your shy partner hesitates, watches your example, then quietly copies the command."; break;
                                case 2: message = "Your bold partner springs into action and proudly completes the training exercise."; break;
                                default: message = "Your stubborn partner pauses, gives you a sideways look, then performs the command its own way."; break;
                                }
                            }
                            if (pokemon_bond[0] < 100) pokemon_bond[0] += (conversation_selection == 2 ? 4u : 2u);
                            if (pokemon_bond[0] > 100) pokemon_bond[0] = 100;
                            pokemon_memory[0] |= (1u << conversation_selection);
                            save_bonds(party_individual_id,pokemon_bond,pokemon_memory,wild_trust);
                            if (!friendship_memory) friendship_memory = 1;
                            save_game(helped_villager,declined_villager,village_trust,lucy_relationship,brock_comedy_count,friendship_memory,battle_victories,battle_escapes);
                        } else {
                            if (conversation_selection == 0) message = "The resident smiles and returns your greeting.";
                            else if (conversation_selection == 1) message = region == REGION_VIRIDIAN ? "Viridian City has a Center, Mart, Gym, plaza and northern road." : "This is a quiet part of the Kanto countryside.";
                            else if (conversation_selection == 2) message = battle_victories > 0 ? "Word of your battles is spreading. Keep treating Pokemon well." : "Every trainer starts somewhere. Explore carefully and rest your Pokemon.";
                            else {
                                conversation_screen = 0;
                                message = "You say goodbye. The resident waves as you head back onto the road.";
                            }
                        }
                    }
                } else if (craft_screen) {
                    if(triangle_pressed){craft_screen=0;message="Back to the Poké Mart.";}
                    else if(square_pressed)craft_selection=(craft_selection+1)%6;
                    else if(cross_pressed){int made=0;
                     if(craft_selection==0&&herbs>=2&&berries>=1&&potions<99){herbs-=2;berries--;potions++;made=1;}
                     else if(craft_selection==1&&herbs>=2&&mushrooms>=1&&antidotes<99){herbs-=2;mushrooms--;antidotes++;made=1;}
                     else if(craft_selection==2&&berries>=2&&mushrooms>=1&&food_packs<99){berries-=2;mushrooms--;food_packs++;made=1;}
                     else if(craft_selection==3&&fiber>=2&&wood>=1&&capture_balls<99){fiber-=2;wood--;capture_balls++;made=1;}
                     else if(craft_selection==4&&wood>=3&&fiber>=2&&home_crates<99){wood-=3;fiber-=2;home_crates++;made=1;}
                     else if(craft_selection==5&&herbs>=1&&berries>=1&&hygiene_kits<99){herbs--;berries--;hygiene_kits++;made=1;}
                     if(made){save_shop(money,potions,antidotes,food_packs,hygiene_kits,home_crates,berries,herbs,fiber,wood,mushrooms,ore);save_party(party_count,party_species,party_individual_id,next_individual_id,capture_balls);message="Crafted successfully. Ingredients consumed.";}else message="Missing ingredients or inventory is full.";
                    }
                } else if (shop_screen) {
                    if (triangle_pressed) {
                        shop_screen = 0;
                        message = "You leave the Poke Mart with your purchases safely packed.";
                    } else if (square_pressed) {
                        shop_selection = (shop_selection + 1) % 7;
                    } else if(cross_pressed && shop_selection==6){craft_screen=1;craft_selection=0;message="Choose a recipe from the crafting book.";
                    } else if (cross_pressed) {
                        int price = shop_item_price(shop_selection);
                        if (money < price) {
                            message = "Not enough money for that purchase. Save up and visit again.";
                        } else if ((shop_selection == 0 && capture_balls >= 99) ||
                                   (shop_selection == 1 && potions >= 99) ||
                                   (shop_selection == 2 && antidotes >= 99) ||
                                   (shop_selection == 3 && food_packs >= 99) ||
                                   (shop_selection == 4 && hygiene_kits >= 99) ||
                                   (shop_selection == 5 && home_crates >= 99)) {
                            message = "Your bag is full for that supply. Try another item.";
                        } else {
                            money -= price;
                            if (shop_selection == 0) capture_balls++;
                            else if (shop_selection == 1) potions++;
                            else if (shop_selection == 2) antidotes++;
                            else if (shop_selection == 3) food_packs++;
                            else if (shop_selection == 4) hygiene_kits++;
                            else home_crates++;
                            save_shop(money, potions, antidotes, food_packs, hygiene_kits, home_crates, berries, herbs, fiber, wood, mushrooms, ore);
                            save_party(party_count, party_species, party_individual_id, next_individual_id, capture_balls);
                            message = "Purchase complete. Your wallet and supply bag have been saved.";
                        }
                    }
                } else if (party_screen) {
                    if (triangle_pressed || l1_pressed) {
                        party_screen = 0;
                        message = "Party management closed.";
                    } else if (square_pressed && party_count > 0) {
                        party_selection = (party_selection + 1) % party_count;
                    } else if (circle_pressed && party_count > 0) {
                        unsigned int swap = party_species[0];
                        unsigned int bond_swap = pokemon_bond[0];
                        unsigned int memory_swap = pokemon_memory[0];
                        unsigned int id_swap = party_individual_id[0];
                        int quick_pp_swap = pokemon_quick_pp[0];
                        int power_pp_swap = pokemon_power_pp[0];
                        pokemon_hp[0] = player_hp;
                        int hp_swap = pokemon_hp[0];
                        unsigned int level_swap = pokemon_level[0], exp_swap = pokemon_exp[0];
                        party_species[0] = party_species[party_selection];
                        party_species[party_selection] = swap;
                        pokemon_bond[0] = pokemon_bond[party_selection];
                        pokemon_bond[party_selection] = bond_swap;
                        pokemon_memory[0] = pokemon_memory[party_selection];
                        pokemon_memory[party_selection] = memory_swap;
                        party_individual_id[0] = party_individual_id[party_selection];
                        party_individual_id[party_selection] = id_swap;
                        pokemon_quick_pp[0] = pokemon_quick_pp[party_selection];
                        pokemon_quick_pp[party_selection] = quick_pp_swap;
                        pokemon_power_pp[0] = pokemon_power_pp[party_selection];
                        pokemon_power_pp[party_selection] = power_pp_swap;
                        pokemon_hp[0] = pokemon_hp[party_selection]; pokemon_hp[party_selection] = hp_swap;
                        pokemon_level[0] = pokemon_level[party_selection]; pokemon_level[party_selection] = level_swap;
                        pokemon_exp[0] = pokemon_exp[party_selection]; pokemon_exp[party_selection] = exp_swap;
                        player_hp = pokemon_hp[0];
                        save_move_pp(party_individual_id);
                        save_pokemon_levels(party_individual_id);
                        save_pokemon_hp(party_individual_id, party_species);
                        party_selection = 0;
                        save_bonds(party_individual_id,pokemon_bond,pokemon_memory,wild_trust);
                        message = save_party(party_count, party_species, party_individual_id, next_individual_id, capture_balls) ?
                            "Your chosen Pokemon now leads the party. Party saved." :
                            "Lead Pokemon changed, but party saving failed.";
                    }
                } else if (achievement_room) {
                    if (triangle_pressed) {
                        achievement_room = 0;
                        message = "You leave your achievement room and return home.";
                    } else if (square_pressed) {
                        room_selection = (room_selection + 1) % 4;
                    }
                } else if (achievement_screen) {
                    if (triangle_pressed || l2_pressed) {
                        achievement_screen = 0;
                        message = "Returned from the independent achievement archive.";
                    }
                } else if (scene_active) {
                    if (triangle_pressed) {
                        scene_active = 0;
                        message = "You returned to the village. The story event remains available.";
                    } else if (square_pressed) {
                        if (scene_step < 3) {
                            scene_step++;
                        } else if (scene_step == 3) {
                            scene_step = 4;
                            if (scene_type == 0) {
                                friendship_achievement = 1;
                                friendship_memory = 1;
                                achievement_mask |= ACH_FRIENDSHIP;
                                achievement_save_available = save_achievements(achievement_mask);
                            } else if (scene_type == 3 || scene_type == 4) {
                                /* Opening and Route 1 chapters are story progression, not achievements. */
                            } else if (scene_type == 1) {
                                brock_achievement = 1;
                                achievement_mask |= ACH_BROCK_COMEDY;
                                achievement_save_available = save_achievements(achievement_mask);
                            } else {
                                lucy_achievement = 1;
                                achievement_mask |= ACH_LUCY_HEART;
                                achievement_save_available = save_achievements(achievement_mask);
                            }
                        } else {
                            scene_active = 0;
                            if (scene_type == 1) {
                                brock_comedy_count = clamp(brock_comedy_count + 1, 0, 99);
                                if (brock_comedy_count >= 5)
                                    achievement_mask |= ACH_BROCK_NOT_AGAIN;
                                if (brock_comedy_count >= 20)
                                    achievement_mask |= ACH_BROCK_TWENTY;
                                achievement_save_available = save_achievements(achievement_mask);
                            } else if (scene_type == 2) {
                                lucy_relationship = clamp(lucy_relationship + 1, 0, 3);
                            }
                            save_available = save_game(helped_villager, declined_villager,
                                village_trust, lucy_relationship, brock_comedy_count,
                                friendship_memory, battle_victories,
                                battle_escapes);
                            if (scene_type == 3) {
                                message = "Chapter 1 begins. Follow the Pallet Town road and meet your first neighbours.";
                            } else if (scene_type == 4) {
                                message = "Spearow has been spotted on Route 1. Stay close to Pikachu and prepare for trouble.";
                            } else {
                                message = save_available ?
                                    "Story memory saved to the memory card." :
                                    "Story remembered this session, but memory-card saving failed.";
                            }
                        }
                    }
                } else if (pending_choice && !in_battle) {
                    if (square_pressed) {
                        helped_villager = 1;
                        village_trust = clamp(village_trust + 1, 0, 9);
                        declined_villager = 0;
                        pending_choice = 0;
                        save_available = save_game(helped_villager, declined_villager,
                            village_trust, lucy_relationship, brock_comedy_count,
                            friendship_memory, battle_victories,
                            battle_escapes);
                        message = save_available ?
                            "You helped carry supplies. Your choice was saved." :
                            "You helped carry supplies, but the memory-card save failed.";
                    } else if (triangle_pressed) {
                        declined_villager = 1;
                        pending_choice = 0;
                        save_available = save_game(helped_villager, declined_villager,
                            village_trust, lucy_relationship, brock_comedy_count,
                            friendship_memory, battle_victories, battle_escapes);
                        message = save_available ?
                            "You politely declined. Your choice was saved." :
                            "You declined, but the memory-card save failed.";
                    }
                } else if (in_battle) {
                    /* In Aurora Classic, Cross is a direct attack confirm.
                       Do not let a stale menu selection turn it into another command. */
                    if (battle_style == 0 &&
                        (cross_pressed ||
                         (classic_menu_selection == 0 && square_pressed) ||
                         (classic_menu_selection == 1 && l1_pressed) ||
                         (classic_menu_selection == 2 && (circle_pressed || l1_pressed))))
                        classic_enemy_pending = 1;
                    if (battle_style == 0 && (!(pressed & PAD_UP) && (previous_buttons & PAD_UP))) {
                        classic_menu_selection = (classic_menu_selection + 3) % 4;
                        message = "Aurora Classic: choose your battle command.";
                    } else if (battle_style == 0 && (!(pressed & PAD_DOWN) && (previous_buttons & PAD_DOWN))) {
                        classic_menu_selection = (classic_menu_selection + 1) % 4;
                        message = "Aurora Classic: choose your battle command.";
                    } else if (battle_style == 0 && classic_menu_selection == 3 && triangle_pressed) {
                        if (trainer_battle) {
                            message = "You cannot run from a trainer challenge. Choose a battle command.";
                        } else {
                            in_battle = 0;
                            battle_escapes = clamp(battle_escapes + 1, 0, 9999);
                            save_available = save_game(helped_villager, declined_villager,
                                village_trust, lucy_relationship, brock_comedy_count,
                                friendship_memory, battle_victories, battle_escapes);
                            message = "You safely retreated from the wild encounter.";
                        }
                    } else if (select_pressed) {
                        strategy_mode = (strategy_mode + 1) % 5;
                        message = strategy_mode == 0 ? "Strategy: Flank. R1 orders a reposition and follow-up." :
                            strategy_mode == 1 ? "Strategy: Countershield. R1 prepares a defensive counter." :
                            strategy_mode == 2 ? "Strategy: Intimidate. R1 disrupts the opponent." :
                            strategy_mode == 3 ? "Strategy: Comedy distraction. R1 creates an opening." :
                            "Strategy: Spin dodge. R1 prepares an evasive spin.";
                    } else if (r1_pressed) {
                        if (strategy_mode == 0) strategy_bonus = 3;
                        else if (strategy_mode == 1) shield_ready = 1;
                        else if (strategy_mode == 2) scare_ready = 1;
                        else if (strategy_mode == 3) enemy_clock = -45;
                        else dodge_ticks = 120;
                        message = "Strategy command issued! Your partner responds to the plan.";
                    } else if ((!(pressed & PAD_LEFT) && (previous_buttons & PAD_LEFT)) ||
                               (!(pressed & PAD_RIGHT) && (previous_buttons & PAD_RIGHT)) ||
                               (!(pressed & PAD_UP) && (previous_buttons & PAD_UP)) ||
                               (!(pressed & PAD_DOWN) && (previous_buttons & PAD_DOWN))) {
                        dodge_ticks = 45;
                        message = "Dodge command! Your Pokémon is repositioning.";
                    } else if (l1_pressed && (battle_style != 0 || classic_menu_selection == 2) && potions > 0 && player_hp < pokemon_max_hp_for_level((int)party_species[0], pokemon_level[0])) {
                        player_hp = clamp(player_hp + 6, 0, pokemon_max_hp_for_level((int)party_species[0], pokemon_level[0]));
                        pokemon_hp[0] = player_hp;
                        save_pokemon_hp(party_individual_id, party_species);
                        potions--;
                        save_shop(money,potions,antidotes,food_packs,hygiene_kits,home_crates,berries,herbs,fiber,wood,mushrooms,ore);
                        message = "Potion used! Your partner recovered up to 6 HP.";
                    } else if (l1_pressed && (battle_style != 0 || classic_menu_selection == 1) && party_count > 1 && pokemon_hp[1] <= 0) {
                        message = "That partner has fainted. Visit the Pokemon Center first.";
                    } else if (l1_pressed && (battle_style != 0 || classic_menu_selection == 1) && party_count > 1) {
                        pokemon_hp[0] = player_hp;
                        unsigned int outgoing = party_species[0];
                        unsigned int incoming = party_species[1];
                        unsigned int bond_out = pokemon_bond[0];
                        unsigned int memory_out = pokemon_memory[0];
                        unsigned int id_out = party_individual_id[0];
                        int quick_pp_out = pokemon_quick_pp[0];
                        int power_pp_out = pokemon_power_pp[0];
                        int hp_out = pokemon_hp[0];
                        unsigned int level_out = pokemon_level[0], exp_out = pokemon_exp[0];
                        party_species[0] = incoming;
                        party_species[1] = outgoing;
                        pokemon_quick_pp[0] = pokemon_quick_pp[1];
                        pokemon_quick_pp[1] = quick_pp_out;
                        pokemon_power_pp[0] = pokemon_power_pp[1];
                        pokemon_power_pp[1] = power_pp_out;
                        pokemon_hp[0] = pokemon_hp[1]; pokemon_hp[1] = hp_out;
                        pokemon_level[0] = pokemon_level[1]; pokemon_level[1] = level_out;
                        pokemon_exp[0] = pokemon_exp[1]; pokemon_exp[1] = exp_out;
                        player_hp = pokemon_hp[0];
                        pokemon_bond[0] = pokemon_bond[1];
                        pokemon_bond[1] = bond_out;
                        pokemon_memory[0] = pokemon_memory[1];
                        pokemon_memory[1] = memory_out;
                        party_individual_id[0] = party_individual_id[1];
                        party_individual_id[1] = id_out;
                        save_move_pp(party_individual_id);
                        save_pokemon_levels(party_individual_id);
                        save_pokemon_hp(party_individual_id, party_species);
                        pokemon_memory[0] |= 32u;
                        save_bonds(party_individual_id,pokemon_bond,pokemon_memory,wild_trust);
                        player_hp = clamp(player_hp, 1, pokemon_max_hp_for_level((int)incoming, pokemon_level[0]));
                        save_party(party_count, party_species, party_individual_id, next_individual_id, capture_balls);
                        message = "You called your next partner into battle! L1 rotates your party lead.";
                    } else if (circle_pressed && (battle_style != 0 || classic_menu_selection == 2)) {
                        if (trainer_battle) {
                            message = "You cannot capture another trainer's Pokemon. Battle fairly!";
                        } else if (capture_balls <= 0) {
                            message = "No capture capsules remain. Visit a shop when one is available.";
                        } else if (party_count >= PARTY_CAPACITY) {
                            message = "Your party is full. A storage system will be added in a later build.";
                        } else {
                            capture_balls--;
                            if (wild_hp <= 4) {
                                party_species[party_count] = (unsigned int)wild_species_id;
                                party_individual_id[party_count] = next_individual_id++;
                                pokemon_bond[party_count] = 0;
                                pokemon_memory[party_count] = 0;
                                pokemon_quick_pp[party_count] = 35;
                                pokemon_power_pp[party_count] = 25;
                                pokemon_level[party_count] = 1; pokemon_exp[party_count] = 0;
                                pokemon_hp[party_count] = pokemon_max_hp_for_level(wild_species_id, 1);
                                party_count++;
                                save_move_pp(party_individual_id);
                                save_pokemon_levels(party_individual_id);
                                save_pokemon_hp(party_individual_id, party_species);
                                save_bonds(party_individual_id,pokemon_bond,pokemon_memory,wild_trust);
                                dex_seen |= 1u << (wild_species_id - 1);
                                dex_caught |= 1u << (wild_species_id - 1);
                                save_dex(dex_model, dex_seen, dex_caught);
                                in_battle = 0;
                                save_party(party_count, party_species, party_individual_id, next_individual_id, capture_balls);
                                save_available = save_game(helped_villager, declined_villager,
                                    village_trust, lucy_relationship, brock_comedy_count,
                                    friendship_memory, battle_victories, battle_escapes);
                                message = "Capture successful! The new Pokemon joined your party.";
                            } else {
                                player_hp -= pokemon_enemy_power(wild_species_id);
                                if (player_hp <= 0) {
                                    player_hp = 0;
                                    pokemon_hp[0] = 0;
                                    save_pokemon_hp(party_individual_id, party_species);
                                    in_battle = 0;
                                    trainer_battle = 0;
                                    message = "The Pokemon broke free. Your partner needs rest at the Pokemon Center.";
                                } else {
                                    pokemon_hp[0] = player_hp;
                                    save_pokemon_hp(party_individual_id, party_species);
                                    message = "The Pokemon broke free and counterattacked. Weaken it before trying again.";
                                }
                            }
                            save_party(party_count, party_species, party_individual_id, next_individual_id, capture_balls);
                        }
                    } else if (square_pressed && (battle_style != 0 || classic_menu_selection == 0) && pokemon_quick_pp[0] > 0) {
                        {
                            int active_species = (int)party_species[0];
                            int effectiveness = pokemon_type_effectiveness(active_species, wild_species_id);
                            int bond_boost = pokemon_bond[0] >= 80 ? 2 :
                                             (pokemon_bond[0] >= 40 ? 1 : 0);
                            int damage = pokemon_move_damage(active_species, wild_species_id, 0) +
                                         strategy_bonus + bond_boost + (int)(pokemon_level[0] > 5 ? (pokemon_level[0] - 5) / 5 : 0);
                            pokemon_quick_pp[0]--;
                            save_move_pp(party_individual_id);
                            battle_anim_kind = 1;
                            battle_anim_tick = 24;
                            wild_hp -= damage;
                            strategy_bonus = 0;
                            if (effectiveness == 2) message = "It's super effective!";
                            else if (effectiveness == 0) message = "The opponent resists that move.";
                            else message = "Your Pokemon used its move!";
                            if (bond_boost > 0) message = "Your strong bond adds power to the attack!";
                        }
                        if (wild_hp <= 0) {
                            wild_hp = 0;
                            in_battle = 0;
                            {
                                unsigned int reward = 20u + (unsigned int)wild_species_id * 5u + (trainer_battle ? 30u : 0u);
                                int gained = award_pokemon_experience(0, reward, party_individual_id, party_species);
                                if (gained > 0) message = gained == 1 ? "Your partner gained experience and grew to the next level!" : "Your partner gained experience and several levels!";
                            }
                            player_hp = pokemon_hp[0];
                            battle_victories = clamp(battle_victories + 1, 0, 9999);
                            pokemon_memory[0] |= 16u;
                            if (pokemon_bond[0] < 100) pokemon_bond[0] += 3;
                            save_bonds(party_individual_id,pokemon_bond,pokemon_memory,wild_trust);
                            money = clamp(money + (trainer_battle ? 100 : 20), 0, 999999);
                            berries = clamp(berries + 1, 0, 999);
                            if (wild_species_id >= 4) herbs = clamp(herbs + 1, 0, 999);
                            if (wild_species_id == 2 || wild_species_id == 4 || wild_species_id == 5) fiber = clamp(fiber + 1, 0, 999);
                            if (region == REGION_FOREST) {
                                mushrooms = clamp(mushrooms + 1, 0, 999);
                                wood = clamp(wood + 1, 0, 999);
                            }
                            if (trainer_battle) {
                                ore = clamp(ore + 1, 0, 999);
                                achievement_mask |= ACH_ROUTE_TRAINER;
                                achievement_save_available = save_achievements(achievement_mask);
                            }
                            save_shop(money,potions,antidotes,food_packs,hygiene_kits,home_crates,berries,herbs,fiber,wood,mushrooms,ore);
                            save_available = save_game(helped_villager, declined_villager,
                                village_trust, lucy_relationship, brock_comedy_count,
                                friendship_memory, battle_victories, battle_escapes);
                            if (trainer_battle) {
                                if (trainer_id == 1) {
                                    route1_trainer_wins = clamp((int)route1_trainer_wins + 1, 0, 999);
                                    save_trainer_progress(route1_trainer_wins, route2_trainer_wins);
                                    message = "The Route 1 bird-catcher applauds. Great battle! Let us train again someday.";
                                } else {
                                    route2_trainer_wins = clamp((int)route2_trainer_wins + 1, 0, 999);
                                    save_trainer_progress(route1_trainer_wins, route2_trainer_wins);
                                    message = "The Route 2 youngster laughs. You got me! Next time, I will be faster!";
                                }
                            } else {
                                message = save_available ? "Victory remembered and saved. The village may hear about it." :
                                    "Victory remembered this session; memory-card save failed.";
                            }
                            if (battle_level_up_notice > 0) {
                                message = "LEVEL UP! Your partner gained HP and stronger attacks.";
                                battle_level_up_notice = 0;
                            }
                            trainer_battle = 0;
                        } else {
                            message = "Your Pokémon attacks! Keep moving and prepare for the opponent's next move.";
                        }
                    } else if (square_pressed && (battle_style != 0 || classic_menu_selection == 0) && pokemon_quick_pp[0] <= 0) {
                        message = "No PP left for this move! Switch partners or visit a Pokemon Center.";
                    } else if (cross_pressed && pokemon_power_pp[0] > 0) {
                        if (battle_style == 0) classic_menu_selection = 0;
                        int active_species = (int)party_species[0];
                        int effectiveness = pokemon_type_effectiveness(active_species, wild_species_id);
                        int bond_boost = pokemon_bond[0] >= 80 ? 2 :
                                         (pokemon_bond[0] >= 40 ? 1 : 0);
                        int damage = pokemon_move_damage(active_species, wild_species_id, 1) +
                                     strategy_bonus + bond_boost + (int)(pokemon_level[0] > 5 ? (pokemon_level[0] - 5) / 5 : 0);
                        pokemon_power_pp[0]--;
                        save_move_pp(party_individual_id);
                        battle_anim_kind = 2;
                        battle_anim_tick = 30;
                        strategy_bonus = 0;
                        wild_hp -= damage;
                        if (effectiveness == 2) message = "It's super effective!";
                        else if (effectiveness == 0) message = "The opponent resists that move.";
                        else message = "Your Pokemon used its move!";
                        if (bond_boost > 0) message = "Your strong bond adds power to the attack!";
                        if ((active_species == 5 || active_species == 7) && !wild_poisoned) {
                            wild_poisoned = 1;
                            message = "Poison Sting connected! The opponent is poisoned.";
                        }
                        if (wild_hp <= 0) {
                            wild_hp = 0;
                            in_battle = 0;
                            {
                                unsigned int reward = 20u + (unsigned int)wild_species_id * 5u + (trainer_battle ? 30u : 0u);
                                int gained = award_pokemon_experience(0, reward, party_individual_id, party_species);
                                if (gained > 0) message = gained == 1 ? "Your partner gained experience and grew to the next level!" : "Your partner gained experience and several levels!";
                            }
                            player_hp = pokemon_hp[0];
                            battle_victories = clamp(battle_victories + 1, 0, 9999);
                            pokemon_memory[0] |= 16u;
                            if (pokemon_bond[0] < 100) pokemon_bond[0] += 3;
                            save_bonds(party_individual_id,pokemon_bond,pokemon_memory,wild_trust);
                            money = clamp(money + (trainer_battle ? 100 : 20), 0, 999999);
                            berries = clamp(berries + 1, 0, 999);
                            if (wild_species_id >= 4) herbs = clamp(herbs + 1, 0, 999);
                            if (wild_species_id == 2 || wild_species_id == 4 || wild_species_id == 5) fiber = clamp(fiber + 1, 0, 999);
                            if (region == REGION_FOREST) {
                                mushrooms = clamp(mushrooms + 1, 0, 999);
                                wood = clamp(wood + 1, 0, 999);
                            }
                            if (trainer_battle) ore = clamp(ore + 1, 0, 999);
                            save_shop(money,potions,antidotes,food_packs,hygiene_kits,home_crates,berries,herbs,fiber,wood,mushrooms,ore);
                            save_available = save_game(helped_villager, declined_villager,
                                village_trust, lucy_relationship, brock_comedy_count,
                                friendship_memory, battle_victories, battle_escapes);
                            if (trainer_battle) {
                                if (trainer_id == 1) {
                                    route1_trainer_wins = clamp((int)route1_trainer_wins + 1, 0, 999);
                                    save_trainer_progress(route1_trainer_wins, route2_trainer_wins);
                                    message = "The Route 1 bird-catcher applauds. Great battle! Let us train again someday.";
                                } else {
                                    route2_trainer_wins = clamp((int)route2_trainer_wins + 1, 0, 999);
                                    save_trainer_progress(route1_trainer_wins, route2_trainer_wins);
                                    message = "The Route 2 youngster laughs. You got me! Next time, I will be faster!";
                                }
                            } else {
                                message = save_available ?
                                    (active_species == 1 ? "Thunder Shock wins the battle! Victory saved." : "Quick Attack wins the battle! Victory saved.") :
                                    "The battle is won, but the memory-card save failed.";
                            }
                            if (battle_level_up_notice > 0) {
                                message = "LEVEL UP! Your partner gained HP and stronger attacks.";
                                battle_level_up_notice = 0;
                            }
                            trainer_battle = 0;
                        } else {
                            message = active_species == 1 ?
                                "Pikachu used Thunder Shock! Watch the opponent's next move." :
                                "Your Pokémon used its special move! Stay mobile.";
                        }
                    } else if (cross_pressed && pokemon_power_pp[0] <= 0) {
                        message = "No PP left for this move! Switch partners or visit a Pokemon Center.";
                    } else if (triangle_pressed) {
                        in_battle = 0;
                        trainer_battle = 0;
                        battle_escapes = clamp(battle_escapes + 1, 0, 9999);
                        save_available = save_game(helped_villager, declined_villager,
                            village_trust, lucy_relationship, brock_comedy_count,
                            friendship_memory, battle_victories, battle_escapes);
                        message = save_available ?
                            "You safely retreated. The choice is remembered." :
                            "You safely retreated, but the save failed.";
                    }
                } else if (move_ready && !(pressed & PAD_LEFT)) next_x -= step;
                else if (move_ready && !(pressed & PAD_RIGHT)) next_x += step;
                else if (move_ready && !(pressed & PAD_UP)) next_z -= step;
                else if (move_ready && !(pressed & PAD_DOWN)) next_z += step;

                /* Stage area changes in next_region. Never mutate the live region
                   until the destination tile has passed collision checks. */
                if (next_z < 0 && next_x >= 8 && next_x <= 12 && region < REGION_FOREST) {
                    next_region = region + 1;
                    next_z = MAP_HEIGHT - 2;
                    changed_region = 1;
                    message = next_region == REGION_VIRIDIAN ?
                        "You arrive in Viridian City, between Route 1 and Route 2." :
                        "You continue north along the Kanto road.";
                } else if (next_z >= MAP_HEIGHT && next_x >= 8 && next_x <= 12 && region > REGION_PALLET) {
                    next_region = region - 1;
                    next_z = 1;
                    changed_region = 1;
                    message = "You head south along the Kanto road.";
                }
                if (changed_region) {
                    int found_arrival = 0;
                    int depth, offset_index;
                    int preferred_x = clamp(next_x, 8, 12);
                    int offsets[5] = {0, -1, 1, -2, 2};
                    int inward = next_region > region ? 1 : -1;
                    for (depth = 0; depth < 3 && !found_arrival; ++depth) {
                        int candidate_z = next_z + depth * inward;
                        for (offset_index = 0; offset_index < 5; ++offset_index) {
                            int candidate_x = preferred_x + offsets[offset_index];
                            if (candidate_x < 0 || candidate_x >= MAP_WIDTH ||
                                candidate_z < 0 || candidate_z >= MAP_HEIGHT)
                                continue;
                            if (!is_blocked(next_region, candidate_x, candidate_z) &&
                                !wild_actor_at(next_region, candidate_x, candidate_z)) {
                                next_x = candidate_x;
                                next_z = candidate_z;
                                found_arrival = 1;
                                break;
                            }
                        }
                    }
                    if (!found_arrival) {
                        changed_region = 0;
                        next_region = region;
                        next_x = player_x;
                        next_z = player_z;
                        message = "The route entrance is crowded. Try again in a moment.";
                    }
                }
                next_x = clamp(next_x, 0, MAP_WIDTH - 1);
                next_z = clamp(next_z, 0, MAP_HEIGHT - 1);

                if (!pause_screen && !dex_screen && !party_screen && !shop_screen && !craft_screen && !conversation_screen && !achievement_room && !achievement_screen && !scene_active && !in_battle && !is_blocked(next_region, next_x, next_z) &&
                    !wild_actor_at(next_region, next_x, next_z)) {
                    region = next_region;
                    player_x = next_x;
                    player_z = next_z;
                    /* Refresh resident avoidance immediately so the same frame's
                       renderer cannot place an NPC on Ash's newly occupied tile. */
                    npc_player_x = player_x;
                    npc_player_z = player_z;
                    npc_player_region = region;
                    /* Avoid synchronous memory-card I/O on the doorway frame.
                       The previous transition checkpoint write could stall ARMSX2.
                       The next explicit save can persist the new area safely. */
                    if (changed_region) {
                        message = "Area transition complete. Press START to pause before continuing.";
                        if (region == REGION_ROUTE1 && !spearow_story_seen) {
                            spearow_story_seen = 1;
                            message = "Route 1! A flock of Spearow circles overhead. Explore the grass and prepare for your first battle.";
                        }
                    }
                    if (world_tile(region, player_x, player_z) == 'g')
                        message = "The grass rustles around you. Press CIRCLE to investigate.";
                }

                /* PS2 pad bits are active-low: a new press changes 1 to 0. */
                if (!screen_was_open && !dex_screen && !party_screen && !shop_screen && !craft_screen && !conversation_screen && !achievement_room && !achievement_screen && !scene_active && !in_battle && !pending_choice && triangle_pressed) {
                    conversation_screen = 1;
                    conversation_target = 1;
                    conversation_selection = 0;
                    message = "You turn to your lead Pokemon and begin a quiet conversation.";
                }

                if (!screen_was_open && !dex_screen && !party_screen && !shop_screen && !craft_screen && !conversation_screen && !achievement_room && !achievement_screen && !scene_active && !in_battle && !pending_choice && l1_pressed) {
                    party_screen = 1;
                    party_selection = 0;
                }

                if (!screen_was_open && !dex_screen && !party_screen && !shop_screen && !craft_screen && !conversation_screen && !achievement_room && !scene_active && !in_battle && !pending_choice && l3_pressed) {
                    dex_screen = 1;
                    dex_selection = 0;
                }

                if (!screen_was_open && !pause_screen && !resumed_from_pause && !dex_screen && !party_screen && !shop_screen && !craft_screen && !conversation_screen && !achievement_room && !achievement_screen && !scene_active && !in_battle && !pending_choice && start_pressed) {
                    pause_screen = 1;
                }

                if (!screen_was_open && !pause_screen && !party_screen && !shop_screen && !craft_screen && !conversation_screen && !achievement_room && !achievement_screen && !scene_active && !in_battle && !pending_choice &&
                    l2_pressed) {
                    /* Keep the opening Kanto chapter in chronological order:
                       the Ash/Pikachu bond scene belongs here; later Brock/Lucy
                       story events remain unavailable until their later arcs. */
                    scene_active = 1;
                    scene_step = 0;
                    scene_type = 0;
                } else if (!screen_was_open && !pause_screen && !party_screen && !shop_screen && !craft_screen && !conversation_screen && !achievement_room && !achievement_screen && !scene_active && !in_battle && !pending_choice &&
                           select_pressed) {
                    message = "Brock's later adventures will unlock in their place in the journey.";
                }

                if (!building_interior && !screen_was_open && !dex_screen && !party_screen && !shop_screen && !craft_screen && !conversation_screen && !achievement_room && !achievement_screen && !scene_active && !in_battle && !pending_choice && circle_pressed) {
                    int wild_nearby = wild_actor_adjacent(region, player_x, player_z);
                    int resident = town_npc_adjacent(region, player_x, player_z);
                    if (wild_nearby >= 0) {
                        int actor_x, actor_z, actor_species;
                        static const unsigned int actor_ids[5][WILD_ACTORS_PER_REGION] = {
                            {6u, 9u}, {0u, 5u}, {0u, 7u}, {0u, 2u}, {3u, 8u}
                        };
                        wild_actor_position_at(region, wild_nearby, &actor_x, &actor_z, &actor_species);
                        wild_species_id = actor_species;
                        conversation_screen = 1;
                        conversation_target = 2;
                        conversation_selection = 0;
                        {
                            int style = pokemon_personality_style(actor_species, actor_ids[region][wild_nearby]);
                            if (style == 0)
                                message = "A playful wild Pokemon bounces closer, curious about you. Speak gently or offer a berry.";
                            else if (style == 1)
                                message = "A shy wild Pokemon watches from a cautious distance. Move gently and let it choose.";
                            else if (style == 2)
                                message = "A bold wild Pokemon holds its ground and studies you. It seems interested in your challenge.";
                            else
                                message = "A stubborn wild Pokemon pauses its wandering, sizing you up in its own time.";
                        }
                    } else if (resident >= 0) {
                        conversation_screen = 1;
                        conversation_target = 0;
                        conversation_selection = 0;
                        message = town_npc_dialogue(region, resident);
                    } else if (region == REGION_PALLET && nearby_landmark(region, player_x, player_z) && nearby_landmark(region, player_x, player_z)[0] == 'P') {
                        if (!helped_villager) {
                            pending_choice = 1;
                            message = declined_villager ?
                                "The neighbour remembers you. They ask once more if you can help." :
                                "A neighbour needs help carrying supplies. Will you help?";
                        } else {
                            conversation_screen = 1; conversation_target = 0; conversation_selection = 0;
                            message = "The neighbour welcomes you back. What would you like to talk about?";
                        }
                    } else if (region == REGION_VIRIDIAN && nearby_landmark(region, player_x, player_z) && nearby_landmark(region, player_x, player_z)[0] == 'P') {
                        conversation_screen = 1; conversation_target = 0; conversation_selection = 0;
                        message = "You approach a local resident. Choose a topic and start talking.";
                    } else if (nearby_landmark(region, player_x, player_z) &&
                               (nearby_landmark(region, player_x, player_z)[0] == 'H' ||
                                nearby_landmark(region, player_x, player_z)[0] == 'N' ||
                                nearby_landmark(region, player_x, player_z)[0] == 'M')) {
                        char building = nearby_landmark(region, player_x, player_z)[0];
                        building_interior = building == 'N' ? 2 : (building == 'M' ? 3 : 1);
                        interior_x = 8;
                        interior_z = 7;
                        message = building_interior == 2 ? "You enter the Pokemon Center." :
                                  (building_interior == 3 ? "You enter the Poke Mart." :
                                   "You step inside the little Kanto home.");
                    } else if (nearby_landmark(region, player_x, player_z) && nearby_landmark(region, player_x, player_z)[0] == 'R') {
                        if (player_hp <= 0) {
                            message = "Your lead Pokemon needs care before another battle. Visit a Pokemon Center.";
                        } else {
                        trainer_battle = 1;
                        trainer_id = (region == REGION_ROUTE2) ? 2 : 1;
                        in_battle = 1;
                        wild_poisoned = 0;
                        if (trainer_id == 1)
                            wild_species_id = route1_trainer_wins == 0 ? 2 : (route1_trainer_wins == 1 ? 4 : 2);
                        else
                            wild_species_id = route2_trainer_wins == 0 ? 3 : (route2_trainer_wins == 1 ? 5 : 3);
                        wild_hp = pokemon_max_hp(wild_species_id);
                    battle_display_wild_hp = (float)wild_hp;
                    battle_display_player_hp = (float)player_hp;
                    battle_anim_tick = battle_anim_kind = 0;
                        dex_seen |= 1u << (wild_species_id - 1);
                        /* Defer memory-card writes until outside the encounter transition. */
                        if (trainer_id == 1)
                            message = route1_trainer_wins == 0 ?
                                "Route 1: The eager bird-catcher smiles. Let us see how you handle my Pidgey!" :
                                (route1_trainer_wins == 1 ? "Route 1 rematch! I trained a forest partner for you!" : "The Route 1 trainer waves. Ready for another friendly challenge?");
                        else
                            message = route2_trainer_wins == 0 ?
                                "Route 2: My Rattata is quick! Try to keep up!" :
                                (route2_trainer_wins == 1 ? "Route 2 rematch! I learned from last time. My Weedle is ready!" : "The Route 2 youngster laughs. One more race to the finish?");
                        }
                    } else if (nearby_landmark(region, player_x, player_z) && nearby_landmark(region, player_x, player_z)[0] == 'N') {
                        player_hp = pokemon_max_hp_for_level((int)party_species[0], pokemon_level[0]);
                        for (int i = 0; i < party_count; ++i) {
                            pokemon_hp[i] = pokemon_max_hp_for_level((int)party_species[i], pokemon_level[i]);
                            pokemon_quick_pp[i] = 35;
                            pokemon_power_pp[i] = 25;
                        }
                        save_move_pp(party_individual_id);
                        save_pokemon_hp(party_individual_id, party_species);
                        save_available = save_game(helped_villager, declined_villager,
                            village_trust, lucy_relationship, brock_comedy_count,
                            friendship_memory, battle_victories, battle_escapes);
                        save_world(region, player_x, player_z);
                        save_party(party_count, party_species, party_individual_id, next_individual_id, capture_balls);
                        save_bonds(party_individual_id, pokemon_bond, pokemon_memory, wild_trust);
                        save_dex(dex_model, dex_seen, dex_caught);
                        message = save_available ?
                            "Nurse Joy has restored your lead Pokemon to full health. Recovery checkpoint saved." :
                            "Your lead Pokemon is fully healed, but the adventure save could not be written.";
                    } else if (nearby_landmark(region, player_x, player_z) && nearby_landmark(region, player_x, player_z)[0] == 'M') {
                        shop_screen = 1;
                        shop_selection = 0;
                        message = "Welcome to Viridian Poke Mart. Browse the shelves and choose your supplies.";
                    } else if (nearby_landmark(region, player_x, player_z) && nearby_landmark(region, player_x, player_z)[0] == 'G') {
                        message = "The Viridian Gym is part of the later Kanto challenge. Its doors remain closed for now.";
                    } else if (region == REGION_FOREST && nearby_landmark(region, player_x, player_z) && nearby_landmark(region, player_x, player_z)[0] == 'B') {
                        berries = clamp(berries + 3, 0, 999);
                        save_shop(money,potions,antidotes,food_packs,hygiene_kits,home_crates,berries,herbs,fiber,wood,mushrooms,ore);
                        message = "You gather three ripe berries from the forest. Your supplies have been saved.";
                    } else if (region == REGION_FOREST && nearby_landmark(region, player_x, player_z) && nearby_landmark(region, player_x, player_z)[0] == 'U') {
                        mushrooms = clamp(mushrooms + 2, 0, 999);
                        save_shop(money,potions,antidotes,food_packs,hygiene_kits,home_crates,berries,herbs,fiber,wood,mushrooms,ore);
                        message = "You gather two forest mushrooms. They have been added to your saved crafting supplies.";
                    } else if (world_tile(region, player_x, player_z) == 'g') {
                        if (player_hp <= 0) {
                            message = "Your lead Pokemon is exhausted. Visit a Pokemon Center before entering tall grass again.";
                        } else {
                        in_battle = 1;
                        wild_poisoned = 0;
                        if (region == REGION_FOREST) {
                            int encounter_roll = battle_victories * 3 + battle_escapes * 5 +
                                party_count + player_x * 7 + player_z * 11;
                            /* The patch of grass and the trainer's route through it influence sightings. */
                            wild_species_id = ((encounter_roll + 1) % 9 == 0) ? 1 :
                                4 + (encounter_roll % 4);
                        } else if (region == REGION_ROUTE2) {
                            wild_species_id = 2 + ((battle_victories + battle_escapes + party_count) % 4);
                        } else {
                            wild_species_id = 2 + ((battle_victories + battle_escapes + party_count) % 2);
                        }
                        wild_hp = pokemon_max_hp(wild_species_id);
                        dex_seen |= 1u << (wild_species_id - 1);
                        /* Do not perform synchronous memory-card I/O while opening battle. */
                        message = "A wild Pokemon appeared! SQUARE: attack, CIRCLE: capture, TRIANGLE: flee.";
                        }
                    } else {
                        message = interact_with_landmark(region, player_x, player_z);
                    }
                }

                if (!dex_screen && !party_screen && !shop_screen && !craft_screen && !conversation_screen && !achievement_room && !achievement_screen && !scene_active && !in_battle && !pending_choice && square_pressed && world_tile(region, player_x, player_z) == 'g') {
                    int encounter_roll = battle_victories * 3 + battle_escapes * 5 +
                        party_count + player_x * 7 + player_z * 11;
                    if (region == REGION_FOREST)
                        /* Match the grass encounter table, including the rare Pikachu sighting. */
                        wild_species_id = ((encounter_roll + 1) % 9 == 0) ? 1 : 4 + (encounter_roll % 4);
                    else if (region == REGION_ROUTE2)
                        wild_species_id = 2 + (encounter_roll % 4);
                    else
                        wild_species_id = 2 + (encounter_roll % 2);
                    in_battle = 1;
                    trainer_battle = 0;
                    wild_poisoned = 0;
                    wild_hp = pokemon_max_hp(wild_species_id);
                    dex_seen |= 1u << (wild_species_id - 1);
                    /* Battle entry must stay free of synchronous memory-card writes. */
                    classic_menu_selection = 0;
                    message = "A wild Pokemon appeared! Choose FIGHT, then press SQUARE or CROSS to attack.";
                }

                previous_buttons = pressed;
            }
        } else if (state == PAD_STATE_DISCONN) {
            connected = 0;
            previous_buttons = 0xFFFF;
        }

        if (in_battle) {
            battle_clock++;
            if (battle_style == 0) {
                if (classic_enemy_pending) {
                    classic_enemy_pending = 0;
                    enemy_clock = 90;
                }
            } else {
                if (dodge_ticks > 0) dodge_ticks--;
                enemy_clock++;
            }
            if (enemy_clock >= 90) {
                enemy_clock = 0;
                if (dodge_ticks > 0) message = "Perfect dodge! Your Pokémon avoided the incoming move.";
                else if (shield_ready) {
                    int incoming = (pokemon_enemy_power(wild_species_id) + 1) / 2;
                    shield_ready = 0;
                    if (pokemon_bond[0] >= 80 && incoming > 1) incoming--;
                    battle_anim_kind = 3;
                    battle_anim_tick = 20;
                    battle_anim_kind = 3;
                    battle_anim_tick = 20;
                    player_hp -= incoming;
                    pokemon_hp[0] = player_hp > 0 ? player_hp : 0;
                    save_pokemon_hp(party_individual_id, party_species);
                    pokemon_memory[0] |= 128u;
                    save_bonds(party_individual_id,pokemon_bond,pokemon_memory,wild_trust);
                    message = "Countershield! Your Pokémon reduced the impact.";
                } else if (scare_ready) {
                    scare_ready = 0;
                    enemy_clock = -35;
                    message = "Intimidation worked! The opponent hesitated.";
                } else {
                    int incoming = pokemon_enemy_power(wild_species_id);
                    if (pokemon_bond[0] >= 80 && incoming > 1) incoming--;
                    player_hp -= incoming;
                    pokemon_hp[0] = player_hp > 0 ? player_hp : 0;
                    save_pokemon_hp(party_individual_id, party_species);
                    pokemon_memory[0] |= 128u;
                    save_bonds(party_individual_id,pokemon_bond,pokemon_memory,wild_trust);
                    message = "Opponent attacks! Move, dodge, or prepare a counter!";
                }
                if (wild_poisoned && wild_hp > 1) {
                    wild_hp--;
                    message = "Poison saps the opponent's strength!";
                }
                if (player_hp <= 0) {
                    player_hp = 0;
                    pokemon_hp[0] = 0;
                    save_pokemon_hp(party_individual_id, party_species);
                    in_battle = 0;
                    trainer_battle = 0;
                    message = "Your Pokémon needs rest. Visit the Pokémon Center.";
                }
            }
        } else {
            enemy_clock = 0;
            dodge_ticks = 0;
            classic_enemy_pending = 0;
        }

        if (pause_screen) {
            draw_world_graphics(region, player_x, player_z, connected, sprinting,
                                in_battle, player_hp, wild_hp, wild_species_id,
                                party_count, 0, 0, 0, "", party_species,
                                party_individual_id, pokemon_bond, pokemon_memory, 1, 0, 0, 0, 0, 0, 0, capture_balls);
        } else if (conversation_screen) {
            draw_world_graphics(region, player_x, player_z, connected, sprinting,
                                in_battle, player_hp, wild_hp, wild_species_id,
                                party_count, 1, conversation_selection, conversation_target,
                                message, party_species, party_individual_id, pokemon_bond, pokemon_memory, 0, 0, 0, 0, 0, 0, 0, capture_balls);
        } else if (craft_screen) {
            scr_clear();scr_printf("CRAFTING & COOKING RECIPE BOOK\n==============================\n\n");
            scr_printf("%s Potion: 2 herbs + 1 berry\n",craft_selection==0?">":" ");
            scr_printf("%s Antidote: 2 herbs + 1 mushroom\n",craft_selection==1?">":" ");
            scr_printf("%s Berry meal: 2 berries + 1 mushroom\n",craft_selection==2?">":" ");
            scr_printf("%s Poke Ball: 2 fiber + 1 wood\n",craft_selection==3?">":" ");
            scr_printf("%s Home crate: 3 wood + 2 fiber\n",craft_selection==4?">":" ");
            scr_printf("%s Hygiene kit: 1 herb + 1 berry\n",craft_selection==5?">":" ");
            scr_printf("\nBerries %d Herbs %d Fiber %d Wood %d Mushrooms %d Ore %d\n",berries,herbs,fiber,wood,mushrooms,ore);
            scr_printf("SQUARE: recipe | CROSS: craft | TRIANGLE: back\n");
        } else if (shop_screen) {
            draw_shop(shop_selection, money, capture_balls, potions, antidotes, food_packs, hygiene_kits, home_crates);
        } else if (dex_screen) {
            draw_world_graphics(region, player_x, player_z, connected, sprinting,
                                in_battle, player_hp, wild_hp, wild_species_id,
                                party_count, 0, 0, 0, "", party_species,
                                party_individual_id, pokemon_bond, pokemon_memory, 0,
                                1, dex_selection, dex_seen, dex_caught, 0, 0, capture_balls);
        } else if (party_screen) {
            draw_world_graphics(region, player_x, player_z, connected, sprinting,
                                in_battle, player_hp, wild_hp, wild_species_id,
                                party_count, 0, 0, 0, "", party_species,
                                party_individual_id, pokemon_bond, pokemon_memory, 0,
                                0, 0, 0, 0, 1, party_selection, capture_balls);
        } else if (achievement_room) {
            draw_achievement_room(achievement_mask, room_selection, brock_comedy_count);
        } else if (achievement_screen) {
            draw_achievement_archive(achievement_mask, achievement_save_available, brock_comedy_count);
        } else if (scene_active) {
            draw_story_scene(scene_type, scene_step, friendship_achievement, brock_achievement, lucy_achievement, lucy_relationship, brock_comedy_count, battle_victories);
        } else if (in_battle) {
            /* Render the battle through the GS graphics path. The text-console
               diagnostic renderer does not replace the previous GS frame, so
               ARMSX2 can appear frozen on the overworld even while input runs. */
            draw_world_graphics(region, player_x, player_z, connected, sprinting,
                                1, player_hp, wild_hp, wild_species_id,
                                party_count, 0, 0, 0, message, party_species,
                                party_individual_id, pokemon_bond, pokemon_memory,
                                0, 0, 0, 0, 0, 0, 0, capture_balls);
        } else {
            draw_world_graphics(region, player_x, player_z, connected, sprinting,
                                in_battle, player_hp, wild_hp, wild_species_id,
                                party_count, 0, 0, 0, "", party_species, party_individual_id, pokemon_bond, pokemon_memory, 0, 0, 0, 0, 0, 0, 0, capture_balls);
        }
        DelayThread(16000);
    }

    return 0;
}
