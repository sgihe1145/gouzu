extends Node
const Story = preload("res://story/book.gd")
const Combat = preload("res://combat.gd")
const Progress = preload("res://progress.gd")
var training := Progress.new()
var choice := 0
var menu := 1
var pause_item := 0
var screen_keys := true
const Actors = preload("res://story/actors.gd")
const PAGE_SIZE := 7
var resume_index := -1
var auto_read := false
var auto_wait := 0.0
var log_rows := []
var log_page := 0
var scene_cursor := 0
var cast := []
var effect := ""
var reward_time := 0.0
var reviewing := false
var dialogue_total := 0
var dialogue_at := 0
var volume_offset := 0
var archive_notice := ""
var line_no := 0
var line_total := 0
var place := "mill"
var caption := ""
var scene_time := 0.0
var reward := 0
var training_note := ""
var return_to := ""
var completed: Array:
	get: return training.completed
var book := Story.new()
var arena := Combat.new()
var chapter := 0
var cursor := -1
var wave := 0
var wave_count := 0
var checkpoint := {}
var state := "title"
var overlay := ""
var mobile := OS.has_feature("mobile") or "--touch-ui" in OS.get_cmdline_user_args()
var stick_id := -1
var strike_id := -1
var stick_center := Vector2(141,600)
var stick := Vector2.ZERO
const TOUCH_ATTACK := Vector2(1168,605)
const TOUCH_SKILL := Vector2(1031,645)
const TOUCH_LINK := Vector2(1070,516)
const TOUCH_BURST := Vector2(1173,433)
const TOUCH_DODGE := Vector2(895,645)
const TOUCH_SWAP := Vector2(1142,49)
const TOUCH_PAUSE := Vector2(1233,49)
var clock := 0.0
var typed := 0.0
var muted := false
var test_run := false
var voices: Array[AudioStreamPlayer] = []
var clips := {}
var audio_slot := 0
var event := {}
var pages: Array = []
var page := 0

func _ready() -> void:
	var extra := OS.get_executable_path().get_base_dir().path_join("chapters") if not OS.has_feature("editor") else ""
	book.read_folder("res://story/chapters", extra)
	if not book.errors.is_empty():
		state = "error"
		return
	training.can_save = not test_run
	if not test_run:
		training.read_save()
	arena.train(training.levels)
	chapter = book.first_open(completed)
	sync_title()
	for key in ["wind","swing","parry","hit"]:
		var path: String = "res://audio/" + key + ".wav"
		if ResourceLoader.exists(path):
			clips[key] = load(path)
	for i in 8:
		var speaker := AudioStreamPlayer.new()
		add_child(speaker)
		voices.append(speaker)
	arena.sound.connect(sfx)

func sfx(key: String, pitch: float) -> void:
	if muted or test_run or not clips.has(key):
		return
	var voice := voices[audio_slot]
	audio_slot = (audio_slot+1)%voices.size()
	voice.stream = clips[key]
	voice.pitch_scale = pitch
	voice.volume_db = -13 if key != "wind" else -16
	voice.play()

func sync_title() -> void:
	resume_index = -1
	var frontier := book.first_open(completed)
	for i in range(frontier+1):
		var ch:Dictionary = book.chapters[i]
		if ch.id!=training.resume_chapter: continue
		if training.resume_battle!="":
			if ch.events.any(func(ev):return ev.type=="battle" and ev.id==training.resume_battle):
				resume_index = i
		elif training.resume_event>=0 and training.resume_event<ch.events.size():
			resume_index = i
	# A victory opens the next chapter even before the first line has been displayed.
	if resume_index<0 and frontier>0 and training.resume_chapter=="" and not book.chapters[frontier].id in completed:
		resume_index = frontier
	menu = 0 if resume_index>=0 else 1

func show_chapters() -> void:
	overlay = "chapters"
	archive_notice = ""
	chapter = resume_index if resume_index>=0 else book.first_open(completed)
	keep_tab_visible()

func keep_tab_visible() -> void:
	var vi:int = book.chapters[chapter].volume_index
	volume_offset = clampi(volume_offset,maxi(0,vi-3),vi)

func select_volume(vi:int) -> void:
	vi=wrapi(vi,0,book.volumes.size())
	var v:Dictionary = book.volumes[vi]
	chapter = clampi(book.first_open(completed),int(v.start),int(v.start+v.count-1))
	if book.chapters[chapter].id in completed: chapter=int(v.start)
	keep_tab_visible()
	archive_notice = ""

func chapter_page() -> int:
	return int((chapter-book.volume(chapter).start)/PAGE_SIZE)

func turn_page(step:int) -> void:
	var v:=book.volume(chapter)
	var n:=chapter_page()+step
	if n<0 or n*PAGE_SIZE>=v.count:
		select_volume(int(book.chapters[chapter].volume_index)+step)
		v=book.volume(chapter)
		chapter=int(v.start+(v.count-1 if step<0 else 0))
	else:
		chapter=int(v.start)+n*PAGE_SIZE
	archive_notice = ""

func open_chapter(index:int) -> void:
	if index<0 or index>=book.chapters.size(): return
	chapter=index
	keep_tab_visible()
	if chapter>book.first_open(completed):
		archive_notice = "请先完成「%s」"%book.chapters[book.first_open(completed)].title
		return
	start()

func menu_action() -> void:
	match menu:
		0:
			if resume_index>=0:
				chapter = resume_index
				start(training.resume_battle,training.resume_event,true)
		1:
			chapter = 0
			start()
		2: show_chapters()
		3: open_training("manual")
		4: overlay = "help"
		5: get_tree().quit()

func pause_action() -> void:
	match pause_item:
		0: overlay = ""
		1:
			if state=="fight":
				retry_wave()
			else:
				start()
		2: open_training("pause")
		3:
			if mobile: overlay = "help"
			else: screen_keys = not screen_keys
		4: home()

func new_arena() -> void:
	arena = Combat.new()
	arena.train(training.levels)
	arena.sound.connect(sfx)

func set_scene(ev:Dictionary) -> void:
	place = ev.place
	caption = ev.caption
	cast = ev.get("cast",[])
	effect = ev.get("effect","")
	scene_time = 0.0
	scene_cursor = cursor

func start(resume_id := "", resume_at := -1, restoring := false) -> void:
	reset_fingers()
	new_arena()
	overlay = ""
	cursor = -1
	place = "mill"
	cast=[]
	effect=""
	scene_cursor=0
	var ch:Dictionary=book.chapters[chapter]
	caption = ch.title
	reviewing = ch.id in completed and not restoring
	reward = 0
	reward_time = 0
	wave = 0
	auto_wait = 0.0
	dialogue_at=0
	var events:Array = ch.events
	dialogue_total=events.filter(func(e):return e.type=="say").size()
	wave_count=events.filter(func(e):return e.type=="battle").size()
	if not resume_id.is_empty():
		resume_at=0
		for i in events.size():
			if events[i].type=="battle" and events[i].id==resume_id:
				resume_at=i
				break
	if resume_at>0 and resume_at<events.size():
		for i in resume_at:
			cursor=i
			var ev:Dictionary=events[i]
			if ev.type=="scene": set_scene(ev)
			if ev.type=="battle":
				wave+=1
				arena.set_squad(ev,chapter+1)
			if ev.type=="say": dialogue_at+=1
	if restoring:
		var snap:=training.resume_stats
		arena.kills=snap.get("kills",0)
		arena.perfects=snap.get("perfects",0)
		var prevmax:int=maxi(1,int(snap.get("max",arena.max_hp)))
		var prevhp:int=mini(prevmax,int(snap.get("hp",prevmax)))
		arena.hp=clampi(roundi(float(prevhp)*arena.max_hp/prevmax),1,arena.max_hp)
	var old_page:=training.resume_page
	advance()
	if restoring and state=="dialogue" and old_page>0:
		page=mini(old_page,pages.size()-1)
		bookmark()

func bookmark() -> void:
	if reviewing: return
	training.resume_chapter=book.chapters[chapter].id
	training.resume_battle=event.id if state=="fight" else ""
	training.resume_event=cursor
	training.resume_page=page if state=="dialogue" else 0
	training.resume_stats={"hp":arena.hp,"max":arena.max_hp,"kills":arena.kills,"perfects":arena.perfects}
	training.write()

func advance() -> void:
	reset_fingers()
	auto_wait=0
	var events:Array = book.chapters[chapter].events
	while cursor+1<events.size():
		cursor+=1
		event=events[cursor]
		match event.type:
			"scene":
				set_scene(event)
			"say":
				state="dialogue"
				typed=0
				page=0
				dialogue_at+=1
				pages=$HUD.paginate(event.text)
				line_no=1
				line_total=1
				for step in [-1,1]:
					var pos:int=cursor+step
					while pos>=0 and pos<events.size() and events[pos].type=="say":
						line_total+=1
						if step<0: line_no+=1
						pos+=step
				bookmark()
				return
			"battle":
				state="fight"
				auto_read=false
				reward_time=0
				wave+=1
				arena.set_squad(event,chapter+1)
				checkpoint={"hp":arena.hp,"kills":arena.kills,"perfects":arena.perfects,"max":arena.max_hp}
				arena.begin_wave(event.spawns)
				bookmark()
				return
			"heal":
				arena.hp=mini(arena.max_hp,arena.hp+int(event.amount))
	state="win"
	var id:String=book.chapters[chapter].id
	if not id in completed: completed.append(id)
	if not reviewing:
		training.resume_chapter=""
		training.resume_battle=""
		training.resume_event=-1
		training.resume_page=0
		training.resume_stats={}
	training.write()
	sfx("parry",1.0)

func skip_scene() -> void:
	# Advance to the next location or encounter, never across combat.
	var events:Array=book.chapters[chapter].events
	while cursor+1<events.size() and events[cursor+1].type=="say":
		cursor+=1
		dialogue_at+=1
	auto_read=false
	advance()

func open_history() -> void:
	log_rows.clear()
	for i in range(cursor+1):
		var ev:Dictionary=book.chapters[chapter].events[i]
		if ev.type=="say": log_rows.append(ev)
	log_page=0
	overlay="history"

func history_turn(delta:int) -> void:
	log_page=clampi(log_page+delta,0,maxi(0,int((log_rows.size()-1)/4)))

func next_page() -> void:
	auto_wait=0.0
	if page+1<pages.size():
		page+=1
		typed=0
		bookmark()
	else:
		advance()

func retry_wave() -> void:
	reset_fingers()
	overlay=""
	new_arena()
	arena.hp=maxi(roundi(float(checkpoint.hp)*arena.max_hp/checkpoint.max),arena.max_hp/2)
	arena.kills=checkpoint.kills
	arena.perfects=checkpoint.perfects
	arena.set_squad(event,chapter+1)
	arena.begin_wave(event.spawns)
	state="fight"
	bookmark()

func direction() -> Vector2:
	if stick_id != -1:
		return stick
	var x := int(Input.is_key_pressed(KEY_D) or Input.is_key_pressed(KEY_RIGHT))-int(Input.is_key_pressed(KEY_A) or Input.is_key_pressed(KEY_LEFT))
	var y := int(Input.is_key_pressed(KEY_S) or Input.is_key_pressed(KEY_DOWN))-int(Input.is_key_pressed(KEY_W) or Input.is_key_pressed(KEY_UP))
	return Vector2(x,y).normalized()

func _physics_process(dt: float) -> void:
	if not overlay.is_empty():
		return
	clock += dt
	scene_time += dt
	reward_time=maxf(0.0,reward_time-dt)
	if state=="dialogue":
		typed=minf(pages[page].length(),typed+dt*33)
		if auto_read and typed>=pages[page].length():
			auto_wait+=dt
			if auto_wait>=0.96+pages[page].length()*0.064:
				next_page()
		return
	if state=="win" and auto_read and chapter+1<book.chapters.size():
		auto_wait+=dt
		if auto_wait>3.2: confirm()
		return
	if state != "fight":
		return
	var pressed := not test_run and (strike_id!=-1 or Input.is_key_pressed(KEY_J))
	var done := arena.tick(dt,Vector2.ZERO if test_run else direction(),pressed)
	if arena.hp <= 0:
		reset_fingers()
		state = "lost"
	elif done:
		var tag: String = book.chapters[chapter].id + "/" + event.id
		reward = training.claim(tag,2)
		if arena.perfects > checkpoint.perfects:
			reward += training.claim(tag+"/perfect",1)
		# Keep the dialogue flowing. Only introduce the training menu on the first victory.
		if reward>0 and training.claimed.size()<=(2 if reward==3 else 1) and reward>=2:
			open_training("reward")
		else:
			reward_time=4.8 if reward>0 else 0.0
			advance()

func home() -> void:
	reset_fingers()
	overlay = ""
	state = "title"
	place = "mill"
	effect = ""
	cast = []
	auto_read=false
	reviewing=false
	new_arena()
	chapter = book.first_open(completed)
	sync_title()

func confirm() -> void:
	sfx("hit",1.85)
	match state:
		"title": menu_action()
		"dialogue":
			if typed < pages[page].length():
				typed = pages[page].length()
			else:
				next_page()
		"lost": retry_wave()
		"win":
			if chapter+1 < book.chapters.size():
				chapter += 1
				start()
			else:
				home()

func open_training(mode: String) -> void:
	reset_fingers()
	overlay = "training"
	return_to = mode
	training_note = ""

func train_input(key: int) -> void:
	match key:
		KEY_UP,KEY_W: choice = (choice+5)%6
		KEY_DOWN,KEY_S: choice = (choice+1)%6
		KEY_ENTER,KEY_KP_ENTER,KEY_RIGHT,KEY_D,KEY_LEFT,KEY_A,KEY_BACKSPACE:
			var delta := -1 if key in [KEY_LEFT,KEY_A,KEY_BACKSPACE] else 1
			if training.adjust(choice,delta):
				arena.train(training.levels)
				training_note = "已分配" if delta>0 else "已退还"
				sfx("hit",1.55)
			else:
				training_note = "没有可退还的点数" if delta<0 else ("该项已满" if training.levels[choice]==training.PRICES.size() else "可用点数不足")
		KEY_ESCAPE,KEY_G,KEY_SPACE:
			overlay = ""
			if return_to=="pause": overlay = "pause"
			if return_to=="reward":
				advance()
			return_to = ""

func handle(key: int) -> void:
	if key == KEY_F11:
		var mode := DisplayServer.window_get_mode()
		DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_WINDOWED if mode == DisplayServer.WINDOW_MODE_FULLSCREEN else DisplayServer.WINDOW_MODE_FULLSCREEN)
		return
	if key == KEY_M:
		muted = not muted
		for v in voices:
			v.stop()
		return
	if state == "error":
		return
	if overlay=="training":
		train_input(key)
		return
	if key == KEY_G and overlay.is_empty():
		open_training("manual")
		return
	if overlay=="history":
		match key:
			KEY_ESCAPE,KEY_H,KEY_ENTER,KEY_KP_ENTER,KEY_SPACE: overlay=""
			KEY_LEFT,KEY_UP,KEY_PAGEUP,KEY_W: history_turn(1)
			KEY_RIGHT,KEY_DOWN,KEY_PAGEDOWN,KEY_S: history_turn(-1)
		return
	if overlay=="chapters":
		archive_notice=""
		match key:
			KEY_UP,KEY_W,KEY_DOWN,KEY_S:
				chapter=wrapi(chapter+(-1 if key in [KEY_UP,KEY_W] else 1),0,book.chapters.size())
				keep_tab_visible()
			KEY_LEFT,KEY_A: select_volume(int(book.chapters[chapter].volume_index)-1)
			KEY_RIGHT,KEY_D: select_volume(int(book.chapters[chapter].volume_index)+1)
			KEY_PAGEUP: turn_page(-1)
			KEY_PAGEDOWN: turn_page(1)
			KEY_ENTER,KEY_KP_ENTER,KEY_SPACE: open_chapter(chapter)
			KEY_ESCAPE: overlay=""
		return
	if key==KEY_B and not mobile:
		screen_keys = not screen_keys
		return
	if not overlay.is_empty():
		if key == KEY_T:
			home()
		elif key in [KEY_ESCAPE,KEY_H,KEY_P] or overlay=="help":
			overlay = ""
		elif key == KEY_R and state == "fight":
			retry_wave()
		elif key in [KEY_UP,KEY_W,KEY_DOWN,KEY_S]:
			pause_item = wrapi(pause_item+(-1 if key in [KEY_UP,KEY_W] else 1),0,5)
		elif key in [KEY_ENTER,KEY_KP_ENTER,KEY_SPACE]:
			pause_action()
		return
	if state=="title" and key in [KEY_UP,KEY_W,KEY_DOWN,KEY_S]:
		menu = wrapi(menu+(-1 if key in [KEY_UP,KEY_W] else 1),0 if resume_index>=0 else 1,6)
		return
	if state=="dialogue":
		if key==KEY_H:
			open_history()
			return
		if key==KEY_V:
			auto_read=not auto_read
			auto_wait=0
			return
		if key==KEY_TAB:
			skip_scene()
			return
	if key == KEY_H:
		reset_fingers()
		overlay = "help"
		return
	if key in [KEY_ESCAPE,KEY_P]:
		if state in ["fight","dialogue"]:
			reset_fingers()
			pause_item = 0
			overlay = "pause"
		elif state in ["lost","win"]:
			home()
		return
	if state == "title" and key in [KEY_LEFT,KEY_RIGHT]:
		show_chapters()
		return
	if state != "fight":
		if key in [KEY_ENTER,KEY_KP_ENTER,KEY_SPACE,KEY_J,KEY_F]:
			confirm()
		return
	match key:
		KEY_Q,KEY_TAB: arena.change((arena.active+1)%arena.heroes.size())
		KEY_1,KEY_2,KEY_3: arena.change(key-KEY_1)
		KEY_U,KEY_K: arena.attack(true)
		KEY_I: arena.link()
		KEY_O: arena.ultimate()
		KEY_SPACE,KEY_SHIFT: arena.dodge(direction())
		KEY_J: arena.attack(false)

func reset_fingers() -> void:
	stick_id = -1
	strike_id = -1
	stick = Vector2.ZERO
	stick_center = Vector2(141,600)

func touch_press(index: int, p: Vector2) -> void:
	if index>=0:
		mobile = true
		screen_keys = true
	if overlay=="training":
		$HUD.click_training(p)
		return
	if overlay=="history":
		if Rect2(243,577,232,79).has_point(p):
			history_turn(1)
		elif Rect2(802,577,232,79).has_point(p):
			history_turn(-1)
		elif p.y<131 or p.y>566 or p.x<143 or p.x>1137:
			overlay=""
		return
	if overlay=="chapters":
		$HUD.click_chapters(p)
		return
	if overlay=="pause":
		var idx:int = $HUD.pause_at(p)
		if idx>=0:
			pause_item = idx
			pause_action()
		return
	if overlay=="help":
		overlay = ""
		return
	if state=="title":
		var idx:int = $HUD.menu_at(p)
		if idx>=0:
			menu = idx
			menu_action()
		return
	if state in ["win","lost"]:
		if p.y>500:
			home()
		elif p.y>330 or state=="win":
			confirm()
		return
	if state=="dialogue":
		if p.y<100 and p.x>=698:
			if p.x>=1117: handle(KEY_ESCAPE)
			elif p.x>=977: handle(KEY_TAB)
			elif p.x>=838: handle(KEY_V)
			else: handle(KEY_H)
		elif p.y>648 and p.x<510 and reward_time>0:
			open_training("manual")
		else:
			confirm()
		return
	if TOUCH_PAUSE.distance_to(p)<48:
		handle(KEY_ESCAPE)
		reset_fingers()
		return
	if state!="fight":
		return
	if TOUCH_SWAP.distance_to(p)<46:
		handle(KEY_Q)
	elif screen_keys and TOUCH_DODGE.distance_to(p)<57:
		arena.dodge(direction())
	elif screen_keys and TOUCH_SKILL.distance_to(p)<56:
		arena.attack(true)
	elif screen_keys and TOUCH_LINK.distance_to(p)<53:
		arena.link()
	elif screen_keys and TOUCH_BURST.distance_to(p)<54:
		arena.ultimate()
	elif index<0 and screen_keys and stick_center.distance_to(p)<91:
		stick_id = index
		stick = ((p-stick_center)/58.0).limit_length()
	elif index<0 or TOUCH_ATTACK.distance_to(p)<74:
		strike_id = index
		arena.attack(false)
	elif p.x<602 and p.y>238 and stick_id<0:
		stick_id = index
		stick_center = p.clamp(Vector2(88,328),Vector2(510,633))
		stick = ((p-stick_center)/58.0).limit_length()

func touch_release(index: int) -> void:
	if index==stick_id:
		stick_id = -1
		stick = Vector2.ZERO
		stick_center = Vector2(141,600)
	if index==strike_id:
		strike_id = -1

func _input(ev: InputEvent) -> void:
	if ev is InputEventScreenTouch:
		if ev.pressed:
			touch_press(ev.index,ev.position)
		else:
			touch_release(ev.index)
		return
	if ev is InputEventScreenDrag and ev.index==stick_id:
		stick = ((ev.position-stick_center)/58.0).limit_length()
		if stick.length()<0.13:
			stick = Vector2.ZERO
		return
	if ev is InputEventKey and ev.pressed and not ev.echo:
		handle(ev.keycode)
	if ev is InputEventMouseMotion:
		if stick_id==-2:
			stick = ((ev.position-stick_center)/58.0).limit_length()
		if state=="title" and overlay.is_empty():
			var m:int = $HUD.menu_at(ev.position)
			if m>=0: menu = m
		if overlay=="pause":
			var row:int = $HUD.pause_at(ev.position)
			if row>=0: pause_item = row
	if ev is InputEventMouseButton:
		if ev.pressed and ev.button_index in [MOUSE_BUTTON_WHEEL_UP,MOUSE_BUTTON_WHEEL_DOWN]:
			var delta := -1 if ev.button_index==MOUSE_BUTTON_WHEEL_UP else 1
			if overlay=="history": history_turn(-delta)
			elif overlay=="chapters": turn_page(delta)
			elif overlay=="" and state=="dialogue" and delta<0: open_history()
			return
		if ev.button_index == MOUSE_BUTTON_LEFT:
			if ev.pressed: touch_press(-2,ev.position)
			else: touch_release(-2)
		elif ev.button_index == MOUSE_BUTTON_RIGHT and ev.pressed:
			handle(KEY_U)

func _notification(what: int) -> void:
	if what==NOTIFICATION_WM_GO_BACK_REQUEST:
		if state=="title" and overlay.is_empty():
			get_tree().quit()
		else:
			handle(KEY_ESCAPE)
	if what in [NOTIFICATION_APPLICATION_FOCUS_OUT,NOTIFICATION_APPLICATION_PAUSED] and not test_run:
		reset_fingers()
		auto_read=false
		if state=="fight" and overlay.is_empty():
			pause_item = 0
			overlay = "pause"
