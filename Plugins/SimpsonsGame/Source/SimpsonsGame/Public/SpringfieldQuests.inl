// Included inside namespace DreamTown. Mission numbers are one-based.
inline constexpr int QuestCount=25, QuestChapters=5;
enum class StoryTask : int { Collect, Building, Treat, Train, Route, Dream, Booth, ParkScore, House, BoothLevel };
struct QuestInfo
{
    const char *title,*speaker,*story,*objective,*guide,*action;
    int goal,cash,tickets,destination,arg;
    StoryTask task;
};
inline const char* QuestChapter(int step)
{
    constexpr const char* Names[]={"Evergreen","School","Krustyland","Sector 7-G","Town Square"};
    return Names[(step>=1 && step<=25 ? step-1 : step>25 ? 24 : 0)/5];
}
inline const char* QuestArc(int step)
{
    constexpr const char* Names[]={"The curious case of the empty plinth","A lead in the lost and found","The clown who knew too much","A very fishy alibi","The founder comes home"};
    return Names[(step>=1 && step<=25 ? step-1 : step>25 ? 24 : 0)/5];
}
inline const QuestInfo& Quest(int step)
{
    static constexpr QuestInfo Stories[]={
        {"A Hole in the Square", "Marge",
         "Jebediah's statue is gone! All that's left is a greasy receipt. Let's see who got paid to move it.",
         "Collect a town payout.", "Choose Collect at the bottom of town. If it's empty, the countdown shows when the next payout arrives.", "GO TO COLLECT",
         1,75,5,1,0,StoryTask::Collect},
        {"Doughnut Disturbance", "Homer",
         "That receipt smells like frosting. I'm going to need a second opinion. And possibly a second donut.",
         "Build Lard Lad Donuts.", "Pick an empty lot, choose Lard Lad Donuts in Springfield and build it for $130. An existing shop counts.", "FIND A LOT",
         1,90,5,2,4,StoryTask::Building},
        {"Exhibit A, Half Eaten", "Chief Wiggum",
         "One bite missing. Could be our suspect. Could be me. Bag the next batch before we lose any more evidence.",
         "Collect one town donut.", "Wait for a donut in the payout bar and choose Collect. Donuts from the bakery and the Simpsons house both count.", "GO TO COLLECT",
         1,65,5,1,0,StoryTask::Treat},
        {"The Treehouse Tip", "Bart",
         "Somebody wheeled a giant guy past my treehouse before school. My best agents work for lunch money.",
         "Start training a Prankster.", "Choose Train, then Pranksters at Springfield Elementary. If the crew is already full, you've got enough help.", "OPEN TRAINING",
         1,70,5,3,0,StoryTask::Train},
        {"Follow That Bus", "Bart",
         "The trail ends at the school bus. Last one to the bell has to explain this to Skinner.",
         "Finish School Bell Sprint.", "Play route 1. Move right and jump the gaps. Any runner and any finish time count. A past win counts too.", "PLAY ROUTE 1",
         1,140,15,6,0,StoryTask::Route},
        {"Overdue Evidence", "Lisa",
         "The driver found a library card in the frosting. Whoever checked out a book on moving statues is our first lead.",
         "Build Springfield Library.", "Pick a vacant lot and open Road Trip in Build. The library costs $110. Already built it? You're covered.", "FIND A LOT",
         1,75,5,2,10,StoryTask::Building},
        {"Loose Pages", "Milhouse",
         "I borrowed that book for a report! One of the pages just blew down Evergreen Terrace. Please get it before my mom sees my grade.",
         "Score 50 adventure points.", "In Windy World, move right and press J near traffic. Earn points in any dream or finish a Road Trip instead. T returns home.", "OPEN DREAMS",
         50,85,5,4,0,StoryTask::Dream},
        {"A Rare First Issue", "Comic Book Guy",
         "That page is from a comic. I can authenticate the ketchup stain, but only in the proper retail environment.",
         "Build Android's Dungeon.", "Choose Android's Dungeon from the Springfield build list. It costs $155. It's also where you train Brainiacs.", "FIND A LOT",
         1,115,5,2,6,StoryTask::Building},
        {"Read the Fine Print", "Lisa",
         "Look inside the back cover. Somebody drew a little train schedule in invisible ink. Pass the lemon juice!",
         "Start training a Brainiac.", "Choose Train, then Brainiacs. You'll need the comic shop, $32 and one donut. A full crew counts too.", "OPEN TRAINING",
         1,80,5,3,1,StoryTask::Train},
        {"One-Way Ticket", "Marge",
         "A ticket fell out of the comic. Whoever took Jebediah paid for one adult and one very heavy carry-on.",
         "Finish Monorail Rush.", "Play route 2. Ride the moving platforms and jump off near the far edge. Marge can glide if you hold J while falling.", "PLAY ROUTE 2",
         1,140,15,6,1,StoryTask::Route},
        {"Pop Goes the Alibi", "Krusty",
         "What statue? I run a respectable amusement park! Hey, who's hiding a baggage tag inside that balloon?",
         "Pop a balloon in Sideshow Balloons.", "Choose Sideshow Balloons. Tap 1, 2 or 3 under a good balloon. Score at least once and stay to the end of the round.", "PLAY BALLOONS",
         1,70,5,5,0,StoryTask::Booth},
        {"A Delicious Diversion", "Homer",
         "Somebody filled the luggage chute with donuts. Stand back. I've trained my entire life for this.",
         "Catch a donut in Donut Drop.", "Move the cart with 1, 2 or 3. Catch a donut and finish the round. One good catch is enough.", "PLAY DONUT DROP",
         1,75,5,5,1,StoryTask::Booth},
        {"Mouse With a Mission", "Bart",
         "A little blue guy just grabbed the baggage tag. I think he wants us to chase him.",
         "Score once in the Itchy booth.", "Tap the numbered lane when Itchy appears and finish the round. No star rating required.", "FIND ITCHY",
         1,85,5,5,2,StoryTask::Booth},
        {"Krusty's Cut", "Krusty",
         "Fine, the tag says 'Oversized Prizes'. Help me fix a booth and I'll show you where the big stuff goes.",
         "Upgrade any Krustyland booth once.", "Pick a booth and use Upgrade for 40 tickets. Any booth already at level 2 or higher counts.", "OPEN THE MIDWAY",
         1,100,10,5,0,StoryTask::BoothLevel},
        {"The Big Prize", "Lisa",
         "The winning ticket lists a return address. Play a few good turns and we'll have enough of the number to read it.",
         "Score 500 points at Krustyland.", "Choose any booth. Points from finished rounds add together, so play your favourite as often as you like.", "PLAY A BOOTH",
         500,155,20,5,0,StoryTask::ParkScore},
        {"An Address for Homer", "Marge",
         "The return address is our house! Homer, why is there a delivery slip in the toaster? We need somewhere to sort this mess.",
         "Upgrade the Simpsons house to level 2.", "Select the Simpsons house and choose Upgrade. Level 2 costs $390. Collect town earnings if you're short.", "FIND THE HOUSE",
         1,180,5,7,1,StoryTask::House},
        {"Next Stop, Springfield", "Homer",
         "I may have signed for a very large garden ornament. The station clerk has the other half of the slip.",
         "Build Monorail Station.", "On a vacant lot, choose Road Trip and build the $165 station. Neighbouring buildings increase its fares.", "FIND A LOT",
         1,125,5,2,11,StoryTask::Building},
        {"Lights On, Nobody Home", "Mr. Burns",
         "A missing bronze gentleman? I thought that was my new employee. Restore the lights and we'll check his timecard.",
         "Build a power plant.", "Choose Power plant in the Springfield catalogue. It costs $210. Place it near shops for extra income.", "FIND A LOT",
         1,160,5,2,7,StoryTask::Building},
        {"Punch In, Dash Out", "Homer",
         "That timecard's got more hours on it than mine. I need to get to work before the statue gets promoted.",
         "Finish Sector 7-G.", "Play route 3. Wait for the lifts and jump over the sparks. Maggie's bubble can protect you from a bad landing.", "PLAY ROUTE 3",
         1,115,10,6,2,StoryTask::Route},
        {"Three Eyes, One Witness", "Lisa",
         "Blinky saw the whole thing. That green smudge on the slip is river water. Let's take a closer look.",
         "Build Burns Research Lab.", "Choose Road Trip on a vacant lot. The $230 lab supplies power to neighbouring businesses and produces donuts.", "FIND A LOT",
         1,155,20,2,12,StoryTask::Building},
        {"A Wake-Up Call", "Bart",
         "I dreamed a fish gave me directions. This time I'm writing them down before I wake up.",
         "Score 100 adventure points.", "Grab a pickup or use J in Windy World. Any dream score counts. You can also finish a Road Trip for points.", "OPEN DREAMS",
         100,90,5,4,0,StoryTask::Dream},
        {"Boardwalk Delivery", "Marge",
         "Blinky was pointing at the pier. That's where the parade floats are lined up. Check the one shaped like a giant burger.",
         "Finish Krusty's Boardwalk.", "Play route 4. Bounce on the springs, land on the lifts and cross the finish line with any runner.", "PLAY ROUTE 4",
         1,130,10,6,3,StoryTask::Route},
        {"Would You Like Fries?", "Krusty",
         "My parade float came with an order for a bronze burger mascot. I sent it back. Ask the folks at the drive-through.",
         "Build Krusty Burger.", "Choose a vacant lot, open Road Trip and build Krusty Burger for $190. It earns extra cash near a power source.", "FIND A LOT",
         1,125,5,2,13,StoryTask::Building},
        {"A Founder on Wheels", "Lisa",
         "The delivery van took the wrong exit. Jebediah is on a parade float rolling straight for Springfield Gorge!",
         "Finish Gorge Crossing.", "Play route 5. Try Bart's double jump or Marge's glide to cross the long gaps. Any finish counts.", "PLAY ROUTE 5",
         1,180,15,6,4,StoryTask::Route},
        {"Put Him Back!", "Mayor Quimby",
         "A clerical error sent our founder on a city tour. We'll call it a parade. Collect the proceeds and let's get him back on his feet.",
         "Collect the parade payout.", "Choose Collect in My Springfield. The statue goes on your lawn automatically. You won't need a vacant lot.", "GO TO COLLECT",
         1,350,40,1,0,StoryTask::Collect},
    };
    static_assert(sizeof(Stories)/sizeof(Stories[0])==QuestCount);
    return Stories[step<1 ? 0 : step>QuestCount ? QuestCount-1 : step-1];
}

// Two flags describe the modes available to this seat. A client never sends
// these bits back to the host. The remaining ten bits hold objective progress.
inline constexpr int StoryNoPark=1024, StoryNoTrip=2048, StoryMask=1023;
inline int QuestDoneUnits(const Town& t) {return t.questProgress&StoryMask;}
inline bool StoryActive(const Town& t){return t.questStep>=1 && t.questStep<=QuestCount;}
inline const QuestInfo& QuestFor(const Town& t)
{
    const auto& main=Quest(t.questStep);
    const bool park=(t.questProgress&StoryNoPark) && t.questStep>=11 && t.questStep<=15;
    // A server may reopen the trip after a player used a detour. Never ask
    // them to launch a locked route or buy a permit they could not earn.
    const bool trip=(main.task==StoryTask::Route &&
                     ((t.questProgress&StoryNoTrip) || !FamilyUnlocked(t,main.arg))) ||
                    (main.task==StoryTask::Building && main.arg>=10 &&
                     ((t.questProgress&StoryNoTrip) || !Permitted(t,main.arg)));
    const bool noLot=main.task==StoryTask::Building && !Grade(t,main.arg) && !Count(t,0);
    const bool venue=main.task==StoryTask::Train && !Grade(t,Required(main.arg)) && !Count(t,0);
    const bool full=t.cash==MaxCash && t.donuts==MaxDonuts;
    const bool fullBox=main.task==StoryTask::Treat && t.donuts==MaxDonuts;
    const bool needsDelivery=park || trip || noLot || venue || fullBox;
    const bool canCollect=main.task==StoryTask::Collect || main.task==StoryTask::Treat;
    if (!needsDelivery && !(full && canCollect)) return main;
    // Hosts can turn activities off. A full town never has to demolish a
    // building. Keep the story and reward, give one reachable alternative.
    static const auto delivery=[](){
        struct Rows {QuestInfo q[QuestCount]{};} r;
        for (int n=0;n<QuestCount;++n)
        {
            auto& q=r.q[n]; q=Quest(n+1);
            q.objective="Collect a town payout for the search.";
            q.guide="The usual stop is unavailable. Choose Collect at the bottom of town to send the supplies instead.";
            q.action="GO TO COLLECT"; q.goal=1; q.task=StoryTask::Collect; q.destination=1; q.arg=0;
        }
        return r;
    }();
    static const auto detour=[](){
        struct Rows {QuestInfo q[QuestCount]{};} r;
        for (int n=0;n<QuestCount;++n)
        {
            auto& q=r.q[n]; q=Quest(n+1);
            q.objective="Find a clue by scoring in a dream.";
            q.guide="Take a detour through Windy World. Score once by grabbing a pickup or using J near traffic. Press T to come home.";
            q.action="OPEN DREAMS"; q.goal=1; q.task=StoryTask::Dream; q.destination=4; q.arg=0;
        }
        return r;
    }();
    const int i=StoryActive(t)?t.questStep-1:0;
    return full || (trip && main.task==StoryTask::Route) || (park && t.questStep%2==0) ? detour.q[i] : delivery.q[i];
}
inline bool QuestValid(const Town& t)
{
    if (!t.questStep) return !t.questProgress && !t.questCash && !t.questTickets;
    if (t.questStep<1 || t.questStep>QuestCount+1 || t.questProgress<0 || t.questProgress>4095 ||
        t.questCash<0 || t.questTickets<0 || (t.questCash && t.cash!=MaxCash) ||
        (t.questTickets && t.tickets!=MaxTickets)) return false;
    if (t.questStep==QuestCount+1 ? t.questProgress!=0 : QuestDoneUnits(t)>=Quest(t.questStep).goal) return false;
    if (!t.questCash && !t.questTickets) return true;
    int money=0,tickets=0;
    for (int i=1;i<t.questStep;++i){money+=Quest(i).cash;tickets+=Quest(i).tickets;}
    return t.questCash<=money && t.questTickets<=tickets;
}
inline void StoryPayout(Town& t)
{
    const int amount=MinI(t.questCash,MaxCash-t.cash);
    t.cash+=amount;
    t.questCash-=amount;
    TodayDeposit(t);
}
inline void FinishStoryStep(Town& t)
{
    if (!StoryActive(t)) return;
    const auto& info=Quest(t.questStep);
    t.questCash+=info.cash; t.questTickets+=info.tickets;
    ++t.questStep;
    t.questProgress=t.questStep>QuestCount ? 0 : t.questProgress&~StoryMask;
    StoryPayout(t);
}
inline void StoryMilestones(Town& t)
{
    // State milestones recognise returning players, regardless of when they
    // earned them. A single event can never count toward two event objectives.
    while (StoryActive(t))
    {
        const auto& q=Quest(t.questStep);
        bool done=false;
        switch(q.task)
        {
        case StoryTask::Building: done=Grade(t,q.arg)>0;break;
        case StoryTask::House: done=Grade(t,1)>=2;break;
        case StoryTask::Route: done=t.familyStars[q.arg]>0;break;
        case StoryTask::Train: done=Reserved(t)>=Capacity(t) || t.training[q.arg]>0;break;
        case StoryTask::BoothLevel: done=t.midLevel[0]>1 || t.midLevel[1]>1 || t.midLevel[2]>1;break;
        default: break;
        }
        if (!done) break;
        FinishStoryStep(t);
    }
}
inline void StoryModes(Town& t,bool park,bool trip)
{
    if (!StoryActive(t)) return;
    const int flags=(park ? 0:StoryNoPark)|(trip ? 0:StoryNoTrip);
    if ((t.questProgress&~StoryMask)==flags) return;
    const bool changed=bool((t.questProgress^flags)&StoryNoPark) && t.questStep==15;
    t.questProgress=flags|(changed?0:QuestDoneUnits(t));
}
inline bool BeginStory(Town& t,bool park=true,bool trip=true)
{
    if (t.questStep || !Valid(t)) return false;
    t.questStep=1;
    StoryModes(t,park,trip);
    return true;
}
inline void StoryCredit(Town& t,StoryTask task,int amount,int arg=-1)
{
    if (!StoryActive(t) || amount<=0) return;
    const auto& q=QuestFor(t);
    if (q.task!=task || ((task==StoryTask::Booth || task==StoryTask::Train) && q.arg!=arg)) return;
    const int left=q.goal-QuestDoneUnits(t);
    if (amount<left){ t.questProgress+=amount; return; }
    FinishStoryStep(t);
    StoryMilestones(t);
}
inline void StoryAction(Town& t,int op,int arg,int beforeCash,int beforeDonuts)
{
    if (!t.questStep) return;
    if (t.questCash) StoryPayout(t);
    if (!StoryActive(t)) return;
    if (op==5) StoryCredit(t,StoryTask::Train,1,arg);
    if (op==6 && (t.cash>beforeCash || t.donuts>beforeDonuts))
    {
        // Credit the action the player saw before a collection filled a wallet.
        Town before=t;
        before.cash=beforeCash; before.donuts=beforeDonuts;
        const auto task=QuestFor(before).task;
        if ((task==StoryTask::Treat && t.donuts>beforeDonuts) || task==StoryTask::Collect)
        { FinishStoryStep(t); StoryMilestones(t); }
    }
    if (op==1 || op==2 || op==5) StoryMilestones(t);
}
inline void StoryPark(Town& t,int game,int score,int hits)
{
    if (!StoryActive(t) || !IsMidwayGame(game)) return;
    if (QuestFor(t).task==StoryTask::Booth) StoryCredit(t,StoryTask::Booth,hits,game);
    else StoryCredit(t,StoryTask::ParkScore,score);
}
inline void StoryPoints(Town& t,int score) { StoryCredit(t,StoryTask::Dream,score); }
#include "SpringfieldShop.inl"
