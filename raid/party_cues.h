// This layer is outside grading. Keep the centre and projectile lane clear.
static void guides(cairo_t* c,PartyFrame& f){
    const auto& w=f.w;
    int me=f.r.local;
    float pulse=.5f+.5f*sinf(w.seconds()*9);
    if(w.dropLife>0){
        float x=160+2*(w.drop.x-g.camX),y=2*w.drop.y;
        ell_arc(c,x,y,23,8,.2f,6.f,0x87ffca,2,.88f);
        y-=31+3*pulse;
        rect(c,x-15,y-11,30,23,black);rect(c,x-12,y-9,24,18,0x10735e);
        rect(c,x-10,y-14,20,3,0x8dffd6);
        rect(c,x-7,y-3,14,5,0xeaffee);rect(c,x-2,y-7,4,13,0xeaffee);
        bar(c,x-14,y+14,28,3,w.dropLife/13,w.dropLife<3?gold:cyan);
    }
    for(int i=0;i<seats;i++)if(w.team[i]){
        float x=160+2*(f.pos[i].x-g.camX),y=2*f.pos[i].y;
        if(i==me){
            float phase=w.seconds()*2;
            for(int j=0;j<4;j++){
                float a=phase+pi*.5f*j;
                ell_arc(c,x,y,35,13,a,a+1.03f,black,6,.88f);
                ell_arc(c,x,y,35,13,a,a+1.03f,0xffdc76,3,1);
            }
            float top=std::max(100.f,y-106-4*pulse);
            tri(c,x-14,top-8,x+14,top-8,x,top+9,black,1);
            tri(c,x-10,top-6,x+10,top-6,x,top+5,0xffe68a,1);
            float dx=g.dodgeVX,dy=g.dodgeVY;
            if(!g.dodging){dx=g.playerFacing;dy=0;}
            float a=atan2f(dy,dx);
            pixel::shard(c,x+37*cosf(a),y+15*sinf(a),10*cosf(a),8*sinf(a),4,0xffdf86);
        }
        if(i==w.starter&&w.assist>0&&w.alive(i)){
            float t=std::max(121.f,y-121);
            for(int k:{-1,1}){
                pixel::shard(c,x+k*(29+5*pulse),t,-k*15,0,6,cyan);
                pixel::shard(c,x+k*(29+5*pulse),t-8,-k*15,0,6,cyan);
            }
        }
    }
}
static void answer_prompt(cairo_t* c,const Room& room){
    auto& w=room.world;
    if(!w.canAnswer(room.local)||room.paused||w.victory)return;
    int left=int(std::ceil(w.assist*10));
    auto tone=left>5?cyan:gold;
    pixel::slash(c,461,139,358,45,9,black,.91f);
    label(c,to_string(w.starter+1)+"P 连携   "+action_prompt(K_S2)+"  接招   "+
          to_string(left/10)+"."+to_string(left%10)+"s",640,144,20,tone);
    bar(c,482,176,316,3,w.assist/1.6f,tone);
}
