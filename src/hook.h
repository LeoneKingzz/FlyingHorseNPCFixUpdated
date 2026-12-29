#pragma warning(disable: 4100)
#pragma warning(disable : 4189)
//using std::string;
static float& g_deltaTime = (*(float*)RELOCATION_ID(523660, 410199).address());


namespace hooks
{
	using VM = RE::BSScript::Internal::VirtualMachine;
	using StackID = RE::VMStackID;
#define STATIC_ARGS [[maybe_unused]] VM *a_vm, [[maybe_unused]] StackID a_stackID, RE::StaticFunctionTag *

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
		static bool BindPapyrusFunctions(VM *vm);
		static void foms_EnsureActorMounted(STATIC_ARGS, RE::Actor *a_actor, RE::Actor *a_horse, bool needsPacOverride = false);
		static void foms_EnsureActorDisMounted(STATIC_ARGS, RE::Actor *a_actor, bool removePacOverride = false);
		static bool foms_IsRidingWithPlayer(STATIC_ARGS, RE::Actor *a_actor);
		static void register_ActorDisMount(RE::Actor *a_actor, std::chrono::milliseconds a_time, bool removePacOverride = false);
		static void AdjustActorPackage(RE::Actor *a_actor, bool add);

		static bool GetBoolVariable(RE::Actor *a_actor, std::string a_string)
		{
			auto result = false;
			a_actor->GetGraphVariableBool(a_string, result);
			return result;
		}

		static bool CallActorUtil(const char *a_fn, RE::Actor *a_actor, RE::TESPackage *a_pkg, bool a_add)
		{
			auto vm = RE::BSScript::Internal::VirtualMachine::GetSingleton();
			if (!vm || !a_actor || !a_pkg || !vm->TypeIsValid(RE::BSFixedString("ActorUtil")))
				return false;
			RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor> none;
			RE::BSScript::IFunctionArguments *args = a_add ? RE::MakeFunctionArguments(static_cast<RE::Actor *>(a_actor), static_cast<RE::TESPackage *>(a_pkg), static_cast<std::int32_t>(100), static_cast<std::int32_t>(1)) : RE::MakeFunctionArguments(static_cast<RE::Actor *>(a_actor), static_cast<RE::TESPackage *>(a_pkg));
			return vm->DispatchStaticCall(RE::BSFixedString("ActorUtil"), RE::BSFixedString(a_fn), args, none);
		}

		static void Call_Papyrus_Function(RE::Actor *a_actor, RE::BSFixedString scriptName, RE::BSFixedString functionName, RE::BSScript::IFunctionArguments *a_args)
		{
			if (auto vm = RE::BSScript::Internal::VirtualMachine::GetSingleton(); vm)
			{
				if (RE::TESForm *form = std::move(a_actor); form)
				{
					if (auto policy = vm->GetObjectHandlePolicy(); policy)
					{
						if (RE::VMHandle handle = policy->GetHandleForObject(form->GetFormType(), form); handle)
						{
							if (handle == policy->EmptyHandle())
							{
								return;
							}

							RE::BSTSmartPointer<RE::BSScript::Object> object;
							RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor> result;

							if (vm->FindBoundObject(handle, scriptName.c_str(), object))
							{
								vm->DispatchMethodCall1(object, functionName, a_args, result);
								// logger::info("actor reference valid");
							}
						}
					}
				}
			}
		}

		static bool Dismount(RE::TESIdleForm *idle, RE::Actor *a_protagonist, RE::Actor *a_target);

		static void ReMount(RE::Actor *a_actor, RE::Actor *a_horse, bool needsPacOverride = false);

		static void CheckMount(RE::Actor *a_actor, RE::Actor *a_horse, bool needsPacOverride = false, bool a_register = false);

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