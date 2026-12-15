#include <Modloader/app/methods/SaveFileInfo.h>
#include <Modloader/app/methods/Grdk/Wrapper.h>
#include <Modloader/app/methods/Moon/ImGuiManager.h>
#include <Modloader/app/methods/GameController.h>
#include <Modloader/app/methods/TitleScreenManager.h>
#include <Modloader/app/methods/UnityEngine/GUI.h>
#include <Modloader/modloader.h>
#include <fstream>

namespace {
    // The development profile uses its own local slot directory for every slot and backup.
    IL2CPP_INTERCEPT(void, SaveFileInfo, ctor, app::SaveFileInfo* self, app::String* folder,
                     app::String* name, int32_t slot, int32_t backup) {
        const auto directory = modloader::base_path() / "SandboxSaves";
        auto path = il2cpp::string_new(directory.wstring() + L"\\");
        next::SaveFileInfo::ctor(self, path, name, slot, backup);
        static bool checked = false;
        if (!checked && self->fields.m_FullSaveFilePath && self->fields.m_FullBackupSaveFilePath) {
            checked = true;
            modloader::info("Genesis", "Local slot " + il2cpp::convert_csstring(self->fields.m_FullSaveFilePath));
            modloader::info("Genesis", "Backup slot " + il2cpp::convert_csstring(self->fields.m_FullBackupSaveFilePath));
        }
    }

    bool ready = false;
    bool reported = false;
    bool title = false;
    IL2CPP_INTERCEPT(void, TitleScreenManager, Start, app::TitleScreenManager* self) {
        next::TitleScreenManager::Start(self);
        if (!title) app::classes::Moon::ImGuiManager::RegisterClient();
        title = true;
        modloader::info("Genesis", app::classes::Grdk::Wrapper::get_InitializedOk() ? "Cloud profile detected. Do not start a campaign." : "Local profile active");
    }
    IL2CPP_INTERCEPT(void, TitleScreenManager, OnDestroy, app::TitleScreenManager* self) {
        if (title) app::classes::Moon::ImGuiManager::UnregisterClient();
        title = false;
        next::TitleScreenManager::OnDestroy(self);
    }
    auto on_ready = modloader::event_bus().register_handler(ModloaderEvent::GameReady, [](auto) {
        ready = true;
        std::ofstream(modloader::base_path() / "Expansion.log") << "Genesis 0.1.0 GameReady\n";
    });

    IL2CPP_INTERCEPT(void, GameController, OnApplicationQuit, app::GameController* self) {
        ready = false;
        if (title) app::classes::Moon::ImGuiManager::UnregisterClient();
        title = false;
        next::GameController::OnApplicationQuit(self);
        modloader::shutdown();
        std::ofstream(modloader::base_path() / "Expansion.log", std::ios::app) << "Loader shutdown complete\n";
    }

    IL2CPP_INTERCEPT(void, GameController, OnGUI, app::GameController* self) {
        next::GameController::OnGUI(self);
        if (!ready) return;
        static bool first = true;
        if (first) {
            first = false;
            modloader::info("Genesis", "GUI active");
        }
        if (!title) return;
        app::classes::UnityEngine::GUI::Label_1(
            app::Rect{24.f, 85.f, 310.f, 32.f}, il2cpp::string_new("Genesis 0.1.0  |  Expansion active  |  Dev build"));
        if (!reported) {
            std::ofstream(modloader::base_path() / "Expansion.log", std::ios::app) << "Title screen label submitted\n";
            reported = true;
        }
    }
}
