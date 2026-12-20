import sys
from pathlib import Path
from lupa.lua55 import LuaRuntime
import runpy

src = Path(sys.argv[1]).read_text(encoding="utf8")
def cut(start, end):
    i = src.index(start)
    return src[i:src.index(end, i)]

lua = LuaRuntime()
lua.compile(src)
lua.execute("""
ext={reason="ext",target_started=0,last_trigger=0,prev_t=0.2}
shared={} run={task="fight"} fight={}
function hero_restricted()return false end
NPC={IsRunning=function()return false end, IsAttacking=function()return false end}
Entity={IsAlive=function()return true end, GetAbsOrigin=function()return {x=0,y=0} end}
function run.jl(k,gap,text,why) measured=text end
""" + cut("function ext.dodge_step(", "function ext.release_dodge(") + cut("function ext.post_dodge(", "function ext.tick(hero, t)") + """
run.anim={t=0,point=0.4} run.last_move={} run.swing={}
ext.dodge_step(0.1,true)
assert(not run.anim and not run.last_move and not run.swing and shared.dodge_until==0.16)
run.body_jam={} run.breakout={} run.mv={} shared.goal={}
ext.resume_after_dodge(0.1)
assert(shared.dodge_until==0.1 and run.next_order==0 and not run.mv and not run.breakout and not shared.goal and not run.body_jam)
shared.dodge_until=2
ext.resume_after_dodge(.3)
assert(shared.dodge_until==2)
ext.post_dodge(1,1,true)
ext.post_dodge(1,1.5,false)
run.last_order_t=1.55
ext.post_dodge(1,1.6,false)
ext.post_dodge(1,1.7,false)
NPC.IsAttacking=function()return true end
ext.post_dodge(1,1.8,false)
assert(measured:find("idle 0.200 cmd 0.050",1,true))
""")
lua.execute("""
shared={run={on=true,encounter="shop",jr_gold=function()return 1000 end},round_num=3}
current={started=500,last=11,result="active"}
enabled={Get=function()return true end} journal=enabled
Engine={IsInGame=function()return true end,GetLevelNameShort=function()return "camp" end}
Enum={GameState={DOTA_GAMERULES_STATE_GAME_IN_PROGRESS=1}}
GameRules={GetGameState=function()return 1 end,GetGameTime=function()return 11 end}
my_hero=1 Heroes={GetLocal=function()return 1 end}
Entities={Contains=function()return true end}
NPC={GetItemByIndex=function()return nil end}
""" + cut("local function loadout(hero)", "function history.OnUpdate()") + """
local choice=shared.wr_choice("item",{"a","b"},"a","test")
assert(choice.entry.gold==1000)
shared.wr_confirm(choice,"a","confirmed")
shared.wr_confirm(choice,nil,"failed")
assert(choice.entry.confirmed_id=="a")
local missed=shared.wr_choice("item",{"a","b"},"b")
shared.wr_confirm(missed,nil,"failed")
assert(not missed.entry.acquisition_confirmed)
current.started=501
shared.wr_confirm(missed,"b","confirmed")
assert(not missed.entry.acquisition_confirmed)
shared.wr_acquired("souvenir","abc","modifier")
assert(#current.choices==3 and current.choices[3].confirmed_id=="abc")
Engine.IsInGame=function()return false end
assert(not shared.wr_choice("item",{},"a"))
""")
stats = runpy.run_path(str(Path(__file__).resolve().parents[1]/"scripts/pilot_choice_stats.py"))
def case(selected, final, result, confirmed=True):
    return dict(hero="venomancer",difficulty=5,round=final,result=result,
                choices=[dict(round=4,decision_kind="item",offered_ids=["a","b"],
                              selected_id=selected,confirmed_id=selected,acquisition_confirmed=confirmed)])
runs = [case("a",7,"loss"),case("b",6,"loss"),case("a",15,"win"),case("b",15,"unknown"),case("b",15,"win",False)]
summary=stats["summarize"](runs[:3]+runs[4:])
group=next(g for g in summary["matched"] if g["option"]=="a")
assert group["picked"]["next_two_cleared"]["pct"]==100
assert group["other_confirmed"]["next_two_cleared"]["pct"]==0
assert group["picked"]["win"]["pct"]==50
assert not summary["automatic_overrides"]
print("post-dodge, lockout, decision confirmation, cohort checks OK")
