extends RefCounted
## One JSON document per chapter. Only validated chapters reach the runner.
const ANCHORS = {
	"west": Vector2(85, 216), "east": Vector2(538, 218),
	"far_left": Vector2(142, 153), "far_right": Vector2(482, 152),
	"near_left": Vector2(133, 277), "near_right": Vector2(493, 276),
	"north": Vector2(320, 148), "south": Vector2(320, 286)
}
const Actors = preload("res://story/actors.gd")
const KINDS = [
	"shade", "guard", "wraith", "sniper", "turret", "armor", "red",
	"king", "hound", "huoran", "spar_qu", "spar_cai", "blind", "chief",
	"mirror", "director", "apex", "indra", "arc"
]
const PLACES = [
	"alley", "altar", "arcade", "auction", "blank", "bridge", "canal",
	"cave", "cell", "cellar", "cemetery", "city", "club", "dragonbridge",
	"drain", "dust", "estate", "forest", "forge", "foundry", "garage",
	"glacier", "hall", "heli", "helipad", "hydro", "icegate", "inn",
	"inverted", "jet", "judgement", "karst", "lab", "light", "map",
	"market", "mill", "oldtown", "prism", "rhine", "river", "road",
	"ruins", "safehouse", "school", "shaft", "terrace", "throne", "twins",
	"underpass", "valve", "van", "vault", "viaduct"
]
const EFFECTS = [
	"alarm", "ash", "bell", "blackout", "blade", "blood", "blueprint",
	"bronze", "cloak", "clock", "cloud", "dark", "dawn", "drop",
	"echo", "embers", "fire", "fog", "frost", "gas", "glass",
	"gravity", "lamp", "memory", "mirror", "mist", "photo", "prism",
	"pulse", "radar", "rain", "reverse", "rewind", "ritual", "screen",
	"shards", "snow", "spark", "spear", "split", "stars", "storm",
	"thunder", "time", "void", "water", "white", "wind"
]
var chapters: Array = []
var errors: PackedStringArray = []
var volumes: Array = []

func read_folder(folder := "res://story/chapters", extra := "") -> void:
	chapters.clear()
	volumes.clear()
	errors.clear()
	_scan(folder)
	if not extra.is_empty() and DirAccess.dir_exists_absolute(extra):
		_scan(extra)
	if chapters.is_empty() and errors.is_empty():
		errors.append("章节目录中没有 JSON 数据")

func _scan(folder: String) -> void:
	var dir := DirAccess.open(folder)
	if not dir:
		errors.append("无法打开章节目录 " + folder)
		return
	for file in dir.get_files():
		if file.get_extension().to_lower() != "json":
			continue
		var json := JSON.new()
		if json.parse(FileAccess.get_file_as_string(folder.path_join(file))) != OK:
			errors.append("%s:%d %s" % [file, json.get_error_line(), json.get_error_message()])
			continue
		accept(json.data, file)

func _text(value) -> bool:
	return value is String and not value.strip_edges().is_empty()

func _integer(value) -> bool:
	return (value is int or value is float) and is_finite(float(value)) and value == int(value)

func _validate(doc) -> String:
	if not doc is Dictionary or not _text(doc.get("id")) or not _text(doc.get("title")):
		return "需要非空的 id 和 title"
	if not _integer(doc.get("order")) or doc.order < 0:
		return "order 应为非负整数"
	for key in ["volume","teaser"]:
		if doc.has(key) and not _text(doc[key]):
			return key+" 应为非空文字"
	if doc.has("number") and (not _integer(doc.number) or doc.number<1):
		return "章号应为正整数"
	for other in chapters:
		if doc.id == other.id or doc.order == other.order:
			return "id 或 order 重复"
	if not doc.get("events") is Array or doc.events.is_empty():
		return "events 应为非空数组"
	var battle_ids := {}
	for i in doc.events.size():
		var ev = doc.events[i]
		var prefix := "events[%d] " % i
		if not ev is Dictionary:
			return prefix + "需要事件对象"
		match ev.get("type"):
			"scene":
				if ev.get("place") not in PLACES or not _text(ev.get("caption")):
					return prefix + "场景或 caption 无效"
				if ev.has("effect") and ev.effect not in EFFECTS:
					return prefix + "未定义的场景特效"
				if ev.has("cast"):
					if not ev.cast is Array or ev.cast.size()>4:
						return prefix + "出镜角色最多四人"
					for actor in ev.cast:
						if not _text(actor) or not Actors.IDS.has(actor):
							return prefix + "出镜角色未定义"
			"say":
				if not _text(ev.get("speaker")) or not _text(ev.get("text")):
					return prefix + "缺少发言人或对白"
			"heal":
				if not _integer(ev.get("amount")) or ev.amount <= 0:
					return prefix + "amount 应为正整数"
			"battle":
				if not _text(ev.get("id")) or battle_ids.has(ev.id):
					return prefix + "战斗必须有独立 id"
				battle_ids[ev.id] = true
				if not _text(ev.get("label")) or not ev.get("spawns") is Array or ev.spawns.is_empty():
					return prefix + "需要目标和敌人"
				if ev.has("lead") and (not _integer(ev.lead) or int(ev.lead) not in range(3)):
					return prefix + "首发角色无效"
				if ev.has("squad"):
					if not ev.squad is Array or ev.squad.is_empty() or ev.squad.size()>3:
						return prefix + "本场需一至三人上阵"
					var team := {}
					for actor in ev.squad:
						var sprite = Actors.IDS.get(actor,-1)
						if not Actors.MOVES.has(sprite) or team.has(sprite):
							return prefix + "出战角色无效或重复"
						team[sprite]=true
					if ev.get("lead",0)>=ev.squad.size():
						return prefix + "首发角色不在队伍中"
				if ev.has("boost") and (typeof(ev.boost) not in [TYPE_FLOAT,TYPE_INT] or ev.boost<0.1 or ev.boost>4):
					return prefix + "战斗倍率无效"
				if ev.has("boss") and not _text(ev.boss):
					return prefix + "首领称号无效"
				if ev.has("purified") and not ev.purified is bool:
					return prefix + "净土状态无效"
				var taken := {}
				for spawn in ev.spawns:
					if not spawn is Dictionary or spawn.get("kind") not in KINDS:
						return prefix + "未定义的敌人"
					if not ANCHORS.has(spawn.get("at")) or taken.has(spawn.at):
						return prefix + "出生点无效或重复"
					taken[spawn.at] = true
			_:
				return prefix + "未知的事件类型"
	return ""

func accept(doc, source: String) -> bool:
	var problem := _validate(doc)
	if not problem.is_empty():
		errors.append(source + "  " + problem)
		return false
	chapters.append(doc)
	chapters.sort_custom(func(a,b): return a.order < b.order)
	volumes.clear()
	for i in chapters.size():
		var name: String = chapters[i].get("volume","续章")
		if volumes.is_empty() or volumes[-1].title!=name:
			volumes.append({"title":name,"start":i,"count":0})
		volumes[-1].count += 1
		chapters[i]["volume_index"] = volumes.size()-1
	return true

func first_open(completed: Array) -> int:
	for i in chapters.size():
		if not chapters[i].id in completed:
			return i
	return maxi(0, chapters.size() - 1)

func volume(index:int) -> Dictionary:
	return volumes[chapters[index].volume_index]

func short_name(index:int) -> String:
	var ch: Dictionary = chapters[index]
	return "%s  ·  %02d  %s"%[volume(index).title,int(ch.get("number",index+1)),ch.title]
