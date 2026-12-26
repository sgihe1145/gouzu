extends Node2D
const Pier = preload("res://art/pier.gd")
const Cast = preload("res://art/cast.gd")
var sprites := Cast.new()
@onready var g = get_parent()
var a
var t := 0.0
var sky := Pier.new()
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
	if sky.place != g.place:
		sky.place = g.place
		sky.queue_redraw()
		backdrop.render_target_update_mode = SubViewport.UPDATE_ONCE
	position = Vector2(sin(t*240),cos(t*170))*a.shake if g.overlay.is_empty() else Vector2.ZERO
	queue_redraw()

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

func ambience() -> void:
	if g.place in ["mill","ruins","rhine"]:
		for i in 190:
			var y := fposmod(i*83+t*(179+i%72),369.0)
			var x := fposmod(i*59-y*0.18,644.0)
			draw_line(Vector2(x,y),Vector2(x-1.6,y+8),Color("9cc6ec",0.10+(i%4)*0.043),0.7)
			if i%6==0 and y>218:
				box(x,220+i%79,4+sin(i+t*16),1,"b7dcff70")
	if g.place not in ["club","valve","judgement"]:
		for i in 56:
			var p := Vector2(fposmod(i*49.0+t*7,642),fposmod(i*31.0-t*15.0,335.0))
			var pulse := 0.5+0.4*sin(i+t*2.7)
			box(p.x,p.y,1+i%2,1,Color("ffc175",pulse))
			glow(p,5,Color("ff6727"),0.35*pulse)

func shadow(p:Vector2,scale_factor:float) -> void:
	for i in 3:
		box(p.x-(12-i*2)*scale_factor,p.y-(2+i)*scale_factor,(24-i*4)*scale_factor,(3+2*i)*scale_factor,"060a205f")

func hero(p:Vector2,id:int,face:float,size:float,run:bool,act:float,tint := Color.WHITE) -> void:
	var c:Color = a.color(id)
	var walk := sin(t*19.0) if run else 0.0
	var bounce := roundf(absf(walk)*1.5+sin(t*3+id)*0.62)
	draw_set_transform(p.round(),0,Vector2(size*(1 if face>=0 else -1),size))
	for s in [-1,1]:
		var k := int(walk*s*2)
		box(-2+s*3+k,-4-abs(k),5,5,tint*Color("10122a"))
		box(-1+s*3+k,-3-abs(k),3,2,c.darkened(0.55)*tint)
		box(s*3+k,-2-abs(k),2,1,c*tint)
	# A jointed cloth tail with a split tip.
	for i in 15:
		var y := -12-bounce+roundi(sin(t*5.5-i*0.45+id)*1.3)+i*0.085
		box(-5-i,y-1,1,4 if i<12 else 2,c.darkened(0.38)*tint)
		box(-5-i,y-1,1,1,c*tint)
	if id==2:
		for i in 17:
			box(-5-i,-8-bounce-i*0.67,3,2,Color("486591")*tint)
			box(-5-i,-9-bounce-i*0.67,2,1,Color("dbf6ff")*tint)
	draw_texture(sprites.frames[id],Vector2(-10,-28-bounce),tint)
	var reach := roundi(act*18)
	var hand := Vector2(7+reach,-9-bounce)
	draw_set_transform(p.round()+Vector2(hand.x*(1 if face>=0 else -1),hand.y)*size,0,Vector2(size*(1 if face>=0 else -1),size))
	match id:
		0:
			for i in 10:
				var yy := int(-i*i*0.085)
				box(i,yy,2,3,Color("0a3c37")*tint)
				box(i,yy,1,2,c*tint)
				box(i,yy,1,1,Color("ccffc2")*tint)
			box(-2,-1,4,2,Color("cfaf83")*tint)
		1:
			for i in range(-5,6):
				var w := floori(sqrt(30-i*i))
				box(5-w,i-2,2*w+1,1,tint*Color("0f1325"))
				box(5-w,i-2,1,1,tint*c)
				box(5+i*0.35,i-2,1,1,tint*Color("7956a4"))
			box(0,-3,10,1,tint*Color("9772d0"))
			box(6,-5,2,1,tint*Color("fff1b2"))
		2:
			for i in 15:
				var yy := -i if act<0.06 else int(-i*0.28)
				box(i,yy,3,3,Color("153958")*tint)
				box(i,yy,2,2,c*tint)
				box(i,yy,1,1,Color("f8ffff")*tint)
			box(-1,-3,2,6,Color("f4ae50")*tint)
	draw_set_transform(Vector2.ZERO)

func enemy(e:Dictionary) -> void:
	var boss:bool = e.kind=="turret"
	var floating:bool = e.kind=="sniper"
	var s := 2.0 if boss else 1.5
	var p:Vector2 = e.p.round()
	shadow(p,s)
	var frame:Texture2D = sprites.frames[5 if boss else (3 if e.kind=="shade" else 4)]
	var bounce := roundf(sin(t*(4 if floating else 7)+p.x*0.05)*(2 if floating else 1))
	var h := frame.get_height()*s
	if boss:
		glow(p-Vector2(0,19),33,Color("fe6e36"),0.32)
		var dir:Vector2 = p.direction_to(e.aim if e.wind>0 else a.player)
		var base := p-Vector2(0,15)
		draw_line(base,base+dir*34,Color("0c1223"),10)
		draw_line(base,base+dir*34,Color("555d72"),4)
		draw_line(base+dir*28,base+dir*35,Color("ff8755"),3)
	var tint := Color("8bdbff") if e.marked>0 else Color.WHITE
	if e.flash>0:
		tint = Color(2.7,2.4,2.2)
	draw_set_transform(p+Vector2(0,bounce),0,Vector2(-s if e.face<0 else s,s))
	draw_texture(frame,Vector2(-floori(frame.get_width()*0.5),-frame.get_height()),tint)
	draw_set_transform(Vector2.ZERO)
	if floating:
		box(p.x-18 if e.face<0 else p.x-4,p.y-16,23,4,"090f20")
		box(p.x-18 if e.face<0 else p.x+17,p.y-16,2,2,"ed6341")
	box(p.x-14,p.y-h-8,28,4,"0a1020")
	box(p.x-13,p.y-h-7,26.0*e.hp/e.max,2,"ff7662")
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
		"ghost": hero(p,int(r),f.v.x,1.5,true,0,Color(c,alpha*0.28))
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
	if g.place in ["ruins","rhine"]:
		for item in [[92,201,12],[408,206,-18],[226,237,10]]:
			for i in 84:
				box(item[0]+i,item[1]+i*item[2]/84.0,1,18,"595769")
				box(item[0]+i,item[1]+i*item[2]/84.0,1,4,"96908b")
		shadow(Vector2(320,202),1.6)
		hero(Vector2(226,240),2,1,1.4,false,0)
		box(212,231,75,12,"403f52")
		box(212,231,75,3,"98908d")
		for s in [-1,1]:
			box(314+s*6,194,6,9,"11192d")
			box(312+s*13,175,16,5,"f6e6d2")
			for y in 3:
				box(314+s*15,177+y*4,5,1,"ee8463")
		box(311,172,18,22,"e1d4bf")
		box(313,162,14,12,"ffcfac")
		box(312,158,16,8,"182035")
		for i in 11:
			box(310+i*2,154+abs(i-5)*0.7,2,12+sin(i*17)*2,"101827")
			box(310+i*2,154+abs(i-5)*0.7,2,2,"75504c")
		box(314,167,13,2,"151832")
		box(310,173,21,4,"fff2c9")
		box(312,189,17,4,"bea796")
		box(312,194,17,2,"352941")
		for i in range(11):
			var x := 320.0+sin(i*11.5+t*0.7)*25.0
			var y := 193.0-fposmod(i*7.0+t*21.0,52.0)
			star(Vector2(x,y),1.5,Color("ffd876"))
		for s in [-1,1]:
			box(317+21*s,175,6,4,"f2bc94")
			box(318+20*s,177,4,2,"b67061")
		for i in 8:
			box(312+i*2,173+i*2,2,2,"ee5530")
		glow(Vector2(320,180),48,Color("ff883f"),0.52)
		for j in range(6):
			draw_texture_rect(sprites.frames[3],Rect2(133+j*69,104+(j%2)*17,29,29),false)
		if g.place=="rhine":
			var step:float = clampf(g.scene_time*1.5,0,1)
			box(320-step*62,0,step*124,211,"fffcee")
			glow(Vector2(320,185),step*334,Color.WHITE,1.2)
			box(0,0,640,360,Color(Color.WHITE,0.6*step))
	elif g.place == "club":
		for i in 3:
			hero(Vector2(176+i*134,233),i,-1 if i==2 else 1,1.7,false,0)
	elif g.place in ["valve","judgement"]:
		hero(Vector2(301,232),1,1,1.6,false,0)
		if g.place=="judgement":
			var path := PackedVector2Array([Vector2(310,215),Vector2(74,161),Vector2(568,144),Vector2(463,108)])
			var k:float = fmod(g.scene_time*1.6,3.0)
			draw_polyline(path,Color("d4aeffaa"),1.6,true)
			var ball := path[int(k)].lerp(path[int(k)+1],fmod(k,1.0))
			draw_circle(ball,8,Color("100d23"))
			ripple(ball,8,Color("c296ff"),1.8)
	else:
		for i in 3:
			var pos := Vector2(252+i*68,216)
			shadow(pos,1.5)
			hero(pos,i,-1 if i==2 else 1,1.7,false,0)

func _draw() -> void:
	if not a:
		return
	ambience()
	if g.state in ["title","error"]:
		for item in [[0,374,217,2.5],[1,572,219,2.5],[2,466,266,3]]:
			var p := Vector2(item[1],item[2])
			shadow(p,item[3])
			glow(p-Vector2(0,28),63,a.color(item[0]),0.14)
			hero(p,item[0],-1 if item[0]==0 else 1,item[3],false,0)
		return
	if g.state=="dialogue":
		story_scene()
		return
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
		hero(p,a.active,a.forward.x,1.5,a.walking,a.swing,Color("ffffff99") if blink else Color.WHITE)
		var y := p.y-50+sin(t*6)*1.4
		draw_colored_polygon([Vector2(p.x-4,y-4),Vector2(p.x+4,y-4),Vector2(p.x,y)],a.color())
	for b in a.shots:
		var p:Vector2 = b.p-Vector2(0,8)
		var r := 5.3 if b.big else 3.8
		glow(p,14,b.col,0.72)
		draw_line(p,p-b.vel*0.072,Color(b.col,0.6),4)
		draw_circle(p,r+1,Color("301735"))
		draw_circle(p,r,b.col)
		draw_circle(p,r*0.59,Color("fffdc4"))
	for f in a.effects:
		if f.type not in ["ghost","sonar","ring","number"]:
			effect(f)
