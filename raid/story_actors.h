// Included by game.cpp only. The room owns a separate campaign Game. Swap only
// actor-local fields while resolving a hit. Boss, spells and projectiles stay shared.
namespace raid {
struct Actor {
    int active=0,playerFacing=1,haste=0;
    float playerX=0,playerY=0,sharedHp=100,stamina=MAX_STAMINA;
    float hurtInvuln=0,dodgeT=0,dodgeIFrames=0,dodgeVX=0,dodgeVY=0;
    float hasteT=0,gravitySlowT=0,riposteT=0,playerAnimT=0;
    bool dodging=false,playerMoving=false;
    Game::StoryCombat story;
    float recoveryCd=0;
    int rescues=0;
    Build build;
    void exchange(){
        using std::swap;
        swap(build.item,g.save.equipSlots);swap(build.talent,g.save.talentLv);
        swap(active,g.active);swap(playerFacing,g.playerFacing);
        swap(playerX,g.playerX);swap(playerY,g.playerY);
        swap(sharedHp,g.sharedHp);swap(hurtInvuln,g.hurtInvuln);
        swap(stamina,g.stamina);swap(dodgeT,g.dodgeT);swap(dodging,g.dodging);
        swap(dodgeIFrames,g.dodgeIFrames);swap(dodgeVX,g.dodgeVX);swap(dodgeVY,g.dodgeVY);
        swap(haste,g.haste);swap(hasteT,g.hasteT);swap(gravitySlowT,g.gravitySlowT);
        swap(playerAnimT,g.playerAnimT);swap(playerMoving,g.playerMoving);
        swap(riposteT,g.riposteT);swap(story,g.story);
    }
};
struct StorySession {
    Game game;
    float nextEcho=3,nextDrop=13;
    int lastCaster=-1;
    Actor actors[seats];
    int current=-1,redSeat=-1,lastRed=-1;
    World* view=nullptr;
    void select(int i){
        if(i==current)return;
        if(current>=0)actors[current].exchange();
        current=i;
        if(i>=0)actors[i].exchange();
    }
};
static thread_local StorySession* live=nullptr;
// A zone or projectile can connect long after its owner stopped being the target.
struct SourceScope {
    int previous;
    explicit SourceScope(int hero):previous(live?live->current:-1){
        if(!live||hero<0||!live->view->expanded)return;
        for(int i=0;i<seats;++i)if(live->view->team[i]&&live->view->hero(i)==hero){
            live->select(i);
            break;
        }
    }
    ~SourceScope(){if(live)live->select(previous);}
};
}
template<class F>static void each_target(F visit){
    auto* s=raid::live;
    if(!s){visit();return;}
    int prev=s->current;
    for(int i=0;i<raid::seats;i++)if(s->view->team[i]){
        s->select(i);
        if(g.sharedHp>0)visit();
    }
    s->select(prev);
}
