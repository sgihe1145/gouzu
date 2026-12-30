// Included by run_ui_test so tests run through the same game, renderer and
// bindings as the desktop binary. Platform adapter tests live in tools/.
{
    auto tap=[](int i){gamepad_button(i,true);gamepad_button(i,false);};
    auto step=[](){update_game(.016f);std::fill_n(g.keyPressed,K_COUNT,false);};
    auto click=[](int i,float x=670,float y=400){
        mouse_button(i,true,x,y);mouse_button(i,false,x,y);
    };
    game_init();gamepad_connected(true);
    gamepad_axes(.08f,-.07f,.11f,.1f);step();
    check("pad: ignore drift on both sticks",!g.input.lx&&!g.input.ly&&!g.input.rx&&!g.input.ry);
    int before=g.menuIdx;tap(13);step();
    check("pad: one tap moves title selection",g.menuIdx==before+1);
    tap(11);tap(13);tap(0);tap(15);tap(0);
    check("pad: Select opens editor, swap attack and skill",g.editMode==3&&
        g.draft.buttons[2]==DA_SKILL&&g.draft.buttons[3]==DA_ATTACK);
    tap(5);tap(0);tap(15);tap(0);
    check("mouse: controller can edit mouse assignments independently",g.editMode==4&&
          g.draft.mouse[0]==DA_SKILL&&g.draft.mouse[3]==DA_ATTACK);
    setenv("GOUZU_SAVE",oldSave.c_str(),1);
    tap(10);game_init();
    check("devices: Start saves both maps",g.editMode==0&&g.save.controls.buttons[2]==DA_SKILL&&
          g.save.controls.mouse[3]==DA_ATTACK);
    tap(11);tap(3);tap(1);
    check("pad: cancel after reset preserves custom prompt",action_prompt(K_ATTACK)=="Y");
    {FILE* f=fopen(oldSave.c_str(),"w");
     if(f){fprintf(f,"version=6\ncontroller=9 8 7 6 5 4 3 2 1 1\nmouse=0 1 2 3 4 5 13\n");fclose(f);}}
    game_init();
    check("devices: reject duplicate and invalid save entries",g.save.controls.buttons[0]==DA_USE&&g.save.controls.mouse[0]==DA_ATTACK);
    std::remove(oldSave.c_str());std::remove((oldSave+".bak").c_str());
    setenv("GOUZU_SAVE","/dev/null",1);
    game_init();layout_hits_offscreen();click(0,1140,50);
    layout_hits_offscreen();click(0,660,200);layout_hits_offscreen();click(0,990,290);
    check("mouse: click settings, slot and skill with no attack",g.editMode==4&&
          g.draft.mouse[0]==DA_SKILL&&!g.keyPressed[K_ATTACK]&&!g.input.mouseAttack);
    click(1);
    check("mouse: right click cancels changes",!g.editMode&&g.save.controls.mouse[0]==DA_ATTACK);
    prepareFight();gamepad_connected(true);g.active=H_QYD;
    gamepad_axes(.8f,0,-1,0);
    float startX=g.playerX;
    gamepad_button(2,true);step();
    check("pad: move right and strike left",g.playerX>startX&&g.playerFacing<0&&
        g.heroes[g.active].atkCd>0&&g.input.padAttack);
    gamepad_button(2,false);gamepad_axes(0,0,0,0);
    float x=0,y=0;
    check("pad: stick release restores auto-targeting",!device_aim(x,y)&&!g.input.padAttack);
    gamepad_button(2,true);gamepad_axes(0,-1,0,1);gamepad_connected(false);
    check("pad: disconnect in combat releases and pauses",g.state==GS_PAUSE&&!g.input.padAttack&&!g.input.ly&&!g.input.ry);
    prepareFight();gamepad_connected(true);
    tap(8);int selected=g.input.roster;tap(15);
    bool picked=g.rosterOpen&&g.input.roster!=selected;
    tap(0);
    check("pad: navigate and select party member",picked&&!g.rosterOpen&&g.activeSlot!=selected);
    prepareFight();int heroBefore=g.active;float energy=g.stamina;
    tap(4);step();int heroAfter=g.active;tap(4);step();
    check("pad: quick swap keeps cooldown and free dodge",heroAfter!=heroBefore&&g.active==heroAfter&&g.quickCd>3.8f&&g.stamina>=energy);
    prepareFight();gamepad_button(7,true);step();gamepad_button(7,true);
    check("pad: trigger edge only once",g.heroes[g.active].cd[2]>0&&!g.keyPressed[K_S3]);
    gamepad_button(7,false);
    prepareFight();g.active=H_QYD;g.camX=g.playerX-216;
    mouse_button(0,true,260,384);step();
    bool swung=g.playerFacing<0&&g.input.mouseAttack&&g.heroes[g.active].atkCd>0;
    g.heroes[g.active].atkCd=0;mouse_move(960,384);step();
    check("mouse: hold to attack, steer with pointer",swung&&g.playerFacing>0&&g.heroes[g.active].atkCd>0);
    gamepad_button(2,true);mouse_button(0,false,-12,720);
    check("devices: outside release leaves pad attack intact",!g.input.mouseAttack&&g.input.padAttack);
    gamepad_axes(1,0,1,0);bind_input('J',true);release_inputs();step();
    check("devices: focus loss clears all holds",!g.keyDown[K_ATTACK]&&!g.input.padAttack&&!g.input.lx&&!g.input.rx);
    prepareFight();click(1);step();
    check("mouse: secondary spends dodge stamina",g.dodging&&g.stamina<100);
    prepareFight();click(2);click(3);click(4);click(5);click(6);
    check("mouse: middle, sides and scroll send five distinct actions",
        g.keyPressed[K_S2]&&g.keyPressed[K_S1]&&g.keyPressed[K_S3]&&g.keyPressed[K_QUICK_SWAP]&&g.keyPressed[K_SUMMON]);
    prepareFight();g.save.screenButtons=true;layout_hits_offscreen();
    auto point=g.save.controls.pad[4];click(0,point.x,point.y);
    check("mouse: HUD dodge wins over field attack",g.dodging&&!g.keyPressed[K_ATTACK]&&!g.input.mouseAttack);
    game_init();start_stage(PART_TWO+2,false,bi);tap(0);step();tap(2);
    bool got=g.chestOpened==1&&g.save.equipSlots[0]==0;
    tap(0);step();
    check("pad: open chest, equip and continue",got&&g.state!=GS_CHEST);
    game_init();start_stage(0,false,0);tap(10);step();
    bool paused=g.state==GS_PAUSE&&g.pauseFrom==GS_DIALOGUE;
    tap(10);step();
    check("pad: pause and resume dialogue",paused&&g.state==GS_DIALOGUE);
    g.state=GS_CG;g.cgId=0;int beat=g.beatIdx;tap(0);step();
    check("pad: continue past cutscene",g.beatIdx==beat+1);
}
