#include "atm_wall.h"

// Keep in sync with data/atm_malware_wall.json (pack v1, 2026-12-23).
const int kAtmWallSampleRecords = 145;

const AtmFamily kAtmFamilies[] = {
    {"Ploutus", "2013-08-28", "JACKPOT",
     "The defining ATM jackpot family. Installed with physical or insider access; a mule empties cassettes on command. Variants: Ploutus, Ploutus-I, Ploutus-D."},
    {"Tyupkin", "2014-04-09", "JACKPOT",
     "Early mass-jackpotting family spread via boot media and weak ATM network segmentation; cash dispensed on a time-locked keypad code."},
    {"Skimer", "2009-03-21", "CARD DATA",
     "One of the first ATM malware families found in the wild. Harvests magnetic-stripe data and PIN blocks for later cash-out with cloned cards."},
    {"GreenDispenser", "2015-06-04", "JACKPOT",
     "Jackpotting family that erases itself after a run and required a second attacker-held PIN - early two-factor control inside ATM malware."},
    {"Alice", "2014-11-25", "JACKPOT",
     "Small purpose-built dispenser malware: no network features, triggered locally by a mule with physical access."},
    {"Cutlet", "2016-08-04", "JACKPOT",
     "Commodity jackpotting tool sold in forums with a point-and-click interface - ATM malware becoming a product, not just a craft."},
    {"ATMii", "2017-04-12", "JACKPOT",
     "Injects into the ATM's own dispenser process instead of replacing it, blending into legitimate XFS operations."},
    {"ATMripper", "2016-08-26", "JACKPOT",
     "Combined cash-out and card-data theft - rips money and track data from the same infected machine."},
    {"ATMSpitter", "2016-08-02", "JACKPOT",
     "Straightforward dispenser malware from the 2016 wave that pushed banks toward application whitelisting on ATMs."},
    {"ATMitch", "2016-06-27", "REMOTE",
     "Remote-triggered cash-outs after attackers pivoted from a bank's internal network into its ATM fleet. A landmark segmentation case."},
    {"Atmosphere", "2017-03-14", "JACKPOT",
     "Jackpotting family from the 2017-2018 wave; typical of the era's copycat dispenser tools."},
    {"WinPot", "2018-03-16", "DISPENSE UI",
     "Dispenser malware with a slot-machine-style on-screen interface showing cassette counts - built for mules with no technical skill."},
    {"DispCash", "2017-03-02", "DISPENSE",
     "A cluster of dispenser tools (incl. a Java variant and DispCashBR) targeting the XFS cash-dispense path directly."},
    {"Prilex", "2016-02-11", "CARD DATA",
     "Brazilian family that grew from ATM attacks into a full point-of-sale ecosystem - the bridge between ATM malware and payment fraud."},
    {"Suceful", "2015-09-11", "CARD DATA",
     "Early family that could suppress card-reader errors and retain victim cards by manipulating the ATM's own fault handling."},
    {"Ligsterac", "2009-03-18", "CARD DATA",
     "Among the oldest entries on the wall (2009), from the first generation of ATM-targeting code ever catalogued."},
    {"NeoPocket", "2014-04-29", "CARD DATA",
     "Single-sample family on the wall; card-data theft oriented, from the same early period as Tyupkin."},
    {"FiXS", "2023-02-11", "JACKPOT",
     "Newest family on the wall (2023), seen against Latin American banks - the scene is still active, so this pack updates via Definition Updates."},
};

const std::size_t kAtmFamilyCount = sizeof(kAtmFamilies) / sizeof(kAtmFamilies[0]);
