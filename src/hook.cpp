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
			if (a_actor)
			{
				RE::NiPointer<RE::Actor> RiderPtr;
				if (a_actor->GetMountedBy(RiderPtr) && !RiderPtr->IsPlayerRef())
				{
					OnMeleeHitHook::FixMount(RiderPtr.get(), a_actor);
				}
			}
			break;

		default:
			break;
		}

		return fn ? (this->*fn)(a_event, src) : RE::BSEventNotifyControl::kContinue;
	}

	std::unordered_map<uint64_t, animEventHandler::FnProcessEvent> animEventHandler::fnHash;

	void OnMeleeHitHook::install(){

		auto eventSink = OurEventSink::GetSingleton();
		auto* eventSourceHolder = RE::ScriptEventSourceHolder::GetSingleton();
		eventSourceHolder->AddEventSink<RE::TESObjectLoadedEvent>(eventSink);
	}

}
