#pragma once

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace vr::game_view
{
	// Physical head translation and turn-pivot compensation displace the camera
	// from the native player origin. Left alone, the collision body stays behind
	// and stairs or doorways end up beside the rendered view. This history lets
	// PMove walk the body toward the head and lets the camera remove exactly the
	// distance the body accepted, so the rendered view is unchanged.
	//
	// All vectors are horizontal world-space game units. `target` is the camera
	// displacement from an uncorrected native origin; `consumed` is the part of
	// it that the collision body has already walked.
	class roomscale_body
	{
	public:
		using vec2 = std::array<float, 2>;

	private:
		struct entry
		{
			int time{};
			vec2 target{};
			vec2 consumed{}; // After this command.
			bool has_target{};
		};
		std::array<entry, 128> history_{};
		std::size_t next_{}, count_{};
		vec2 target_{};
		std::uint64_t reference_{};
		int command_time_{};
		bool target_valid_{}, command_seen_{};

		static bool bounded(vec2 value) noexcept
		{
			for (float x : value) if (!std::isfinite(x) || std::abs(x) > 100000.f) return false;
			return true;
		}
		entry& at(std::size_t age) noexcept { return history_[(next_ + history_.size() - 1 - age) % history_.size()]; }
		const entry& at(std::size_t age) const noexcept { return history_[(next_ + history_.size() - 1 - age) % history_.size()]; }
		entry* find(int time) noexcept
		{
			for (std::size_t i = 0; i < count_; ++i) if (at(i).time == time) return &at(i);
			return nullptr;
		}
		// Latest command strictly before `time` when `inclusive` is false.
		const entry* latest(int time, bool inclusive) const noexcept
		{
			const entry* best{};
			for (std::size_t i = 0; i < count_; ++i)
			{
				const auto& saved = at(i);
				if (saved.time > time || (!inclusive && saved.time == time)) continue;
				if (!best || saved.time > best->time) best = &saved;
			}
			return best;
		}
		const entry* oldest() const noexcept
		{
			const entry* best{};
			for (std::size_t i = 0; i < count_; ++i) if (!best || at(i).time < best->time) best = &at(i);
			return best;
		}
		vec2 before(int time) const noexcept
		{
			if (const auto* previous = latest(time, false)) return previous->consumed;
			return {};
		}

	public:
		void reset() noexcept { *this = {}; }
		// Recenter moves the tracked head back onto the body; drop both sides.
		void reference(std::uint64_t value) noexcept
		{
			if (reference_ == value) return;
			next_ = count_ = 0;
			target_valid_ = false;
			reference_ = value;
		}
		// The camera lost ordinary ownership or tracking; stop steering the body
		// but keep what it has already walked.
		void clear_target() noexcept { target_valid_ = false; }
		void set_target(vec2 target) noexcept
		{
			target_valid_ = reference_ && bounded(target);
			if (target_valid_) target_ = target;
		}
		// Command construction. A backwards time is a load, not a prediction replay.
		void record(int time) noexcept
		{
			if (command_seen_ && time < command_time_) { const auto reference = reference_; reset(); reference_ = reference; }
			command_seen_ = true;
			command_time_ = time;
			if (auto* saved = find(time)) { saved->target = target_; saved->has_target = target_valid_; return; }
			// Movement types which never reach the walk hook retain the carried value.
			const entry value{time, target_, before(time), target_valid_};
			history_[next_] = value;
			next_ = (next_ + 1) % history_.size();
			if (count_ < history_.size()) ++count_;
		}
		// PMove, predicted or authoritative: remaining distance for this command
		// and how far the head itself travelled since the previous command. The
		// body may only spend that travel (plus a slow settle) so an unreachable
		// head position never pulls against native locomotion.
		bool request(int time, vec2& remaining, float& head_travel) const noexcept
		{
			const entry* saved{};
			for (std::size_t i = 0; i < count_; ++i) if (at(i).time == time) { saved = &at(i); break; }
			if (!saved || !saved->has_target) return false;
			const auto* previous = latest(time, false);
			const auto walked = previous ? previous->consumed : vec2{};
			remaining = {saved->target[0] - walked[0], saved->target[1] - walked[1]};
			head_travel = previous && previous->has_target
				? std::hypot(saved->target[0] - previous->target[0], saved->target[1] - previous->target[1]) : 0.f;
			return bounded(remaining) && std::isfinite(head_travel);
		}
		// Replays of one command overwrite its result instead of integrating twice.
		void commit(int time, vec2 moved) noexcept
		{
			auto* saved = find(time);
			if (!saved || !bounded(moved)) return;
			const auto walked = before(time);
			const vec2 result{walked[0] + moved[0], walked[1] + moved[1]};
			if (bounded(result)) saved->consumed = result;
		}
		// Camera: distance already contained in the native origin at this command.
		vec2 consumed(int time) const noexcept
		{
			if (const auto* saved = latest(time, true)) return saved->consumed;
			// Older than the retained window: the nearest known value avoids a jump.
			if (const auto* first = oldest()) return first->consumed;
			return {};
		}
	};
}
