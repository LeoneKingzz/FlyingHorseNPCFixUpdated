#include "hook.h"

void MessageHandler(SKSE::MessagingInterface::Message *a_msg)
{
    switch (a_msg->type)
    {
    case SKSE::MessagingInterface::kDataLoaded:
        hooks::animEventHandler::Register(false, true);
        // hooks::OnMeleeHitHook::install();

        break;

    default:

        break;
    }
}

void Init()
{
    auto messaging = SKSE::GetMessagingInterface();
    messaging->RegisterListener("SKSE", MessageHandler);
}

void Load([[maybe_unused]] bool VR)
{
    hooks::OnMeleeHitHook::install_protected();
}

void onSKSEInit()
{
    const auto papyrus = SKSE::GetPapyrusInterface();
    papyrus->Register(hooks::OnMeleeHitHook::BindPapyrusFunctions);
}

void PreLoad()
{
}