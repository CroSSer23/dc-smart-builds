local function melee_hulls(hero,target)
	if not target or NPC.IsRanged(hero) or not Entity.IsNPC(target) then return 0 end
	return (NPC.GetHullRadius(hero) or 24) + (NPC.GetHullRadius(target) or 24)
end

local function spotlight_lead(sz)
	local sr = math.max(65, (sz.r or 305) - 54)
	local ox, oy = (sz.vx or 0) * 0.28, (sz.vy or 0) * 0.28
	local ol = math.sqrt(ox * ox + oy * oy)
	local cap = sr * 0.42
	if ol > cap and ol > 0.001 then
		ox, oy = ox * (cap / ol), oy * (cap / ol)
	end
	return sz.x + ox, sz.y + oy, sr
end

local function radial_gaps(add,hx,hy,hull,t,pri)
	local waves = {}
	for _,h in ipairs(HAZ.active_list()) do
		if h.radial_ray then
			local wave
			for _,g in ipairs(waves) do
				if math.abs(g.t-h.launch)<0.20 and (g.x-h.ox)^2+(g.y-h.oy)^2<100^2 then wave=g; break end
			end
			if not wave then
				wave={x=h.ox,y=h.oy,t=h.launch,w=h.w,speed=h.spd}
				waves[#waves+1]=wave
			end
			wave[#wave+1]=math.atan(h.uy,h.ux)
		end
	end
	local count=#waves
	local sampled_x,sampled_y
	for i=1,count do
		local a=waves[i]
		for k=i+1,count do
			local b=waves[k]
			if (a.x-b.x)^2+(a.y-b.y)^2<48^2 and math.abs(a.t-b.t)<1.9 then
				local pair={x=a.x,y=a.y,t=math.min(a.t,b.t),w=math.max(a.w,b.w),speed=a.speed,pair=true}
				for _,angle in ipairs(a) do pair[#pair+1]=angle end
				for _,angle in ipairs(b) do pair[#pair+1]=angle end
				waves[#waves+1]=pair
			end
		end
	end
	for _,g in ipairs(waves) do
		local dx,dy=hx-g.x,hy-g.y
		local d = math.sqrt(dx * dx + dy * dy)
		if #g>=2 and (t-g.t)*g.speed<d+g.w+hull+90 then
			table.sort(g)
			if d>1 and not g.pair and (g.x~=sampled_x or g.y~=sampled_y) then
				sampled_x,sampled_y=g.x,g.y
				for _, side in ipairs({-1, 1}) do
					for _,step in ipairs({90,165,255}) do
						add(hx-side*step*dy/d,hy+side*step*dx/d,260)
					end
				end
				for _,dr in ipairs({-240,-110,120,320}) do
					add(hx+dr*dx/d,hy+dr*dy/d,100)
				end
			end
			for i,a in ipairs(g) do
				local b=g[i+1] or g[1]+2*math.pi
				local half=math.min(math.pi/2,(b-a)/2)
				if g.pair and half>0.15 then
					local mid=(a+b)/2
					local r=math.max(d,(g.w+hull+31)/math.sin(half))
					local x,y=g.x+r*math.cos(mid),g.y+r*math.sin(mid)
					if (x-hx)^2+(y-hy)^2<=650^2 then add(x,y,940) end
				elseif not g.pair and half>0.08 then
					local clear=g.w+hull+18
					local r=math.max(d,(clear+36)/math.sin(half))
					if pri.pugna_warning or pri.icicle_warning then r=math.max(r,pri.r+hull+54) end
					local mid=(a+b)/2
					local bearing=math.atan(dy,dx)
					local delta=math.atan(math.sin(bearing-mid),math.cos(bearing-mid))
					local slack=math.max(0,(b-a)/2-math.asin((clear+34)/r))
					local near=mid+math.max(-slack,math.min(slack,delta))
					for _,angle in ipairs({mid,near}) do
						local x,y=g.x+r*math.cos(angle),g.y+r*math.sin(angle)
						if (x-hx)^2+(y-hy)^2<=700^2 then
							add(x,y,880)
							add(x+240*math.cos(angle),y+240*math.sin(angle),320)
						end
					end
				end
			end
		end
	end
end

local function radial_margin(x,y,t,hull)
	local gap=45
	for _,h in ipairs(HAZ.active_list()) do
		if h.radial_ray then
			local dx,dy=x-h.x,y-h.y
			local front=math.max(0,t-h.t0-0.16)*h.spd
			local along=dx*h.ux+dy*h.uy
			if along>=front-310 and along<=h.dist+310 then
				local back=math.max(0,front-along)
				local side=dx*h.uy-dy*h.ux
				gap=math.min(gap,math.sqrt(side*side+back*back)-h.w-hull-18)
			end
		end
	end
	return gap
end

local WHEEL_HORIZON = 3.30
local meteor=HAZ.is_meteor

function D.lane_volley(h)
	return h and ((h.chain_frost and h.sh=="capsule") or h.bubble_lane or h.volley or h.ability_name=="jester_arrow_barrage"
        or h.label == "clinkz_searing_arrow_l" or h.ability_name == "ranged_clown_attack"
		or h.ability_name == "dark_carnival_bubble_cannon" or h.label == "bubble_cannon"
		or h.label == "ranged_tower_good_linear")
end

function D.volley_edges(add,x,y,hull,h,ctx)
	if not (h and h.bubble_lane and h.fx and h.fy and h.x and h.y) then return end
	local dx,dy=x-h.x,y-h.y
	local c,s=math.cos(h.ang or 0.262),math.sin(h.ang or 0.262)
	local margin=(h.sweep_pad or 110)+hull+32
	for _, side in ipairs({1, -1}) do
		local fx,fy=h.fx*c-h.fy*s*side,h.fy*c+h.fx*s*side
		local d=math.max(0,math.min(h.r or 700,dx*fx+dy*fy))
		local bx,by=h.x+fx*d-fy*margin*side,h.y+fy*d+fx*margin*side
		add(bx,by,390)
		for _,k in ipairs({-118,128}) do
			local px,py=bx+fx*k,by+fy*k
			local toward=ctx and ctx.exit_x and ctx.exit_y and (px-x)*(ctx.exit_x-x)+(py-y)*(ctx.exit_y-y)>0
			if (px-x)^2+(py-y)^2<535^2 then add(px,py,toward and 400 or 260) end
		end
	end
end

function D.watch_volley(h,gt,x,y,tx,ty,turn,lag)
	local dx,dy=tx-x,ty-y
	local d = math.sqrt(dx * dx + dy * dy)
	if not D.lane_volley(h) or d<48 then D.volley_path=nil; return end
	local a=D.volley_path
	if a and gt>=a.at and gt-a.at<0.7 and (a.x-x)^2+(a.y-y)^2<34^2
		and dx*a.ux+dy*a.uy>d*0.68 then return end
	local wait=math.min(0.42,turn+0.125+math.min(lag,0.12))
    if h.ranged_shot then wait=math.max(0.15,math.min(0.28,turn+math.min(lag,0.09)+0.075)) end
    D.volley_path={x=x,y=y,ux=dx/d,uy=dy/d,at=gt,wait=wait}
end

function D.volley_blocked(h,def,x,y,commit)
	local a=D.volley_path
	if not a or not D.lane_volley(h) or def.tethered or def.ms<175 or not commit then return false end
	local age=def.gt-a.at
	local dx,dy=commit.x-x,commit.y-y
	local d = math.sqrt(dx * dx + dy * dy)
	if age<a.wait or age>0.7 or d<44 or dx*a.ux+dy*a.uy<d*0.68 then return false end
	return (x-a.x)*a.ux+(y-a.y)*a.uy<math.min(24,def.ms*0.06) and (x-a.x)^2+(y-a.y)^2<=72^2
end

function D.exit_angles(add, hx, hy, hull, p, ctx)
	if not (p and ctx and (ctx.exit_lane or ctx.exit_flow) and ctx.exit_x and ctx.exit_y) then return end
	local beam = (p.whoopie or D.lane_volley(p) or p.flame) and p.ux and p.uy and p.x and p.y
	local disk = ctx.exit_flow and (p.pie_size or p.landing == "pie" or p.label == "calldown_marker"
        or p.roshan_body or p.roshan or ctx.exit_stalled or D.lane_volley(p))
	if not (beam or disk) then return end
	local ex, ey = ctx.exit_x - hx, ctx.exit_y - hy
	local dist = math.sqrt(ex * ex + ey * ey)
	if dist < 110 then return end
	if beam then
		local nx, ny = -p.uy, p.ux
		local off = (hx - p.x) * nx + (hy - p.y) * ny
		local along = (hx - p.x) * p.ux + (hy - p.y) * p.uy
		local sign = ex * p.ux + ey * p.uy >= 0 and 1 or -1
		for _, side in ipairs({1, -1}) do
			for _, advance in ipairs({85, 171, 275}) do
				local f = math.min(dist, advance) * sign
				local half=p.flame and HAZ.fire_width(p,along+f) or p.w or p.r or 140
				local cut = (half + hull + 48) * side - off
				local dx, dy = nx * cut + p.ux * f, ny * cut + p.uy * f
				if dx * dx + dy * dy < (p.flame and 580 ^ 2 or 465 ^ 2) and (ex - dx) ^ 2 + (ey - dy) ^ 2 < dist * dist then
					add(hx + dx, hy + dy, 370)
				end
			end
		end
	elseif disk then
		local step = math.min(dist * 0.68, math.max(190, math.min(425, (p.r or 215) + hull + 44)))
		for _, side in ipairs({-1, 1}) do
			add(hx + (0.8 * ex - 0.6 * ey * side) * step / dist, hy + (0.8 * ey + 0.6 * ex * side) * step / dist, 270)
		end
	end
	for _, d in ipairs({130, 240, 345}) do
		if d <= dist then add(hx + ex * d / dist, hy + ey * d / dist, 200) end
	end
end

function D.ball_angles(add,hx,hy,hull,h)
	if not (h and h.rolling and h.x and h.y) then return end
	local vx,vy=h.vx or 0,h.vy or 0
	local speed=math.sqrt(vx*vx+vy*vy)
	if speed<50 then return end
	local nx,ny=-vy/speed,vx/speed
	local offset=(hx-h.x)*nx+(hy-h.y)*ny
	local pad=math.min(320,(h.r or 220)+25*math.min(1.25,h.lead or 1.25))+hull+56
	for _, side in ipairs({1, -1}) do
		local cut=side*pad-offset
		if math.abs(cut)<495 then
			for _,drift in ipairs({0,0.44,0.82}) do
				local step=math.abs(cut)*drift
				add(hx+nx*cut+ny*step,hy+ny*cut-nx*step,520)
			end
		end
	end
end

function D.crossing_gaps(add,lanes,hx,hy,t,ux,uy,mid,hull)
	if #lanes<4 or math.abs(mid)>480 then return end
	local x,y=hx-uy*mid,hy+ux*mid
	local cuts={}
	for _,h in ipairs(lanes) do
		local den=ux*h.uy-uy*h.ux
		if math.abs(den)>0.42 and h.spd>0 and not h.predicted then
			local dx,dy=h.x-x,h.y-y
			local step=(dx*h.uy-dy*h.ux)/den
			local along=(dx*uy-dy*ux)/den
			local eta=h.t0-t+along/h.spd
			if math.abs(step)<960 and along>=0 and along<=(h.dist or 0) and eta>=-0.1 and eta<WHEEL_HORIZON then
				local extent=((h.w or h.r or 70)+hull)/math.abs(den)
				cuts[#cuts+1]={lo=step-extent,hi=step+extent,h=h}
			end
		end
	end
	if #cuts<2 then return end
	table.sort(cuts,function(a,b) return a.lo<b.lo end)
	local prev=cuts[1]
	for i=2,#cuts do
		local c=cuts[i]
		if c.lo-prev.hi>=8 and math.abs(prev.h.ux*c.h.ux+prev.h.uy*c.h.uy)>0.995 then
			local step=(prev.hi+c.lo)*0.5
			if step*step+mid*mid<=480*480 then add(x+step*ux,y+step*uy,650) end
		end
		if c.hi>prev.hi then prev=c end
	end
end
