#include "hook.h"

namespace hooks
{
	class OurEventSink :
	    public RE::BSTEventSink<RE::TESTrackedStatsEvent>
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

		RE::BSEventNotifyControl ProcessEvent(const RE::TESTrackedStatsEvent *event, RE::BSTEventSource<RE::TESTrackedStatsEvent> *)
		{
			if (!event || event->stat.empty())
			{
				return RE::BSEventNotifyControl::kContinue;
			}

			if (event->stat == "Dragon Souls Collected")
			{
				const auto player = RE::PlayerCharacter::GetSingleton();

				player->AsActorValueOwner()->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kPermanent, RE::ActorValue::kHealth, 10.0f);
				player->AsActorValueOwner()->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kPermanent, RE::ActorValue::kStamina, 10.0f);
				player->AsActorValueOwner()->ModActorValue(RE::ACTOR_VALUE_MODIFIER::kPermanent, RE::ActorValue::kMagicka, 10.0f);

				player->AsActorValueOwner()->RestoreActorValue(RE::ActorValue::kHealth, player->AsActorValueOwner()->GetPermanentActorValue(RE::ActorValue::kHealth));
				player->AsActorValueOwner()->RestoreActorValue(RE::ActorValue::kStamina, player->AsActorValueOwner()->GetPermanentActorValue(RE::ActorValue::kStamina));
				player->AsActorValueOwner()->RestoreActorValue(RE::ActorValue::kMagicka, player->AsActorValueOwner()->GetPermanentActorValue(RE::ActorValue::kMagicka));

				RE::SendHUDMessage::ShowHUDMessage("The dragon soul strengthens your vital essence.");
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
		case "blockStartOut"_h:
			// FixPermaBlock::CheckBlockBash(a_actor);
			break;

		case "blockStop"_h:
			// if (a_actor->AsActorState()->GetAttackState() == RE::ATTACK_STATE_ENUM::kBash)
			// {
			// 	if (!FixPermaBlock::GetBoolVariable(a_actor, "IsSprinting"))
			// 	{
			// 		FixPermaBlock::CheckBlockBash(a_actor, true);
			// 	}
			// }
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
		eventSourceHolder->AddEventSink<RE::TESTrackedStatsEvent>(eventSink);
	}

}
