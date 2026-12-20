#include "PCH.h"

#include "InputPanel.h"

#include <imgui.h>

#include "Config.h"
#include "Utils.h"

void IMEPanel::Initialize(HWND hWnd)
{
	hWindow = hWnd;
	ImmAssociateContextEx(hWnd, NULL, 0);
}

bool IMEPanel::HasPreview()
{
	auto* pControlMap = RE::ControlMap::GetSingleton();
	if (!pControlMap || pControlMap->textEntryCount == 0) {
		return false;
	}

	csImeInformation.Enter();
	const bool hasPreview = !wstrComposition.empty() || !vwsCandidateList.empty();
	csImeInformation.Leave();
	return hasPreview;
}

void IMEPanel::PushCharacter(wchar_t a_char)
{
	const bool shouldQueue = a_char != 0 && a_char != 96 && a_char != 183;
	if (!shouldQueue) {
		return;
	}

	csPendingCharacters.Enter();
	pendingCharacters.push_back(a_char);
	csPendingCharacters.Leave();
}

void IMEPanel::ClearPendingCharacters()
{
	csPendingCharacters.Enter();
	pendingCharacters.clear();
	csPendingCharacters.Leave();
}

void IMEPanel::FlushPendingCharacters()
{
	csPendingCharacters.Enter();
	std::wstring characters;
	characters.swap(pendingCharacters);
	csPendingCharacters.Leave();

	for (const wchar_t ch : characters) {
		Utils::SendUnicodeMessage(static_cast<UINT32>(ch));
	}
}

void IMEPanel::OnRender()
{
	if (!HasPreview()) {
		return;
	}

	std::wstring composition;
	CandidateList candidates;
	std::uint32_t selectedIndex = 0;
	std::uint32_t pageStartIndex = 0;
	csImeInformation.Enter();
	composition = wstrComposition;
	candidates = vwsCandidateList;
	selectedIndex = m_ulSlectedIndex.load();
	pageStartIndex = m_ulPageStartIndex.load();
	csImeInformation.Leave();

	constexpr ImGuiWindowFlags flags =
		ImGuiWindowFlags_NoCollapse |
		ImGuiWindowFlags_NoScrollbar |
		ImGuiWindowFlags_NoInputs |
		ImGuiWindowFlags_NoTitleBar |
		ImGuiWindowFlags_AlwaysAutoResize |
		ImGuiWindowFlags_NoSavedSettings;

	const float uiScale = Configs::fUiScale;
	ImGui::SetNextWindowPos(ImVec2(24.0f * uiScale, 24.0f * uiScale), ImGuiCond_Always);
	if (ImGui::Begin("##SimpleChineseInput", nullptr, flags)) {
		if (!composition.empty()) {
			ImGui::TextColored(
				ImVec4(0.847f, 0.816f, 0.769f, 1.0f),
				"%s",
				Utils::utf8_encode(composition).c_str());
			ImGui::Dummy(ImVec2(0.0f, 2.0f * uiScale));
		}

		const bool hasSelection = selectedIndex >= pageStartIndex;
		for (std::size_t index = 0; index < candidates.size(); ++index) {
			ImGui::Selectable(
				Utils::utf8_encode(candidates[index]).c_str(),
				hasSelection && index == selectedIndex - pageStartIndex,
				0,
				ImVec2(0.0f, 0.0f));
			if (hasSelection && index == selectedIndex - pageStartIndex) {
				const ImVec2 itemMin = ImGui::GetItemRectMin();
				const ImVec2 itemMax = ImGui::GetItemRectMax();
				ImGui::GetWindowDrawList()->AddRectFilled(
					ImVec2(itemMin.x, itemMin.y + 2.0f * uiScale),
					ImVec2(itemMin.x + 2.5f * uiScale, itemMax.y - 2.0f * uiScale),
					IM_COL32(196, 176, 164, 255),
					1.25f * uiScale);
			}
		}
	}
	ImGui::End();
}
