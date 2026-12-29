#include "hook.h"

// static const RE::BSFixedString TagMount("SoundPlay.NPCHorseMount");
// static const RE::BSFixedString TagDismount("SoundPlay.NPCHorseDismount");

namespace hooks
{

	bool OnMeleeHitHook::BindPapyrusFunctions(VM *vm)
	{
		vm->RegisterFunction("foms_EnsureActorMounted", "foms_nativefunctions", foms_EnsureActorMounted);
		vm->RegisterFunction("foms_EnsureActorDisMounted", "foms_nativefunctions", foms_EnsureActorDisMounted);
		vm->RegisterFunction("foms_IsRidingWithPlayer", "foms_nativefunctions", foms_IsRidingWithPlayer);
		return true;
	}

	void OnMeleeHitHook::foms_EnsureActorMounted(STATIC_ARGS, RE::Actor *a_actor, RE::Actor *a_horse, bool needsPacOverride)
	{
		if (a_actor && a_horse)
		{
			if(needsPacOverride){
				GetSingleton()->RegisterforUpdate(a_actor, std::forward_as_tuple(a_horse->formID, std::chrono::steady_clock::now(), 5000ms, "HorsePac_Update"));
			}else{
				GetSingleton()->RegisterforUpdate(a_actor, std::forward_as_tuple(a_horse->formID, std::chrono::steady_clock::now(), 5000ms, "Horse_Update"));
			}
		}
	}

	bool OnMeleeHitHook::foms_IsRidingWithPlayer(STATIC_ARGS, RE::Actor *a_actor)
	{
		bool result = false;

		if (a_actor)
		{
			auto dh = RE::TESDataHandler::GetSingleton();
			auto fac = dh ? dh->LookupForm<RE::TESFaction>(0x802, "RideAlong.esp") : nullptr;

			if (fac && a_actor->IsInFaction(fac))
			{
				result = true;
			}
		}

		return result;
	}

	bool OnMeleeHitHook::Dismount(RE::TESIdleForm *idle, RE::Actor *a_protagonist, RE::Actor *a_target)
	{
		if (!idle || !a_protagonist || !a_target || !a_protagonist->GetActorRuntimeData().currentProcess)
		{
			return false;
		}

		return a_protagonist->GetActorRuntimeData().currentProcess->PlayIdle(a_protagonist, idle, a_target);
	}

	void OnMeleeHitHook::register_ActorDisMount(RE::Actor *a_actor, std::chrono::milliseconds a_time, bool removePacOverride)
	{

		if (removePacOverride)
		{
			GetSingleton()->RegisterforUpdate(a_actor, std::forward_as_tuple(a_actor->formID, std::chrono::steady_clock::now(), a_time, "Re_HorsePac_Update"));
		}
		else
		{
			GetSingleton()->RegisterforUpdate(a_actor, std::forward_as_tuple(a_actor->formID, std::chrono::steady_clock::now(), a_time, "Re_Horse_Update"));
		}
	}

	void OnMeleeHitHook::foms_EnsureActorDisMounted(STATIC_ARGS, RE::Actor *a_actor, bool removePacOverride)
	{
		if (a_actor)
		{
			if (a_actor->GetDistance(RE::PlayerCharacter::GetSingleton()) > 512.0f)
			{
				register_ActorDisMount(a_actor, 1000ms, removePacOverride);
				return;
			}

			if (a_actor->IsOnMount())
			{
				if (!RE::PlayerCharacter::GetSingleton()->IsOnMount() || RE::PlayerCharacter::GetSingleton()->AsActorState()->GetSitSleepState() == RE::SIT_SLEEP_STATE::kWantToStand)
				{
					RE::NiPointer<RE::Actor> a_horsePtr;

					if (a_actor->GetMount(a_horsePtr) && a_horsePtr)
					{
						if (Dismount(RE::TESForm::LookupByEditorID<RE::TESIdleForm>("Dismount"), a_actor, a_horsePtr.get()))
						{
							if(removePacOverride)
							{
								AdjustActorPackage(a_actor, false);
							}

							a_actor->EvaluatePackage(true);

							// logger::info("Dismounted Succesfully");
							
						}else
						{
							// logger::info("Dismount failed. Retrying");
							register_ActorDisMount(a_actor, 500ms, removePacOverride);
							return;
						}

					}else
					{
						// logger::info("Horse not found for dismount. Retrying");
						register_ActorDisMount(a_actor, 100ms, removePacOverride);
						return;
					}

				}else
				{
					// logger::info("Player is on mount. Aborting");
					return;
				}
			}
		}
	}

	void OnMeleeHitHook::AdjustActorPackage(RE::Actor *a_actor, bool add)
	{
		auto dh = RE::TESDataHandler::GetSingleton();
		auto pkg = dh ? dh->LookupForm<RE::TESPackage>(0xB02, "FOMS.esp") : nullptr;

		if (!pkg){
			return;
		}

		if(add)
		{
			bool overrideSet = CallActorUtil("AddPackageOverride", a_actor, pkg, true);
			// logger::info("trip: package override through PapyrusUtil {}", overrideSet ? "sent" : "NOT available (PapyrusUtil missing?) - using the game's created-package call");

			if (!overrideSet)
			{
				a_actor->PutCreatedPackage(pkg, true, false, true);
			}
			// a_actor->EvaluatePackage(true, false);
		}else
		{
			if(a_actor->GetCurrentPackage() == pkg){

				CallActorUtil("AddPackageOverride", a_actor, pkg, false);
			}

		}
	}

	void OnMeleeHitHook::ReMount(RE::Actor *a_actor, RE::Actor *a_horse, bool needsPacOverride)
	{
		if(!a_actor->IsOnMount())
		{
			if(RE::PlayerCharacter::GetSingleton()->IsOnMount())
			{
				a_horse->ActivateRef(a_actor, 1, nullptr, 1, false);

				if (needsPacOverride)
				{
					GetSingleton()->RegisterforUpdate(a_actor, std::forward_as_tuple(a_horse->formID, std::chrono::steady_clock::now(), 5000ms, "HorsePac_Update"));
				}
				else
				{
					GetSingleton()->RegisterforUpdate(a_actor, std::forward_as_tuple(a_horse->formID, std::chrono::steady_clock::now(), 5000ms, "Horse_Update"));
				}
			}

		}else
		{
			if(needsPacOverride)
			{
				AdjustActorPackage(a_actor, true);
				// Call_Papyrus_Function(a_actor, "foms_scrcore", "foms_addPacOverride", RE::MakeFunctionArguments(std::bit_cast<RE::Actor *>(a_actor)));
			}
			a_actor->EvaluatePackage(true);
			a_horse->EvaluatePackage(true);
			a_horse->AsActorValueOwner()->SetActorValue(RE::ActorValue::kSpeedMult, 130.0f);

			CheckMount(a_actor, a_horse, needsPacOverride, true); // Check for randomly fails
		}
	}

	void OnMeleeHitHook::CheckMount(RE::Actor *a_actor, RE::Actor *a_horse, bool needsPacOverride, bool a_register)
	{
		if(a_register){

			if (needsPacOverride)
			{
				GetSingleton()->RegisterforUpdate(a_actor, std::forward_as_tuple(a_horse->formID, std::chrono::steady_clock::now(), 5000ms, "Check_HorsePac_Update"));
			}
			else
			{
				GetSingleton()->RegisterforUpdate(a_actor, std::forward_as_tuple(a_horse->formID, std::chrono::steady_clock::now(), 5000ms, "Check_Horse_Update"));
			}

		}else
		{

			if (!a_actor->IsOnMount())
			{
				if (RE::PlayerCharacter::GetSingleton()->IsOnMount())
				{
					a_horse->ActivateRef(a_actor, 1, nullptr, 1, false);

					if (needsPacOverride)
					{
						GetSingleton()->RegisterforUpdate(a_actor, std::forward_as_tuple(a_horse->formID, std::chrono::steady_clock::now(), 5000ms, "HorsePac_Update"));
					}
					else
					{
						GetSingleton()->RegisterforUpdate(a_actor, std::forward_as_tuple(a_horse->formID, std::chrono::steady_clock::now(), 5000ms, "Horse_Update"));
					}
				}

			}
			//Else Do Nothing - Mounted Succesfully.
		}
	}

	class OurEventSink :
	    public RE::BSTEventSink<RE::TESObjectLoadedEvent>
	{
		OurEventSink() = default;
		OurEventSink(const OurEventSink&) = delete;
		OurEventSink(OurEventSink&&) = delete;
		OurEventSink& operator=(const OurEventSink&) = delete;
		OurEventSink& operator=(OurEventSink&&) = delete;

	public:
		static OurEventSink* GetSingleton()
		{
			static OurEventSink singleton;
			return &singleton;
		}

		RE::BSEventNotifyControl ProcessEvent(const RE::TESObjectLoadedEvent *event, RE::BSTEventSource<RE::TESObjectLoadedEvent> *)
		{
			if(!event){
				return RE::BSEventNotifyControl::kContinue;
			}

			return RE::BSEventNotifyControl::kContinue;
		}
	};

	RE::BSEventNotifyControl animEventHandler::HookedProcessEvent(RE::BSAnimationGraphEvent &a_event, RE::BSTEventSource<RE::BSAnimationGraphEvent> *src)
	{
		FnProcessEvent fn = fnHash.at(*(uint64_t *)this);

		if (!a_event.holder)
		{
			return fn ? (this->*fn)(a_event, src) : RE::BSEventNotifyControl::kContinue;
		}

		RE::Actor *a_actor = const_cast<RE::TESObjectREFR *>(a_event.holder)->As<RE::Actor>();
		switch (hash(a_event.tag.c_str(), a_event.tag.size()))
		{
		case "SoundPlay.NPCHorseMount"_h:
		case "SoundPlay.NPCHorseDismount"_h:
			break;

		default:
			break;
		}

		return fn ? (this->*fn)(a_event, src) : RE::BSEventNotifyControl::kContinue;
	}

	std::unordered_map<uint64_t, animEventHandler::FnProcessEvent> animEventHandler::fnHash;

	void OnMeleeHitHook::RegisterforUpdate(RE::Actor *a_actor, std::tuple<RE::FormID , std::chrono::steady_clock::time_point, std::chrono::milliseconds, std::string> data)
	{
		auto itt = _Timer.find(a_actor);
		if (itt == _Timer.end())
		{
			std::vector<std::tuple<RE::FormID , std::chrono::steady_clock::time_point, std::chrono::milliseconds, std::string>> Hen;
			Hen.push_back(data);
			_Timer.insert({a_actor, Hen});
		}
		else
		{
			itt->second.push_back(data);
		}
	}

	void OnMeleeHitHook::Update(RE::Actor *a_actor, [[maybe_unused]] float a_delta)
	{
		if (a_actor->GetActorRuntimeData().currentProcess && a_actor->GetActorRuntimeData().currentProcess->InHighProcess() && a_actor->Is3DLoaded())
		{

			GetSingleton()->Process_Updates(a_actor, std::chrono::steady_clock::now());
		}
	}

	void OnMeleeHitHook::Process_Updates(RE::Actor *a_actor, std::chrono::steady_clock::time_point time_now)
	{
		if (a_actor == nullptr)
		{
			return;
		}

		const auto &it = _Timer.find(a_actor);

		if (it != _Timer.end())
		{
			if (!it->second.empty())
			{
				for (auto data : it->second)
				{
					if (duration_cast<std::chrono::milliseconds>(time_now - std::get<1>(data)).count() >= std::get<2>(data).count())
					{
						switch (hash(std::get<3>(data).c_str(), std::get<3>(data).size()))
						{
						case "Horse_Update"_h:
							if (const auto a_horse = RE::TESForm::LookupByID<RE::Actor>(std::get<0>(data)); a_horse)
							{
								ReMount(a_actor, a_horse);
							}

							break;

						case "HorsePac_Update"_h:
							if (const auto a_horse = RE::TESForm::LookupByID<RE::Actor>(std::get<0>(data)); a_horse)
							{
								ReMount(a_actor, a_horse, true);
							}

							break;

						case "Check_Horse_Update"_h:
							if (const auto a_horse = RE::TESForm::LookupByID<RE::Actor>(std::get<0>(data)); a_horse)
							{
								CheckMount(a_actor, a_horse);
							}

							break;

						case "Check_HorsePac_Update"_h:
							if (const auto a_horse = RE::TESForm::LookupByID<RE::Actor>(std::get<0>(data)); a_horse)
							{
								CheckMount(a_actor, a_horse, true);
							}

							break;

						case "Re_Horse_Update"_h:
							foms_EnsureActorDisMounted(nullptr, 0, nullptr, a_actor);

							break;

						case "Re_HorsePac_Update"_h:
							foms_EnsureActorDisMounted(nullptr, 0, nullptr, a_actor, true);

							break;

						default:
							break;
						}
						std::vector<std::tuple<RE::FormID, std::chrono::steady_clock::time_point, std::chrono::milliseconds, std::string>>::iterator position = std::find(it->second.begin(), it->second.end(), data);
						if (position != it->second.end())
						{
							it->second.erase(position);
						}
					}
				}
			}
			else
			{
				_Timer.erase(it);
			}
		}
	}

	void OnMeleeHitHook::install(){

		auto eventSink = OurEventSink::GetSingleton();
		auto* eventSourceHolder = RE::ScriptEventSourceHolder::GetSingleton();
		eventSourceHolder->AddEventSink<RE::TESObjectLoadedEvent>(eventSink);
	}

}
