import json
if __name__ == '__main__':
 import pathlib,sys
 from lupa import lua54,lua55
 s=pathlib.Path(sys.argv[1]).read_text('utf8')
elif 's' not in globals():
 import unittest
 raise unittest.SkipTest('Pass patched Pilot file to run Lua tests')
for v in [lua54,lua55]:
 lua=v.LuaRuntime(register_eval=False,register_builtins=False)
 lua.globals().decode=lambda a,b:lua.table_from(json.loads(b),recursive=True)
 test=r'''
local luaio = {}
local label = {}
local function widget()
 return {ForceLocalization=function(_,s) label.text=s end}
end
local shared={}
local json={decode=decode}
local logs,requests={},{}
local io={open=function(path,mode)
 local f={}
 if mode=="rb" and not luaio[path] then return nil end
 if mode=="wb" then luaio[path]="" end
 function f:write(t) luaio[path]=(luaio[path] or "")..t return self end
 function f:seek() return #(luaio[path] or "") end
 function f:read() return luaio[path] end
 function f:close() return true end
 return f
end}
local now=0
local os={clock=function() return now end,date=function() return "today" end}
local Log={Write=function(t) logs[#logs+1]=t end}
local Engine={GetCheatDirectory=function() return "test" end}
local menu={Find=function() end,Label=widget}
local HTTP={Request=function(method,url,opts,cb)
 requests[#requests+1]={cb=cb,body=opts.data}
 if requests.fail then return false end
 return true
end}
local DC_VERSION,URL="test","local"
local function __require() return json end
local function read_runs() return "" end
local function read_log() return "unit" end
local function status() end
local function jstr(t) return string.format("%q",t) end
local S,TEXT={},{}
local enabled=true
local ui={auto={Get=function() return enabled end}}
local function boot()
 local bugreport={}
 local st={busy=false,last=-100}
'''
 start=s.index('local codec = __require("assets.JSON")',s.index('local bugreport = {}'))
 test+=s[start:s.index('return bugreport\n',start)]
 test+=r'''
 return bugreport
end
local function add(h,n,ver)
 local r={hero="npc_dota_hero_"..h,result="win",round=15,started=n,deaths={},version=ver}
 shared.enqueue_report(r,'{"hero":"npc_dota_hero_'..h..'","started":'..n..',"result":"win","round":15,"deaths":[]'..(ver and (',"version":"'..ver..'"') or '')..'}')
end
local b=boot()
add("venomancer",1)
b.OnFrame()
b.OnUpdate()
assert(#requests==1)
assert(requests[1].body:find('"key":"1/venomancer"',1,true) and requests[1].body:find('"record_version":"unknown"',1,true))
add("axe",2,"1.2.6")
requests[1].cb({code=429})
now=29
b.OnFrame()
assert(#requests==1)
now=31
b.OnFrame()
assert(#requests==2 and requests[1].body==requests[2].body)
requests[1].cb({code=200})
requests[2].cb({code=200, response='{"ok":true,"id":"20261212T101212-abc123"}'})
assert(logs[#logs]:find("abc123"))
b.OnPreReload()
b=boot()
b.OnFrame()
assert(#requests==3 and requests[3].body:find("hero_axe") and not requests[3].body:find("venomancer"))
assert(requests[3].body:find('"key":"2/axe"',1,true) and requests[3].body:find('"record_version":"1.2.6"',1,true) and requests[3].body:find('"state":"restored"',1,true))
now=110
b.OnFrame()
assert(logs[#logs]:find("CALLBACK_TIMEOUT"))
requests[3].cb({code=200})
now=141
b.OnFrame()
requests[4].cb({code=0,error_message="Connection refused"})
assert(logs[#logs]:find("REFUSED"))
requests.fail=true
now=172
b.OnFrame()
requests.fail=false
now=203
b.OnFrame()
requests[6].cb({code=500})
assert(logs[#logs]:find("RETRY"), "lost connections do not use up the tries of a live server")
for n=7,9 do
 now=now+31
 b.OnFrame()
 requests[n].cb({code=500})
end
assert(logs[#logs]:find("FAILED") and luaio["test\\dc_autoreport.pending"]=="")
for n=9,7,-1 do table.remove(requests,n) end
now=203
b=boot()
enabled=false
add("kez",3)
b.OnFrame()
assert(#requests==6 and logs[#logs]:find("SKIP_AUTO_OFF"))
enabled=true
add("largo",4)
now=240
b.OnFrame()
enabled=false
b.OnFrame()
requests[7].cb({code=200})
enabled=true
b=boot()
b.OnFrame()
assert(#requests==7 and luaio["test\\dc_autoreport.pending"]=="")
assert(luaio["test\\dc_autoreport.log"]:find("SENT"))
add("lina",5)
now=270
b.OnFrame()
requests[8].cb({code=413})
now=301
b.OnFrame()
assert(#requests[9].body < #requests[8].body)
requests[9].cb({code=200})
assert(logs[#logs]:find("SENT"))
assert(not requests[3].body:find("unit",1,true))
shared.enqueue_report({hero="npc_dota_hero_mars",result="crash",round=3,started=6,deaths={}},'{"hero":"npc_dota_hero_mars","started":6,"result":"crash","round":3,"deaths":[]}',0)
now=340
b.OnFrame()
assert(#requests==10 and requests[10].body:find('"state":"restored"',1,true) and requests[10].body:find("unit",1,true))
requests[10].cb({code=200})
now=400
add("sven",7)
add("lion",8)
b.OnFrame()
local net=requests[#requests]
assert(net.body:find("hero_sven") and net.body:find("unit",1,true))
net.cb({code=0,error_code=34})
now=423
b.OnFrame()
assert(requests[#requests].body:find("hero_lion"), "a lost connection must not hold other reports")
requests[#requests].cb({code=200})
for try=2,8 do
 now=now+700
 b.OnFrame()
 net=requests[#requests]
 assert(net.body:find("hero_sven"), "the report is kept after a lost connection")
 assert((net.body:find("unit",1,true)==nil)==(try>2), "a second loss sends the short report")
 net.cb({code=0,error_code=34})
 assert(logs[#logs]:find("RETRY"))
end
now=now+700
b.OnFrame()
requests[#requests].cb({code=200})
assert(logs[#logs]:find("SENT") and luaio["test\\dc_autoreport.pending"]=="")
'''
 lua.execute(test)
 print(v.__name__, 'queue, dual tick, 429, backoff, stale response, 200, restart, timeout, refused, false, 413, 500, opt-out, key, record_version: OK')
