extends Node2D
const Locations = preload("res://art/locations.gd")
const Cast = preload("res://art/cast.gd")
const Actors = preload("res://story/actors.gd")
const Combat = preload("res://combat.gd")
var sprites := Cast.new()
@onready var g = get_parent()
var a
var t := 0.0
var sky := Locations.new()
var backdrop := SubViewport.new()

func _ready() -> void:
	backdrop.size = Vector2i(640,360)
	backdrop.disable_3d = true
	backdrop.render_target_update_mode = SubViewport.UPDATE_ONCE
	add_child(backdrop)
	backdrop.add_child(sky)
	var plane := Sprite2D.new()
	plane.texture = backdrop.get_texture()
	plane.centered = false
	plane.show_behind_parent = true
	add_child(plane)

func _process(_dt: float) -> void:
	a = g.arena
	t = g.clock
	var next_place: String = "ruins" if g.state=="title" else g.place
	var fighting: bool = g.state in ["fight","lost"]
	if fighting and next_place=="ruins":
		next_place = "courtyard"
	var next_mood: String = "" if g.state=="title" else g.effect
	if sky.place != next_place or sky.fighting != fighting or sky.mood != next_mood:
		sky.place = next_place
		sky.fighting = fighting
		sky.mood = next_mood
		sky.queue_redraw()
		backdrop.render_target_update_mode = SubViewport.UPDATE_ONCE
	position = Vector2(sin(t*240),cos(t*170))*a.shake if g.overlay.is_empty() else Vector2.ZERO
	queue_redraw()

func position_for(i: int) -> Vector2:
	var n: int = maxi(1,g.cast.size())
	if g.place in ["ruins","rhine"] and n==2:
		return Vector2(266,255) if i==0 else Vector2(376,255)
	match n:
		1: return Vector2(320,248)
		2: return Vector2(236,248) if i==0 else Vector2(404,248)
		3: return [Vector2(176,248),Vector2(320,244),Vector2(464,248)][clampi(i,0,2)]
		_: return [Vector2(132,248),Vector2(256,244),Vector2(384,244),Vector2(508,248)][clampi(i,0,3)]

func box(x,y,w,h,c) -> void:
	draw_rect(Rect2(round(x),round(y),round(w),round(h)),Color(c))

func glow(p: Vector2, r: float, c: Color, alpha: float) -> void:
	for j in range(6,0,-1):
		draw_circle(p,r*float(j)/6,Color(c,alpha*(7-j)/21.0))

func ripple(p:Vector2, r:float, col:Color, w:=1.0) -> void:
	draw_arc(p,r,0,TAU,48,col,w,true)

func star(p:Vector2, r:float, c:Color) -> void:
	box(p.x-r,p.y,r*2+1,1,c)
	box(p.x,p.y-r,1,r*2+1,c)
	box(p.x-1,p.y-1,3,3,Color(c,0.68*c.a))

func fire(x:int,y:int,r:int) -> void:
	glow(Vector2(x,y-r*0.4),r*2.0,Color("ff551a"),0.73+0.11*sin(t*6+x))
	for k in range(-4,5):
		var h:float = r*(1-absf(k)*0.13)*(1.15+0.24*sin(t*6+k*12+x)+0.15*sin(t*9+k*1.8))
		for i in 9:
			var u := i/9.0
			var w := (r*0.14+1.0)*(1.0-u)
			var pos := x+k*r*0.21-w+u*4*sin(u*3+t*6+k)
			box(pos,y-h*(u+0.1),w*2+1,ceil(h*0.12),Color("fc7224").lerp(Color("bb301e"),u))
			if i<5:
				box(pos+1,y-h*(u+0.1),w+1,ceil(h*0.13),Color("ffe68a").lerp(Color("ff8e25"),u*2))

func draw_rain(heavy := false) -> void:
	var count := 220 if heavy else 155
	var speed := 215.0 if heavy else 172.0
	for i in count:
		var y := fposmod(i*83+t*(speed+i%72),369.0)
		var x := fposmod(i*59-y*0.18,644.0)
		draw_line(Vector2(x,y),Vector2(x-1.8,y+(10 if heavy else 8)),Color("9cc6ec",0.12+(i%4)*0.045),0.8)
		if i%6==0 and y>218:
			box(x,220+i%79,4+sin(i+t*16),1,"b7dcff70")

func draw_snow() -> void:
	for i in 120:
		var y := fposmod(i*37+t*(32+i%26),364.0)
		var x := fposmod(i*67+sin(t*1.6+i)*18-t*14,644.0)
		var sz := 2 if i%3==0 else 1
		box(x,y,sz,sz,Color("e8f5ff",0.48+0.35*sin(i+t*2.4)))

func draw_embers(col := Color("ffc175"), glow_col := Color("ff6727"), count := 52) -> void:
	for i in count:
		var p := Vector2(fposmod(i*49.0+t*7,642),fposmod(i*31.0-t*18.0,335.0))
		var pulse := 0.5+0.4*sin(i+t*2.7)
		box(p.x,p.y,1+i%2,1,Color(col,pulse))
		glow(p,5,glow_col,0.34*pulse)

func ambience() -> void:
	var eff: String = "" if g.state=="title" else g.effect
	if sky.place in ["ruins","rhine"]:
		var flash := fposmod(t+1.27,5.4)
		if flash<0.15:
			var k := 1.0-flash/0.15
			draw_polyline(PackedVector2Array([Vector2(159,0),Vector2(123,49),Vector2(146,43),Vector2(96,119),Vector2(111,76),Vector2(101,78),Vector2(131,27)]),Color("cef3ff",k),1.4)
			box(0,0,640,360,Color("b3dfff",k*0.18))
		for item in [[206,124,23],[253,110,40],[385,116,28],[420,125,41],[459,134,16]]:
			fire(item[0],item[1],item[2])
		for i in 25:
			var p := Vector2(199+i*11+7*sin(t+i),120-fposmod(i*13+t*19,86))
			star(p,1,Color("ffb561",0.64+sin(i+t*4)*0.25))
		for i in 15:
			var x := 120+i*29
			var r := fposmod(t*1.6+i*0.71,1)
			draw_set_transform(Vector2(x,249+i*17%63),0,Vector2(1,0.17))
			ripple(Vector2.ZERO,1+r*14,Color("b1c6e2",0.52*(1-r)),1.5)
		draw_set_transform(Vector2.ZERO)
		draw_rain(eff in ["storm","thunder"])
	elif sky.place=="courtyard":
		for x in [35,139,499,605]:
			fire(x,56,12)
		draw_rain(false)
	elif sky.place=="mill" or eff in ["rain","storm","thunder","water"]:
		draw_rain(eff in ["storm","thunder"])
		if eff in ["storm","thunder"]:
			var flash := fposmod(t+0.7,4.2)
			if flash<0.14:
				var k := 1.0-flash/0.14
				draw_polyline(PackedVector2Array([Vector2(478,0),Vector2(442,46),Vector2(464,44),Vector2(416,124),Vector2(436,80),Vector2(419,82)]),Color("d8f3ff",k),1.5)
				box(0,0,640,360,Color("bfe6ff",k*0.18))
		elif eff=="water":
			for i in 12:
				var r := fposmod(t*1.1+i*0.37,1.0)
				draw_set_transform(Vector2(60+i*48,236+(i*29)%54),0,Vector2(1,0.2))
				ripple(Vector2.ZERO,3+r*18,Color("8cd8ef",0.42*(1-r)),1.3)
			draw_set_transform(Vector2.ZERO)
	if sky.place in ["glacier","icegate","helipad"] or eff in ["snow","frost"]:
		draw_snow()
		if eff=="frost":
			box(0,0,640,360,Color("9fe7ff",0.08+0.04*sin(t*2.1)))
	match eff:
		"fire","embers":
			draw_embers(Color("ffd082"),Color("ff5a1f"),68)
			if eff=="fire":
				for x in [72,568]: fire(x,226,18)
		"ash":
			for i in 75:
				var y := fposmod(i*41+t*(18+i%15),360.0)
				var x := fposmod(i*53+sin(t+i)*14,640.0)
				box(x,y,2,1,Color("d8ccd0",0.36+0.25*sin(i+t*2)))
		"dawn":
			glow(Vector2(320,86),210,Color("ffca80"),0.28+0.06*sin(t*1.2))
		"fog","mist","cloud","gas":
			var fc := Color("76d49c") if eff=="gas" else Color("bfd8ef")
			for i in 11:
				var x := fposmod(i*89+t*(14 if eff!="cloud" else 28),760.0)-100
				box(x,148+(i*23)%118,150,20+i%12,Color(fc,0.09))
		"wind":
			for i in 22:
				var x := fposmod(i*71+t*(165+i%40),700.0)-60
				var y := 44+(i*37)%252
				draw_line(Vector2(x,y),Vector2(x+44+i%24,y-4),Color("c6ebff",0.22),1.1)
		"alarm","pulse","blood":
			var k := 0.5+0.5*sin(t*(6.5 if eff=="alarm" else 3.2))
			box(0,0,640,360,Color("ff2f36" if eff!="blood" else "a31224",0.05+0.1*k))
			if eff=="pulse":
				ripple(Vector2(320,164),34+fposmod(t*95,210),Color("ff7c68",0.42),1.6)
		"radar","screen","blueprint":
			var sc := Color("69e8c8") if eff!="blueprint" else Color("77c8ff")
			var scan_y := fposmod(t*68,260.0)
			box(0,scan_y,640,2,Color(sc,0.34))
			if eff=="radar":
				ripple(Vector2(320,138),36+fposmod(t*72,130),Color(sc,0.38),1.4)
		"spark":
			for i in 18:
				var p := Vector2(88+(i*67)%464,84+(i*43)%154)
				if fposmod(t*4+i*0.61,1.0)<0.22:
					star(p,4,Color("b4f5ff"))
		"prism","glass","mirror","shards":
			for i in 16:
				var p := Vector2(60+(i*59)%520,66+(i*41)%168+sin(t*2.1+i)*5)
				var col := Color(["a8ecff","f3b7ff","ffe6a6","9dffea"][i%4],0.45)
				draw_colored_polygon([p+Vector2(0,-5),p+Vector2(4,0),p+Vector2(0,5),p+Vector2(-4,0)],col)
		"clock","time","rewind","reverse","memory","echo","photo","gravity","split":
			var col := Color("c9a2ff") if eff in ["clock","time","rewind","reverse"] else Color("ffdca0")
			if eff in ["clock","time","rewind","reverse"]:
				var dir := -1.0 if eff in ["rewind","reverse"] else 1.0
				ripple(Vector2(320,136),62,Color(col,0.32),1.4)
				draw_line(Vector2(320,136),Vector2(320,136)+Vector2.UP.rotated(t*dir*1.4)*46,Color(col,0.55),1.8)
				draw_line(Vector2(320,136),Vector2(320,136)+Vector2.UP.rotated(t*dir*0.25)*30,Color(col,0.45),2.2)
			elif eff in ["memory","photo"]:
				box(0,0,640,360,Color("ffd79c",0.07))
			elif eff=="echo":
				for i in 3: ripple(Vector2(320,164),24+fposmod(t*56+i*48,144),Color("8adfff",0.28),1.2)
			elif eff=="split":
				draw_line(Vector2(320,0),Vector2(320,360),Color("eef7ff",0.35),1.5)
			elif eff=="gravity":
				for i in 20:
					var p := Vector2(40+i*30,fposmod(280-t*(24+i%16)-i*19,250.0))
					box(p.x,p.y,2,2,Color("a5cfff",0.48))
		"blade","spear","bronze","ritual","bell","cloak","drop":
			var c := Color("f5b567") if eff in ["bronze","bell","ritual"] else Color("9fe3ff")
			if eff in ["blade","spear"]:
				var k := fposmod(t*0.9,1.0)
				if k<0.25:
					draw_line(Vector2(110,92),Vector2(530,192),Color(c,(0.25-k)*3.0),2.2)
			elif eff in ["ritual","bell"]:
				ripple(Vector2(320,156),44+sin(t*3)*8,Color(c,0.36),1.6)
			elif eff=="drop":
				for i in 12:
					var y := fposmod(i*47+t*110,270.0)
					box(80+i*42,y,2,6,Color("d9eeff",0.34))
		"stars","lamp":
			for i in 26:
				var p := Vector2((i*73+29)%620,18+(i*29)%112)
				star(p,1.5,Color("fff2c4",0.35+0.4*sin(t*3+i)))
		"void","dark","blackout":
			box(0,0,640,360,Color("030612",0.34 if eff=="blackout" else 0.22))
		"white":
			var step: float = clampf(g.scene_time*0.65,0,0.85) if g.state=="dialogue" else 0.12
			glow(Vector2(320,165),260*step+40,Color("fffef2"),0.55*step)
			box(0,0,640,360,Color("fffdf0",0.28*step))
	if sky.place in ["ruins","rhine","courtyard","mill","foundry","throne"] and eff=="":
		draw_embers()

func shadow(p:Vector2,scale_factor:float) -> void:
	for i in 3:
		box(p.x-(12-i*2)*scale_factor,p.y-(2+i)*scale_factor,(24-i*4)*scale_factor,(3+2*i)*scale_factor,"060a205f")

func hero(p:Vector2,id:int,face:float,size:float,run:bool,act:float,tint := Color.WHITE) -> void:
	var c: Color = Actors.tint(id)
	var walk := sin(t*19.0) if run else 0.0
	var bounce := roundf(absf(walk)*1.5+sin(t*3+id)*0.62)
	if id==17:
		var tex: Texture2D = sprites.frames[17]
		draw_set_transform(p.round()+Vector2(0,bounce),0,Vector2(size*(1 if face>=0 else -1),size))
		glow(Vector2(0,-16),24,c,0.34)
		draw_texture(tex,Vector2(-floori(tex.get_width()*0.5),-tex.get_height()),tint)
		draw_set_transform(Vector2.ZERO)
		return
	draw_set_transform(p.round(),0,Vector2(size*(1 if face>=0 else -1),size))
	for s in [-1,1]:
		var k := int(walk*s*2)
		box(-2+s*3+k,-4-abs(k),5,5,tint*Color("10122a"))
		box(-1+s*3+k,-3-abs(k),3,2,c.darkened(0.55)*tint)
		box(s*3+k,-2-abs(k),2,1,c*tint)
	if id in [0,1,2,6,7,8,9,10,11,12,13,14,15]:
		for i in 15:
			var y := -12-bounce+roundi(sin(t*5.5-i*0.45+id)*1.3)+i*0.085
			box(-5-i,y-1,1,4 if i<12 else 2,c.darkened(0.38)*tint)
			box(-5-i,y-1,1,1,c*tint)
	if id in [2,7]:
		for i in 17:
			box(-5-i,-8-bounce-i*0.67,3,2,Color("486591")*tint)
			box(-5-i,-9-bounce-i*0.67,2,1,Color("dbf6ff")*tint)
	var frame: Texture2D = sprites.frames[clampi(id,0,sprites.frames.size()-1)]
	draw_texture(frame,Vector2(-floori(frame.get_width()*0.5),-frame.get_height()-2-bounce),tint)
	var reach := roundi(act*18)
	var hand := Vector2(7+reach,-9-bounce)
	draw_set_transform(p.round()+Vector2(hand.x*(1 if face>=0 else -1),hand.y)*size,0,Vector2(size*(1 if face>=0 else -1),size))
	match id:
		0,12,15:
			for i in 10:
				var yy := int(-i*i*0.085)
				box(i,yy,2,3,c.darkened(0.65)*tint)
				box(i,yy,1,2,c*tint)
				box(i,yy,1,1,Color("f4ffeb")*tint)
			box(-2,-1,4,2,Color("cfaf83")*tint)
		1:
			for i in range(-5,6):
				var w := floori(sqrt(30-i*i))
				box(5-w,i-2,2*w+1,1,tint*Color("0f1325"))
				box(5-w,i-2,1,1,tint*c)
				box(5+i*0.35,i-2,1,1,tint*Color("7956a4"))
			box(0,-3,10,1,tint*Color("9772d0"))
			box(6,-5,2,1,tint*Color("fff1b2"))
		2,7,8,13,14:
			for i in 15:
				var yy := -i if act<0.06 else int(-i*0.28)
				box(i,yy,3,3,c.darkened(0.58)*tint)
				box(i,yy,2,2,c*tint)
				box(i,yy,1,1,Color("f8ffff")*tint)
			box(-1,-3,2,6,Color("f4ae50")*tint)
		6,9:
			glow(Vector2(4,-2),8,c,0.65)
			ripple(Vector2(4,-2),4+sin(t*8)*1.0,c*tint,1.4)
		10:
			box(-1,-4,6,7,Color("5c4028")*tint)
			box(0,-3,4,5,c*tint)
			box(1,-2,2,2,Color("fff0c4")*tint)
		11:
			box(0,-4,7,5,Color("162636")*tint)
			box(1,-3,5,3,c*tint)
		16:
			box(-2,-8,2,14,Color("7a5338")*tint)
			box(-4,-10,6,4,Color("c8a06e")*tint)
	draw_set_transform(Vector2.ZERO)

func enemy(e:Dictionary) -> void:
	var boss: bool = e.kind=="turret"
	var floating: bool = e.kind in ["sniper","arc"]
	var king: bool = e.kind=="king"
	var leader: bool = e.get("leader",false)
	var s := 2.1 if king else (2.0 if boss else (1.82 if leader else (1.7 if e.kind in ["armor","blind"] else (1.4 if e.kind=="arc" else 1.5))))
	var p: Vector2 = e.p.round()
	shadow(p,s)
	var sid: int = Actors.enemy_sprite(e.kind)
	var frame: Texture2D = sprites.frames[clampi(sid,0,sprites.frames.size()-1)]
	var bounce := roundf(sin(t*(4 if floating else 7)+p.x*0.05)*(2 if floating else 1))
	var h := frame.get_height()*s
	if Combat.FOE_TINT.has(e.kind):
		glow(p-Vector2(0,h*0.42),28 if leader or king else 20,Color(Combat.FOE_TINT[e.kind]),0.34)
	if boss:
		glow(p-Vector2(0,19),33,Color("fe6e36"),0.32)
		var dir: Vector2 = p.direction_to(e.aim if e.wind>0 else a.player)
		var base := p-Vector2(0,15)
		draw_line(base,base+dir*34,Color("0c1223"),10)
		draw_line(base,base+dir*34,Color("555d72"),4)
		draw_line(base+dir*28,base+dir*35,Color("ff8755"),3)
	var tint := Color("8bdbff") if e.marked>0 else Color.WHITE
	if e.kind=="wraith":
		tint = Color(2.25,1.3,2.65)
		glow(p-Vector2(0,14),24,Color("bc4df3"),0.5)
	elif e.kind=="armor":
		tint = Color("b6c8de")
	elif e.kind=="hound":
		tint = Color("e09d84")
	elif e.kind=="blind":
		tint = Color("d8a690")
	if e.flash>0:
		tint = Color(2.7,2.4,2.2)
	draw_set_transform(p+Vector2(0,bounce),0,Vector2(-s if e.face<0 else s,s))
	draw_texture(frame,Vector2(-floori(frame.get_width()*0.5),-frame.get_height()),tint)
	draw_set_transform(Vector2.ZERO)
	if e.kind=="sniper":
		box(p.x-18 if e.face<0 else p.x-4,p.y-16,23,4,"090f20")
		box(p.x-18 if e.face<0 else p.x+17,p.y-16,2,2,"ed6341")
	var bw := 38 if (boss or leader) else 28
	box(p.x-bw*0.5,p.y-h-8,bw,4,"0a1020")
	box(p.x-bw*0.5+1,p.y-h-7,(bw-2.0)*e.hp/e.max,2,Combat.FOE_TINT.get(e.kind,"ff7662"))
	if e.wind>0:
		star(p-Vector2(0,h*0.56),5+sin(t*31)*1.5,Color("fff3ac"))

func threat(e:Dictionary) -> void:
	if e.wind <= 0:
		return
	var k:float = 1-e.wind/e.total
	var hot := Color("ff5140") if e.wind>0.24 else Color("ffc65f")
	if e.mode in ["slam","claw"]:
		var radius:float = a.contact_radius(e)
		draw_circle(e.aim,radius,Color("f23932",0.14+k*0.22))
		ripple(e.aim,radius,hot,1.3)
		ripple(e.aim,radius*(1-k),Color("ffe896"),1.6)
	else:
		ripple(e.p,36-15*k,hot,1.5)
		var dir:Vector2 = e.p.direction_to(e.aim)
		var count := (14 if e.hp<e.max*0.5 else 10) if e.mode=="tide" else 3
		for i in count:
			var v := dir.rotated((i-1)*0.24 if count==3 else i*TAU/count)
			draw_dashed_line(e.p+v*12,e.p+v*(190 if count==3 else 74),Color(hot,0.6),1.6,5)

func effect(f:Dictionary) -> void:
	var alpha:float = clampf(f.t/f.life,0,1)
	var c := Color(f.col,alpha)
	var p:Vector2 = f.p
	var r:float = f.size
	match f.type:
		"assist":
			var sid: int = a.sprite(clampi(int(r),0,a.heroes.size()-1))
			hero(p,sid,f.v.x,1.55,false,0.18,Color(Color.WHITE,minf(1,alpha*2)))
			if alpha>0.64:
				var flash := (alpha-0.64)/0.36
				box(0,0,640,360,Color("fff7dd",0.25*flash))
				for i in 6:
					var x := p.x+sin(i*4.6)*47
					box(x,0,4+i,round(p.y+3),Color("ffc678",0.34*flash))
					box(x,0,2,round(p.y+3),Color("fffeea",0.6*flash))
				for side in [-1,1]:
					var v := Vector2(1,0.6*side)
					var col := Color("ffd497" if side<0 else "83dcff",flash)
					draw_line(p-v*165,p+v*165,col,1.6)
					draw_colored_polygon([p-v*97,p+v.orthogonal()*8,p+v*97,p-v.orthogonal()*8],col)
		"nova":
			glow(p,r,c,alpha*0.58)
			for i in 3:
				ripple(p,1+r*(1-alpha*alpha)*(1-i*0.14),c,1.2+i*0.6)
			for j in 28:
				var ray := Vector2.RIGHT.rotated(j*TAU/28+alpha*0.7)
				draw_line(p+ray*r*(0.8-alpha*0.52),p+ray*r*(1.05-alpha*0.6),c,1.0+j%3)
		"ghost":
			var sid: int = a.sprite(clampi(int(r),0,a.heroes.size()-1))
			hero(p,sid,f.v.x,1.5,true,0,Color(c,alpha*0.28))
		"ring":
			ripple(p,r*(1.0-alpha*alpha)+0.1,c,0.6+2.1*alpha)
			glow(p,r*0.75,c,alpha*0.25)
		"spark":
			var tail:Vector2 = f.v*0.065
			draw_line(p,p-tail,c,r*alpha+0.3)
			box(p.x,p.y,1.5,1.5,Color(Color.WHITE,alpha))
		"arc":
			var ang:float = f.v.angle()-1.65+(1-alpha)*1.2
			var radius := (1.0-alpha*0.28)*r
			for k in 5:
				draw_arc(p-Vector2(0,12),radius-k*2,ang+k*0.12,ang+2.63,28,Color(c,alpha*(1.0-k/5.0)),3,true)
			draw_arc(p-Vector2(0,12),radius,ang+0.12,ang+2.71,32,Color(Color.WHITE,alpha),1.6,true)
			star(p-Vector2(0,12)+Vector2.RIGHT.rotated(ang+2.6)*radius,5,c)
		"beam":
			for j in 5:
				draw_line(p-Vector2(0,11),p+f.v-Vector2(0,11),Color(c,alpha*0.18),3+j*6)
			draw_line(p-Vector2(0,11),p+f.v-Vector2(0,11),Color(Color.WHITE,alpha),3,true)
		"sonar":
			ripple(p,r,c,1.6)
			draw_circle(p,r,Color(c,alpha*0.14))
			for i in 3:
				ripple(p,r*fposmod(1-alpha+i/3.0,1.0)+0.1,c,1.6)
			for i in 12:
				var v := Vector2.RIGHT.rotated(i*TAU/12+(1-alpha)*1.2)
				draw_line(p+v*(r-8),p+v*r,c,1.5)
				star(p+v*(r*0.75),2.0,c)

func story_scene() -> void:
	if g.place=="blank":
		return
	if g.place in ["ruins","rhine"] and g.cast==["曲以达","李昀泽"]:
		var fallen: bool = g.wave>0
		var p := position_for(0)
		shadow(p,2.1)
		hero(p,2,-1,2.1,false,0)
		var q := position_for(1)
		shadow(q,2.0)
		draw_texture_rect(sprites.frames[6],Rect2(q.x-20,q.y-54+round(sin(t*3)),40,54),false)
		for s in [-1,1]:
			var dir := Vector2(s*21,-16 if fallen else 6)
			draw_line(q+Vector2(s*10,-19),q+Vector2(s*10,-19)+dir,Color("c9bba9"),6)
			box(q.x+s*30-3,q.y-21+dir.y,6,6,"ffd190")
		if fallen:
			for i in 94:
				box(195+i,231+i*0.17,1,17,"555367")
				box(195+i,231+i*0.17,1,4,"91909c")
			for j in range(4):
				var x := 73+j*46 if j<2 else 435+j*37
				draw_texture_rect(sprites.frames[3],Rect2(x,198+sin(t*5+j)*3,41,41),false)
			for i in 21:
				var sp := q+Vector2(sin(i*11.5+t*0.7)*32,-fposmod(i*7.0+t*26.0,61.0))
				star(sp,1.5,Color("ffd876"))
			glow(q-Vector2(0,24),61,Color("ff883f"),0.66)
		if g.place=="rhine":
			var step: float = clampf(g.scene_time*1.5,0,1)
			box(q.x-step*62,0,step*124,259,"fffcee")
			glow(Vector2(q.x,213),step*334,Color.WHITE,1.2)
			box(0,0,640,360,Color(Color.WHITE,0.6*step))
		return
	var who: String = g.event.get("speaker","")
	var has_speaker: bool = who in g.cast
	for i in g.cast.size():
		var name_: String = g.cast[i]
		var id: int = Actors.IDS.get(name_,-1)
		if id<0: continue
		var pos := position_for(i)
		var speaking: bool = name_==who
		var base_sz := 2.35 if id==17 else 1.85
		var sz := base_sz + (0.08 if speaking else 0.0)
		var face := 1.0 if pos.x<=320.0 else -1.0
		var tint := Color.WHITE if (speaking or not has_speaker) else Color(0.84,0.88,0.95)
		shadow(pos,sz)
		if speaking:
			glow(pos-Vector2(0,26),34,Actors.tint(id),0.2)
		hero(pos,id,face,sz,false,0,tint)
	if g.place=="judgement":
		var path := PackedVector2Array([Vector2(310,215),Vector2(74,161),Vector2(568,144),Vector2(463,108)])
		var k: float = fmod(g.scene_time*1.6,3.0)
		draw_polyline(path,Color("d4aeffaa"),1.6,true)
		var ball := path[int(k)].lerp(path[int(k)+1],fmod(k,1.0))
		draw_circle(ball,8,Color("100d23"))
		ripple(ball,8,Color("c296ff"),1.8)

func _draw() -> void:
	if not a:
		return
	ambience()
	if g.state in ["title","error"]:
		var p := Vector2(343,319)
		shadow(p,3.7)
		glow(p-Vector2(0,38),82,Actors.tint(2),0.17)
		hero(p,2,1,3.5,false,0)
		return
	if g.state=="dialogue":
		story_scene()
		return
	if a.alert>0:
		var p:Vector2 = a.player-Vector2(0,9)
		glow(p,92,Color("ff2632"),0.8)
		for i in 17:
			var ray := Vector2.UP.rotated((i-8)*0.122+sin(t*13+i)*0.125)
			draw_line(p+ray*22,p+ray*(51+sin(i+t*16)*14+a.alert*81),Color("ff5143ae"),1.8)
		ripple(p,21+54*a.alert,Color("ff5353"),2)
	for e in a.foes:
		threat(e)
	for f in a.effects:
		if f.type in ["ghost","sonar","ring"]:
			effect(f)
	var units:Array = a.foes.duplicate()
	units.append({"kind":"hero","p":a.player})
	units.sort_custom(func(u,v):return u.p.y < v.p.y)
	for u in units:
		if u.kind != "hero":
			enemy(u)
			continue
		var p:Vector2 = a.player
		shadow(p,1.5)
		draw_set_transform(p,0,Vector2(1,0.36))
		ripple(Vector2.ZERO,21,a.color(),2.2)
		draw_set_transform(Vector2.ZERO)
		var blink:bool = a.invuln>0 and a.dash<=0 and a.red_flash>0 and int(t*25)%2==0
		hero(p,a.sprite(),a.forward.x,1.5,a.walking,a.swing,Color("ffffff99") if blink else Color.WHITE)
		var y := p.y-50+sin(t*6)*1.4
		draw_colored_polygon([Vector2(p.x-4,y-4),Vector2(p.x+4,y-4),Vector2(p.x,y)],a.color())
	for b in a.shots:
		var p:Vector2 = b.p-Vector2(0,8)
		var r := 5.3 if b.big else 3.8
		glow(p,14,b.col,0.72)
		draw_line(p,p-b.vel*0.072,Color(b.col,0.6),4)
		for i in range(2,6):
			var tail:Vector2 = p-b.vel*i*0.027
			box(tail.x,tail.y,2,2,Color(b.col,0.81-i*0.13))
		draw_circle(p,r+1,Color("301735"))
		draw_circle(p,r,b.col)
		draw_circle(p,r*0.59,Color("fffdc4"))
	for f in a.effects:
		if f.type not in ["ghost","sonar","ring","number"]:
			effect(f)
