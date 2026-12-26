extends RefCounted
## Positions are in 640 x 360 world units. Animation and simulation share one clock.
signal sound(cue: String, pitch: float)
const Book = preload("res://story/book.gd")
const HEROES = [
	{"name":"才盛杰","role":"爪子刀","skill":"刹那","color":"69f4b6","cooldown":3.4},
	{"name":"李鹏宇","role":"炼金篮球","skill":"审判","color":"c7a2ff","cooldown":4.3},
	{"name":"曲以达","role":"双刀","skill":"镰鼬","color":"77dafa","cooldown":4.6}
]
const STATS = {
	"guard":[66,43.0,12], "sniper":[71,26.0,11],
	"shade":[92,52.0,14], "turret":[310,0.0,16]
}
const LIMITS = Rect2(36, 131, 568, 163)
const MAX_HP := 120
var ranks := [0,0,0,0,0,0]
var max_hp := MAX_HP
var hp := MAX_HP

func train(values: Array) -> void:
	ranks = values.duplicate()
	var next_max: int = MAX_HP+12*ranks[1]
	hp = roundi(float(hp)*next_max/max_hp)
	max_hp = next_max

var player := Vector2(320,216)
var forward := Vector2.RIGHT
var active := 0
var walking := false
var attack_cd := 0.0
var swing := 0.0
var attack_step := 0
var skill_cd := [0.0,0.0,0.0]
var dodge_cd := 0.0
var dash := 0.0
var dash_vec := Vector2.RIGHT
var invuln := 0.0
var perfect_window := 0.0
var slowmo := 0.0
var shake := 0.0
var red_flash := 0.0
var hit_pause := 0.0
var time := 0.0
var kills := 0
var combo := 0
var chain := 0.0
var perfects := 0
var foes: Array = []
var shots: Array = []
var effects: Array = []
var waiting := 0.0
var skill_banner := 0.0
var skill_owner := 0

func color(id: int = -1) -> Color:
	return Color(HEROES[active if id < 0 else id].color)

func begin_wave(spawns: Array) -> void:
	foes.clear()
	shots.clear()
	effects.clear()
	waiting = 0.0
	player = Vector2(320,216)
	forward = Vector2.RIGHT
	walking = false
	slowmo = 0
	red_flash = 0
	invuln = 0.55
	dash = 0
	perfect_window = 0
	hit_pause = 0
	swing = 0
	attack_cd = 0
	dodge_cd = 0
	skill_banner = 0
	shake = 0
	for s in spawns:
		var stats = STATS[s.kind]
		var p: Vector2 = Book.ANCHORS[s.at]
		foes.append({"slot":foes.size(),"kind":s.kind,"p":p,"hp":stats[0],"max":stats[0],"speed":stats[1],
			"damage":stats[2],"cd":0.6 + foes.size() * 0.24,"wind":0.0,"total":1.0,
			"aim":p,"mode":"","turn":0,"flash":0.0,"marked":0.0,"face":signf(player.x-p.x)})
		ring(p, Color("ff9265"), 29, 0.55)

func change(id: int) -> void:
	if active == id or dash > 0:
		return
	active = id
	attack_step = 0
	ring(player, color(), 38, 0.27)
	burst(player, color(), 13)
	sound.emit("wind",1.45)

func fx(kind: String, p: Vector2, c: Color, life: float, size: float, vec := Vector2.ZERO, msg := "") -> void:
	effects.append({"type":kind,"p":p,"col":c,"t":life,"life":life,"size":size,"v":vec,"msg":msg})

func ring(p: Vector2, c: Color, size: float, duration: float) -> void:
	fx("ring",p,c,duration,size)

func burst(p: Vector2, c: Color, count: int) -> void:
	for i in count:
		fx("spark", p - Vector2(0,10), c, randf_range(0.17,0.42), randf_range(1.0,3.5),
			Vector2.RIGHT.rotated(i*TAU/count+randf()*0.5)*randf_range(38.0,127.0))

func number(p: Vector2, text: String, col: Color, large := false) -> void:
	fx("number",p-Vector2(randf_range(-5,5),32),col,0.67,26 if large else 20,Vector2(0,-32),text)

func damage_number(e: Dictionary, amount: int, heavy: bool) -> void:
	# A target owns one floating damage label, even if a basic attack follows a skill.
	for f in effects:
		if f.get("target") == e.slot:
			f.msg = str(int(f.msg)+amount)
			f.p = e.p - Vector2(0,34)
			f.size = 26
			f.col = Color("ffe29b")
			f.t = f.life
			return
	number(e.p,str(amount),Color("fff3bd") if heavy else Color.WHITE,heavy)
	effects.back()["target"] = e.slot

func closest() -> Dictionary:
	var best := INF
	var result := {}
	for e in foes:
		var d := player.distance_squared_to(e.p)
		if d < best and e.hp > 0:
			best = d
			result = e
	return result

func hit(e: Dictionary, damage: int, c: Color, heavy: bool = false) -> void:
	if e.hp <= 0:
		return
	damage = roundi(damage*(1.0+0.06*ranks[0]))
	e.hp -= damage
	e.flash = 0.12
	combo += 1
	chain = 2.25
	damage_number(e,damage,heavy)
	burst(e.p,c,10 if heavy else 5)
	if e.hp <= 0:
		kills += 1
		burst(e.p,Color("ff8757"),18)
		ring(e.p,c,27,0.35)
	if e.kind != "turret" and e.wind <= 0:
		e.p = bound(e.p + player.direction_to(e.p) * (10 if heavy else 3))
	if heavy:
		shake = maxf(shake,2.2)
		hit_pause = 0.045

func bound(p: Vector2) -> Vector2:
	return p.clamp(LIMITS.position, LIMITS.end)

func shoot(p: Vector2, velocity: Vector2, damage: int, c: Color, friendly: bool, large := false) -> void:
	shots.append({"p":p,"vel":velocity,"dmg":roundi(damage*(1.0+0.09*ranks[4])) if friendly and active==1 else damage,"col":c,"ally":friendly,"big":large,"age":0.0})

func attack(skill: bool) -> void:
	if dash > 0.0 or (skill and skill_cd[active] > 0) or (not skill and attack_cd > 0):
		return
	var e := closest()
	if not e.is_empty():
		forward = player.direction_to(e.p)
	if forward.is_zero_approx():
		forward = Vector2.RIGHT
	var c := color()
	swing = 0.2
	attack_step += 1
	if skill:
		skill_cd[active] = HEROES[active].cooldown
		skill_owner = active
		skill_banner = 0.72
		invuln = maxf(invuln,0.23)
		attack_cd = 0.25
		sound.emit("parry",0.78+active*0.15)
		match active:
			0:
				var start := player
				player = bound(player+forward*118)
				fx("beam",start,c,0.28,10,player-start)
				fx("arc",player,c,0.35,83,forward)
				for target in foes:
					var near := Geometry2D.get_closest_point_to_segment(target.p,start,player)
					if near.distance_to(target.p) < 83:
						hit(target,roundi(62*(1.0+ranks[3]*0.12)),c,true)
			1:
				for n in range(-3,4):
					shoot(player,forward.rotated(n*0.135)*310,22,c,true,true)
				ring(player,c,40,0.3)
			2:
				var center: Vector2 = player if e.is_empty() else e.p
				fx("sonar",center,c,0.83,117)
				for target in foes:
					if center.distance_to(target.p) <= 117:
						target.marked = 1.7+ranks[5]*0.35
						hit(target,53,c,true)
	else:
		attack_cd = [0.32,0.38,0.46][active]
		sound.emit("swing" if active == 0 else "wind",randf_range(1.2,1.56))
		if active == 0:
			var finisher := attack_step % 3 == 0
			var radius := 80.0 if finisher else 68.0
			fx("arc",player,c,0.21,radius,forward)
			for target in foes:
				var delta: Vector2 = target.p-player
				if delta.length() < radius + 10 and (finisher or forward.dot(delta.normalized()) >= -0.24):
					hit(target,31 if finisher else 21,c,finisher)
		else:
			shoot(player,forward*(340 if active == 1 else 238),17 if active == 1 else 23,c,true,active == 2)

func dodge(direction: Vector2) -> void:
	if dodge_cd > 0:
		return
	dodge_cd = 1.15*(1.0-ranks[2]*0.06)
	dash = 0.19
	invuln = 0.29
	perfect_window = 0.24
	dash_vec = direction.normalized() if direction.length_squared() > 0.01 else forward
	sound.emit("wind",1.1)
	ring(player,color(),30,0.28)
	# An imminent contact still counts when the dash moves out of its area.
	for e in foes:
		if e.hp > 0 and e.wind > 0 and e.wind <= perfect_window and e.mode in ["slam","claw"] and player.distance_to(e.aim) < contact_radius(e):
			perfect()
			return
	for b in shots:
		if not b.ally and Geometry2D.get_closest_point_to_segment(player,b.p,b.p+b.vel*0.18).distance_to(player) < 12:
			perfect()
			return

func perfect() -> void:
	perfect_window = 0
	perfects += 1
	slowmo = 0.5
	invuln = 0.62
	var prev := hp
	hp = mini(max_hp,hp+roundi(max_hp*0.12))
	number(player,"完美闪避" + ("  +%d" % (hp-prev) if hp > prev else ""),Color("9bffee"),true)
	sound.emit("parry",1.25)
	ring(player,Color("a0ffff"),108,0.48)
	burst(player,Color.WHITE,22)
	for e in foes:
		if player.distance_to(e.p) <= 112:
			hit(e,32,color(),true)

func hurt(amount: int) -> void:
	if perfect_window > 0:
		perfect()
		return
	if invuln > 0 or hp <= 0:
		return
	hp = maxi(0,hp-amount)
	invuln = 0.75
	red_flash = 0.32
	shake = 3.8
	combo = 0
	burst(player,Color("ff6651"),14)
	number(player,"−"+str(amount),Color("ff947e"),true)
	sound.emit("hit",0.77)

func contact_radius(e: Dictionary) -> float:
	return 53.0 if e.kind == "turret" else 33.0

func enemy_act(e: Dictionary) -> void:
	var aim: Vector2 = (e.aim-e.p).normalized()
	if aim == Vector2.ZERO:
		aim = Vector2.RIGHT
	match e.mode:
		"claw","slam":
			var radius := contact_radius(e)
			ring(e.aim,Color("ff593a"),radius,0.26)
			burst(e.aim,Color("ff874f"),15)
			if player.distance_to(e.aim) <= radius:
				hurt(e.damage)
			if e.mode == "slam":
				shake = 3.2
				sound.emit("hit",0.65)
		"fan":
			for i in range(-1,2):
				shoot(e.p,aim.rotated(i*0.24)*113,10,Color("ff795b"),false)
		"tide":
			var count := 14 if e.hp < e.max*0.5 else 10
			for i in count:
				shoot(e.p,aim.rotated(i*TAU/count)*112,14,Color("ff665e"),false,true)
			ring(e.p,Color("ff8069"),87,0.3)
	e.cd = 1.4 if e.kind == "turret" else 1.35
	e.turn += 1

func tick_enemy(e: Dictionary, dt: float) -> void:
	e.flash = maxf(0,e.flash-dt)
	e.marked = maxf(0,e.marked-dt)
	if e.marked > 0:
		dt *= 0.25
	if e.wind > 0:
		e.wind -= dt
		if e.wind <= 0:
			enemy_act(e)
		return
	var d: Vector2 = player-e.p
	var dist := d.length()
	e.face = 1 if d.x >= 0 else -1
	var boss: bool = e.kind == "turret"
	var ranged: bool = e.kind == "sniper"
	var reach := 370 if ranged else (610 if boss else 46)
	e.cd -= dt
	if e.cd <= 0 and (dist < reach or (boss and e.turn%2 == 0)):
		e.aim = player
		e.mode = "fan" if ranged else ("tide" if boss and e.turn%2 == 0 else ("fan" if boss else "claw"))
		e.total = 0.84 if boss else 0.67
		e.wind = e.total
		return
	var move := d.normalized() if dist > reach*0.65 else Vector2.ZERO
	if ranged and dist < 112:
		move = -d.normalized()
	for other in foes:
		var away: Vector2 = e.p-other.p
		if away.length() < 31:
			move += away.normalized() * 0.92
	e.p = bound(e.p + move.limit_length(1.0)*e.speed*dt)

func tick_shots(dt: float) -> void:
	for b in shots:
		b.p += b.vel*dt
		b.age += dt
		if b.ally:
			for e in foes:
				if e.hp > 0 and b.p.distance_to(e.p) < (22 if e.kind == "turret" else 14):
					hit(e,b.dmg,b.col,b.big)
					b.age = 5.0
					break
		elif player.distance_to(b.p) < 11:
			hurt(b.dmg)
			b.age = 5.0
	shots = shots.filter(func(b): return b.age < 3.2 and Rect2(10,94,620,235).has_point(b.p))

func tick(delta: float, direction: Vector2, held: bool) -> bool:
	time += delta
	slowmo = maxf(0,slowmo-delta)
	var dt := delta * (0.24 if slowmo > 0 else 1.0)
	hit_pause = maxf(0,hit_pause-delta)
	if hit_pause > 0:
		dt *= 0.08
	red_flash = maxf(0,red_flash-delta)
	shake = maxf(0,shake-delta*19.0)
	skill_banner = maxf(0,skill_banner-delta)
	for f in effects:
		f.t -= dt
		if f.type in ["number","spark"]:
			f.p += f.v*dt
	effects = effects.filter(func(f): return f.t > 0)
	for i in 3:
		skill_cd[i] = maxf(0,skill_cd[i]-dt)
	attack_cd = maxf(0,attack_cd-dt)
	dodge_cd = maxf(0,dodge_cd-dt)
	perfect_window = maxf(0,perfect_window-dt)
	invuln = maxf(0,invuln-dt)
	swing = maxf(0,swing-dt)
	chain -= dt
	if chain <= 0:
		combo = 0
	walking = direction.length_squared() > 0.02
	if dash > 0:
		fx("ghost",player,color(),0.17,active,dash_vec)
		player = bound(player+dash_vec*440*minf(dt,dash))
		dash = maxf(0,dash-dt)
	else:
		if walking and swing <= 0:
			forward = direction
		player = bound(player+direction*117*dt)
	if held and not foes.is_empty():
		attack(false)
	for e in foes:
		if e.hp > 0:
			tick_enemy(e,dt)
	tick_shots(dt)
	foes = foes.filter(func(e): return e.hp > 0)
	if foes.is_empty() and hp > 0:
		shots.clear()
		waiting += dt
		return waiting >= 0.85
	return false
