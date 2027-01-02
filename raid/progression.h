// Only the selected fighter's bounded stats enter the room. No save file crosses the wire.
namespace raid {
enum Hunt { Throne, Mirror, Thunder };
constexpr const char* huntNames[]={"任禹翰 · 白焰王座","张子牧 · 镜瞳","林力 · 因陀罗"};
constexpr const char* paths[]={"锋刃","回风","共鸣"};
constexpr const char* pathNotes[]={"暴击强化 · 击破追击","闪避回能 · 战技回转","连携提速 · 援护治疗"};
struct Build {
    int item[3]={-1,-1,-1},talent[TAL_COUNT]{},rank=0,path=0,crests=0;
    int strength()const{
        int power=rank*2;
        for(int x:item)if(x>=0)power+=3;
        for(int x:talent)power+=x;
        return power;
    }
    uint64_t encode()const{
        uint64_t n=0;
        for(int j=0;j<3;j++)n|=uint64_t(item[j]+1)<<(j*5);
        for(int j=0;j<TAL_COUNT;j++)n|=uint64_t(talent[j])<<(15+j*3);
        return n|(uint64_t(rank)<<30)|(uint64_t(path)<<34)|(uint64_t(crests)<<36);
    }
    static Build decode(uint64_t n){
        Build b;
        for(int j=0;j<3;j++){
            int id=int((n>>(j*5))&31)-1;
            if(id<ACC_COUNT&&std::find(b.item,b.item+j,id)==b.item+j)b.item[j]=id;
        }
        constexpr int caps[]={5,4,3,6,5};
        for(int j=0;j<TAL_COUNT;j++)b.talent[j]=std::min(caps[j],int(n>>(15+j*3)&7));
        b.rank=std::min(9,int(n>>30&15));b.path=std::min(2,int(n>>34&3));b.crests=n>>36&7;
        return b;
    }
    static Build from(const SaveData& s,int hero){
        Build b;
        std::copy_n(s.equipSlots,3,b.item);
        for(int j=0;j<TAL_COUNT;++j)b.talent[j]=std::min(TALENTS[j].maxLv,s.talentLv[j]+s.trained[j]);
        b.rank=std::min(s.orbs[hero],9);b.path=s.orbPath[hero];b.crests=s.crests[hero];
        return decode(b.encode());
    }
};
}
