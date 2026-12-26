extends Node2D
const WHITE := Color("fff4d8")
const GOLD := Color("ffca79")
const FADE := Color("a1bdd2")
const TEAL := Color("74f5db")
const INK := Color("0a1329")
const help_box := Rect2(83,524,315,63)
const training_box := Rect2(83,587,315,62)
@onready var g = get_parent()
var a
var body:Font = preload("res://fonts/NotoSansSC-Medium.ttf")
var brush:Font = body
var t := 0.0

func _ready() -> void:
	if OS.get_name()=="Windows":
		var kai := SystemFont.new()
		kai.font_names = PackedStringArray(["KaiTi","楷体"])
		kai.fallbacks = [body]
		brush = kai
	else:
		var title_font := FontVariation.new()
		title_font.base_font = body
		title_font.variation_embolden = 0.48
		brush = title_font

func paginate(s: String) -> Array:
	var rows := PackedStringArray()
	var line := ""
	for ch in s:
		if ch=="\n" or body.get_string_size(line+ch,HORIZONTAL_ALIGNMENT_LEFT,-1,25).x>870:
			rows.append(line)
			line = ""
		if ch!="\n":
			line += ch
	rows.append(line)
	var results := []
	for i in range(0,rows.size(),2):
		results.append("\n".join(rows.slice(i,i+2)))
	return results

func _process(_dt:float) -> void:
	a = g.arena
	t = g.clock
	queue_redraw()

func rect(x,y,w,h,c) -> void:
	draw_rect(Rect2(x,y,w,h),c)

func line(x,y,x2,y2,c,w=1.0) -> void:
	draw_line(Vector2(x,y),Vector2(x2,y2),c,w,true)

func label(s:String,x:float,y:float,size:int,c:Color=WHITE,align:=0,font:Font=null,outline:=3,max_width:=0) -> void:
	var f := body if font==null else font
	var w := f.get_string_size(s,HORIZONTAL_ALIGNMENT_LEFT,-1,size).x
	if max_width > 0 and w > max_width:
		size = maxi(12,floori(size*max_width/w))
		w = f.get_string_size(s,HORIZONTAL_ALIGNMENT_LEFT,-1,size).x
	var pos := Vector2(roundf(x-align*w/2.0),roundf(y))
	if outline > 0:
		draw_string_outline(f,pos,s,HORIZONTAL_ALIGNMENT_LEFT,-1,size,outline,Color("041022",c.a*0.85))
	draw_string(f,pos,s,HORIZONTAL_ALIGNMENT_LEFT,-1,size,c)

func diamond(x,y,r,c) -> void:
	draw_colored_polygon([Vector2(x,y-r),Vector2(x+r,y),Vector2(x,y+r),Vector2(x-r,y)],c)

func pane(x,y,w,h,accent:Color,opacity:=0.91) -> void:
	rect(x+4,y,w-8,h,Color(INK,opacity))
	rect(x,y+4,4,h-8,Color(INK,opacity))
	rect(x+w-4,y+4,4,h-8,Color(INK,opacity))
	rect(x+5,y,w-10,1,Color(accent,0.64))
	rect(x+5,y+h-1,w-10,1,Color(accent,0.34))
	for i in [x+3,x+w-4]:
		diamond(i,y+3,3,accent)
		diamond(i,y+h-4,3,accent)

func keycap(x:int,y:int,letter:String,caption:String,accent:=WHITE,remaining:=0.0) -> void:
	var width:int = maxi(29,15+letter.length()*11)
	var c:Color = accent if remaining<=0 else FADE
	rect(x,y,width,29,Color(c,0.13))
	draw_rect(Rect2(x,y,width,29),Color(c,0.72),false,1.0)
	label(letter,x+width*0.5,y+21,15,c,1,null,0)
	var text := caption if remaining<=0 else "%.1f s" % remaining
	label(text,x+width+9,y+21,17,c,0,null,1)

func title() -> void:
	for i in 114:
		rect(i*7,0,7,720,Color("060e24",clampf(1.04-pow(i/112.0,1.63),0,0.94)))
	for i in 45:
		rect(0,720-i*5,1280,5,Color("030920",0.91*pow(1.0-i/45.0,2)))
	# Moon and wave mark.
	var p := Vector2(114,154)
	draw_arc(p,25,PI*0.87,PI*2.13,40,GOLD,2.2,true)
	for i in range(3):
		for j in 18:
			var v := Vector2(p.x-26+j*3,p.y+2+sin(j*0.41)*4+i*6)
			draw_line(v,v+Vector2(3,(sin((j+1)*0.41)-sin(j*0.41))*4),TEAL,2.0,true)
	label("G O U Z U    /    0 1",160,164,21,GOLD,0,body)
	line(87,204,507,204,Color("c5986280"))
	diamond(511,204,4,GOLD)
	label("狗族",81,334,130,Color("133c55"),0,brush,8)
	label("狗族",78,329,130,WHITE,0,brush,1)
	label("工附晨曦",353,310,49,GOLD,0,brush,4)
	var title_text:String = g.book.chapters[g.chapter].title
	label("篇章 %02d" % (g.chapter+1),95,383,20,GOLD)
	diamond(201,375,4,GOLD)
	label(title_text,224,383,23,WHITE,0,null,2,310)
	if g.book.first_open(g.completed)>0:
		label("点击左右切换章节" if g.mobile else "←  →   切换章节",94,419,16,FADE)
	var hover := Rect2(88,453,315,60).has_point(get_global_mouse_position())
	var c := WHITE if hover else GOLD
	rect(88,457,308,54,c)
	rect(92,453,300,62,c)
	draw_rect(Rect2(95,459,294,50),Color("b27e41"),false,1.0)
	diamond(121+sin(t*3)*3,484,7,INK)
	label("进入故事",149,493,25,INK,0,null,0)
	label("▶" if g.mobile else "ENTER",367,490,15,INK,2,null,0)
	label("操作说明",115,562,19,WHITE if help_box.has_point(get_global_mouse_position()) else FADE)
	label("›" if g.mobile else "H",367,562,18,FADE,2)
	label("小队养成    ·    可用 %d" % g.training.available(),115,616,19,TEAL)
	label("›" if g.mobile else "G",367,616,19,TEAL,2)
	label("试 玩 版    /    0.1",87,671,15,Color("abc0d8"))
	label("横屏触控" if g.mobile else "F11   全屏      M   音效" + ("关" if g.muted else "开"),1204,671,16,WHITE,2)
	for item in [[748,500,0],[932,598,2],[1144,502,1]]:
		var id: int = item[2]
		var x: int = item[0]
		var y: int = item[1]
		var col:Color = a.color(id)
		line(x-55,y,x-41,y,col)
		line(x+41,y,x+55,y,col)
		label(a.HEROES[id].name,x,y+9,26,col,1,body)

func dialogue() -> void:
	for j in 32:
		rect(0,720-7*j,1280,7,Color("080e23",0.89*(1.0-j/32.0)))
	var who:String = g.event.speaker
	var id:int = ["才盛杰","李鹏宇","曲以达"].find(who)
	var c:Color = a.color(id) if id>=0 else GOLD
	pane(99,510,1082,169,c,0.96)
	var xx := 145
	if id>=0:
		var icon:Texture2D = g.get_node("Pier").sprites.frames[id]
		draw_texture_rect(icon,Rect2(140,527,100,130),false)
		xx = 275
	label(who,xx,554,29,c,0,body,2,450)
	var lines = g.pages[g.page].left(int(g.typed)).split("\n")
	for i in lines.size():
		label(lines[i],xx,599+i*35,25,WHITE)
	label("点击继续" if g.mobile else "Enter  继续",1135,662,15,FADE,2)
	diamond(1150,655+sin(t*4)*3,4,c)
	label(g.caption,72,68,26,WHITE,0,null,4,940)
	label("暂停" if g.mobile else "Esc   暂停",1170,64,16,FADE,2)

func battle() -> void:
	var c:Color = a.color()
	if a.slowmo>0:
		rect(0,0,1280,720,Color("39dbeb",0.11))
		for i in 42:
			var v := Vector2.RIGHT.rotated(i*TAU/42)
			var p := Vector2(640,360)+v*Vector2(735,476)
			draw_line(p,p-v*(80+38*cos(i*127.8)),Color("a8fcff59"),1.5)
	if a.red_flash>0:
		for i in 28:
			var col := Color("ff342e",a.red_flash*(1-i/28.0))
			rect(i*4,0,4,720,col)
			rect(1276-i*4,0,4,720,col)
	pane(26,22,350,85,GOLD)
	label("第 %02d / %02d 波" % [g.wave,g.wave_count],48,52,16,GOLD)
	label(g.event.label,48,87,23,WHITE,0,null,1,275)
	label("× %d" % a.foes.size(),354,87,19,GOLD,2)
	pane(891,22,363,87,c)
	var id:int = a.active
	var icon:Texture2D = g.get_node("Pier").sprites.frames[id]
	draw_texture_rect(icon,Rect2(903,30,54,70),false)
	label(a.HEROES[id].name,970,57,25,c,0,body)
	label(a.HEROES[id].role,1051,55,15,FADE)
	label("%d / %d" % [a.hp,a.max_hp],1230,55,18,WHITE,2)
	rect(970,70,260,13,Color("354460"))
	rect(970,70,260.0*a.hp/a.max_hp,13,c if a.hp>32 else Color("ff6b58"))
	for i in 11:
		rect(970+(i+1)*260/12,70,2,13,Color("0f233599"))
	for j in 3:
		var ci:Color = a.color(j)
		var x := (834 if g.mobile else 952)+j*99
		rect(x,117,94,32,Color("081328de"))
		if j==id:
			rect(x,148,94,2,ci)
		label("%d  %s" % [j+1,a.HEROES[j].name],x+47,139,16,ci if j==id else FADE,1)
		if a.skill_cd[j]>0:
			rect(x,119,85*a.skill_cd[j]/a.HEROES[j].cooldown,2,ci)
	if a.combo>=3:
		label("%d" % a.combo,55,191,53,GOLD,0,body,5)
		label("连 击",55,217,17,WHITE)
	var guns:Array = a.foes.filter(func(e):return e.kind=="turret")
	if guns.size()>0:
		pane(447,22,388,60,Color("ff8161"))
		label("重型炼金机枪  ×  %d" % guns.size(),641,50,20,Color("ffd098"),1)
		rect(466,59,350,8,Color("4b2739"))
		var total := 0
		for e in guns:
			total += e.hp
		rect(466,59,350.0*total/(2*310),8,Color("ff7157"))
	if a.skill_banner>0:
		label(a.HEROES[a.skill_owner].skill,640,146,34,a.color(a.skill_owner),1,body,5)
	if a.waiting>0:
		label("击 退",640,318,46,GOLD,1,body,6)
	for f in a.effects:
		if f.type=="number":
			var baseline := maxf(190.0, f.p.y*2)
			label(f.msg,clampf(f.p.x*2,108,1172),baseline,int(f.size),Color(f.col,minf(1.0,f.t*4.0)),1,null,4)
	if g.mobile:
		touch_controls()
		return
	pane(53,649,1174,52,Color("597a96"),0.94)
	keycap(78,661,"WASD","移动")
	keycap(250,661,"J","连续攻击")
	keycap(423,661,"U",a.HEROES[id].skill,c,a.skill_cd[id])
	keycap(603,661,"SPACE","闪避",GOLD,a.dodge_cd)
	keycap(780,661,"Q","换人")
	keycap(929,661,"G","养成")
	keycap(1063,661,"ESC","暂停")

func modal() -> void:
	rect(0,0,1280,720,Color("03091ecc"))
	if not g.overlay.is_empty():
		pane(286,113,708,495,GOLD,0.97)
		label("战斗手册" if g.overlay=="help" else "暂 停",640,190,45,GOLD,1,body)
		var rows := [
			["WASD  /  方向键","移动，普攻自动瞄准最近的敌人"],
			["J  /  鼠标左键","按住连续攻击"],
			["U  /  鼠标右键","才盛杰突进，李鹏宇远射，曲以达控场"],
			["Q  /  1 2 3","切换同伴，生命共享，技能独立冷却"],
			["空格  /  Shift","金圈即将合拢时闪避，触发慢放、回血和反击"],
			["G  /  M  /  F11","小队养成、切换音效或全屏"]]
		if g.mobile:
			rows = [["左侧拖动","移动，攻击自动瞄准最近的敌人"],["按住普攻","连续攻击"],["点按言灵","才盛杰突进，李鹏宇远射，曲以达控场"],["换人","切换同伴，生命共享，言灵独立冷却"],["闪避","金圈合拢前闪避，触发慢放、回血和反击"],["小队养成","首胜与完美闪避获得点数，可反复调整"]]
		for i in rows.size():
			label(rows[i][0],331,251+i*44,18,TEAL)
			label(rows[i][1],513,251+i*44,18,WHITE,0,null,2,447)
		line(330,510,950,510,Color("405571"))
		if g.mobile:
			label("继续",420,561,23,TEAL,1)
			if g.state=="fight":
				label("重试本波",600,561,23,GOLD,1)
			label("返回标题",830,561,23,GOLD,1)
			return
		label("Esc   返回      " + ("R   重试本波      " if g.state=="fight" else "") + "T   标题",640,564,20,GOLD,1)
		return
	var clear:bool = g.state=="win"
	pane(353,191,574,338,GOLD)
	label("篇章完成" if clear else "行动失败",640,289,58,GOLD if clear else Color("ff856e"),1,body)
	label("击破  %d      完美闪避  %d" % [a.kills,a.perfects],640,360,22,WHITE,1)
	var action := "重试本波"
	if clear:
		action = "下一章" if g.chapter+1<g.book.chapters.size() else "返回标题"
	label(("点击    " if g.mobile else "Enter    ")+action,640,445,23,TEAL,1)
	if not clear:
		label("返回标题" if g.mobile else "Esc    返回标题",640,486,16,FADE,1)

func _draw() -> void:
	if not a:
		return
	match g.state:
		"error":
			rect(0,0,1280,720,INK)
			label("章节数据有误",78,105,32,GOLD)
			for i in mini(g.book.errors.size(),14):
				label(g.book.errors[i],78,160+i*35,19,WHITE,0,null,0,1100)
			return
		"title": title()
		"dialogue": dialogue()
		"fight","lost": battle()
	if g.overlay=="training":
		training()
	elif not g.overlay.is_empty() or g.state in ["win","lost"]:
		modal()
	if not g.training.error.is_empty():
		label(g.training.error,640,706,19,GOLD,1)

func button(pos:Vector2,r:float,text:String,c:Color,cd:=0.0,down:=false) -> void:
	draw_circle(pos,r+2,Color("070e20cf"))
	draw_circle(pos,r,Color(c,0.37 if down else 0.13))
	draw_arc(pos,r,0,TAU,60,Color(c,0.92),2.2,true)
	label("%.1f" % cd if cd>0 else text,pos.x,pos.y+9,24,c,1)

func touch_controls() -> void:
	draw_circle(g.stick_center,71,Color("10182996"))
	draw_arc(g.stick_center,70,0,TAU,64,Color("e0f4ff96"),2.0,true)
	draw_circle(g.stick_center+g.stick*53,28,Color("def2ffb4"))
	button(g.TOUCH_ATTACK,66,"普攻",WHITE,0.0,g.strike_id>=0)
	button(g.TOUCH_SKILL,53,a.HEROES[a.active].skill,a.color(),a.skill_cd[a.active])
	button(g.TOUCH_DODGE,52,"闪避",GOLD,a.dodge_cd)
	button(g.TOUCH_SWAP,46,"换人",TEAL)
	button(g.TOUCH_PAUSE,30,"Ⅱ",WHITE)

func training() -> void:
	rect(0,0,1280,720,Color("050a1ecf"))
	pane(192,48,896,623,GOLD,0.98)
	var p = g.training
	label("小队养成",247,118,42,WHITE,0,body)
	label("可用点数  %d" % p.available(),1031,113,25,TEAL,2)
	var hint := "首胜  +2" + ("     完美闪避  +1" if g.reward==3 else "")
	if g.reward==1:
		hint = "首次达成完美闪避  +1"
	label(hint if g.return_to=="reward" else "战斗首胜 +2，完成本场完美闪避挑战额外 +1",250,162,18,GOLD)
	label("生命上限  %d" % a.max_hp,1032,162,18,WHITE,2)
	for i in 6:
		var y := 192+i*60
		var col:Color = GOLD if i<3 else a.color(i-3)
		if i==g.choice:
			rect(233,y,814,53,Color(col,0.16))
			rect(233,y,5,53,col)
		label(p.NODES[i][0],259,y+34,21,col)
		label(p.NODES[i][1],402,y+34,18,WHITE)
		for k in 3:
			diamond(814+k*23,y+27,7,col if k<p.levels[i] else Color("394865"))
		for x in [924,1004]:
			rect(x-29,y+2,58,50,Color(col,0.12))
			label("−" if x==924 else "+",x,y+35,27,col,1)
	label("点按 − / + 调整，退点免费" if g.mobile else "↑ ↓ 选择      ← 退点      → 加点      空格 继续",247,598,18,FADE)
	label(g.training_note,247,637,18,TEAL)
	rect(809,570,231,69,GOLD)
	label("继续行动" if g.return_to=="reward" else "返回",925,613,24,INK,1,null,0)

func click_training(p: Vector2) -> void:
	if Rect2(805,565,240,83).has_point(p):
		g.train_input(KEY_SPACE)
	elif Rect2(229,191,818,360).has_point(p):
		g.choice = clampi(int((p.y-192)/60.0),0,5)
		if p.x>965:
			g.train_input(KEY_RIGHT)
		elif p.x>887:
			g.train_input(KEY_LEFT)
