#include <std_include.hpp>
#include "adaptive_triggers.hpp"
#include "../adaptive_trigger_effects.hpp"
#include "weapon_interaction.hpp"
#include "weapon_carry_runtime.hpp"
#include "underbarrel_runtime.hpp"
#include "native_ammunition.hpp"
#include "../settings.hpp"
#include "component/command.hpp"
#include "component/console.hpp"
#include "component/scheduler.hpp"
#include "game/dvars.hpp"
#include "game/game.hpp"
#include "loader/component_loader.hpp"

#include <condition_variable>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <thread>

namespace vr::gameplay::weapons::adaptive_triggers
{
	namespace
	{
		namespace effects = vr::adaptive_triggers;
		using effect_pair = std::array<effects::effect, 2>;

		// Toolkit C API (psvr2_toolkit_capi.dll). Results: 0 ok, -1 driver
		// inactive, -2 no slot, -3 timeout, -4 invalid parameter. The controller
		// argument is 0=left, 1=right; the command is passed by address.
		constexpr int result_ok = 0, result_driver_inactive = -1;
		using init_function = int(*)();
		using deinit_function = void(*)();
		using active_function = bool(*)();
		using set_function = int(*)(std::uint8_t, const effects::wire_command*);

		// The toolkit call waits for its driver to acknowledge, for up to five
		// seconds. All of it therefore lives on this worker; gameplay only
		// publishes the latest wanted pair and never blocks.
		class toolkit_client
		{
			std::mutex mutex_;
			std::condition_variable wake_;
			std::thread worker_;
			effect_pair wanted_{};
			bool stop_{}, started_{};

			HMODULE library_{};
			init_function init_{};
			deinit_function deinit_{};
			active_function active_{};
			set_function set_{};
			bool slot_{};
			effect_pair sent_{};
			std::chrono::steady_clock::time_point retry_at_{};

		public:
			std::atomic_bool library_loaded{}, connected{};
			std::atomic_uint64_t commands{}, failures{};
			std::atomic_int last_result{};

		private:
			static std::filesystem::path library_path()
			{
				// The toolkit records its install directory here for API users.
				char temp[MAX_PATH]{};
				const auto length = GetTempPathA(MAX_PATH, temp);
				if (!length || length > MAX_PATH) return {};
				std::ifstream file(std::filesystem::path(temp) / "psvr2tk_capi_path.txt");
				std::string directory;
				if (!file.is_open() || !std::getline(file, directory) || directory.empty()) return {};
				while (!directory.empty() && (directory.back() == '\r' || directory.back() == ' ')) directory.pop_back();
				const auto path = std::filesystem::path(directory) / "psvr2_toolkit_capi.dll";
				std::error_code error;
				return path.is_absolute() && std::filesystem::is_regular_file(path, error) ? path : std::filesystem::path{};
			}
			bool connect()
			{
				if (!library_)
				{
					const auto path = library_path();
					if (path.empty()) return false;
					library_ = LoadLibraryExW(path.c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
					if (!library_) return false;
					init_ = reinterpret_cast<init_function>(GetProcAddress(library_, "psvr2_toolkit_init"));
					deinit_ = reinterpret_cast<deinit_function>(GetProcAddress(library_, "psvr2_toolkit_deinit"));
					active_ = reinterpret_cast<active_function>(GetProcAddress(library_, "psvr2_toolkit_get_driver_active"));
					set_ = reinterpret_cast<set_function>(GetProcAddress(library_, "psvr2_toolkit_set_trigger_effect"));
					if (!init_ || !deinit_ || !active_ || !set_)
					{
						// An incompatible library is never called.
						init_ = nullptr; deinit_ = nullptr; active_ = nullptr; set_ = nullptr;
						return false;
					}
					library_loaded = true;
				}
				if (!init_) return false;
				if (!slot_) slot_ = init_() == result_ok;
				return slot_ && active_();
			}
			void deliver(const effect_pair& wanted)
			{
				for (int hand = 0; hand < 2; ++hand)
				{
					if (wanted[hand] == sent_[hand]) continue;
					const auto command = effects::to_wire(wanted[hand]);
					const auto result = set_(static_cast<std::uint8_t>(hand), &command);
					last_result = result;
					++commands;
					if (result == result_ok) { sent_[hand] = wanted[hand]; continue; }
					++failures;
					if (result == result_driver_inactive)
					{
						// The driver forgets a vanished client's effects itself.
						connected = false;
						sent_ = {};
						return;
					}
				}
			}
			void run()
			{
				std::unique_lock lock(mutex_);
				for (;;)
				{
					wake_.wait_for(lock, std::chrono::seconds(1), [this] { return stop_ || wanted_ != sent_; });
					const auto wanted = stop_ ? effect_pair{} : wanted_;
					const bool stopping = stop_;
					lock.unlock();
					const auto now = std::chrono::steady_clock::now();
					// Load the toolkit only once an effect is actually wanted.
					if (!connected && !stopping && wanted != effect_pair{} && now >= retry_at_)
					{
						connected = connect();
						if (!connected) retry_at_ = now + std::chrono::seconds(5);
					}
					if (connected) deliver(wanted);
					if (stopping)
					{
						if (slot_ && deinit_) deinit_();
						slot_ = false;
						connected = false;
						return;
					}
					lock.lock();
					// Without a driver, drop the request instead of spinning on it.
					if (!connected && !stop_) wake_.wait_for(lock, std::chrono::seconds(1), [this] { return stop_; });
				}
			}

		public:
			void publish(const effect_pair& wanted)
			{
				{
					const std::lock_guard lock(mutex_);
					if (stop_) return;
					if (!started_)
					{
						if (wanted == effect_pair{}) return;
						started_ = true;
						worker_ = std::thread([this] { run(); });
					}
					if (wanted_ == wanted) return;
					wanted_ = wanted;
				}
				wake_.notify_one();
			}
			void shutdown()
			{
				{
					const std::lock_guard lock(mutex_);
					stop_ = true;
				}
				wake_.notify_one();
				if (worker_.joinable()) worker_.join();
			}
		};

		toolkit_client client;
		std::mutex shot_mutex;
		std::array<effects::shot_tracker, 2> shots;
		std::atomic_bool alive{true};
		game::dvar_t *enabled{}, *strength{};
		std::array<effects::hand_state, 2> last_states{};
		effect_pair last_wanted{};

		static_assert(offsetof(game::WeaponDef, weapClass) == 0x5d0);

		void tick()
		{
			if (!alive.load()) return;
			std::array<effects::hand_state, 2> states{};
			const auto* paused = game::Dvar_FindVar("cl_paused");
			const bool gameplay = game::CL_IsCgameInitialized() && *game::keyCatchers == 0 && paused && paused->current.integer == 0;
			const auto input = controller_input::latest();
			const float scale = enabled && enabled->current.enabled && strength ? strength->current.value : 0.f;
			if (gameplay && scale > 0.f && input.focused && firing_enabled())
			{
				const auto owner = carry::active() ? carry::current_hold() : current_hold();
				const auto* ps = game::CG_GetPredictedPlayerState(0);
				if (owner.can_fire() && ps)
				{
					const auto hand = static_cast<int>(owner.rear);
					const auto* definition = game::weapon_defs[owner.weapon & 0x1ffu];
					if (definition && input.aim[hand].valid)
					{
						auto& state = states[hand];
						state.fires = true;
						state.weapon_class = static_cast<int>(definition->weapClass);
						const auto ammo = native_ammunition::observe(ps);
						state.empty = ammo.valid && ammo.weapon == owner.weapon && ammo.loaded <= 0;
					}
					const auto module = underbarrel::current(owner.id());
					if (module.active && !module.fault && module.grip == underbarrel::contact_role::firing)
					{
						const auto other = underbarrel::module_grip_hand(module);
						if (valid_hand(other) && static_cast<int>(other) != hand && input.aim[static_cast<int>(other)].valid)
						{
							auto& state = states[static_cast<int>(other)];
							state.fires = true;
							state.module = true;
						}
					}
				}
			}
			effect_pair wanted{};
			const auto now = effects::clock::now();
			{
				const std::lock_guard lock(shot_mutex);
				for (int hand = 0; hand < 2; ++hand)
				{
					if (!states[hand].fires) shots[hand].reset();
					wanted[hand] = effects::select(states[hand], shots[hand].frequency(now), scale);
				}
			}
			last_states = states;
			last_wanted = wanted;
			client.publish(wanted);
		}
	}

	void shot(const int hand, const controller_input::clock::time_point at) noexcept
	{
		if (hand < 0 || hand > 1 || !alive.load()) return;
		const std::lock_guard lock(shot_mutex);
		shots[hand].shot(at);
	}

	class component final : public component_interface
	{
	public:
		void post_unpack() override
		{
			enabled = dvars::register_bool(settings::adaptive_triggers.name, settings::adaptive_triggers.default_value, game::DVAR_FLAG_SAVED,
				"PS VR2 Sense adaptive trigger effects; requires the PlayStation VR2 Toolkit driver");
			const auto& gain = settings::adaptive_trigger_strength;
			strength = dvars::register_float(gain.name, gain.default_value, gain.min, gain.max, game::DVAR_FLAG_SAVED,
				"Adaptive trigger resistance and kick strength; zero disables the effects");
			command::add("vr_adaptive_trigger_status", [] {
				const auto describe = [](const effects::effect& value) {
					return std::format("{}:{}/{}/{}/{}", static_cast<int>(value.kind), value.parameters[0],
						value.parameters[1], value.parameters[2], value.parameters[3]);
				};
				console::info("[VR adaptive triggers] enabled=%d strength=%.2f toolkit_library=%d driver_connected=%d commands=%llu failed=%llu last_result=%d\n",
					enabled && enabled->current.enabled, strength ? strength->current.value : 0.f, client.library_loaded.load(),
					client.connected.load(), client.commands.load(), client.failures.load(), client.last_result.load());
				console::info("left fires=%d class=%d empty=%d module=%d effect=%s | right fires=%d class=%d empty=%d module=%d effect=%s\n",
					last_states[0].fires, last_states[0].weapon_class, last_states[0].empty, last_states[0].module, describe(last_wanted[0]).c_str(),
					last_states[1].fires, last_states[1].weapon_class, last_states[1].empty, last_states[1].module, describe(last_wanted[1]).c_str());
			});
			scheduler::loop(tick, scheduler::pipeline::main);
		}
		void pre_destroy() override
		{
			alive = false;
			client.shutdown();
		}
	};
}

REGISTER_COMPONENT(vr::gameplay::weapons::adaptive_triggers::component)
