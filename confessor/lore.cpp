#include "lore.hpp"

using namespace std;

// 10-chapter purgatory story: Julian (a violinist) & Clara (his wife, a church choir singer).
//
// Notes are intentionally SHORT and plain-spoken, growing a little longer each level:
//   L1-2: 1-2 quick lines (introduces Julian, Clara, and her illness)
//   L3-5: 2 short lines (the deal, first concert, pulling away)
//   L6-8: 2-3 short lines (the tour, the relapse, the loss)
//   L9-10: 3 short lines (recognizing Clara and making peace)
//
// Questions are clear, readable, and fair on a first pass.
static const vector<LoreNote> ALL_NOTES = {
    // -------------------------------------------------------------------------
    // LEVEL 1 - 1 chest (3 notes): Who You Were
    // Order: Clara gets sick at choir -> Julian pawns his violin -> Note home
    // -------------------------------------------------------------------------
    {1, 0, "L1_N1", "Church Choir Note", "Sunday",
     "Clara Vance fainted during choir practice tonight. "
     "Her husband Julian carried her home in the rain."},
    {1, 0, "L1_N2", "Pawn Shop Receipt", "Monday",
     "Bought one old violin from Julian Vance. "
     "He said he needed cash for his wife's cough medicine."},
    {1, 0, "L1_N3", "Note on the Table", "Tuesday",
     "Clara, I sold my mother's violin today to pay the chemist. "
     "Don't worry about me. Just rest. - Julian"},

    // -------------------------------------------------------------------------
    // LEVEL 2 - 1 chest (3 notes): The Deal
    // Order: Doctor gives bad news -> Midnight chapel visit -> Envelope of gold
    // -------------------------------------------------------------------------
    {2, 0, "L2_N1", "Doctor's Note", "Evening",
     "I told Julian the truth: the medicine isn't working anymore. "
     "Clara won't last the winter without a miracle."},
    {2, 0, "L2_N2", "Old Chapel Entry", "Midnight",
     "Someone played a violin behind the locked altar tonight. "
     "The church bell stopped right at midnight."},
    {2, 0, "L2_N3", "Plain Envelope", "Next Morning",
     "Found at Julian's front door: fifty gold coins and a concert contract. "
     "No return address. Only a red wax seal."},

    // -------------------------------------------------------------------------
    // LEVEL 3 - 2 chests (4 notes): First Concert
    // Order: Rehearsal -> Sold-out show -> Paid chemist -> Missed dinner
    // -------------------------------------------------------------------------
    {3, 0, "L3_N1", "Concert Flyer", "Friday Afternoon",
     "TONIGHT: Julian Vance plays solo violin at the Grand Hall. "
     "He borrowed an ebony violin just for the show."},
    {3, 0, "L3_N2", "Newspaper Scrap", "Saturday Morning",
     "Last night's show sold out. The crowd cheered for ten minutes. "
     "Julian smiled and stayed late talking with rich guests."},
    {3, 1, "L3_N3", "Chemist Receipt", "Saturday Noon",
     "Paid by Julian Vance: three months of Clara's medicine, all upfront. "
     "He looked exhausted and rushed right back to the hall."},
    {3, 1, "L3_N4", "Clara's Note", "Saturday Night",
     "Thank you for buying my medicine, Julian. "
     "Your soup went cold though. I waited up past midnight."},

    // -------------------------------------------------------------------------
    // LEVEL 4 - 2 chests (4 notes): The Catch
    // Order: Finds hidden clause -> Practices all night -> String snaps -> Clara bandages him
    // -------------------------------------------------------------------------
    {4, 0, "L4_N1", "Torn Contract Line", "Inside the Violin Case",
     "Rule 3: The music must never stop for love. "
     "Julian wrote next to it: 'No. Take my sleep, not her.'"},
    {4, 0, "L4_N2", "Maid's Note", "Tuesday",
     "Julian practiced until his fingers bled all night long. "
     "He kept saying he couldn't afford to slow down."},
    {4, 1, "L4_N3", "Broken String", "Wednesday",
     "The top string snapped right when Julian tried playing our wedding song. "
     "He went pale and wouldn't touch the violin again that night."},
    {4, 1, "L4_N4", "Bandage Scrap", "Wednesday Night",
     "Clara wrapped Julian's bruised fingers with a clean cloth. "
     "She wasn't angry. She just asked why he looked so scared."},

    // -------------------------------------------------------------------------
    // LEVEL 5 - 3 chests (6 notes): Moving Upstairs
    // Order: Clara feels better -> Julian moves upstairs -> Tour offer -> Hides it -> Clara finds it -> Fight
    // -------------------------------------------------------------------------
    {5, 0, "L5_N1", "Doctor's Checkup", "April 2",
     "Good news: Clara walked outside on her own today. "
     "Keep her calm and happy so she doesn't relapse."},
    {5, 0, "L5_N2", "Attic Move Note", "April 9",
     "Julian carried a small bed up to the attic room. "
     "He said his late-night playing was keeping Clara awake."},
    {5, 1, "L5_N3", "Tour Letter", "April 14",
     "Come play a solo tour in Vienna this autumn. Double the pay. "
     "No wives or family allowed on the trip."},
    {5, 1, "L5_N4", "Coat Pocket Note", "April 18",
     "I hid the Vienna letter inside my coat lining. "
     "I blamed the doctor's warning, but really I didn't want to say no."},
    {5, 2, "L5_N5", "Clara's Diary", "April 21",
     "I found the Vienna letter while sewing his coat button. "
     "He sleeps upstairs now and doesn't even tell me when he's leaving."},
    {5, 2, "L5_N6", "Neighbor's Note", "April 21 - Night",
     "They shouted through the rain tonight. "
     "Clara cried: 'You saved my life, Julian. Why won't you stay for it?'"},

    // -------------------------------------------------------------------------
    // LEVEL 6 - 3 chests (6 notes): The Tour
    // Order: Julian leaves -> Writes lullaby -> Cancels trip home -> Clara gets sick -> Sends letter -> Arrives late
    // -------------------------------------------------------------------------
    {6, 0, "L6_N1", "Train Ticket", "Sept 1",
     "One-way ticket to Vienna. At the station, Clara gave Julian her silver locket. "
     "She only asked him to write when it got cold."},
    {6, 0, "L6_N2", "Song Draft", "Sept 3",
     "A soft lullaby Julian wrote on the bouncing train. "
     "The corner says: 'For Clara, so she can hum it easily.'"},
    {6, 1, "L6_N3", "Canceled Return", "Sept 19",
     "Julian canceled his train home for one more sold-out encore. "
     "He told himself the crowd was too important to turn down."},
    {6, 1, "L6_N4", "Choir Sheet", "Sept 21",
     "Clara missed Sunday choir. Her fever is back. "
     "A neighbor says she stopped humming after no train came home."},
    {6, 2, "L6_N5", "Telegram Copy", "Sept 24",
     "To Clara: Held up by big shows. Coming home in ten days. "
     "Sending you a little song I wrote on the train."},
    {6, 2, "L6_N6", "Postman's Note", "Sept 29",
     "Dropped off the song packet today. Clara could barely lift it. "
     "She still smiled when I read that he was coming home soon."},

    // -------------------------------------------------------------------------
    // LEVEL 7 - 4 chests (8 notes): Too Late
    // Order: Strange card -> Tries returning gold -> Reads true cost -> Leaves stage -> Flooded bridge -> Buys horse -> Doctor's last note -> Black ribbon
    // -------------------------------------------------------------------------
    {7, 0, "L7_N1", "Black Card", "Oct 12 - Backstage",
     "Left on Julian's dressing table after the show. "
     "One line inside: 'Enjoy the applause. Someone else pays for it.'"},
    {7, 0, "L7_N2", "Stagehand Note", "Oct 12",
     "Julian threw two bags of gold at a man in black and begged to quit. "
     "The man laughed and pushed the gold right back."},
    {7, 1, "L7_N3", "Burned Contract", "Oct 12 - Night",
     "The fine print finally made sense: when Julian chose the crowd over Clara, "
     "the deal started taking her breath instead of his."},
    {7, 1, "L7_N4", "Show Log", "Oct 12 - 10 PM",
     "Julian dropped the ebony violin on stage during his final bow. "
     "He ran out the back door while everyone was still clapping."},
    {7, 2, "L7_N5", "Bridge Guard", "Oct 13",
     "The storm flooded the bridge last night. A crying man tried wading across anyway. "
     "He kept repeating his wife's name."},
    {7, 2, "L7_N6", "Stable Receipt", "Oct 14 - Morning",
     "Traded his gold watch for a horse and lantern. "
     "He wouldn't stop for dry clothes or food."},
    {7, 3, "L7_N7", "Doctor's Last Entry", "Oct 14 - Dusk",
     "I did everything I could, but Clara didn't make it. "
     "She kept the folded train song under her pillow."},
    {7, 3, "L7_N8", "Door Ribbon", "Oct 14 - Night",
     "Julian ran the last two streets on foot holding his lantern. "
     "A wet black ribbon was already tied to his front door."},

    // -------------------------------------------------------------------------
    // LEVEL 8 - 4 chests (8 notes): After the Funeral
    // Order: Funeral -> Burns violin -> Empty church -> Sees mask -> Letter to doctor -> Writes song -> Collapses -> Wakes in maze
    // -------------------------------------------------------------------------
    {8, 0, "L8_N1", "Burial Entry", "Oct 18",
     "Clara Vance, age 28. "
     "Julian stood by the grave in the rain long after everyone else went home."},
    {8, 0, "L8_N2", "Ash Note", "Oct 19",
     "Julian smashed the ebony violin and burned every piece in the stove. "
     "He never wanted to play for a crowd again."},
    {8, 1, "L8_N3", "Empty Church", "Oct 20",
     "He knelt in the confession booth at midnight and begged for forgiveness. "
     "Nobody answered, just cold wind and old wax."},
    {8, 1, "L8_N4", "Quick Sketch", "Oct 20",
     "Before leaving the booth, he saw a cracked white mask behind the screen. "
     "Two dim amber eyes watched him without a word."},
    {8, 2, "L8_N5", "Unsent Letter", "Oct 23",
     "Doctor, don't tell me I tried my best. I stayed away for a cheap encore. "
     "I don't deserve peace. I deserve silence."},
    {8, 2, "L8_N6", "Requiem Cover", "Oct 26",
     "'For Clara.' Julian started writing one last quiet song for her. "
     "The pages are spotted with tears and coffee."},
    {8, 3, "L8_N7", "Baker's Note", "Oct 29",
     "He hadn't touched the bread I left outside for a week. "
     "We found him slumped over the piano holding Clara's locket and her song."},
    {8, 3, "L8_N8", "Pocket Scrap", "In the Dark",
     "I woke up inside brick walls that never end. Something chases me through the halls. "
     "Wait... when I stop running, why does it sound like crying?"},

    // -------------------------------------------------------------------------
    // LEVEL 9 - 5 chests (10 notes): Seeing Her Clearly
    // Order: Saw a monster -> Veil appeared -> Locket -> Stopped calling her beast -> Follows lure -> Hymn scrap -> Eyes -> Name -> Both trapped -> Ready to speak
    // -------------------------------------------------------------------------
    {9, 0, "L9_N1", "Early Memory", "First Floors",
     "At first I only saw claws and red eyes under a dark hood. "
     "I ran because it was easier to think of her as a monster."},
    {9, 0, "L9_N2", "The Veil", "Middle Floors",
     "Then the hood frayed into a torn lace veil. Her posture softened. "
     "She wasn't trying to hurt me. She was reaching out."},
    {9, 1, "L9_N3", "Silver Locket", "By the Exit",
     "My lantern hit her collar before I ran. It was the same dented silver locket "
     "Clara gave me at the train station."},
    {9, 1, "L9_N4", "Scratched Note", "Margin",
     "I crossed out 'The Stalker' and wrote 'Clara' instead. "
     "She was only afraid I'd walk away behind another locked door."},
    {9, 2, "L9_N5", "About the Lure", "Observation",
     "Whenever I drop the bell lure, she stops chasing and lowers her head. "
     "She used to stand just like that while I tuned my violin."},
    {9, 2, "L9_N6", "Her Handwriting", "Inside a Chest",
     "A scrap from Clara's hymn book survived down here. "
     "'If you hear me humming in the dark, please just turn around.'"},
    {9, 3, "L9_N7", "In the Puddle", "Wet Floor",
     "I paused a second too long by a puddle once and saw her face. "
     "She didn't look angry at all. Her eyes were full of tears."},
    {9, 3, "L9_N8", "Two Syllables", "Echo",
     "When I ran out of breath, her footsteps slowed behind me. "
     "In the quiet, I finally heard her whisper my name: 'Julian.'"},
    {9, 4, "L9_N9", "Both of Us", "Realization",
     "The devil's deal didn't only trap me in this maze. "
     "My guilt kept Clara stuck right here beside me."},
    {9, 4, "L9_N10", "Final Promise", "Last Door",
     "One more floor. When I see that white mask again, "
     "I won't hide behind excuses. I'll say all of it out loud."},

    // -------------------------------------------------------------------------
    // LEVEL 10 - 5 chests (10 notes): Letting Go
    // -------------------------------------------------------------------------
    {10, 0, "L10_N1", "Where It Started", "True Love",
     "Selling my mother's violin was real love. "
     "I don't have to erase the good part just to admit the bad."},
    {10, 0, "L10_N2", "The Chapel", "Why I Signed",
     "I signed because I was scared of losing her. "
     "Still, pride snuck in: I thought I could fix death all by myself."},
    {10, 1, "L10_N3", "The Coat", "Hidden Letter",
     "I hid the Vienna letter because I was a coward. "
     "I wanted the applause without seeing her look hurt."},
    {10, 1, "L10_N4", "The Encore", "What It Cost",
     "One extra show was never worth another quiet night next to Clara. "
     "I traded her voice for strangers clapping in the dark."},
    {10, 2, "L10_N5", "The Ashes", "Breaking Free",
     "Burning the ebony violin meant I finally hated the deal more than I loved fame. "
     "It was late, painfully late, but I chose her."},
    {10, 2, "L10_N6", "Under Her Pillow", "Clara's Words",
     "'I knew why you went to that chapel, Julian. I forgave you before you left. "
     "Come home and finish our song.'"},
    {10, 3, "L10_N7", "Last Measure", "The Song",
     "On the final page, I drew a quiet ending. "
     "The violin steps back so Clara's voice carries us home."},
    {10, 3, "L10_N8", "Double Bar", "Fresh Ink",
     "No more running. No more midnight practice. "
     "Just two people finally allowed to rest."},
    {10, 4, "L10_N9", "Her Face", "Level Ten",
     "She's still pale and haunted, still carrying that torn sheet of music. "
     "But now I finally know who has been calling my name."},
    {10, 4, "L10_N10", "Morning", "The Gate",
     "When I stop running and tell the whole truth, "
     "the exit doesn't open into darkness anymore. It opens into morning."}
};

static const vector<LevelConfession> ALL_CONFESSIONS = {
    {
        1, "CHAPTER 1 - THE BEGINNING",
        "Take a look at those pages. Sounds like your name was Julian.",
        "Good. You remember who you were before all this.",
        "Clara fainted at choir on Sunday, Julian pawned his mother's violin on Monday, and left her a note on Tuesday.",
        1,
        {{
            "Which happened FIRST?",
            {
                "Julian sold his violin at the pawn shop",
                "Clara fainted during Sunday choir practice",
                "Julian left a note on the kitchen table",
                "Clara went back to singing at church"
            },
            1
        }},
        {
            "CONFESS: Why did Julian sell his mother's violin?",
            {
                "To buy his wife Clara's cough medicine",
                "To buy tickets to a concert",
                "Because he hated playing music",
                "To pay off a gambling debt"
            },
            0
        }
    },
    {
        2, "CHAPTER 2 - THE DEAL",
        "You sold everything you had. Then the doctor came by. Read the notes.",
        "Right. You didn't knock on that chapel door out of greed.",
        "The doctor said medicine wasn't working. At midnight a violin played in the locked chapel. Next morning, gold and a contract appeared at the door.",
        1,
        {{
            "What happened right before the gold envelope appeared?",
            {
                "Clara won a choir award",
                "A violin played inside the locked chapel at midnight",
                "Julian moved to a new city",
                "The doctor cured Clara completely"
            },
            1
        }},
        {
            "CONFESS: Why did you make the midnight deal?",
            {
                "You wanted to be famous at any cost",
                "You were terrified of losing Clara and tried to fix it yourself",
                "You didn't like living in the town",
                "The doctor told you to go to the chapel"
            },
            1
        }
    },
    {
        3, "CHAPTER 3 - FIRST CONCERT",
        "Money came in fast. See how Friday and Saturday went.",
        "Yeah. Paying the bills didn't replace sitting beside her.",
        "Friday night was the sold-out show, Saturday morning Julian paid for Clara's medicine, and Saturday night he stayed out celebrating while her soup went cold.",
        1,
        {{
            "What did Julian do on Saturday night?",
            {
                "Ate dinner early with Clara",
                "Sold the ebony violin",
                "Stayed out celebrating while Clara waited past midnight",
                "Left town on a boat"
            },
            2
        }},
        {
            "CONFESS YOUR SIN: What went wrong after your first big show?",
            {
                "You bought her medicine, then chose strangers' praise over being home with her",
                "You refused to buy her medicine at all",
                "You broke her choir book on purpose",
                "You stopped playing music forever"
            },
            0
        }
    },
    {
        4, "CHAPTER 4 - THE CATCH",
        "Look at what was tucked inside the violin case.",
        "Even the string warned you. Keep going.",
        "Julian found Rule 3 inside the case, practiced until his fingers bled, snapped the string trying to play their wedding song, and Clara wrapped his hands.",
        1,
        {{
            "What happened when Julian tried to play their wedding song?",
            {
                "The crowd gave him a prize",
                "The top string snapped and he froze in fear",
                "The doctor walked in and praised him",
                "Nothing happened at all"
            },
            1
        }},
        {
            "CONFESS YOUR SIN: Why were you scared to play your own wedding song?",
            {
                "You feared the deal would punish you for caring about love",
                "You forgot how to play violin",
                "You thought the song sounded boring",
                "Clara asked you never to play it"
            },
            0
        }
    },
    {
        5, "CHAPTER 5 - UPSTAIRS",
        "Clara started feeling better in April. Yet you pulled away.",
        "Fair. You finally stopped making excuses for that letter.",
        "April 2 Clara felt better. April 9 Julian moved upstairs. April 14 the Vienna letter came. April 18 he hid it in his coat. April 21 Clara found it and they fought.",
        1,
        {{
            "How did Clara find out about the Vienna tour?",
            {
                "Julian told her over breakfast",
                "The doctor mailed her a copy",
                "She found the hidden letter while sewing his coat button",
                "She read about it in a church flyer"
            },
            2
        }},
        {
            "CONFESS YOUR SIN: Why did you hide the Vienna letter?",
            {
                "To plan a surprise vacation for both of you",
                "Because you were afraid to tell her you wanted to go",
                "Because you threw it away immediately",
                "Because it was sent to the wrong house"
            },
            1
        }
    },
    {
        6, "CHAPTER 6 - THE TOUR",
        "September came fast. A train ticket, a song, and an empty chair.",
        "Yeah. A song isn't the same as coming home.",
        "Sept 1 Julian left. Sept 3 he wrote a lullaby. Sept 19 he canceled his trip home for an encore. Sept 21 Clara relapsed. Sept 29 the song arrived too late.",
        2,
        {
            {
                "Why did Julian cancel his September 19 train home?",
                {
                    "The tracks were destroyed by snow",
                    "He stayed to play one more sold-out encore",
                    "Clara told him not to come home",
                    "He lost his ticket at the hotel"
                },
                1
            },
            {
                "What happened two days later on September 21?",
                {
                    "Clara got better and traveled to Vienna",
                    "Julian returned home early",
                    "Clara missed choir because her fever came back",
                    "The tour ended"
                },
                2
            }
        },
        {
            "CONFESS YOUR SIN: What made the train song hurt instead of help?",
            {
                "You promised to come home after already choosing another show over her",
                "You wrote the wrong name on the cover",
                "You sent it to the wrong city",
                "You sold the song to another player"
            },
            0
        }
    },
    {
        7, "CHAPTER 7 - TOO LATE",
        "October 12 was the night the bill came due.",
        "At least you tried to run home. Even if the bridge didn't let you.",
        "Julian tried returning the gold, learned the deal was taking Clara's breath, ran off stage, got blocked by the flooded bridge, traded his watch for a horse, and arrived to find the black ribbon.",
        2,
        {
            {
                "What did Julian do right after dropping the violin on stage?",
                {
                    "Stayed for another encore",
                    "Ran out the back door to get home to Clara",
                    "Bought a bigger house in Vienna",
                    "Went to sleep backstage"
                },
                1
            },
            {
                "What was waiting on Julian's front door on October 14?",
                {
                    "A bouquet of fresh flowers",
                    "Another tour contract",
                    "A wet black mourning ribbon",
                    "Clara standing outside waving"
                },
                2
            }
        },
        {
            "CONFESS YOUR SIN: What did the burned contract finally show you?",
            {
                "Gold can cancel any promise",
                "Every time you chose the crowd, the deal drained Clara instead of you",
                "The doctor had been lying all along",
                "You owed money to the stable"
            },
            1
        }
    },
    {
        8, "CHAPTER 8 - AFTER",
        "You broke the violin. Then you stopped eating. Piece the week together.",
        "You remember the mask now, don't you?",
        "Clara was buried Oct 18. Julian burned the violin Oct 19, went to the empty church Oct 20, wrote her song Oct 26, and collapsed Oct 29 before waking in the maze.",
        2,
        {
            {
                "What did Julian do with the ebony violin on October 19?",
                {
                    "Sold it back to the pawn shop",
                    "Gave it to a student",
                    "Smashed it and burned it in the stove",
                    "Buried it in the garden"
                },
                2
            },
            {
                "What did Julian finally realize about the crying figure in the maze?",
                {
                    "It was just the wind in the bricks",
                    "It wasn't chasing out of hate - it sounded like crying",
                    "It was a guard looking for gold",
                    "It was the doctor calling for him"
                },
                1
            }
        },
        {
            "CONFESS YOUR SIN: Why did you write that you deserved only silence?",
            {
                "Because you couldn't forgive yourself for choosing the encore over her",
                "Because you wanted people to feel sorry for you",
                "Because you forgot Clara's name",
                "Because you were angry at the baker"
            },
            0
        }
    },
    {
        9, "CHAPTER 9 - HER FACE",
        "You've seen her closely now. Stop running from her name.",
        "One floor left. Don't look away.",
        "The hood became a veil, you recognized Clara's silver locket, noticed she bows at the bell lure, heard her whisper 'Julian', and realized you are both stuck here.",
        2,
        {
            {
                "What clue around her collar proved who she was?",
                {
                    "A gold concert medal",
                    "The dented silver locket Clara gave him at the station",
                    "A train conductor's whistle",
                    "A brass chapel key"
                },
                1
            },
            {
                "Why did she stop chasing whenever the bell lure rang?",
                {
                    "The sound hurt her ears",
                    "She lowered her head to listen, like she used to when he tuned",
                    "She was hiding from the guards",
                    "She wanted to break the bell"
                },
                1
            }
        },
        {
            "CONFESS YOUR SIN: Why was it easier to think of her as a monster?",
            {
                "Running from a monster is easier than facing the wife you left alone",
                "Because she wore a brand-new party dress",
                "Because she never spoke to you in life",
                "Because the maze locked your eyes shut"
            },
            0
        }
    },
    {
        10, "CHAPTER 10 - THE FINAL CONFESSION",
        "Last tape, Julian. Let's put the whole story together. Check PAST NOTES anytime.",
        "You remembered all of it - the love and the cost. Go on. Step into the morning.",
        "Clara got sick and Julian sold his violin before making the midnight deal. Fame pulled him away (moving upstairs, hiding the Vienna letter, canceling his train for an encore), and the deal took Clara's breath. After burning the violin and waking in purgatory, he realized the Stalker was Clara - and finally faced his ultimate sin.",
        5,
        {
            {
                "PIECE 1 - THE BEGINNING: How did Julian's story start?",
                {
                    "Clara got sick -> Julian sold his mother's violin -> midnight chapel deal",
                    "Midnight chapel deal -> Julian sold his violin -> Clara got sick",
                    "Julian left for Vienna -> Clara fainted -> Julian sold his violin",
                    "Clara got sick -> Julian ran away -> burned the ebony violin"
                },
                0
            },
            {
                "PIECE 2 - PULLING AWAY: What happened after his first concert?",
                {
                    "He gave up music and stayed home every evening",
                    "He found Rule 3, moved upstairs, and hid the Vienna tour letter",
                    "He told Clara everything about the tour right away",
                    "He moved straight into the chapel"
                },
                1
            },
            {
                "PIECE 3 - THE PRICE: Why didn't Julian make it back in time?",
                {
                    "He canceled his train home for an encore, and the deal took Clara's breath",
                    "Clara refused to open the door when he arrived early",
                    "He forgot the name of his town",
                    "The postman hid his train ticket"
                },
                0
            },
            {
                "PIECE 4 - PURGATORY: Who was the figure chasing you in the maze?",
                {
                    "The devil collecting unpaid gold coins",
                    "A guard trying to lock the outer gate",
                    "Clara - trapped beside your guilt and reaching out to you",
                    "The doctor looking for his medicine bag"
                },
                2
            },
            {
                "PIECE 5 - THE FULL STORY: Put the whole journey in order:",
                {
                    "Violin deal -> Vienna encore -> Lost Clara -> Burned violin -> Faced Clara",
                    "Burned violin -> Lost Clara -> Violin deal -> Faced Clara -> Vienna encore",
                    "Vienna encore -> Violin deal -> Faced Clara -> Burned violin -> Lost Clara",
                    "Lost Clara -> Vienna encore -> Burned violin -> Violin deal -> Faced Clara"
                },
                0
            }
        },
        {
            "WHAT WAS YOUR ULTIMATE SIN?",
            {
                "Making a deal out of love when Clara first got sick",
                "Breaking the ebony violin after the funeral",
                "Choosing pride, applause, and fear over staying beside the wife you promised to protect",
                "Forgetting how to play your wedding song"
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
