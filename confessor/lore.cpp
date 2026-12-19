#include "lore.hpp"

using namespace std;

// Full 10-chapter purgatory lore: Julian (violinist) & Clara (choir singer).
// Julian sold his soul to pay for Clara's treatment, then let the pact poison
// his devotion into obsession, cowardice, and silence.
//
// Each level's clues rely on subtle cross-references (weather, candle wax,
// injuries, pawn slips, choir rehearsals, dates without explicit step numbers).
static const vector<LoreNote> ALL_NOTES = {
    // -------------------------------------------------------------------------
    // LEVEL 1 - 1 chest (3 notes): Before the Pact
    // True order: First autumn frost -> Clara coughs in rehearsal -> Julian pawns mother's violin
    // -------------------------------------------------------------------------
    {1, 0, "L1_N1", "Pawnshop Ticket", "Mercer & Sons - Late October",
     "Received from J. Vance: one spruce violin (engraved 'M.V.'), case worn bare. "
     "Clerk notes seller kept his wedding band on, said it was 'only for the apothecary's "
     "tonic-the frost came three days ago and her fever won't break.' Loan: 40 silver."},
    {1, 0, "L1_N2", "Choir Director's Note", "St. Jude Choir - Sunday Vespers",
     "Clara collapsed mid-verse during the evening hymn. Rain turned to sleet on the steps "
     "as Julian carried her home without his coat. Next morning the first hard frost glazed "
     "every window in the parish. We are passing a tin cup for their medicine."},
    {1, 0, "L1_N3", "Clara's Margin Scrap", "Back of a Hymn Sheet",
     "He walked home from the pawnshop empty-handed tonight, humming our waltz so I wouldn't "
     "ask where the spruce case went. My ribs still ache from Sunday's choir hall, yet he "
     "smiled and lit the last tallow stub so I could read beside the stove."},

    // -------------------------------------------------------------------------
    // LEVEL 2 - 1 chest (3 notes): The Midnight Chapel
    // True order: Doctor gives up -> Chapel bell stops / pact signed -> First coin purse appears
    // -------------------------------------------------------------------------
    {2, 0, "L2_N1", "Dr. Hale's Prescription", "Kitchen Table - Wax-Stained",
     "No more bloodletting or tonic will reach her lungs. I told Julian plainly at dusk "
     "that she has perhaps one winter left, and debts have eaten the rest. I left the lamp "
     "half-trimmed on the sill. He barely blinked-only took the chapel key off its nail."},
    {2, 0, "L2_N2", "Sexton's Log", "St. Jude Bell Tower",
     "Strange stillness at midnight. The rope hung dead-I swear the clapper froze in mid-air "
     "for three breaths while a single violin cried out from behind the altar. By dawn, ash "
     "smelled like brimstone on the kneeler, though the parish candles had not burned down."},
    {2, 0, "L2_N3", "Velvet Envelope", "Slipped Beneath the Front Door",
     "Inside: fifty gold marks and a theater contract sealed in dark crimson wax. No signature "
     "above the fee. Julian found it beside the bread box the morning after the tower went "
     "silent, while Dr. Hale's blunt note lay crumpled in the cold grate."},

    // -------------------------------------------------------------------------
    // LEVEL 3 - 2 chests (4 notes): The First Applause
    // True order: Borrowed violin tuned -> Opening recital sold out -> Clara's medicine paid -> Julian skips bedside evening
    // -------------------------------------------------------------------------
    {3, 0, "L3_N1", "Theater Stagehand Memo", "Grand Hall - Friday Afternoon",
     "Vance arrived early to test the loaned ebony violin. His fingers trembled until he "
     "played the first harmonic; after that, the wood seemed to hum by itself. Doors open "
     "at seven-every balcony seat is already spoken for."},
    {3, 0, "L3_N2", "Ledger Entry: Apothecary", "Saturday Morning",
     "Paid in full-three months ahead-by Julian Vance, wearing last night's damp dress coat. "
     "He asked for the strongest cough draught and the bitter lilac oil Clara likes, then "
     "hurried away saying the conductor wanted a noon rehearsal."},
    {3, 1, "L3_N3", "Newspaper Clipping", "Morning Gazette - Saturday",
     "TRIUMPH AT THE GRAND HALL: Unknown violinist holds six hundred listeners breathless "
     "through the storm. Critics call the finale 'unearthly.' Envelopes of patrons' cards "
     "were pressed into Vance's hands before the curtain could fall."},
    {3, 1, "L3_N4", "Clara's Unsent Postcard", "Nightstand Drawer - Saturday Night",
     "You paid for the lilac oil before you even changed your coat, and I love you for it. "
     "Still, the soup grew cold twice. The neighbor said you were celebrating with the "
     "critics after the noon rehearsal. I listened for your boots past midnight."},

    // -------------------------------------------------------------------------
    // LEVEL 4 - 2 chests (4 notes): The E-String Warning
    // True order: Pact note discovered -> Julian practices till fingers bleed -> E-string snaps during waltz -> Clara bandages his hands
    // -------------------------------------------------------------------------
    {4, 0, "L4_N1", "Folded Parchment Strip", "Inside the Ebony Case",
     "Clause III: 'The hand may never rest for tenderness. Every mercy paid from this purse "
     "draws its interest from the hearth.' Julian scratched out the word 'hearth' in charcoal "
     "and wrote 'NO-TAKE MY SLEEP INSTEAD' beneath it before tucking it under the velvet."},
    {4, 0, "L4_N2", "Housekeeper's Remark", "Laundry Basket Note",
     "Three nights running I washed rust-colored stains from the cuffs of his white shirts. "
     "His fingertips split open on the steel strings long before Tuesday's rehearsal, yet he "
     "refused to slow the tempo-kept muttering he had to outplay 'the silence.'"},
    {4, 1, "L4_N3", "Snapped String Packet", "Parlor Floor - Wednesday",
     "The silver E-string burst clean across the bridge right as Julian tried playing our "
     "wedding waltz for me. He froze, staring at the curled wire like a snake, whispering "
     "'not the waltz-it hates the waltz.'"},
    {4, 1, "L4_N4", "Bloodied Linen Strip", "Parlor Sofa - Late Wednesday",
     "Clara tore a strip from her good apron to wrap my knuckles while I sat trembling beside "
     "the broken string. She didn't scold me for the midnight drills. She only asked why I "
     "was terrified to play the melody I used to hum in the kitchen."},

    // -------------------------------------------------------------------------
    // LEVEL 5 - 3 chests (6 notes): Two Bedrooms
    // True order: Clara regains strength briefly -> Julian moves cot to studio -> Patron offers European tour -> Julian hides the letter -> Clara finds it in coat -> Argument under leaking eaves
    // -------------------------------------------------------------------------
    {5, 0, "L5_N1", "Dr. Hale's Follow-Up", "April 2 - Early Thaw",
     "Remarkable turnaround: her lungs sound clearer than last winter. She even walked down "
     "the porch steps to watch the snowmelt. Keep her rested, warm, and free from sudden "
     "grief-stress will undo a year of progress."},
    {5, 0, "L5_N2", "Moving Receipt", "April 9",
     "One narrow iron cot hauled up to the attic studio. Master Vance insisted the drafting "
     "lamp bothered his wife's sleep, though she stood at the stairwell holding two pillows "
     "and looked disappointed."},
    {5, 1, "L5_N3", "Impressario's Telegram", "April 14 - Vienna",
     "OFFER CONFIRMED: Twelve-city autumn tour. Double fee. Strictly solo travel-no family "
     "accommodations in the winter carriages. Reply before May Day."},
    {5, 1, "L5_N4", "Torn Coat Lining", "April 18",
     "I meant to tell her over Sunday tea. Instead I stitched the Vienna telegram into the "
     "lining of my wool overcoat because Dr. Hale warned me grief might hurt her lungs. "
     "That's what I told myself, anyway. I didn't want to hear her ask me to stay."},
    {5, 2, "L5_N5", "Clara's Diary Page", "April 21 - Rainy Dusk",
     "I found the damp paper while mending a loose button on his overcoat. Vienna. Twelve "
     "cities. Solo travel. The eaves dripped straight into the hallway bucket while I read "
     "it twice-he wasn't even sleeping downstairs anymore to ask how I felt."},
    {5, 2, "L5_N6", "Neighbor's Statement", "April 21 - Night",
     "Heard their voices rise above the rain hammering the eaves-his sharp with guilt, hers "
     "cracking thin as glass. She shouted: 'You worked yourself raw to save my life, Julian, "
     "so why won't you live it with me?'"},

    // -------------------------------------------------------------------------
    // LEVEL 6 - 3 chests (6 notes): The Silent Lullaby
    // True order: Julian leaves for first tour stop -> Writes lullaby on train -> Cancels return train for encore -> Clara's choir seat left empty -> Second telegram delays him -> Lullaby arrives too late to calm relapse
    // -------------------------------------------------------------------------
    {6, 0, "L6_N1", "Rail Stub: Departure", "September 1 - Eastbound",
     "One-way berth stamped 'Vienna Line.' At the platform, Clara pressed her tarnished "
     "silver locket into my palm and asked only for letters when the autumn wind turned cold."},
    {6, 0, "L6_N2", "Train Car Sheet Music", "September 3 - Ink Smudged",
     "'Lullaby for Two Voices.' Written on bouncing luggage paper between Prague and Vienna. "
     "Margin reads: 'Keep this soft enough for Clara to hum if her breath runs short.'"},
    {6, 1, "L6_N3", "Unused Return Ticket", "September 19 - Punched Void",
     "Scheduled return to St. Jude canceled by passenger request. Handwritten excuse on "
     "back: 'Archduke demanded a third encore-cannot refuse the crown.'"},
    {6, 1, "L6_N4", "St. Jude Choir Attendance", "September 21 - Sunday",
     "Clara Vance - ABSENT (relapse). The soprano pew stayed dark all morning. Neighbor "
     "reports she stopped humming when no Friday train arrived."},
    {6, 2, "L6_N5", "Second Telegram Draft", "September 24",
     "To Clara: 'Detained by patron banquets. Home in ten days. Enclosed a little tune I "
     "wrote on the train-please don't wait up by the cold stove.'"},
    {6, 2, "L6_N6", "Mail Carrier's Note", "September 29",
     "Delivered the music packet ten days after he canceled his berth. Nobody answered the "
     "first knock. When the curtain moved, she was too weak to lift the envelope with two "
     "hands-only smiled when I read his return promise aloud."},

    // -------------------------------------------------------------------------
    // LEVEL 7 - 4 chests (8 notes): The Price of the Encore
    // True order: Devil collector visits backstage -> Julian refuses to break contract -> Offers his own voice/hearing? No, tries to pay gold -> Collector reveals Clara's breath is collateral -> Julian flees gala mid-bow -> Storm blocks bridge -> He arrives soaked with pawned ring? No, buys lantern & runs -> Finds Dr. Hale's black ribbon on door
    // -------------------------------------------------------------------------
    {7, 0, "L7_N1", "Backstage Calling Card", "October 12 - Velvet Hall",
     "No name-only a charred tuning fork embossed on black stock. Written inside: "
     "'The crown claps loudly, Vance. Remind yourself whose lungs keep the rhythm steady.'"},
    {7, 0, "L7_N2", "Cashbox Receipt", "October 12 - After Act II",
     "Julian slammed two heavy canvas sacks of gold onto the black table backstage and cried "
     "'Take triple-keep the fame, void the paper!' The stranger laughed and slid the coins "
     "straight back across the wood."},
    {7, 1, "L7_N3", "Contract Addendum", "Charred Bottom Edge",
     "Gold pays tavern bills, not midnight chapels. 'When the signer chooses an encore over "
     "the vow he came to protect, the debt transfers to the voice left waiting behind him.'"},
    {7, 1, "L7_N4", "Gala Stage Manager Log", "October 12 - 10:15 PM",
     "Unprecedented incident: Vance dropped the ebony violin flat onto the stage boards "
     "during his final bow and sprinted out through the coal-alley door while the balcony "
     "was still standing and cheering."},
    {7, 2, "L7_N5", "Tollkeeper's Chalk Slate", "October 13 - Flooded Bridge",
     "Stone arch closed by midnight washout. A wild-eyed man in torn evening silk tried "
     "wading through chest-deep rain. When I hauled him back, he wept about a silver locket "
     "and begged to borrow my spare horse."},
    {7, 2, "L7_N6", "Stableboy's Receipt", "October 14 - Mud-Soaked",
     "Traded his gold pocket-watch for a mare and an oil lantern at sunrise, refusing dry "
     "boots or bread. Road was axle-deep in mud the whole way down toward St. Jude."},
    {7, 3, "L7_N7", "Dr. Hale's Last Entry", "October 14 - Dusk",
     "I did what I could. She asked twice if the storm had delayed the train. Before I "
     "stepped outside to fasten the dark ribbon to the gate latch, she tucked a folded "
     "lullaby under her pillow."},
    {7, 3, "L7_N8", "Doorframe Ribbon", "October 14 - Night",
     "The horse collapsed two streets off. I ran the last cobbles holding the warm lantern "
     "high-and stopped cold where wet black silk hung shivering from our iron latch."},

    // -------------------------------------------------------------------------
    // LEVEL 8 - 4 chests (8 notes): The Empty Chair
    // True order: Clara's funeral held in sleet -> Julian burns the ebony violin -> Tries confessing to an empty church -> Confessor mask appears -> Julian refuses to forgive himself -> Begins writing her Requiem -> Collapses from starvation/fever -> Wakes inside the labyrinth
    // -------------------------------------------------------------------------
    {8, 0, "L8_N1", "Parish Burial Register", "October 18 - Sleet",
     "Clara Vance, age 28. Only her husband stayed after the last spade of mud fell. "
     "He laid her tarnished choir hymnal inside his coat and stood bareheaded till the "
     "sleet turned his hair white."},
    {8, 0, "L8_N2", "Charred Bridge Piece", "Stove Ash - October 19",
     "I smashed the ebony violin against the hearthstone and fed it to the coals. The wood "
     "screamed once like a breaking string. Whatever fame remained died in the flue."},
    {8, 1, "L8_N3", "Confessional Pew Scratch", "St. Jude Nave - October 20",
     "Midnight. I knelt behind the curtain and begged the priest for absolution. Nobody sat "
     "on the far side-only a breeze smelled of old wax and wet wool."},
    {8, 1, "L8_N4", "Ivory Fragment Sketch", "Margin of the Requiem",
     "Before I blew out my candle that night, I swore a pale porcelain face blinked once "
     "behind the wooden lattice-cracked across the brow, ember eyes watching in patience."},
    {8, 2, "L8_N5", "Unsent Letter to Dr. Hale", "October 23",
     "Do not tell me I did it out of love. Love stays in the room when the fever climbs. "
     "Love refuses the encore. I deserve no hymn at my own grave-only silence."},
    {8, 2, "L8_N6", "Requiem Title Page", "October 26 - Trembling Hand",
     "'For Clara, Who Sang Without A Pact.' Half the ink is thinned by rain or tears. "
     "The final chord has no bar line closing it-he kept rewriting it to sound like her breath."},
    {8, 3, "L8_N7", "Baker's Account", "October 29",
     "Left four loaves on his sill over a week; none were touched. When we forced the latch, "
     "he lay slumped over the piano bench clutching the unfinished Requiem and her locket."},
    {8, 3, "L8_N8", "Waking Note", "Torn Pocket Scrap",
     "No bed. No dawn. Only cold brick corridors looping back to a chapel I cannot see. "
     "Something crimson hunts me in the dark-yet when I stop running, I swear it is crying."},

    // -------------------------------------------------------------------------
    // LEVEL 9 - 5 chests (10 notes): The Monster's Face
    // True order: First chase hides her eyes -> Second level reveals veil -> He remembers her locket -> He stops calling her a demon -> Notices she follows the lure lullaby -> Finds her hymn sheet inside a chest -> Drops his defense for a moment -> Hears her call his name -> Realizes the labyrinth traps BOTH of them -> Vows to finish the confession
    // -------------------------------------------------------------------------
    {9, 0, "L9_N1", "Memory I: Red Hood", "Early Corridors",
     "At first I saw only claws, a hunched shadow, and twin red coals beneath a crimson "
     "hood. I ran without looking back-it was easier to treat grief like a monster."},
    {9, 0, "L9_N2", "Memory II: The Veil", "Deeper Walls",
     "Then the hood frayed into lace. Her shoulders straightened. The hands reaching through "
     "the torchlight were thin as candle-wax-not meant to tear me, only to grab my sleeve."},
    {9, 1, "L9_N3", "Tarnished Locket", "Resting Near the Exit",
     "My lantern brushed her collarbone before I bolted. A silver clasp flickered there-the "
     "same dent she made dropping it on our kitchen floor before I left for Vienna."},
    {9, 1, "L9_N4", "Scrawled Self-Correction", "Back of a Receipt",
     "Crossed out: 'The Stalker.' Written beside it in steadier ink: 'Clara. She never "
     "wanted my throat. She was afraid I'd vanish behind another locked door.'"},
    {9, 2, "L9_N5", "Chime Observation", "Lure Dust",
     "Every time I drop the music box lure, she runs straight to it and stops-bowing her "
     "head like she used to when she listened to me tune the strings."},
    {9, 2, "L9_N6", "Torn Hymn Corner", "Chest IV Margin",
     "Her handwriting survives inside this dead end: 'If you hear me humming off-key in "
     "the dark, don't shut your ears. I only need you to turn around.'"},
    {9, 3, "L9_N7", "Lantern Reflection", "Flooded Tile",
     "Once, near a puddle, I paused a heartbeat too long before fleeing. Her face wasn't "
     "twisted in hatred at all-her eyes shone wet, begging me not to forget her voice."},
    {9, 3, "L9_N8", "Whispered Syllables", "Stairwell Echo",
     "When the sprint drains my lungs, the footsteps slow behind me. Through the ragged "
     "breathing I finally caught two broken syllables forming my name: 'Ju...lian.'"},
    {9, 4, "L9_N9", "Purgatory Ledger", "Final Doorway",
     "The pact didn't only bind my soul to these walls-it chained her mercy beside my "
     "guilt. Until I speak the whole truth aloud, neither of us crosses the threshold."},
    {9, 4, "L9_N10", "Pledge Beneath the Seal", "Pencil Stub",
     "One last door remains. Whatever waits behind the Confessor's mask, I will not hide "
     "behind the excuse of 'I did it for her' anymore. I will name every piece of it."},

    // -------------------------------------------------------------------------
    // LEVEL 10 - 5 chests (10 notes): The Last Bar Line
    // True order: Recall the loving beginning -> Name the fear that forged the pact -> Admit hiding the telegram -> Admit choosing the encore -> Remember smashing the violin -> Recognize Clara's forgiveness -> Offer the finished Requiem -> Close the final bar line -> Turn toward her human face -> Step into dawn together
    // -------------------------------------------------------------------------
    {10, 0, "L10_N1", "Memory of the Spruce Case", "Where It Began",
     "I sold my mother's violin before I ever touched her ring. That part was real. "
     "The Confessor does not ask me to erase the love-only to stop using it as a shield."},
    {10, 0, "L10_N2", "The Chapel Confession", "Midnight Truth",
     "I signed because I was terrified of watching her die poor. Yet pride crept into the "
     "ink before the wax cooled: I wanted to be the hero who fixed what God refused to fix."},
    {10, 1, "L10_N3", "Coat Lining Remnant", "Stitched Proof",
     "When I hid the Vienna telegram, I blamed Dr. Hale's warning. In truth, I was a coward "
     "who wanted the applause without enduring her disappointment."},
    {10, 1, "L10_N4", "The Canceled Ticket", "Punched Truth",
     "A third encore was never worth a winter evening beside her bed. I traded her quiet "
     "company for strangers clapping in the dark."},
    {10, 2, "L10_N5", "Ash on My Hands", "The Broken Violin",
     "Burning the ebony violin proved I finally hated the pact more than I loved the fame. "
     "Even late-achingly late-I chose her name over every golden room."},
    {10, 2, "L10_N6", "Clara's Last Margin", "Under Her Pillow",
     "'I know why you ran to the chapel, Julian. I forgave you before the train left. "
     "Just come home and finish our song with me.'"},
    {10, 3, "L10_N7", "Finished Measure", "The Requiem - Final Page",
     "Here, at last, I draw the double bar line. Not a triumphant fanfare-a soft duet "
     "where the violin yields its voice so the soprano can carry the melody home."},
    {10, 3, "L10_N8", "Double Bar Line", "Fresh Ink",
     "A song ends cleanly only when both voices agree to rest. No more midnight drills. "
     "No more hiding behind excuses. Just silence turned back into music."},
    {10, 4, "L10_N9", "Her Human Face", "Level Ten Hallway",
     "The cloak is gone. The shadows are gone. It is only Clara in her worn shawl, eyes "
     "wet and gentle, holding the folded sheet music I wrote on the train."},
    {10, 4, "L10_N10", "First Light", "Beyond the Gate",
     "When you turn around and confess everything-both the poison and the devotion-the "
     "labyrinth opens not into darkness, but into morning."}
};

static const vector<LevelConfession> ALL_CONFESSIONS = {
    {
        1, "CHAPTER I - THE FIRST FROST",
        "Set the tape turning, Julian. Before the devil, there was cold weather and a pawnshop counter.",
        "Honest memory. Even then, love weighed heavier than your pride.",
        "The night frost settled: Clara collapsed during Sunday choir, the first hard frost glazed the windows next morning, and you pawned your mother's violin three days later.",
        1,
        {{
            "In what order did those autumn nights unfold?",
            {
                "Pawned violin -> Sunday choir collapse -> First hard frost",
                "Sunday choir collapse -> First hard frost -> Pawned violin",
                "First hard frost -> Pawned violin -> Sunday choir collapse",
                "Sunday choir collapse -> Pawned violin -> First hard frost"
            },
            1
        }},
        {
            "CONFESS YOUR SIN: Which quiet flaw already lived inside that sacrifice?",
            {
                "Refusing to ask the parish for help even after they offered a tin cup",
                "Stealing Clara's wedding band to buy expensive theater tickets",
                "Hiding your sickness behind silence so Clara wouldn't feel the weight of your sacrifice",
                "Blaming the choir director for the sleet storm outside"
            },
            2
        }
    },
    {
        2, "CHAPTER II - THE MIDNIGHT CHAPEL",
        "The bell froze mid-swing. Tell me what drove you to the altar-and what greeted you at dawn.",
        "Good. You remember why you knocked on that door.",
        "Dr. Hale gave up at dusk leaving the lamp trimmed. At midnight the chapel bell froze while a violin cried out. Next morning the velvet envelope waited beside the bread box.",
        1,
        {{
            "Trace the night the pact was struck:",
            {
                "Velvet envelope found -> Dr. Hale's grim note -> Bell freezes at midnight",
                "Bell freezes at midnight -> Dr. Hale's grim note -> Velvet envelope found",
                "Dr. Hale's grim note -> Bell freezes at midnight -> Velvet envelope found",
                "Dr. Hale's grim note -> Velvet envelope found -> Bell freezes at midnight"
            },
            2
        }},
        {
            "CONFESS YOUR SIN: What drove your hand to sign in the dark?",
            {
                "Desperate love mixed with the arrogant belief you alone could buy her life",
                "Pure greed to own the grandest orchestra hall in Vienna",
                "Hatred for St. Jude's parish and its bells",
                "Indifference to whether Dr. Hale returned"
            },
            0
        }
    },
    {
        3, "CHAPTER III - THE FIRST APPLAUSE",
        "Gold bought lilac oil. Applause bought late boots. Sort Friday from Saturday.",
        "Yes. Generosity is easy to brag about; neglect hides in the margins.",
        "Friday afternoon you tuned the loaned ebony violin; Friday night the Grand Hall sold out; Saturday morning you paid the apothecary ahead of schedule; Saturday night you missed dinner to celebrate.",
        1,
        {{
            "Order Friday afternoon through Saturday night:",
            {
                "Sold-out recital -> Tuned ebony violin -> Paid apothecary -> Missed dinner",
                "Tuned ebony violin -> Paid apothecary -> Sold-out recital -> Missed dinner",
                "Tuned ebony violin -> Sold-out recital -> Paid apothecary -> Missed dinner",
                "Tuned ebony violin -> Sold-out recital -> Missed dinner -> Paid apothecary"
            },
            2
        }},
        {
            "CONFESS YOUR SIN: Why did Clara's soup grow cold twice?",
            {
                "You refused to buy her lilac oil from the apothecary",
                "You paid her bills to clear your conscience, then lingered with strangers who praised you",
                "You locked her out of the Grand Hall on purpose",
                "You traded her medicine for a silver bow"
            },
            1
        }
    },
    {
        4, "CHAPTER IV - THE E-STRING WARNING",
        "Read the charcoal beneath the velvet. When did fear replace tenderness?",
        "Your hands still remember that wire. Keep going.",
        "First you read Clause III and scribbled 'take my sleep.' Then three nights of bleeding drills followed until Wednesday when the E-string snapped during the waltz and Clara wrapped your knuckles.",
        2,
        {
            {
                "What triggered the split fingertips across your white shirt cuffs?",
                {
                    "Reading Clause III's warning and trying to outplay 'the silence' all night",
                    "Carrying Clara up the snowy parish stairs after Vespers",
                    "Smashing the ebony violin against the hearthstone",
                    "Tearing strips from Clara's apron before rehearsal"
                },
                0
            },
            {
                "Place Wednesday's warning in exact sequence:",
                {
                    "E-string snaps -> Clause III read -> Midnight drills -> Clara bandages hands",
                    "Clause III read -> Midnight drills -> E-string snaps -> Clara bandages hands",
                    "Clause III read -> E-string snaps -> Midnight drills -> Clara bandages hands",
                    "Midnight drills -> Clause III read -> Clara bandages hands -> E-string snaps"
                },
                1
            }
        },
        {
            "CONFESS YOUR SIN: What terrified you about your own wedding waltz?",
            {
                "You had forgotten the notes completely after losing your hearing",
                "You resented Clara for asking you to play something simple",
                "You feared the pact would punish you for a single moment of pure tenderness",
                "You wanted to play it only for paying patrons"
            },
            2
        }
    },
    {
        5, "CHAPTER V - TWO BEDROOMS",
        "Spring thawed the snow-yet you moved farther from the hearth. Speak plainly.",
        "You remember the dripping eaves. That matters.",
        "April 2 she rallied; April 9 you hauled a cot to the attic; April 14 Vienna's telegram arrived; April 18 you hid it in your coat; April 21 Clara found it and argued under the leaking eaves.",
        2,
        {
            {
                "Which happened FIRST in April?",
                {
                    "The iron cot was carried up to the attic studio",
                    "Clara rallied enough to walk down the porch steps",
                    "The Vienna telegram arrived offering twelve cities",
                    "Clara discovered the folded telegram while mending a button"
                },
                1
            },
            {
                "How did the hidden telegram come to light?",
                {
                    "Cot moved -> Telegram arrives -> Hidden in coat -> Clara finds it mending -> Rainy argument",
                    "Telegram arrives -> Cot moved -> Clara finds it -> Hidden in coat -> Rainy argument",
                    "Hidden in coat -> Telegram arrives -> Cot moved -> Rainy argument -> Clara finds it",
                    "Cot moved -> Hidden in coat -> Telegram arrives -> Clara finds it -> Rainy argument"
                },
                0
            }
        },
        {
            "CONFESS YOUR SIN: Why did you stitch the Vienna letter inside your coat?",
            {
                "You wanted to surprise Clara with first-class family tickets",
                "You never read the telegram before throwing it away",
                "You hid behind Dr. Hale's warning as an excuse to avoid her disappointment",
                "You feared thieves would steal the postage stamp"
            },
            2
        }
    },
    {
        6, "CHAPTER VI - THE SILENT LULLABY",
        "A ticket punched void. A pew left dark. Match the train dates, musician.",
        "Slowly, the truth catches up to the train.",
        "Sept 1 you departed; Sept 3 you wrote her lullaby on the train; Sept 19 you canceled your return for a third encore; Sept 21 she missed choir in relapse; Sept 24 you sent excuses; Sept 29 the music arrived too late.",
        2,
        {
            {
                "Which choice directly preceded Clara's September 21 relapse?",
                {
                    "Writing 'Lullaby for Two Voices' between Prague and Vienna",
                    "Canceling your September 19 return berth for a third encore",
                    "Giving her the tarnished silver locket at the station",
                    "Sending the mail carrier with the late envelope on September 29"
                },
                1
            },
            {
                "Trace the lullaby's journey from draft to doorstep:",
                {
                    "Lullaby written -> Departure -> Return canceled -> Choir absence -> Mail delivered",
                    "Departure -> Return canceled -> Lullaby written -> Mail delivered -> Choir absence",
                    "Departure -> Lullaby written -> Return canceled -> Choir absence -> Mail delivered",
                    "Departure -> Lullaby written -> Choir absence -> Return canceled -> Mail delivered"
                },
                2
            }
        },
        {
            "CONFESS YOUR SIN: What made the lullaby ring hollow when it reached her?",
            {
                "It promised you were coming home even after you had already chosen another encore",
                "It was written in the wrong key for a choir soprano",
                "You forgot to pay the mail carrier's stamp fee",
                "You gave the melody to the Archduke instead"
            },
            0
        }
    },
    {
        7, "CHAPTER VII - THE PRICE OF THE ENCORE",
        "Gold cannot cancel a vow broken under spotlights. Trace the storm home.",
        "You finally ran-even if the river fought back.",
        "Backstage you tried buying off the collector with gold, read the addendum, fled mid-bow, got stopped by the flooded bridge, traded your watch for a horse and lantern, and found the black ribbon on your latch.",
        2,
        {
            {
                "In what order did the night of October 12 break apart?",
                {
                    "Fled mid-bow -> Backstage gold refused -> Addendum read -> Bridge flooded",
                    "Backstage card & gold refused -> Addendum read -> Fled mid-bow -> Bridge flooded",
                    "Addendum read -> Bridge flooded -> Backstage gold refused -> Fled mid-bow",
                    "Backstage gold refused -> Fled mid-bow -> Bridge flooded -> Addendum read"
                },
                1
            },
            {
                "How did you finish the road back to St. Jude after the washout?",
                {
                    "Waited calmly for the bridge to dry before walking home",
                    "Waded across successfully carrying the ebony violin",
                    "Traded your gold pocket-watch for a mare and lantern, then ran the last cobbles",
                    "Sold your coat to hire a second stagecoach"
                },
                2
            }
        },
        {
            "CONFESS YOUR SIN: What truth did the charred addendum force you to face?",
            {
                "You had never really bought enough medicine at Mercer & Sons",
                "You sacrificed the very woman the pact was meant to save each time you chose the encore",
                "The Archduke secretly owned St. Jude's chapel",
                "Gold coins were worthless outside Vienna"
            },
            1
        }
    },
    {
        8, "CHAPTER VIII - THE EMPTY CHAIR",
        "Ash in the stove. Rain on the Requiem. Tell me how a living man fell into these bricks.",
        "At least you broke the wood. Remember that.",
        "After the sleet funeral (Oct 18), you burned the ebony violin (Oct 19), begged an empty confessional (Oct 20), saw the cracked mask, rejected Dr. Hale's comfort (Oct 23), wrote the unfinished Requiem (Oct 26), and collapsed over the bench (Oct 29).",
        2,
        {
            {
                "Order the week after the parish burial:",
                {
                    "Funeral -> Violin burned -> Empty confessional -> Letter to Hale -> Requiem",
                    "Violin burned -> Funeral -> Letter to Hale -> Empty confessional -> Requiem",
                    "Funeral -> Empty confessional -> Violin burned -> Requiem -> Letter to Hale",
                    "Funeral -> Violin burned -> Requiem -> Letter to Hale -> Empty confessional"
                },
                0
            },
            {
                "What did you finally conclude was 'crying' behind you in the labyrinth?",
                {
                    "The Archduke's orchestra searching for their missing soloist",
                    "The cracked ivory Confessor leaving the booth",
                    "The crimson figure hunting you-which stopped sounding like pure hatred",
                    "Dr. Hale knocking on the outer brick wall"
                },
                2
            }
        },
        {
            "CONFESS YOUR SIN: Why did you refuse to forgive yourself in the letter to Dr. Hale?",
            {
                "You wanted everyone in the parish to pity your empty stomach",
                "You couldn't bear letting love and failure exist in the same memory-so you demanded silence",
                "You blamed Dr. Hale for not keeping Clara alive",
                "You planned to rewrite the devil's contract from scratch"
            },
            1
        }
    },
    {
        9, "CHAPTER IX - THE MONSTER'S FACE",
        "You have looked straight at her three times now. Stop calling grief a beast.",
        "Now you see her. Do not blink on the final floor.",
        "First you ran from a hooded monster; then the lace veil and locket revealed Clara; you saw her bow at the lure chime, read her hymn note, heard your name in the stairwell, and vowed to confess everything.",
        2,
        {
            {
                "How did your understanding of 'The Stalker' change across the corridors?",
                {
                    "Saw her locket -> Saw red hood -> Heard 'Julian' -> Called her monster",
                    "Saw red hood -> Noticed veil & locket -> Read hymn note -> Heard 'Julian'",
                    "Heard 'Julian' -> Noticed veil -> Saw red hood -> Read hymn note",
                    "Read hymn note -> Heard 'Julian' -> Saw red hood -> Noticed locket"
                },
                1
            },
            {
                "Why did she pause whenever you dropped the music-box lure?",
                {
                    "The chime physically burned her hands",
                    "She feared the Confessor would notice the noise",
                    "She bowed her head to listen, just as she did while you tuned your violin",
                    "She was searching the floor for lost gold coins"
                },
                2
            }
        },
        {
            "CONFESS YOUR SIN: Why was it easier to treat her as a monster for nine levels?",
            {
                "Because facing a demon lets you run, while facing Clara forces you to accept you left her alone",
                "Because her choir dress looked identical to the devil's cloak",
                "Because you genuinely forgot her name in purgatory",
                "Because the Confessor forbade you from speaking about the locket"
            },
            0
        }
    },
    {
        10, "CHAPTER X - THE LAST BAR LINE",
        "The tape is almost empty, Julian. Say it whole-both the poison and the love.",
        "Absolution is not forgetting. Go on-take her hand into the morning.",
        "You began in genuine love selling your mother's violin, let fear and pride write the pact, hid the telegram, chose the encore, burned the cursed wood, read her forgiveness, and drew a soft double bar line so Clara's voice could lead you home.",
        2,
        {
            {
                "Place the full arc of your redemption in its true order:",
                {
                    "Sold mother's violin -> Chose encore -> Burned ebony violin -> Finished Requiem -> Turned to Clara",
                    "Burned ebony violin -> Sold mother's violin -> Turned to Clara -> Chose encore -> Finished Requiem",
                    "Sold mother's violin -> Burned ebony violin -> Chose encore -> Finished Requiem -> Turned to Clara",
                    "Chose encore -> Sold mother's violin -> Finished Requiem -> Burned ebony violin -> Turned to Clara"
                },
                0
            },
            {
                "How did you finally finish the Requiem's last measure?",
                {
                    "With a roaring solo meant to outlast every critic in Vienna",
                    "By erasing Clara's voice from the final harmony",
                    "With a soft double bar line where the violin yields so the soprano leads home",
                    "By leaving the final page blank inside the pawnshop"
                },
                2
            }
        },
        {
            "CONFESS YOUR FINAL SIN: What truth opens the gate for both of you?",
            {
                "That you never truly loved her, only the music",
                "That you were purely innocent because you went to the chapel to save her",
                "That your devotion was real-and your cowardice was real-and you surrender both to ask her forgiveness",
                "That the pact should be blamed alone so neither of you carried a choice"
            },
            2
        }
    }
};

const vector<LoreNote>& GetAllLoreNotes() {
    return ALL_NOTES;
}

vector<LoreNote> GetNotesForLevel(int level) {
    vector<LoreNote> list;
    for (const LoreNote& note : ALL_NOTES) {
        if (note.level == level) list.push_back(note);
    }
    return list;
}

vector<LoreNote> GetNotesForChest(int level, int chestIndex) {
    vector<LoreNote> list;
    for (const LoreNote& note : ALL_NOTES) {
        if (note.level == level && note.chestIndex == chestIndex) {
            list.push_back(note);
        }
    }
    return list;
}

const LoreNote* FindLoreNoteById(const string& id) {
    for (const LoreNote& note : ALL_NOTES) {
        if (id == note.id) return &note;
    }
    return nullptr;
}

const LevelConfession& GetLevelConfession(int level) {
    if (level < 1) level = 1;
    if (level > 10) level = 10;
    return ALL_CONFESSIONS[level - 1];
}
