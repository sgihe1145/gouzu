extends SceneTree
var g
func _initialize() -> void:
	call_deferred("capture")

func shot(name: String) -> void:
	await process_frame
	await process_frame
	await RenderingServer.frame_post_draw
	var image := root.get_texture().get_image()
	print(name," ",image.get_size()," ",image.save_png(ProjectSettings.globalize_path("res://build/"+name+".png")))

func capture() -> void:
	DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path("res://build"))
	g = load("res://main.tscn").instantiate()
	g.test_run = true
	root.add_child(g)
	g.set_physics_process(false)
	g.set_process_input(false)
	g.clock = 2.35
	print("Initial state ",g.state)
	await shot("title")
	print("After capture ",g.state)
	g.start()
	g.scene_time = 0.85
	g.typed = 100
	await shot("ruins")
	for i in 55:
		if g.state=="fight": break
		g.advance()
		g.typed = 100
		g.scene_time = 1.0
		if g.place=="club" and g.event.speaker=="才盛杰":
			await shot("club")
	var a = g.arena
	a.effects.clear()
	a.foes[1].p = Vector2(355,195)
	a.foes[1].wind = 0.32
	a.foes[1].aim = a.player
	a.foes[1].mode = "fan"
	a.attack(false)
	for i in 7: a.tick(0.016,Vector2.ZERO,false)
	await shot("fight")
	g.training.claim("test",3)
	g.reward = 3
	g.open_training("reward")
	g.train_input(KEY_RIGHT)
	await shot("training")
	g.overlay=""
	for i in 24:
		if g.wave == 4: break
		g.advance()
		g.typed = 100
		g.scene_time = 0.8
		if g.place=="judgement":
			await shot("judgement")
	a.effects.clear()
	a.change(2)
	a.foes[0].mode = "tide"
	a.foes[0].aim = a.player
	a.enemy_act(a.foes[0])
	a.attack(true)
	for i in 37:
		a.tick(0.016,Vector2(1,0),false)
	await shot("boss")
	g.mobile=true
	await shot("mobile")
	g.overlay="help"
	await shot("help")
	quit()
