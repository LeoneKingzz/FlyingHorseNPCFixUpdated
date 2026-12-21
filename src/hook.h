#pragma warning(disable: 4100)
#pragma warning(disable : 4189)
//using std::string;
static float& g_deltaTime = (*(float*)RELOCATION_ID(523660, 410199).address());


namespace hooks
{
	class OnMeleeHitHook
	{
	public:

		static OnMeleeHitHook* GetSingleton()
		{
			static OnMeleeHitHook avInterface;
			return &avInterface;
		}

		static void install();

		static void install_protected()
		{
			Install_Update();
		}

		void Update(RE::Actor *a_actor, float a_delta);
		void RegisterforUpdate(RE::Actor *a_actor, std::tuple<RE::FormID , std::chrono::steady_clock::time_point, std::chrono::milliseconds, std::string> data);
		void Process_Updates(RE::Actor *a_actor, std::chrono::steady_clock::time_point time_now);

		static void SetFlyState(RE::Actor *a_actor, RE::FLY_STATE a_state)
		{
			using func_t = bool (*)(RE::Actor *, std::uint32_t);
			static REL::Relocation<func_t> func{RELOCATION_ID(36922, 37947)};
			func(a_actor, static_cast<std::uint32_t>(a_state));
		}

		static bool GetBoolVariable(RE::Actor *a_actor, std::string a_string)
		{
			auto result = false;
			a_actor->GetGraphVariableBool(a_string, result);
			return result;
		}

		static void FixMount(RE::Actor *a_passenger, RE::Actor *a_horse)
		{
			// auto root = a_horse->Get3D();
			// if (!root || !a_passenger->Get3D())
			// 	return;
			// const float hyaw = a_horse->data.angle.z;
			// float yaw = hyaw;
			// RE::NiPoint3 pos;

			// static RE::BSFixedString anchorName("SaddleBone");
			// RE::NiAVObject *anchor = root->GetObjectByName(anchorName);
			// const RE::NiPoint3 base = anchor ? anchor->world.translate : root->world.translate;
			// RE::NiPoint3 offset;

			// offset = {0.0f, -4.0f, -4.0f}; // side, back, up

			// pos = base + root->world.rotate * offset;
			
			// // if (!a_passenger->GetCharController()->flags.all(RE::CHARACTER_FLAGS::kAllowJumpNoContact))
			// // {
			// // 	a_horse->GetCharController()->flags |= RE::CHARACTER_FLAGS::kNoCharacterCollisions;
			// // }
			// a_passenger->data.location = pos;
			// a_passenger->data.angle = RE::NiPoint3{0.0f, 0.0f, yaw};
			// a_passenger->Update3DPosition(true);

			// if (!GetBoolVariable(a_passenger, "bIsRiding"))
			// {
			// 	a_passenger->NotifyAnimationGraph("HorseEnterInstant");
			// }

			// if (auto* hc = a_horse->GetCharController()) hc->flags.reset(RE::CHARACTER_FLAGS::kNoCharacterCollisions);

			// auto* pc = a_passenger->GetCharController();
            // if (pc) pc->SetLinearVelocityImpl(RE::hkVector4(0.0f, 0.0f, 0.0f, 0.0f));

			// a_horse->GetActorRuntimeData().movementController->actor = a_passenger;
			// a_horse->GetActorRuntimeData().actorMover->actor = a_passenger;
			// a_horse->ActivateRef(a_passenger, 1, nullptr, 1, true);

			// a_passenger->SetMotionType(RE::hkpMotion::MotionType::kCharacter);
			a_passenger->SetGraphVariableBool("bAnimationDriven", false);
			// a_horse->GetCharController()->context.currentState;
			// a_horse->GetActorRuntimeData().movementController->;

			a_passenger->GetCharController()->flags |= RE::CHARACTER_FLAGS::kNoCharacterCollisions;
			// a_horse->SetGraphVariableBool("bSprintOK", true);
		}

		//	SKSE::log::trace("Fixing mount physics between {} and {}.", Rider->GetName(), Mount->GetName());
		// Rider->SetGraphVariableBool("bIsRiding", true);
		// Mount->GetActorRuntimeData().movementController.get()->SetControlsDriven();
		// Rider->GetCharController();
		// Rider->SetGraphVariableBool("bAnimationDriven", true);
		// Mount->SetGraphVariableBool("bAnimationDriven", true);
		// a_passenger->SetGraphVariableBool("bSprintOK", false);
		// RE::SendHUDMessage::ShowHUDMessage("Adjusted Mount for NPC");

		static bool IsHorse(RE::Actor *Actor)
		{
			// TODO: Does it cover all the cases?
			if (Actor->IsHorse() || Actor->IsAMount())
			{
				return true;
			}

			return false;
		}

	private:
		OnMeleeHitHook() = default;
		OnMeleeHitHook(const OnMeleeHitHook&) = delete;
		OnMeleeHitHook(OnMeleeHitHook&&) = delete;
		~OnMeleeHitHook() = default;

		OnMeleeHitHook& operator=(const OnMeleeHitHook&) = delete;
		OnMeleeHitHook& operator=(OnMeleeHitHook&&) = delete;

	protected:
		struct Actor_Update
		{
			static void thunk(RE::Actor *a_actor, float a_delta)
			{
				func(a_actor, a_delta);
				GetSingleton()->Update(a_actor, g_deltaTime);
			}
			static inline REL::Relocation<decltype(thunk)> func;
		};

		static void Install_Update()
		{
			stl::write_vfunc<RE::Character, 0xAD, Actor_Update>();
		}
		std::unordered_map<RE::Actor *, std::vector<std::tuple<RE::FormID , std::chrono::steady_clock::time_point, std::chrono::milliseconds, std::string>>> _Timer;
	};

	class animEventHandler
	{
	private:
		template <class Ty>
		static Ty SafeWrite64Function(uintptr_t addr, Ty data)
		{
			DWORD oldProtect;
			void *_d[2];
			memcpy(_d, &data, sizeof(data));
			size_t len = sizeof(_d[0]);

			VirtualProtect((void *)addr, len, PAGE_EXECUTE_READWRITE, &oldProtect);
			Ty olddata;
			memset(&olddata, 0, sizeof(Ty));
			memcpy(&olddata, (void *)addr, len);
			memcpy((void *)addr, &_d[0], len);
			VirtualProtect((void *)addr, len, oldProtect, &oldProtect);
			return olddata;
		}

		typedef RE::BSEventNotifyControl (animEventHandler::*FnProcessEvent)(RE::BSAnimationGraphEvent &a_event, RE::BSTEventSource<RE::BSAnimationGraphEvent> *dispatcher);

		RE::BSEventNotifyControl HookedProcessEvent(RE::BSAnimationGraphEvent &a_event, RE::BSTEventSource<RE::BSAnimationGraphEvent> *src);

		static void HookSink(uintptr_t ptr)
		{
			FnProcessEvent fn = SafeWrite64Function(ptr + 0x8, &animEventHandler::HookedProcessEvent);
			fnHash.insert(std::pair<uint64_t, FnProcessEvent>(ptr, fn));
		}

	public:
		static animEventHandler *GetSingleton()
		{
			static animEventHandler singleton;
			return &singleton;
		}

		// // override BSTEventSink
		// virtual RE::BSEventNotifyControl ProcessEvent(const RE::BSAnimationGraphEvent *a_event, RE::BSTEventSource<RE::BSAnimationGraphEvent> *a_eventSource) override;

		/*Hook anim event sink*/
		static void Register(bool player, bool NPC)
		{
			if (player)
			{
				logger::info("Sinking animation event hook for player");
				REL::Relocation<uintptr_t> pcPtr{RE::VTABLE_PlayerCharacter[2]};
				HookSink(pcPtr.address());
			}
			if (NPC)
			{
				logger::info("Sinking animation event hook for NPC");
				REL::Relocation<uintptr_t> npcPtr{RE::VTABLE_Character[2]};
				HookSink(npcPtr.address());
			}
			logger::info("Sinking complete.");
		}

		static void RegisterForPlayer()
		{
			Register(true, false);
		}

	protected:
		static std::unordered_map<uint64_t, FnProcessEvent> fnHash;
	};
};

constexpr uint32_t hash(const char *data, size_t const size) noexcept
{
	uint32_t hash = 5381;

	for (const char *c = data; c < data + size; ++c)
	{
		hash = ((hash << 5) + hash) + (unsigned char)*c;
	}

	return hash;
}

constexpr uint32_t operator"" _h(const char *str, size_t size) noexcept
{
	return hash(str, size);
}