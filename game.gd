extends Node
const Story = preload("res://story/book.gd")
const Combat = preload("res://combat.gd")
const Progress = preload("res://progress.gd")
var training := Progress.new()
var choice := 0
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
const TOUCH_ATTACK := Vector2(1174,625)
const TOUCH_SKILL := Vector2(1031,642)
const TOUCH_DODGE := Vector2(900,642)
const TOUCH_SWAP := Vector2(767,642)
const TOUCH_PAUSE := Vector2(1212,148)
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

func start() -> void:
	arena = Combat.new()
	arena.train(training.levels)
	arena.sound.connect(sfx)
	overlay = ""
	cursor = -1
	place = "mill"
	caption = book.chapters[chapter].title
	reward = 0
	wave = 0
	wave_count = book.chapters[chapter].events.filter(func(e):return e.type == "battle").size()
	advance()

func advance() -> void:
	reset_fingers()
	var events: Array = book.chapters[chapter].events
	while cursor+1 < events.size():
		cursor += 1
		event = events[cursor]
		match event.type:
			"scene":
				place = event.place
				caption = event.caption
				scene_time = 0.0
			"say":
				state = "dialogue"
				typed = 0
				page = 0
				pages = $HUD.paginate(event.text)
				return
			"battle":
				state = "fight"
				wave += 1
				checkpoint = {"hp":arena.hp,"kills":arena.kills,"perfects":arena.perfects,"active":arena.active,"max":arena.max_hp}
				arena.begin_wave(event.spawns)
				return
			"heal":
				arena.hp = mini(arena.max_hp,arena.hp+int(event.amount))
	state = "win"
	var id: String = book.chapters[chapter].id
	if not id in completed:
		completed.append(id)
		training.write()
	sfx("parry",1.0)

func retry_wave() -> void:
	reset_fingers()
	overlay = ""
	arena = Combat.new()
	arena.train(training.levels)
	arena.sound.connect(sfx)
	arena.hp = maxi(roundi(float(checkpoint.hp)*arena.max_hp/checkpoint.max),arena.max_hp/2)
	arena.kills = checkpoint.kills
	arena.perfects = checkpoint.perfects
	arena.active = checkpoint.active
	arena.begin_wave(event.spawns)
	state = "fight"

func direction() -> Vector2:
	if stick_id >= 0:
		return stick
	var x := int(Input.is_key_pressed(KEY_D) or Input.is_key_pressed(KEY_RIGHT))-int(Input.is_key_pressed(KEY_A) or Input.is_key_pressed(KEY_LEFT))
	var y := int(Input.is_key_pressed(KEY_S) or Input.is_key_pressed(KEY_DOWN))-int(Input.is_key_pressed(KEY_W) or Input.is_key_pressed(KEY_UP))
	return Vector2(x,y).normalized()

func _physics_process(dt: float) -> void:
	if not overlay.is_empty():
		return
	clock += dt
	scene_time += dt
	if state == "dialogue":
		typed = minf(pages[page].length(),typed+dt*33)
	if state != "fight":
		return
	var pressed := not test_run and (strike_id>=0 or Input.is_key_pressed(KEY_J) or Input.is_mouse_button_pressed(MOUSE_BUTTON_LEFT))
	var done := arena.tick(dt,Vector2.ZERO if test_run else direction(),pressed)
	if arena.hp <= 0:
		reset_fingers()
		state = "lost"
	elif done:
		var tag: String = book.chapters[chapter].id + "/" + event.id
		reward = training.claim(tag,2)
		if arena.perfects > checkpoint.perfects:
			reward += training.claim(tag+"/perfect",1)
		if reward > 0:
			open_training("reward")
		else:
			advance()

func home() -> void:
	reset_fingers()
	overlay = ""
	state = "title"
	place = "mill"
	arena = Combat.new()
	arena.train(training.levels)
	arena.sound.connect(sfx)
	chapter = book.first_open(completed)

func confirm() -> void:
	sfx("hit",1.85)
	match state:
		"title": start()
		"dialogue":
			if typed < pages[page].length():
				typed = pages[page].length()
			elif page+1 < pages.size():
				page += 1
				typed = 0
			else:
				advance()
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
				training_note = "没有可退还的点数" if delta<0 else ("该项已满" if training.levels[choice]==3 else "可用点数不足")
		KEY_ESCAPE,KEY_G,KEY_SPACE:
			overlay = ""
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
	if not overlay.is_empty():
		if key == KEY_T:
			home()
		elif key in [KEY_ESCAPE,KEY_H,KEY_ENTER,KEY_P,KEY_SPACE]:
			overlay = ""
		elif key == KEY_R and state == "fight":
			retry_wave()
		return
	if key == KEY_H:
		overlay = "help"
		return
	if key in [KEY_ESCAPE,KEY_P]:
		if state in ["fight","dialogue"]:
			overlay = "pause"
		elif state in ["lost","win"]:
			home()
		return
	if state == "title" and key in [KEY_LEFT,KEY_RIGHT]:
		chapter = wrapi(chapter+(1 if key==KEY_RIGHT else -1),0,book.first_open(completed)+1)
		return
	if state != "fight":
		if key in [KEY_ENTER,KEY_KP_ENTER,KEY_SPACE,KEY_J,KEY_F]:
			confirm()
		return
	match key:
		KEY_Q,KEY_TAB: arena.change((arena.active+1)%3)
		KEY_1,KEY_2,KEY_3: arena.change(key-KEY_1)
		KEY_U,KEY_K: arena.attack(true)
		KEY_SPACE,KEY_SHIFT: arena.dodge(direction())
		KEY_J: arena.attack(false)

func reset_fingers() -> void:
	stick_id = -1
	strike_id = -1
	stick = Vector2.ZERO
	stick_center = Vector2(141,600)

func touch_press(index: int, p: Vector2) -> void:
	mobile = true
	if overlay == "training":
		$HUD.click_training(p)
		return
	if not overlay.is_empty():
		if Rect2(692,514,302,104).has_point(p):
			home()
		elif Rect2(506,514,186,104).has_point(p) and state == "fight":
			retry_wave()
		else:
			overlay = ""
		return
	if state=="title":
		if $HUD.training_box.has_point(p):
			handle(KEY_G)
		elif $HUD.help_box.has_point(p):
			handle(KEY_H)
		elif Rect2(64,437,364,86).has_point(p):
			confirm()
		elif p.y>333 and p.y<435:
			handle(KEY_LEFT if p.x<173 else KEY_RIGHT)
		return
	if state in ["win","lost"]:
		if p.y>473:
			home()
		else:
			confirm()
		return
	if TOUCH_PAUSE.distance_to(p)<48 or (state=="dialogue" and p.x>1080 and p.y<98):
		handle(KEY_ESCAPE)
		reset_fingers()
		return
	if state=="dialogue":
		confirm()
		return
	if state!="fight":
		return
	if TOUCH_ATTACK.distance_to(p)<82:
		strike_id = index
		arena.attack(false)
	elif TOUCH_DODGE.distance_to(p)<66:
		arena.dodge(direction())
	elif TOUCH_SKILL.distance_to(p)<66:
		arena.attack(true)
	elif TOUCH_SWAP.distance_to(p)<65:
		handle(KEY_Q)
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
	if ev is InputEventMouseButton and ev.pressed:
		if ev.button_index == MOUSE_BUTTON_LEFT:
			if overlay == "training":
				$HUD.click_training(ev.position)
			elif state == "title" and overlay.is_empty():
				if $HUD.training_box.has_point(ev.position):
					handle(KEY_G)
				elif $HUD.help_box.has_point(ev.position):
					handle(KEY_H)
				elif Rect2(88,453,308,62).has_point(ev.position):
					confirm()
			elif state == "fight" and overlay.is_empty():
				arena.attack(false)
			else:
				handle(KEY_ENTER)
		if ev.button_index == MOUSE_BUTTON_RIGHT:
			handle(KEY_U)

func _notification(what: int) -> void:
	if what==NOTIFICATION_WM_GO_BACK_REQUEST:
		if state=="title" and overlay.is_empty():
			get_tree().quit()
		else:
			handle(KEY_ESCAPE)
	if what in [NOTIFICATION_APPLICATION_FOCUS_OUT,NOTIFICATION_APPLICATION_PAUSED] and not test_run:
		reset_fingers()
		if state=="fight" and overlay.is_empty():
			overlay = "pause"
