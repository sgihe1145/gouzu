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
