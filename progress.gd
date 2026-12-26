extends RefCounted
## One point per rank. Preserve battle IDs and chapter IDs when editing content.
const PATH := "user://progress.cfg"
const NODES = [
	["战术合练","全队每级伤害 +6%"],
	["青铜防线","每级共享生命上限 +12"],
	["步法训练","每级闪避冷却缩短 6%"],
	["刹那","才盛杰每级突进伤害 +12%"],
	["审判","李鹏宇每级远程伤害 +9%"],
	["镰鼬","曲以达每级索敌减速延长 0.35 秒"]
]
var levels := [0,0,0,0,0,0]
var claimed := {}
var completed: Array = []
var can_save := true
var error := ""

func available() -> int:
	var count := 0
	for reward in claimed.values():
		count += int(reward)
	for n in levels:
		count -= int(n)
	return count

func claim(key: String, value: int) -> int:
	if claimed.has(key):
		return 0
	claimed[key] = value
	write()
	return value

func adjust(index: int, delta: int) -> bool:
	if index < 0 or index >= levels.size() or absi(delta)!=1:
		return false
	if levels[index]+delta not in range(4) or (delta>0 and available()<1):
		return false
	levels[index] += delta
	write()
	return true

func write(path := PATH) -> void:
	if not can_save:
		return
	var config := ConfigFile.new()
	config.set_value("story","completed",completed)
	config.set_value("growth","claimed",claimed)
	config.set_value("growth","levels",levels)
	error = "" if config.save(path)==OK else "保存失败，请检查存档目录"

func read_save(path := PATH) -> void:
	var cfg := ConfigFile.new()
	if cfg.load(path)!=OK:
		return
	var ids = cfg.get_value("story","completed",[])
	if ids is Array:
		completed = ids
	var rewards = cfg.get_value("growth","claimed",{})
	if rewards is Dictionary:
		for key in rewards:
			if key is String and rewards[key] is int and rewards[key] in [1,2,3]:
				claimed[key] = rewards[key]
	var ranks = cfg.get_value("growth","levels",[])
	if ranks is Array:
		for i in mini(levels.size(),ranks.size()):
			if ranks[i] is int:
				levels[i] = clampi(ranks[i],0,mini(3,available()))
