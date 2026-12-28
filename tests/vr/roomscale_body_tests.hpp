#pragma once
#include "component/vr/head_pose_bridge.hpp"
#include "component/vr/roomscale_body.hpp"
#include "component/vr/gameplay/roomscale_body_move.hpp"
#include "test_support.hpp"

inline void expect_roomscale_body_history()
{
	using vr::tests::require;
	using body=vr::game_view::roomscale_body;
	const auto close=[](body::vec2 a,body::vec2 b) {return std::hypot(a[0]-b[0],a[1]-b[1])<.001f;};
	body history;body::vec2 remaining{};float travel{};
	history.reference(1);history.record(10);
	require(!history.request(10,remaining,travel),"no camera target leaves the collision body alone");
	history.set_target({30,-10});history.record(11);
	require(history.request(11,remaining,travel) && close(remaining,{30,-10}),"first command walks toward the full head displacement");
	history.commit(11,{4,-1});
	require(close(history.consumed(11),{4,-1}) && close(history.consumed(10),{}),"camera removes only what its own command walked");
	require(history.request(11,remaining,travel) && close(remaining,{30,-10}),"prediction replay asks for the same distance");
	history.commit(11,{4,-1});
	require(close(history.consumed(11),{4,-1}),"prediction replay does not integrate one command twice");
	history.record(12);
	require(close(history.consumed(12),{4,-1}),"a command without ground movement keeps the walked distance");
	require(history.request(12,remaining,travel) && close(remaining,{26,-9}),"later commands walk only the remainder");
	require(travel==0,"a still head reports no travel to spend");
	history.set_target({33,-14});history.record(13);
	require(history.request(13,remaining,travel) && std::abs(travel-5)<.001f,"head travel is measured between consecutive commands");
	history.set_target({30,-10});
	history.commit(12,{0,0});history.record(13);history.commit(13,{26,-9});
	require(close(history.consumed(13),{30,-10}) && close(history.consumed(12),{4,-1}),"an older rendered command keeps its own compensation");
	history.clear_target();history.record(14);
	require(!history.request(14,remaining,travel) && close(history.consumed(14),{30,-10}),"lost tracking stops steering without moving the view");
	history.reference(2);
	require(close(history.consumed(14),{}),"recenter drops walked distance together with the head offset");
	history.set_target({5,0});history.record(20);history.commit(20,{5,0});history.record(15);
	require(close(history.consumed(20),{}),"command timeline rollback clears stale compensation");
	body bounded;bounded.reference(1);bounded.set_target({1000,0});
	for(int command=0;command<400;++command){bounded.record(command);bounded.commit(command,{1,0});}
	require(close(bounded.consumed(399),{400,0}) && bounded.consumed(0)[0]>0,"history stays bounded without resetting compensation");
}

inline void expect_roomscale_body_movement()
{
	using vr::tests::require;
	using namespace vr::gameplay::roomscale_body;
	// Player reduced to a point above a height field; walls are tall steps.
	const auto world=[](auto height) {
		return [height](const vec3& start,const vec3& end) {
			sweep result{};
			if(start[2]<height(start[0],start[1])-.01f){result.blocked_at_start=true;result.fraction=0;return result;}
			constexpr int samples=2000;
			for(int i=1;i<=samples;++i)
			{
				const float t=float(i)/samples;
				const vec3 p{start[0]+(end[0]-start[0])*t,start[1]+(end[1]-start[1])*t,start[2]+(end[2]-start[2])*t};
				if(p[2]>=height(p[0],p[1])-.001f)continue;
				result.fraction=float(i-1)/samples;
				const bool vertical=std::abs(end[2]-start[2])>std::hypot(end[0]-start[0],end[1]-start[1]);
				result.normal=vertical?vec3{0,0,1}:vec3{end[0]>start[0]?-1.f:1.f,0,0};
				return result;
			}
			return result;
		};
	};
	vec3 result{};
	const auto flat=world([](float,float){return 0.f;});
	require(plan({0,0,0},{5,2},flat,result) && std::abs(result[0]-5)<.01f && std::abs(result[1]-2)<.01f && std::abs(result[2])<.01f,
		"open ground moves the body exactly under the head");
	const auto stairs=world([](float x,float){return x<3?0.f:x<6?12.f:24.f;});
	require(plan({0,0,0},{4,0},stairs,result) && std::abs(result[0]-4)<.02f && std::abs(result[2]-12)<.02f,
		"a stair riser is climbed instead of leaving the body below");
	require(plan({4,0,12},{-3,0},stairs,result) && std::abs(result[0]-1)<.02f && std::abs(result[2])<.02f,
		"walking back down a stair keeps the body on the ground");
	const auto wall=world([](float x,float){return x<3?0.f:200.f;});
	require(plan({0,0,0},{6,0},wall,result) && result[0]<3.01f && result[0]>2.9f && std::abs(result[2])<.01f,
		"a wall stops the body while the head may lean on");
	require(plan({0,0,0},{6,4},wall,result) && result[0]<3.01f && std::abs(result[1]-4)<.05f,
		"a physical step along a wall slides instead of sticking");
	require(!plan({2.99f,0,0},{6,0},wall,result),"a fully blocked body reports no movement");
	const auto ledge=world([](float x,float){return x<3?0.f:-300.f;});
	require(!plan({0,0,0},{6,0},ledge,result),"leaning over a ledge never walks the body off it");
	require(limit({.001f,0},5)==vec2{} && std::abs(limit({500,0},2.5f)[0]-2.5f)<.001f &&
		limit({1,1},5)==vec2{1,1} && limit({1,1},0)==vec2{},"per-command distance is bounded by its budget");
	require(std::abs(budget(0,true,.01f)-max_speed*.01f)<.001f && std::abs(budget(0,false,.01f)-settle_speed*.01f)<.001f,
		"a still head settles quickly only while the stick is idle");
	require(budget(0,false,.01f)<190.f*.01f*.25f,"an unreachable head position cannot hold the body against stick movement");
	require(std::abs(budget(1,false,.01f)-(1.5f+settle_speed*.01f))<.001f && budget(1000,false,.01f)<=max_speed*2*.01f+.001f &&
		budget(1,true,0)==0 && budget(-1,true,.01f)==0,"physical steps are followed at once, within a bounded speed");
	const auto embedded=[&](const vec3& start,const vec3& end){
		if(start==end){sweep s{};s.fraction=0;s.blocked_at_start=true;return s;}
		return flat(start,end);};
	require(!plan({0,0,0},{5,0},embedded,result),"a destination the collision system reports as solid is never committed");
}

inline void expect_roomscale_body_camera()
{
	using namespace vr::head_pose_bridge;
	using vr::tests::require;
	constexpr matrix3 identity{{{1,0,0},{0,1,0},{0,0,1}}};
	const auto close=[](vector3 a,vector3 b) {return vr::pose_filter::length(vr::pose_filter::sub(a,b))<.002f;};
	reset();configure_target(true);set_enabled(true);set_world_scale(40);
	publish_tracking_pose({{0,1.65f,0},identity});
	publish_tracking_pose({{-.25f,1.65f,-1},identity});
	const float delta[3]{};
	const auto render=[&](int time,vector3 native_origin) {
		float view_axis[3][3]{};std::memcpy(view_axis,identity.data(),sizeof(view_axis));
		float angles[3]{};
		require(apply_camera(native_origin.data(),view_axis,time,angles),"roomscale body reaches the real camera bridge");
		spatial_frame frame;require(get_spatial_frame(frame),"roomscale body publishes one shared spatial frame");return frame;
	};
	float command[3]{};
	const vector3 native{100,200,300};
	// The first camera after a recenter establishes the body reference.
	require(apply_game_view(command,delta),"recentered gameplay command");record_game_command(199);render(199,native);
	require(apply_game_view(command,delta),"physical translation enters ordinary gameplay");record_game_command(200);
	const auto before=render(200,native);
	const std::array<float,2> offset{before.head_position[0]-native[0],before.head_position[1]-native[1]};
	require(std::hypot(offset[0],offset[1])>30,"a physical step displaces the camera from the native origin");
	std::array<float,2> remaining{};float travel{};
	require(!roomscale_body_request(199,remaining,travel),"a command built before the first camera has no body target");
	roomscale_body_commit(200,{});
	require(apply_game_view(command,delta),"second ordinary command");record_game_command(201);
	require(roomscale_body_request(201,remaining,travel) && std::hypot(remaining[0]-offset[0],remaining[1]-offset[1])<.01f,
		"PMove is asked to walk the body under the head");
	const std::array<float,2> step{remaining[0]*.25f,remaining[1]*.25f};
	roomscale_body_commit(201,step);
	const auto after=render(201,{native[0]+step[0],native[1]+step[1],native[2]});
	require(close(after.head_position,before.head_position),"walking the body does not move the rendered head");
	require(close(after.world_origin,before.world_origin),"hands and equipment keep their world position while the body follows");
	const auto older=render(200,native);
	require(close(older.head_position,before.head_position),"an older prediction frame keeps its own body compensation");
	require(apply_game_view(command,delta),"third ordinary command");record_game_command(202);
	require(roomscale_body_request(202,remaining,travel) && std::hypot(remaining[0]-offset[0]*.75f,remaining[1]-offset[1]*.75f)<.01f,
		"the body continues with the remaining distance");
	roomscale_body_commit(202,remaining);
	const auto under=render(202,{native[0]+offset[0],native[1]+offset[1],native[2]});
	require(close(under.head_position,before.head_position) && std::hypot(under.head_position[0]-(native[0]+offset[0]),under.head_position[1]-(native[1]+offset[1]))<.01f,
		"the collision body ends directly under the head");
	reset();
}
