extends RefCounted
## Stable battle identifiers keep training rewards independent of text and chapter ordering.
const PATH := "user://progress.cfg"
const PRICES := [1,1,1,2,3,3,4,6]
const NODES := [
	["战术合练","全队每级伤害 +6%"],
	["青铜防线","每级共享生命上限 +12"],
	["步法训练","每级闪避冷却缩短 6%"],
	["突进强化","近战言灵每级伤害 +12%"],
	["远攻强化","远攻型每级弹丸伤害 +9%"],
	["控场强化","每级范围减速延长 0.35 秒"]
]
var levels := [0,0,0,0,0,0]
var claimed := {}
var completed: Array = []
var resume_chapter := ""
var resume_battle := ""
var resume_event := -1
var resume_page := 0
var resume_stats := {}
var can_save := true
var error := ""

func spent(n:int) -> int:
	var cost := 0
	for i in n: cost += PRICES[i]
	return cost

func available() -> int:
	var count := 0
	for reward in claimed.values():
		count += int(reward)
	for n in levels:
		count -= spent(n)
	return count

func claim(key: String, value: int) -> int:
	if claimed.has(key): return 0
	claimed[key] = value
	write()
	return value

func adjust(index: int, delta: int) -> bool:
	if index < 0 or index >= levels.size() or absi(delta)!=1: return false
	var rank:int = levels[index]
	if rank+delta<0 or rank+delta>PRICES.size(): return false
	if delta>0 and available()<PRICES[rank]: return false
	levels[index] += delta
	write()
	return true

func write(path := PATH) -> void:
	if not can_save: return
	var config := ConfigFile.new()
	config.set_value("story","completed",completed)
	config.set_value("story","resume_chapter",resume_chapter)
	config.set_value("story","resume_battle",resume_battle)
	config.set_value("story","resume_event",resume_event)
	config.set_value("story","resume_page",resume_page)
	config.set_value("story","stats",resume_stats)
	config.set_value("growth","claimed",claimed)
	config.set_value("growth","levels",levels)
	# Never replace the last usable save until a complete new file is on disk.
	var tmp := path+".tmp"
	if config.save(tmp)!=OK or DirAccess.rename_absolute(tmp,path)!=OK:
		error = "保存失败，请检查存档目录"
		return
	error = ""

func read_save(path := PATH) -> void:
	var cfg := ConfigFile.new()
	if cfg.load(path)!=OK: return
	resume_chapter = str(cfg.get_value("story","resume_chapter",""))
	resume_battle = str(cfg.get_value("story","resume_battle",""))
	resume_event = int(cfg.get_value("story","resume_event",-1))
	resume_page = maxi(0,int(cfg.get_value("story","resume_page",0)))
	var stats = cfg.get_value("story","stats",{})
	resume_stats = {}
	if stats is Dictionary:
		for key in ["hp","max","kills","perfects"]:
			if stats.get(key) is int and stats[key]>=0: resume_stats[key]=stats[key]
	var ids = cfg.get_value("story","completed",[])
	completed = []
	if ids is Array:
		for key in ids:
			if key is String and not key in completed: completed.append(key)
	var rewards = cfg.get_value("growth","claimed",{})
	claimed = {}
	if rewards is Dictionary:
		for key in rewards:
			if key is String and rewards[key] is int and rewards[key] in [1,2,3]:
				claimed[key] = rewards[key]
	upgrade_demo()
	levels.fill(0)
	var ranks = cfg.get_value("growth","levels",[])
	if ranks is Array:
		for i in mini(levels.size(),ranks.size()):
			if ranks[i] is int:
				var limit := clampi(ranks[i],0,PRICES.size())
				while limit>0 and spent(limit)>available(): limit-=1
				levels[i] = limit

func upgrade_demo() -> void:
	# The single 0.2 file covered three chapters and five battles.
	var cleared := completed.has("gongfu_01")
	var reached_gate := resume_chapter=="gongfu_01" and resume_battle in ["furnace","west_a","west_b","hall"]
	if cleared:
		completed.erase("gongfu_01")
	if cleared or reached_gate:
		for key in ["dawn_01","dawn_02"]:
			if not key in completed: completed.append(key)
	if cleared and not "dawn_03" in completed: completed.append("dawn_03")
	if resume_chapter=="gongfu_01":
		resume_chapter = "dawn_03" if reached_gate else "dawn_01"
	for key in claimed.keys():
		if not key.begins_with("gongfu_01/"): continue
		var target:String = key.replace("gongfu_01/", "dawn_01/" if key.get_slice("/",1)=="courtyard" else "dawn_03/")
		claimed[target] = maxi(int(claimed.get(target,0)),int(claimed[key]))
		claimed.erase(key)
