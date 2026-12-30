// Inside game.cpp, so the second actor uses the exact same collision bounds.
namespace coop {
static void movePartner(float dt){
    AsPartner actor;
    g.dodgeIFrames=std::max(0.f,g.dodgeIFrames-dt);
    g.hurtInvuln=std::max(0.f,g.hurtInvuln-dt);
    if(!g.dodging)g.stamina=std::min(MAX_STAMINA,g.stamina+dt*stamina_rate());
    unsigned host=(g.keyDown[K_LEFT]?Left:0u)|(g.keyDown[K_RIGHT]?Right:0u)|
        (g.keyDown[K_UP]?Up:0u)|(g.keyDown[K_DOWN]?Down:0u)|(g.keyDown[K_ATTACK]?Attack:0u);
    keys(input);
    if(input&Dodge)do_dodge();
    if(input&Skill)cast_skill(0);
    if(input&Attack)basic_attack();
    float dx=float(g.keyDown[K_RIGHT])-g.keyDown[K_LEFT];
    float dy=float(g.keyDown[K_DOWN])-g.keyDown[K_UP];
    keys(host);
    float scale=dt*HEROES[H_LPY].speed/std::max(1.f,std::hypot(dx,dy));
    float x=g.playerX,y=g.playerY;
    if(g.dodging){
        x+=g.dodgeVX*dt;y+=g.dodgeVY*dt;
        g.dodgeT=std::max(0.f,g.dodgeT-dt);
        g.dodging=g.dodgeT>0;
    }else{
        x+=scale*dx;y+=scale*dy*.76f;
        if(dx&&!(input&Attack))g.playerFacing=dx<0?-1:1;
    }
    x=clampX(x);y=clampY(y);
    if(collides_props(x,g.playerY,9))x=g.playerX;
    if(collides_props(x,y,9))y=g.playerY;
    g.playerMoving=x!=g.playerX||y!=g.playerY;
    g.playerX=x;g.playerY=y;
    if(g.playerMoving)g.playerAnimT+=dt;
}
}
