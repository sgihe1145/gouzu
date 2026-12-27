extends "res://art/pier.gd"
## The stage is rendered once at 640x360. During encounters the same set forms
## the rear wall of the original arena, so telegraphs stay on a clean floor.
var fighting := false
var mood := ""

func _draw() -> void:
	if place in ["ruins","rhine","courtyard","mill","hall","club","valve","judgement"]:
		super._draw()
		return
	rng.seed=abs(place.hash())
	box(0,0,640,360,"0f182b")
	if fighting: draw_set_transform(Vector2.ZERO,0,Vector2(1,0.59))
	match place:
		"blank": box(0,0,640,360,"fff2d6")
		"throne","foundry": furnace()
		"cemetery","school","forest","estate": woodland()
		"city","dragonbridge","oldtown","twins","terrace","bridge","alley","arcade": old_city()
		"viaduct","inverted","altar","road","river","underpass": overpass()
		"glacier","icegate","helipad": alps()
		"light","prism","vault": white_tower()
		"karst","market","hydro","cave","forge","canal","drain","cellar","auction": karst()
		"safehouse","inn","map","cell": quarters()
		"garage","van","dust","shaft","lab": metal()
		"jet","heli": airborne()
	if not fighting: return
	draw_set_transform(Vector2.ZERO)
	tiles()
	var hue := Color("638fb1")
	if place in ["helipad","icegate","glacier","lab","prism","light","vault"]: hue=Color("78cbef")
	if place in ["forest","estate","river"]: hue=Color("4b8d7b")
	if place in ["foundry","throne"]: hue=Color("b35837")
	if place in ["inverted","altar","viaduct"]: hue=Color("8560bc")
	box(18,111,604,194,Color(hue,0.14))
	for x in [12,627]:
		box(x-4,103,9,211,"0c1426")
		box(x-1,112,3,188,hue.darkened(0.33))
		for y in [124,208,289]: lamp(x,y,hue)
	box(0,305,640,55,"0b1628")
	girder(0,306,645)
	for x in range(18,642,40):
		box(x,318,25,42,"142337")
		box(x,320,25,2,hue)
		if x%80==18: glow(x+12,320,30,hue,0.31)

func ramp(y:int,h:int,first:String,last:String) -> void:
	for i in range(0,h,2):
		box(0,y+i,640,2,Color(first).lerp(Color(last),float(i)/h))

func ground(y:int,base:String,light:String,wet:=false) -> void:
	var col:=Color(light)
	for k in range(y,360,3):
		box(0,k,640,3,Color(base).lerp(Color("090f20"),float(k-y)/(376-y)))
	for i in 480:
		var x:=rng.randi_range(0,639)
		var v:=rng.randi_range(y,334)
		box(x,v,rng.randi_range(3,23 if wet else 8),1,Color(col,rng.randf_range(0.05,0.19)))
	if wet:
		for u in [89,267,457,589]:
			for i in 35:
				box(u+rng.randi_range(-23,18),y+i*3,rng.randi_range(1,23),1,Color(col,0.33-0.008*i))
	else:
		for i in range(-8,9):
			draw_line(Vector2(320+i*35,y),Vector2(320+i*88,357),Color(col,0.1),1.5)
		for k in [1,8,17,31,53,84,128]:
			box(0,y+k,640,1,Color(col,0.19))

func pine(x:int,y:int,h:int,c:Color,snow:=false) -> void:
	box(x-2,y-h,4,h,c.darkened(0.27))
	for i in 5:
		var yy:int=y-h+i*h/7
		var w:int=maxi(3,int(h*(0.09+0.023*i)))
		for j in w:
			var u:=j+rng.randi_range(0,2)
			box(x-u,yy+j,2*u+2,3,c)
			if snow and j>1:
				box(x-u+1,yy+j,mini(j+1,6),2,c.lightened(0.38))
				if j%2==0: box(x+u-4,yy+j,5,1,c.lightened(0.26))

func skyline(y:int,lit:bool) -> void:
	for layer in 2:
		for j in 36:
			var x:=j*19+rng.randi_range(-7,4)
			var h:=rng.randi_range(22,96)-layer*18
			box(x,y-h,23,h,["344765","1e2b47"][layer])
			for r in range(y-h+4,y-4,7):
				if rng.randf()>0.3:
					box(x+3,r,rng.randi_range(6,17),2,("ffbe7396" if lit else "82abcd8f"))
			if j%3==0:
				box(x+5,y-h-6,11,6,"1c263b")
				box(x+7,y-h-10,2,4,"1b273f")

func clockface(p:Vector2,r:float,col:Color) -> void:
	for k in [0.78,0.87,1.0]:
		draw_arc(p,r*k,0,TAU,60,Color(col,0.72),1.0)
	for j in 60:
		var v:=Vector2.RIGHT.rotated(j*PI/30)
		draw_line(p+v*r*0.98,p+v*r*(0.80 if j%5==0 else 0.92),col,1.6 if j%5==0 else 1.0)
	draw_line(p,p+Vector2(0.45,-0.35)*r,col,3)
	draw_line(p,p+Vector2(-0.18,-0.72)*r,col,2)
	draw_circle(p,4,col)

func chain(x:int,y:int,count:int,slant:int,col:Color) -> void:
	for i in count:
		var w:=3 if i%2==0 else 6
		var u:=x+i*slant
		box(u-w/2,y+i*8,w,10,col)
		box(u-w/2+1,y+i*8+1,w-2,8,"10121f")
		box(u-w/2,y+i*8+1,1,7,col.lightened(0.26))

func furnace() -> void:
	var throne:=place=="throne"
	ramp(0,198,"080d20","a2452b" if throne else "63303a")
	for i in 6:
		var x:=i*121-19
		box(x,0,68,186,"181529")
		for y in range(0,168,21):
			box(x-1,y,70,4,"402735")
			box(x+2,y+2,3,2,"b87140")
		for u in 4:
			box(x+8+u*14,76,8,102,"602139")
			box(x+10+u*14,79,4,97,"ff8035")
		glow(x+32,145,76,Color("ff4815"),0.69)
	if throne:
		for i in 4:
			var c:=Color("764436").darkened(0.15*i)
			draw_circle(Vector2(320,126),109-i*6,c)
			box(211+i*6,126,218-i*12,68,c)
		draw_circle(Vector2(320,126),84,"080d1b")
		box(236,126,168,70,"080d1b")
		clockface(Vector2(320,123),78,Color("c2773f"))
		for i in 9:
			box(300-i*12,149+i*5,40+i*24,7,"331e2a")
			box(300-i*12,149+i*5,40+i*24,1,"f99f51")
		for i in range(-4,5):
			var x:=320+i*13
			box(x-5,80+abs(i)*10,10,84-abs(i)*10,"100f1d")
			box(x-4,80+abs(i)*10,2,82-abs(i)*10,"995039")
		for x in [98,197,444,543]:
			chain(x,-10,19,3 if x<300 else -3,Color("886048"))
		glow(320,135,100,Color("ff7139"),0.42)
	else:
		girder(0,76,648)
		for i in range(0,640,11):
			box(i,62,2,16,"151828")
		box(0,61,640,2,"202133")
		for x in [43,206,403,582]:
			box(x,0,10,188,"121425")
			chain(x+17,-2,12,0,Color("87554a"))
			lamp(x+5,93,Color("eb6145"))
	ground(184,"4f3032","ffa869",true)
	for x in [2,615]:
		box(x,113,22,144,"101322")
		box(x+6,120,3,137,"734646")

func mountains(y:int,bright:=false) -> void:
	for n in 3:
		var c:=Color(["7689b1","4b6084","283e61"][n])
		if not bright: c=c.darkened(0.25)
		for i in 6:
			var x:=i*120-32+rng.randi_range(-25,33)
			var h:=rng.randi_range(59,128)-n*18
			for k in range(-h,h+1,2):
				var u:=absi(k)
				var top:=y-h+u+rng.randi_range(-2,2)+roundi(2*sin((x+k)*0.24))
				var tone:=c.lightened(0.19) if k<0 else c
				box(x+k,top,2,maxi(2,y-top),tone)
				if u<h*0.42+sin(k*0.29)*4:
					box(x+k,top,2,maxi(1,int(h*0.17-u/3.0)+rng.randi_range(-2,4)),c.lightened(0.61 if k<0 else 0.3))

func woodland() -> void:
	var morning:=place in ["cemetery","school"]
	ramp(0,198,"536d9b" if morning else "081529","ffca93" if morning else "516f82")
	if morning:
		glow(431,80,144,Color("ffe992"),0.62)
		draw_circle(Vector2(431,80),19,Color("fff2bf"))
		if place=="school":
			skyline(160,false)
			box(104,66,431,124,"a96651")
			box(98,61,443,9,"eed1a6")
			for y in [77,112,147]:
				for x in range(118,526,29):
					box(x,y,21,26,"e8c9a4")
					box(x+2,y+2,17,21,"678697")
					box(x+9,y+2,2,21,"d8c5b0")
			box(289,141,64,58,"673c39")
			box(284,140,74,7,"eec6a5")
			clockface(Vector2(320,83),21,Color("feefd9"))
		else:
			mountains(163,true)
	else:
		mountains(152)
		if place=="estate":
			box(155,91,324,92,"292436")
			for i in 19:
				arch(164+i*16,119,10,24,i%3!=1)
			tower(191,77,25)
			tower(454,74,24)
			tower(318,55,32)
	for n in 2:
		for i in 27:
			var x:=i*25+rng.randi_range(-7,7)
			if place in ["school","estate"] and x>114 and x<514: continue
			pine(x,181+n*9,rng.randi_range(47,129),Color(("375e53" if morning else "1c3841") if n==0 else ("1e3f40" if morning else "102638")))
	ground(185,"6c5146" if morning else "213345","fbb979" if morning else "85b9ac",true)
	if place=="cemetery":
		for x in [74,136,198,335,510,572]:
			var h:=60 if x==335 else rng.randi_range(24,43)
			box(x-16,196-h,32,h,"596576")
			box(x-11,191-h,22,6,"778496")
			box(x-19,193,38,5,"a69885")
			box(x-11,198-h,21,h-10,"333d50")
			if x==335:
				for j in 3: box(x-2,147+10*j,4,6,"eac891")
				for i in 7:
					box(x+12+i*4,194+sin(i*3.2)*3,5,4,"fdf0ce")
			else: box(x-2,204-h,4,8,"c8a784")
	for x in [20,78,561,622]: pine(x,237,267 if x<56 or x>610 else 173,Color("111d2c" if not morning else "162d34"))
	for j in 55:
		box(rng.randi_range(0,639),rng.randi_range(202,275),rng.randi_range(5,16),1,"bda67937")
	if place=="forest":
		for x in [118,495]:
			for d in [-1,1]: box(x+14*d,99,5,92,"161c2c")
			box(x-25,72,55,37,"2b2a30")
			box(x-31,70,66,5,"151928")
			box(x-20,79,46,14,"47373a")
			lamp(x+2,87,Color("ff9849"))

func fence(y:int) -> void:
	for x in range(0,640,13):
		box(x,y,3,34,"111a2e")
		box(x,y,1,30,"5d6580")
	for h in [0,14,31]:
		box(0,y+h,640,4,"171e37")
		box(0,y+h,640,1,"7583a0")

func streetlight(x:int,y:int,high:=69) -> void:
	box(x-3,y-high,6,high,"131b2d")
	box(x-2,y-high+10,1,high-11,"8a7462")
	box(x-8,y-high-7,16,16,"0a1122")
	box(x-5,y-high-4,10,11,"f1a557")
	box(x-3,y-high-3,6,8,"ffe198")
	box(x-10,y-high-8,20,3,"131528")
	box(x-5,y-high-12,10,4,"141b2a")
	glow(x,y-high,62,Color("ffad52"),0.79)

func old_city() -> void:
	var dawn:=place in ["oldtown","city","terrace"]
	ramp(0,187,"394b75" if dawn else "101a35","fabc92" if dawn else "956181")
	mountains(132,dawn)
	for n in 13:
		var x:=n*52-18
		var y:=rng.randi_range(103,138)
		var col:Color = Color(["b98872","b29c8b","807b91","ce9f79"][n%4]).darkened(0.18 if dawn else 0.51)
		box(x,y,54,182-y,col)
		for j in 21:
			box(x+24-j*1.4,y-19+j,j*2.8+4,2,"542c41")
			box(x+23-j*1.4,y-20+j,2,2,"e4936c")
		box(x+33,y-22,6,12,"49243b")
		box(x-2,y,56,3,"28213a")
		for j in range(y+7,164,19):
			for xx in range(x+5,x+49,11):
				box(xx,j,7,12,"27223b")
				if rng.randf()<0.45:
					box(xx+1,j+2,5,8,"eba15a")
					box(xx+2,j+2,1,7,"ffdd8d")
	tower(199,86,17)
	clockface(Vector2(199,99),10,Color("ffc77d"))
	ground(173,"43405b","ffcb95",true)
	if place in ["twins","bridge"]:
		ramp(0,163,"07172f","3e4e73")
		skyline(167,true)
		for side in 2:
			var x:=159+side*209
			var c:=Color("b7daed" if side==0 else "192031")
			for k in range(14,177,5):
				var u:=x+int((176-k)/11.0)
				box(u,k,105,6,c.darkened(0.16))
				box(u,k,16,6,c.darkened(0.43))
				box(u+19,k,83,2,"e2f7ff" if side==0 else "4a5c78")
				if k%15==4: box(u+91,k,8,2,"ff7256")
			for y in [20,124]: lamp(x+51,y,Color("d9f7ff" if side==0 else "ff6745"))
		girder(252,39,144)
		box(264,34,115,7,"617f98")
		box(266,36,110,2,"c7ced2")
		glow(203,90,117,Color("8db4ff"),0.4)
	if place=="bridge":
		for x in range(0,641,72):
			box(x,0,9,184,"131d30")
			box(x+4,0,1,184,"a4c5d4")
		box(0,46,640,3,"182744")
		box(0,173,640,10,"0e1929")
		ground(183,"334668","c1edff")
	if place in ["city","dragonbridge","terrace","twins"]:
		fence(164)
		for x in [83,542]: streetlight(x,199,85)
	if place=="dragonbridge":
		for side in [-1,1]:
			draw_set_transform(Vector2(320+side*208,187),0,Vector2(-side,1))
			box(-30,-35,60,48,"3d4456")
			box(-34,-38,68,9,"77858b")
			for j in 4: box(-33,-32+j*10,66,2,"242d45")
			for j in 41:
				box(-34+j,-93+j*0.8,6,15+j*0.44,"193b44")
				box(-34+j,-93+j*0.8,6,2,"568581")
			for j in 25:
				box(j,-51-j*1.4,11,20,"234749")
				box(j+8,-46-j*1.4,3,15,"437166")
			box(16,-84,29,10,"35655f")
			box(21,-81,4,2,"ffe8a4")
			for i in 8: box(16-i,-84-i,6,2,"506d6d")
			box(4,-50,36,12,"243943")
			draw_set_transform(Vector2.ZERO)
	if place in ["oldtown","alley","arcade"]:
		for side in [-1,1]:
			for i in 4:
				var xx:int=320+side*(160+i*64)-31
				box(xx,38-i*17,69,171+i*25,"1a2033")
				for j in 5:
					arch(xx+16,48-i*17+j*32,26,22,(i+j)%3==0)
				box(xx+12,16,4,193+i*7,"3a4057")
				box(xx,102,67,5,"544259")
			streetlight(320+side*116,199,71)
		if place=="arcade":
			box(0,0,640,43,"0e182a")
			for x in range(0,640,48): box(x,43,46,7,"946a51")
			for x in [105,535]: box(x,52,24,155,"423240")
		if place=="alley":
			box(0,0,640,360,"06142a47")
			for i in 45:
				box(rng.randi_range(120,493),rng.randi_range(186,242),rng.randi_range(3,20),1,"5c9abd78")

func overpass() -> void:
	var dream:=place in ["inverted","altar"]
	ramp(0,186,"190f30" if dream else "08172a","815680" if dream else "475472")
	glow(365,86,90,Color("a3b6ed"),0.56)
	draw_circle(Vector2(365,86),20,Color("d7ecff"))
	skyline(167,true)
	if dream:
		draw_set_transform(Vector2(0,166),0,Vector2(1,-1))
		skyline(166,false)
		draw_set_transform(Vector2.ZERO)
		box(0,0,640,166,"39145055")
	for x in [28,169,459,596]:
		box(x,104,16,91,"152034")
		box(x+3,104,3,84,"4a435d")
		box(x-7,94,30,16,"272b40")
		for i in 13:
			box(x-i,96-i*1.8,1+i*2+16,2,"111426")
	girder(0,74,648)
	for j in range(0,640,42):
		box(j,64,2,14,"2d3047")
		box(j,63,22,1,"cf8e6d")
	if place=="underpass":
		box(0,0,640,59,"0a101e")
		for x in [64,222,338,496,595]: lamp(x,64,Color("d6ae78"))
	if place=="river":
		ground(168,"223249","93b9cf",true)
		for x in [45,522]:
			truck(x,166,false)
	else:
		ground(188,"262e48" if not dream else "352342","7998cc",true)
		fence(157)
		for x in [51,142,495,589]:
			streetlight(x,193,78)
		for x in range(0,640,58):
			box(x,219,31,3,"ebe1c95c")
	if place=="road":
		truck(399,188,false)
		truck(147,200,false)
	if dream:
		var p:=Vector2(320,116)
		draw_circle(p,75,Color("1a1231ed"))
		clockface(p,68,Color("cd9eff"))
		for i in 4:
			var v:=Vector2.RIGHT.rotated(i*2.3)
			draw_line(p+v*29,p+v*96,Color("141123"),3.0)
			draw_line(p+v*60,p+v*56+v.orthogonal()*21,Color("141123"),2.0)
		glow(320,115,110,Color("945de1"),0.35)
		if place=="altar":
			for i in 5: box(260-i*10,162+i*7,120+i*20,6,"935d8d")
			for x in [182,446]: chain(x,-10,21,0,Color("644472"))

func truck(x:int,y:int,cold:bool) -> void:
	var color:=Color("9bb8d0" if cold else "101a2a")
	box(x,y-32,78,27,color)
	box(x+5,y-38,65,9,color)
	box(x+7,y-35,21,12,"577387")
	box(x+32,y-35,30,12,"405275")
	box(x-8,y-22,21,14,color)
	box(x-8,y-20,7,5,"ffdcad")
	box(x+75,y-18,4,5,"fe4442")
	if cold:
		box(x+35,y-58,80,54,"485d7a")
		box(x+35,y-58,80,3,"87a3bf")
		for i in range(39,111,7):box(x+i,y-54,3,47,"647f98")
		box(x+39,y-30,75,5,"1f526d")
	for j in [12,87 if cold else 60]:
		draw_circle(Vector2(x+j,y-6),9,Color("0b1020"))
		draw_circle(Vector2(x+j,y-6),4,Color("46516a"))
	glow(x-6,y-18,25,Color("ffac60"),0.37)

func chopper(x:int,y:int) -> void:
	box(x-82,y-56,144,3,"141a29")
	box(x-9,y-56,6,17,"0d1b29")
	box(x-20,y-47,39,8,"395470")
	box(x-44,y-39,69,29,"1e2e43")
	box(x-43,y-35,53,12,"4a7182")
	box(x-44,y-26,69,3,"beb16c")
	box(x-53,y-31,11,20,"162337")
	box(x-57,y-23,8,10,"1c2539")
	for i in 8:
		box(x-52+i,y-31-i,3,i+5,"58a293")
	box(x-11,y-35,3,16,"212c38")
	box(x+20,y-35,82,9,"2d374e")
	for i in 24:
		box(x+78+i*0.45,y-34-i,14-i*0.4,2,"192337")
	box(x+89,y-57,5,2,"fc4a42")
	for j in range(3):
		var p:=Vector2(x+86,y-36)
		draw_line(p,p+Vector2.RIGHT.rotated(j*TAU/3.0+0.38)*16,Color("0d1726"),3)
	for k in [-33,11]:box(x+k,y-11,3,10,"172332")
	box(x-47,y-3,76,3,"0f1929")
	glow(x-30,y-29,15,Color("83ffd4"),0.45)

func alps() -> void:
	ramp(0,189,"090e24","4f82ac")
	for i in 94:
		box(rng.randi_range(0,640),rng.randi_range(0,120),2,1,"e6f5ffbf")
	glow(147,57,73,Color("b0ccff"),0.55)
	draw_circle(Vector2(147,57),16,Color("deebff"))
	mountains(172,true)
	for j in 65:
		var x:=j*10
		var h:=rng.randi_range(15,83)
		if place=="helipad":
			pine(x,194,h,Color("182942"),true)
		else:
			var r:=absf(x-320.0)/320.0
			h+=int(67*r)
			var col:=Color("21396a").lerp(Color("57749c"),rng.randf())
			box(x,184-h,13,h,col)
			box(x+3,184-h,8,h*0.62,col.lightened(0.22))
			for i in range(12):
				box(x+i,184-h-i*1.35,2,14,"88b7d2")
	ground(182,"8ba3be","d9f2ff",true)
	for i in 42:
		box(rng.randi_range(0,638),rng.randi_range(184,263),rng.randi_range(7,53),2,"d7eaff62")
	if place=="icegate":
		for i in range(6):
			var w:=118-i*9
			box(320-w,26+i*6,w*2,163-i*6,"13213c" if i%2==0 else "536984")
		box(278,60,84,127,"0d203d")
		ramp_gate(308,62,24,124)
		for side in [-1,1]:
			for j in range(0,69,11):
				var u:int=320+side*(38+j)
				box(u,67,4,117,"152442")
				box(u+1,67,1,117,"5a94bb")
			for y in [60,169]:
				lamp(320+side*94,y,Color("81dafa"))
			box(320+side*26,61,3,125,"80e5ff")
			for i in range(9):
				box(320+side*120-18+i,181+i,35,1,"b4d4ef")
		glow(320,123,114,Color("008cff"),0.72)
		box(308,188,24,53,"84dbff62")
	elif place=="helipad":
		box(0,178,640,70,"29394e")
		for n in [0,1]:
			box(195+238*n,177,4,73,"dcbd7e")
			for j in 4: lamp(47+545*n,181+j*15,Color("db7048"))
		chopper(325,193)
	else:
		for i in 13:
			var x:=rng.randi_range(-8,583)
			var y:=rng.randi_range(207,278)
			for j in 43: box(x+j,y-j*0.17+sin(j*0.26),2,2,"c2dcf5")
	for x in [0,558]:
		for j in range(0,84,2):
			box(x+j,214-30*sin(j*0.034),2,64,"294365")
			box(x+j,214-30*sin(j*0.034),2,6,"a1c8eb")

func ramp_gate(x:int,y:int,w:int,h:int) -> void:
	for i in w:
		var c:=Color("208cd1").lerp(Color("c4fbff"),1-absf(i*2.0/w-1))
		box(x+i,y,1,h,c)

func white_tower() -> void:
	if place=="vault":
		ramp(0,195,"071120","627494")
		for i in range(0,640,60):
			box(i,0,3,183,"0c1a2b")
			box(i+3,0,2,179,"9bbcf44f")
		for x in [60,180,408,528]:
			box(x,19,52,151,"445877")
			box(x+9,20,35,147,"1a2f4b")
			box(x+12,21,4,141,"9de3ee")
			glow(x+10,78,76,Color("a3ddff"),0.29)
		box(228,33,184,158,"101c32")
		for x in [236,321]:
			box(x,42,83,139,"344867")
			box(x+2,44,1,135,"81a4b9")
			box(x+7,44,6,135,"385577")
			box(x+74,45,8,135,"263451")
		if mood in ["blackout","time","drop","alarm"]:
			box(266,45,108,143,"101223")
			box(270,46,100,4,"ff774f")
			glow(316,65,80,Color("e24938"),0.44)
		ground(182,"344562","b3f0ff")
		box(290,130,60,64,"172137")
		box(287,130,66,6,"a6cae9")
		box(298,92,44,38,"79c8e340")
		for x in [297,342]: box(x,89,2,40,"b5e7ff")
		box(297,90,46,2,"b5e7ff")
		box(301,119,38,11,"981d3e")
		box(310,119,20,6,"50182d")
		glow(320,113,46,Color("d5eaff"),0.42)
		return
	ramp(0,186,"5b7ea2","fcf4e8")
	for x in range(10,638,79):
		box(x,0,52,184,"526e91")
		box(x+4,0,42,181,"89bcdf")
		for i in 13:
			box(x+3+i*3,20+i*3,4,68,"b5e8ff")
		for y in [70,152]:box(x+1,y,49,3,"f6e3c5")
	if place=="light":
		for h in [10,69,124]:
			box(0,h,640,12,"50638b")
			box(0,h-1,640,7,"f5e9d9")
			box(0,h-20,640,3,"f4e8d3")
			for i in range(0,641,14): box(i,h-19,2,21,"fff3de")
		for x in [63,207,411,553]:
			box(x,0,27,185,"bec5ce")
			box(x+1,0,6,182,"ffffed")
			box(x+19,0,5,182,"8094b3")
			for h in [62,74,165,174]:
				box(x-5,h,37,7,"838fa6")
				box(x-5,h,37,3,"e0be83")
	else:
		for i in 15:
			var x:=i*45
			var k:=int(abs(sin(i*1.52))*8)
			var y:=32+k
			box(x,y,43,180-y,"203356")
			box(x+3,y+2,37,177-y,"406e97")
			box(x+4,y+3,35,175-y,"8fc7e6")
			for j in 34:
				box(x+4+j,y+5+j*1.4+k,1,46,"c0edfd")
				box(x+4+j,y+63+j*1.4,1,8,"eeffff")
				box(x+4+j,y+120-j*1.7,1,12,"f5d7e657")
		for j in range(5):
			draw_line(Vector2(2,74+j*19),Vector2(638,163-j*22),Color("ed85fc91"),1.4)
	ground(179,"8b9eb7","fffee6")
	for x in [44,581]:
		glow(x,83,78,Color("e5fcff"),0.65)
	if place=="prism":
		var center:=Vector2(320,102)
		draw_colored_polygon([center+Vector2(-26,0),center+Vector2(0,-44),center+Vector2(27,0),center+Vector2(0,43)],Color("36588b"))
		draw_colored_polygon([center+Vector2(-24,0),center+Vector2(0,-43),center+Vector2(0,41)],Color("afe4e7"))
		glow(320,102,80,Color("8eacff"),0.64)
		box(318,98,4,9,"fcffff")

func karst() -> void:
	var ore:=place in ["market","auction","forge"]
	ramp(0,193,"0b1125","703232" if ore else "24576c")
	for layer in 2:
		for x in range(0,660,23):
			var h:=rng.randi_range(21,87)-layer*13
			var c:=Color("211a29" if ore else "122239").darkened(layer*0.32)
			for j in range(0,28,2):
				var d:=int(h*(1.0-absf(13.0-j)/20.0))
				box(x+j,0,2,d,c)
				if layer==0: box(x+j,d,2,2,c.lightened(0.15))
	for x in [0,77,143,480,537,619]:
		for j in range(34):
			var w:=roundi(23+sin(j*0.23)*6+rng.randi_range(-2,3))
			box(x-w,28+j*5,w*2,7,"261f32" if ore else "1a3040")
			box(x+12,28+j*5,w-10,5,"503849" if ore else "2d4c5a")
	ground(182,"31263a" if ore else "14384a","f7a971" if ore else "62c6ce",true)
	if ore:
		for i in range(636):
			if i%2==0: box(i,48+sin(i*0.023)*21,2,2,"110e1d")
			if i%64==28:
				var y:=roundi(60+sin(i*0.023)*21)
				box(i-1,y-13,2,9,"2a1425")
				box(i-8,y-6,17,17,"9d2636")
				box(i-5,y-6,11,17,"ed5e3d")
				box(i-3,y-4,7,13,"ffba6d")
				box(i-5,y+12,11,3,"401c27")
				glow(i,y,49,Color("ff752e"),0.62)
		if place=="market":
			for i in 5:
				var x:=i*128+5
				box(x,93,118,83,"33182c")
				for k in 12:
					box(x+k*10,94,11,16,"8f2843" if k%2==0 else "cd744b")
					box(x+4+k*10,156-rng.randi_range(0,7),6,17,"8b6255")
					box(x+6+k*10,147-rng.randi_range(0,4),2,7,"f9a461")
				box(x-1,157,120,25,"764039")
				box(x-1,157,120,5,"c58a53")
				lamp(x+9,127,Color("ffb647"))
		if place=="forge":
			box(227,76,185,107,"231d27")
			for x in range(230,402,21): box(x,82,15,70,"52383b")
			box(244,88,147,87,"241b29")
			for x in [81,491]:
				box(x,67,83,107,"391c27")
				box(x+10,77,65,87,"722139")
				box(x+24,95,37,58,"ff6633")
				glow(x+43,117,78,Color("ff6d27"),0.89)
			for i in 4:
				box(265,96+14*i,112,4,"839cb0")
				box(265,96+14*i,31,5,"764c41")
				box(297,93+14*i,3,11,"ffc66e")
		if place=="auction":
			for i in 6:box(220-i*12,150+i*6,200+i*24,5,"af5940")
			box(303,109,35,45,"251434")
			box(299,105,42,5,"f1b773")
			for x in [312,327]:
				box(x,83,5,22,"aff8e2")
				glow(x,94,22,Color("37ded2"),0.91)
	elif place=="cellar":
		for y in [53,98,142]:
			box(0,y+38,640,8,"634538")
			for x in range(12,640,46):
				draw_circle(Vector2(x,y+17),21,Color("211927"))
				draw_circle(Vector2(x,y+17),18,Color("735040"))
				draw_circle(Vector2(x,y+17),15,Color("493040"))
				for k in [-8,-2,4,10]:box(x+k,y+7,1,21,"855745")
				box(x+1,y+17,3,3,"b39867")
		for x in [57,338,559]:lamp(x,75,Color("d5a658"))
	elif place=="hydro":
		girder(0,78,648)
		for x in [120,320,520]:
			box(x-20,7,42,149,"325477")
			box(x-10,6,10,149,"779ebc")
			draw_circle(Vector2(x,127),46,Color("233751"))
			for i in 12:
				var v:=Vector2.RIGHT.rotated(i*PI/6)
				draw_line(Vector2(x,128)+v*9,Vector2(x,128)+v*40,Color("8cc5cf"),6)
			lamp(x,127,Color("ff993d"))
	elif place=="cave":
		for x in [44,218,474]:truck(x,176,true)
		for x in [86,309,536]:
			chain(x,-2,8,0,Color("584653"))
			lamp(x,65,Color("dafaff"))
	elif place in ["drain","canal"]:
		for x in [107,319,535]:
			draw_circle(Vector2(x,155),76,Color("354664"))
			draw_circle(Vector2(x,155),67,Color("101a32"))
			for k in range(-50,60,14):box(x+k,120,3,68,"314157")
			lamp(x,88,Color("a6bbc8"))
		for i in range(110):
			box(rng.randi_range(0,639),rng.randi_range(172,254),rng.randi_range(6,31),1,"5d9eb262")
	else:
		for x in [177,372]:
			for i in 11: box(x+i,176+i,90-i*2,1,"0a1526")
			streetlight(x+19,175,38)

func quarters() -> void:
	if place=="cell":
		ramp(0,188,"0b1120","233245")
		for y in range(0,186,18):
			for x in range(0,640,36):
				var off:=18 if (y/18)%2==1 else 0
				box(x+off,y,34,16,"1a2434")
				box(x+off+1,y+1,32,2,"28374b")
		box(226,34,188,62,"0b1526")
		box(232,40,176,50,"365e79")
		for x in range(244,404,20):
			box(x,34,5,62,"0e1524")
			box(x+1,36,1,58,"627b94")
		for i in 12:
			box(232-i*8,96+i*8,176+i*14,8,"71b5d814")
		box(62,146,134,38,"263144")
		box(58,142,142,7,"57657a")
		box(468,128,96,56,"1b2536")
		for x in range(474,560,14): box(x,128,4,56,"0e1422")
		glow(320,66,94,Color("73c5eb"),0.42)
		ground(184,"1d2638","76a4be")
		return
	var warm:=place in ["inn","safehouse"]
	ramp(0,188,"1a1727" if warm else "0c1729","49343e" if warm else "1d3048")
	for x in range(0,640,40):
		box(x,0,38,184,"2c212c" if warm else "162336")
		box(x+1,0,2,184,"4e3a42" if warm else "283c56")
	box(0,168,640,18,"191421" if warm else "0d1626")
	if place=="map":
		box(132,24,376,130,"0b1424")
		box(138,30,364,118,"11263c")
		for x in range(148,496,26): box(x,30,1,118,"2a5c7a66")
		for y in range(40,144,20): box(138,y,364,1,"2a5c7a66")
		var pts:=[Vector2(182,78),Vector2(246,56),Vector2(318,92),Vector2(396,62),Vector2(458,108)]
		draw_polyline(PackedVector2Array(pts),Color("74e2ff"),1.8)
		draw_line(pts[1],pts[4],Color("ff735b"),1.4)
		for p in pts:
			draw_circle(p,5,Color("ff8659"))
			draw_circle(p,2,Color("fff1be"))
		glow(320,88,120,Color("54b7e2"),0.38)
		box(196,158,248,28,"1e2a3e")
		box(192,154,256,6,"5c7794")
		ground(184,"1c273a","75c7e6")
	elif place=="inn":
		box(208,22,224,118,"1a1524")
		box(214,28,212,106,"29395d")
		skyline(134,true)
		for x in [214,318,422]: box(x,26,4,110,"3e2c32")
		box(212,78,216,4,"3e2c32")
		box(54,96,92,88,"3d282c")
		box(50,92,100,6,"8f5e48")
		lamp(99,78,Color("ffba68"))
		box(490,114,96,70,"4c3135")
		box(486,110,104,7,"b87b56")
		lamp(538,94,Color("ffc472"))
		ground(184,"422b2e","f5b97d")
	else:
		for x in [72,442]:
			box(x,26,126,94,"141827")
			box(x+5,31,116,84,"1f304c")
			for y in range(36,110,9):
				box(x+5,y,116,4,"161c2c")
				box(x+5,y+4,116,1,"7999bd55")
		box(234,34,172,118,"1a2030")
		for y in [54,84,114]:
			box(244,y,152,4,"5a566b")
			box(252,y-9,68,5,"859cb2")
			box(336,y-7,42,4,"b87e51")
		for x in [44,522]:
			box(x,136,74,48,"3a313e")
			box(x+4,142,66,4,"796a73")
			box(x+4,160,66,4,"574d59")
		lamp(320,24,Color("f7ae64"))
		ground(184,"2b2738","dba273")

func metal() -> void:
	var cold:=place=="lab"
	ramp(0,188,"1a2d40" if cold else "0b1222","7daec4" if cold else "2d3c52")
	for x in range(0,640,48):
		box(x,0,46,184,"273d52" if cold else "182234")
		box(x+2,0,3,184,"79acc4" if cold else "394962")
		box(x+41,0,3,184,"182738" if cold else "0e1524")
	girder(0,28,648)
	if place=="lab":
		for x in [104,224,416,536]:
			box(x-28,46,56,136,"1a2f46")
			box(x-22,52,44,124,"5bc4dd44")
			box(x-16,56,8,116,"bff8ff77")
			box(x-26,44,52,7,"9dc3d8")
			box(x-26,176,52,8,"5e7b94")
			glow(x,110,64,Color("6be8ff"),0.52)
		box(274,64,92,118,"21374d")
		box(282,72,76,58,"8be3f6")
		for i in 5: box(288,80+i*10,48+(i*13)%18,3,"1b4965")
		for x in [80,320,560]: lamp(x,34,Color("c8f8ff"))
		ground(182,"537189","c9f7ff",true)
	elif place=="dust":
		for x in range(16,640,64):
			box(x,0,44,184,"111624")
			box(x+4,0,36,184,"1e2638")
			for y in range(12,172,18):
				box(x+8,y,28,8,"2b344a")
				if (x+y)%36==0: box(x+32,y+2,4,3,"ff6549")
		for x in [120,320,520]:
			box(x-5,0,10,184,"0b101d")
			lamp(x,52,Color("ff6e4d"))
		glow(320,118,128,Color("a84d46"),0.38)
		ground(182,"1d2436","ff8b62",true)
	elif place=="shaft":
		box(134,0,372,186,"080e1c")
		for x in [124,504]:
			box(x,0,16,186,"263348")
			box(x+3,0,3,186,"6c7e96")
		for x in [216,232,404,420]:
			box(x,0,3,186,"4d5f78")
		for y in range(20,180,38):
			girder(140,y,360)
			lamp(142,y+6,Color("ff6845"))
			lamp(498,y+6,Color("ff6845"))
		ground(182,"162133","88a8c7")
	elif place=="van":
		box(0,0,640,188,"151d2e")
		for x in range(0,640,64):
			box(x,0,10,188,"232f45")
			box(x+2,0,2,188,"516482")
		box(164,34,312,96,"0a101d")
		box(170,40,300,84,"192d4d")
		skyline(124,true)
		for x in [224,394]: glow(x,96,42,Color("ffae5b"),0.45)
		box(18,136,136,48,"232e44")
		box(486,136,136,48,"232e44")
		box(252,140,136,36,"102236")
		for i in 4: box(262,148+i*6,74+(i*19)%40,2,"6be6ff")
		lamp(320,20,Color("84d8ff"))
		ground(184,"1c2638","7bb4d6")
	else:
		for x in [88,320,552]:
			box(x-16,36,32,148,"242f44")
			box(x-12,36,5,148,"4d5d77")
			box(x-16,134,32,16,"c49c48")
			box(x-16,142,32,4,"1b2130")
			lamp(x,44,Color("cfe8ff"))
		truck(144,186,false)
		truck(404,186,true)
		ground(184,"222c3f","a5c3dc",true)

func airborne() -> void:
	var heli:=place=="heli"
	ramp(0,224,"071124" if heli else "0c1a38","3d658a" if heli else "6e8fb8")
	for i in 70:
		box(rng.randi_range(0,639),rng.randi_range(0,115),2,1,"eef7ffaa")
	glow(492,56,82,Color("b8d8ff"),0.52)
	draw_circle(Vector2(492,56),15,Color("eaf4ff"))
	if heli:
		mountains(184,true)
		for i in 18:
			box(rng.randi_range(-20,620),rng.randi_range(138,194),rng.randi_range(44,120),rng.randi_range(8,18),"9ec2df42")
		box(0,0,640,36,"121b2d")
		box(0,0,92,360,"141e31")
		box(548,0,92,360,"141e31")
		box(92,36,6,154,"2e3e57")
		box(542,36,6,154,"2e3e57")
		box(22,126,64,62,"0b1424")
		for i in 5:
			box(28,134+i*10,48,4,"59f0b8" if i%2==0 else "ffaa59")
		glow(54,154,48,Color("64efb8"),0.38)
		ground(186,"1c273b","82c3db")
	else:
		for i in 24:
			box(rng.randi_range(-20,620),rng.randi_range(120,186),rng.randi_range(50,138),rng.randi_range(10,20),"d8e8fa4a")
		box(0,0,640,188,"1a2336")
		for x in range(44,600,92):
			box(x,46,56,74,"0d1424")
			box(x+5,51,46,64,"3a628d")
			box(x+5,88,46,27,"9bc0de")
			box(x+5,51,46,20,"1a2f52")
			box(x+12,56,8,16,"dff3ff66")
		for x in [124,320,516]:
			lamp(x,24,Color("ffdda0"))
		box(0,150,640,38,"29344b")
		ground(184,"2c374e","e3c79b")

