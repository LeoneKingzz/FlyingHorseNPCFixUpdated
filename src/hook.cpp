#include "hook.h"

// static const RE::BSFixedString TagMount("SoundPlay.NPCHorseMount");
// static const RE::BSFixedString TagDismount("SoundPlay.NPCHorseDismount");

namespace hooks
{

	bool OnMeleeHitHook::BindPapyrusFunctions(VM *vm)
	{
		vm->RegisterFunction("foms_EnsureActorMounted", "foms_nativefunctions", foms_EnsureActorMounted);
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

	void OnMeleeHitHook::GiveActorPackage(RE::Actor *a_actor)
	{
		auto dh = RE::TESDataHandler::GetSingleton();
		auto pkg = dh ? dh->LookupForm<RE::TESPackage>(0xB02, "FOMS.esp") : nullptr;

		if (!pkg){
			return;
		}
		bool overrideSet = CallActorUtil("AddPackageOverride", a_actor, pkg, true);
		logger::info("trip: package override through PapyrusUtil {}", overrideSet ? "sent" : "NOT available (PapyrusUtil missing?) - using the game's created-package call");

		if (!overrideSet){
			a_actor->PutCreatedPackage(pkg, true, false, true);
		}
		// a_actor->EvaluatePackage(true, false);
	}

	void OnMeleeHitHook::ReMount(RE::Actor *a_actor, RE::Actor *a_horse, bool needsPacOverride)
	{
		if(!a_actor->IsOnMount())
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
		}else
		{
			if(needsPacOverride)
			{
				GiveActorPackage(a_actor);
				// Call_Papyrus_Function(a_actor, "foms_scrcore", "foms_addPacOverride", RE::MakeFunctionArguments(std::bit_cast<RE::Actor *>(a_actor)));
			}
			a_actor->EvaluatePackage(true);
			a_horse->EvaluatePackage(true);
			a_horse->AsActorValueOwner()->SetActorValue(RE::ActorValue::kSpeedMult, 130.0f);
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
