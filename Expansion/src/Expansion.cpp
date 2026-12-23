#include <Modloader/app/methods/SaveFileInfo.h>
#include <Modloader/app/methods/SaveSlotBackupsManager.h>
#include <Modloader/app/methods/Grdk/Wrapper.h>
#include <Modloader/app/methods/Moon/ImGuiManager.h>
#include <Modloader/app/methods/GameController.h>
#include <Modloader/app/methods/TitleScreenManager.h>
#include <Modloader/app/methods/UnityEngine/GUI.h>
#include <Modloader/modloader.h>
#include <fstream>
#include "WorldSlot.h"
#include "FrameLimit.h"
#include <Modloader/app/methods/FPSLimitSlider.h>
#include <Modloader/app/methods/GameSettings.h>
#include <Modloader/app/methods/TimeUtility.h>
#include <Modloader/app/types/GameSettings.h>
#include <Modloader/app/types/FPSLimitSlider.h>
#include <chrono>
#include <cstdlib>
#include <Modloader/app/methods/UnityEngine/Application.h>

#ifdef GENESIS_PANEL
void draw_genesis(bool title);
void genesis_title_entered();
#endif
namespace {
    #include "FrameLimit.inl"
    bool gui_registered = false;
    // The automatic backup writer can bypass SaveFileInfo. Keep rotation and deletion
    // disabled in both developer profiles. Normal primary saves still use the sandbox.
    IL2CPP_INTERCEPT(void, SaveSlotBackupsManager, PerformBackup, app::SaveSlotBackupsManager*,
                     app::SaveSlotBackup*, int32_t, app::String*) {
        modloader::info("Genesis", "Skipped automatic backup in development");
    }
    IL2CPP_INTERCEPT(void, SaveSlotBackupsManager, DeleteAllBackups, int32_t) {
        modloader::info("Genesis", "Skipped backup deletion in development");
    }
    IL2CPP_INTERCEPT(void, SaveSlotBackupsManager, CreateCurrentBackup) {
        modloader::info("Genesis", "Skipped backup rotation in development");
    }

    IL2CPP_INTERCEPT(void, SaveFileInfo, ctor, app::SaveFileInfo* self, app::String* folder,
                     app::String* name, int32_t slot, int32_t backup) {
        auto directory = modloader::base_path() / "SandboxSaves";
        if(slot>=0 && slot<10 && (genesis::steamRelease() || std::getenv("GENESIS_SHARED_WORLD"))){
            auto root=std::filesystem::weakly_canonical(modloader::base_path()).parent_path();
            directory=genesis::useStandardFolder(root,slot)?root/"SandboxSaves":root/"Worlds"/std::to_string(slot)/"SandboxSaves";
        }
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
        genesis::startingStandard=-1;
#ifdef GENESIS_PANEL
        if(genesis::unified())genesis_title_entered();
#endif
        next::TitleScreenManager::Start(self);
        if(auto* settings=graphics_settings();settings && limits::extended(settings->fields.m_targetFramerate))
            apply_limit(settings,settings->fields.m_targetFramerate);
        if (!gui_registered) app::classes::Moon::ImGuiManager::RegisterClient();
        gui_registered = true;
        title = true;
        modloader::info("Genesis", app::classes::Grdk::Wrapper::get_InitializedOk() ? "Cloud profile detected. Do not start a campaign." : "Local profile active");
    }
    IL2CPP_INTERCEPT(void, TitleScreenManager, OnDestroy, app::TitleScreenManager* self) {
#ifndef GENESIS_PANEL
        if (gui_registered) app::classes::Moon::ImGuiManager::UnregisterClient();
        gui_registered = false;
#endif
        title = false;
        next::TitleScreenManager::OnDestroy(self);
    }
    auto on_ready = modloader::event_bus().register_handler(ModloaderEvent::GameReady, [](auto) {
        ready = true;
        std::ofstream(modloader::base_path() / "Expansion.log") << "Genesis 0.1.9 GameReady\n";
    });

    IL2CPP_INTERCEPT(void, GameController, OnApplicationQuit, app::GameController* self) {
        ready = false;
        if (gui_registered) app::classes::Moon::ImGuiManager::UnregisterClient();
        gui_registered = false;
        title = false;
        next::GameController::OnApplicationQuit(self);
        // Core owns the single shutdown semaphore when running a randomized campaign.
        if(genesis::steamRelease() || std::getenv("GENESIS_WORLD"))return;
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
#ifdef GENESIS_PANEL
        draw_genesis(title);
#endif
        if (!title) return;
        // Only the explicit startup check requests a normal Unity quit, never a forced exit.
        static const bool check = std::getenv("GENESIS_CHECK_STARTUP") != nullptr;
        static const auto started = std::chrono::steady_clock::now();
        static bool requested = false;
        if (check && !requested && std::chrono::steady_clock::now() - started > std::chrono::seconds(8)) {
            requested = true;
            modloader::info("Genesis", "Requesting normal Unity quit after title check");
            app::classes::UnityEngine::Application::Quit_2();
        }
        if (!reported) {
            std::ofstream(modloader::base_path() / "Expansion.log", std::ios::app) << "Title screen label submitted\n";
            reported = true;
        }
    }
}
