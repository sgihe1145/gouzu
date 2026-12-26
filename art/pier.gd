extends Node2D
## Cached, deterministic pixel layers. Only dynamic highlights use the per-frame pass.
var rng := RandomNumberGenerator.new()
func box(x,y,w,h,c) -> void:
	draw_rect(Rect2(round(x),round(y),round(w),round(h)),Color(c))

func glow(x:int,y:int,r:int,c:Color,k:float) -> void:
	for j in range(12,0,-1):
		draw_circle(Vector2(x,y),r*j/12.0,Color(c,k*(13-j)/78.0))

var place := "mill"

func lamp(x:int,y:int,c:Color) -> void:
	box(x-5,y-5,11,12,"090e1c")
	box(x-4,y-4,9,9,c.darkened(0.36))
	box(x-3,y-2,7,5,c)
	box(x-2,y-1,5,2,"ffedd3")
	glow(x,y,27,c,0.55)

func girder(x:int,y:int,w:int) -> void:
	for j in range(w/16):
		for k in 8:
			box(x+j*16+k,y+k,2,2,"11182c")
			box(x+j*16+15-k,y+k,2,2,"11182c")
	for v in [y-1,y+8]:
		box(x,v,w,3,"080f21")
		box(x,v,w,1,"4e526b")

func factory() -> void:
	for y in 60:
		var c := Color("080e24").lerp(Color("624056"),float(y)/60.0)
		box(-4,y*2-2,652,2,c)
	glow(420,81,175,Color("fa743f"),0.49)
	for i in 66:
		var x := rng.randi_range(-8,642)
		var y := rng.randi_range(34,87)
		box(x,y,17,103-y,"202039")
		for k in range(y+2,90,5):
			box(x+1,k,rng.randi_range(1,9),2,"dc775b86")
	for x in [62,86,211,324,377,548,577]:
		var top := rng.randi_range(6,38)
		for j in 13:
			box(x+j*4,top-j*2-6,12+j,6+j,"16193180")
		box(x,top,13,108-top,"15182a")
		box(x+10,top,3,108-top,"704652")
		for j in [2,10,18]:
			box(x-1,top+j,15,3,"92464c")
		box(x+4,top-3,4,3,"ff6c54")
		glow(x+6,top-2,13,Color("ff573b"),0.66)
	for x in [25,161,282,451,590]:
		box(x-20,49,41,63,"12182b")
		box(x-18,49,3,60,"3d3b51")
		for j in range(8):
			box(x-13-j,41+j,26+j*2,1,"191d33")
		box(x-12,35,24,9,"161b2d")
		for j in 4:
			box(x-21,51+j*12,42,3,"3e3448")
			box(x+12,52+j*12,8,1,"e48a62")
		for j in 5:
			box(x-16+j*7,66,3,7,"e27549")
	girder(0,74,648)
	girder(240,33,368)
	for x in [6,242,339,507,612]:
		box(x,28,7,84,"0b1123")
		box(x+1,29,1,81,"665069")
		lamp(x+3,38,Color("fc4938"))
	for i in 640:
		box(i,16+int(sin(i*PI/170.0)*16),1,1,"101424")
		box(i,14+int(sin(i*PI/170.0)*16),1,1,"101424")
	for x in range(0,640,44):
		box(x,87,42,23,"191e32")
		for j in range(4):
			box(x+3+j*10,89,8,12,"d96847" if rng.randf()<0.4 else "834556")
			box(x+3+j*10,94,8,1,"4d3041")
	for i in [86,222,377,552]:
		glow(i,91,62,Color("ff8241"),0.48)
	for x in range(0,640,32):
		box(x,103,32,10,"11192c")
		box(x,103,31,2,"586074")

func underground() -> void:
	for x in range(0,650,32):
		box(x,0,31,111,"1b2836")
		box(x+1,0,2,111,"324457")
		for i in range(9):
			box(x+5,9+i*10,20,4,"111a27")
	for y in [13,26,74,86]:
		box(0,y,640,11,"0a1625")
		box(0,y,640,3,"465968")
		for x in range(7,640,66):
			box(x,y-3,6,17,"243344")
			box(x,y-2,2,13,"637076")
	for x in [15,134,222,401,499,617]:
		box(x-4,0,18,114,"0d1624")
		box(x-2,0,3,111,"48526b")
		lamp(x+4,59,Color("fc3e36"))
	for x in range(268,378,8):
		box(x-4,0,7,114,"5b4035")
		box(x-3,1,1,110,"ad7851")
	for x in [256,375]:
		box(x,0,12,115,"15172a")
		box(x+2,0,3,115,"9a5e41")
	for i in range(3):
		draw_arc(Vector2(320,66),20+i*6,0,TAU,8,Color("eba264"),1.4)
	for i in 25:
		box(319+sin(i*0.41)*7,42+i*2,4,3,"f3ab5b")
	box(319,0,2,110,"151725")
	girder(0,101,650)

func ruins() -> void:
	for i in range(56):
		box(-3,i*2,650,2,Color("131a30").lerp(Color("844343"),i/56.0))
	for x in [28,75,130,534,583,616]:
		glow(x,94,110,Color("ff5c1f"),0.65)
		for i in range(16):
			box(x+i*2,67+rng.randi_range(0,30),2,50,"fa773c")
		var y := rng.randi_range(7,65)
		box(x,y,26,115-y,"333044")
		for j in [3,8,13,18,23]:
			box(x+j,y+5,1,111-y,"825f53")
		box(x-5,y,36,6,"50404c")
		box(x-7,y+1,40,1,"9b7464")
		box(x-4,99,34,13,"60444a")
	for side in [-1,1]:
		for i in 124:
			var y := roundi(12+0.004*(i-91)*(i-91))
			box(320+side*(i+7),y,2,roundi(21+14*abs(sin(i*0.072))),"0a1021")
			box(320+side*(i+7),y,2,2,"52405a")
		for i in 22:
			box(319+side*(7+i*0.7),45-i,3,4,"0d1122")
		box(311+side*4,44,18,17,"0d1122")
		box(318+side*6,50,4,2,"ffbf49")
		glow(320+side*6,50,13,Color("ffab29"),0.7)

func club() -> void:
	for i in 117:
		box(-3,i,650,1,Color("5386aa").lerp(Color("ffc780"),i/116.0))
	glow(492,53,89,Color("ffecb3"),0.87)
	for j in 51:
		var x := rng.randi_range(-6,640)
		var y := rng.randi_range(34,92)
		box(x,y,17,138-y,"5b5361")
		for i in range(y+3,120,6):
			box(x+2,i,13,2,"eab57f")
	for x in range(0,648,64):
		box(x,0,6,133,"251e2d")
		box(x,0,1,133,"a5765d")
	box(0,110,640,14,"231d2c")
	box(0,122,640,241,"604032")
	for x in range(-4,644,21):
		box(x,124,19,237,"79513c")
		box(x,124,1,237,"a4734b")
	for j in 10:
		var x := 442-j*11
		box(x,124,32,156,"ffc3741b")
	box(80,143,468,88,"251c2c")
	box(80,138,468,77,"935234")
	for i in 14:
		box(84,141+i*5,456,1,"ffc68250")
	for x in [143,280,446]:
		box(x,154,12,13,"443142")
		box(x,155,10,9,"efae79")
		box(x,151,10,4,"fae1ba")
	for x in [65,123,181]:
		box(x,91,56,39,"0b1321")
		box(x+3,94,50,32,"163450")
		for i in 11:
			box(x+6,96+i*2,rng.randi_range(7,40),1,"60badd")
		box(x+22,128,11,11,"181528")
	box(327,174,111,3,"d2eaf4")
	box(433,173,27,5,"242438")
	box(432,170,3,10,"e6bc60")
	glow(462,108,130,Color("ffb96c"),0.33)

func tiles() -> void:
	box(14,108,612,210,"0c1327")
	for y in 8:
		for x in 25:
			var u := 20+x*24
			var v := 113+y*24
			var k := rng.randf()*0.125+0.14*((x+y)%2)
			var base := Color("233451").lerp(Color("4b6980"),k)
			if y==0 or y==7 or x==0 or x==24:
				base = base.darkened(0.23)
			box(u,v,24,24,base.darkened(0.28))
			box(u+1,v+1,23,22,base)
			box(u+1,v+1,22,1,base.lightened(0.108))
			box(u+1,v+2,1,20,base.lightened(0.048))
			box(u+3,v+21,20,2,base.darkened(0.104))
			for j in 4:
				box(u+rng.randi_range(2,17),v+rng.randi_range(3,20),rng.randi_range(1,6),1,base.lightened(rng.randf_range(-0.06,0.06)))
			if rng.randf() < 0.13:
				var kx := rng.randi_range(6,15)
				for j in rng.randi_range(3,8):
					box(u+kx+j,v+j*2,1,3,base.darkened(0.26))
	for x in [29,610]:
		box(x,121,1,175,"bd92685c")
	for y in [122,295]:
		box(29,y,582,1,"b3a06e77")
		for i in range(32,614,48):
			box(i-1,y-1,4,3,"cf9e62")
			box(i,y-2,2,5,"f0c685")
	for rad in [39,44,50]:
		for i in 360:
			var p: Vector2 = Vector2.RIGHT.rotated(deg_to_rad(i))*rad
			box(320+p.x,209+p.y,1,1,"7dc5d948" if rad!=44 else "ffbc6448")
	for i in 8:
		var d := Vector2.RIGHT.rotated(i*PI/4)
		for k in 16:
			var v := Vector2(320,209)+d*(18+k)
			for s in [-1,1]:
				var z: Vector2 = v+s*d.orthogonal()*(8-abs(k-8))*0.6
				box(z.x,z.y,2,2,"72c2d83c")
		var dotp := Vector2(320,209)+d*44
		box(dotp.x-1,dotp.y-1,3,3,"cda0669c")
	for i in 180:
		var x := rng.randi_range(25,610)
		var y := rng.randi_range(119,302)
		if x>120 and x<520 and y>135 and y<281 and i%9:
			continue
		box(x,y,3,1,"c7895a65")
		box(x+2,y-1,1,1,"ffb49b78")

func _draw() -> void:
	rng.seed = 1173
	box(-4,-4,648,369,"0a1123")
	match place:
		"ruins","rhine": ruins()
		"club":
			club()
			return
		"mill": factory()
		_: underground()
	tiles()
	for x in [9,620]:
		box(x,110,12,209,"0f1726")
		box(x+2,111,3,207,"465365")
		for y in [133,204,279]:
			lamp(x+5,y,Color("ff7844"))
	box(0,306,640,61,"0d1529")
	for x in range(0,648,32):
		box(x,306,31,9,"303953")
		box(x,307,31,2,"56627b")
		for k in 6:
			box(x+4+k*4,317,2,34,"191f32")
		if x%128==0:
			lamp(x+12,315,Color("ff8e48"))
	for x in [22,100,517,618]:
		glow(x,113,86,Color("ff8134"),0.28)
	if place=="mill":
		for i in 115:
			box(rng.randi_range(39,599),rng.randi_range(117,298),rng.randi_range(2,17),1,"8dbbef1f")
	if place in ["valve","judgement"]:
		for i in 9:
			draw_line(Vector2(40+i*56,112),Vector2(150+i*56,308),Color("ff453d99"),1.0)
			draw_line(Vector2(150+i*56,112),Vector2(40+i*56,308),Color("ff453d89"),1.0)
		lamp(463,108,Color("ff3022"))
