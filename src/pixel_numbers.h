// A 5 x 7 cut-corner alphabet. One dark pixel of separation, no glow.
static void drawNumber(cairo_t* c,const FloatText& t,float cam){
    static constexpr int rows[][7]={
        {14,27,27,27,27,27,14},{4,12,28,12,12,12,30},{30,3,3,14,24,24,31},
        {30,3,3,14,3,3,30},{6,14,22,22,31,6,6},{31,24,24,30,3,3,30},
        {14,24,24,30,27,27,14},{31,3,6,6,12,12,12},{14,27,27,14,27,27,14},
        {14,27,27,15,3,3,14},{0,4,4,31,4,4,0},{0,0,0,31,0,0,0},
        {4,14,31,14,4,0,4},{17,10,4,10,17,0,31}};
    static constexpr unsigned color[]={0,0xfff5da,0xffbb79,0xffd241,0x72eaff,0xff706b,0x72f8b5};
    const bool strong=t.kind>=N_HEAVY&&t.kind<=N_BREAK;
    float age=clampf(1-t.life/.64f,0,1),u=std::min(1.f,age*4);
    float alpha=std::min(1.f,(1-age)*3.6f);
    float scale=(strong?1.52f:1.19f)*(1+.20f*(1-u));
    std::string digits=std::to_string(std::max(1,int(roundf(t.amount))));
    int mark=t.kind==N_HEAL?10:t.kind==N_HURT?11:t.kind==N_CRIT?12:t.kind==N_BREAK?13:-1;
    float width=(digits.size()+(mark>=0))*6*scale;
    float sign=t.lane%2?-1:1;
    float x=clampf(t.x-cam+sign*(19+age*13)-width/2,4,475-width);
    float y=clampf(t.y-16*(t.lane/2)-9*u*(2-u)-13*age,68+15*(t.lane/2),282);
    cairo_save(c);cairo_translate(c,roundf(x),roundf(y));
    for(int pass=0;pass<2;pass++){
        int k=0;
        auto glyph=[&](int id){
            for(int j=0;j<7;j++)for(int i=0;i<5;i++)if(rows[id][j]&(16>>i)){
                float l=roundf((k+i)*scale),r=roundf((k+i+1)*scale);
                float top=roundf(j*scale),b=roundf((j+1)*scale);
                if(!pass)rect(c,l-1,top-1,r-l+2,b-top+2,0x101427,.87f*alpha);
                else rect(c,l,top,r-l,b-top,j<2?mixColor(color[t.kind],0xffffff,.45f):color[t.kind],alpha);
            }
            k+=6;
        };
        if(mark>=0)glyph(mark);
        for(char ch:digits)glyph(ch-'0');
    }
    cairo_restore(c);
}
