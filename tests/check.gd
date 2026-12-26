extends SceneTree
var passed := 0
var failures := 0
const DT := 1.0/60.0
const Book = preload("res://story/book.gd")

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
	check(g.state=="title" and g.book.chapters[0].id=="gongfu_01" and g.book.errors.is_empty(),"chapter discovery")
	check(g.clips.size()==4,"four imported sound effects")
	check(g.get_node("HUD").paginate("长对白".repeat(50)).size()>=3,"long dialogue paginates")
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
	check(b.errors.is_empty() and b.chapters[-1].id=="test_2","external JSON loads after built-in chapter")
	check(not b.accept(fixture,"duplicate"),"duplicate id blocked")
	var bad := {"id":"bad","title":"bad","order":9001,"events":[{"type":"battle","id":"test","label":"test","spawns":[{"at":"east","kind":"x"}]}]}
	check(not b.accept(bad,"invalid"),"unknown monster rejected")
	bad.events[0].spawns = [{"at":"west","kind":"shade"},{"at":"west","kind":"lamp"}]
	check(not b.accept(bad,"collision"),"duplicate spawn rejected")
	# Isolate the shipped encounter, even if more chapters have been installed.
	g.book.chapters = [g.book.chapters[0]]
	g.book.accept(fixture,"test")
	g.handle(KEY_ENTER)
	check(g.state=="dialogue" and g.cursor==1,"start on first line")
	for i in 70:
		if g.state=="fight": break
		g.handle(KEY_ENTER)
	check(g.state=="fight" and g.wave==1 and g.wave_count==4 and g.arena.foes.size()==3,"dialogue advances to wave")
	g.handle(KEY_ESCAPE)
	g._physics_process(DT)
	check(g.arena.time==0.0 and g.overlay=="pause","pause stops simulation")
	g.handle(KEY_ESCAPE)
	g.handle(KEY_U)
	g.handle(KEY_Q)
	check(g.arena.active==1 and g.arena.skill_cd[0]>0 and g.arena.skill_cd[1]==0,"swap and independent cooldowns")
	g.handle(KEY_3)
	g.handle(KEY_U)
	check(g.arena.foes.any(func(e): return e.marked>0),"sonar control")
	g.retry_wave()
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
	g.touch_press(7,Vector2(410,552))
	g.retry_wave()
	var a = g.arena
	a.hit(a.foes[0],7,Color.WHITE)
	a.tick(0.24, Vector2.ZERO, false)
	a.hit(a.foes[0],13,Color.WHITE)
	a.hit(a.foes[1],13,Color.WHITE)
	var hits = a.effects.filter(func(f):return f.has("target"))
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
	check(g.state=="fight" and g.arena.hp==120 and g.arena.foes.size()==3,"checkpoint retry")
	a = g.arena
	var steps := 0
	var seen := {}
	var rewards := 0
	# Run normal simulation with the same damage, cooldown and collision rules.
	while steps < 60*120 and g.state!="win" and g.state!="lost":
		steps+=1
		if g.overlay=="training":
			rewards += 1
			g.touch_press(8,Vector2(1003,216))
			g.touch_press(8,Vector2(902,598))
			continue
		if g.state=="dialogue":
			g.handle(KEY_ENTER)
			continue
		seen[g.wave] = true
		if not a.foes.is_empty():
			if a.skill_cd[2]<=0:
				g.handle(KEY_3)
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
	check(g.state=="win" and a.kills==21 and seen.size()==4,"all waves including boss cleared")
	check(g.completed==["gongfu_01"] and g.book.first_open(g.completed)==1,"next chapter unlocked by stable id")
	check(rewards==4 and g.training.available()>=5 and g.training.levels[0]==3,"training points and rank cap")
	check(g.training.claim("gongfu_01/furnace",2)==0, "first clear cannot be farmed")
	check(g.training.adjust(0,-1) and g.training.adjust(1,1),"refunding and reallocating")
	a.train(g.training.levels)
	check(a.max_hp==132 and a.hp<=132,"health scales with training")
	var progress = load("res://progress.gd").new()
	var tmp := "user://qa_%d.cfg" % Time.get_ticks_usec()
	g.training.can_save=true
	g.training.write(tmp)
	g.training.can_save=false
	progress.read_save(tmp)
	DirAccess.remove_absolute(tmp)
	check(progress.levels==g.training.levels and progress.completed==g.completed and progress.available()==g.training.available(),"progress persisted and restored")
	if g.state=="win":
		g.handle(KEY_ENTER)
		check(g.chapter==1 and g.state=="dialogue" and g.event.text=="OK","next chapter entered")
		g.handle(KEY_ENTER)
		g.handle(KEY_ENTER)
		check(g.state=="win" and g.completed.size()==2,"dialogue-only chapter ends")
		g.handle(KEY_ENTER)
		check(g.state=="title","return to title")
	print("RESULT ",passed," passed / ",failures," failed")
	quit(int(failures>0))
