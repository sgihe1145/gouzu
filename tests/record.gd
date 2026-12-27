extends SceneTree
# Record a real run using scripted keys and an isolated, in-memory save.
func _initialize() -> void:
	call_deferred("run")

func run() -> void:
	var game = load("res://main.tscn").instantiate()
	game.test_run = true
	root.add_child(game)
	game.set_process_input(false)
	game.set_physics_process(false)
	await process_frame
	await process_frame
	for frame in 26*24:
		if frame in [60,122,191,252,313]:
			game.handle(KEY_ENTER)
		if frame==314:
			print("Battle ",game.state," ",game.wave)
		if game.state=="fight" and game.overlay=="":
			if frame==353: game.handle(KEY_U)
			if frame==390: game.handle(KEY_I)
			if frame==438: game.handle(KEY_O)
			if frame==478: game.handle(KEY_Q)
			if frame==519: game.handle(KEY_SPACE)
			if frame==533: game.handle(KEY_U)
			if frame>332 and frame%9==0: game.handle(KEY_J)
			if frame==553: game.handle(KEY_ESCAPE)
		if frame==594 and game.overlay=="pause": game.handle(KEY_ESCAPE)
		for step in (2 if frame%2==0 else 3):
			game._physics_process(1.0/60)
		if frame%24==0: print(frame/24," ",game.state," ",game.overlay," ",game.arena.kills," ",game.arena.hp)
		await process_frame
	quit()
