extends RefCounted
## Original low-resolution sprite grids. One character per hard-edged texel.
var frames: Array[Texture2D] = []
const HEADS = [
[
"     ..    ..       ",
"    .ah.  .hb.      ",
"    .bba..shb...    ",
"  ..ahhhhhhhhaaa.   ",
" .ahhlhhhlhhhhbbb.  ",
".bbhlhhhlhhahhhha.  ",
" .bhhhaahhabahhabb. ",
" .baaaahhaakbaabab. ",
" .bbabaakaakkbaabb. ",
" .bbaaahkskkkksab.  ",
" .abaakkeekkkeekb.  ",
" .bbaskkewkkkewka.  ",
"  .aakkkeckkkecka.  ",
"   .baskskkkkksk.   ",
"    ..bsskkkkss.    "],
[
"       .   ..       ",
"   ....s...ll.      ",
"  .hhhlhhhhhha..    ",
" .hhllhhhhhlhhha.   ",
" .hlhhhaahhhhahhh.  ",
".ahhaahhhahahhaah.  ",
".aaaaaahhakaaahhab. ",
".bahhaaaackkkkaah.  ",
".aaahhaakkkkkkka.   ",
".bbbaackkkkkkkka.   ",
" .babackeekkkeekb.  ",
" .baaaskewkkkewkb.  ",
"  .bakkkeckkkeckb.  ",
"   .baaskkkkkkks.   ",
"    ..basskkss.     "],
[
"       ...    .l.   ",
"    ...hhhhh..lh.   ",
"  ..hhllhhhhh.h.    ",
" .hllhhhhllhhha.    ",
".ahhhhhhhhhhhhaac.  ",
".hhhhahhhahhahhac.  ",
".ahaahhhaahaaahaab. ",
".aabaaahhaakkaaha.  ",
".aabbaaaakkkkaaba.  ",
".abaalackkkkkaaab.  ",
".abaaackeekkkeekb.  ",
".aabaakkewkkkewka.  ",
".aabaakkeckkkecka.  ",
".aabbaaaskkkkksab.  ",
".aab..basskkssaab.  "]
]
const BODY = [
"   ..bbbbccccc..    ",
"   .ccccclllcccb.   ",
"  .bdcccccwcdddb.   ",
"  .bbddbbgcbbddb.   ",
"  .bdgdbbdcdbbgb.   ",
"  .bdddggggggdd.    ",
"  .bkkbdbwcbbkkb.   ",
"   ..dbdbbccdb..    ",
"   .cdbdbbbccdb.    ",
"  .cdbdd...bbccb.   ",
"  ...bbb.  .bbb..   "]
const SHADE = [
"  .             .  ",
" .b.    ...    .b. ",
" .ab.. .bbb. ..ba. ",
" .abbbaaaaabbbbba. ",
" .bbbaabbbbaaaabb. ",
"  .bbbabbbaabaab.  ",
"  .baaaababbbaab.  ",
" .abbgllbabllgbaab.",
"  .bbbbgbaagbbbb.  ",
" .abbbbaaabbbbaba. ",
"  .abbbwbwbwbbbba. ",
"   .bbbagggabbb.   ",
"  .aabbbbbbbbaaa.  ",
" .abbabaaaababbba. ",
" .babbbbabbbbbabb. ",
".ggbbbbbbaabbbbgg. ",
".wb..abaaaab..abw. ",
" ..bbbaa.bbabb..   ",
"   ...    ...      "]
const GUARD = [
"      ......     ",
"    ..hhhhhh..   ",
"   .hdhdddhddd.  ",
"   .ddddddhhhhd. ",
"  .bhhhhddddddb. ",
"  .bbbbbbbbbbbb. ",
"  .bgggggggggbb. ",
"   .bbdddddddb.  ",
"   .bbbbbbbbbb.  ",
"  .hdhhhhdddhh.  ",
" .dbhbbbbbbbbh.. ",
" .bhbbhhhggbhhbb.",
" .ddbhbbhhhbdddb.",
" .bbbhhhhhhhbbb. ",
"  ..bbggggbbb..  ",
"   .hbddddbdh.   ",
"   .bbb....bb.   ",
"   .ddh. .hdh.   ",
"  .bbbb. .bbbb.  "]
const GUN = [
"   .bbb.    .bbb.   ",
"   .bdb.    .bdb.   ",
"  .bbbbbbbbbbbbbb.  ",
" .bhddddddddddddhb. ",
".bddddbbbggbbbddddb.",
".bhddbbgllllgbbddhb.",
".bhddbbgllllgbbddhb.",
".bhdddbbgccgbbdddhb.",
".bhdddbbbbbbbbdddhb.",
" .bgggbhddddhbgggb. ",
"  .bbbddddddddbbb.  ",
"    .bbbbbbbbbb.    ",
"  ..bddddddddddb..  ",
" .bhhhhhhhhhhhhhhb. ",
".bbbbbbbbbbbbbbbbbb."]
func _init() -> void:
	var p := {".":"0a1022","k":"ffe1bd","s":"d89175","e":"25203d","g":"fac76a","w":"f5f6ef","b":"19223c","d":"384867"}
	for i in 3:
		p.a = ["18202b","212330","21304b"][i]
		p.h = ["384052","443444","354769"][i]
		p.l = ["a9b5ba","735261","687ba0"][i]
		p.c = ["4add92","ad8df4","388fd8"][i]
		p.d = ["383944","413359","224c88"][i]
		var tex := texture(HEADS[i]+BODY,p)
		if i==0:
			var img := tex.get_image()
			for x in range(6,17):
				img.set_pixel(x,10,Color("b6cadd"))
				if x<11 or x>12:
					img.set_pixel(x,13,Color("b6cadd"))
			for x in [6,10,12,16]:
				img.set_pixel(x,11,Color("94b5c0"))
				img.set_pixel(x,12,Color("94b5c0"))
			tex = ImageTexture.create_from_image(img)
		frames.append(tex)
	var enemy := {".":"0b1020","a":"3a354e","b":"171a30","c":"f44b44","g":"ff9d4c","w":"f8ddac","l":"fff1bb","h":"6a7180","d":"39445b"}
	for data in [SHADE,GUARD,GUN]:
		frames.append(texture(data,enemy))
	p.a = "211d26"
	p.h = "332a30"
	p.c = "f39c51"
	p.l = "a1674b"
	p.d = "c9bba9"
	frames.append(texture(HEADS[1]+BODY,p))
	# Coat, lining, hair shadow, hair, highlight, fringe.
	var palettes := [
		["c5bb9a","8bb2d8","191f34","29364d","758398",1],
		["673643","ff7245","331f2c","642f33","be604b",0],
		["27485a","5bcec6","152533","283749","639596",1],
		["20283d","d58943","414553","9c9a9c","ebe3cf",0],
		["2c394a","9bb95e","17222b","2d3941","536467",1],
		["28304b","7899e4","17192c","2a2843","746797",2],
		["6c7285","b4b9c9","232236","403a47","675b61",1],
		["272137","daac44","201c29","393443","827278",1],
		["575265","9a6a86","32243b","604052","9a6b72",0],
		["623e37","bf935d","746354","b9b19c","f2ebd8",1]]
	for data in palettes:
		p.d=data[0]
		p.c=data[1]
		p.a=data[2]
		p.h=data[3]
		p.l=data[4]
		var rows:Array=HEADS[data[5]].duplicate()+BODY
		var id:=frames.size()
		if id==11 or id==13:
			rows[0]="                    "
			rows[1]="      .......       "
			rows[2]="    .hhhlhhhhh.     "
			rows[3]="   .lhlhlhlhlhh.    "
			rows[4]="  .hhhhhhhhhhhhh.   "
			rows[5]=" .hahhhhhhhhhhhah.  "
			rows[6]=" .aahhahhaahhaaaa.  "
			rows[7]=" .baakkksskkkskaa.  "
		if id==14:
			rows[0]="                    "
			rows[1]="      .......       "
			rows[2]="   ..allhhhhh..     "
			rows[3]="  .ahhhaaahhhhha.   "
			rows[4]=" .aahhaaaasssaaah.  "
			rows[5]=" .bbhaasskkkksaaa.  "
			rows[6]=" .bbasskkkkkkksaa.  "
			rows[7]=" .baaskkkkkkkksaa.  "
		var img:=texture(rows,p).get_image()
		if id in [7,9,10,15,16]:
			for dx in [6,12]:
				for y in [10,13]:
					ink(img,dx,y,5,1,"0e172a")
				for x in [dx,dx+4]:
					ink(img,x,11,1,2,"0e172a")
				ink(img,dx+1,11,1,1,"b6d8e6")
			ink(img,11,11,1,1,"0e172a")
		match id:
			7: # Double watches and an open sand-coloured coat.
				for x in [4,14]:
					ink(img,x,19,2,3,"182744")
					ink(img,x,19,1,1,"bff6ff")
					ink(img,x,21,1,1,"68c8ef")
					ink(img,x-1 if x==4 else x+1,22,2,2,"c8b69c")
				ink(img,10,16,2,6,"222a44")
			8:
				ink(img,2,15,6,2,"ca4735")
				ink(img,5,16,8,2,"ea6136")
				ink(img,10,16,3,1,"ffaf5d")
				ink(img,1,4,1,3,"d96b4a")
			9: # Wide temples and a turquoise hood.
				for x in [3,15]:
					ink(img,x,15,2,4,"549aa0")
				ink(img,8,16,6,2,"365c6f")
				ink(img,12,17,1,2,"b7eece")
			10: # Silver forelock and a broad black sweatshirt.
				for x in [2,15]:
					ink(img,x,16,3,6,"101526")
					ink(img,x+1,18,2,3,"30384a")
				ink(img,5,4,5,1,"e3e4e3")
				ink(img,6,5,2,2,"c2bdba")
				ink(img,5,15,11,2,"252c3e")
			11:
				ink(img,2,8,2,6,"101a27")
				ink(img,3,9,2,4,"84ad73")
				ink(img,4,13,5,1,"182438")
				ink(img,7,13,2,1,"c3ee96")
				ink(img,9,17,3,1,"afcb86")
			12:
				for y in range(12,23):
					var left:=2-maxi(0,int((y-15)/4.0))
					ink(img,left,y,2,1,"18162e")
					ink(img,16,y,2,1,"29253f")
					if y<19: ink(img,left+1,y,1,1,"45365c")
				ink(img,1,10,2,2,"adc7ff")
				ink(img,8,15,7,2,"b9b4c7")
				ink(img,10,17,2,5,"ded5d5")
				ink(img,13,20,2,2,"3d61aa")
				ink(img,14,20,1,1,"e8edff")
				ink(img,10,17,1,1,"f5e6b5")
			13:
				ink(img,6,12,1,2,"bd7366")
				ink(img,7,13,1,1,"c87469")
				ink(img,10,16,1,7,"e3d8c5")
				ink(img,14,15,2,3,"414158")
			14:
				for y in range(16,23,2):
					ink(img,8,y,6,1,"e6b54d")
					ink(img,8,y+1,6,1,"282433")
				for x in [2,14]: ink(img,x,17,4,4,"211f34")
				ink(img,8,13,8,1,"efa96e")
				ink(img,8,10,2,1,"c693ff")
				ink(img,13,10,2,1,"c693ff")
			15:
				ink(img,5,12,11,3,"393144")
				ink(img,7,14,7,1,"725470")
				ink(img,6,8,4,1,"e27283")
			16:
				ink(img,6,13,10,2,"b5b29e")
				ink(img,8,14,6,3,"f4e8cd")
				ink(img,10,17,2,2,"d2cdbc")
				ink(img,8,11,6,1,"95664c")
		frames.append(ImageTexture.create_from_image(img))
	var king:=[
		"     .                     .     ",
		"    .g.      .     .      .g.    ",
		"    .gb..   .g.   .g.   ..bg.    ",
		"    .gabb...gag...gag...bbag.    ",
		"   .bggbabaaaaaaaaaaaaabgbggb.   ",
		"  .babggbaabbgggggggbbaabggbab.  ",
		"  .aabbaabbggbgglggbggbbaabbaa.  ",
		" .aaabbbbaabggbblbbggbaabbbbaaa. ",
		".abbbaabbhaaabgglggbaaahbbaabbba.",
		".bbaabbabbbhaagggggaahbbbabbaabb.",
		" .baabbbggbbaaabbbaaabbggbbbaab. ",
		".babbbbbcllggbbababbggllcbbbbbab.",
		" .abaaaabclllgbbabblgllcbaaaaba. ",
		"  .aabbbbabbbbaaaaabbbbabbbbaa.  ",
		" .baabbbbbbahhhaahhhhabbbbbbaab. ",
		" .abbaagbbahhaaaaaaahhabbgaabba. ",
		"  .aabggbahbbbaaaaabbbhabggbaa.  ",
		" .babggbbaabbbbbbbbbbbaabbggbab. ",
		"  .aagbbbbwbaaaaaaaaabwbbbbgaa.  ",
		"   .gabbbwbbwbwbwbwbwbbwbbbag.   ",
		"  .gbabbbwbcbbbbbbbbbcbbwbbabg.  ",
		"  .ab..ba.bbbcccccccbbb.ab..ba.  ",
		" .a..  .ab.bgwbbbbbwgb.ba.  ..a. ",
		" .     .bbabbbbbbbbbbbabb.     . ",
		"       .aabbhaaaaaaahbbaa.       ",
		"      .ab.aaabgggggbaaa.ba.      ",
		"      ..  .baabbgbbaab.  ..      ",
		"           .a.abbba.a.           ",
		"            . .aba. .            ",
		"               .b.               "]
	frames.append(texture(king,enemy))
	var red:=texture(GUARD,enemy).get_image()
	ink(red,3,7,11,2,"b82f43")
	ink(red,4,7,7,1,"fa6551")
	ink(red,1,8,5,2,"bb3441")
	ink(red,1,10,2,2,"f84c43")
	frames.append(ImageTexture.create_from_image(red))
	var bolt:=[
		"      .g.      ",
		"     .glg.     ",
		"   ..gllgg..   ",
		"  .ggbbbbbgg.  ",
		" .ghblhhhlbhg. ",
		".ghbhlwlwlhbhg.",
		".lbbblwwwlbbbl.",
		".ghbhlwlwlhbhg.",
		" .ghblhhhlbhg. ",
		"  .ggbbbbbgg.  ",
		"   ..ggllg..   ",
		"     .glg.     ",
		"      .g.      "]
	enemy.g="58abf5"
	enemy.l="c9faff"
	frames.append(texture(bolt,enemy))

func ink(img:Image,x:int,y:int,w:int,h:int,col:String) -> void:
	img.fill_rect(Rect2i(x,y,w,h),Color(col))

func texture(rows: Array, palette: Dictionary) -> Texture2D:
	var w := 0
	for row in rows:
		w = maxi(w,row.length())
	var img := Image.create(w,rows.size(),false,Image.FORMAT_RGBA8)
	for y in rows.size():
		for x in rows[y].length():
			var ch: String = rows[y][x]
			if palette.has(ch):
				img.set_pixel(x,y,Color(palette[ch]))
	return ImageTexture.create_from_image(img)
