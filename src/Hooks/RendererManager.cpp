#include "PCH.h"

#include "Hooks/RendererManager.h"

#include "Config.h"
#include "ImeHost.h"
#include "InputPanel.h"
#include "Hooks/WindowsManager.h"

#include <imgui.h>
#include <imgui_impl_dx11.h>

namespace
{
	std::string FindChineseFont()
	{
		wchar_t windowsDirectory[MAX_PATH]{};
		if (!GetWindowsDirectoryW(windowsDirectory, MAX_PATH)) {
			return {};
		}

		const auto fontsDirectory = std::filesystem::path(windowsDirectory) / L"Fonts";
		for (const auto* name : { L"msyh.ttc", L"msyh.ttf", L"simhei.ttf", L"simsun.ttc" }) {
			const auto path = fontsDirectory / name;
			if (std::filesystem::exists(path)) {
				return path.string();
			}
		}
		return {};
	}

	float ReadConfiguredUiScale()
	{
		wchar_t executablePath[MAX_PATH]{};
		if (!GetModuleFileNameW(nullptr, executablePath, MAX_PATH)) {
			return 1.0f;
		}

		const auto iniPath =
			std::filesystem::path(executablePath).parent_path() / L"Data" / L"SKSE" / L"Plugins" / L"SSEDisplayTweaks.ini";
		if (!std::filesystem::exists(iniPath)) {
			return 1.0f;
		}

		wchar_t value[32]{};
		GetPrivateProfileStringW(
			L"SimpleChineseInput",
			L"Scale",
			L"",
			value,
			static_cast<DWORD>(std::size(value)),
			iniPath.c_str());
		if (value[0] == L'\0') {
			return 1.0f;
		}

		const float scale = std::wcstof(value, nullptr);
		return scale >= 0.5f && scale <= 2.0f ? scale : 1.0f;
	}

	float CalculateUiScale(HWND a_window)
	{
		RECT client{};
		if (!a_window || !GetClientRect(a_window, &client)) {
			return 1.0f;
		}

		const float height = static_cast<float>(client.bottom - client.top);
		if (height <= 0.0f) {
			return 1.0f;
		}

		const float resolutionScale = std::clamp(height / 1080.0f, 0.75f, 2.0f);
		return std::clamp(resolutionScale * ReadConfiguredUiScale(), 0.6f, 2.5f);
	}
}

void Hooks::RendererManager::Hook_InitD3D::hooked()
{
	oldFunc();

	if (!g_active.load() || RendererManager::GetSingleton()->m_bInitialized.load()) {
		return;
	}

	auto* renderer = RE::BSGraphics::Renderer::GetSingleton();
	if (!renderer || !renderer->data.renderWindows) {
		ERROR("[Renderer] Failed to get renderer data.");
		return;
	}

	auto* swapChain = renderer->data.renderWindows->swapChain;
	if (!swapChain) {
		ERROR("[Renderer] Failed to get swap chain.");
		return;
	}

	DXGI_SWAP_CHAIN_DESC desc{};
	if (FAILED(swapChain->GetDesc(&desc)) || !desc.OutputWindow) {
		ERROR("[Renderer] Failed to get swap chain window.");
		return;
	}

	IMEPanel::GetSingleton()->Initialize(desc.OutputWindow);
	Hooks::WindowsManager::GetSingleton()->Install(desc.OutputWindow);
	ImeHost::GetSingleton()->Start(desc.OutputWindow);
	INFO("Installed IME window hook on HWND 0x{:X}.", reinterpret_cast<std::uintptr_t>(desc.OutputWindow));

	const float uiScale = CalculateUiScale(desc.OutputWindow);
	Configs::fUiScale = uiScale;
	INFO("[Renderer] IME preview scale: {:.2f}.", uiScale);

	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	auto& io = ImGui::GetIO();
	io.IniFilename = nullptr;
	io.LogFilename = nullptr;
	io.DeltaTime = 1.0f / 60.0f;
	ImGui::StyleColorsDark();
	auto& style = ImGui::GetStyle();
	style.WindowRounding = 10.0f * uiScale;
	style.WindowBorderSize = 1.0f;
	style.WindowPadding = ImVec2(10.0f * uiScale, 7.0f * uiScale);
	style.ItemSpacing = ImVec2(6.0f * uiScale, 4.0f * uiScale);
	style.FrameRounding = 6.0f * uiScale;
	style.Colors[ImGuiCol_WindowBg] = ImVec4(0.435f, 0.490f, 0.459f, 0.94f);
	style.Colors[ImGuiCol_Border] = ImVec4(0.651f, 0.710f, 0.675f, 0.45f);
	style.Colors[ImGuiCol_Text] = ImVec4(0.945f, 0.929f, 0.902f, 1.0f);
	style.Colors[ImGuiCol_Header] = ImVec4(0.549f, 0.482f, 0.447f, 0.95f);
	style.Colors[ImGuiCol_HeaderHovered] = style.Colors[ImGuiCol_Header];
	style.Colors[ImGuiCol_HeaderActive] = style.Colors[ImGuiCol_Header];

	const auto fontPath = FindChineseFont();
	ImFont* font = nullptr;
	if (!fontPath.empty()) {
		font = io.Fonts->AddFontFromFileTTF(
			fontPath.c_str(),
			16.0f * uiScale,
			nullptr,
			io.Fonts->GetGlyphRangesChineseFull());
	}
	if (!font) {
		WARN("[Renderer] Chinese font not found; the IME preview uses the default ASCII font.");
		io.Fonts->AddFontDefault();
	}
	io.Fonts->Build();

	if (!ImGui_ImplDX11_Init(renderer->data.forwarder, renderer->data.context)) {
		ERROR("[Renderer] Failed to initialize ImGui for D3D11.");
		ImGui::DestroyContext();
		return;
	}

	RendererManager::GetSingleton()->m_bInitialized.store(true);
	INFO("[Renderer] In-game IME preview initialized.");
}

void Hooks::RendererManager::Hook_D3D_Present::hooked(std::uint32_t a_p1)
{
	IMEPanel::GetSingleton()->FlushPendingCharacters();
	oldFunc(a_p1);

	auto* manager = RendererManager::GetSingleton();
	if (!manager->m_bInitialized.load()) {
		return;
	}

	auto* pIMEPanel = IMEPanel::GetSingleton();
	if (!pIMEPanel->HasPreview()) {
		return;
	}
	RECT client{};
	if (!pIMEPanel->hWindow || !GetClientRect(pIMEPanel->hWindow, &client)) {
		return;
	}
	const float width = static_cast<float>(client.right - client.left);
	const float height = static_cast<float>(client.bottom - client.top);
	if (width <= 0.0f || height <= 0.0f) {
		return;
	}

	auto& io = ImGui::GetIO();
	io.DisplaySize = ImVec2(width, height);
	ImGui_ImplDX11_NewFrame();
	ImGui::NewFrame();
	pIMEPanel->OnRender();
	ImGui::Render();
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
}

void Hooks::RendererManager::Install()
{
	INFO("Installing RendererManager");
	RendererManager::Hook_InitD3D::Install();
	RendererManager::Hook_D3D_Present::Install();
}
