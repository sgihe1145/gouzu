extends RefCounted
## Stable sprite indices also serve as the portrait palette. 3/4/5 are enemies.
const IDS := {
	"才盛杰":0,"李鹏宇":1,"曲以达":2,"李昀泽":6,"李佳铮":7,"王明谦":8,
	"王鸣谦":8,"黄梓轩":9,"刘浩翔":10,"樊宗希":11,"苗恒溪":12,"张子牧":13,
	"林力":14,"霍燃":15,"止水老人":16,"任禹翰":17
}
const COLORS := [
	"69f4b6","c7a2ff","77dafa","ed8873","e3a068","d1a87c","ffd079",
	"c2e1ff","ff9973","73e2d4","efb775","a2df7b","9dbbff","eac477",
	"bc9df5","df7582","f3cb91","ff9267"
]
# Archetypes share the existing dash, volley and control rules. Cooldowns belong to a person.
const MOVES := {
	0:[0,"爪子刀","刹那","掠影",3.4],
	1:[1,"炼金篮球","审判","星落",4.3],
	2:[2,"双刀","镰鼬","风眼",4.6],
	6:[1,"庄园守卫","灼光","白焰",4.0],
	7:[2,"村正","时间零","千刃",4.4],
	8:[1,"狄克推多","君焰","燎原",4.1],
	9:[2,"风压","风王之瞳","风暴",4.2],
	10:[0,"重拳","青铜御座","铜壁",3.6],
	11:[2,"指挥终端","天演","合围",4.0],
	12:[0,"饕餮","冥照","暗袭",3.2]
}
const DEFAULT := ["才盛杰","李鹏宇","曲以达"]
static func tint(sprite: int) -> Color:
	return Color(COLORS[sprite] if sprite>=0 and sprite<COLORS.size() else "ffca79")

static func fighter(who: String, purified := false, new_blade := false) -> Dictionary:
	var id: int = IDS[who]
	var row: Array = MOVES[id]
	if id==1 and purified: row = [1,"炼金篮球","离垢净土","净空",4.0]
	if id==7 and new_blade: row = [2,"村雨","时间零","御神刀",4.4]
	return {"name":who,"sprite":id,"style":row[0],"role":row[1],"skill":row[2],
		"ultimate":row[3],"cooldown":row[4],"color":COLORS[id]}

static func enemy_sprite(kind: String) -> int:
	match kind:
		"spar_qu": return 2
		"spar_cai": return 0
		"director","indra": return 14
		"mirror","apex": return 13
		"huoran": return 15
		"king": return 17
		"red","chief": return 18
		"turret": return 5
		"shade","wraith","armor","hound","blind": return 3
		"arc": return 19
	return 4
