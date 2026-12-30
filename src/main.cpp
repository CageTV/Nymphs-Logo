// NymphsLogo: shows the Nymphs Savage World emblem once per new game, a while after character creation.
#include "PCH.h"
#include "SKSEMenuFramework.h"

namespace
{
	constexpr auto kIni = ".\\Data\\SKSE\\Plugins\\NymphsLogo.ini";
	constexpr auto kImage = "Data\\Interface\\nymphs\\nymphs_logo.png";
	constexpr std::uint32_t kPluginID = 'NLGO';
	constexpr std::uint32_t kRecord = 'STAT';

	struct State
	{
		std::uint8_t pending = 0;  // 1 = new game, logo not shown yet
		float        waited = 0.0f;
	};

	// Written by the game thread (new game, load, revert), advanced by the render thread.
	std::atomic<bool>  pending{ false };
	std::atomic<float> waited{ 0.0f };
	std::atomic<float> showing{ -1.0f };  // seconds since the logo appeared, -1 = not showing

	bool          logged = false;
	std::uint32_t frames = 0;

	float delaySeconds = 120.0f;
	float fadeIn = 2.0f;
	float hold = 4.0f;
	float fadeOut = 2.5f;
	float heightFraction = 0.42f;  // of the screen height

	float ReadFloat(const char* a_key, float a_default)
	{
		char buf[32]{};
		GetPrivateProfileStringA("Logo", a_key, "", buf, sizeof(buf), kIni);
		if (!buf[0]) {
			return a_default;
		}
		const float v = std::strtof(buf, nullptr);
		return (v >= 0.0f) ? v : a_default;
	}

	bool Blocked()
	{
		auto* ui = RE::UI::GetSingleton();
		auto* player = RE::PlayerCharacter::GetSingleton();
		if (!ui || !player || !player->Is3DLoaded()) {
			return true;
		}
		if (auto* camera = RE::PlayerCamera::GetSingleton(); camera && camera->IsInFreeCameraMode()) {
			return true;  // a free camera (TFCam idle camera and the like): wait until the player is back
		}
		return ui->GameIsPaused() || ui->IsMenuOpen(RE::LoadingMenu::MENU_NAME) || ui->IsMenuOpen(RE::MainMenu::MENU_NAME) ||
		       ui->IsMenuOpen(RE::FaderMenu::MENU_NAME) || ui->IsMenuOpen(RE::DialogueMenu::MENU_NAME) || !ui->IsShowingMenus() ||
		       SKSEMenuFramework::IsAnyBlockingWindowOpened();
	}

	void __stdcall Frame()
	{
		using namespace ImGuiMCP;
		if (!pending && showing < 0.0f) {
			return;
		}
		const float dt = std::clamp(GetIO()->DeltaTime, 0.0f, 0.1f);

		// Character creation (re)starts the countdown, so the delay is measured from the last time it closed.
		if (auto* ui = RE::UI::GetSingleton(); ui && ui->IsMenuOpen(RE::RaceSexMenu::MENU_NAME)) {
			waited = 0.0f;
			return;
		}
		if (Blocked()) {
			return;  // paused, loading, in a menu or talking: neither the countdown nor the logo advances
		}

		if (showing < 0.0f) {
			waited = waited + dt;
			auto* player = RE::PlayerCharacter::GetSingleton();
			if (waited < delaySeconds || player->IsInCombat()) {
				return;
			}
			showing = 0.0f;
			pending = false;
			SKSE::log::info("Showing the logo");
		}

		const float t = showing + dt;
		const float total = fadeIn + hold + fadeOut;
		if (t >= total) {
			showing = -1.0f;
			logged = false;
			SKSE::log::info("Logo finished after {} drawn frames", frames);
			frames = 0;
			return;
		}
		showing = t;

		float a = 1.0f;
		if (t < fadeIn) {
			a = t / fadeIn;
		} else if (t > fadeIn + hold) {
			a = 1.0f - (t - fadeIn - hold) / fadeOut;
		}
		a = a * a * (3.0f - 2.0f * a);

		static ImTextureID tex = SKSEMenuFramework::LoadTexture(kImage);
		const auto* io = GetIO();
		if (!logged) {
			logged = true;
			SKSE::log::info("Drawing: image {}, screen {}x{}", tex ? "loaded" : "FAILED TO LOAD", io->DisplaySize.x, io->DisplaySize.y);
		}
		if (!tex) {
			return;
		}
		const float size = io->DisplaySize.y * heightFraction;  // the image is square
		const float x = (io->DisplaySize.x - size) * 0.5f;
		const float y = io->DisplaySize.y * 0.18f + (1.0f - a) * 8.0f;
		const auto  col = (static_cast<ImU32>(a * 255.0f) << 24) | 0x00FFFFFFu;
		++frames;
		ImDrawListManager::AddImage(GetForegroundDrawList(), tex, ImVec2(x, y), ImVec2(x + size, y + size), ImVec2(0, 0), ImVec2(1, 1), col);
	}

	// SKSE Menu Framework page: the delay, and a button to see the emblem without starting a new game.
	void __stdcall RenderSettings()
	{
		using namespace ImGuiMCP;
		int seconds = static_cast<int>(delaySeconds);
		if (SliderInt("Delay after character creation (seconds)", &seconds, 5, 600)) {
			delaySeconds = static_cast<float>(seconds);
		}
		if (IsItemDeactivatedAfterEdit()) {
			const auto value = std::to_string(seconds);
			if (WritePrivateProfileStringA("Logo", "fDelaySeconds", value.c_str(), kIni)) {
				SKSE::log::info("Delay set to {} seconds", seconds);
			} else {
				SKSE::log::warn("Could not save the delay to the ini (error {})", GetLastError());
			}
		}
		if (pending) {
			Text("This game: %d of %d seconds counted.", static_cast<int>(waited.load()), seconds);
		} else {
			Text("The logo is not waiting to show in this game.");
		}
		if (Button("Show logo now")) {
			frames = 0;
			showing = 0.0f;
			SKSE::log::info("Test requested from the menu");
		}
		Text("Close this menu to see it.");
	}

	void Reset()
	{
		pending = false;
		waited = 0.0f;
		showing = -1.0f;
	}

	void Save(SKSE::SerializationInterface* a_intfc)
	{
		const State s{ static_cast<std::uint8_t>(pending ? 1 : 0), waited.load() };
		if (!a_intfc->WriteRecord(kRecord, 1, s)) {
			SKSE::log::error("Could not write to the co-save");
		}
	}

	void Load(SKSE::SerializationInterface* a_intfc)
	{
		std::uint32_t type, version, length;
		while (a_intfc->GetNextRecordInfo(type, version, length)) {
			State s;
			if (type == kRecord && version == 1 && a_intfc->ReadRecordData(s) == sizeof(s)) {
				pending = s.pending != 0;
				waited = s.waited;
			}
		}
	}

	void Revert(SKSE::SerializationInterface*)
	{
		Reset();
	}

	void OnMessage(SKSE::MessagingInterface::Message* a_msg)
	{
		switch (a_msg->type) {
		case SKSE::MessagingInterface::kPostLoad:
			if (SKSEMenuFramework::IsInstalled()) {
				SKSEMenuFramework::AddHudElement(Frame);
				SKSEMenuFramework::SetSection("Nymphs Logo");
				SKSEMenuFramework::AddSectionItem("Settings", RenderSettings);
			} else {
				SKSE::log::warn("SKSE Menu Framework not found: no logo");
			}
			break;
		case SKSE::MessagingInterface::kNewGame:
			Reset();
			pending = true;
			SKSE::log::info("New game: logo due {} seconds after character creation", delaySeconds);
			break;
		default:
			break;
		}
	}

	void SetupLog()
	{
		const auto dir = SKSE::log::log_directory();
		if (!dir) {
			return;
		}
		auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>((*dir / "NymphsLogo.log").string(), true);
		auto log = std::make_shared<spdlog::logger>("NymphsLogo", std::move(sink));
		log->set_level(spdlog::level::info);
		log->flush_on(spdlog::level::info);
		spdlog::set_default_logger(std::move(log));
	}
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
	SKSE::Init(a_skse);
	SetupLog();
	delaySeconds = ReadFloat("fDelaySeconds", delaySeconds);
	fadeIn = ReadFloat("fFadeInSeconds", fadeIn);
	hold = ReadFloat("fHoldSeconds", hold);
	fadeOut = ReadFloat("fFadeOutSeconds", fadeOut);
	heightFraction = ReadFloat("fHeight", heightFraction);

	auto* serialization = SKSE::GetSerializationInterface();
	serialization->SetUniqueID(kPluginID);
	serialization->SetSaveCallback(Save);
	serialization->SetLoadCallback(Load);
	serialization->SetRevertCallback(Revert);
	SKSE::GetMessagingInterface()->RegisterListener(OnMessage);
	return true;
}
