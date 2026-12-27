extends Node2D
const Actors = preload("res://story/actors.gd")
const WHITE := Color("fff4d8")
const GOLD := Color("ffca79")
const FADE := Color("a1bdd2")
const TEAL := Color("74f5db")
const INK := Color("0a1329")
const MENU := ["继续故事","开始故事","章节选择","小队养成","操作说明","退出游戏"]
const PAUSE := ["继续战斗","重试本场","小队养成","屏幕按键","返回标题"]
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

func menu_at(p:Vector2) -> int:
	for i in range(0 if g.resume_index>=0 else 1,6):
		if Rect2(866,157+77*i,348,73).has_point(p): return i
	return -1

func pause_at(p:Vector2) -> int:
	for i in 5:
		if Rect2(272,115+67*i,736,63).has_point(p): return i
	return -1

func frame(x:int,y:int,w:int,h:int,col:Color=GOLD) -> void:
	pane(x,y,w,h,col,0.94)
	for j in 20:
		rect(x+5,y+1+j*3,w-10,3,Color("849ec4",0.13*(1.0-j/20.0)))
	draw_rect(Rect2(x+3,y+3,w-6,h-6),Color(col,0.46),false,1.0)

func option(x,y,w,h,s,active,disabled:=false) -> void:
	var col := GOLD if active else Color("4d6384")
	rect(x,y,w,h,Color("1b3051" if active else "080f20",0.96))
	draw_rect(Rect2(x,y,w,h),col,false,2.0 if active else 1.0)
	if active:
		rect(x-1,y+7,5,h-14,GOLD)
		diamond(x+w-23+sin(t*4)*2,y+h/2,6,GOLD)
	label(s,x+24,y+32,24,Color("708097") if disabled else (WHITE if active else Color("d4e0f0")))

func title() -> void:
	for i in 124:
		rect(i*6,0,6,720,Color("030711",0.91*(1.0-pow(i/124.0,1.8))))
	for i in 62:
		rect(0,720-i*6,1280,6,Color("020611",0.94*pow(1.0-i/62.0,1.6)))
	var gold := Color("ffda95")
	var frontier:int=g.book.first_open(g.completed)
	var v:int=g.book.chapters[frontier].volume_index
	var book_name:String=g.book.volumes[v].title
	var quotes:Array=[
		["这世上总有一场雨，","需要有人用余生去等它停下来。"],
		["只要还有人记得，","时钟就终会倒转。"],
		["光越是无瑕，","落下的阴影便越冷。"],
		["野心家从不哀悼死者，","他们只借死者的灰烬，替自己的神明重新点火。"]]
	var quote:Array=quotes[mini(v,3)]
	line(69,73,128,73,GOLD,2)
	diamond(134,73,4,GOLD)
	label("卷  %02d     /     %02d"%[v+1,g.book.volumes.size()],155,80,18,gold)
	label("狗族",60,273,184,Color("805132"),0,brush,10)
	label("狗族",55,264,184,WHITE,0,brush,5)
	line(76,305,460,305,GOLD,2)
	diamond(471,305,5,GOLD)
	label(" ".join(book_name.split("")),68,386,62,gold,0,brush,4,510)
	label("“"+quote[0],78,470,22,Color("e6e4de"))
	label(quote[1]+"”",91,509,22,Color("e6e4de"),0,null,3,510)
	line(78,567,110,567,GOLD)
	label("已完成   %02d  /  %02d  章"%[g.completed.size(),g.book.chapters.size()],124,573,18,FADE)
	label("狗族    /    剧情版   1.0",74,674,15,FADE)
	frame(842,60,395,602)
	label("主菜单",871,124,32,WHITE)
	label("MENU",1205,121,15,GOLD,2)
	line(867,139,1211,139,Color("53617c"))
	var hints := [g.book.short_name(g.resume_index) if g.resume_index>=0 else "暂无进度","从工附庄园开始，保留养成","分卷浏览，重温已解锁章节","可分配成长点  %d"%g.training.available(),"移动、连携与完美闪避","关闭游戏"]
	for i in 6:
		var y := 157+77*i
		option(866,y,347,70,MENU[i],g.menu==i,i==0 and g.resume_index<0)
		label(hints[i],890,y+58,16,GOLD if g.menu==i else FADE,0,null,2,299)
	label("点击选项进入" if g.mobile else "W / S   选择      Enter   确认      F11   全屏",1040,644,15,FADE,1)

func portrait(id:int,who:String,x:int,y:int) -> void:
	var col:Color = Actors.tint(id)
	frame(x,y,145,147,col)
	if id>=0:
		var icon:Texture2D = g.get_node("Pier").sprites.frames[id]
		var ratio:=minf(128.0/icon.get_width(),129.0/icon.get_height())
		var sz:=icon.get_size()*ratio
		draw_texture_rect(icon,Rect2(Vector2(x+73,y+74)-sz*0.5,sz),false)
	elif who=="旁白":
		for j in 12:
			line(x+22+j*9,y+20+j%3*6,x+15+j*9,y+42+j%3*6,FADE)
		for side in [-1,1]:
			var sx:int = x+73+side*19
			rect(sx-18,y+69,36,49,WHITE)
			for j in 5: rect(sx-12,y+77+7*j,24,2,INK)
		diamond(x+73,y+56,6,GOLD)
	else:
		diamond(x+72,y+73,56,Color("263951"))
		label(who.left(1),x+72,y+95,62,WHITE,1)

func tag(x,y,s,c) -> void:
	var w:int = 25+s.length()*16
	rect(x-w/2,y-20,w,26,Color("040c1ce6"))
	rect(x-w/2,y-20,3,26,c)
	label(s,x,y,16,WHITE,1)

func dialogue() -> void:
	var who:String = g.event.speaker
	var id:int = Actors.IDS.get(who,-1)
	var c:Color = Actors.tint(id)
	var ch:Dictionary=g.book.chapters[g.chapter]
	var top:String="卷 %02d    /    %s    ·    %02d   %s"%[int(ch.volume_index)+1,g.book.volume(g.chapter).title,int(ch.get("number",g.chapter+1)),ch.title]
	var top_w:=minf(647,body.get_string_size(top,HORIZONTAL_ALIGNMENT_LEFT,-1,19).x+48)
	pane(28,23,top_w,54,GOLD,0.86)
	label(top,48,58,19,WHITE,0,null,2,int(top_w)-34)
	var keys:=["回看","手动" if g.auto_read else "自动","跳场","暂停"]
	var kbs:=["H","V","Tab","Esc"]
	for i in 4:
		var px:=706+i*138
		var tint:Color = TEAL if i==1 and g.auto_read else GOLD
		pane(px,23,128,54,tint,0.9)
		var title_text:String=keys[i] if g.mobile else kbs[i]+"  "+keys[i]
		label(title_text,px+64,58,21 if g.mobile else 18,tint if i==1 and g.auto_read else WHITE,1)
	var stage=g.get_node("Pier")
	for i in g.cast.size():
		var name_:String=g.cast[i]
		var spot:Vector2=stage.position_for(i)*2
		var tone:Color=Actors.tint(Actors.IDS.get(name_,-1))
		if g.place not in ["rhine","blank"] and not (g.effect=="white" and g.place=="glacier"):
			var height:=157 if name_=="任禹翰" else 137
			tag(spot.x,spot.y-height,name_,tone if name_==who or id<0 else FADE)
	frame(28,522,1224,178)
	portrait(id,who,43,539)
	var w := 53+who.length()*27
	pane(202,497,w,51,c,1.0)
	diamond(222,522,5,c)
	label(who,238,532,26,c)
	pane(212+w,497,clampf(body.get_string_size(g.caption,HORIZONTAL_ALIGNMENT_LEFT,-1,19).x+48,174,684),40,FADE,0.94)
	label(g.caption,231+w,524,19,WHITE,0,null,2,644)
	label("%02d  /  %02d"%[g.dialogue_at,g.dialogue_total],1223,559,17,FADE,2)
	var lines = g.pages[g.page].left(int(g.typed)).split("\n")
	for i in lines.size():
		label(lines[i],210,590+i*41,26,Color("eef2fd"),0,null,2,978)
	if g.reward_time>0:
		label("成长点 +%d    ·    %s"%[g.reward,"点按分配" if g.mobile else "G  分配"],210,679,18,TEAL)
	elif g.reviewing:
		label("重温中  ·  保留主线进度",210,679,16,TEAL)
	elif g.pages.size()>1:
		label("本段  %d  /  %d"%[g.page+1,g.pages.size()],210,679,17,FADE)
	if g.cursor+1<ch.events.size() and ch.events[g.cursor+1].type=="battle":
		label("下一步进入战斗",864,679,17,GOLD,1)
	var hint: String = ("自动阅读中" if g.auto_read else ("点按继续" if g.mobile else "点击 / Enter   继续"))
	label(hint,1190,679,17,TEAL if g.auto_read else FADE,2)
	diamond(1210,672+sin(t*4)*3,6,c)
	rect(39,696,1200,2,Color("45597b"))
	rect(39,696,1200.0*g.dialogue_at/maxi(g.dialogue_total,1),2,c)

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
	frame(16,12,349,78)
	label("当前目标     /     %02d  ·  %02d" % [g.wave,g.wave_count],35,39,16,GOLD)
	label(g.event.label,35,73,23,WHITE,0,null,1,311)
	label("击破  %d     连击  %d      %02d:%02d"%[a.kills,a.combo,int(a.time/60),int(a.time)%60],35,116,17,WHITE)
	var id:int = a.active
	frame(864,12,229,78,c)
	label(a.heroes[id].name,880,41,22,WHITE)
	label("共享 %d / %d" % [a.hp,a.max_hp],1077,42,15,WHITE,2)
	rect(880,57,196,11,Color("354460"))
	rect(880,57,196.0*a.hp/a.max_hp,11,TEAL if a.hp>32 else Color("ff6b58"))
	for i in a.heroes.size():
		var width:float=201.0/a.heroes.size()
		rect(880+i*width,76,width-5,3,a.color(i) if id==i else Color("53627a"))
	pane(1104,12,78,78,GOLD)
	label("单人" if a.solo() else "换人",1143,46,20,FADE if a.solo() else WHITE,1)
	var next:String = a.heroes[(a.active+1)%a.heroes.size()].name
	label("独战" if a.solo() else (next if g.mobile else "Q  "+next),1143,71,14,GOLD,1)
	pane(1193,12,73,78,GOLD)
	for dx in [-8,8]: rect(1226+dx,36,7,30,GOLD)
	if a.combo>=3:
		label("×%d" % a.combo,1247,139,39,GOLD,2,body,5)
		label("COMBO",1247,161,14,WHITE,2)
	var px:float = clampf(a.player.x*2,64,1216)
	var py:float = a.player.y*2
	tag(px,py-115,a.heroes[id].name,c)
	rect(px-56,py-154,112,11,Color("0b1224"))
	rect(px-54,py-152,108.0*a.hp/a.max_hp,7,TEAL)
	if g.place=="ruins" and a.time<7 and a.skill_banner<=0 and a.alert<=0:
		pane(407,21,428,78,GOLD)
		var first:bool = a.time<3.5
		label("移动与闪避" if first else "反击与换人",430,51,20,GOLD)
		var tip := "左侧拖动，金圈合拢时点闪避" if g.mobile else "WASD 移动，金圈合拢时按空格闪避"
		if not first: tip = "按住普攻，连携可换人追击" if g.mobile else "按住 J 普攻，I 连携，Q 换人"
		label(tip,430,81,17,WHITE)
	if a.boss_health>0:
		var total := 0
		for e in a.foes:
			if e.tracked: total+=e.hp
		pane(447,22,388,60,a.boss_color)
		label(a.boss_label,641,50,20,Color("ffd7aa"),1,null,2,340)
		rect(466,59,350,8,Color("4b2739"))
		rect(466,59,350.0*total/a.boss_health,8,a.boss_color)
	if a.skill_banner>0 and a.alert<=0:
		label(a.banner,640,141,32,a.color(a.skill_owner),1,body,5)
	if a.alert>0:
		for i in 16:
			var col := Color("dc1325",0.4*pow(1.0-i/16.0,2))
			rect(0,6*i,1280,6,col)
			rect(0,714-6*i,1280,6,col)
		pane(447,102,386,53,Color("ff5e54"))
		label("红光  ·  立即闪避" if g.mobile else "红光  ·  按空格闪避",640,137,24,Color("ff9a85"),1)
		rect(455,150,370*a.alert/0.8,3,Color("ff6951"))
	if a.waiting>0:
		label("突破防线" if a.boss_health>0 else "击 退",640,318,46,GOLD,1,body,6)
	for f in a.effects:
		if f.type=="number":
			var baseline := maxf(190.0, f.p.y*2)
			label(f.msg,clampf(f.p.x*2,108,1172),baseline,int(f.size),Color(f.col,minf(1.0,f.t*4.0)),1,null,4)
	if g.screen_keys:
		touch_controls()
	else:
		label("J 普攻     U 言灵     I 连携     O 绝技     空格 闪避     B 屏幕按键",640,688,18,WHITE,1)

func pause_menu() -> void:
	frame(246,25,788,670)
	label("暂停",277,83,37,GOLD)
	label("已记录本场起点" if g.state=="fight" else g.caption,994,80,17,FADE,2)
	var options := PAUSE.duplicate()
	if g.state=="dialogue":
		options[0] = "继续对话"
		options[1] = "从本章开始"
	options[3] = "操作说明" if g.mobile else "屏幕按键    "+("开" if g.screen_keys else "关")
	for i in 5:
		var y := 115+67*i
		option(272,y,736,59,"",g.pause_item==i)
		label(options[i],640,y+39,23,WHITE,1)
	line(274,464,1006,464,Color("576781"))
	if g.state=="dialogue":
		label(g.book.short_name(g.chapter),282,510,24,GOLD,0,null,2,670)
		label(g.book.chapters[g.chapter].get("teaser",""),282,560,21,WHITE,0,null,2,689)
		label("已阅读 %d / %d    ·    本章战斗 %d / %d"%[g.dialogue_at,g.dialogue_total,g.wave,g.wave_count],282,632,18,TEAL)
		return
	var person:Dictionary=a.heroes[a.active]
	label(person.name,282,506,27,a.color())
	label(person.role,395,504,18,FADE)
	var desc:Array=[["突进并斩击沿途敌人","逼近敌人，近距离爆发"],["扇形发射七枚弹丸","锁定目标，轰击周围"],["标记并拖慢范围内的敌人","横扫身边的敌人"]][person.style]
	for i in 3:
		var y := 558+i*48
		label(["U    "+person.skill,"I     "+("追击" if a.solo() else "连携"),"O    "+person.ultimate][i],283,y,20,GOLD)
		label([desc[0],"残影追击，保持当前角色" if a.solo() else "下一位队友追击并接替操作",desc[1]][i],479,y,18,WHITE)
		label("%.1f 秒"%[person.cooldown,15,24][i],986,y,16,TEAL,2)

func modal() -> void:
	rect(0,0,1280,720,Color("03091ecc"))
	if g.overlay=="pause":
		pause_menu()
		return
	if g.overlay=="chapters":
		archive()
		return
	if g.overlay=="history":
		history()
		return
	if not g.overlay.is_empty():
		pane(286,113,708,495,GOLD,0.97)
		label("战斗手册" if g.overlay=="help" else "暂 停",640,190,45,GOLD,1,body)
		var rows := [
			["WASD  /  方向键","移动，普攻自动瞄准最近的敌人"],
			["J  /  鼠标左键","按住连续攻击"],
			["U  /  鼠标右键","才盛杰突进，李鹏宇远射，曲以达控场"],
			["Q  /  1 2 3","切换同伴，生命共享，技能独立冷却"],
			["空格  /  Shift","金圈即将合拢时闪避，触发慢放、回血和反击"],
			["I  /  O  /  B","连携换人、绝技、切换屏幕按键"]]
		if g.mobile:
			rows = [["左侧拖动","移动，攻击自动瞄准最近的敌人"],["按住普攻","连续攻击"],["点按言灵","才盛杰突进，李鹏宇远射，曲以达控场"],["连携 / 绝技","换人追击 / 施放当前角色的范围攻击"],["闪避","金圈合拢前闪避，触发慢放、回血和反击"],["小队养成","首胜与完美闪避获得点数，可反复调整"]]
		for i in rows.size():
			label(rows[i][0],331,251+i*44,18,TEAL)
			label(rows[i][1],513,251+i*44,18,WHITE,0,null,2,447)
		line(330,510,950,510,Color("405571"))
		label("点按返回    ·    对白右上角可回看、自动阅读或跳场" if g.mobile else "H  回看     V  自动     Tab  跳场     G  养成     M  静音     Esc  返回",640,564,18,GOLD,1)
		return
	var clear:bool = g.state=="win"
	var end:bool=clear and g.chapter+1>=g.book.chapters.size()
	pane(271,146,738,424,GOLD)
	label(g.book.short_name(g.chapter),640,211,21,FADE,1,null,2,661)
	label(("未完待续" if end else "本章完") if clear else "行动失败",640,293,52,GOLD if clear else Color("ff856e"),1,brush if end else body)
	if g.wave_count>0:
		label("击破  %d      完美闪避  %d" % [a.kills,a.perfects],640,342,21,WHITE,1)
	elif clear:
		label("已读完本章 %d 段剧情"%g.dialogue_total,640,342,20,WHITE,1)
	var action := "重试本场"
	if clear:
		action = "下一章   ·   "+g.book.chapters[g.chapter+1].title if not end else "返回标题"
	rect(335,387,610,77,Color("1a3551"))
	label(("" if g.mobile else "Enter   ")+action,640,435,23,TEAL,1,null,2,574)
	if not end:
		label("返回标题" if g.mobile else "Esc    返回标题",640,534,19,FADE,1)
	else:
		label("四卷主线   ·   白光吞没了一切",640,534,19,FADE,1)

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
	label("%.1f" % cd if cd>0 else text,pos.x,pos.y+9,24,c,1,null,2,int(r*1.82))

func touch_controls() -> void:
	draw_circle(g.stick_center,71,Color("10182996"))
	draw_arc(g.stick_center,70,0,TAU,64,Color("e0f4ff96"),2.0,true)
	draw_circle(g.stick_center+g.stick*53,28,Color("def2ffb4"))
	button(g.TOUCH_ATTACK,64,"普攻",GOLD,0.0,g.strike_id>=0)
	button(g.TOUCH_SKILL,45,a.heroes[a.active].skill,a.color(),a.skill_cd[a.active])
	button(g.TOUCH_DODGE,47,"闪避",Color("a7dcff"),a.dodge_cd)
	button(g.TOUCH_LINK,44,"追击" if a.solo() else "连携",a.color(),a.link_cd)
	button(g.TOUCH_BURST,47,"绝技",a.color(),a.burst_cd[a.active])
	if not g.mobile:
		for pair in [[g.TOUCH_ATTACK,"J"],[g.TOUCH_SKILL,"U"],[g.TOUCH_LINK,"I"],[g.TOUCH_BURST,"O"],[g.TOUCH_DODGE,"空格"]]:
			var p:Vector2 = pair[0]-Vector2(35,40)
			pane(p.x-20,p.y-15,40,26,GOLD)
			label(pair[1],p.x,p.y+5,14,GOLD,1)

func training() -> void:
	rect(0,0,1280,720,Color("050a1ecf"))
	pane(192,48,896,623,GOLD,0.98)
	var p = g.training
	label("小队养成",247,118,42,WHITE,0,body)
	label("可用点数  %d" % p.available(),1031,113,25,TEAL,2)
	var hint := "首胜  +2" + ("     完美闪避  +1" if g.reward==3 else "")
	if g.reward==1:
		hint = "首次达成完美闪避  +1"
	label(hint if g.return_to=="reward" else "首胜 +2，完成该场完美闪避额外 +1。退点全额返还。",250,162,18,GOLD)
	label("生命上限  %d" % a.max_hp,1032,162,18,WHITE,2)
	for i in 6:
		var y := 192+i*60
		var col:Color = GOLD if i<3 else Actors.tint(i-3)
		if i==g.choice:
			rect(233,y,814,53,Color(col,0.16))
			rect(233,y,5,53,col)
		label(p.NODES[i][0],259,y+34,21,col)
		label(p.NODES[i][1],402,y+34,18,WHITE)
		label("%d / %d"%[p.levels[i],p.PRICES.size()],748,y+34,18,col,1)
		label("需 %d 点"%p.PRICES[p.levels[i]] if p.levels[i]<p.PRICES.size() else "已满",831,y+34,16,FADE,1)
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

func chapter_tab_x(i:int) -> int:
	return 112+267*i

func archive() -> void:
	frame(76,23,1128,674)
	label("章节选择",111,82,35,GOLD)
	var ch:Dictionary=g.book.chapters[g.chapter]
	var vi:int=ch.volume_index
	var vol:Dictionary=g.book.volume(g.chapter)
	label("已完成   %d / %d"%[g.completed.size(),g.book.chapters.size()],986,78,19,FADE,2)
	pane(1040,39,129,56,GOLD)
	label("返回" if g.mobile else "Esc  返回",1104,75,19,WHITE,1)
	for i in mini(4,g.book.volumes.size()-g.volume_offset):
		var x:=chapter_tab_x(i)
		var n:int=g.volume_offset+i
		var v:Dictionary=g.book.volumes[n]
		var active := n==vi
		rect(x,115,256,56,Color("293e57" if active else "101f33"))
		rect(x,169,256,3 if active else 1,GOLD if active else Color("4a6182"))
		label("%02d   %s"%[n+1,v.title],x+128,151,21,GOLD if active else WHITE,1,null,2,239)
	var page_idx:int=g.chapter_page()
	var start:int=vol.start+page_idx*g.PAGE_SIZE
	var limit:int=g.book.first_open(g.completed)
	for i in g.PAGE_SIZE:
		var j:int=start+i
		if j>=vol.start+vol.count: break
		var y:int=187+53*i
		var selected:bool=j==g.chapter
		var part:Dictionary=g.book.chapters[j]
		var open:bool=j<=limit
		var highlight:Color=GOLD if open else FADE
		var won:bool=part.id in g.completed
		rect(112,y,1057,49,Color("203455" if selected else "101d33"))
		if selected:
			rect(112,y,5,49,highlight)
			diamond(1153,y+25,5,highlight)
		label("%02d"%int(part.get("number",j+1)),149,y+33,19,highlight if selected else FADE,1)
		label(part.title,191,y+34,23,WHITE if open else Color("8ea6c2"),0,null,2,546)
		var count:int = part.events.filter(func(e):return e.type=="battle").size()
		label("战斗  ×  %d"%count if count>0 else "剧情",888,y+32,17,FADE,2)
		label("已通关" if won else ("当前进度" if open else "未解锁"),1108,y+33,19,TEAL if won else (GOLD if open else FADE),2)
	var note:String=g.archive_notice
	if note=="": note=ch.get("teaser","") if g.chapter<=limit else "依次完成前面的篇章后解锁"
	label(note,640,586,19,TEAL if g.archive_notice=="" else GOLD,1,null,2,1030)
	var last:int=ceili(float(vol.count)/g.PAGE_SIZE)
	for i in 2:
		var x:=112 if i==0 else 992
		pane(x,606,177,61,GOLD)
		var tab:String=("上一卷" if page_idx==0 else "上一页") if i==0 else ("下一卷" if page_idx==last-1 else "下一页")
		label(("‹   "+tab) if i==0 else (tab+"   ›"),x+88,644,21,GOLD,1)
	label("%d  /  %d"%[page_idx+1,last],640,626,19,WHITE,1)
	label("点按卷名切换，点章节进入" if g.mobile else "← →  换卷      ↑ ↓  选择      PgUp / PgDn  翻页      Enter  进入",640,663,17,FADE,1)

func click_chapters(p:Vector2) -> void:
	if Rect2(1030,27,161,77).has_point(p) or not Rect2(76,23,1128,674).has_point(p):
		g.handle(KEY_ESCAPE)
		return
	for i in mini(4,g.book.volumes.size()-g.volume_offset):
		if Rect2(chapter_tab_x(i),110,261,66).has_point(p):
			g.select_volume(g.volume_offset+i)
			return
	if Rect2(108,185,1064,371).has_point(p):
		var v:Dictionary=g.book.volume(g.chapter)
		var pos:int=g.chapter_page()*g.PAGE_SIZE+floori((p.y-185)/53.0)
		if pos<int(v.count): g.open_chapter(v.start+pos)
		return
	if p.y>595:
		if p.x<315: g.turn_page(-1)
		elif p.x>968: g.turn_page(1)

func history() -> void:
	frame(134,39,1012,642)
	label("对白回看",180,104,33,GOLD)
	pane(953,62,148,55,GOLD)
	label("关闭" if g.mobile else "Esc  关闭",1026,98,20,WHITE,1)
	var n:int=g.log_rows.size()
	var end:int=n-g.log_page*4
	var first:=maxi(0,end-4)
	for i in end-first:
		var row:Dictionary=g.log_rows[first+i]
		var y:=141+106*i
		var col:=Actors.tint(Actors.IDS.get(row.speaker,-1))
		line(176,y,1107,y,Color("334664"))
		label(row.speaker,180,y+43,20,col,0,null,1,121)
		var lines:=paginate(row.text)
		var segs:PackedStringArray=lines[0].split("\n")
		for k in segs.size():
			var text:String=segs[k]+("…" if k==1 and lines.size()>1 else "")
			label(text,316,y+42+35*k,22,WHITE,0,null,1,781)
	pane(245,585,225,60,GOLD)
	pane(810,585,225,60,GOLD)
	label("‹   前文",358,625,22,GOLD if first>0 else FADE,1)
	label("后文   ›",923,625,22,GOLD if end<n else FADE,1)
	label("%d – %d  /  %d"%[first+1,end,n],640,625,18,FADE,1)
