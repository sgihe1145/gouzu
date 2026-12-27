extends SceneTree
var passed := 0
var failures := 0
const DT := 1.0/60.0
const Book = preload("res://story/book.gd")
const Actors = preload("res://story/actors.gd")

func check(condition: bool, description: String) -> void:
	if condition:
		print("PASS  ",description)
		passed += 1
	else:
		push_error("FAIL  "+description)
		failures += 1

func _initialize() -> void:
	call_deferred("run")

func run() -> void:
	var g = load("res://main.tscn").instantiate()
	g.test_run = true
	root.add_child(g)
	g.set_process_input(false)
	g.set_physics_process(false)
	var total_chapters: int = g.book.chapters.size()
	check(g.state=="title" and total_chapters==54 and g.book.volumes.size()==4 and g.book.chapters[0].id=="dawn_01" and g.book.errors.is_empty(),"chapter discovery (54 chapters, 4 volumes)")
	check(g.clips.size()==4,"four imported sound effects")
	check(g.get_node("HUD").paginate("长对白".repeat(50)).size()>=3,"long dialogue paginates")

	# Validate every sprite, enemy kind, place, effect, and squad across all 54 chapters.
	var sprites_count: int = g.get_node("Pier").sprites.frames.size()
	var all_sprites_ok := true
	var battle_total := 0
	for ch in g.book.chapters:
		for ev in ch.events:
			if ev.type=="scene":
				for actor in ev.get("cast",[]):
					var sid: int = Actors.IDS.get(actor,-1)
					if sid<0 or sid>=sprites_count: all_sprites_ok = false
			elif ev.type=="battle":
				battle_total += 1
				for actor in ev.get("squad",Actors.DEFAULT):
					var sid: int = Actors.IDS.get(actor,-1)
					if sid<0 or sid>=sprites_count or not Actors.MOVES.has(sid): all_sprites_ok = false
				for sp in ev.spawns:
					var esid: int = Actors.enemy_sprite(sp.kind)
					if esid<0 or esid>=sprites_count: all_sprites_ok = false
	check(all_sprites_ok and battle_total==42,"all 54 chapters cast, squads, and 42 battles map to valid sprites")

	var fixture := {"id":"test_2","title":"test","order":9000,"events":[{"type":"say","speaker":"test","text":"OK"}]}
	var b := Book.new()
	var dir_path := "user://check_%s"%Time.get_ticks_usec()
	DirAccess.make_dir_recursive_absolute(dir_path)
	var f := FileAccess.open(dir_path+"/fixture.json",FileAccess.WRITE)
	f.store_string(JSON.stringify(fixture))
	f.close()
	b.read_folder("res://story/chapters",dir_path)
	DirAccess.remove_absolute(dir_path+"/fixture.json")
	DirAccess.remove_absolute(dir_path)
	check(b.errors.is_empty() and b.chapters[-1].id=="test_2","external JSON loads after built-in chapters")
	check(not b.accept(fixture,"duplicate"),"duplicate id blocked")
	var bad := {"id":"bad","title":"bad","order":9001,"events":[{"type":"battle","id":"test","label":"test","spawns":[{"at":"east","kind":"x"}]}]}
	check(not b.accept(bad,"invalid"),"unknown monster rejected")
	bad.events[0].spawns = [{"at":"west","kind":"shade"},{"at":"west","kind":"guard"}]
	check(not b.accept(bad,"collision"),"duplicate spawn rejected")

	# Chapter menu and volume navigation.
	g.handle(KEY_DOWN)
	g.handle(KEY_ENTER)
	check(g.overlay=="chapters","keyboard chapter menu")
	g.handle(KEY_RIGHT)
	check(g.book.chapters[g.chapter].volume_index==1,"chapter menu switches volumes")
	g.open_chapter(g.chapter)
	check(not g.archive_notice.is_empty() and g.overlay=="chapters","locked chapter blocked with notice")
	g.handle(KEY_LEFT)
	g.handle(KEY_ESCAPE)

	# Start chapter 1 (dawn_01) via title menu button.
	g.touch_press(-2,Vector2(957,267))
	check(g.state=="dialogue" and g.cursor==1 and g.cast==["曲以达","李昀泽"] and g.effect=="rain","start on first line with cast and effect")

	# Dialogue history, auto-read, and skip-scene (must stop at battle, never cross it).
	g.handle(KEY_H)
	check(g.overlay=="history" and g.log_rows.size()==1,"dialogue history opens with logged lines")
	g.handle(KEY_ESCAPE)
	g.handle(KEY_V)
	check(g.auto_read,"auto-read toggles on")
	g.handle(KEY_TAB)
	check(g.state=="fight" and not g.auto_read and g.wave==1 and g.wave_count==1 and g.arena.foes.size()==6 and g.arena.heroes.size()==2 and g.arena.heroes[0].name=="曲以达" and g.arena.heroes[1].name=="李昀泽","skip scene stops at courtyard battle with story squad")

	# Continue from title restores courtyard battle using stable id.
	g.home()
	g.handle(KEY_ENTER)
	check(g.state=="fight" and g.wave==1 and g.event.id=="courtyard" and g.place=="ruins","continue opens battle using stable id")

	# Desktop toggle, joystick drag, pause.
	g.handle(KEY_B)
	check(not g.screen_keys,"desktop toggle overlay")
	g.handle(KEY_B)
	g.touch_press(-2,Vector2(175,600))
	check(g.direction().x>0.4,"mouse joystick drag")
	g.touch_release(-2)
	g.handle(KEY_ESCAPE)
	g._physics_process(DT)
	check(g.arena.time==0.0 and g.overlay=="pause","pause stops simulation")
	g.handle(KEY_ESCAPE)

	# Swap & independent cooldowns (2-hero squad: 0=曲以达 sonar, 1=李昀泽 volley).
	g.handle(KEY_1)
	g.handle(KEY_U)
	check(g.arena.foes.any(func(e): return e.marked>0),"sonar control")
	g.handle(KEY_Q)
	check(g.arena.active==1 and g.arena.skill_cd[0]>0 and g.arena.skill_cd[1]==0,"swap and independent cooldowns")

	# Simultaneous touch move, strike, swap, skill, dodge, pause & resume.
	g.retry_wave()
	g.handle(KEY_1)
	g.touch_press(1,Vector2(110,560))
	var move := InputEventScreenDrag.new()
	move.index = 1
	move.position = Vector2(181,560)
	g._input(move)
	g.touch_press(2,g.TOUCH_ATTACK)
	g.touch_press(3,g.TOUCH_SWAP)
	check(g.direction().x>0.9 and g.strike_id==2 and g.arena.active==1,"simultaneous move, strike and swap")
	g.touch_press(4,g.TOUCH_SKILL)
	g.touch_press(5,g.TOUCH_DODGE)
	check(g.arena.skill_cd[1]>0 and g.arena.dash>0,"touch skill and dodge")
	g.touch_press(6,g.TOUCH_PAUSE)
	check(g.overlay=="pause" and g.strike_id<0 and g.stick_id<0,"pause releases held actions")
	g.touch_press(7,Vector2(410,137))
	check(g.overlay.is_empty(),"touch pause resumes")

	# Assist link & ultimate cooldowns.
	g.retry_wave()
	g.touch_press(9,g.TOUCH_LINK)
	var linked: int = g.arena.active
	g.handle(KEY_I)
	check(linked==1 and g.arena.active==linked and g.arena.link_cd==15.0,"assist swaps once and respects shared cooldown")
	g.touch_press(10,g.TOUCH_BURST)
	check(g.arena.burst_cd[1]==24.0 and g.arena.burst_cd[0]==0.0,"touch ultimate has per-hero cooldown")

	# Solo squad link stays on same hero.
	var solo_arena = load("res://combat.gd").new()
	solo_arena.set_squad({"squad":["曲以达"],"spawns":[{"kind":"shade","at":"east"}]},10)
	solo_arena.begin_wave([{"kind":"shade","at":"east"}])
	solo_arena.link()
	check(solo_arena.solo() and solo_arena.active==0 and solo_arena.link_cd==15.0 and solo_arena.banner.begins_with("追击"),"solo squad link performs pursuit")

	# Red flash dodge & missed red flash damage.
	g.retry_wave()
	g.arena.next_alert=0.0
	g._physics_process(DT)
	g.handle(KEY_SPACE)
	check(g.arena.perfects==1 and g.arena.alert==0 and g.arena.slowmo==0.5,"red flash dodge and slow motion")
	g.retry_wave()
	g.arena.next_alert=0.0
	for i in 53: g._physics_process(DT)
	check(g.arena.hp==65,"missed red flash applies shared damage")

	# Damage volley merge, perfect dodge heal/time dilation, dash travel, game over & retry.
	g.retry_wave()
	var a = g.arena
	a.hit(a.foes[0],7,Color.WHITE)
	a.tick(0.24, Vector2.ZERO, false)
	a.hit(a.foes[0],13,Color.WHITE)
	a.hit(a.foes[1],13,Color.WHITE)
	var hits = a.effects.filter(func(ef):return ef.has("target"))
	check(hits.size()==2 and hits[0].msg=="20","same-target volley merges, separate targets remain distinct")
	a.hp = 68
	var e = a.foes[0]
	e.mode="claw"
	e.wind=0.18
	e.aim=a.player
	a.dodge(Vector2.RIGHT)
	check(a.perfects==1 and a.hp==82 and a.slowmo==0.5,"perfect dodge heals and dilates time")
	for i in 32:
		a.tick(DT,Vector2.ZERO,false)
	check(a.slowmo==0 and a.hp==82 and a.player.x>370,"dash travel and real time recovery")
	a.invuln=0
	a.hurt(150)
	g._physics_process(DT)
	check(g.state=="lost","game over")
	g.handle(KEY_ENTER)
	check(g.state=="fight" and g.arena.hp==120 and g.arena.foes.size()==6,"checkpoint retry")

	# Simulate chapter 1 (dawn_01) to completion.
	a = g.arena
	var steps := 0
	var rewards := 0
	while steps < 60*90 and g.state!="win" and g.state!="lost":
		steps+=1
		if g.overlay=="training":
			rewards += 1
			g.touch_press(8,Vector2(1003,216))
			g.touch_press(8,Vector2(902,598))
			continue
		if g.state=="dialogue":
			g.handle(KEY_ENTER)
			continue
		if not a.foes.is_empty():
			if a.skill_cd[0]<=0:
				g.handle(KEY_1)
				g.handle(KEY_U)
			elif a.skill_cd[1]<=0:
				g.handle(KEY_2)
				g.handle(KEY_U)
			else:
				g.handle(KEY_2)
			g.handle(KEY_J)
			for m in a.foes:
				if m.mode in ["claw","slam"] and m.wind>0 and m.wind<0.21 and m.aim.distance_to(a.player)<a.contact_radius(m):
					a.dodge(Vector2.RIGHT if a.player.x<320 else Vector2.LEFT)
			for bullet in a.shots:
				if not bullet.ally and bullet.p.distance_to(a.player)<22:
					a.dodge(Vector2.DOWN if a.player.y<210 else Vector2.UP)
		g._physics_process(DT)
	print("Simulation frames=",steps," hp=",a.hp," kills=",a.kills," perfects=",a.perfects)
	check(g.state=="win" and a.kills==6,"chapter 1 courtyard cleared")
	check(g.completed==["dawn_01"] and g.book.first_open(g.completed)==1,"next chapter unlocked by stable id")
	check(rewards==1 and g.training.levels[0]==1 and g.training.available()>=1,"first-victory training opens and allocates point")
	check(g.training.claim("dawn_01/courtyard",2)==0,"first clear cannot be farmed")
	check(g.training.adjust(0,-1) and g.training.adjust(1,1),"refunding and reallocating")
	a.train(g.training.levels)
	check(a.max_hp==132 and a.hp<=132,"health scales with training")

	# Save/restore persistence + mid-dialogue bookmark & reviewing protection.
	var progress = load("res://progress.gd").new()
	var tmp := "user://qa_%d.cfg" % Time.get_ticks_usec()
	g.training.resume_chapter="dawn_03"
	g.training.resume_battle="west_b"
	g.training.resume_event=12
	g.training.resume_page=1
	g.training.resume_stats={"hp":96,"max":132,"kills":4,"perfects":1}
	g.training.can_save=true
	g.training.write(tmp)
	g.training.can_save=false
	progress.read_save(tmp)
	DirAccess.remove_absolute(tmp)
	check(progress.levels==g.training.levels and progress.completed==g.completed and progress.available()==g.training.available(),"progress persisted and restored")
	check(progress.resume_battle=="west_b" and progress.resume_chapter=="dawn_03" and progress.resume_event==12 and progress.resume_page==1,"checkpoint and dialogue bookmark persisted")

	# Legacy 0.2 save migration (gongfu_01 -> dawn_01..dawn_03).
	var legacy_path := "user://qa_legacy_%d.cfg" % Time.get_ticks_usec()
	var lcfg := ConfigFile.new()
	lcfg.set_value("story","completed",[])
	lcfg.set_value("story","resume_chapter","gongfu_01")
	lcfg.set_value("story","resume_battle","west_b")
	lcfg.set_value("growth","claimed",{"gongfu_01/courtyard":2,"gongfu_01/furnace":2})
	lcfg.set_value("growth","levels",[1,1,0,0,0,0])
	lcfg.save(legacy_path)
	var migrated = load("res://progress.gd").new()
	migrated.read_save(legacy_path)
	DirAccess.remove_absolute(legacy_path)
	check(migrated.resume_chapter=="dawn_03" and migrated.resume_battle=="west_b" and "dawn_01" in migrated.completed and "dawn_02" in migrated.completed and migrated.claimed.has("dawn_01/courtyard") and migrated.claimed.has("dawn_03/furnace"),"legacy 0.2 save migrates cleanly")

	# Dialogue-only chapter completion & reviewing completed chapter keeps main progress.
	g.book.chapters = [g.book.chapters[0], g.book.chapters[2]]
	g.book.accept(fixture,"test")
	g.completed.clear()
	g.completed.append("dawn_01")
	g.training.resume_chapter="dawn_03"
	g.training.resume_battle="west_b"
	g.open_chapter(0)
	check(g.reviewing and g.training.resume_chapter=="dawn_03" and g.training.resume_battle=="west_b","reviewing completed chapter preserves main progress")
	g.chapter=2
	g.start()
	check(g.state=="dialogue" and g.event.text=="OK","dialogue-only chapter starts")
	g.handle(KEY_ENTER)
	g.handle(KEY_ENTER)
	check(g.state=="win" and "test_2" in g.completed,"dialogue-only chapter ends")
	g.handle(KEY_ENTER)
	check(g.state=="title","return to title after last chapter")

	# Resume later battle & backdrop + obsolete checkpoint fallback.
	g.completed.clear()
	g.completed.append("dawn_01")
	g.training.resume_chapter="dawn_03"
	g.training.resume_battle="west_b"
	g.home()
	g.confirm()
	check(g.state=="fight" and g.event.id=="west_b" and g.place=="mill","resume restores later battle and backdrop")
	g.training.resume_battle="obsolete"
	g.home()
	check(g.menu==1 and g.resume_index<0,"removed checkpoint handled safely")

	print("RESULT ",passed," passed / ",failures," failed")
	quit(int(failures>0))
