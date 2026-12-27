extends SceneTree
var g

func _initialize() -> void:
	call_deferred("capture")

func shot(name: String) -> void:
	await process_frame
	await process_frame
	await RenderingServer.frame_post_draw
	var image := root.get_texture().get_image()
	print(name," ",image.get_size()," ",image.save_png(ProjectSettings.globalize_path("res://build/v1_preview/"+name+".png")))

func jump_scene(ch_id: String, target_place: String) -> void:
	for i in g.book.chapters.size():
		if g.book.chapters[i].id == ch_id:
			g.chapter = i
			g.start()
			for _k in 200:
				if g.place == target_place and g.state == "dialogue":
					g.typed = 999
					g.scene_time = 1.0
					return
				g.advance()
			return

func capture() -> void:
	DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path("res://build/v1_preview"))
	g = load("res://main.tscn").instantiate()
	g.test_run = true
	root.add_child(g)
	g.set_physics_process(false)
	g.set_process_input(false)
	g.clock = 2.35
	await shot("v1_title")
	g.show_chapters()
	await shot("v1_chapters")
	g.overlay = ""
	g.chapter = 0
	g.start()
	g.scene_time = 0.85
	g.typed = 999
	await shot("v1_ruins")
	g.skip_scene()
	var a = g.arena
	a.effects.clear()
	a.foes[1].p = Vector2(355,195)
	a.foes[1].wind = 0.32
	a.foes[1].aim = a.player
	a.foes[1].mode = "fan"
	a.attack(false)
	for _i in 7: a.tick(0.016,Vector2.ZERO,false)
	await shot("v1_fight")
	g.mobile = true
	await shot("v1_mobile")
	g.mobile = false
	await jump_scene("twins_01","dragonbridge")
	await shot("v1_dragonbridge")
	await jump_scene("twins_02","safehouse")
	await shot("v1_safehouse")
	await jump_scene("tide_12","cell")
	await shot("v1_cell")
	await jump_scene("tide_15","heli")
	await shot("v1_heli")
	await jump_scene("tide_21","lab")
	await shot("v1_lab")
	# Capture final boss battle with leader bar
	for i in g.book.chapters.size():
		if g.book.chapters[i].id == "tide_20":
			g.chapter = i
			g.start()
			for _k in 120:
				if g.state == "fight": break
				g.advance()
			break
	a = g.arena
	a.attack(true)
	for _i in 12: a.tick(0.016,Vector2(1,0),false)
	await shot("v1_boss")
	quit()
