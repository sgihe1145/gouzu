extends SceneTree
func _initialize() -> void:
	var source := preload("res://art/cast.gd").new()
	var icon := Image.create(32,32,false,Image.FORMAT_RGBA8)
	icon.fill(Color("0d162d"))
	for y in 32:
		for x in 32:
			var d := Vector2(x-15.5,y-15.5).length()
			if d<14.7:
				icon.set_pixel(x,y,Color("e09854") if d>13.5 else Color("473347"))
			if d<12:
				icon.set_pixel(x,y,Color("cd563a"))
	var wolf := source.frames[3].get_image().get_region(Rect2i(0,0,19,14))
	wolf.resize(24,18,Image.INTERPOLATE_NEAREST)
	icon.blend_rect(wolf,Rect2i(0,0,24,18),Vector2i(4,6))
	for x in range(6,26):
		if x in [11,12,13,14,18,19,20,21]:
			icon.set_pixel(x,15,Color("fff2a2"))
	icon.resize(512,512,Image.INTERPOLATE_NEAREST)
	var err := icon.save_png("res://art/gouzu.png")
	quit(err)
