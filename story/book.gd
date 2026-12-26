extends RefCounted
## One JSON document per chapter. Only validated chapters reach the runner.
const ANCHORS = {
	"west": Vector2(85, 216), "east": Vector2(538, 218),
	"far_left": Vector2(142, 153), "far_right": Vector2(482, 152),
	"near_left": Vector2(133, 277), "near_right": Vector2(493, 276),
	"north": Vector2(320, 148), "south": Vector2(320, 286)
}
const KINDS = ["guard","sniper","shade","turret"]
const PLACES = ["ruins","rhine","club","mill","valve","judgement","hall"]
var chapters: Array = []
var errors: PackedStringArray = []

func read_folder(folder := "res://story/chapters", extra := "") -> void:
	chapters.clear()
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
	return true

func first_open(completed: Array) -> int:
	for i in chapters.size():
		if not chapters[i].id in completed:
			return i
	return maxi(0, chapters.size() - 1)
