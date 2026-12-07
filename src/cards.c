/* Generated from ArcoMage HD by Tom Chen (MIT); see LICENSE and THIRD_PARTY.md. */
#include "game.h"
const Card cards[CARD_COUNT] = {
    {"Brick Shortage", "All players lose 8 bricks", 0, 0, 3, 0},
    {"Lucky Cache", "+2 Bricks. +2 Gems. Play again", 0, 0, 1, 1},
    {"Friendly Terrain", "+1 Wall. Play again", 0, 1, 2, 1},
    {"Miners", "+1 Quarry", 0, 3, 3, 0},
    {"Mother Lode", "If quarry < enemy quarry, +2 quarry. Else, +1 quarry", 0, 4, 3, 0},
    {"Dwarven Miners", "+4 Wall, +1 quarry", 0, 7, 2, 0},
    {"Work Overtime", "+5 Wall. You lose 6 gems", 0, 2, 3, 0},
    {"Copping the Tech", "If quarry < enemy quarry, quarry = enemy quarry", 0, 5, 2, 0},
    {"Basic Wall", "+3 Wall", 0, 2, 3, 0},
    {"Sturdy Wall", "+4 Wall", 0, 3, 2, 0},
    {"Innovations", "+1 To all player's quarrys, you gain 4 gems", 0, 2, 3, 0},
    {"Foundations", "If wall = 0, +6 wall, else +3 wall", 0, 3, 3, 0},
    {"Tremors", "All walls take 5 damage. Play again", 0, 7, 2, 1},
    {"Secret Room", "+1 Magic. Play again", 0, 8, 1, 1},
    {"Earthquake", "-1 To all player's quarrys", 0, 0, 3, 0},
    {"Big Wall", "+6 Wall", 0, 5, 3, 0},
    {"Collapse!", "-1 Enemy quarry", 0, 4, 2, 0},
    {"New Equipment", "+2 Quarry", 0, 6, 2, 0},
    {"Strip Mine", "-1 Quarry. +10 Wall. You gain 5 gems", 0, 0, 2, 0},
    {"Reinforced Wall", "+8 Wall", 0, 8, 3, 0},
    {"Porticulus", "+5 Wall, +1 dungeon", 0, 9, 2, 0},
    {"Crystal Rocks", "+7 Wall, gain 7 gems", 0, 9, 2, 0},
    {"Harmonic Ore", "+6 Wall, +3 tower", 0, 11, 2, 0},
    {"Mondo Wall", "+12 Wall", 0, 13, 2, 0},
    {"Focused Designs", "+8 Wall, +5 tower", 0, 15, 2, 0},
    {"Great Wall", "+15 Wall", 0, 16, 2, 0},
    {"Rock Launcher", "+6 Wall. 10 Damage to enemy", 0, 18, 2, 0},
    {"Dragon's Heart", "+20 Wall. +8 Tower", 0, 24, 2, 0},
    {"Forced Labor", "+9 Wall, lose 5 recruits", 0, 7, 2, 0},
    {"Rock Garden", "+1 Wall. +1 Tower. +2 Recruits", 0, 1, 2, 0},
    {"Flood Water", "Player(s) with lowest wall are -1 Dungeon and 2 damage to tower", 0, 6, 3, 0},
    {"Barracks", "+6 Recruits, +6 wall. If dungeon < enemy dungeon, +1 dungeon", 0, 10, 2, 0},
    {"Battlements", "+7 Wall, 6 damage to enemy", 0, 14, 2, 0},
    {"Shift", "Switch your wall with enemy wall", 0, 17, 2, 0},
    {"Quartz", "+1 Tower. Play again", 1, 1, 2, 1},
    {"Smoky Quartz", "1 Damage to enemy tower. Play again", 1, 2, 2, 1},
    {"Amethyst", "+3 Tower", 1, 2, 3, 0},
    {"Spell Weavers", "+1 Magic", 1, 3, 2, 0},
    {"Prism", "Draw 1 card. Discard 1 card. Play again", 1, 2, 1, 2},
    {"Lodestone", "+3 Tower. This card can't be discarded without playing it", 1, 5, 2, 4},
    {"Solar Flare", "+2 Tower. 2 Damage to enemy tower", 1, 4, 3, 0},
    {"Crystal Matrix", "+1 Magic. +3 Tower. +1 Enemy tower", 1, 6, 2, 0},
    {"Gemstone Flaw", "3 Damage to enemy tower", 1, 2, 3, 0},
    {"Ruby", "+5 Tower", 1, 3, 3, 0},
    {"Gem Spear", "5 Damage to enemy tower", 1, 4, 3, 0},
    {"Power Burn", "5 Damage to your tower. +2 Magic", 1, 3, 2, 0},
    {"Harmonic Vibe", "+1 Magic. +3 Tower. +3 Wall", 1, 7, 2, 0},
    {"Parity", "All player's magic equals the highest player's magic", 1, 7, 2, 0},
    {"Emerald", "+8 Tower", 1, 6, 2, 0},
    {"Pearl of Wisdom", "+5 Tower. +1 Magic", 1, 9, 2, 0},
    {"Shatterer", "-1 Magic. 9 Damage to enemy tower", 1, 8, 3, 0},
    {"Crumblestone", "+5 Tower. Enemy loses 6 bricks", 1, 7, 2, 0},
    {"Sapphire", "+11 Tower", 1, 10, 2, 0},
    {"Discord", "7 Damage to all towers, all players magic -1", 1, 5, 3, 0},
    {"Fire Ruby", "+6 Tower. 4 Damage to enemy tower", 1, 13, 2, 0},
    {"Quarry's Help", "+7 Tower. Lose 10 bricks", 1, 4, 2, 0},
    {"Crystal Shield", "+8 Tower. +3 Wall", 1, 12, 2, 0},
    {"Empathy Gem", "+8 Tower. +1 Dungeon", 1, 14, 2, 0},
    {"Diamond", "+15 Tower", 1, 16, 2, 0},
    {"Sanctuary", "+10 Tower. +5 Wall, gain 5 recruits", 1, 15, 2, 0},
    {"Lava Jewel", "+12 Tower. 6 Damage to enemy", 1, 17, 2, 0},
    {"Dragon's Eye", "+20 Tower", 1, 21, 2, 0},
    {"Crystallize", "+11 Tower. -6 Wall", 1, 8, 2, 0},
    {"Bag of Baubles", "If tower < enemy tower, +2 tower. Else +1 tower", 1, 0, 2, 0},
    {"Rainbow", "+1 Tower to all players. You gain 3 gems", 1, 0, 2, 0},
    {"Apprentice", "+4 Tower, you lose 3 recruits, 2 damage to enemy tower", 1, 5, 3, 0},
    {"Lightning Shard", "If Tower > enemy wall, 8 damage to enemy tower. Else 8 damage", 1, 11, 2, 0},
    {"Phase Jewel", "+13 Tower. +6 Recruits. +6 Bricks", 1, 18, 2, 0},
    {"Mad Cow Disease", "All players lose 6 recruits", 2, 0, 2, 0},
    {"Faerie", "2 Damage. Play again", 2, 1, 1, 1},
    {"Moody Goblins", "4 Damage. You lose 3 gems", 2, 1, 3, 0},
    {"Minotaur", "+1 Dungeon", 2, 3, 2, 0},
    {"Elven Scout", "Draw 1 card. Discard 1 card. Play again", 2, 2, 1, 2},
    {"Goblin Mob", "6 Damage. You take 3 damage", 2, 3, 3, 0},
    {"Goblin Archers", "3 Damage to enemy tower. You take 1 damage", 2, 4, 2, 0},
    {"Shadow Faerie", "2 Damage to enemy tower. Play again", 2, 6, 2, 1},
    {"Orc", "5 Damage", 2, 3, 3, 0},
    {"Dwarves", "4 Damage. +3 Wall", 2, 5, 3, 0},
    {"Little Snakes", "4 Damage to enemy tower", 2, 6, 3, 0},
    {"Troll Trainer", "+2 Dungeon", 2, 7, 3, 0},
    {"Tower Gremlin", "2 Damage. +4 Tower. +2 Wall", 2, 8, 2, 0},
    {"Full Moon", "+1 to all player's dungeon. You gain 3 recruits", 2, 0, 2, 0},
    {"Slasher", "6 Damage", 2, 5, 3, 0},
    {"Ogre", "7 Damage", 2, 6, 3, 0},
    {"Rabid Sheep", "6 Damage. Enemy loses 3 recruits", 2, 6, 3, 0},
    {"Imp", "6 Damage. All players lose 5 bricks, gems and recruits", 2, 5, 3, 0},
    {"Spizzer", "If enemy wall = 0, 10 damage, else 6 damage", 2, 8, 2, 0},
    {"Werewolf", "9 Damage", 2, 9, 2, 0},
    {"Corrosion Cloud", "If enemy wall > 0, 10 damage, else 7 damage", 2, 11, 2, 0},
    {"Unicorn", "If magic > enemy magic, 12 damage, else 8 damage", 2, 9, 2, 0},
    {"Elven Archers", "If wall > enemy wall, 6 damage to enemy tower, else 6 damage", 2, 10, 2, 0},
    {"Succubus", "5 Damage to enemy tower, enemy loses 8 recruits", 2, 14, 2, 0},
    {"Rock Stompers", "8 Damage, -1 enemy quarry", 2, 11, 2, 0},
    {"Thief", "Enemy loses 10 gems, 5 bricks, you gain 1/2 amt. round up", 2, 12, 2, 0},
    {"Stone Giant", "10 Damage. +4 Wall", 2, 15, 2, 0},
    {"Vampire", "10 Damage. Enemy loses 5 recruits, -1 enemy dungeon", 2, 17, 2, 0},
    {"Dragon", "20 Damage. Enemy loses 10 gems, -1 enemy dungeon", 2, 25, 2, 0},
    {"Spearman", "If wall > enemy wall do 3 damage else do 2 damage", 2, 2, 3, 0},
    {"Gnome", "3 Damage. +1 Gem", 2, 2, 3, 0},
    {"Berserker", "8 Damage. 3 Damage to your tower", 2, 4, 3, 0},
    {"Warlord", "13 Damage. You lose 3 gems", 2, 13, 2, 0},
    {"Pegasus Lancer", "12 Damage to enemy tower", 2, 18, 2, 0}
};
void card_effect(int id, Person *p, Person *o) {
    switch(id) {
    case 0: {
        chg(p, BRICKS, -8);
        chg(o, BRICKS, -8);
        break;
    }
    case 1: {
        chg(p, BRICKS, 2);
        chg(p, GEMS, 2);
        break;
    }
    case 2: {
        chg(p, WALL, 1);
        break;
    }
    case 3: {
        chg(p, BRICKPROD, 1);
        break;
    }
    case 4: {
        if (p->v[BRICKPROD] < o->v[BRICKPROD]) {
        chg(p, BRICKPROD, 2);
        } else {
        chg(p, BRICKPROD, 1);
        }
        break;
    }
    case 5: {
        chg(p, WALL, 4);
        chg(p, BRICKPROD, 1);
        break;
    }
    case 6: {
        chg(p, WALL, 5);
        chg(p, GEMS, -6);
        break;
    }
    case 7: {
        if (p->v[BRICKPROD] < o->v[BRICKPROD]) {
        put(p, BRICKPROD, o->v[BRICKPROD]);
        }
        break;
    }
    case 8: {
        chg(p, WALL, 3);
        break;
    }
    case 9: {
        chg(p, WALL, 4);
        break;
    }
    case 10: {
        chg(p, BRICKPROD, 1);
        chg(o, BRICKPROD, 1);
        chg(p, GEMS, 4);
        break;
    }
    case 11: {
        chg(p, WALL, p->v[WALL] == 0 ? 6 : 3);
        break;
    }
    case 12: {
        chg(p, WALL, -5);
        chg(o, WALL, -5);
        break;
    }
    case 13: {
        chg(p, GEMPROD, 1);
        break;
    }
    case 14: {
        chg(p, BRICKPROD, -1);
        chg(o, BRICKPROD, -1);
        break;
    }
    case 15: {
        chg(p, WALL, 6);
        break;
    }
    case 16: {
        chg(o, BRICKPROD, -1);
        break;
    }
    case 17: {
        chg(p, BRICKPROD, 2);
        break;
    }
    case 18: {
        chg(p, BRICKPROD, -1);
        chg(p, WALL, 10);
        chg(p, GEMS, 5);
        break;
    }
    case 19: {
        chg(p, WALL, 8);
        break;
    }
    case 20: {
        chg(p, WALL, 5);
        chg(p, RECRUITPROD, 1);
        break;
    }
    case 21: {
        chg(p, WALL, 7);
        chg(p, GEMS, 7);
        break;
    }
    case 22: {
        chg(p, WALL, 6);
        chg(p, TOWER, 3);
        break;
    }
    case 23: {
        chg(p, WALL, 12);
        break;
    }
    case 24: {
        chg(p, WALL, 8);
        chg(p, TOWER, 5);
        break;
    }
    case 25: {
        chg(p, WALL, 15);
        break;
    }
    case 26: {
        chg(p, WALL, 6);
        damage(o, 10);
        break;
    }
    case 27: {
        chg(p, WALL, 20);
        chg(p, TOWER, 8);
        break;
    }
    case 28: {
        chg(p, WALL, 9);
        chg(p, RECRUITS, -5);
        break;
    }
    case 29: {
        chg(p, WALL, 1);
        chg(p, TOWER, 1);
        chg(p, RECRUITS, 2);
        break;
    }
    case 30: {
        if (o->v[WALL] < p->v[WALL]) {
        chg(o, RECRUITPROD, -1);
        chg(o, TOWER, -2);
        } else if (p->v[WALL] == o->v[WALL]) {
        chg(o, RECRUITPROD, -1);
        chg(o, TOWER, -2);
        chg(p, RECRUITPROD, -1);
        chg(p, TOWER, -2);
        } else {
        chg(p, RECRUITPROD, -1);
        chg(p, TOWER, -2);
        }
        break;
    }
    case 31: {
        chg(p, RECRUITS, 6);
        chg(p, WALL, 6);
        if (p->v[RECRUITPROD] < o->v[RECRUITPROD]) {
        chg(p, RECRUITPROD, 1);
        }
        break;
    }
    case 32: {
        chg(p, WALL, 7);
        damage(o, 6);
        break;
    }
    case 33: {
        int pWallOriginal = p->v[WALL];
        put(p, WALL, o->v[WALL]);
        put(o, WALL, pWallOriginal);
        break;
    }
    case 34: {
        chg(p, TOWER, 1);
        break;
    }
    case 35: {
        chg(o, TOWER, -1);
        break;
    }
    case 36: {
        chg(p, TOWER, 3);
        break;
    }
    case 37: {
        chg(p, GEMPROD, 1);
        break;
    }
    case 38: {

        break;
    }
    case 39: {
        chg(p, TOWER, 3);
        break;
    }
    case 40: {
        chg(p, TOWER, 2);
        chg(o, TOWER, -2);
        break;
    }
    case 41: {
        chg(p, GEMPROD, 1);
        chg(p, TOWER, 3);
        chg(o, TOWER, 1);
        break;
    }
    case 42: {
        chg(o, TOWER, -3);
        break;
    }
    case 43: {
        chg(p, TOWER, 5);
        break;
    }
    case 44: {
        chg(o, TOWER, -5);
        break;
    }
    case 45: {
        chg(p, TOWER, -5);
        chg(p, GEMPROD, 2);
        break;
    }
    case 46: {
        chg(p, GEMPROD, 1);
        chg(p, TOWER, 3);
        chg(p, WALL, 3);
        break;
    }
    case 47: {
        int max = maxv(o->v[GEMPROD], p->v[GEMPROD]);
        put(p, GEMPROD, max);
        put(o, GEMPROD, max);
        break;
    }
    case 48: {
        chg(p, TOWER, 8);
        break;
    }
    case 49: {
        chg(p, TOWER, 5);
        chg(p, GEMPROD, 1);
        break;
    }
    case 50: {
        chg(p, GEMPROD, -1);
        chg(o, TOWER, -9);
        break;
    }
    case 51: {
        chg(p, TOWER, 5);
        chg(o, BRICKS, -6);
        break;
    }
    case 52: {
        chg(p, TOWER, 11);
        break;
    }
    case 53: {
        chg(p, TOWER, -7);
        chg(o, TOWER, -7);
        chg(p, GEMPROD, -1);
        chg(o, GEMPROD, -1);
        break;
    }
    case 54: {
        chg(p, TOWER, 6);
        chg(o, TOWER, -4);
        break;
    }
    case 55: {
        chg(p, TOWER, 7);
        chg(p, BRICKS, -10);
        break;
    }
    case 56: {
        chg(p, TOWER, 8);
        chg(p, WALL, 3);
        break;
    }
    case 57: {
        chg(p, TOWER, 8);
        chg(p, RECRUITPROD, 1);
        break;
    }
    case 58: {
        chg(p, TOWER, 15);
        break;
    }
    case 59: {
        chg(p, TOWER, 10);
        chg(p, WALL, 5);
        chg(p, RECRUITS, 5);
        break;
    }
    case 60: {
        chg(p, TOWER, 12);
        damage(o, 6);
        break;
    }
    case 61: {
        chg(p, TOWER, 20);
        break;
    }
    case 62: {
        chg(p, TOWER, 11);
        chg(p, WALL, -6);
        break;
    }
    case 63: {
        if (p->v[TOWER] < o->v[TOWER]) {
        chg(p, TOWER, 2);
        } else {
        chg(p, TOWER, 1);
        }
        break;
    }
    case 64: {
        chg(p, TOWER, 1);
        chg(o, TOWER, 1);
        chg(p, GEMS, 3);
        break;
    }
    case 65: {
        chg(p, TOWER, 4);
        chg(p, RECRUITS, -3);
        chg(o, TOWER, -2);
        break;
    }
    case 66: {
        if (p->v[TOWER] > o->v[WALL]) {
        chg(o, TOWER, -8);
        } else {
        damage(o, 8);
        }
        break;
    }
    case 67: {
        chg(p, TOWER, 13);
        chg(p, RECRUITS, 6);
        chg(p, BRICKS, 6);
        break;
    }
    case 68: {
        chg(p, RECRUITS, -6);
        chg(o, RECRUITS, -6);
        break;
    }
    case 69: {
        damage(o, 2);
        break;
    }
    case 70: {
        damage(o, 4);
        chg(p, GEMS, -3);
        break;
    }
    case 71: {
        chg(p, RECRUITPROD, 1);
        break;
    }
    case 72: {

        break;
    }
    case 73: {
        damage(o, 6);
        damage(p, 3);
        break;
    }
    case 74: {
        chg(o, TOWER, -3);
        damage(p, 1);
        break;
    }
    case 75: {
        chg(o, TOWER, -2);
        break;
    }
    case 76: {
        damage(o, 5);
        break;
    }
    case 77: {
        damage(o, 4);
        chg(p, WALL, 3);
        break;
    }
    case 78: {
        chg(o, TOWER, -4);
        break;
    }
    case 79: {
        chg(p, RECRUITPROD, 2);
        break;
    }
    case 80: {
        damage(o, 2);
        chg(p, TOWER, 4);
        chg(p, WALL, 2);
        break;
    }
    case 81: {
        chg(p, RECRUITPROD, 1);
        chg(o, RECRUITPROD, 1);
        chg(p, RECRUITS, 3);
        break;
    }
    case 82: {
        damage(o, 6);
        break;
    }
    case 83: {
        damage(o, 7);
        break;
    }
    case 84: {
        damage(o, 6);
        chg(o, RECRUITS, -3);
        break;
    }
    case 85: {
        damage(o, 6);
        chg(p, BRICKS, -5);
        chg(p, GEMS, -5);
        chg(p, RECRUITS, -5);
        chg(o, BRICKS, -5);
        chg(o, GEMS, -5);
        chg(o, RECRUITS, -5);
        break;
    }
    case 86: {
        if (o->v[WALL] == 0) {
        damage(o, 10);
        } else {
        damage(o, 6);
        }
        break;
    }
    case 87: {
        damage(o, 9);
        break;
    }
    case 88: {
        if (o->v[WALL] > 0) {
        damage(o, 10);
        } else {
        damage(o, 7);
        }
        break;
    }
    case 89: {
        if (p->v[GEMPROD] > o->v[GEMPROD]) {
        damage(o, 12);
        } else {
        damage(o, 8);
        }
        break;
    }
    case 90: {
        if (p->v[WALL] > o->v[WALL]) {
        chg(o, TOWER, -6);
        } else {
        damage(o, 6);
        }
        break;
    }
    case 91: {
        chg(o, TOWER, -5);
        chg(o, RECRUITS, -8);
        break;
    }
    case 92: {
        damage(o, 8);
        chg(o, BRICKPROD, -1);
        break;
    }
    case 93: {
        chg(p, GEMS, halfup(o->v[GEMS] >= 10 ? 10 : o->v[GEMS]));
        chg(p, BRICKS, halfup(o->v[BRICKS] >= 5 ? 5 : o->v[BRICKS]));
        chg(o, GEMS, -10);
        chg(o, BRICKS, -5);
        break;
    }
    case 94: {
        damage(o, 10);
        chg(p, WALL, 4);
        break;
    }
    case 95: {
        damage(o, 10);
        chg(o, RECRUITS, -5);
        chg(o, RECRUITPROD, -1);
        break;
    }
    case 96: {
        damage(o, 20);
        chg(o, GEMS, -10);
        chg(o, RECRUITPROD, -1);
        break;
    }
    case 97: {
        if (p->v[WALL] > o->v[WALL]) {
        damage(o, 3);
        } else {
        damage(o, 2);
        }
        break;
    }
    case 98: {
        damage(o, 3);
        chg(p, GEMS, 1);
        break;
    }
    case 99: {
        damage(o, 8);
        chg(p, TOWER, -3);
        break;
    }
    case 100: {
        damage(o, 13);
        chg(p, GEMS, -3);
        break;
    }
    case 101: {
        chg(o, TOWER, -12);
        break;
    }
    }
}
