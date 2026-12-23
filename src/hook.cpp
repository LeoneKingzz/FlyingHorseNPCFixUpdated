#include "hook.h"

// static const RE::BSFixedString TagMount("SoundPlay.NPCHorseMount");
// static const RE::BSFixedString TagDismount("SoundPlay.NPCHorseDismount");

namespace hooks
{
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
			if (auto a_actor = RE::TESForm::LookupByID<RE::Actor>(event->formID); a_actor)
			{
				if (event->loaded)
				{
					/*SKSE::log::trace("Loaded {}, pad5 {}, pad6 {}"
						, Actor->GetName()
						, std::bitset<8>(Event->pad5).to_string().c_str()
						, std::bitset<16>(Event->pad6).to_string().c_str());*/

					if (OnMeleeHitHook::IsHorse(a_actor))
					{
						//	SKSE::log::trace("AddAnimationGraphEventSink: {}", Actor->GetName());
						// Actor->AddAnimationGraphEventSink(animEventHandler::GetSingleton());

						// if (!GetPostLoadGame())
						// {
						// 	return RE::BSEventNotifyControl::kContinue;
						// }

						RE::NiPointer<RE::Actor> RiderPtr;

						if (a_actor->GetMountedBy(RiderPtr))
						{
							OnMeleeHitHook::FixMount(RiderPtr.get(), a_actor);
						}
						
					}
					else if (a_actor->IsOnMount())
					{
						// if (!GetPostLoadGame())
						// {
						// 	return RE::BSEventNotifyControl::kContinue;
						// }

						RE::NiPointer<RE::Actor> RidePtr;

						if (a_actor->GetMount(RidePtr))
						{
							if (OnMeleeHitHook::IsHorse(RidePtr.get()))
							{
								OnMeleeHitHook::FixMount(a_actor, RidePtr.get());
							}
						}
					}
				}
				else
				{
					if (OnMeleeHitHook::IsHorse(a_actor))
					{
						//	SKSE::log::trace("RemoveAnimationGraphEventSink: {}", Actor->GetName());
						// Actor->RemoveAnimationGraphEventSink(animEventHandler::GetSingleton());
					}
				}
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
			if (a_actor)
			{
				RE::NiPointer<RE::Actor> RiderPtr;
				if (a_actor->GetMountedBy(RiderPtr) && RiderPtr && !RiderPtr->IsPlayerRef() && strcmp(RiderPtr->GetDisplayFullName(), "Inigo") == 0)
				{
					OnMeleeHitHook::FixMount(RiderPtr.get(), a_actor);
					// OnMeleeHitHook::GetSingleton()->RegisterforUpdate(RiderPtr.get(), std::forward_as_tuple(a_actor->formID, std::chrono::steady_clock::now(), 3000ms, "Horse_Update"));
				}
			}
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
								OnMeleeHitHook::FixMount(a_actor, a_horse);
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
